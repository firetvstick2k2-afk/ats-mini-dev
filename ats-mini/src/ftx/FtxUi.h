#pragma once

#include "FtxDecoder.h"

bool ftxUiOpen(FtxMode mode, FtxEngine engine = FtxEngine::Original);
void ftxUiExit();
void ftxUiClick();
void ftxUiRotate(int delta);
bool ftxUiTick(uint32_t now);
void drawFtxDecoderPage();
