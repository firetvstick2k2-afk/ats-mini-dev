#pragma once
#include <stdint.h>
bool eibiOnAirUiOpen();
void eibiOnAirUiExit();
void eibiOnAirUiRotate(int16_t delta);
void eibiOnAirUiClick();
bool eibiOnAirUiTick(uint32_t now);
void drawEibiOnAirPage();
