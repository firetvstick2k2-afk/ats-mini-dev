#pragma once

#include <Arduino.h>

bool amberwaveFtxUiOpen();
void amberwaveFtxUiExit();
void amberwaveFtxUiClick();
void amberwaveFtxUiRotate(int delta);
bool amberwaveFtxUiTick(uint32_t now);
void drawAmberwaveFtxUi();
