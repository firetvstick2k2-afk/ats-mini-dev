#pragma once

#include "AmberwaveFtxPresentation.h"

// Isolated Amberwave presentation layer. The caller owns decoder lifecycle and
// supplies a fresh snapshot; this module owns only the selected view.
enum class AmberwaveFtxView : uint8_t {
  Split = 0,
  Waterfall = 1,
  Log = 2,
  Map = 3
};

void amberwaveFtxLayoutReset();
void amberwaveFtxLayoutRotate(int steps);
AmberwaveFtxView amberwaveFtxLayoutView();
void drawAmberwaveFtxLayout(const AmberwaveFtxPresentation::Snapshot& snapshot);
