#ifndef PHYS1CS_GRAPHICS_H
#define PHYS1CS_GRAPHICS_H

#include "Common.h"

enum Phys1csTypeface { PHYS_SMALL, PHYS_BODY, PHYS_LARGE, PHYS_DIGITS, PHYS_COMPACT, PHYS_VOLUME };
int phys1csTextWidth(const char *text, Phys1csTypeface face);
// align: -1 = left, 0 = center, 1 = right. Background must match the filled surface.
void phys1csText(const char *text, int x, int y, Phys1csTypeface face,
                 uint16_t foreground, uint16_t background, int align = -1);

#endif // PHYS1CS_GRAPHICS_H
