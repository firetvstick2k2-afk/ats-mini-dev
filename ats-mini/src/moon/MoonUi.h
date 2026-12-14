#pragma once

#include <stdint.h>

enum MoonUiTextId : uint8_t {
  MOON_UI_TITLE,
  MOON_UI_CURRENT_PHASE,
  MOON_UI_AGE,
  MOON_UI_ILLUMINATION,
  MOON_UI_NEXT_FULL,
  MOON_UI_NEXT_NEW,
  MOON_UI_NO_TIME,
  MOON_UI_BACK_HINT,
  MOON_UI_NEW_MOON,
  MOON_UI_WAXING_CRESCENT,
  MOON_UI_FIRST_QUARTER,
  MOON_UI_WAXING_GIBBOUS,
  MOON_UI_FULL_MOON,
  MOON_UI_WANING_GIBBOUS,
  MOON_UI_LAST_QUARTER,
  MOON_UI_WANING_CRESCENT,
  MOON_UI_COUNT
};

const char* moonUiText(uint8_t id);
bool moonUiOpen();
void moonUiExit();
void moonUiRefresh();
void drawMoonCalendarPage();
