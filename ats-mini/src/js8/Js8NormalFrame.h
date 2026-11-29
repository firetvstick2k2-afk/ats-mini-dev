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
    bool callsignAvailable = false;
    char callsign[12]{};
    uint16_t value16 = 0;
    uint16_t grid15 = 0;
    uint8_t heartbeatCode3 = 0;
    bool isCq = false;
    bool gridAvailable = false;
    char grid[5]{};
  };

  struct CompoundFields {
    // Keep this 50-bit field raw: compound-directed frames carry a base
    // callsign plus a separate 4-character prefix/suffix representation.
    // The heartbeat 50-bit full-compound-call decoder is not applicable here.
    uint64_t packedCallsign50 = 0;
    uint16_t value16 = 0;
    uint8_t compoundCode3 = 0;
    bool isDirected = false;
  };

  struct Result {
    bool crcValid = false;
    bool fecApplied = false;
    bool heartbeatFieldsAvailable = false;
    bool compoundFieldsAvailable = false;
    uint8_t flags = 0;
    FrameType frameType = FrameType::Unknown;
    HeartbeatFields heartbeat{};
    CompoundFields compound{};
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

  // Converts the 15-bit four-character Maidenhead grid value. Values outside
  // 0..32399 are reserved and are not rendered as a locator.
  static bool decodeMaidenhead4(uint16_t value, char grid[5]);
  static bool encodeMaidenhead4(const char grid[4], uint16_t& value);

  // Decodes the 50-bit mixed-radix compound callsign field into its compact
  // printable form. Returns false for values outside the representable range.
  static bool decodeCompoundCallsign50(uint64_t packed, char callsign[12]);

  // Extracts the shared 3+50+16+3 compound-frame envelope. The 16-bit
  // value and trailing 3 bits remain raw; their meaning depends on frame type.
  static bool extractCompoundFrame(const uint8_t messageBits[72],
                                   CompoundFields& fields);

  // Extracts the documented heartbeat field boundaries and decodes a standard
  // four-character grid when the 15-bit value is in the regular grid range.
  static bool extractHeartbeat(const uint8_t messageBits[72],
                               HeartbeatFields& fields);
};
