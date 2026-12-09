#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8AudioMonitor.h"

#include <esp_heap_caps.h>
#include <string.h>
#include <math.h>

namespace {
constexpr uint32_t kWorkerStackBytes = 4096;
constexpr UBaseType_t kWorkerPriority = 1;
constexpr BaseType_t kWorkerCore = 1;
constexpr uint32_t kPublishSamples = 4000;
constexpr int64_t kSamplePeriodMicros = 1000000LL / AudioCaptureService::kSampleRate;
constexpr int64_t kNormalStartDelayMicros = 500000LL;
}

bool Js8AudioMonitor::begin(AudioCaptureService& capture) {
#if defined(LILYGO_SI473X)
  (void)capture;
  return false; // GPIO11 is SPI MOSI on this board profile.
#else
  if (initialized_) {
    if (capture_ != &capture) return false;
    if (active_) return true;
  } else {
    queue_ = xQueueCreate(kQueueDepth, sizeof(AudioBlock));
    sampleMutex_ = xSemaphoreCreateMutex();
    sampleRing_ = static_cast<int16_t*>(heap_caps_malloc(
      kSlotSamples * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!queue_ || !sampleMutex_ || !sampleRing_) {
      if (queue_) vQueueDelete(queue_);
      if (sampleMutex_) vSemaphoreDelete(sampleMutex_);
      if (sampleRing_) heap_caps_free(sampleRing_);
      queue_ = nullptr;
      sampleMutex_ = nullptr;
      sampleRing_ = nullptr;
      return false;
    }
    capture_ = &capture;
    if (xTaskCreatePinnedToCore(taskEntry, "js8-audio", kWorkerStackBytes,
                                this, kWorkerPriority, &task_, kWorkerCore) != pdPASS) {
      vQueueDelete(queue_);
      vSemaphoreDelete(sampleMutex_);
      heap_caps_free(sampleRing_);
      queue_ = nullptr;
      sampleMutex_ = nullptr;
      sampleRing_ = nullptr;
      task_ = nullptr;
      capture_ = nullptr;
      return false;
    }
    initialized_ = true;
  }

  if (!capture.begin()) return false;
  xQueueReset(queue_);
  xSemaphoreTake(sampleMutex_, portMAX_DELAY);
  sampleWrite_ = 0;
  sampleCount_ = 0;
  ringStartUtcMicros_ = 0;
  expectedWorkerSequence_ = 0;
  expectedWorkerSequenceValid_ = false;
  xSemaphoreGive(sampleMutex_);
  portENTER_CRITICAL(&metricsMux_);
  callbackSequence_ = 0;
  portEXIT_CRITICAL(&metricsMux_);
  active_ = true;
  if (!capture.subscribe(this, onAudioSamples)) {
    active_ = false;
    return false;
  }
  return true;
#endif
}

void Js8AudioMonitor::stop() {
  active_ = false;
  if (capture_) capture_->unsubscribe(this);
  if (queue_) xQueueReset(queue_);
}

bool Js8AudioMonitor::copyMetrics(Metrics& out) const {
  if (!initialized_) return false;
  portENTER_CRITICAL(&metricsMux_);
  out = published_;
  out.callbackBlocks = callbackBlocks_;
  out.queueDrops = queueDrops_;
  out.processedBlocks = processedBlocks_;
  portEXIT_CRITICAL(&metricsMux_);
  return out.valid;
}

size_t Js8AudioMonitor::copyRecentSamples(int16_t* out, size_t capacity) const {
  if (!out || !capacity || !sampleMutex_ || !sampleRing_) return 0;
  xSemaphoreTake(sampleMutex_, portMAX_DELAY);
  const size_t count = capacity < sampleCount_ ? capacity : sampleCount_;
  const size_t oldest = (sampleWrite_ + kSlotSamples - sampleCount_) % kSlotSamples;
  const size_t start = (oldest + sampleCount_ - count) % kSlotSamples;
  for (size_t i = 0; i < count; ++i)
    out[i] = sampleRing_[(start + i) % kSlotSamples];
  xSemaphoreGive(sampleMutex_);
  return count;
}

size_t Js8AudioMonitor::copySlotSamples(int64_t slotStartUtcMicros,
                                        int16_t* out, size_t capacity) const {
  if (!out || capacity < kSignalSamples || slotStartUtcMicros <= 0 ||
      !sampleMutex_ || !sampleRing_) return 0;
  xSemaphoreTake(sampleMutex_, portMAX_DELAY);
  if (sampleCount_ < kSignalSamples || !ringStartUtcMicros_) {
    xSemaphoreGive(sampleMutex_);
    return 0;
  }
  const int64_t waveformStartUtc = slotStartUtcMicros + kNormalStartDelayMicros;
  const int64_t deltaMicros = waveformStartUtc - ringStartUtcMicros_;
  if (deltaMicros < 0) {
    xSemaphoreGive(sampleMutex_);
    return 0;
  }
  const uint64_t offsetSamples =
      (static_cast<uint64_t>(deltaMicros) * AudioCaptureService::kSampleRate + 500000ULL) / 1000000ULL;
  if (offsetSamples + kSignalSamples > sampleCount_) {
    xSemaphoreGive(sampleMutex_);
    return 0;
  }
  const size_t oldest = (sampleWrite_ + kSlotSamples - sampleCount_) % kSlotSamples;
  const size_t start = (oldest + static_cast<size_t>(offsetSamples)) % kSlotSamples;
  for (size_t i = 0; i < kSignalSamples; ++i)
    out[i] = sampleRing_[(start + i) % kSlotSamples];
  xSemaphoreGive(sampleMutex_);
  return kSignalSamples;
}

void Js8AudioMonitor::onAudioSamples(void* context, const int16_t* samples,
                                     size_t count, int64_t utcStartMicros) {
  auto* self = static_cast<Js8AudioMonitor*>(context);
  if (!self || !self->active_ || !self->queue_ || !samples ||
      count == 0 || count > AudioCaptureService::kBlockSamples) return;
  AudioBlock block{};
  memcpy(block.samples, samples, count * sizeof(int16_t));
  block.count = static_cast<uint8_t>(count);
  block.utcStartMicros = utcStartMicros;
  portENTER_CRITICAL(&self->metricsMux_);
  block.sequence = ++self->callbackSequence_;
  ++self->callbackBlocks_;
  portEXIT_CRITICAL(&self->metricsMux_);
  if (xQueueSend(self->queue_, &block, 0) != pdTRUE) {
    portENTER_CRITICAL(&self->metricsMux_);
    ++self->queueDrops_;
    portEXIT_CRITICAL(&self->metricsMux_);
  }
}

void Js8AudioMonitor::taskEntry(void* arg) {
  static_cast<Js8AudioMonitor*>(arg)->workerTask();
}

void Js8AudioMonitor::workerTask() {
  AudioBlock block{};
  for (;;) {
    if (xQueueReceive(queue_, &block, pdMS_TO_TICKS(100)) == pdTRUE && active_)
      processBlock(block);
  }
}

void Js8AudioMonitor::processBlock(const AudioBlock& block) {
  if (!active_ || !block.count || !sampleRing_ || block.utcStartMicros <= 0) return;
  xSemaphoreTake(sampleMutex_, portMAX_DELAY);
  if (expectedWorkerSequenceValid_ && block.sequence != expectedWorkerSequence_) {
    // A dropped/late block breaks waveform continuity; never join samples across a gap.
    sampleWrite_ = 0;
    sampleCount_ = 0;
    ringStartUtcMicros_ = 0;
  }
  expectedWorkerSequence_ = block.sequence + 1;
  expectedWorkerSequenceValid_ = true;
  for (size_t i = 0; i < block.count; ++i) {
    const int16_t sample = block.samples[i];
    const int64_t sampleUtcMicros = block.utcStartMicros +
        static_cast<int64_t>(i) * kSamplePeriodMicros;
    if (sampleCount_ == kSlotSamples) {
      ringStartUtcMicros_ += kSamplePeriodMicros;
    } else {
      ++sampleCount_;
      if (sampleCount_ == 1) ringStartUtcMicros_ = sampleUtcMicros;
    }
    sampleRing_[sampleWrite_] = sample;
    sampleWrite_ = (sampleWrite_ + 1) % kSlotSamples;
    if (sample < windowMin_) windowMin_ = sample;
    if (sample > windowMax_) windowMax_ = sample;
    windowSum_ += sample;
    windowSquareSum_ += static_cast<uint64_t>(static_cast<int64_t>(sample) * sample);
    ++windowSamples_;
  }
  xSemaphoreGive(sampleMutex_);
  portENTER_CRITICAL(&metricsMux_);
  ++processedBlocks_;
  portEXIT_CRITICAL(&metricsMux_);
  if (windowSamples_ >= kPublishSamples) publishMetrics();
}

void Js8AudioMonitor::publishMetrics() {
  if (!windowSamples_) return;
  const double mean = static_cast<double>(windowSum_) / windowSamples_;
  double variance = static_cast<double>(windowSquareSum_) / windowSamples_ - mean * mean;
  if (variance < 0.0) variance = 0.0;
  Metrics next{};
  next.valid = true;
  xSemaphoreTake(sampleMutex_, portMAX_DELAY);
  next.snapshotSamples = static_cast<uint32_t>(sampleCount_);
  xSemaphoreGive(sampleMutex_);
  next.adcMin = windowMin_;
  next.adcMax = windowMax_;
  next.adcMean = static_cast<float>(mean);
  next.adcRmsAc = static_cast<float>(sqrt(variance));
  portENTER_CRITICAL(&metricsMux_);
  next.callbackBlocks = callbackBlocks_;
  next.queueDrops = queueDrops_;
  next.processedBlocks = processedBlocks_;
  published_ = next;
  portEXIT_CRITICAL(&metricsMux_);
  windowSamples_ = 0;
  windowMin_ = INT16_MAX;
  windowMax_ = INT16_MIN;
  windowSum_ = 0;
  windowSquareSum_ = 0;
}

#endif // ATS_ENABLE_JS8_NORMAL
