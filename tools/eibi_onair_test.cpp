#include <cstdio>
#include "EibiTime.h"

static int checks = 0, failed = 0;
#define CHECK(x) do { ++checks; if(!(x)) { ++failed; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while(0)
enum { MO, TU, WE, TH, FR, SA, SU };
#define BIT(d) (1U << (d))
static bool on(const char *days, int sh, int sm, int eh, int em, int day, int h, int m)
{
  return eibiOnAir(eibiParseDays(days), sh, sm, eh, em, day, h * 60 + m);
}
int main()
{
  CHECK(eibiParseDays("Mo-Fr") == (BIT(MO)|BIT(TU)|BIT(WE)|BIT(TH)|BIT(FR)));
  CHECK(eibiParseDays("Tu,Th") == (BIT(TU)|BIT(TH)));
  CHECK(eibiParseDays("We-Mo") == (BIT(WE)|BIT(TH)|BIT(FR)|BIT(SA)|BIT(SU)|BIT(MO)));
  CHECK(eibiParseDays("1245") == (BIT(MO)|BIT(TU)|BIT(TH)|BIT(FR)));
  CHECK(eibiParseDays("1.Sa") == BIT(SA));
  CHECK(eibiParseDays("24Dec") == 0);
  CHECK(on("", 12, 0, 13, 0, WE, 12, 0));
  CHECK(!on("", 12, 0, 13, 0, WE, 13, 0));
  CHECK(on("Mo", 23, 0, 1, 0, MO, 23, 30));
  CHECK(on("Mo", 23, 0, 1, 0, TU, 0, 30));
  CHECK(!on("Mo", 23, 0, 1, 0, MO, 0, 30));
  CHECK(on("Su", 22, 0, 2, 0, MO, 1, 0));
  CHECK(on("", 0, 0, 24, 0, MO, 23, 59));
  CHECK(!eibiOnAir(0x7F, 8, 0, 9, 0, 7, 500));
  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
