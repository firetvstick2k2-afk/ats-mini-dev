#include "Phys1cs.h"
#include "Menu.h"

// Seven selectable areas: volume, five frequency digits, and seek.
static uint8_t selectedArea = 5;

uint32_t phys1csDigitStep(int selection)
{
  static const uint32_t steps[] = {10000000UL, 1000000UL, 100000UL, 10000UL, 1000UL};
  if(selection < 1) selection = 1;
  if(selection > 5) selection = 5;
  return steps[selection - 1] * (currentMode == FM ? 10UL : 1UL);
}

int phys1csSelection()
{
  if(currentCmd == CMD_VOLUME) return 0;
  if(currentCmd == CMD_SEEK) return 6;
  if(currentCmd == CMD_FREQ)
  {
    uint32_t step = getFreqInputStep();
    for(int digit = 1; digit <= 5; ++digit)
      if(step >= phys1csDigitStep(digit)) return digit;
    return 5;
  }
  if(currentCmd != CMD_NONE) return -1;
  return selectedArea;
}

bool phys1csEditing()
{
  return currentCmd == CMD_VOLUME || currentCmd == CMD_FREQ || currentCmd == CMD_SEEK;
}

bool phys1csBrowse(int16_t enc)
{
  if(currentCmd != CMD_NONE || !enc) return false;
  selectedArea = (selectedArea + enc % 7 + 7) % 7;
  return true;
}

bool phys1csClick(bool shortPress)
{
  int selection = phys1csSelection();
  if(selection < 0) return false;

  if(!shortPress)
  {
    if(phys1csEditing()) currentCmd = CMD_NONE;
    else if(selection == 0) currentCmd = CMD_VOLUME;
    else if(selection == 6) currentCmd = CMD_SEEK;
    else
    {
      selectedArea = selection;
      resetFreqInputPos();
      const uint32_t target = phys1csDigitStep(selection);
      for(int i = 0; i < 24 && getFreqInputStep() != target; ++i)
      {
        if(getFreqInputStep() < target) doSelectDigit(1);
        else doSelectDigit(-1);
        if((getFreqInputStep() == target)) break;
      }
      currentCmd = CMD_FREQ;
    }
    return true;
  }

  if(phys1csEditing())
  {
    currentCmd = CMD_NONE;
    return true;
  }
  selectedArea = selection;
  if(selection == 0) currentCmd = CMD_VOLUME;
  else if(selection == 6) currentCmd = CMD_SEEK;
  else
  {
    resetFreqInputPos();
    const uint32_t target = phys1csDigitStep(selection);
    for(int i = 0; i < 24 && getFreqInputStep() != target; ++i)
    {
      if(getFreqInputStep() < target) doSelectDigit(1);
      else doSelectDigit(-1);
    }
    currentCmd = CMD_FREQ;
  }
  return true;
}
