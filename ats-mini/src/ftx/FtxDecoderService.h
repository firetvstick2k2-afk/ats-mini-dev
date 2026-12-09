#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "FtxDecoder.h"
#include "experimental/ExperimentalFtxDecoder.h"
#include "../audio/AudioCaptureService.h"

class FtxDecoderService {
public:
  static constexpr size_t kResultCapacity = FtxDecoder::kMaxResults;

  bool begin(AudioCaptureService& capture);
  bool enter(FtxMode mode, bool wifiOff, bool utcSynchronized, bool offlineSignalSync, AudioCaptureService& capture, FtxEngine engine = FtxEngine::Original);
  void exit();
  bool active() const { return active_; }
  uint16_t audioLevel() const { return audioLevel_; }
  FtxMode mode() const { return mode_; }
  bool offlineSyncLocked() const { return offlineLocked_; }
  bool copyWaterfall(uint8_t* out, uint16_t maxRows, uint16_t outBins, uint16_t& rows, uint16_t& bins);
  uint32_t droppedBlocks() const { return droppedBlocks_; }
  uint32_t receivedBlocks() const { return receivedBlocks_; }
  uint32_t completedSlots() const { return completedSlots_; }
  uint32_t decodedSlots() const { return decodedSlots_; }
  uint32_t slotStartAttempts() const { return slotStartAttempts_; }
  uint32_t slotStartSuccesses() const { return slotStartSuccesses_; }
  uint32_t slotStartFailures() const { return slotStartFailures_; }
  uint32_t boundaryHits() const { return boundaryHits_; }
  uint32_t timestampGaps() const { return timestampGaps_; }
  uint32_t chunksProcessed() const { return chunksProcessed_; }
  int64_t lastChunkStartUs() const { return lastChunkStartUs_; }
  int64_t lastChunkEndUs() const { return lastChunkEndUs_; }
  int64_t lastBoundaryUs() const { return lastBoundaryUs_; }
  int64_t lastChunkDeltaUs() const { return lastChunkDeltaUs_; }
  uint32_t decoderBlocks() const { return engine_ == FtxEngine::Experimental ? experimentalDecoder_.symbolsCollected() : decoder_.symbolsCollected(); }
  uint32_t decoderMaxBlocks() const { return static_cast<uint32_t>(engine_ == FtxEngine::Experimental ? experimentalDecoder_.waterfallMaxBlocks() : decoder_.waterfallMaxBlocks()); }
  uint32_t decoderFrameFill() const { return static_cast<uint32_t>(engine_ == FtxEngine::Experimental ? experimentalDecoder_.pendingFrameSamples() : decoder_.pendingFrameSamples()); }
  uint32_t decoderBlockSize() const { return static_cast<uint32_t>(engine_ == FtxEngine::Experimental ? experimentalDecoder_.fftBlockSize() : decoder_.fftBlockSize()); }
  bool decoderCollecting() const { return engine_ == FtxEngine::Experimental ? experimentalDecoder_.collecting() : decoder_.collecting(); }
  size_t copyResults(FtxDecodedMessage* out, size_t capacity);
  size_t copyCompareResults(bool original, FtxDecodedMessage* out, size_t capacity);
  uint32_t originalTotalDecodes() const { return originalTotalDecodes_; }
  uint32_t experimentalTotalDecodes() const { return experimentalTotalDecodes_; }
  uint8_t originalLastSlotDecodes() const { return originalLastSlotDecodes_; }
  uint8_t experimentalLastSlotDecodes() const { return experimentalLastSlotDecodes_; }

private:
  struct AudioChunk {
    int16_t samples[AudioCaptureService::kBlockSamples];
    int64_t startMicros = 0;
    uint8_t count = 0;
  };

  static void onAudioSamples(void* context, const int16_t* samples, size_t count, int64_t utcStartMicros);
  static void taskEntry(void* arg);
  void workerTask();
  void processChunk(const AudioChunk& chunk);
  void scanOfflineWindow(int64_t nowUs);
  void decodeAndPublish();

  AudioCaptureService* capture_ = nullptr;
  QueueHandle_t queue_ = nullptr;
  SemaphoreHandle_t engineMutex_ = nullptr;
  SemaphoreHandle_t resultMutex_ = nullptr;
  TaskHandle_t task_ = nullptr;
  static constexpr size_t kCompareSlotSamples = 60000 + AudioCaptureService::kBlockSamples;
  int16_t* compareSamples_ = nullptr;
  size_t compareSampleCount_ = 0;
  volatile bool compareSlotValid_ = true;
  volatile bool compareAudioGap_ = false;
  volatile uint32_t compareFirstDropSlot_ = 0;
  volatile uint32_t compareLastDropSlot_ = 0;
  FtxDecoder decoder_;
  ExperimentalFtxDecoder experimentalDecoder_;
  FtxEngine engine_ = FtxEngine::Original;
  bool engineBegin(FtxMode mode);
  void engineEnd();
  bool engineStartSlot(time_t slot, bool utcValid);
  void enginePushSamples(const int16_t* samples, size_t count);
  bool engineSlotReady() const;
  void engineDecodeSlot();
  size_t engineResultCount() const;
  FtxDecodedMessage engineResult(size_t index) const;
  FtxDecodedMessage published_[kResultCapacity]{};
  FtxDecodedMessage publishedOriginal_[kResultCapacity]{};
  FtxDecodedMessage publishedExperimental_[kResultCapacity]{};
  volatile uint32_t originalTotalDecodes_ = 0;
  volatile uint32_t experimentalTotalDecodes_ = 0;
  volatile uint8_t originalLastSlotDecodes_ = 0;
  volatile uint8_t experimentalLastSlotDecodes_ = 0;
  static constexpr size_t kOfflineWindowSamples = 60000;
  int16_t* offlineSamples_ = nullptr;
  size_t offlineWriteIndex_ = 0;
  size_t offlineSampleCount_ = 0;
  int64_t offlineWindowStartUs_ = 0;
  int64_t offlineLastScanUs_ = 0;
  int64_t offlineGridOriginUs_ = 0;
  volatile bool offlineSignalSync_ = false;
  volatile bool offlineLocked_ = false;
  uint8_t offlineMissedSlots_ = 0;
  FtxMode mode_ = FtxMode::FT8;
  volatile bool active_ = false;
  volatile uint16_t audioLevel_ = 0;
  bool initialized_ = false;
  bool collecting_ = false;
  int64_t activeSlotStartUs_ = 0;
  int64_t lastBlockStartUs_ = 0;
  volatile uint32_t droppedBlocks_ = 0;
  volatile uint32_t receivedBlocks_ = 0;
  volatile uint32_t completedSlots_ = 0;
  volatile uint32_t decodedSlots_ = 0;
  volatile uint32_t slotStartAttempts_ = 0;
  volatile uint32_t slotStartSuccesses_ = 0;
  volatile uint32_t slotStartFailures_ = 0;
  volatile uint32_t boundaryHits_ = 0;
  volatile uint32_t timestampGaps_ = 0;
  volatile uint32_t chunksProcessed_ = 0;
  volatile int64_t lastChunkStartUs_ = 0;
  volatile int64_t lastChunkEndUs_ = 0;
  volatile int64_t lastBoundaryUs_ = 0;
  volatile int64_t lastChunkDeltaUs_ = 0;
};
