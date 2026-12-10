#pragma once
#include <stdint.h>

bool wefaxUiOpen();
void wefaxUiExit();
void wefaxUiRotate(int16_t delta);
void wefaxUiClick();
bool wefaxUiTick(uint32_t now);
void drawWefaxDecoderPage();
