#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "../DecoderSpectrum.h"
#include "RttyDecoder.h"

class RttyService {
public:
  static constexpr uint8_t kAudioPin=11;
  static constexpr uint32_t kSampleRate=6000;
  bool begin();
  bool enter();
  void exit();
  bool active() const { return active_; }
  void update();
  void setBaud(float baud);
  float baud() const { return baud_; }
  void setPolarity(uint8_t polarity);
  uint8_t polarity() const { return polarity_; }
  void clearText();
  void resetDecoder();
  float markHz() const;
  float spaceHz() const;
  float toneCenterHz() const;
  bool signal() const;
  const char* text() const { return shownText_; }
  void updateSpectrum() { spectrum_.update(); }
  const uint8_t* spectrumBins() const { return spectrum_.bins(); }

private:
  static void captureTaskEntry(void* arg);
  void captureTask();
  void processSamples(const int16_t* samples,size_t count);
  static void onDecodedChar(void* context,char c);
  void appendChar(char c);

  DecoderSpectrum spectrum_;
  rtty::Decoder decoder_;
  SemaphoreHandle_t decoderMutex_=nullptr;
  SemaphoreHandle_t workerStopped_=nullptr;
  TaskHandle_t captureTask_=nullptr;
  volatile bool active_=false;
  volatile bool stopRequested_=false;
  bool initialized_=false;
  float baud_=45.45f;
  uint8_t polarity_=0;
  float dc_=2048.0f;
  static constexpr size_t TEXT_MAX=512;
  char shownText_[TEXT_MAX+1]{};
  uint32_t lastUiMs_=0;
};
