#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <atomic>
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
  static constexpr uint8_t kAudioPin = 11;
  static constexpr uint32_t kSampleRate = 6000;

  bool enter();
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
  static void taskEntry(void* context);
  static void onStart(void* context);
  static void onRow(void* context, const uint8_t* grey);
  static void onEnd(void* context, int drop);
  void captureTask();
  bool allocate();
  void processSamples(const int16_t* samples, size_t count);
  void publish();

  SemaphoreHandle_t decoderMutex_ = nullptr;
  SemaphoreHandle_t rowMutex_ = nullptr;
  SemaphoreHandle_t workerStopped_ = nullptr;
  TaskHandle_t task_ = nullptr;
  wefax::Decoder* decoder_ = nullptr;
  uint8_t* rowBuffer_ = nullptr;
  std::atomic<bool> active_{false};
  std::atomic<bool> stopRequested_{false};
  std::atomic<int> slantPpm_{0};
  std::atomic<uint8_t> commands_{0};
  bool initialized_ = false;
  uint32_t totalRows_ = 0;
  uint32_t oldestRow_ = 0;
  WefaxStatus status_{};
};

WefaxService& sharedWefaxService();
