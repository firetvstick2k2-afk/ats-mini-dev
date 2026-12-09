#ifndef SSTV_AUTO_H
#define SSTV_AUTO_H

//
// Auto SSTV (V3S): while the radio is in LSB or USB with no decoder running, the sampler
// audio goes through a small VIS header detector (SstvAutoDetect.h). On a header the SSTV
// decoder starts where the radio is tuned (no retune, the mode stays); when the image is
// done, or after 3 min without one, the decoder stops again. Any change of mode, band
// or frequency by the user ends the automatic session and keeps what the user chose.
//

#include "Board.h"

#if defined(BOARD_V3S)
void sstvAutoFeed(float sample);   // Sampler task: one 6 kHz sample
void sstvAutoTick();               // Loop task
bool sstvAutoRunning();            // SSTV was started by the detector
#endif

#endif // SSTV_AUTO_H
