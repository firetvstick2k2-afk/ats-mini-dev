#ifndef SSTV_AUTO_DETECT_H
#define SSTV_AUTO_DETECT_H

//
// Auto SSTV: finds the start of an SSTV transmission (the VIS header) in 6 kHz audio.
// Pure logic, no Arduino: tools/sstvauto_test.cpp runs it on the host.
//
// The audio is cut into 10 ms blocks (60 samples). In each block eight Goertzel bins
// (100 Hz apart, exactly on bin centres, so the DC offset falls out) measure how much
// of the block's energy sits near 1900 Hz (1800/1900/2000: the leader) or near
// 1200 Hz (1000..1400: the VIS start, data and stop bits, with room for a tuning offset). A block counts as one
// of them when that band holds 60 % or more of its energy: a pure tone, which voice
// and noise never are for long. A header is reported after a leader of 200 ms or more
// (the 10 ms break inside the leader is allowed) followed by 240..340 ms of VIS bits that then end.
// Cost: 8 Goertzel updates per sample, about 60 k multiply-adds per second.
//

#include <math.h>
#include <stdint.h>

namespace sstvauto {

class Detector
{
public:
  static const int RATE = 6000;
  static const int N = 60;                  // 10 ms block, 100 Hz bins
  static const int LEADER_BLOCKS = 20;      // 200 ms of leader at least
  static const int VIS_BLOCKS = 24;         // 240 ms of 1100..1300 Hz after it
  static const int VIS_MAX = 34;            // and no more than 340 ms
  static const int GAP_BLOCKS = 2;          // blocks of neither allowed in a run
  static const int NB = 8;                  // Goertzel bins

  Detector()
  {
    static const int bins[NB] = { 18, 19, 20, 10, 11, 12, 13, 14 };
    for(int i = 0; i < NB; i++) coef[i] = 2.0f * cosf(6.2831853f * bins[i] / N);
    reset();
  }

  void reset()
  {
    clearBlock();
    leader = 0;
    vis = 0;
    gap = 0;
  }

  // One sample; true once when a VIS header has been heard
  bool feed(float in)
  {
    // The ADC audio sits on a large DC level: take it off first, for the float sums
    if(!dcSet) { dc = in; dcSet = true; }
    dc += (in - dc) * (1.0f / 256.0f);
    float x = in - dc;
    for(int i = 0; i < NB; i++)
    {
      float s = x + coef[i] * s1[i] - s2[i];
      s2[i] = s1[i];
      s1[i] = s;
    }
    sum += x;
    sumSq += x * x;
    if(++n < N) return(false);
    int cls = classify();
    clearBlock();
    return(step(cls));
  }

private:
  enum { X = 0, L = 1, V = 2 };

  float coef[NB];
  float s1[NB], s2[NB];
  float sum, sumSq;
  int n;
  int leader, vis, gap;
  float dc = 0.0f;
  bool dcSet = false;

  void clearBlock()
  {
    for(int i = 0; i < NB; i++) s1[i] = s2[i] = 0.0f;
    sum = sumSq = 0.0f;
    n = 0;
  }

  int classify()
  {
    float energy = sumSq - sum * sum / N;          // without the DC offset
    if(energy < 0.5f * N) return(X);                // silence
    float p[NB];
    for(int i = 0; i < NB; i++) p[i] = s1[i] * s1[i] + s2[i] * s2[i] - coef[i] * s1[i] * s2[i];
    // A pure tone on a bin gives (A N / 2)^2 against an energy of A^2 N / 2
    float scale = energy * (N / 2);
    float lead = (p[0] + p[1] + p[2]) / scale;
    float bits = (p[3] + p[4] + p[5] + p[6] + p[7]) / scale;
    if(lead >= 0.6f) return(L);
    if(bits >= 0.6f) return(V);
    return(X);
  }

  bool step(int cls)
  {
    // The VIS is 300 ms long: it counts once it ends, after 240..340 ms (a steady tone goes on)
    if(cls != V && vis >= VIS_BLOCKS) { reset(); return(true); }
    if(cls == L)
    {
      // A short burst of 1200 Hz inside the leader is its 10 ms break
      if(vis > 3) { leader = 0; }
      vis = 0;
      gap = 0;
      leader++;
      return(false);
    }
    if(cls == V)
    {
      gap = 0;
      if(leader < LEADER_BLOCKS) { leader = 0; vis = 0; return(false); }
      if(++vis > VIS_MAX) { leader = 0; vis = 0; }
      return(false);
    }
    // Neither: a few are allowed, then everything starts again
    if(++gap > GAP_BLOCKS) { leader = 0; vis = 0; gap = 0; }
    return(false);
  }
};

} // namespace sstvauto

#endif // SSTV_AUTO_DETECT_H
