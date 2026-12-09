#pragma once

#include <stddef.h>
#include <stdint.h>

// JS8 NORMAL frame CRC-12 helper.
// This is an original implementation of the publicly documented bit-level
// parameters; it contains no JS8Call/WSJT-X source code or lookup tables.
class Js8NormalCrc12 {
public:
  static constexpr size_t kPayloadBits = 75;       // 72 message + 3 flags
  static constexpr size_t kInformationBits = 87;  // payload + CRC-12
  static constexpr size_t kCodewordBits = 174;    // LDPC(174,87)

  // Computes the JS8 CRC over 75 MSB-first bits, followed by 13 zero bits.
  // Returns false for null input, wrong bit count, or non-binary input.
  static bool compute(const uint8_t* payloadBits, size_t bitCount,
                      uint16_t& crcOut);

  // Extracts the 87 information bits from a decoded 174-bit JS8 codeword
  // (information bits occupy channel positions 87..173), verifies CRC-12,
  // and returns the 75-bit payload plus the 3-bit transmission flags.
  static bool extractAndVerify(const uint8_t* codewordBits, size_t bitCount,
                               uint8_t payloadOut[kPayloadBits],
                               uint8_t& flagsOut);
};
