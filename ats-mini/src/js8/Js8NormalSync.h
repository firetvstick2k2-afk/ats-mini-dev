#pragma once

#include <stddef.h>
#include <stdint.h>

class Js8NormalSync {
public:
  static constexpr uint32_t kSampleRate = 4000;
  static constexpr size_t kSymbolSamples = 640;
  static constexpr size_t kFrameSymbols = 79;
  static constexpr size_t kFrameSamples = kSymbolSamples * kFrameSymbols;
  static constexpr float kToneSpacingHz = 6.25f;
  static constexpr uint8_t kSyncSymbols = 21;

  struct Result {
    bool evaluated = false;
    uint8_t matchedPilots = 0;
    float meanExpectedToBest = 0.0f;
    float meanExpectedToTotal = 0.0f;
    float minimumExpectedToBest = 0.0f;
    float meanPilotEnergy = 0.0f;
  };

  // Pilot metric only; it does not decode payload bits or validate a CRC.
  static bool evaluate(const int16_t* samples, size_t sampleCount,
                       size_t frameStart, float firstToneHz,
                       float frequencyOffsetHz, Result& result);
};
