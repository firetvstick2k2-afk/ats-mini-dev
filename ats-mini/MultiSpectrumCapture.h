#ifndef MULTI_SPECTRUM_CAPTURE_H
#define MULTI_SPECTRUM_CAPTURE_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class MultiSpectrumCapture
{
public:
  static constexpr uint8_t kAudioPin = 11;
  static constexpr uint32_t kSampleRate = 8000;
  static constexpr size_t kFrameSamples = 256;
  static constexpr size_t kBinCount = 64;
  static constexpr size_t kHistoryRows = 32;

  bool begin();
  void end();
  bool active() const { return active_; }
  bool copySnapshot(uint8_t* bins, uint8_t* history, size_t historyBytes) const;

private:
  static void taskEntry(void* arg);
  void captureTask();
  void processFrame();
  void publishFrame(const uint8_t* values);

  mutable portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  TaskHandle_t task_ = nullptr;
  SemaphoreHandle_t workerStopped_ = nullptr;
  volatile bool active_ = false;
  volatile bool stopRequested_ = false;
  bool initialized_ = false;
  int16_t samples_[kFrameSamples]{};
  uint8_t bins_[kBinCount]{};
  uint8_t history_[kHistoryRows][kBinCount]{};
  size_t historyHead_ = 0;
  uint8_t historyDivider_ = 0;
};

MultiSpectrumCapture& multiSpectrumCapture();

// Central guard for decoder entry while a layout owns GPIO 11.
inline bool decoderInputBlockedByLayout() { return multiSpectrumCapture().active(); }

#endif
