#pragma once

#include "Js8NormalCrc12.h"
#include <stddef.h>
#include <stdint.h>

// JS8 NORMAL hard-decision frame extraction.
// This is a no-FEC fallback: it does not correct channel-bit errors.
class Js8NormalFrame {
public:
  static constexpr size_t kTextSymbols = 12;

  struct Result {
    bool crcValid = false;
    bool fecApplied = false;
    uint8_t flags = 0;
    uint8_t payloadBits[Js8NormalCrc12::kPayloadBits]{};
    char encodedText[kTextSymbols + 1]{};
  };

  // Converts soft bits to hard decisions using the receiver's convention
  // (positive LLR favors zero), verifies the JS8 CRC, and formats the 72-bit
  // message field as twelve 6-bit JS8 alphabet symbols.
  // Returns false only for invalid input. A CRC failure is a valid no-frame result.
  static bool decodeHardDecision(const float* channelLlr, size_t llrCount,
                                 Result& result);
};
