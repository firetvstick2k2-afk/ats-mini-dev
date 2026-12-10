#pragma once
#include <stdint.h>
bool navtexUiOpen();
void navtexUiExit();
bool navtexUiTick(uint32_t now);
void navtexUiRotate(int16_t delta);
void navtexUiClick();
void drawNavtexDecoderPage();
