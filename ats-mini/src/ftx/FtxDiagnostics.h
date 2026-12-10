#pragma once

#include <Arduino.h>
#include <stdarg.h>
#include <esp_heap_caps.h>

// ATS Mini Dev adapter for Mini OS FTX diagnostics.
// Keep decoder diagnostics independent from Mini OS storage/LittleFS services.
namespace BootDiagnostics {
inline void write(const char* message) {
  if (message) Serial.println(message);
}
inline void printf(const char* format, ...) {
  if (!format) return;
  char buffer[512];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  Serial.println(buffer);
}
inline void memory(const char* stage) {
  const uint32_t internalFree = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  const uint32_t internalLargest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  const uint32_t internalMinimum = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  const uint32_t psramFree = heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  const uint32_t psramLargest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  const uint32_t psramMinimum = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  printf("[MEM][%s] internal_free=%u internal_largest=%u internal_min_free=%u psram_free=%u psram_largest=%u psram_min_free=%u",
    stage ? stage : "unknown",
    static_cast<unsigned>(internalFree), static_cast<unsigned>(internalLargest),
    static_cast<unsigned>(internalMinimum), static_cast<unsigned>(psramFree),
    static_cast<unsigned>(psramLargest), static_cast<unsigned>(psramMinimum));
}
} // namespace BootDiagnostics
