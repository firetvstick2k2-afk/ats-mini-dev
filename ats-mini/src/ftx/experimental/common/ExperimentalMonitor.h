#ifndef _INCLUDE_EXPERIMENTAL_MONITOR_H_
#define _INCLUDE_EXPERIMENTAL_MONITOR_H_

// ExperimentalSymbols.h must be included first by the owning decoder header.
// The declarations below then resolve to the isolated Amberwave types.
#include "../ft8/decode.h"
#include "../fft/kiss_fftr.h"

/// Configuration options for FT4/FT8 monitor
typedef struct
{
    float f_min;
    float f_max;
    int sample_rate;
    int time_osr;
    int freq_osr;
    ftx_protocol_t protocol;
} experimental_monitor_config_t;

/// FT4/FT8 monitor object that manages DSP processing and its waterfall.
typedef struct
{
    float symbol_period;
    int min_bin;
    int max_bin;
    int block_size;
    int subblock_size;
    int nfft;
    float fft_norm;
    float* window;
    float* last_frame;
    float* aux_bins;
    uint32_t* half_buf;
    int half_idx;
    uint8_t* row_db8;
    ftx_waterfall_t wf;
    float max_mag;
    void* fft_work;
    kiss_fftr_cfg fft_cfg;
#ifdef WATERFALL_USE_PHASE
    int nifft;
    void* ifft_work;
    kiss_fft_cfg ifft_cfg;
#endif
} experimental_monitor_t;

void experimental_monitor_init(experimental_monitor_t* me, const experimental_monitor_config_t* cfg);
void experimental_monitor_reset(experimental_monitor_t* me);
void experimental_monitor_process(experimental_monitor_t* me, const float* frame);
void experimental_monitor_free(experimental_monitor_t* me);
#if WF_NIBBLE
void experimental_monitor_store_row(ftx_waterfall_t* wf, int block, int sub, const uint8_t* db8, int keep_other);
int experimental_monitor_row_level(const ftx_waterfall_t* wf, int block, int bin);
#endif
#ifdef WATERFALL_USE_PHASE
void experimental_monitor_resynth(const experimental_monitor_t* me, const candidate_t* candidate, float* signal);
#endif

#endif
