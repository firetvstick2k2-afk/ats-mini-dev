#include "Js8NormalCrc12.h"

bool Js8NormalCrc12::compute(const uint8_t* payloadBits, size_t bitCount,
                             uint16_t& crcOut) {
  crcOut = 0;
  if (!payloadBits || bitCount != kPayloadBits) return false;
  for (size_t i = 0; i < kPayloadBits; ++i)
    if (payloadBits[i] > 1) return false;

  // JS8 uses the 12-bit polynomial 0xC06, zero initial state, 13
  // trailing zero bits in an 88-bit CRC input block, then XOR-out 42.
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

  // The JS8 LDPC column order leaves the 87 information bits in the
  // final 87 channel positions. The first 75 are payload; the final 12
  // are the transmitted CRC.
  uint16_t receivedCrc = 0;
  for (size_t i = 0; i < kPayloadBits; ++i)
    payloadOut[i] = codewordBits[87u + i];
  for (size_t i = 0; i < 12; ++i)
    receivedCrc = static_cast<uint16_t>(
        (receivedCrc << 1) | codewordBits[87u + kPayloadBits + i]);

  uint16_t calculatedCrc = 0;
  if (!compute(payloadOut, kPayloadBits, calculatedCrc) ||
      calculatedCrc != receivedCrc) return false;

  flagsOut = static_cast<uint8_t>(
      (payloadOut[72] << 2) | (payloadOut[73] << 1) | payloadOut[74]);
  return true;
}
