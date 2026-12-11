#include "FtxDecoderService.h"

#include <math.h>
#include <string.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include "FtxDiagnostics.h"

namespace {
constexpr size_t kAudioQueueDepth = 160;
// The FT8 LDPC/candidate decode path exceeded the original 8 KiB task stack.
// Start with 16 KiB and log the remaining high-water mark around each decode.
constexpr uint32_t kWorkerStackBytes = 16384;
constexpr UBaseType_t kWorkerPriority = 2;
constexpr BaseType_t kWorkerCore = 1;
constexpr TickType_t kWorkerStopWait = portMAX_DELAY;
constexpr int64_t kBlockDurationUs =
  static_cast<int64_t>(AudioCaptureService::kBlockSamples) * 1000000LL /
  AudioCaptureService::kSampleRate;
}

bool FtxDecoderService::begin(AudioCaptureService& capture) {
  if (initialized_) return capture_ == &capture;
  queue_ = xQueueCreate(kAudioQueueDepth, sizeof(AudioChunk));
  engineMutex_ = xSemaphoreCreateMutex();
  resultMutex_ = xSemaphoreCreateMutex();
  workerStopped_ = xSemaphoreCreateBinary();
  if (!queue_ || !engineMutex_ || !resultMutex_ || !workerStopped_) {
    if (queue_) vQueueDelete(queue_);
    if (engineMutex_) vSemaphoreDelete(engineMutex_);
    if (resultMutex_) vSemaphoreDelete(resultMutex_);
    if (workerStopped_) vSemaphoreDelete(workerStopped_);
    queue_ = nullptr;
    engineMutex_ = resultMutex_ = workerStopped_ = nullptr;
    BootDiagnostics::write("[FTX][ALLOC_FAIL] worker resources unavailable");
    BootDiagnostics::memory("FTX_ALLOC_FAIL");
    return false;
  }

  capture_ = &capture;
  stopRequested_ = false;
  if (xTaskCreatePinnedToCore(taskEntry, "ftx-decoder", kWorkerStackBytes,
                              this, kWorkerPriority, &task_, kWorkerCore) != pdPASS) {
    vQueueDelete(queue_);
    vSemaphoreDelete(engineMutex_);
    vSemaphoreDelete(resultMutex_);
    vSemaphoreDelete(workerStopped_);
    queue_ = nullptr;
    engineMutex_ = resultMutex_ = workerStopped_ = nullptr;
    task_ = nullptr;
    capture_ = nullptr;
    BootDiagnostics::write("[FTX][WORKER][START_FAIL] task creation failed");
    BootDiagnostics::memory("FTX_TASK_CREATE_FAIL");
    return false;
  }
  initialized_ = true;
  BootDiagnostics::printf("[FTX][WORKER][START] stack_bytes=%u priority=%u core=%d queue_depth=%u queue_item_bytes=%u queue_storage_bytes=%u",
    static_cast<unsigned>(kWorkerStackBytes), static_cast<unsigned>(kWorkerPriority),
    static_cast<int>(kWorkerCore), static_cast<unsigned>(kAudioQueueDepth),
    static_cast<unsigned>(sizeof(AudioChunk)),
    static_cast<unsigned>(kAudioQueueDepth * sizeof(AudioChunk)));
  BootDiagnostics::memory("FTX_WORKER_START");
  return true;
}

bool FtxDecoderService::enter(FtxMode mode, bool wifiOff, bool utcSynchronized, bool offlineSignalSync, AudioCaptureService& capture, FtxEngine engine) {
  exit();
#if defined(LILYGO_SI473X)
  (void)mode; (void)wifiOff; (void)utcSynchronized; (void)offlineSignalSync; (void)engine;
  return false; // This board profile uses GPIO11 for SPI and has no ATS Mini audio input.
#else
  if (!wifiOff || (!utcSynchronized && !offlineSignalSync) || (offlineSignalSync && mode != FtxMode::FT8) ||
      (engine == FtxEngine::Experimental && (mode != FtxMode::FT8 || offlineSignalSync))) return false;
  engine_ = engine;
  if (!capture.begin() || !begin(capture)) return false;

  xSemaphoreTake(engineMutex_, portMAX_DELAY);
  bool ready = engineBegin(mode);
  if (ready) {
    mode_ = mode;
    offlineSignalSync_ = offlineSignalSync;
    offlineLocked_ = false;
    offlineMissedSlots_ = 0;
    offlineWriteIndex_ = offlineSampleCount_ = 0;
    offlineWindowStartUs_ = offlineLastScanUs_ = offlineGridOriginUs_ = 0;
    engineStarted_ = true;
    if (offlineSignalSync_) {
      const size_t offlineBytes = kOfflineWindowSamples * sizeof(int16_t);
      offlineSamples_ = static_cast<int16_t*>(heap_caps_malloc(offlineBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
      if (!offlineSamples_) {
        BootDiagnostics::printf("[FTX][ALLOC_FAIL] offline_psram_bytes=%u", static_cast<unsigned>(offlineBytes));
        engineEnd();
        engineStarted_ = false;
        ready = false;
      } else {
        BootDiagnostics::printf("[FTX][ALLOC] offline_psram_bytes=%u", static_cast<unsigned>(offlineBytes));
      }
    }
    collecting_ = false;
    activeSlotStartUs_ = 0;
    lastBlockStartUs_ = 0;
    droppedBlocks_ = 0;
    receivedBlocks_ = completedSlots_ = decodedSlots_ = 0;
    audioLevel_ = 0;
    slotStartAttempts_ = slotStartSuccesses_ = slotStartFailures_ = 0;
    boundaryHits_ = timestampGaps_ = chunksProcessed_ = 0;
    lastChunkStartUs_ = lastChunkEndUs_ = lastBoundaryUs_ = lastChunkDeltaUs_ = 0;
    xSemaphoreTake(resultMutex_, portMAX_DELAY);
    memset(published_, 0, sizeof(published_));
    xSemaphoreGive(resultMutex_);
    xQueueReset(queue_);
    BootDiagnostics::printf("[FTX][START] mode=%s sample_rate=%u block_samples=%u block_us=%lld",
      mode_ == FtxMode::FT4 ? "FT4" : "FT8",
      static_cast<unsigned>(AudioCaptureService::kSampleRate),
      static_cast<unsigned>(AudioCaptureService::kBlockSamples),
      static_cast<long long>(kBlockDurationUs));
    BootDiagnostics::printf("[FTX][DSP] initialized=%u fft_block_size=%u wf_max_blocks=%u",
      engine_ == FtxEngine::Experimental ? (experimentalDecoder_.initialized() ? 1U : 0U) : (decoder_.initialized() ? 1U : 0U),
      static_cast<unsigned>(decoderBlockSize()), static_cast<unsigned>(decoderMaxBlocks()));
  }
  xSemaphoreGive(engineMutex_);
  if (!ready) {
    if (offlineSamples_) {
      heap_caps_free(offlineSamples_);
      offlineSamples_ = nullptr;
      BootDiagnostics::write("[FTX][FREE] offline PSRAM buffer");
    }
    offlineSignalSync_ = false;
    return false;
  }

  active_ = true;
  if (!capture_->subscribe(this, onAudioSamples)) {
    active_ = false;
    xSemaphoreTake(engineMutex_, portMAX_DELAY);
    if (engineStarted_) { engineEnd(); engineStarted_ = false; }
    xSemaphoreGive(engineMutex_);
    BootDiagnostics::write("[FTX][START_FAIL] audio subscriber registration failed");
    return false;
  }
  return true;
#endif
}


bool FtxDecoderService::engineBegin(FtxMode mode) {
  if (engine_ == FtxEngine::Experimental)
    return mode == FtxMode::FT8 && experimentalDecoder_.begin(ExperimentalFtxMode::FT8);
  return decoder_.begin(mode);
}
void FtxDecoderService::engineEnd() {
  if (engine_ == FtxEngine::Experimental) experimentalDecoder_.end(); else decoder_.end();
}
bool FtxDecoderService::engineStartSlot(time_t slot, bool utcValid) {
  return engine_ == FtxEngine::Experimental ? experimentalDecoder_.startSlot(slot, utcValid) : decoder_.startSlot(slot, utcValid);
}
void FtxDecoderService::enginePushSamples(const int16_t* samples, size_t count) {
  if (engine_ == FtxEngine::Experimental) experimentalDecoder_.pushSamples(samples, count); else decoder_.pushSamples(samples, count);
}
bool FtxDecoderService::engineSlotReady() const {
  return engine_ == FtxEngine::Experimental ? experimentalDecoder_.slotReady() : decoder_.slotReady();
}
void FtxDecoderService::engineDecodeSlot() {
  if (engine_ == FtxEngine::Experimental) experimentalDecoder_.decodeSlot(); else decoder_.decodeSlot();
}
size_t FtxDecoderService::engineResultCount() const {
  return engine_ == FtxEngine::Experimental ? experimentalDecoder_.resultCount() : decoder_.resultCount();
}
FtxDecodedMessage FtxDecoderService::engineResult(size_t index) const {
  if (engine_ == FtxEngine::Original) return decoder_.result(index);
  const ExperimentalFtxDecodedMessage& source = experimentalDecoder_.result(index);
  FtxDecodedMessage result{};
  strncpy(result.text, source.text, sizeof(result.text) - 1);
  result.audioFrequencyHz = source.audioFrequencyHz; result.snrDb = source.snrDb;
  result.syncScore = source.syncScore; result.ldpcErrors = source.ldpcErrors;
  result.slotUtc = source.slotUtc; result.slotOffsetSeconds = source.slotOffsetSeconds;
  result.utcValid = source.utcValid;
  return result;
}

void FtxDecoderService::exit() {
  if (!initialized_ && !task_ && !queue_ && !engineMutex_ &&
      !resultMutex_ && !workerStopped_) return;

  BootDiagnostics::write("[FTX][WORKER][STOP_REQUEST]");
  BootDiagnostics::memory("FTX_STOP_REQUEST");
  active_ = false;
  if (capture_) capture_->unsubscribe(this);

  if (engineMutex_) {
    xSemaphoreTake(engineMutex_, portMAX_DELAY);
    collecting_ = false;
    activeSlotStartUs_ = 0;
    lastBlockStartUs_ = 0;
    if (engineStarted_) {
      engineEnd();
      engineStarted_ = false;
      BootDiagnostics::write("[FTX][ENGINE][END]");
    }
    if (offlineSamples_) {
      heap_caps_free(offlineSamples_);
      offlineSamples_ = nullptr;
      BootDiagnostics::write("[FTX][FREE] offline PSRAM buffer");
    }
    offlineSignalSync_ = offlineLocked_ = false;
    offlineWriteIndex_ = offlineSampleCount_ = 0;
    offlineWindowStartUs_ = offlineLastScanUs_ = offlineGridOriginUs_ = 0;
    offlineMissedSlots_ = 0;
    xSemaphoreGive(engineMutex_);
  }

  stopRequested_ = true;
  if (queue_) {
    xQueueReset(queue_);
    AudioChunk stopChunk{};
    xQueueSend(queue_, &stopChunk, portMAX_DELAY);
  }
  if (task_ && workerStopped_) {
    if (xSemaphoreTake(workerStopped_, kWorkerStopWait) == pdTRUE) {
      task_ = nullptr;
      BootDiagnostics::write("[FTX][WORKER][STOPPED]");
    } else {
      BootDiagnostics::write("[FTX][WORKER][STOP_TIMEOUT] resources retained for safety");
      BootDiagnostics::memory("FTX_STOP_TIMEOUT");
      return;
    }
  }

  if (queue_) { vQueueDelete(queue_); queue_ = nullptr; }
  if (engineMutex_) { vSemaphoreDelete(engineMutex_); engineMutex_ = nullptr; }
  if (resultMutex_) { vSemaphoreDelete(resultMutex_); resultMutex_ = nullptr; }
  if (workerStopped_) { vSemaphoreDelete(workerStopped_); workerStopped_ = nullptr; }
  capture_ = nullptr;
  initialized_ = false;
  stopRequested_ = false;
  BootDiagnostics::write("[FTX][FREE] queue, mutexes and worker completion semaphore");
  BootDiagnostics::memory("FTX_WORKER_STOP");
}

size_t FtxDecoderService::copyResults(FtxDecodedMessage* out, size_t capacity) {
  if (!out || capacity == 0 || !resultMutex_) return 0;
  xSemaphoreTake(resultMutex_, portMAX_DELAY);
  size_t count = capacity < kResultCapacity ? capacity : kResultCapacity;
  size_t available = 0;
  while (available < kResultCapacity && published_[available].text[0]) ++available;
  if (count > available) count = available;
  memcpy(out, published_, count * sizeof(FtxDecodedMessage));
  xSemaphoreGive(resultMutex_);
  return count;
}

void FtxDecoderService::onAudioSamples(void* context, const int16_t* samples,
                                       size_t count, int64_t utcStartMicros) {
  auto* self = static_cast<FtxDecoderService*>(context);
  if (!self || !self->active_ || !self->queue_ || !samples ||
      count == 0 || count > AudioCaptureService::kBlockSamples) return;
  AudioChunk chunk{};
  memcpy(chunk.samples, samples, count * sizeof(int16_t));
  chunk.count = static_cast<uint8_t>(count);
  chunk.startMicros = self->offlineSignalSync_
    ? esp_timer_get_time() - static_cast<int64_t>(count) * 1000000LL / AudioCaptureService::kSampleRate
    : utcStartMicros;
  // Measure the incoming ADC waveform without changing the samples sent to the decoder.
  int64_t sum = 0;
  int16_t sampleMin = INT16_MAX;
  int16_t sampleMax = INT16_MIN;
  for (size_t i = 0; i < count; ++i) {
    sum += samples[i];
    if (samples[i] < sampleMin) sampleMin = samples[i];
    if (samples[i] > sampleMax) sampleMax = samples[i];
  }
  const int32_t mean = static_cast<int32_t>(sum / static_cast<int64_t>(count));
  uint64_t squareSum = 0;
  for (size_t i = 0; i < count; ++i) {
    const int32_t centered = static_cast<int32_t>(samples[i]) - mean;
    squareSum += static_cast<uint64_t>(static_cast<int64_t>(centered) * centered);
  }
  self->audioLevel_ = static_cast<uint16_t>(sqrtf(static_cast<float>(squareSum / count)));
  ++self->receivedBlocks_;
  const BaseType_t queued = xQueueSend(self->queue_, &chunk, 0);
  if (queued != pdTRUE) ++self->droppedBlocks_;

  // One compact line per second makes speaker ON/OFF transitions comparable.
  static int64_t statsWindowStartUs = 0;
  static uint32_t statsSamples = 0;
  static uint32_t statsBlocks = 0;
  static int64_t statsSum = 0;
  static uint64_t statsSquares = 0;
  static int16_t statsMin = INT16_MAX;
  static int16_t statsMax = INT16_MIN;
  static uint32_t lastLoggedDrops = 0;
  const int64_t nowUs = esp_timer_get_time();
  if (!statsWindowStartUs) statsWindowStartUs = nowUs;
  statsSamples += static_cast<uint32_t>(count);
  ++statsBlocks;
  statsSum += sum;
  statsSquares += squareSum;
  if (sampleMin < statsMin) statsMin = sampleMin;
  if (sampleMax > statsMax) statsMax = sampleMax;
  if (nowUs - statsWindowStartUs >= 1000000LL) {
    const int32_t windowMean = statsSamples
      ? static_cast<int32_t>(statsSum / statsSamples) : 0;
    const uint32_t rms = statsSamples
      ? static_cast<uint32_t>(sqrtf(static_cast<float>(statsSquares / statsSamples))) : 0;
    const uint32_t droppedNow = self->droppedBlocks_;
    BootDiagnostics::printf(
      "[FTX][AUDIO][1S] mean=%ld rms=%u min=%d max=%d samples=%u blocks=%u queue=%u dropped=%u drop_delta=%u",
      static_cast<long>(windowMean), static_cast<unsigned>(rms),
      static_cast<int>(statsMin), static_cast<int>(statsMax),
      static_cast<unsigned>(statsSamples), static_cast<unsigned>(statsBlocks),
      static_cast<unsigned>(uxQueueMessagesWaiting(self->queue_)),
      static_cast<unsigned>(droppedNow),
      static_cast<unsigned>(droppedNow - lastLoggedDrops));
    lastLoggedDrops = droppedNow;
    statsWindowStartUs = nowUs;
    statsSamples = statsBlocks = 0;
    statsSum = 0;
    statsSquares = 0;
    statsMin = INT16_MAX;
    statsMax = INT16_MIN;
  }
}

void FtxDecoderService::taskEntry(void* arg) {
  static_cast<FtxDecoderService*>(arg)->workerTask();
}

void FtxDecoderService::workerTask() {
  AudioChunk chunk{};
  for (;;) {
    if (xQueueReceive(queue_, &chunk, portMAX_DELAY) != pdTRUE) continue;
    if (stopRequested_) {
      if (workerStopped_) xSemaphoreGive(workerStopped_);
      vTaskDelete(nullptr);
      return;
    }
    if (!active_) continue;
    xSemaphoreTake(engineMutex_, portMAX_DELAY);
    if (active_) processChunk(chunk);
    xSemaphoreGive(engineMutex_);
  }
}

void FtxDecoderService::processChunk(const AudioChunk& chunk) {
  if (!active_ || chunk.count == 0) return;
  const int64_t chunkStart = chunk.startMicros;
  const int64_t chunkEnd = chunkStart +
    static_cast<int64_t>(chunk.count) * 1000000LL / AudioCaptureService::kSampleRate;
  const int64_t slotLengthUs = mode_ == FtxMode::FT4 ? 7500000LL : 15000000LL;

  if (offlineSignalSync_) {
    // A dropped audio-queue block breaks the rolling waveform. Discard the
    // partial window and reacquire rather than deriving phase from a gap.
    if (lastBlockStartUs_ && chunkStart - lastBlockStartUs_ > kBlockDurationUs * 2) {
      ++timestampGaps_;
      offlineLocked_ = false;
      collecting_ = false;
      activeSlotStartUs_ = 0;
      offlineSampleCount_ = offlineWriteIndex_ = 0;
      offlineWindowStartUs_ = offlineLastScanUs_ = offlineGridOriginUs_ = 0;
      BootDiagnostics::write("[FTX][OFFLINE_SYNC] audio gap; restarting rolling acquisition");
    }
    for (size_t i = 0; i < chunk.count; ++i) {
      if (offlineSampleCount_ < kOfflineWindowSamples) {
        if (offlineSampleCount_ == 0)
          offlineWindowStartUs_ = chunkStart + static_cast<int64_t>(i) * 1000000LL / AudioCaptureService::kSampleRate;
        ++offlineSampleCount_;
      } else {
        offlineWindowStartUs_ += 1000000LL / AudioCaptureService::kSampleRate;
      }
      offlineSamples_[offlineWriteIndex_] = chunk.samples[i];
      offlineWriteIndex_ = (offlineWriteIndex_ + 1) % kOfflineWindowSamples;
    }
    if (!offlineLocked_) {
      if (offlineSampleCount_ == kOfflineWindowSamples &&
          (!offlineLastScanUs_ || chunkEnd - offlineLastScanUs_ >= 2500000LL))
        scanOfflineWindow(chunkEnd);
      lastBlockStartUs_ = chunkStart;
      return;
    }
  }

  ++chunksProcessed_;
  lastChunkStartUs_ = chunkStart;
  lastChunkEndUs_ = chunkEnd;
  lastChunkDeltaUs_ = lastBlockStartUs_ ? chunkStart - lastBlockStartUs_ : 0;
  if (lastBlockStartUs_ && chunkStart - lastBlockStartUs_ > kBlockDurationUs * 2) {
    ++timestampGaps_;
    BootDiagnostics::printf("[FTX][TIMING][GAP] delta_us=%lld expected_us=%lld chunk_start=%lld previous_start=%lld collecting=%u slot_start=%lld",
      static_cast<long long>(chunkStart - lastBlockStartUs_), static_cast<long long>(kBlockDurationUs),
      static_cast<long long>(chunkStart), static_cast<long long>(lastBlockStartUs_),
      collecting_ ? 1U : 0U, static_cast<long long>(activeSlotStartUs_));
    collecting_ = false;
    activeSlotStartUs_ = 0;
    if (offlineSignalSync_) { offlineLocked_ = false; offlineLastScanUs_ = 0; lastBlockStartUs_ = chunkStart; return; }
  }
  lastBlockStartUs_ = chunkStart;

  int64_t currentSlotStart = (chunkStart / slotLengthUs) * slotLengthUs;
  if (offlineSignalSync_) {
    const int64_t relative = chunkStart - offlineGridOriginUs_;
    const int64_t slotIndex = relative >= 0 ? relative / slotLengthUs : -((-relative + slotLengthUs - 1) / slotLengthUs);
    currentSlotStart = offlineGridOriginUs_ + slotIndex * slotLengthUs;
  }
  const int64_t nextBoundary = currentSlotStart + slotLengthUs;
  lastBoundaryUs_ = nextBoundary;

  if (collecting_ && activeSlotStartUs_ == currentSlotStart) {
    if (chunkEnd >= nextBoundary) {
      ++boundaryHits_;
      const int64_t previousSlotStart = activeSlotStartUs_;
      const int64_t untilBoundary = nextBoundary - chunkStart;
      size_t before = untilBoundary <= 0 ? 0 :
        static_cast<size_t>((untilBoundary * AudioCaptureService::kSampleRate + 999999LL) / 1000000LL);
      if (before > chunk.count) before = chunk.count;
      if (before) enginePushSamples(chunk.samples, before);
      const bool readyAtBoundary = engineSlotReady();
      BootDiagnostics::printf("[FTX][SLOT][END] mode=%s slot_start=%lld boundary=%lld chunk_start=%lld chunk_end=%lld samples_in_chunk=%u samples_before=%u wf_blocks=%u/%u ready=%u frame_fill=%u",
        mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(previousSlotStart),
        static_cast<long long>(nextBoundary), static_cast<long long>(chunkStart),
        static_cast<long long>(chunkEnd), static_cast<unsigned>(chunk.count),
        static_cast<unsigned>(before), static_cast<unsigned>(decoderBlocks()),
        static_cast<unsigned>(decoderMaxBlocks()), readyAtBoundary ? 1U : 0U,
        static_cast<unsigned>(decoderFrameFill()));
      if (readyAtBoundary) decodeAndPublish();
      collecting_ = false;
      activeSlotStartUs_ = 0;

      ++slotStartAttempts_;
      if (offlineSignalSync_ && !offlineLocked_) return;
      const bool nextStarted = engineStartSlot(offlineSignalSync_ ? 0 : static_cast<time_t>(nextBoundary / 1000000LL), !offlineSignalSync_);
      if (nextStarted) {
        ++slotStartSuccesses_;
        activeSlotStartUs_ = nextBoundary;
        collecting_ = true;
        BootDiagnostics::printf("[FTX][SLOT][START] mode=%s slot_start=%lld timebase=%s source=boundary-split",
          mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(nextBoundary / 1000000LL),
          offlineSignalSync_ ? "monotonic" : "utc");
        if (before < chunk.count) {
          enginePushSamples(chunk.samples + before, chunk.count - before);
          if (engineSlotReady()) {
            decodeAndPublish();
            collecting_ = false;
            activeSlotStartUs_ = 0;
          }
        }
      } else {
        ++slotStartFailures_;
        BootDiagnostics::printf("[FTX][SLOT][START_FAIL] mode=%s slot_start=%lld timebase=%s source=boundary-split",
          mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(nextBoundary / 1000000LL),
          offlineSignalSync_ ? "monotonic" : "utc");
      }
      return;
    }

    enginePushSamples(chunk.samples, chunk.count);
    if (engineSlotReady()) {
      decodeAndPublish();
      collecting_ = false;
      activeSlotStartUs_ = 0;
    }
    return;
  }

  // Wait for the next aligned slot edge. A chunk that straddles the edge is split
  // at the first sample on/after that edge, preserving symbol timing.
  if (chunkStart < nextBoundary && chunkEnd >= nextBoundary) {
    ++boundaryHits_;
    const int64_t delta = nextBoundary - chunkStart;
    size_t offset = delta <= 0 ? 0 :
      static_cast<size_t>((delta * AudioCaptureService::kSampleRate + 999999LL) / 1000000LL);
    if (offset > chunk.count) {
      BootDiagnostics::printf("[FTX][SLOT][OFFSET_FAIL] offset=%u count=%u delta_us=%lld",
        static_cast<unsigned>(offset), static_cast<unsigned>(chunk.count), static_cast<long long>(delta));
      return;
    }
    ++slotStartAttempts_;
    if (!engineStartSlot(offlineSignalSync_ ? 0 : static_cast<time_t>(nextBoundary / 1000000LL), !offlineSignalSync_)) {
      ++slotStartFailures_;
      BootDiagnostics::printf("[FTX][SLOT][START_FAIL] mode=%s slot_start=%lld timebase=%s source=first-boundary offset=%u count=%u",
        mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(nextBoundary / 1000000LL),
        offlineSignalSync_ ? "monotonic" : "utc",
        static_cast<unsigned>(offset), static_cast<unsigned>(chunk.count));
      return;
    }
    ++slotStartSuccesses_;
    activeSlotStartUs_ = nextBoundary;
    collecting_ = true;
    BootDiagnostics::printf("[FTX][SLOT][START] mode=%s slot_start=%lld timebase=%s source=first-boundary offset=%u count=%u",
      mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(nextBoundary / 1000000LL),
      offlineSignalSync_ ? "monotonic" : "utc",
      static_cast<unsigned>(offset), static_cast<unsigned>(chunk.count));
    enginePushSamples(chunk.samples + offset, chunk.count - offset);
    if (engineSlotReady()) {
      decodeAndPublish();
      collecting_ = false;
      activeSlotStartUs_ = 0;
    }
  }
}

void FtxDecoderService::decodeAndPublish() {
  ++completedSlots_;
  const int blocksBeforeDecode = static_cast<int>(decoderBlocks());
  const int maxBlocksBeforeDecode = static_cast<int>(decoderMaxBlocks());
  const int64_t slotStart = activeSlotStartUs_;
  const UBaseType_t stackBeforeWords = uxTaskGetStackHighWaterMark(nullptr);
  BootDiagnostics::printf("[FTX][STACK][BEFORE_DECODE] slot=%lld free_words=%u free_bytes=%u",
    static_cast<long long>(slotStart), static_cast<unsigned>(stackBeforeWords),
    static_cast<unsigned>(stackBeforeWords * sizeof(StackType_t)));
  engineDecodeSlot();
  const UBaseType_t stackAfterWords = uxTaskGetStackHighWaterMark(nullptr);
  BootDiagnostics::printf("[FTX][STACK][AFTER_DECODE] slot=%lld free_words=%u free_bytes=%u",
    static_cast<long long>(slotStart), static_cast<unsigned>(stackAfterWords),
    static_cast<unsigned>(stackAfterWords * sizeof(StackType_t)));
  BootDiagnostics::printf("[FTX][DECODE] mode=%s slot_start=%lld wf_blocks=%d/%d results=%u",
    mode_ == FtxMode::FT4 ? "FT4" : "FT8", static_cast<long long>(slotStart),
    blocksBeforeDecode, maxBlocksBeforeDecode, static_cast<unsigned>(engineResultCount()));
  if (engineResultCount() > 0) ++decodedSlots_;
  FtxDecodedMessage fresh[kResultCapacity]{};
  const size_t count = engineResultCount() < kResultCapacity ?
    engineResultCount() : kResultCapacity;
  for (size_t i = 0; i < count; ++i) {
    fresh[i] = engineResult(i);
    fresh[i].slotId = offlineSignalSync_ ? static_cast<uint64_t>(slotStart) : static_cast<uint64_t>(slotStart / 1000000LL);
    fresh[i].utcValid = !offlineSignalSync_;
  }

  // Keep the last successful slot published when the current slot has
  // no decodes. This prevents an empty/weak slot from erasing the last
  // usable results for the UI or other readers.
  if(count > 0) {
    xSemaphoreTake(resultMutex_, portMAX_DELAY);
    memcpy(published_, fresh, sizeof(published_));
    xSemaphoreGive(resultMutex_);
  }
  if (offlineSignalSync_ && offlineLocked_) {
    if (count > 0) offlineMissedSlots_ = 0;
    else if (++offlineMissedSlots_ >= 6) {
      offlineLocked_ = false;
      collecting_ = false;
      activeSlotStartUs_ = 0;
      offlineGridOriginUs_ = 0;
      offlineLastScanUs_ = 0;
      BootDiagnostics::write("[FTX][OFFLINE_SYNC] lost after six empty slots; scanning again");
    }
  }
}

void FtxDecoderService::scanOfflineWindow(int64_t nowUs) {
  offlineLastScanUs_ = nowUs;
  if (!offlineSamples_ || offlineSampleCount_ < kOfflineWindowSamples) return;
  if (engine_ == FtxEngine::Experimental || !decoder_.startSlot(0, false)) return;

  size_t samplesToDecode = static_cast<size_t>(decoder_.waterfallMaxBlocks()) *
                           static_cast<size_t>(decoder_.fftBlockSize());
  if (samplesToDecode > kOfflineWindowSamples) samplesToDecode = kOfflineWindowSamples;
  const size_t oldest = offlineWriteIndex_;
  size_t first = kOfflineWindowSamples - oldest;
  if (first > samplesToDecode) first = samplesToDecode;
  decoder_.pushSamples(offlineSamples_ + oldest, first);
  if (first < samplesToDecode) decoder_.pushSamples(offlineSamples_, samplesToDecode - first);
  if (!decoder_.slotReady()) return;

  decoder_.decodeSlot();
  const size_t count = decoder_.resultCount() < kResultCapacity ? decoder_.resultCount() : kResultCapacity;
  if (!count) return;

  const float offsetSeconds = decoder_.result(0).slotOffsetSeconds;
  const int64_t candidateStartUs = offlineWindowStartUs_ + static_cast<int64_t>(llroundf(offsetSeconds * 1000000.0f));
  if (candidateStartUs <= 0) return;
  offlineGridOriginUs_ = candidateStartUs;
  offlineLocked_ = true;
  offlineMissedSlots_ = 0;
  collecting_ = false;
  activeSlotStartUs_ = 0;

  FtxDecodedMessage fresh[kResultCapacity]{};
  for (size_t i = 0; i < count; ++i) {
    fresh[i] = decoder_.result(i);
    fresh[i].slotUtc = 0;
    fresh[i].utcValid = false;
    fresh[i].slotId = static_cast<uint64_t>(candidateStartUs);
  }
  xSemaphoreTake(resultMutex_, portMAX_DELAY);
  memcpy(published_, fresh, sizeof(published_));
  xSemaphoreGive(resultMutex_);
  ++decodedSlots_;
  BootDiagnostics::printf("[FTX][OFFLINE_SYNC] locked offset=%.3f slot_origin_us=%lld window_start_us=%lld results=%u",
    offsetSeconds, static_cast<long long>(candidateStartUs), static_cast<long long>(offlineWindowStartUs_), static_cast<unsigned>(count));
}

bool FtxDecoderService::copyWaterfall(uint8_t* out, uint16_t maxRows, uint16_t outBins,
                                      uint16_t& rows, uint16_t& bins) {
  rows = bins = 0;
  if (!active_ || !engineMutex_ ||
      xSemaphoreTake(engineMutex_, pdMS_TO_TICKS(5)) != pdTRUE) return false;
  const bool copied = engine_ == FtxEngine::Experimental
    ? experimentalDecoder_.copyWaterfall(out, maxRows, outBins, rows, bins)
    : decoder_.copyWaterfall(out, maxRows, outBins, rows, bins);
  xSemaphoreGive(engineMutex_);
  return copied;
}
