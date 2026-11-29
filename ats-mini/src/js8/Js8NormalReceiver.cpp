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
  return result.softBitsReady;
}
