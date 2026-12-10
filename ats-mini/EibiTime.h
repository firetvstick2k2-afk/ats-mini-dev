#ifndef EIBI_TIME_H
#define EIBI_TIME_H

//
// "On air now" logic of the EiBi schedule: the Days column and the time range.
// Pure functions, no hardware: tools/eibi_onair_test.cpp runs them on the host.
//
// Days are a bit mask, bit 0 = Monday ... bit 6 = Sunday (EiBi order), 0x7F = every day.
// Times are UTC. EiBi gives the days of the START of a transmission, so one that
// runs past midnight ("2300-0100", Mo) is still on at 00:30 on Tuesday.
//

#include <stdint.h>

#ifndef EIBI_ALL_DAYS
#define EIBI_ALL_DAYS 0x7F
#endif

// Day names of the Days column. -1: not a day name
static inline int eibiDayIndex(const char *s)
{
  if(!s[0] || !s[1]) return(-1);
  static const char names[] = "MoTuWeThFrSaSu";
  for(int i = 0 ; i < 7 ; i++)
    if(s[0] == names[i * 2] && s[1] == names[i * 2 + 1]) return(i);
  return(-1);
}

static inline uint8_t eibiDayRange(int from, int to)
{
  uint8_t mask = 0;
  for(int d = from ; ; d = (d + 1) % 7)
  {
    mask |= 1 << d;
    if(d == to) break;
  }
  return(mask);
}

// The Days column: "Mo-Fr", "Tu,Th", "SaSu", "We-Mo" (wraps the week), "1245" (1 = Monday),
// "1.Sa" (first Saturday of the month: read as every Saturday), "irr", "alt" and
// anything unknown (every day), a date such as "24Dec" (never: not a weekly schedule)
static inline uint8_t eibiParseDays(const char *s)
{
  if(!s || !*s) return(EIBI_ALL_DAYS);

  // Digits: 1..7 are the days
  if(s[0] >= '1' && s[0] <= '7')
  {
    uint8_t mask = 0;
    const char *p = s;
    if(p[1] == '.')
    {
      int d = eibiDayIndex(p + 2);
      return(d >= 0 ? 1 << d : 0);
    }
    for( ; *p ; p++)
    {
      if(*p >= '1' && *p <= '7') mask |= 1 << (*p - '1');
      else if(*p != ',') return(0);              // "24Dec", "3Nov"
    }
    return(mask);
  }
  if(s[0] >= '0' && s[0] <= '9') return(0);       // a date

  uint8_t mask = 0;
  const char *p = s;
  while(*p)
  {
    int a = eibiDayIndex(p);
    if(a < 0) return(mask ? mask : EIBI_ALL_DAYS);   // "irr", "alt", a remark
    p += 2;
    if(*p == '-')
    {
      int b = eibiDayIndex(p + 1);
      if(b < 0) return(mask | (1 << a));
      mask |= eibiDayRange(a, b);
      p += 3;
    }
    else mask |= 1 << a;
    if(*p == ',' || *p == ' ') p++;
  }
  return(mask ? mask : EIBI_ALL_DAYS);
}

// dow: 0 = Monday ... 6 = Sunday (UTC). nowMin: minutes since 00:00 UTC.
// A start hour below zero means "all day". An end of 2400 is the end of the day.
static inline bool eibiOnAir(uint8_t days, int startH, int startM, int endH, int endM, int dow, int nowMin)
{
  if(dow < 0 || dow > 6) return(false);
  int prev = (dow + 6) % 7;
  if(startH < 0 || endH < 0) return(days & (1 << dow));

  int start = startH * 60 + startM;
  int end   = endH * 60 + endM;
  if(end > 1440) end = 1440;

  if(start == end) return(days & (1 << dow));          // no usable range: the whole day
  if(start < end) return((days & (1 << dow)) && nowMin >= start && nowMin < end);

  // Past midnight: the evening part belongs to today's day bit, the morning part to yesterday's
  if(nowMin >= start) return(days & (1 << dow));
  if(nowMin < end) return(days & (1 << prev));
  return(false);
}

#endif // EIBI_TIME_H
