#include "MoonUi.h"
#include "MoonCalendar.h"
#include "../../Common.h"
#include "../../Menu.h"
#include <math.h>
#include <stdio.h>
#include <time.h>

static MoonCalendar::Snapshot moonSnapshot{};

namespace {
constexpr uint16_t kSpace = 0x0841;
constexpr uint16_t kMoonLight = 0xFFDF;
constexpr uint16_t kMoonShade = 0x4208;
constexpr uint16_t kStar = 0xCE7F;

static uint8_t phaseTextId(float phase) {
  if (phase < 0.03f || phase >= 0.97f) return MOON_UI_NEW_MOON;
  if (phase < 0.22f) return MOON_UI_WAXING_CRESCENT;
  if (phase < 0.28f) return MOON_UI_FIRST_QUARTER;
  if (phase < 0.47f) return MOON_UI_WAXING_GIBBOUS;
  if (phase < 0.53f) return MOON_UI_FULL_MOON;
  if (phase < 0.72f) return MOON_UI_WANING_GIBBOUS;
  if (phase < 0.78f) return MOON_UI_LAST_QUARTER;
  return MOON_UI_WANING_CRESCENT;
}

void drawMoonDisc(float phase, int x, int y, int radius) {
  spr.fillCircle(x, y, radius, kMoonLight);
  spr.drawCircle(x, y, radius, 0xBDF7);

  // A second disc creates a compact, antialiased-looking phase silhouette
  // without a bitmap or floating-point work per pixel.
  const float illumination = 1.0f - cosf(phase * 6.2831853f);
  int offset = static_cast<int>(lroundf(illumination * radius));
  if (phase < 0.5f) offset = -offset;
  spr.fillCircle(x + offset, y, radius, kMoonShade);

  if (phase < 0.025f || phase > 0.975f) {
    spr.drawCircle(x, y, radius - 1, 0x7BEF);
  }
  spr.drawPixel(x - radius / 3, y - radius / 3, kStar);
  spr.drawPixel(x + radius / 3, y + radius / 4, kStar);
}

void drawStarField() {
  const int w = spr.width();
  spr.drawPixel(w - 18, 42, kStar);
  spr.drawPixel(w - 43, 62, kStar);
  spr.drawPixel(w - 14, 111, kStar);
  spr.drawPixel(w - 57, 127, kStar);
}
}

static void formatMoonDate(time_t value, char* output, size_t outputSize) {
  const time_t localTime = value + static_cast<time_t>(getCurrentUTCOffset()) * 15 * 60;
  struct tm local {};
  if (!gmtime_r(&localTime, &local) ||
      strftime(output, outputSize, "%d.%m.%Y  %H:%M", &local) == 0) {
    snprintf(output, outputSize, "--");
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
  const uint16_t bg = 0x0000;
  const uint16_t blue = 0x001F;
  const uint16_t cyan = 0x07FF;
  const uint16_t white = 0xFFFF;
  const uint16_t grey = 0x8410;
  const uint16_t yellow = 0xFFE0;

  spr.fillScreen(bg);
  spr.drawRoundRect(3, 3, spr.width() - 6, spr.height() - 6, 7, blue);
  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextColor(cyan, bg);
  spr.drawString(moonUiText(MOON_UI_TITLE), 10, 7);
  spr.drawFastHLine(9, 28, spr.width() - 18, blue);
  spr.setFont(&lgfx::fonts::Font0);

  if (!moonSnapshot.valid) {
    spr.setTextColor(yellow, bg);
    spr.drawString(moonUiText(MOON_UI_NO_TIME), 12, 57);
  } else {
    char line[48];
    char dateText[32];

    drawStarField();
    drawMoonDisc(moonSnapshot.phase, spr.width() - 57, 82, 27);

    spr.setTextColor(grey, bg);
    spr.drawString(moonUiText(MOON_UI_CURRENT_PHASE), 12, 37);
    spr.setFont(&lgfx::fonts::Font2);
    spr.setTextColor(white, bg);
    spr.drawString(moonUiText(phaseTextId(moonSnapshot.phase)), 12, 51);

    spr.setFont(&lgfx::fonts::Font0);
    spr.setTextColor(cyan, bg);
    snprintf(line, sizeof(line), "%s: %.1f d", moonUiText(MOON_UI_AGE), moonSnapshot.ageDays);
    spr.drawString(line, 12, 82);
    snprintf(line, sizeof(line), "%s: %u%%", moonUiText(MOON_UI_ILLUMINATION),
      static_cast<unsigned>(moonSnapshot.illuminationPercent));
    spr.drawString(line, 12, 98);

    formatMoonDate(moonSnapshot.nextFullMoon, dateText, sizeof(dateText));
    spr.setTextColor(grey, bg);
    spr.drawString(moonUiText(MOON_UI_NEXT_FULL), 12, 119);
    spr.setTextColor(yellow, bg);
    spr.drawString(dateText, 142, 119);

    formatMoonDate(moonSnapshot.nextNewMoon, dateText, sizeof(dateText));
    spr.setTextColor(grey, bg);
    spr.drawString(moonUiText(MOON_UI_NEXT_NEW), 12, 139);
    spr.setTextColor(white, bg);
    spr.drawString(dateText, 142, 139);
  }

  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(grey, bg);
  spr.drawString(moonUiText(MOON_UI_BACK_HINT), 10, 160);
}
