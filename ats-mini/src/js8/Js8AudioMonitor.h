#pragma once

#include "../audio/AudioCaptureService.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <stdint.h>
#include <limits.h>

class Js8AudioMonitor {
public:
  static constexpr size_t kSignalSamples = 50560; // JS8 NORMAL: 79 x 640 samples
  static constexpr size_t kSlotSamples = 60000; // 15-second NORMAL receive slot at 4 kHz
  static constexpr size_t kQueueDepth = 96;

  struct Metrics {
    bool valid = false;
    uint32_t callbackBlocks = 0;
    uint32_t queueDrops = 0;
    uint32_t processedBlocks = 0;
    uint32_t snapshotSamples = 0;
    int16_t adcMin = 0;
    int16_t adcMax = 0;
    float adcMean = 0.0f;
    float adcRmsAc = 0.0f;
  };

  bool begin(AudioCaptureService& capture);
  void stop();
  bool copyMetrics(Metrics& out) const;
  size_t copyRecentSamples(int16_t* out, size_t capacity) const;
  // Copies the waveform beginning 500 ms after a UTC 15-second slot boundary.
  size_t copySlotSamples(int64_t slotStartUtcMicros, int16_t* out, size_t capacity) const;

private:
  struct AudioBlock {
    int16_t samples[AudioCaptureService::kBlockSamples]{};
    uint8_t count = 0;
    int64_t utcStartMicros = 0;
    uint32_t sequence = 0;
  };

  static void onAudioSamples(void* context, const int16_t* samples,
                             size_t count, int64_t utcStartMicros);
  static void taskEntry(void* arg);
  void workerTask();
  void processBlock(const AudioBlock& block);
  void publishMetrics();

  AudioCaptureService* capture_ = nullptr;
  QueueHandle_t queue_ = nullptr;
  SemaphoreHandle_t sampleMutex_ = nullptr;
  TaskHandle_t task_ = nullptr;
  int16_t* sampleRing_ = nullptr;
  size_t sampleWrite_ = 0;
  size_t sampleCount_ = 0;
  int64_t ringStartUtcMicros_ = 0;
  uint32_t callbackSequence_ = 0;
  uint32_t expectedWorkerSequence_ = 0;
  bool expectedWorkerSequenceValid_ = false;
  volatile bool active_ = false;
  bool initialized_ = false;

  mutable portMUX_TYPE metricsMux_ = portMUX_INITIALIZER_UNLOCKED;
  Metrics published_{};
  uint32_t callbackBlocks_ = 0;
  uint32_t queueDrops_ = 0;
  uint32_t processedBlocks_ = 0;
  uint32_t windowSamples_ = 0;
  int16_t windowMin_ = INT16_MAX;
  int16_t windowMax_ = INT16_MIN;
  int64_t windowSum_ = 0;
  uint64_t windowSquareSum_ = 0;
};
