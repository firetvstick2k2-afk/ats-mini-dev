#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8NormalAcquire.h"

#include <math.h>

bool Js8NormalAcquire::search(const int16_t* samples, size_t sampleCount,
                              const Search& cfg, Result& result) {
  result = Result{};
  if (!samples || !cfg.startStep || !cfg.maxCandidates ||
      !isfinite(cfg.firstToneHz) || !isfinite(cfg.minFrequencyOffsetHz) ||
      !isfinite(cfg.maxFrequencyOffsetHz) || !isfinite(cfg.frequencyStepHz) ||
      cfg.frequencyStepHz <= 0.0f ||
      cfg.maxFrequencyOffsetHz < cfg.minFrequencyOffsetHz ||
      cfg.lastStart < cfg.firstStart ||
      cfg.minimumMatchedPilots > Js8NormalSync::kSyncSymbols ||
      cfg.minimumMeanExpectedToBest < 0.0f ||
      cfg.minimumMeanExpectedToBest > 1.0f) return false;

  float bestScore = -1.0f;
  size_t start = cfg.firstStart;
  while (start <= cfg.lastStart &&
         result.candidatesEvaluated < cfg.maxCandidates) {
    float offset = cfg.minFrequencyOffsetHz;
    while (offset <= cfg.maxFrequencyOffsetHz + cfg.frequencyStepHz * 0.001f &&
           result.candidatesEvaluated < cfg.maxCandidates) {
      ++result.candidatesEvaluated;
      if (start <= sampleCount &&
          sampleCount - start >= Js8NormalSync::kFrameSamples) {
        const float lowest = cfg.firstToneHz + offset;
        const float highest = lowest + 7.0f * Js8NormalSync::kToneSpacingHz;
        if (lowest > 0.0f && highest < Js8NormalSync::kSampleRate * 0.5f) {
          Js8NormalSync::Result metric{};
          if (Js8NormalSync::evaluate(samples, sampleCount, start,
                                      cfg.firstToneHz, offset, metric)) {
            // Rank pilot agreement first; energy concentration breaks ties.
            const float score =
                static_cast<float>(metric.matchedPilots) * 2.0f +
                metric.meanExpectedToBest + metric.meanExpectedToTotal;
            if (score > bestScore) {
              bestScore = score;
              result.candidateFound = true;
              result.frameStart = start;
              result.frequencyOffsetHz = offset;
              result.sync = metric;
            }
          }
        }
      }
      offset += cfg.frequencyStepHz;
    }
    if (cfg.lastStart - start < cfg.startStep) break;
    start += cfg.startStep;
  }

  result.syncCandidate = result.candidateFound &&
      result.sync.matchedPilots >= cfg.minimumMatchedPilots &&
      result.sync.meanExpectedToBest >= cfg.minimumMeanExpectedToBest;
  return result.candidateFound;
}

#endif // ATS_ENABLE_JS8_NORMAL
