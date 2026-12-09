#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8NormalDemod.h"

#include <math.h>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr uint8_t kDataStarts[2] = {7, 43};

float toneEnergy(const int16_t* samples, size_t count, float frequencyHz) {
  const float omega = 2.0f * kPi * frequencyHz / Js8NormalSync::kSampleRate;
  const float coefficient = 2.0f * cosf(omega);
  float mean = 0.0f;
  for (size_t i = 0; i < count; ++i) mean += samples[i];
  mean /= static_cast<float>(count);
  float q1 = 0.0f, q2 = 0.0f;
  for (size_t i = 0; i < count; ++i) {
    const float centered = static_cast<float>(samples[i]) - mean;
    const float q0 = centered + coefficient * q1 - q2;
    q2 = q1;
    q1 = q0;
  }
  const float value = q1 * q1 + q2 * q2 - coefficient * q1 * q2;
  return value > 0.0f ? value : 0.0f;
}
}

bool Js8NormalDemod::demodulate(const int16_t* samples, size_t sampleCount,
                                size_t frameStart, float firstToneHz,
                                float frequencyOffsetHz, float llrOut[kCodewordBits],
                                Result& result) {
  result = Result{};
  if (!samples || !llrOut || frameStart > sampleCount ||
      sampleCount - frameStart < Js8NormalSync::kFrameSamples ||
      !isfinite(firstToneHz) || !isfinite(frequencyOffsetHz)) return false;

  const float lowestHz = firstToneHz + frequencyOffsetHz;
  const float highestHz = lowestHz + 7.0f * Js8NormalSync::kToneSpacingHz;
  if (lowestHz <= 0.0f || highestHz >= Js8NormalSync::kSampleRate * 0.5f)
    return false;

  float magnitudeSum = 0.0f;
  float energySum = 0.0f;
  for (uint8_t block = 0; block < 2; ++block) {
    for (uint8_t symbolInBlock = 0; symbolInBlock < 29; ++symbolInBlock) {
      const uint8_t symbol = static_cast<uint8_t>(kDataStarts[block] + symbolInBlock);
      const int16_t* symbolSamples = samples + frameStart +
          static_cast<size_t>(symbol) * Js8NormalSync::kSymbolSamples;
      float energy[8]{};
      for (uint8_t tone = 0; tone < 8; ++tone) {
        energy[tone] = toneEnergy(symbolSamples, Js8NormalSync::kSymbolSamples,
            lowestHz + static_cast<float>(tone) * Js8NormalSync::kToneSpacingHz);
        energySum += energy[tone];
      }

      const size_t out = static_cast<size_t>(block) * 87u +
                         static_cast<size_t>(symbolInBlock) * 3u;
      for (uint8_t bit = 0; bit < 3; ++bit) {
        const uint8_t mask = static_cast<uint8_t>(1u << (2u - bit));
        float bestZero = 0.0f, bestOne = 0.0f;
        for (uint8_t tone = 0; tone < 8; ++tone) {
          if ((tone & mask) == 0) {
            if (energy[tone] > bestZero) bestZero = energy[tone];
          } else if (energy[tone] > bestOne) {
            bestOne = energy[tone];
          }
        }
        const float llr = logf(bestZero + 1.0f) - logf(bestOne + 1.0f);
        llrOut[out + bit] = llr;
        magnitudeSum += fabsf(llr);
      }
    }
  }
  result.evaluated = true;
  result.dataSymbols = static_cast<uint8_t>(kDataSymbols);
  result.meanAbsLlr = magnitudeSum / static_cast<float>(kCodewordBits);
  result.totalToneEnergy = energySum;
  return true;
}

#endif // ATS_ENABLE_JS8_NORMAL
