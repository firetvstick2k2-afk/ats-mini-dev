#pragma once

#include "Js8NormalAcquire.h"
#include "Js8NormalDemod.h"

// Joins JS8 NORMAL acquisition and soft demodulation. It deliberately stops
// before FEC/CRC/message parsing until a legally sourced JS8 code graph exists.
class Js8NormalReceiver {
public:
  struct Result {
    bool candidateFound = false;
    bool synchronized = false;
    bool softBitsReady = false;
    Js8NormalAcquire::Result acquisition{};
    Js8NormalDemod::Result demodulation{};
    float channelLlr[Js8NormalDemod::kCodewordBits]{};
  };

  // slotSamples should contain a continuous JS8 NORMAL waveform window.
  // Returns false only for invalid input; a weak/no-sync slot is a valid result.
  static bool receive(const int16_t* slotSamples, size_t sampleCount,
                      const Js8NormalAcquire::Search& search, Result& result);
};
