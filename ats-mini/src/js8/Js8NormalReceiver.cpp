#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8NormalReceiver.h"

bool Js8NormalReceiver::receive(const int16_t* slotSamples, size_t sampleCount,
                                const Js8NormalAcquire::Search& search,
                                Result& result) {
  result = Result{};
  if (!slotSamples || sampleCount < Js8NormalSync::kFrameSamples) return false;

  if (!Js8NormalAcquire::search(slotSamples, sampleCount, search,
                                result.acquisition)) return true;
  result.candidateFound = result.acquisition.candidateFound;
  result.synchronized = result.acquisition.syncCandidate;
  if (!result.synchronized) return true;

  result.softBitsReady = Js8NormalDemod::demodulate(
      slotSamples, sampleCount, result.acquisition.frameStart,
      search.firstToneHz, result.acquisition.frequencyOffsetHz,
      result.channelLlr, result.demodulation);
  if (!result.softBitsReady) return false;

  // This is a CRC-gated hard-decision attempt only. It does not provide
  // LDPC error correction; frames with hard-decision bit errors are rejected.
  result.hardDecisionFrameChecked = Js8NormalFrame::decodeHardDecision(
      result.channelLlr, Js8NormalDemod::kCodewordBits,
      result.hardDecisionFrame);
  return result.hardDecisionFrameChecked;
}

#endif // ATS_ENABLE_JS8_NORMAL
