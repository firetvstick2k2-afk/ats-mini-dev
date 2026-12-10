#include "WefaxService.h"

#include <Preferences.h>
#include <esp_heap_caps.h>
#include <math.h>
#include <new>
#include <string.h>

namespace {
constexpr uint8_t kCommandStart = 1;
constexpr uint8_t kCommandStop = 2;
constexpr uint8_t kCommandClear = 4;
constexpr UBaseType_t kQueueDepth = 48;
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
  queue_ = xQueueCreate(kQueueDepth, sizeof(AudioChunk));
  rowMutex_ = xSemaphoreCreateMutex();
  decoder_ = static_cast<wefax::Decoder*>(heap_caps_malloc(sizeof(wefax::Decoder), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  rowBuffer_ = static_cast<uint8_t*>(heap_caps_malloc(
    static_cast<size_t>(kRowsKept) * wefax::WIDTH, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!queue_ || !rowMutex_ || !decoder_ || !rowBuffer_) return false;

  decoder_ = new (decoder_) wefax::Decoder();
  decoder_->begin();
  decoder_->ctx = this;
  decoder_->onStart = onStart;
  decoder_->onRow = onRow;
  decoder_->onEnd = onEnd;
  if (xTaskCreatePinnedToCore(taskEntry, "wefax-decoder", kTaskStackBytes,
                              this, 1, &task_, 0) != pdPASS) return false;
  initialized_ = true;
  return true;
}

bool WefaxService::enter(AudioCaptureService& capture) {
#if defined(LILYGO_SI473X)
  (void)capture;
  return false;
#else
  exit();
  if (!allocate() || !capture.begin()) return false;
  capture_ = &capture;
  xQueueReset(queue_);
  previousSample_ = 0;
  havePrevious_ = false;
  nextOutputThirds_ = 0;
  totalRows_ = oldestRow_ = 0;
  commands_.store(kCommandClear);
  decoder_->reset();
  decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
  if (!capture_->subscribe(this, onAudio)) {
    capture_ = nullptr;
    return false;
  }
  active_.store(true);
  return true;
#endif
}

void WefaxService::exit() {
  active_.store(false);
  if (capture_) capture_->unsubscribe(this);
  capture_ = nullptr;
  if (queue_) xQueueReset(queue_);
}

void WefaxService::onAudio(void* context, const int16_t* samples, size_t count, int64_t) {
  auto* self = static_cast<WefaxService*>(context);
  if (!self || !self->active_.load() || !self->queue_ || !samples ||
      count == 0 || count > AudioCaptureService::kBlockSamples) return;
  AudioChunk chunk{};
  memcpy(chunk.samples, samples, count * sizeof(int16_t));
  chunk.count = static_cast<uint8_t>(count);
  // A full queue is a real-time overrun. Drop this block rather than blocking the sampler.
  xQueueSend(self->queue_, &chunk, 0);
}

void WefaxService::taskEntry(void* context) {
  static_cast<WefaxService*>(context)->workerTask();
}

void WefaxService::workerTask() {
  AudioChunk chunk{};
  for (;;) {
    if (xQueueReceive(queue_, &chunk, portMAX_DELAY) != pdTRUE) continue;
    if (!active_.load()) continue;
    const uint8_t commands = commands_.exchange(0);
    if (commands & kCommandStop) decoder_->stopNow();
    if (commands & kCommandClear) {
      decoder_->stopNow();
      decoder_->reset();
      if (rowMutex_) {
        xSemaphoreTake(rowMutex_, portMAX_DELAY);
        totalRows_ = oldestRow_ = 0;
        xSemaphoreGive(rowMutex_);
      }
    }
    if (commands & kCommandStart) decoder_->startNow();
    decoder_->setSlantPpm(static_cast<float>(slantPpm_.load()));
    processAudio(chunk.samples, chunk.count);
    publish();
  }
}

void WefaxService::processAudio(const int16_t* samples, size_t count) {
  // Amberwave's decoder is deliberately kept at its native 6 kHz rate.
  // ATS Mini's shared sampler is 4 kHz; interpolate by the exact 3:2 ratio.
  int16_t output[40];
  size_t produced = 0;
  for (size_t i = 0; i < count; ++i) {
    const int16_t current = samples[i];
    const int64_t currentThirds = static_cast<int64_t>(i) * 3;
    if (!havePrevious_) {
      previousSample_ = current;
      havePrevious_ = true;
      if (nextOutputThirds_ == 0) {
        output[produced++] = current;
        nextOutputThirds_ += 2;
      }
      continue;
    }
    while (nextOutputThirds_ <= currentThirds && produced < sizeof(output) / sizeof(output[0])) {
      const int64_t previousThirds = currentThirds - 3;
      const float fraction = static_cast<float>(nextOutputThirds - previousThirds) / 3.0f;
      const float value = previousSample_ + (current - previousSample_) * fraction;
      output[produced++] = static_cast<int16_t>(lroundf(value));
      nextOutputThirds_ += 2;
    }
    previousSample_ = current;
  }
  // Rebase the output phase at the next block while preserving the 2/3-sample cadence.
  nextOutputThirds_ -= static_cast<int64_t>(count) * 3;
  if (produced) decoder_->process(output, produced);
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
  if (!rowMutex_) return;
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
