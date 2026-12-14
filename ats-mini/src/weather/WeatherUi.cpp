#include "WeatherUi.h"
#include "WeatherService.h"
#include "../../Common.h"
#include "../../Menu.h"
#include <WiFi.h>
#include <stdio.h>
#include <math.h>

static uint8_t weatherPage = 0;
static uint8_t weatherAnimationFrame = 0;
static uint32_t lastWeatherAnimationMs = 0;

namespace {
constexpr uint16_t kNight = 0x0841;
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
    const int x1 = x + static_cast<int>(cosf(angle) * (radius + 5));
    const int y1 = y + static_cast<int>(sinf(angle) * (radius + 5));
    const int x2 = x + static_cast<int>(cosf(angle) * (radius + 10));
    const int y2 = y + static_cast<int>(sinf(angle) * (radius + 10));
    spr.drawLine(x1, y1, x2, y2, kSun);
  }
}

void drawCloud(int x, int y, bool dark) {
  const uint16_t color = dark ? kCloudShade : kCloud;
  spr.fillCircle(x - 13, y + 1, 9, color);
  spr.fillCircle(x, y - 5, 13, color);
  spr.fillCircle(x + 13, y + 1, 9, color);
  spr.fillRoundRect(x - 20, y, 40, 12, 6, color);
  spr.drawFastHLine(x - 16, y + 11, 32, dark ? 0x630C : 0xBDF7);
}

void drawWeatherIcon(uint8_t code, int x, int y, uint8_t frame, bool compact = false) {
  const int radius = compact ? 7 : 13;
  if (code == 0) {
    drawSun(x, y, radius);
    return;
  }
  if (code <= 3) {
    drawSun(x - radius, y - radius / 2, radius - 3);
    drawCloud(x + 3, y + 3, false);
    return;
  }
  if (code >= 95) {
    drawCloud(x, y - 4, true);
    const int shift = frame % 3;
    spr.drawLine(x - 2, y + 9, x - 8 + shift, y + 19, kLightning);
    spr.drawLine(x - 8 + shift, y + 19, x - 1 + shift, y + 19, kLightning);
    spr.drawLine(x - 1 + shift, y + 19, x - 6, y + 29, kLightning);
    return;
  }
  if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) {
    drawCloud(x, y - 4, false);
    for (uint8_t i = 0; i < 4; ++i) {
      const int sx = x - 12 + i * 8;
      const int sy = y + 15 + ((frame + i) % 3) * 2;
      spr.drawLine(sx, sy, sx - 2, sy + 4, kSnow);
      spr.drawLine(sx - 2, sy + 2, sx + 1, sy + 2, kSnow);
    }
    return;
  }
  if (code == 45 || code == 48) {
    drawCloud(x, y - 6, true);
    for (uint8_t i = 0; i < 3; ++i)
      spr.drawFastHLine(x - 17 + i * 3, y + 13 + i * 5, 27, 0x8410);
    return;
  }
  drawCloud(x, y - 4, true);
  const uint8_t drops = (code >= 51 && code <= 57) ? 3 : 4;
  for (uint8_t i = 0; i < drops; ++i) {
    const int dx = x - 13 + i * 9;
    const int dy = y + 14 + ((frame + i * 2) % 4) * 3;
    spr.drawLine(dx, dy, dx - 2, dy + 6, kRain);
    spr.drawPixel(dx - 2, dy + 7, 0x9E7F);
  }
}
}

bool weatherUiOpen() {
  weatherPage = 0;
  weatherAnimationFrame = 0;
  lastWeatherAnimationMs = millis();
  weatherService.begin();
  weatherService.update(WiFi.status() == WL_CONNECTED);
  return true;
}

void weatherUiExit() {
  weatherService.stop();
  weatherPage = 0;
  weatherAnimationFrame = 0;
  currentCmd = CMD_PROGRAMMES;
}

void weatherUiRotate(int16_t delta) {
  while (delta > 0) { weatherPage = (weatherPage + 1) % 2; --delta; }
  while (delta < 0) { weatherPage = (weatherPage + 1) % 2; ++delta; }
}

void weatherUiClick() { weatherPage = (weatherPage + 1) % 2; }

bool weatherUiTick(uint32_t now) {
  if (weatherPage != 0) return false;
  const WeatherService::Snapshot state = weatherService.snapshot();
  if (!state.valid) return false;
  const uint8_t code = state.weatherCode;
  const bool animated = (code >= 51 && code <= 86) || code >= 95;
  if (!animated || now - lastWeatherAnimationMs < 180) return false;
  lastWeatherAnimationMs = now;
  ++weatherAnimationFrame;
  return true;
}

void drawWeatherPage() {
  const uint16_t bg = 0x0000, blue = 0x001F, cyan = 0x07FF;
  const uint16_t white = 0xFFFF, grey = 0x8410, yellow = 0xFFE0;
  const WeatherService::Snapshot state = weatherService.snapshot();
  const String postal = weatherService.postalCode();

  spr.fillScreen(bg);
  spr.drawRoundRect(3, 3, spr.width() - 6, spr.height() - 6, 7, blue);
  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextColor(cyan, bg);
  spr.drawString(weatherUiText(WEATHER_UI_TITLE), 10, 7);
  spr.drawFastHLine(9, 27, spr.width() - 18, blue);
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(white, bg);
  spr.drawString(weatherUiText(weatherPage == 0 ? WEATHER_UI_TODAY : WEATHER_UI_NEXT_DAYS), 10, 32);

  if (postal.length() != 5) {
    spr.setTextColor(yellow, bg);
    spr.drawString(weatherUiText(WEATHER_UI_POSTAL_MISSING), 12, 65);
    spr.setTextColor(white, bg);
    spr.drawString(weatherUiText(WEATHER_UI_CONFIG_PATH), 12, 88);
    spr.drawString(weatherUiText(WEATHER_UI_POSTAL_HELP), 12, 105);
  } else if (!state.valid && state.fetching) {
    spr.setTextColor(yellow, bg);
    spr.drawString(weatherUiText(WEATHER_UI_FETCHING), 12, 72);
  } else if (!state.valid && WiFi.status() != WL_CONNECTED) {
    spr.setTextColor(yellow, bg);
    spr.drawString(weatherUiText(WEATHER_UI_WIFI_WAIT), 12, 72);
  } else if (!state.valid) {
    spr.setTextColor(yellow, bg);
    spr.drawString(weatherUiText(WEATHER_UI_NO_DATA), 12, 72);
  } else if (weatherPage == 0) {
    char line[72];
    snprintf(line, sizeof(line), "%s, %s", state.location, state.country);
    spr.setTextColor(white, bg);
    spr.drawString(line, 12, 49);

    drawWeatherIcon(state.weatherCode, spr.width() - 52, 77, weatherAnimationFrame);
    spr.setFont(&lgfx::fonts::Font2);
    spr.setTextColor(cyan, bg);
    snprintf(line, sizeof(line), "%d C", state.temperatureC);
    spr.drawString(line, 12, 62);

    spr.setFont(&lgfx::fonts::Font0);
    spr.setTextColor(white, bg);
    spr.drawString(weatherCondition(state.weatherCode), 12, 87);
    snprintf(line, sizeof(line), "%s: %d / %d C", weatherUiText(WEATHER_UI_HIGH_LOW),
      state.days[0].maximumC, state.days[0].minimumC);
    spr.drawString(line, 12, 105);
    snprintf(line, sizeof(line), "%s: %u%%   %s: %u km/h", weatherUiText(WEATHER_UI_HUMIDITY),
      static_cast<unsigned>(state.humidity), weatherUiText(WEATHER_UI_WIND),
      static_cast<unsigned>(state.windKmh));
    spr.drawString(line, 12, 121);
    snprintf(line, sizeof(line), "%s: %u hPa   %s: %u%%", weatherUiText(WEATHER_UI_PRESSURE),
      static_cast<unsigned>(state.pressureHpa), weatherUiText(WEATHER_UI_RAIN),
      static_cast<unsigned>(state.precipitation));
    spr.drawString(line, 12, 137);
    snprintf(line, sizeof(line), "%s %lu min", weatherUiText(WEATHER_UI_UPDATED),
      static_cast<unsigned long>((millis() - state.updatedAtMs) / 60000UL));
    spr.setTextColor(grey, bg);
    spr.drawString(line, 12, 151);
  } else {
    char line[72];
    for (uint8_t i = 0; i < WeatherService::FORECAST_DAYS; ++i) {
      const int y = 49 + i * 19;
      spr.setTextColor(cyan, bg);
      spr.drawString(state.weekdays[i], 12, y);
      snprintf(line, sizeof(line), "%d / %d C", state.days[i].maximumC, state.days[i].minimumC);
      spr.setTextColor(white, bg);
      spr.drawString(line, 82, y);
      drawWeatherIcon(state.days[i].weatherCode, spr.width() - 78, y + 4, 0, true);
      snprintf(line, sizeof(line), "%u%%", static_cast<unsigned>(state.days[i].precipitationChance));
      spr.setTextColor(grey, bg);
      spr.drawRightString(line, spr.width() - 12, y);
    }
  }

  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(grey, bg);
  spr.drawString(weatherUiText(WEATHER_UI_SOURCE), 10, 155);
  spr.drawString(weatherUiText(WEATHER_UI_BACK_HINT), 10, 164);
}
