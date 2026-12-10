#include "NavtexService.h"
#include <string.h>
#include <esp_timer.h>

bool NavtexService::begin() {
#if defined(LILYGO_SI473X)
  return false; // GPIO11 is used by the LILYGO display interface.
#else
  if (initialized_) return decoderMutex_ != nullptr && captureTask_ != nullptr;
  decoderMutex_ = xSemaphoreCreateMutex();
  workerStopped_ = xSemaphoreCreateBinary();
  if (!decoderMutex_ || !workerStopped_) {
    if (decoderMutex_) vSemaphoreDelete(decoderMutex_);
    if (workerStopped_) vSemaphoreDelete(workerStopped_);
    decoderMutex_ = nullptr;
    workerStopped_ = nullptr;
    return false;
  }
  stopRequested_ = false;
  pinMode(kAudioPin, INPUT);
  if (xTaskCreatePinnedToCore(captureTaskEntry, "navtex-6k-capture", 4096,
                              this, 3, &captureTask_, 0) != pdPASS) {
    vSemaphoreDelete(decoderMutex_);
    vSemaphoreDelete(workerStopped_);
    decoderMutex_ = nullptr;
    workerStopped_ = nullptr;
    captureTask_ = nullptr;
    return false;
  }
  initialized_ = true;
  return true;
#endif
}

bool NavtexService::enter() {
  exit();
  if (!begin()) return false;
  xSemaphoreTake(decoderMutex_, portMAX_DELAY);
  shownText_[0] = 0;
  dc_ = 2048.0f;
  demodulator_.ctx = this;
  demodulator_.onChar = nullptr;
  demodulator_.onSoft = onSoft;
  demodulator_.setReverse(false); // NAVTEX decoder detects either SITOR-B sense itself.
  demodulator_.configure(navtex::SAMPLES_PER_BIT,
                         navtex::CENTER_HZ - 85.0f,
                         navtex::CENTER_HZ - navtex::SEARCH_HZ,
                         navtex::CENTER_HZ + navtex::SEARCH_HZ,
                         170);
  demodulator_.reset();
  decoder_.ctx = this;
  decoder_.onChar = onDecodedChar;
  decoder_.reset();
  xSemaphoreGive(decoderMutex_);
  lastUiMs_ = millis();
  active_ = true;
  return true;
}

void NavtexService::exit() {
  active_ = false;
  if (!initialized_ && !captureTask_) return;
  stopRequested_ = true;
  if (captureTask_ && workerStopped_) {
    if (xSemaphoreTake(workerStopped_, portMAX_DELAY) == pdTRUE)
      captureTask_ = nullptr;
  }
  if (decoderMutex_) { vSemaphoreDelete(decoderMutex_); decoderMutex_ = nullptr; }
  if (workerStopped_) { vSemaphoreDelete(workerStopped_); workerStopped_ = nullptr; }
  initialized_ = false;
  stopRequested_ = false;
}

void NavtexService::captureTaskEntry(void* arg) {
  static_cast<NavtexService*>(arg)->captureTask();
}

void NavtexService::captureTask() {
  constexpr size_t kBlock = 30;
  int16_t samples[kBlock];
  size_t count = 0;
  int64_t base = 0, next = 0;
  uint64_t index = 0;
  for (;;) {
    if (stopRequested_) {
      if (workerStopped_) xSemaphoreGive(workerStopped_);
      vTaskDelete(nullptr);
      return;
    }
    if (!active_) {
      count = 0; base = next = 0; index = 0;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    if (!base) { base = next = esp_timer_get_time(); index = 0; }
    while (esp_timer_get_time() < next) taskYIELD();
    ++index;
    next = base + static_cast<int64_t>(index * 1000000ULL / kSampleRate);
    int value = analogRead(kAudioPin);
    if (value < 0) value = 2048;
    samples[count++] = static_cast<int16_t>(value);
    if (count == kBlock) {
      processSamples(samples, count);
      count = 0;
    }
    if (index % (kSampleRate / 2) == 0) {
      vTaskDelay(1);
      base = next = esp_timer_get_time();
      index = 0;
    }
    if (esp_timer_get_time() - next > 10000) {
      base = next = esp_timer_get_time();
      index = 0;
    }
  }
}

void NavtexService::processSamples(const int16_t* samples, size_t count) {
  if (!active_ || !samples || !decoderMutex_) return;
  if (xSemaphoreTake(decoderMutex_, 0) != pdTRUE) return;
  if (active_) {
    demodulator_.process(samples, count);
    for (size_t i = 0; i < count; ++i) {
      const float raw = static_cast<float>(samples[i]);
      dc_ += (raw - dc_) * 0.001f;
    }
  }
  xSemaphoreGive(decoderMutex_);
}

void NavtexService::onSoft(void* context, float value) {
  if (context) static_cast<NavtexService*>(context)->decoder_.sample(value);
}

void NavtexService::onDecodedChar(void* context, char c) {
  if (context) static_cast<NavtexService*>(context)->appendChar(c);
}

void NavtexService::appendChar(char c) {
  // The shared text layout wraps on spaces; keep SITOR-B line breaks readable.
  if (c == '\n' || c == '\r') c = ' ';
  size_t n = strlen(shownText_);
  if (n >= TEXT_MAX) {
    memmove(shownText_, shownText_ + 1, TEXT_MAX - 1);
    n = TEXT_MAX - 1;
  }
  shownText_[n] = c;
  shownText_[n + 1] = 0;
}

void NavtexService::clearText() {
  if (!decoderMutex_) { shownText_[0] = 0; return; }
  xSemaphoreTake(decoderMutex_, portMAX_DELAY);
  shownText_[0] = 0;
  xSemaphoreGive(decoderMutex_);
}

void NavtexService::resetDecoder() {
  if (!decoderMutex_) return;
  xSemaphoreTake(decoderMutex_, portMAX_DELAY);
  demodulator_.reset();
  decoder_.reset();
  shownText_[0] = 0;
  xSemaphoreGive(decoderMutex_);
}

void NavtexService::update() {
  if (!active_ || millis() - lastUiMs_ < 100) return;
  lastUiMs_ = millis();
}

bool NavtexService::signal() const { return active_ && demodulator_.locked(); }
bool NavtexService::synced() const { return active_ && decoder_.synced(); }
bool NavtexService::inverted() const { return decoder_.inverted(); }
navtex::Header NavtexService::header() const { return decoder_.header(); }
