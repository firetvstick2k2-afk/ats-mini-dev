#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <atomic>
#include "../audio/AudioCaptureService.h"
#include "WefaxDecoder.h"

struct WefaxStatus {
  bool active = false;
  uint8_t state = wefax::WAIT;
  int16_t ppm = 0;
  int16_t measured = 0;
  bool hasMeasured = false;
  int16_t offsetHz = 0;
  uint32_t revision = 0;
  uint32_t totalRows = 0;
  uint32_t oldestRow = 0;
};

class WefaxService {
public:
  static constexpr uint16_t kRowsKept = 1200;
  static constexpr uint8_t kWidth = wefax::WIDTH;

  bool enter(AudioCaptureService& capture);
  void exit();
  bool active() const { return active_.load(); }
  void start();
  void stop();
  void clear();
  void setSlantPpm(int ppm);
  int slantPpm() const { return slantPpm_.load(); }
  void getStatus(WefaxStatus& out);
  bool copyRow(uint32_t rowNumber, uint8_t* out, size_t capacity);
  bool copyLatestRows(uint8_t* out, uint16_t maxRows, uint16_t& rows);

private:
  struct AudioChunk {
    int16_t samples[AudioCaptureService::kBlockSamples];
    uint8_t count = 0;
  };
  static void onAudio(void* context, const int16_t* samples, size_t count, int64_t utcStartMicros);
  static void taskEntry(void* context);
  static void onStart(void* context);
  static void onRow(void* context, const uint8_t* grey);
  static void onEnd(void* context, int drop);
  void workerTask();
  bool allocate();
  void processAudio(const int16_t* samples, size_t count);
  void publish();

  AudioCaptureService* capture_ = nullptr;
  QueueHandle_t queue_ = nullptr;
  SemaphoreHandle_t rowMutex_ = nullptr;
  TaskHandle_t task_ = nullptr;
  wefax::Decoder* decoder_ = nullptr;
  uint8_t* rowBuffer_ = nullptr;
  std::atomic<bool> active_{false};
  std::atomic<int> slantPpm_{0};
  std::atomic<uint8_t> commands_{0};
  bool initialized_ = false;
  int16_t previousSample_ = 0;
  bool havePrevious_ = false;
  int64_t nextOutputThirds_ = 0;
  uint32_t totalRows_ = 0;
  uint32_t oldestRow_ = 0;
  WefaxStatus status_{};
};

WefaxService& sharedWefaxService();
