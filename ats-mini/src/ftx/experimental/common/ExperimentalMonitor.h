#ifndef _INCLUDE_EXPERIMENTAL_MONITOR_H_
#define _INCLUDE_EXPERIMENTAL_MONITOR_H_


#include "../ft8/decode.h"
#include "../fft/kiss_fftr.h"

/// Configuration options for FT4/FT8 monitor
typedef struct
{
    float f_min;             ///< Lower frequency bound for analysis
    float f_max;             ///< Upper frequency bound for analysis
    int sample_rate;         ///< Sample rate in Hertz
    int time_osr;            ///< Number of time subdivisions
    int freq_osr;            ///< Number of frequency subdivisions
    ftx_protocol_t protocol; ///< Protocol: FT4 or FT8
} experimental_monitor_config_t;

/// FT4/FT8 monitor object that manages DSP processing of incoming audio data
/// and prepares a waterfall object
typedef struct
{
    float symbol_period; ///< FT4/FT8 symbol period in seconds
    int min_bin;         ///< First FFT bin in the frequency range (begin)
    int max_bin;         ///< First FFT bin outside the frequency range (end)
    int block_size;      ///< Number of samples per symbol (block)
    int subblock_size;   ///< Analysis shift size (number of samples)
    int nfft;            ///< FFT size
    float fft_norm;      ///< FFT normalization factor
    float* window;       ///< Window function for STFT analysis (nfft samples)
    float* last_frame;   ///< OSR scratch (nfft + 2 floats)
    float* aux_bins;     ///< freq_osr=2 scratch (2 * num_bins floats)
    uint32_t* half_buf;  ///< time_osr=2: 3 half-blocks of float bits (IRAM on ESP32)
    int half_idx;        ///< which half of half_buf holds the previous block's second half
    uint8_t* row_db8;    ///< EXPERIMENTAL_WF_NIBBLE: latest block's unquantized magnitudes (0.5 dB units, 2*dB+240), for displays
    ftx_waterfall_t wf;  ///< Waterfall object
    float max_mag;       ///< Maximum detected magnitude (debug stats)

    // KISS FFT housekeeping variables
    void* fft_work;        ///< Work area required by Kiss FFT
    kiss_fftr_cfg fft_cfg; ///< Kiss FFT housekeeping object
#ifdef WATERFALL_USE_PHASE
    int nifft;             ///< iFFT size
    void* ifft_work;       ///< Work area required by inverse Kiss FFT
    kiss_fft_cfg ifft_cfg; ///< Inverse Kiss FFT housekeeping object
#endif
} experimental_monitor_t;

void experimental_monitor_init(experimental_monitor_t* me, const experimental_monitor_config_t* cfg);
void experimental_monitor_reset(experimental_monitor_t* me);
// frame is overwritten: the FFT runs in place, so it must hold block_size + 2 floats
void experimental_monitor_process(experimental_monitor_t* me, const float* frame);
void experimental_monitor_free(experimental_monitor_t* me);
#if EXPERIMENTAL_WF_NIBBLE
/// Quantize one row of 8-bit magnitudes (0.5 dB units) into nibble sub-plane `sub` of `block`
void experimental_monitor_store_row(ftx_waterfall_t* wf, int block, int sub, const uint8_t* db8, int keep_other);
/// 8-bit display level (0.5 dB units, noise floor ~100) of sub-plane 0 at (block, bin)
int experimental_monitor_row_level(const ftx_waterfall_t* wf, int block, int bin);
#endif

#ifdef WATERFALL_USE_PHASE
void experimental_monitor_resynth(const experimental_monitor_t* me, const candidate_t* candidate, float* signal);
#endif


#endif // _INCLUDE_EXPERIMENTAL_MONITOR_H_