#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "../navtex/NavtexDecoder.h"
#include "../rtty/RttyDecoder.h"

class NavtexService {
public:
  static constexpr uint8_t kAudioPin = 11;
  static constexpr uint32_t kSampleRate = 6000;
  bool begin();
  bool enter();
  void exit();
  bool active() const { return active_; }
  void update();
  void clearText();
  void resetDecoder();
  bool signal() const;
  bool synced() const;
  bool inverted() const;
  navtex::Header header() const;
  const char* text() const { return shownText_; }

private:
  static void captureTaskEntry(void* arg);
  void captureTask();
  void processSamples(const int16_t* samples, size_t count);
  static void onSoft(void* context, float value);
  static void onDecodedChar(void* context, char c);
  void appendChar(char c);

  rtty::Decoder demodulator_;
  navtex::Decoder decoder_;
  SemaphoreHandle_t decoderMutex_ = nullptr;
  SemaphoreHandle_t workerStopped_ = nullptr;
  TaskHandle_t captureTask_ = nullptr;
  volatile bool active_ = false;
  volatile bool stopRequested_ = false;
  bool initialized_ = false;
  float dc_ = 2048.0f;
  static constexpr size_t TEXT_MAX = 512;
  char shownText_[TEXT_MAX + 1]{};
  uint32_t lastUiMs_ = 0;
};
