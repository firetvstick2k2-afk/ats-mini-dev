#include "MoonCalendar.h"
#include "../../Menu.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {
constexpr double kSynodicMonthDays = 29.530588853;
constexpr double kPi = 3.14159265358979323846;
constexpr double kKnownNewMoonUtc = 947182440.0; // 2000-01-06 18:14 UTC
constexpr time_t kValidEpochFloor = 1700000000;
constexpr double kSynodicMonthSeconds = kSynodicMonthDays * 86400.0;

const char* phaseName(double phase) {
  if (phase < 0.03 || phase >= 0.97) return "Neumond";
  if (phase < 0.22) return "Zunehmende Sichel";
  if (phase < 0.28) return "Erstes Viertel";
  if (phase < 0.47) return "Zunehmender Mond";
  if (phase < 0.53) return "Vollmond";
  if (phase < 0.72) return "Abnehmender Mond";
  if (phase < 0.78) return "Letztes Viertel";
  return "Abnehmende Sichel";
}

// Compare calendar dates in the configured local time zone. A phase event
// occurring today is the current event, not a future event for the UI.
bool sameLocalDate(time_t first, time_t second) {
  const time_t offsetSeconds = static_cast<time_t>(getCurrentUTCOffset()) * 15 * 60;
  const time_t firstLocalTime = first + offsetSeconds;
  const time_t secondLocalTime = second + offsetSeconds;
  struct tm firstLocal {};
  struct tm secondLocal {};
  if (!gmtime_r(&firstLocalTime, &firstLocal) ||
      !gmtime_r(&secondLocalTime, &secondLocal))
    return false;
  return firstLocal.tm_year == secondLocal.tm_year &&
         firstLocal.tm_yday == secondLocal.tm_yday;
}

time_t nextEventAfterToday(double candidateUtc, time_t now) {
  time_t candidate = static_cast<time_t>(llround(candidateUtc / 60.0) * 60);
  while (candidate <= now)
    candidate = static_cast<time_t>(candidate + kSynodicMonthSeconds);
  if (sameLocalDate(candidate, now))
    candidate = static_cast<time_t>(candidate + kSynodicMonthSeconds);
  return candidate;
}
}

MoonCalendar::Snapshot MoonCalendar::calculate(time_t now) {
  Snapshot result;
  if (now < kValidEpochFloor) return result;

  const double elapsedDays =
    (static_cast<double>(now) - kKnownNewMoonUtc) / 86400.0;
  const double lunation = floor(elapsedDays / kSynodicMonthDays);
  double age = elapsedDays - lunation * kSynodicMonthDays;
  if (age < 0.0) age += kSynodicMonthDays;

  result.ageDays = static_cast<float>(age);
  result.phase = static_cast<float>(age / kSynodicMonthDays);
  const double illumination = (1.0 - cos(2.0 * kPi * result.phase)) * 50.0;
  result.illuminationPercent = static_cast<uint8_t>(
    constrain(static_cast<int>(lround(illumination)), 0, 100));
  strlcpy(result.phaseName, phaseName(result.phase), sizeof(result.phaseName));

  // Select the next phase event, then skip the whole local calendar day if
  // that event falls today. This avoids showing "next full moon: today".
  const double fullCycle = lunation + (result.phase < 0.5f ? 0.5 : 1.5);
  const double nextFullUtc = kKnownNewMoonUtc +
    fullCycle * kSynodicMonthDays * 86400.0;
  const double nextNewUtc = kKnownNewMoonUtc +
    (lunation + 1.0) * kSynodicMonthDays * 86400.0;

  result.nextFullMoon = nextEventAfterToday(nextFullUtc, now);
  result.nextNewMoon = nextEventAfterToday(nextNewUtc, now);
  result.valid = true;
  return result;
}
