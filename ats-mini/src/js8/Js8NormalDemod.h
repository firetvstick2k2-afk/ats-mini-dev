#pragma once

#include "Js8NormalSync.h"
#include <stdint.h>

class Js8NormalDemod {
public:
  static constexpr size_t kCodewordBits = 174;
  static constexpr size_t kDataSymbols = 58;

  struct Result {
    bool evaluated = false;
    uint8_t dataSymbols = 0;
    float meanAbsLlr = 0.0f;
    float totalToneEnergy = 0.0f;
  };

  // Positive LLR favors bit zero; negative LLR favors bit one.
  // NORMAL's 58 data symbols are converted to 174 soft bits.
  static bool demodulate(const int16_t* samples, size_t sampleCount,
                         size_t frameStart, float firstToneHz,
                         float frequencyOffsetHz, float llrOut[kCodewordBits],
                         Result& result);
};
