#include "MultiSpectrumCapture.h"
#include <math.h>
#include <string.h>
#include <esp_timer.h>

namespace {
constexpr uint32_t kSamplePeriodUs = 1000000UL / MultiSpectrumCapture::kSampleRate;
constexpr float kMinFrequencyHz = 250.0f;
constexpr float kFrequencyStepHz = 50.0f;
constexpr float kPi = 3.14159265358979323846f;
constexpr uint32_t kTaskStack = 4096;
constexpr UBaseType_t kTaskPriority = 1;
float kWindow[MultiSpectrumCapture::kFrameSamples]{};
float kCoefficients[MultiSpectrumCapture::kBinCount]{};
bool kAnalyzerReady = false;

void initializeAnalyzer()
{
  if(kAnalyzerReady) return;
  for(size_t n = 0; n < MultiSpectrumCapture::kFrameSamples; ++n)
    kWindow[n] = 0.5f - 0.5f * cosf(2.0f * kPi * n /
      (MultiSpectrumCapture::kFrameSamples - 1));
  for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
  {
    const float frequency = kMinFrequencyHz + bin * kFrequencyStepHz;
    kCoefficients[bin] = 2.0f * cosf(2.0f * kPi * frequency /
      MultiSpectrumCapture::kSampleRate);
  }
  kAnalyzerReady = true;
}
}

MultiSpectrumCapture& multiSpectrumCapture()
{
  static MultiSpectrumCapture instance;
  return instance;
}

bool MultiSpectrumCapture::begin()
{
#if defined(LILYGO_SI473X)
  return false;
#else
  initializeAnalyzer();
  if(!initialized_)
  {
    workerStopped_ = xSemaphoreCreateBinary();
    if(!workerStopped_) return false;
    stopRequested_ = false;
    if(xTaskCreatePinnedToCore(taskEntry, "multi-spectrum", kTaskStack,
                               this, kTaskPriority, &task_, 1) != pdPASS)
    {
      vSemaphoreDelete(workerStopped_);
      workerStopped_ = nullptr;
      task_ = nullptr;
      return false;
    }
    initialized_ = true;
  }

  pinMode(kAudioPin, INPUT);
  portENTER_CRITICAL(&mux_);
  memset(samples_, 0, sizeof(samples_));
  memset(bins_, 0, sizeof(bins_));
  memset(history_, 0, sizeof(history_));
  historyHead_ = 0;
  historyDivider_ = 0;
  active_ = true;
  portEXIT_CRITICAL(&mux_);
  return true;
#endif
}

void MultiSpectrumCapture::end()
{
  portENTER_CRITICAL(&mux_);
  active_ = false;
  portEXIT_CRITICAL(&mux_);
  if(!initialized_ && !task_) return;
  stopRequested_ = true;
  if(task_ && workerStopped_ &&
     xSemaphoreTake(workerStopped_, portMAX_DELAY) == pdTRUE)
    task_ = nullptr;
  if(workerStopped_) { vSemaphoreDelete(workerStopped_); workerStopped_ = nullptr; }
  initialized_ = false;
  stopRequested_ = false;
}

void MultiSpectrumCapture::taskEntry(void* arg)
{
  static_cast<MultiSpectrumCapture*>(arg)->captureTask();
}

void MultiSpectrumCapture::captureTask()
{
  size_t sampleIndex = 0;
  int64_t nextSampleUs = 0;

  for(;;)
  {
    if(stopRequested_)
    {
      if(workerStopped_) xSemaphoreGive(workerStopped_);
      vTaskDelete(nullptr);
      return;
    }
    if(!active_)
    {
      sampleIndex = 0;
      nextSampleUs = 0;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }

    if(nextSampleUs == 0)
      nextSampleUs = esp_timer_get_time();

    while(esp_timer_get_time() < nextSampleUs)
      taskYIELD();

    const int raw = analogRead(kAudioPin);
    samples_[sampleIndex++] = static_cast<int16_t>(raw < 0 ? 2048 : raw);
    nextSampleUs += kSamplePeriodUs;

    if(sampleIndex == kFrameSamples)
    {
      processFrame();
      sampleIndex = 0;
    }

    // Recover cleanly if another task temporarily starves this low-priority sampler.
    const int64_t now = esp_timer_get_time();
    if(now - nextSampleUs > static_cast<int64_t>(kSamplePeriodUs * 8))
      nextSampleUs = now;
  }
}

void MultiSpectrumCapture::processFrame()
{
  float mean = 0.0f;
  for(size_t i = 0; i < kFrameSamples; ++i)
    mean += samples_[i];
  mean /= static_cast<float>(kFrameSamples);

  uint8_t values[kBinCount]{};
  for(size_t bin = 0; bin < kBinCount; ++bin)
  {
    const float coefficient = kCoefficients[bin];
    float q1 = 0.0f;
    float q2 = 0.0f;

    for(size_t n = 0; n < kFrameSamples; ++n)
    {
      const float sample = (static_cast<float>(samples_[n]) - mean) * kWindow[n];
      const float q0 = sample + coefficient * q1 - q2;
      q2 = q1;
      q1 = q0;
    }

    const float power = q1 * q1 + q2 * q2 - coefficient * q1 * q2;
    const float magnitude = sqrtf(power > 0.0f ? power : 0.0f);
    // Log-like compression keeps weak signals visible without saturating peaks.
    const float scaled = log1pf(magnitude) * 23.0f;
    values[bin] = static_cast<uint8_t>(scaled > 255.0f ? 255.0f : scaled);
  }

  publishFrame(values);
}

void MultiSpectrumCapture::publishFrame(const uint8_t* values)
{
  portENTER_CRITICAL(&mux_);
  memcpy(bins_, values, kBinCount);
  // Keep live bins responsive, but advance the waterfall only every third frame.
  if(++historyDivider_ >= 3)
  {
    historyDivider_ = 0;
    memcpy(history_[historyHead_], values, kBinCount);
    historyHead_ = (historyHead_ + 1) % kHistoryRows;
  }
  portEXIT_CRITICAL(&mux_);
}

bool MultiSpectrumCapture::copySnapshot(uint8_t* bins, uint8_t* history,
                                        size_t historyBytes) const
{
  if(!bins || !history || historyBytes < kHistoryRows * kBinCount)
    return false;

  portENTER_CRITICAL(&mux_);
  memcpy(bins, bins_, kBinCount);
  for(size_t row = 0; row < kHistoryRows; ++row)
  {
    const size_t source = (historyHead_ + row) % kHistoryRows;
    memcpy(history + row * kBinCount, history_[source], kBinCount);
  }
  portEXIT_CRITICAL(&mux_);
  return true;
}
