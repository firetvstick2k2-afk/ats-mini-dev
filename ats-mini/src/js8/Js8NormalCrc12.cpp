#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8NormalCrc12.h"

bool Js8NormalCrc12::compute(const uint8_t* payloadBits, size_t bitCount,
                             uint16_t& crcOut) {
  crcOut = 0;
  if (!payloadBits || bitCount != kPayloadBits) return false;
  for (size_t i = 0; i < kPayloadBits; ++i)
    if (payloadBits[i] > 1) return false;

  // JS8 packs the 75 payload bits MSB-first into an 11-byte block.
  // Its remaining 13 padding bits are zero. Boost's augmented CRC update
  // performs the polynomial division directly over that 88-bit block.
  uint16_t crc = 0;
  for (size_t i = 0; i < 88; ++i) {
    const uint8_t inputBit = i < kPayloadBits ? payloadBits[i] : 0;
    const bool topBit = (crc & 0x0800u) != 0;
    crc = static_cast<uint16_t>(((crc << 1) | inputBit) & 0x0FFFu);
    if (topBit) crc ^= 0x0C06u;
  }
  crcOut = static_cast<uint16_t>(crc ^ 42u);
  return true;
}

bool Js8NormalCrc12::extractAndVerify(const uint8_t* codewordBits,
                                     size_t bitCount,
                                     uint8_t payloadOut[kPayloadBits],
                                     uint8_t& flagsOut) {
  flagsOut = 0;
  if (!codewordBits || !payloadOut || bitCount != kCodewordBits) return false;
  for (size_t i = 0; i < kCodewordBits; ++i)
    if (codewordBits[i] > 1) return false;

  // The systematic JS8 codeword carries the 87 information bits in
  // channel positions 87..173: 75 payload bits followed by 12 CRC bits.
  uint16_t receivedCrc = 0;
  for (size_t i = 0; i < kPayloadBits; ++i)
    payloadOut[i] = codewordBits[87u + i];
  for (size_t i = 0; i < 12; ++i)
    receivedCrc = static_cast<uint16_t>(
        (receivedCrc << 1) | codewordBits[87u + kPayloadBits + i]);

  uint16_t calculatedCrc = 0;
  if (!compute(payloadOut, kPayloadBits, calculatedCrc) ||
      calculatedCrc != receivedCrc) {
    for (size_t i = 0; i < kPayloadBits; ++i) payloadOut[i] = 0;
    return false;
  }

  flagsOut = static_cast<uint8_t>(
      (payloadOut[72] << 2) | (payloadOut[73] << 1) | payloadOut[74]);
  return true;
}

#endif // ATS_ENABLE_JS8_NORMAL
