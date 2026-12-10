#ifndef NEW_CW_DECODER_H
#define NEW_CW_DECODER_H
// CW (Morse) receive decoder for 6 kHz mono audio.
// Based on Amberwave 2.41-beta.4.
// Copyright (c) 2025 ESP32-SI4732 Radio. MIT License; see repository LICENSE.
#include <stddef.h>
#include <stdint.h>
namespace cw {
static const int SAMPLE_RATE = 6000;
static const int PITCH_LO = 400, PITCH_HI = 1000, PITCH_STEP = 20;
class Decoder {
public:
 void reset();
 void process(const int16_t *samples, size_t count);
 void (*onChar)(void *ctx, char c) = nullptr;
 void *ctx = nullptr;
 bool locked() const { return lockHold > 0; }
 bool keyed() const { return key; }
 float pitchHz() const { return pitch; }
 int wpm() const { return nMarks ? (int)(1200.0f / dot + 0.5f) : 0; }
private:
 static const int HOP=30, WIN=96, SPEC=256;
 static const int BINS=(PITCH_HI-PITCH_LO)/PITCH_STEP+1, HISTORY=12, MAX_ELEMENTS=8;
 void searchPitch(); void envelope(); void addMark(float ms); void silence(float ms);
 int16_t ring[SPEC]; float win[WIN], specWin[SPEC], coeff[BINS], spec[BINS];
 uint32_t n; float pitch, envCoeff; int lockHold; float peak, floor_; bool key;
 int stateHops, otherHops; float dot, marks[HISTORY]; int nMarks;
 float element[MAX_ELEMENTS]; int nElements; bool wordPending;
};
}
#endif
