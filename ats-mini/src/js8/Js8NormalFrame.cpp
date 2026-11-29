#include "Js8NormalFrame.h"

#include <math.h>
#include <string.h>

namespace {
constexpr char kJs8Alphabet[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-+";
static_assert(sizeof(kJs8Alphabet) == 65, "JS8 alphabet must contain 64 symbols");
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

  for (size_t symbol = 0; symbol < kTextSymbols; ++symbol) {
    const size_t firstBit = symbol * 6u;
    uint8_t value = 0;
    for (size_t bit = 0; bit < 6; ++bit)
      value = static_cast<uint8_t>((value << 1) |
                                   result.payloadBits[firstBit + bit]);
    result.encodedText[symbol] = kJs8Alphabet[value];
  }
  result.encodedText[kTextSymbols] = '\0';
  return true;
}
