#include "WeatherUi.h"
#include "WeatherService.h"
#include "../../Common.h"
#include "../../Menu.h"
#include <WiFi.h>
#include <stdio.h>
#include <math.h>

static uint8_t weatherPage = 0;

namespace {
constexpr uint16_t kCloud = 0x7BEF;
constexpr uint16_t kCloudShade = 0x4208;
constexpr uint16_t kRain = 0x4D7F;
constexpr uint16_t kSun = 0xFFE0;
constexpr uint16_t kSnow = 0xFFFF;
constexpr uint16_t kLightning = 0xFEC0;

const char* weatherCondition(uint8_t code) {
  if (code == 0) return weatherUiText(WEATHER_UI_CLEAR);
  if (code <= 3) return weatherUiText(WEATHER_UI_CLOUDY);
  if (code == 45 || code == 48) return weatherUiText(WEATHER_UI_FOG);
  if (code >= 51 && code <= 57) return weatherUiText(WEATHER_UI_DRIZZLE);
  if (code >= 61 && code <= 67) return weatherUiText(WEATHER_UI_RAIN_CONDITION);
  if (code >= 71 && code <= 77) return weatherUiText(WEATHER_UI_SNOW);
  if (code >= 80 && code <= 82) return weatherUiText(WEATHER_UI_SHOWERS);
  if (code >= 85 && code <= 86) return weatherUiText(WEATHER_UI_SNOW);
  if (code >= 95) return weatherUiText(WEATHER_UI_THUNDER);
  return weatherUiText(WEATHER_UI_NO_DATA);
}

void drawSun(int x, int y, int radius) {
  spr.fillCircle(x, y, radius, kSun);
  spr.drawCircle(x, y, radius + 1, 0xFDB0);
  for (uint8_t ray = 0; ray < 8; ++ray) {
    const float angle = ray * 0.785398f;
    const int x1 = x + static_cast<int>(cosf(angle) * (radius + 4));
    const int y1 = y + static_cast<int>(sinf(angle) * (radius + 4));
    const int x2 = x + static_cast<int>(cosf(angle) * (radius + 8));
    const int y2 = y + static_cast<int>(sinf(angle) * (radius + 8));
    spr.drawLine(x1, y1, x2, y2, kSun);
  }
}

void drawCloud(int x, int y, bool dark, int scale) {
  const uint16_t color = dark ? kCloudShade : kCloud;
  const int r = scale;
  spr.fillCircle(x - r, y + 1, r - 2, color);
  spr.fillCircle(x, y - 4, r, color);
  spr.fillCircle(x + r, y + 1, r - 2, color);
  spr.fillRoundRect(x - r - 5, y, 2 * r + 10, r, r / 2, color);
}

void drawWeatherIcon(uint8_t code, int x, int y, bool compact = false) {
  const int radius = compact ? 6 : 12;
  if (code == 0) {
    drawSun(x, y, radius);
    return;
  }
  if (code <= 3) {
    drawSun(x - radius, y - radius / 2, radius - 3);
    drawCloud(x + 3, y + 3, false, compact ? 7 : 12);
    return;
  }
  if (code >= 95) {
    drawCloud(x, y - 4, true, compact ? 7 : 12);
    spr.drawLine(x - 2, y + 7, x - 8, y + 16, kLightning);
    spr.drawLine(x - 8, y + 16, x - 1, y + 16, kLightning);
    spr.drawLine(x - 1, y + 16, x - 6, y + 25, kLightning);
    return;
  }
  if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) {
    drawCloud(x, y - 4, false, compact ? 7 : 12);
    for (uint8_t i = 0; i < 3; ++i) {
      const int sx = x - 9 + i * 9;
      spr.drawLine(sx, y + 11, sx - 2, y + 16, kSnow);
      spr.drawLine(sx - 2, y + 13, sx + 1, y + 13, kSnow);
    }
    return;
  }
  if (code == 45 || code == 48) {
    drawCloud(x, y - 5, true, compact ? 7 : 12);
    for (uint8_t i = 0; i < 3; ++i)
      spr.drawFastHLine(x - 13 + i * 2, y + 10 + i * 4, 25, 0x8410);
    return;
  }
  drawCloud(x, y - 4, true, compact ? 7 : 12);
  const uint8_t drops = (code >= 51 && code <= 57) ? 2 : 3;
  for (uint8_t i = 0; i < drops; ++i) {
    const int dx = x - 9 + i * 9;
    spr.drawLine(dx, y + 11, dx - 2, y + 17, kRain);
  }
}

void drawFrame() {
  const uint16_t blue = 0x001F;
  spr.fillScreen(0x0000);
  spr.drawRoundRect(3, 3, spr.width() - 6, spr.height() - 6, 7, blue);
  spr.drawFastHLine(9, 26, spr.width() - 18, blue);
}

void drawStatusMessage(const char* message, uint16_t color) {
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(color, 0x0000);
  spr.drawString(message, 12, 70);
}
}

bool weatherUiOpen() {
  weatherPage = 0;
  weatherService.begin();
  weatherService.update(WiFi.status() == WL_CONNECTED);
  return true;
}

void weatherUiExit() {
  weatherService.stop();
  weatherPage = 0;
  currentCmd = CMD_PROGRAMMES;
}

void weatherUiRotate(int16_t delta) {
  while (delta > 0) { weatherPage = (weatherPage + 1) % 2; --delta; }
  while (delta < 0) { weatherPage = (weatherPage + 1) % 2; ++delta; }
}

void weatherUiClick() { weatherPage = (weatherPage + 1) % 2; }

// Weather symbols are intentionally static local drawings; no animation worker
// or periodic redraw is needed for this compact display.
bool weatherUiTick(uint32_t) { return false; }

void drawWeatherPage() {
  const uint16_t bg = 0x0000;
  const uint16_t white = 0xFFFF, grey = 0x8410, yellow = 0xFFE0;
  const WeatherService::Snapshot state = weatherService.snapshot();
  const String postal = weatherService.postalCode();

  drawFrame();
  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextColor(white, bg);
  spr.drawString(weatherUiText(WEATHER_UI_TITLE), 10, 7);
  spr.setFont(&lgfx::fonts::Font0);

  if (postal.length() != 5) {
    drawStatusMessage(weatherUiText(WEATHER_UI_POSTAL_MISSING), yellow);
    spr.setTextColor(white, bg);
    spr.drawString(weatherUiText(WEATHER_UI_CONFIG_PATH), 12, 90);
    spr.drawString(weatherUiText(WEATHER_UI_POSTAL_HELP), 12, 107);
    return;
  }
  if (!state.valid) {
    drawStatusMessage(weatherUiText(state.fetching ? WEATHER_UI_FETCHING :
      (WiFi.status() != WL_CONNECTED ? WEATHER_UI_WIFI_WAIT : WEATHER_UI_NO_DATA)), yellow);
    return;
  }

  char line[72];
  if (weatherPage == 0) {
    // Original MiniOS "Today" composition: location/status header, large
    // current conditions, then four compact values along the bottom.
    snprintf(line, sizeof(line), "%s, %s", state.location, state.country);
    spr.setTextColor(white, bg);
    spr.drawString(line, 12, 29);
    snprintf(line, sizeof(line), "%s %lu min", weatherUiText(WEATHER_UI_UPDATED),
      static_cast<unsigned long>((millis() - state.updatedAtMs) / 60000UL));
    spr.setTextColor(grey, bg);
    spr.drawRightString(line, spr.width() - 12, 29);

    spr.setFont(&lgfx::fonts::Font2);
    spr.setTextColor(white, bg);
    snprintf(line, sizeof(line), "%d C", state.temperatureC);
    spr.drawString(line, 18, 49);
    drawWeatherIcon(state.weatherCode, 235, 68, false);

    spr.setFont(&lgfx::fonts::Font0);
    spr.setTextColor(white, bg);
    spr.drawString(weatherCondition(state.weatherCode), 18, 91);

    spr.setTextColor(grey, bg);
    snprintf(line, sizeof(line), "%s: %u%%", weatherUiText(WEATHER_UI_HUMIDITY),
      static_cast<unsigned>(state.humidity));
    spr.drawString(line, 14, 119);
    snprintf(line, sizeof(line), "%s: %u km/h", weatherUiText(WEATHER_UI_WIND),
      static_cast<unsigned>(state.windKmh));
    spr.drawString(line, 166, 119);
    snprintf(line, sizeof(line), "%s: %u%%", weatherUiText(WEATHER_UI_RAIN),
      static_cast<unsigned>(state.precipitation));
    spr.drawString(line, 14, 140);
    snprintf(line, sizeof(line), "%s: %u hPa", weatherUiText(WEATHER_UI_PRESSURE),
      static_cast<unsigned>(state.pressureHpa));
    spr.drawString(line, 166, 140);
  } else {
    // Five forecast cards in one horizontal row, as specified by MiniOS.
    spr.setTextColor(grey, bg);
    spr.drawString(weatherUiText(WEATHER_UI_NEXT_DAYS), 12, 30);
    const int cardWidth = 58;
    const int startX = 8;
    for (uint8_t i = 0; i < 5; ++i) {
      const int center = startX + i * 62 + cardWidth / 2;
      if (i > 0) spr.drawFastVLine(startX + i * 62 - 3, 48, 101, 0x001F);
      spr.setTextDatum(TC_DATUM);
      spr.setTextColor(white, bg);
      spr.drawString(state.weekdays[i], center, 48);
      drawWeatherIcon(state.days[i].weatherCode, center, 76, true);
      spr.setFont(&lgfx::fonts::Font0);
      snprintf(line, sizeof(line), "%d/%d", state.days[i].maximumC, state.days[i].minimumC);
      spr.setTextColor(white, bg);
      spr.drawString(line, center, 105);
      snprintf(line, sizeof(line), "%u%%", static_cast<unsigned>(state.days[i].precipitationChance));
      spr.setTextColor(grey, bg);
      spr.drawString(line, center, 128);
    }
    spr.setTextDatum(TL_DATUM);
  }

  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(grey, bg);
  spr.drawString(weatherUiText(WEATHER_UI_SOURCE), 10, 155);
  spr.drawString(weatherUiText(WEATHER_UI_BACK_HINT), 210, 155);
}
