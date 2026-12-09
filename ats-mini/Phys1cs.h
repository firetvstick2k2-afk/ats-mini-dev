#ifndef PHYS1CS_H
#define PHYS1CS_H

#include "Common.h"

bool phys1csBrowse(int16_t enc);
bool phys1csClick(bool shortPress);
bool phys1csEditing();
int phys1csSelection();
uint32_t phys1csDigitStep(int selection);
bool phys1csDoDigit(int16_t enc);

#endif
