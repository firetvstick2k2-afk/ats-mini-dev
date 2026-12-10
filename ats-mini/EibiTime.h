#ifndef EIBI_TIME_H
#define EIBI_TIME_H

// Pure EiBi day/time logic. Times are UTC; day bits follow EiBi order:
// bit 0 = Monday ... bit 6 = Sunday.
#include <stdint.h>
#include <string.h>

#define EIBI_ALL_DAYS 0x7F

static inline int eibiDayIndex(const char *s)
{
  static const char names[] = "MoTuWeThFrSaSu";
  if(!s || !s[0] || !s[1]) return(-1);
  for(int i = 0; i < 7; ++i)
    if(s[0] == names[i * 2] && s[1] == names[i * 2 + 1]) return(i);
  return(-1);
}

static inline uint8_t eibiDayRange(int from, int to)
{
  uint8_t mask = 0;
  for(int d = from; ; d = (d + 1) % 7)
  {
    mask |= static_cast<uint8_t>(1U << d);
    if(d == to) break;
  }
  return(mask);
}

// Supports EiBi day forms such as Mo-Fr, Tu,Th, SaSu, 1245 and 1.Sa.
// Unknown recurring annotations (irr/alt) are treated as daily; dated entries
// such as 24Dec are excluded from the weekly On-Air calculation.
static inline uint8_t eibiParseDays(const char *s)
{
  if(!s || !*s) return(EIBI_ALL_DAYS);

  if(s[0] >= '1' && s[0] <= '7')
  {
    if(s[1] == '.')
    {
      int d = eibiDayIndex(s + 2);
      return(d >= 0 ? static_cast<uint8_t>(1U << d) : 0);
    }
    uint8_t mask = 0;
    for(const char *p = s; *p; ++p)
    {
      if(*p >= '1' && *p <= '7') mask |= static_cast<uint8_t>(1U << (*p - '1'));
      else if(*p != ',') return(0);
    }
    return(mask);
  }
  if(s[0] >= '0' && s[0] <= '9') return(0);

  uint8_t mask = 0;
  const char *p = s;
  while(*p)
  {
    int a = eibiDayIndex(p);
    if(a < 0) return(mask ? mask : EIBI_ALL_DAYS);
    p += 2;
    if(*p == '-')
    {
      int b = eibiDayIndex(p + 1);
      if(b < 0) return(static_cast<uint8_t>(mask | (1U << a)));
      mask |= eibiDayRange(a, b);
      p += 3;
    }
    else mask |= static_cast<uint8_t>(1U << a);
    if(*p == ',' || *p == ' ') ++p;
  }
  return(mask ? mask : EIBI_ALL_DAYS);
}

// dow: Monday=0 ... Sunday=6; nowMin: minutes since 00:00 UTC.
// The day mask identifies the transmission's start day, including overnight runs.
static inline bool eibiOnAir(uint8_t days, int startH, int startM,
                             int endH, int endM, int dow, int nowMin)
{
  if(dow < 0 || dow > 6 || nowMin < 0 || nowMin >= 1440) return(false);
  const int prev = (dow + 6) % 7;
  if(startH < 0 || endH < 0) return((days & (1U << dow)) != 0);

  const int start = startH * 60 + startM;
  int end = endH * 60 + endM;
  if(end > 1440) end = 1440;
  if(start < 0 || start >= 1440 || end < 0 || end > 1440) return(false);
  if(start == end) return((days & (1U << dow)) != 0);
  if(start < end) return((days & (1U << dow)) && nowMin >= start && nowMin < end);
  if(nowMin >= start) return((days & (1U << dow)) != 0);
  if(nowMin < end) return((days & (1U << prev)) != 0);
  return(false);
}

#endif // EIBI_TIME_H
