#pragma once

#include "Js8NormalCrc12.h"
#include <stddef.h>
#include <stdint.h>

// JS8 NORMAL hard-decision frame extraction.
// This is a no-FEC fallback: it does not correct channel-bit errors.
class Js8NormalFrame {
public:
  static constexpr size_t kTextSymbols = 12;
  static constexpr uint8_t kTxFirst = 0x01;
  static constexpr uint8_t kTxLast = 0x02;
  static constexpr uint8_t kTxData = 0x04;

  enum class FrameType : uint8_t {
    Heartbeat = 0,
    CompoundCallsign = 1,
    CompoundDirected = 2,
    Directed = 3,
    DataHuffman = 4,       // msg72 prefix 10x
    DataCompressed = 6,    // msg72 prefix 11x
    Unknown = 0xFF
  };

  struct HeartbeatFields {
    uint64_t packedCallsign50 = 0;
    uint16_t value16 = 0;
    uint16_t grid15 = 0;
    uint8_t heartbeatCode3 = 0;
    bool isCq = false;
  };

  struct Result {
    bool crcValid = false;
    bool fecApplied = false;
    bool heartbeatFieldsAvailable = false;
    uint8_t flags = 0;
    FrameType frameType = FrameType::Unknown;
    HeartbeatFields heartbeat{};
    uint8_t payloadBits[Js8NormalCrc12::kPayloadBits]{};
    uint8_t messageBits[72]{};
    char encodedText[kTextSymbols + 1]{};
  };

  // Decodes transport bits only. The twelve 6-bit alphabet symbols are a
  // printable representation of msg72, not the final user message text.
  static bool decodeHardDecision(const float* channelLlr, size_t llrCount,
                                 Result& result);

  static FrameType classify(const uint8_t messageBits[72]);
  static bool isValidTransmissionFlags(uint8_t flags);

  // Extracts the documented heartbeat field boundaries without interpreting
  // the callsign alphabet or grid-number mapping.
  static bool extractHeartbeat(const uint8_t messageBits[72],
                               HeartbeatFields& fields);
};
