#include "WefaxService.h"

#include <Preferences.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <math.h>
#include <new>
#include <string.h>

namespace {
constexpr uint8_t kCommandStart = 1;
constexpr uint8_t kCommandStop = 2;
constexpr uint8_t kCommandClear = 4;
constexpr size_t kAudioBlock = 30; // 5 ms at 6 kHz
constexpr uint32_t kTaskStackBytes = 8192;
}

bool WefaxService::allocate() {
  if (initialized_) return true;
  static bool preferencesLoaded = false;
  if (!preferencesLoaded) {
    Preferences preferences;
    if (preferences.begin("wefax", true)) {
      slantPpm_.store(preferences.getShort("ppm", 0));
      preferences.end();
    }
    preferencesLoaded = true;
  }

  decoderMutex_ = xSemaphoreCreateMutex();
  rowMutex_ = xSemaphoreCreateMutex();
  workerStopped_ = xSemaphoreCreateBinary();
  decoder_ = static_cast<wefax::Decoder*>(
    heap_caps_malloc(sizeof(wefax::Decoder), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  rowBuffer_ = static_cast<uint8_t*>(heap_caps_malloc(
    static_cast<size_t>(kRowsKept) * wefax::WIDTH, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!decoderMutex_ || !rowMutex_ || !workerStopped_ || !decoder_ || !rowBuffer_) {
    if (decoder_) heap_caps_free(decoder_);
    if (rowBuffer_) heap_caps_free(rowBuffer_);
    if (decoderMutex_) vSemaphoreDelete(decoderMutex_);
    if (rowMutex_) vSemaphoreDelete(rowMutex_);
    if (workerStopped_) vSemaphoreDelete(workerStopped_);
    decoder_ = nullptr; rowBuffer_ = nullptr;
    decoderMutex_ = rowMutex_ = workerStopped_ = nullptr;
    return false;
  }

  decoder_ = new (decoder_) wefax::Decoder();
  decoder_->begin();
  decoder_->ctx = this;
  decoder_->onStart = onStart;
  decoder_->onRow = onRow;
  decoder_->onEnd = onEnd;
  stopRequested_.store(false);
  if (xTaskCreatePinnedToCore(taskEntry, "wefax-6k-capture", kTaskStackBytes,
                              this, 3, &task_, 0) != pdPASS) {
    heap_caps_free(decoder_); decoder_ = nullptr;
    heap_caps_free(rowBuffer_); rowBuffer_ = nullptr;
    vSemaphoreDelete(decoderMutex_); decoderMutex_ = nullptr;
    vSemaphoreDelete(rowMutex_); rowMutex_ = nullptr;
    vSemaphoreDelete(workerStopped_); workerStopped_ = nullptr;
    task_ = nullptr;
    return false;
  }
  initialized_ = true;
  return true;
}

bool WefaxService::enter() {
#if defined(LILYGO_SI473X)
  return false; // GPIO11 is SPI MOSI on this hardware profile.
#else
  exit();
  if (!allocate()) return false;
  xSemaphoreTake(decoderMutex_, portMAX_DELAY);
  decoder_->reset();
  decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
  xSemaphoreTake(rowMutex_, portMAX_DELAY);
  totalRows_ = oldestRow_ = 0;
  status_ = WefaxStatus{};
  xSemaphoreGive(rowMutex_);
  commands_.store(0);
  xSemaphoreGive(decoderMutex_);
  active_.store(true);
  return true;
#endif
}

void WefaxService::exit() {
  active_.store(false);
  if (!initialized_ && !task_) return;
  stopRequested_.store(true);
  if (task_ && workerStopped_) {
    if (xSemaphoreTake(workerStopped_, portMAX_DELAY) == pdTRUE)
      task_ = nullptr;
  }
  if (decoderMutex_) {
    xSemaphoreTake(decoderMutex_, portMAX_DELAY);
    if (decoder_) decoder_->stopNow();
    xSemaphoreGive(decoderMutex_);
  }
  if (decoder_) { heap_caps_free(decoder_); decoder_ = nullptr; }
  if (rowBuffer_) { heap_caps_free(rowBuffer_); rowBuffer_ = nullptr; }
  if (decoderMutex_) { vSemaphoreDelete(decoderMutex_); decoderMutex_ = nullptr; }
  if (rowMutex_) { vSemaphoreDelete(rowMutex_); rowMutex_ = nullptr; }
  if (workerStopped_) { vSemaphoreDelete(workerStopped_); workerStopped_ = nullptr; }
  commands_.store(0);
  totalRows_ = oldestRow_ = 0;
  status_ = WefaxStatus{};
  initialized_ = false;
  stopRequested_.store(false);
}

void WefaxService::taskEntry(void* context) {
  static_cast<WefaxService*>(context)->captureTask();
}

void WefaxService::captureTask() {
  int16_t samples[kAudioBlock];
  size_t count = 0;
  int64_t base = 0, next = 0;
  uint64_t index = 0;

  pinMode(kAudioPin, INPUT);
  for (;;) {
    if (stopRequested_.load()) {
      if (workerStopped_) xSemaphoreGive(workerStopped_);
      vTaskDelete(nullptr);
      return;
    }
    if (!active_.load()) {
      count = 0;
      base = next = 0;
      index = 0;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    if (!base) {
      base = next = esp_timer_get_time();
      index = 0;
    }
    while (esp_timer_get_time() < next) taskYIELD();
    ++index;
    next = base + static_cast<int64_t>(index * 1000000ULL / kSampleRate);
    int value = analogRead(kAudioPin);
    if (value < 0) value = 2048;
    samples[count++] = static_cast<int16_t>(value);

    if (count == kAudioBlock) {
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

void WefaxService::processSamples(const int16_t* samples, size_t count) {
  if (!active_.load() || !samples || !decoderMutex_) return;
  xSemaphoreTake(decoderMutex_, portMAX_DELAY);
  if (!active_.load()) {
    xSemaphoreGive(decoderMutex_);
    return;
  }
  const uint8_t commands = commands_.exchange(0);
  if (commands & kCommandStop) decoder_->stopNow();
  if (commands & kCommandClear) {
    decoder_->stopNow();
    decoder_->reset();
    xSemaphoreTake(rowMutex_, portMAX_DELAY);
    totalRows_ = oldestRow_ = 0;
    xSemaphoreGive(rowMutex_);
  }
  if (commands & kCommandStart) decoder_->startNow();
  decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
  decoder_->process(samples, count);
  publish();
  xSemaphoreGive(decoderMutex_);
}

void WefaxService::onStart(void* context) {
  auto* self = static_cast<WefaxService*>(context);
  if (!self || !self->rowMutex_) return;
  xSemaphoreTake(self->rowMutex_, portMAX_DELAY);
  self->status_.revision = self->decoder_->revision();
  xSemaphoreGive(self->rowMutex_);
}

void WefaxService::onRow(void* context, const uint8_t* grey) {
  auto* self = static_cast<WefaxService*>(context);
  if (!self || !grey || !self->rowBuffer_ || !self->rowMutex_) return;
  xSemaphoreTake(self->rowMutex_, portMAX_DELAY);
  memcpy(self->rowBuffer_ + static_cast<size_t>(self->totalRows_ % kRowsKept) * wefax::WIDTH,
         grey, wefax::WIDTH);
  ++self->totalRows_;
  self->oldestRow_ = self->totalRows_ > kRowsKept ? self->totalRows_ - kRowsKept : 0;
  xSemaphoreGive(self->rowMutex_);
}

void WefaxService::onEnd(void*, int) {}

void WefaxService::publish() {
  xSemaphoreTake(rowMutex_, portMAX_DELAY);
  status_.active = active_.load();
  status_.state = static_cast<uint8_t>(decoder_->state());
  status_.ppm = static_cast<int16_t>(slantPpm_.load());
  status_.hasMeasured = decoder_->hasMeasured();
  status_.measured = status_.hasMeasured ? static_cast<int16_t>(lroundf(decoder_->measuredPpm())) : 0;
  status_.offsetHz = static_cast<int16_t>(lroundf(decoder_->offsetHz()));
  status_.revision = decoder_->revision();
  status_.totalRows = totalRows_;
  status_.oldestRow = oldestRow_;
  xSemaphoreGive(rowMutex_);
}

void WefaxService::start() { if (active_.load()) commands_.fetch_or(kCommandStart); }
void WefaxService::stop() { if (active_.load()) commands_.fetch_or(kCommandStop); }
void WefaxService::clear() { if (active_.load()) commands_.fetch_or(kCommandClear); }

void WefaxService::setSlantPpm(int ppm) {
  if (ppm > static_cast<int>(wefax::MAX_PPM)) ppm = static_cast<int>(wefax::MAX_PPM);
  if (ppm < -static_cast<int>(wefax::MAX_PPM)) ppm = -static_cast<int>(wefax::MAX_PPM);
  slantPpm_.store(ppm);
  Preferences preferences;
  if (preferences.begin("wefax", false)) {
    preferences.putShort("ppm", static_cast<int16_t>(ppm));
    preferences.end();
  }
}

void WefaxService::getStatus(WefaxStatus& out) {
  if (!rowMutex_) { out = WefaxStatus{}; return; }
  xSemaphoreTake(rowMutex_, portMAX_DELAY);
  out = status_;
  out.active = active_.load();
  out.ppm = static_cast<int16_t>(slantPpm_.load());
  xSemaphoreGive(rowMutex_);
}

bool WefaxService::copyRow(uint32_t rowNumber, uint8_t* out, size_t capacity) {
  if (!out || capacity < wefax::WIDTH || !rowBuffer_ || !rowMutex_) return false;
  xSemaphoreTake(rowMutex_, portMAX_DELAY);
  const bool valid = rowNumber >= oldestRow_ && rowNumber < totalRows_;
  if (valid) memcpy(out, rowBuffer_ + static_cast<size_t>(rowNumber % kRowsKept) * wefax::WIDTH, wefax::WIDTH);
  xSemaphoreGive(rowMutex_);
  return valid;
}

bool WefaxService::copyLatestRows(uint8_t* out, uint16_t maxRows, uint16_t& rows) {
  rows = 0;
  if (!out || !maxRows || !rowBuffer_ || !rowMutex_) return false;
  xSemaphoreTake(rowMutex_, portMAX_DELAY);
  const uint32_t available = totalRows_ - oldestRow_;
  rows = static_cast<uint16_t>(available < maxRows ? available : maxRows);
  const uint32_t first = totalRows_ - rows;
  for (uint16_t i = 0; i < rows; ++i)
    memcpy(out + static_cast<size_t>(i) * wefax::WIDTH,
           rowBuffer_ + static_cast<size_t>((first + i) % kRowsKept) * wefax::WIDTH,
           wefax::WIDTH);
  xSemaphoreGive(rowMutex_);
  return rows != 0;
}

WefaxService& sharedWefaxService() {
  static WefaxService service;
  return service;
}
