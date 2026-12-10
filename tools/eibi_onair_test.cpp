// Host test of the "on air now" logic of the EiBi browser (ats-mini/EibiTime.h): the Days
// column, midnight wrap and the 2400 end. UTC only, no daylight saving.
// Build and run:
//   g++ -O2 -std=c++17 -Iats-mini tools/eibi_onair_test.cpp -o /tmp/eibi_onair_test && /tmp/eibi_onair_test

#include <cstdio>
#include "EibiTime.h"

static int fails = 0, checks = 0;
#define CHECK(cond) do { checks++; if(!(cond)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while(0)

enum { MO, TU, WE, TH, FR, SA, SU };
#define BIT(d) (1 << (d))

static bool on(const char *days, int sh, int sm, int eh, int em, int dow, int h, int m)
{
  return(eibiOnAir(eibiParseDays(days), sh, sm, eh, em, dow, h * 60 + m));
}

int main()
{
  // Days column
  CHECK(eibiParseDays("") == 0x7F);
  CHECK(eibiParseDays("Mo-Fr") == (BIT(MO)|BIT(TU)|BIT(WE)|BIT(TH)|BIT(FR)));
  CHECK(eibiParseDays("Sa") == BIT(SA));
  CHECK(eibiParseDays("SaSu") == (BIT(SA)|BIT(SU)));
  CHECK(eibiParseDays("Tu,Th") == (BIT(TU)|BIT(TH)));
  CHECK(eibiParseDays("We-Mo") == (BIT(WE)|BIT(TH)|BIT(FR)|BIT(SA)|BIT(SU)|BIT(MO)));
  CHECK(eibiParseDays("Su-Th") == (BIT(SU)|BIT(MO)|BIT(TU)|BIT(WE)|BIT(TH)));
  CHECK(eibiParseDays("1245") == (BIT(MO)|BIT(TU)|BIT(TH)|BIT(FR)));
  CHECK(eibiParseDays("157") == (BIT(MO)|BIT(FR)|BIT(SU)));
  CHECK(eibiParseDays("1.Sa") == BIT(SA));
  CHECK(eibiParseDays("irr") == 0x7F);
  CHECK(eibiParseDays("alt") == 0x7F);
  CHECK(eibiParseDays("24Dec") == 0);
  CHECK(eibiParseDays("3Nov") == 0);
  CHECK(eibiParseDays("Th-Tu") == (BIT(TH)|BIT(FR)|BIT(SA)|BIT(SU)|BIT(MO)|BIT(TU)));

  // Plain range: start inclusive, end exclusive
  CHECK(on("", 12, 0, 13, 0, WE, 12, 0));
  CHECK(on("", 12, 0, 13, 0, WE, 12, 59));
  CHECK(!on("", 12, 0, 13, 0, WE, 13, 0));
  CHECK(!on("", 12, 0, 13, 0, WE, 11, 59));
  CHECK(on("", 12, 30, 13, 45, WE, 13, 44));
  CHECK(!on("", 12, 30, 13, 45, WE, 13, 45));

  // 24 hours, end of day is 2400
  CHECK(on("", 0, 0, 24, 0, MO, 0, 0));
  CHECK(on("", 0, 0, 24, 0, MO, 23, 59));
  CHECK(on("", 22, 0, 24, 0, MO, 23, 59));
  CHECK(!on("", 22, 0, 24, 0, MO, 21, 59));

  // Crossing midnight, daily
  CHECK(on("", 23, 0, 1, 0, TU, 23, 0));
  CHECK(on("", 23, 0, 1, 0, TU, 0, 30));
  CHECK(!on("", 23, 0, 1, 0, TU, 1, 0));
  CHECK(!on("", 23, 0, 1, 0, TU, 12, 0));

  // Crossing midnight with days: the days are those of the start
  CHECK(on("Mo", 23, 0, 1, 0, MO, 23, 30));
  CHECK(on("Mo", 23, 0, 1, 0, TU, 0, 30));
  CHECK(!on("Mo", 23, 0, 1, 0, MO, 0, 30));
  CHECK(!on("Mo", 23, 0, 1, 0, TU, 23, 30));
  CHECK(on("Su", 22, 0, 2, 0, MO, 1, 0));
  CHECK(!on("Su", 22, 0, 2, 0, SU, 1, 0));
  CHECK(on("SaSu", 23, 30, 0, 30, MO, 0, 10));

  // Days in the middle of the day
  CHECK(on("Mo-Fr", 8, 0, 9, 0, FR, 8, 30));
  CHECK(!on("Mo-Fr", 8, 0, 9, 0, SA, 8, 30));
  CHECK(!on("Mo-Fr", 8, 0, 9, 0, SU, 8, 30));
  CHECK(on("1245", 8, 0, 9, 0, TH, 8, 30));
  CHECK(!on("1245", 8, 0, 9, 0, WE, 8, 30));
  CHECK(!on("24Dec", 8, 0, 9, 0, WE, 8, 30));

  // All day (no time given) and an empty range
  CHECK(eibiOnAir(0x7F, -1, 0, -1, 0, WE, 700));
  CHECK(!eibiOnAir(BIT(SA), -1, 0, -1, 0, WE, 700));
  CHECK(on("", 6, 0, 6, 0, WE, 18, 0));
  CHECK(!eibiOnAir(0x7F, 8, 0, 9, 0, 7, 500));

  printf("%d checks, %d failed\n", checks, fails);
  return(fails ? 1 : 0);
}
