#include "ExperimentalFtxDecoder.h"
#include "ft8/encode.h"

#include <math.h>
#include <string.h>

namespace {
constexpr int kCandidateCount = 20;
constexpr int kMinSyncScore = 10;
constexpr int kLdpcIterations = 25;
constexpr int kApMaxErrors = 2;
}

bool ExperimentalFtxDecoder::lookupHash(ftx_callsign_hash_type_t, uint32_t, char*) {
  return false;
}

void ExperimentalFtxDecoder::saveHash(const char*, uint32_t) {
}

bool ExperimentalFtxDecoder::begin(ExperimentalFtxMode mode, float minAudioHz, float maxAudioHz) {
  end();
  if (minAudioHz < 50.0f || maxAudioHz <= minAudioHz ||
      maxAudioHz >= (kSampleRate * 0.5f)) return false;

  mode_ = mode;
  minAudioHz_ = minAudioHz;
  experimental_monitor_config_t cfg{};
  cfg.f_min = minAudioHz;
  cfg.f_max = maxAudioHz;
  cfg.sample_rate = static_cast<int>(kSampleRate);
  cfg.time_osr = 1;
  cfg.freq_osr = 1;
  cfg.protocol = mode == ExperimentalFtxMode::FT4 ? FTX_PROTOCOL_FT4 : FTX_PROTOCOL_FT8;

  monitor_ = {};
  experimental_monitor_init(&monitor_, &cfg);
  if (!monitor_.fft_work || !monitor_.fft_cfg || !monitor_.wf.mag ||
      !monitor_.row_db8 || monitor_.block_size <= 0 ||
      monitor_.block_size > static_cast<int>(sizeof(frame_) / sizeof(frame_[0]))) {
    experimental_monitor_free(&monitor_);
    monitor_ = {};
    return false;
  }

  dcEstimate_ = 2048.0f;
  frameFill_ = resultCount_ = 0;
  slotUtc_ = 0;
  slotUtcValid_ = false;
  collecting_ = slotReady_ = false;
  initialized_ = true;
  return true;
}

void ExperimentalFtxDecoder::end() {
  if (initialized_) experimental_monitor_free(&monitor_);
  monitor_ = {};
  initialized_ = collecting_ = slotReady_ = false;
  frameFill_ = resultCount_ = 0;
  slotUtcValid_ = false;
}

bool ExperimentalFtxDecoder::startSlot(time_t utcSlotStart, bool utcValid) {
  if (!initialized_ || (utcValid && utcSlotStart <= 0)) return false;
  experimental_monitor_reset(&monitor_);
  memset(frame_, 0, sizeof(frame_));
  memset(results_, 0, sizeof(results_));
  frameFill_ = resultCount_ = 0;
  slotUtc_ = utcValid ? utcSlotStart : 0;
  slotUtcValid_ = utcValid;
  collecting_ = true;
  slotReady_ = false;
  return true;
}

void ExperimentalFtxDecoder::pushSamples(const int16_t* samples, size_t count) {
  if (!collecting_ || !samples) return;
  for (size_t i = 0; i < count && collecting_; ++i) {
    const float raw = static_cast<float>(samples[i]);
    dcEstimate_ += (raw - dcEstimate_) * 0.001f;
    float audio = (raw - dcEstimate_) / 2048.0f;
    if (audio > 1.0f) audio = 1.0f;
    if (audio < -1.0f) audio = -1.0f;
    frame_[frameFill_++] = audio;

    if (frameFill_ >= static_cast<size_t>(monitor_.block_size)) {
      experimental_monitor_process(&monitor_, frame_);
      frameFill_ = 0;
      if (monitor_.wf.num_blocks >= monitor_.wf.max_blocks) {
        collecting_ = false;
        slotReady_ = true;
      }
    }
  }
}

size_t ExperimentalFtxDecoder::decodeSlot() {
  if (!slotReady_ || !initialized_) return resultCount_;

  ftx_candidate_t candidates[kCandidateCount]{};
  const int found = ftx_find_candidates(&monitor_.wf, kCandidateCount,
                                        candidates, kMinSyncScore);
  ftx_callsign_hash_interface_t hashIf{};
  hashIf.lookup_hash = &ExperimentalFtxDecoder::lookupHash;
  hashIf.save_hash = &ExperimentalFtxDecoder::saveHash;

  for (int i = 0; i < found && resultCount_ < kMaxResults; ++i) {
    ftx_message_t message{};
    ftx_decode_status_t status{};
    if (!ftx_decode_candidate_ap(&monitor_.wf, &candidates[i],
                                 kLdpcIterations, kApMaxErrors, &message, &status)) continue;

    char decoded[FTX_MAX_MESSAGE_LENGTH + 1] = {};
    ftx_message_offsets_t offsets{};
    if (ftx_message_decode(&message, &hashIf, decoded, &offsets) != FTX_MESSAGE_RC_OK ||
        decoded[0] == '\0') continue;

    bool duplicate = false;
    for (size_t j = 0; j < resultCount_; ++j) {
      if (strcmp(results_[j].text, decoded) == 0) { duplicate = true; break; }
    }
    if (duplicate) continue;

    ExperimentalFtxDecodedMessage& out = results_[resultCount_++];
    strncpy(out.text, decoded, sizeof(out.text) - 1);
    out.snrDb = ftx_message_snr(&monitor_.wf, &candidates[i], &message);
    const float symbolPeriod = mode_ == ExperimentalFtxMode::FT4 ? FT4_SYMBOL_PERIOD : FT8_SYMBOL_PERIOD;
    out.audioFrequencyHz = minAudioHz_ + candidates[i].freq_offset / symbolPeriod;
    out.syncScore = candidates[i].score > 0 ? static_cast<uint16_t>(candidates[i].score) : 0;
    out.ldpcErrors = status.ldpc_errors;
    out.slotUtc = slotUtc_;
    out.utcValid = slotUtcValid_;
    out.slotOffsetSeconds = candidates[i].time_offset * symbolPeriod +
      candidates[i].time_sub * symbolPeriod / monitor_.wf.time_osr;
  }

  slotReady_ = false;
  return resultCount_;
}


bool ExperimentalFtxDecoder::copyWaterfall(uint8_t* out, uint16_t maxRows, uint16_t outBins,
                                            uint16_t& rows, uint16_t& bins) const {
  rows = bins = 0;
  if (!initialized_ || !out || !maxRows || !outBins || !monitor_.wf.mag ||
      monitor_.wf.num_blocks <= 0 || monitor_.wf.num_bins <= 0) return false;
  rows = static_cast<uint16_t>(monitor_.wf.num_blocks < maxRows ? monitor_.wf.num_blocks : maxRows);
  bins = outBins;
  const int firstRow = monitor_.wf.num_blocks - rows;
  for (uint16_t y = 0; y < rows; ++y) {
    const int srcRow = firstRow + y;
    for (uint16_t x = 0; x < outBins; ++x) {
      int srcBin = (static_cast<int>(x) * monitor_.wf.num_bins) / outBins;
      if (srcBin >= monitor_.wf.num_bins) srcBin = monitor_.wf.num_bins - 1;
      const int srcIndex = srcRow * monitor_.wf.block_stride + srcBin * monitor_.wf.freq_osr;
      out[static_cast<size_t>(y) * outBins + x] = static_cast<uint8_t>(monitor_.wf.mag[srcIndex]);
    }
  }
  return rows > 0;
}
