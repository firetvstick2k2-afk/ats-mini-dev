#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8NormalFrame.h"

#include <math.h>

namespace {
constexpr char kJs8Alphabet[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-+";
static_assert(sizeof(kJs8Alphabet) == 65, "JS8 alphabet must contain 64 symbols");

constexpr uint64_t kCompoundCallsign50Limit =
    39ULL * 38ULL * 38ULL * 2ULL * 38ULL * 38ULL * 38ULL * 2ULL *
    38ULL * 38ULL * 38ULL;
constexpr char kCompoundAlphabet38[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /";
constexpr char kCompoundAlphabet39[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@";
static_assert(sizeof(kCompoundAlphabet38) == 39, "Compound alphabet must contain 38 symbols");
static_assert(sizeof(kCompoundAlphabet39) == 40, "Initial compound alphabet must contain 39 symbols");

bool readBitsMsb(const uint8_t* bits, size_t start, size_t count,
                 uint64_t& value) {
  if (!bits || count > 64u || start + count > 72u) return false;
  value = 0;
  for (size_t i = 0; i < count; ++i) {
    const uint8_t bit = bits[start + i];
    if (bit > 1u) return false;
    value = (value << 1) | bit;
  }
  return true;
}
}

Js8NormalFrame::FrameType
Js8NormalFrame::classify(const uint8_t messageBits[72]) {
  if (!messageBits) return FrameType::Unknown;

  // JS8Call frame identifiers are 000..011 for control frames. Data
  // identifiers use only the two most-significant bits: 10x = Huffman,
  // 11x = compressed/JSC. The third bit is payload for data frames.
  for (size_t i = 0; i < 3; ++i) {
    if (messageBits[i] > 1u) return FrameType::Unknown;
  }

  const uint8_t prefix2 =
      static_cast<uint8_t>((messageBits[0] << 1) | messageBits[1]);
  if (messageBits[0] == 1u) {
    return prefix2 == 2u ? FrameType::DataHuffman
                         : FrameType::DataCompressed;
  }

  const uint8_t prefix3 = static_cast<uint8_t>(
      (messageBits[0] << 2) | (messageBits[1] << 1) | messageBits[2]);
  switch (prefix3) {
    case 0: return FrameType::Heartbeat;
    case 1: return FrameType::CompoundCallsign;
    case 2: return FrameType::CompoundDirected;
    case 3: return FrameType::Directed;
    default: return FrameType::Unknown;
  }
}

bool Js8NormalFrame::isValidTransmissionFlags(uint8_t flags) {
  // i3 is a separate 3-bit field: TX_FIRST, TX_LAST, TX_DATA.
  return (flags & static_cast<uint8_t>(~0x07u)) == 0u;
}

bool Js8NormalFrame::decodeMaidenhead4(uint16_t value, char grid[5]) {
  if (!grid) return false;
  grid[0] = '\0';
  if (value >= 32400u) return false;

  // JS8 packs longitude west-positive. Maidenhead field letters run
  // eastward from A, so reverse the packed longitude index when decoding.
  const uint16_t packedLongitudeIndex = value / 180u;
  const uint16_t longitudeIndex =
      static_cast<uint16_t>(179u - packedLongitudeIndex);
  const uint16_t latitudeIndex = value % 180u;
  grid[0] = static_cast<char>('A' + longitudeIndex / 10u);
  grid[1] = static_cast<char>('A' + latitudeIndex / 10u);
  grid[2] = static_cast<char>('0' + longitudeIndex % 10u);
  grid[3] = static_cast<char>('0' + latitudeIndex % 10u);
  grid[4] = '\0';
  return true;
}

bool Js8NormalFrame::encodeMaidenhead4(const char grid[4],
                                       uint16_t& value) {
  value = 0;
  if (!grid) return false;

  const char lonField = grid[0];
  const char latField = grid[1];
  const char lonSquare = grid[2];
  const char latSquare = grid[3];
  if (lonField < 'A' || lonField > 'R' ||
      latField < 'A' || latField > 'R' ||
      lonSquare < '0' || lonSquare > '9' ||
      latSquare < '0' || latSquare > '9') {
    return false;
  }

  const uint16_t longitudeIndex =
      static_cast<uint16_t>((lonField - 'A') * 10 + (lonSquare - '0'));
  const uint16_t latitudeIndex =
      static_cast<uint16_t>((latField - 'A') * 10 + (latSquare - '0'));
  // Inverse of decodeMaidenhead4(): convert east-positive Maidenhead
  // indexing to JS8's west-positive packed longitude indexing.
  const uint16_t packedLongitudeIndex =
      static_cast<uint16_t>(179u - longitudeIndex);
  value = static_cast<uint16_t>(packedLongitudeIndex * 180u + latitudeIndex);
  return value < 32400u;
}

bool Js8NormalFrame::decodeCompoundCallsign50(uint64_t packed,
                                                    char callsign[12]) {
  if (!callsign) return false;
  callsign[0] = '\0';
  if (packed >= kCompoundCallsign50Limit) return false;

  char encoded[11]{};
  for (int position = 10; position >= 0; --position) {
    uint8_t radix = 38u;
    if (position == 0) {
      radix = 39u;
    } else if (position == 3 || position == 7) {
      radix = 2u;
    }

    const uint8_t digit = static_cast<uint8_t>(packed % radix);
    packed /= radix;

    if (position == 3 || position == 7) {
      encoded[position] = digit == 0u ? ' ' : '/';
    } else if (position == 0) {
      encoded[position] = kCompoundAlphabet39[digit];
    } else {
      encoded[position] = kCompoundAlphabet38[digit];
    }
  }

  size_t output = 0;
  for (size_t i = 0; i < sizeof(encoded); ++i) {
    if (encoded[i] != ' ') callsign[output++] = encoded[i];
  }
  callsign[output] = '\0';
  return output != 0u;
}

bool Js8NormalFrame::extractCompoundFrame(const uint8_t messageBits[72],
                                          CompoundFields& fields) {
  fields = CompoundFields{};
  const FrameType type = classify(messageBits);
  if (type != FrameType::CompoundCallsign &&
      type != FrameType::CompoundDirected) {
    return false;
  }

  uint64_t packedCallsign = 0;
  uint64_t value = 0;
  uint64_t code = 0;
  if (!readBitsMsb(messageBits, 3u, 50u, packedCallsign) ||
      !readBitsMsb(messageBits, 53u, 16u, value) ||
      !readBitsMsb(messageBits, 69u, 3u, code)) {
    return false;
  }

  fields.packedCallsign50 = packedCallsign;
  // Do not pass this field through decodeCompoundCallsign50(): the
  // compound-directed grammar uses a base call plus a prefix/suffix field,
  // unlike the full 11-character compound call carried by heartbeats.
  fields.value16 = static_cast<uint16_t>(value);
  fields.compoundCode3 = static_cast<uint8_t>(code);
  fields.isDirected = type == FrameType::CompoundDirected;
  return true;
}

bool Js8NormalFrame::extractHeartbeat(const uint8_t messageBits[72],
                                      HeartbeatFields& fields) {
  fields = HeartbeatFields{};
  if (classify(messageBits) != FrameType::Heartbeat) return false;

  uint64_t packedCallsign = 0;
  uint64_t value = 0;
  uint64_t heartbeatCode = 0;
  if (!readBitsMsb(messageBits, 3u, 50u, packedCallsign) ||
      !readBitsMsb(messageBits, 53u, 16u, value) ||
      !readBitsMsb(messageBits, 69u, 3u, heartbeatCode)) {
    return false;
  }

  fields.packedCallsign50 = packedCallsign;
  fields.callsignAvailable =
      decodeCompoundCallsign50(packedCallsign, fields.callsign);
  fields.value16 = static_cast<uint16_t>(value);
  fields.isCq = (fields.value16 & 0x8000u) != 0u;
  fields.grid15 = static_cast<uint16_t>(fields.value16 & 0x7FFFu);
  fields.gridAvailable = decodeMaidenhead4(fields.grid15, fields.grid);
  fields.heartbeatCode3 = static_cast<uint8_t>(heartbeatCode);
  return true;
}

bool Js8NormalFrame::decodeHardDecision(const float* channelLlr,
                                        size_t llrCount,
                                        Result& result) {
  result = Result{};
  if (!channelLlr || llrCount != Js8NormalCrc12::kCodewordBits) return false;

  uint8_t hardBits[Js8NormalCrc12::kCodewordBits]{};
  for (size_t i = 0; i < llrCount; ++i) {
    if (!isfinite(channelLlr[i])) return false;
    hardBits[i] = channelLlr[i] < 0.0f ? 1u : 0u;
  }

  result.crcValid = Js8NormalCrc12::extractAndVerify(
      hardBits, llrCount, result.payloadBits, result.flags);
  if (!result.crcValid) return true;

  for (size_t i = 0; i < 72; ++i)
    result.messageBits[i] = result.payloadBits[i];

  result.frameType = classify(result.messageBits);
  if (result.frameType == FrameType::Heartbeat) {
    result.heartbeatFieldsAvailable =
        extractHeartbeat(result.messageBits, result.heartbeat);
  } else if (result.frameType == FrameType::CompoundCallsign ||
             result.frameType == FrameType::CompoundDirected) {
    result.compoundFieldsAvailable =
        extractCompoundFrame(result.messageBits, result.compound);
  }

  // Keep the existing alphabet representation for diagnostics and tests.
  // This string is deliberately not exposed as decoded user text.
  for (size_t symbol = 0; symbol < kTextSymbols; ++symbol) {
    const size_t firstBit = symbol * 6u;
    uint8_t value = 0;
    for (size_t bit = 0; bit < 6; ++bit)
      value = static_cast<uint8_t>((value << 1) |
                                   result.messageBits[firstBit + bit]);
    result.encodedText[symbol] = kJs8Alphabet[value];
  }
  result.encodedText[kTextSymbols] = '\0';
  return true;
}

#endif // ATS_ENABLE_JS8_NORMAL
