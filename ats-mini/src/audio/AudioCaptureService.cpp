#include "AudioCaptureService.h"

#include <esp_timer.h>
#include <sys/time.h>
#include <math.h>

bool AudioCaptureService::begin() {
#if defined(LILYGO_SI473X)
  return false; // GPIO11 is the LILYGO SPI MOSI pin, not the ATS Mini audio input.
#else
  if (initialized_) return lifecycleMutex_ != nullptr;
  lifecycleMutex_ = xSemaphoreCreateMutex();
  if (!lifecycleMutex_) return false;
  pinMode(kPin, INPUT);
  initialized_ = true;
  return true;
#endif
}

bool AudioCaptureService::subscribe(void* context, Consumer consumer) {
  if (!initialized_ || !lifecycleMutex_ || !context || !consumer) return false;
  xSemaphoreTake(lifecycleMutex_, portMAX_DELAY);

  bool registered = false;
  portENTER_CRITICAL(&mux_);
  for (size_t i = 0; i < kMaxSubscribers; ++i) {
    if (subscribers_[i].context == context) {
      subscribers_[i].consumer = consumer;
      registered = true;
      break;
    }
  }
  if (!registered) {
    for (size_t i = 0; i < kMaxSubscribers; ++i) {
      if (!subscribers_[i].context) {
        subscribers_[i] = {context, consumer};
        registered = true;
        break;
      }
    }
  }
  portEXIT_CRITICAL(&mux_);

  if (!registered) {
    xSemaphoreGive(lifecycleMutex_);
    return false;
  }

  if (!taskHandle_) {
    TaskHandle_t createdTask = nullptr;
    if (xTaskCreatePinnedToCore(taskEntry, "audio-capture", 4096, this,
                                3, &createdTask, 0) != pdPASS) {
      portENTER_CRITICAL(&mux_);
      for (size_t i = 0; i < kMaxSubscribers; ++i) {
        if (subscribers_[i].context == context) subscribers_[i] = {};
      }
      portEXIT_CRITICAL(&mux_);
      xSemaphoreGive(lifecycleMutex_);
      return false;
    }
    taskHandle_ = createdTask;
    taskRunning_ = true;
  }

  xSemaphoreGive(lifecycleMutex_);
  return true;
}

void AudioCaptureService::unsubscribe(void* context) {
  if (!context || !lifecycleMutex_) return;
  xSemaphoreTake(lifecycleMutex_, portMAX_DELAY);
  portENTER_CRITICAL(&mux_);
  for (size_t i = 0; i < kMaxSubscribers; ++i) {
    if (subscribers_[i].context == context) subscribers_[i] = {};
  }
  portEXIT_CRITICAL(&mux_);
  xSemaphoreGive(lifecycleMutex_);
}

size_t AudioCaptureService::snapshotSubscribers(Subscriber* out, size_t capacity) {
  size_t count = 0;
  portENTER_CRITICAL(&mux_);
  for (size_t i = 0; i < kMaxSubscribers && count < capacity; ++i) {
    if (subscribers_[i].context && subscribers_[i].consumer) out[count++] = subscribers_[i];
  }
  portEXIT_CRITICAL(&mux_);
  return count;
}

void AudioCaptureService::taskEntry(void* arg) {
  static_cast<AudioCaptureService*>(arg)->sampleTask();
}

void AudioCaptureService::sampleTask() {
  int16_t samples[kBlockSamples];
  size_t count = 0;
  int64_t base = 0, next = 0;
  uint64_t index = 0;

  for (;;) {
    Subscriber active[kMaxSubscribers]{};
    if (snapshotSubscribers(active, kMaxSubscribers) == 0) {
      count = 0;
      base = next = 0;
      index = 0;
      vTaskDelay(pdMS_TO_TICKS(25));

      // Serialize task shutdown with subscribe(): a new consumer either
      // keeps this worker alive or starts a fresh worker after this one exits.
      if (lifecycleMutex_ && xSemaphoreTake(lifecycleMutex_, portMAX_DELAY) == pdTRUE) {
        const bool stillUnused = snapshotSubscribers(active, kMaxSubscribers) == 0;
        if (stillUnused) {
          taskHandle_ = nullptr;
          taskRunning_ = false;
          xSemaphoreGive(lifecycleMutex_);
          vTaskDelete(nullptr);
          return;
        }
        xSemaphoreGive(lifecycleMutex_);
      }
      continue;
    }

    if (!base) {
      base = next = esp_timer_get_time();
      index = 0;
    }
    while (esp_timer_get_time() < next) taskYIELD();

    ++index;
    next = base + static_cast<int64_t>(index * 1000000ULL / kSampleRate);
    int value = analogRead(kPin);
    if (value < 0) value = 2048;
    samples[count++] = static_cast<int16_t>(value);

    if (count >= kBlockSamples) {
      timeval wallTime{};
      gettimeofday(&wallTime, nullptr);
      const int64_t utcEndMicros = static_cast<int64_t>(wallTime.tv_sec) * 1000000LL + wallTime.tv_usec;
      const int64_t utcStartMicros = utcEndMicros -
        static_cast<int64_t>((count - 1) * 1000000ULL / kSampleRate);
      const size_t consumers = snapshotSubscribers(active, kMaxSubscribers);
      for (size_t i = 0; i < consumers; ++i) {
        active[i].consumer(active[i].context, samples, count, utcStartMicros);
      }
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

AudioCaptureService& sharedAudioCapture() {
  static AudioCaptureService capture;
  return capture;
}
