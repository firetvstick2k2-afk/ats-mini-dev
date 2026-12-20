#include "MoonUi.h"
#include "MoonCalendar.h"
#include "../../Common.h"
#include "../../Menu.h"
#include <stdio.h>
#include <time.h>

static MoonCalendar::Snapshot moonSnapshot{};

namespace {
constexpr uint16_t kBlue = 0x001F;
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kMuted = 0x8410;
constexpr uint16_t kMoonGold = 0xFFE0;

static void formatMoonDate(time_t value, char* output, size_t outputSize) {
  const time_t localTime = value + static_cast<time_t>(getCurrentUTCOffset()) * 15 * 60;
  struct tm local {};
  if (!gmtime_r(&localTime, &local) ||
      strftime(output, outputSize, "%d.%m. %H:%M", &local) == 0) {
    snprintf(output, outputSize, "--");
  }
}

static void drawMoonEvent(const char* label, time_t epoch, int y, int width) {
  char dateText[28] = "--";
  formatMoonDate(epoch, dateText, sizeof(dateText));
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(kCyan, 0x0000);
  spr.drawString(label, 12, y);
  spr.setTextColor(kWhite, 0x0000);
  spr.drawRightString(dateText, width - 12, y);
}
}

bool moonUiOpen() {
  moonUiRefresh();
  return true;
}

void moonUiExit() {
  moonSnapshot = MoonCalendar::Snapshot{};
  currentCmd = CMD_PROGRAMMES;
}

void moonUiRefresh() {
  moonSnapshot = MoonCalendar::calculate(time(nullptr));
}

void drawMoonCalendarPage() {
  const int width = spr.width();
  const uint16_t bg = 0x0000;

  // Restore the original ATS Mini moon calendar composition from Draw.cpp
  // (historical commit 8fc4067c): gold illuminated lunar disc on the left,
  // phase details on the right, and the next phase events along the bottom.
  spr.fillScreen(bg);
  spr.drawRoundRect(3, 3, width - 6, 164, 6, kBlue);
  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextColor(kCyan, bg);
  spr.drawString(moonUiText(MOON_UI_TITLE), 12, 8);
  spr.drawFastHLine(10, 28, width - 20, kBlue);

  if (!moonSnapshot.valid) {
    spr.setTextDatum(MC_DATUM);
    spr.setFont(&lgfx::fonts::Font0);
    spr.setTextColor(kWhite, bg);
    spr.drawCenterString(moonUiText(MOON_UI_NO_TIME), width / 2, 78);
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(kMuted, bg);
    spr.drawString(moonUiText(MOON_UI_BACK_HINT), 12, 145);
    return;
  }

  // Original moon placement and 34px radius, with the original curved
  // terminator calculation retained from the historic screen renderer.
  const int cx = 54, cy = 77, radius = 34;
  const float phase = moonSnapshot.phase;
  const float terminator = cosf(6.28318530718f * phase);
  spr.fillCircle(cx, cy, radius, 0x2104);
  if (phase > 0.01f && phase < 0.99f) {
    for (int dy = -radius; dy <= radius; ++dy) {
      const float yNorm = static_cast<float>(dy) / radius;
      const int halfWidth = static_cast<int>(sqrtf(1.0f - yNorm * yNorm) * radius);
      const int edge = cx + static_cast<int>(lroundf(terminator * halfWidth));
      if (phase <= 0.5f) {
        const int xStart = max(cx - halfWidth, edge);
        const int xEnd = cx + halfWidth;
        if (xEnd >= xStart) spr.drawFastHLine(xStart, cy + dy, xEnd - xStart + 1, kMoonGold);
      } else {
        const int xStart = cx - halfWidth;
        const int xEnd = min(cx + halfWidth, edge);
        if (xEnd >= xStart) spr.drawFastHLine(xStart, cy + dy, xEnd - xStart + 1, kMoonGold);
      }
    }
  }
  spr.drawCircle(cx, cy, radius, kMoonGold);

  spr.setTextColor(kGreen, bg);
  spr.setFont(&lgfx::fonts::Font0);
  spr.drawString(moonSnapshot.phaseName, 101, 42);

  char value[40];
  snprintf(value, sizeof(value), "%u%%", static_cast<unsigned>(moonSnapshot.illuminationPercent));
  spr.setTextColor(kWhite, bg);
  spr.drawString(value, 101, 65);
  snprintf(value, sizeof(value), "%.1f d", moonSnapshot.ageDays);
  spr.setTextColor(kMuted, bg);
  spr.drawString(value, 101, 87);

  drawMoonEvent(moonUiText(MOON_UI_NEXT_FULL), moonSnapshot.nextFullMoon, 116, width);
  drawMoonEvent(moonUiText(MOON_UI_NEXT_NEW), moonSnapshot.nextNewMoon, 137, width);

  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(kMuted, bg);
  spr.drawString(moonUiText(MOON_UI_BACK_HINT), 12, 155);
}
