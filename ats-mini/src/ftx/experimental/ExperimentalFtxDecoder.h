#pragma once

#include <Arduino.h>
#include <time.h>

// Load the namespaced Amberwave declarations before the monitor uses them.
#include "ExperimentalSymbols.h"
#include "ft8/decode.h"
#include "fft/kiss_fftr.h"
#include "common/ExperimentalMonitor.h"

enum class ExperimentalFtxMode : uint8_t { FT8 = 0, FT4 = 1 };

struct ExperimentalFtxDecodedMessage {
  char text[FTX_MAX_MESSAGE_LENGTH + 1] = {};
  float audioFrequencyHz = 0.0f;
  float snrDb = -30.0f;
  uint16_t syncScore = 0;
  int ldpcErrors = 0;
  time_t slotUtc = 0;
  float slotOffsetSeconds = 0.0f;
  bool utcValid = false;
};

// Isolated Amberwave-based DSP engine. It consumes the same caller-supplied
// 4 kHz sample stream as FtxDecoder but owns a separate monitor and FFT state.
class ExperimentalFtxDecoder {
public:
  static constexpr uint32_t kSampleRate = 4000;
  static constexpr size_t kMaxResults = 8;

  bool begin(ExperimentalFtxMode mode, float minAudioHz = 250.0f, float maxAudioHz = 1750.0f);
  void end();
  bool startSlot(time_t utcSlotStart, bool utcValid = true);
  void pushSamples(const int16_t* samples, size_t count);
  bool slotReady() const { return slotReady_; }
  size_t decodeSlot();
  bool copyWaterfall(uint8_t* out, uint16_t maxRows, uint16_t outBins, uint16_t& rows, uint16_t& bins) const;
  size_t resultCount() const { return resultCount_; }
  const ExperimentalFtxDecodedMessage& result(size_t index) const { return results_[index < resultCount_ ? index : 0]; }
  uint32_t samplesPerSymbol() const { return static_cast<uint32_t>(monitor_.block_size); }
  uint32_t symbolsCollected() const { return static_cast<uint32_t>(monitor_.wf.num_blocks); }
  float maxMagnitudeDb() const { return monitor_.max_mag; }
  size_t pendingFrameSamples() const { return frameFill_; }
  int waterfallBlocks() const { return monitor_.wf.num_blocks; }
  int waterfallMaxBlocks() const { return monitor_.wf.max_blocks; }
  int fftBlockSize() const { return monitor_.block_size; }
  bool initialized() const { return initialized_; }
  bool collecting() const { return collecting_; }

private:
  static bool lookupHash(ftx_callsign_hash_type_t, uint32_t, char*);
  static void saveHash(const char*, uint32_t);

  experimental_monitor_t monitor_{};
  ExperimentalFtxDecodedMessage results_[kMaxResults]{};
  ExperimentalFtxMode mode_ = ExperimentalFtxMode::FT8;
  float minAudioHz_ = 250.0f;
  float dcEstimate_ = 2048.0f;
  float frame_[640]{};
  size_t frameFill_ = 0;
  size_t resultCount_ = 0;
  time_t slotUtc_ = 0;
  bool slotUtcValid_ = false;
  bool initialized_ = false;
  bool collecting_ = false;
  bool slotReady_ = false;
};
