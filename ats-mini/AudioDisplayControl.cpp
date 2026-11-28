#include "AudioDisplayControl.h"

AudioDisplayControl::AudioDisplayControl()
  : active_(false),
    selecting_(false),
    selectedButton_(Button::HOME),
    spectrumMode_(SpectrumMode::NONE)
{
}

void AudioDisplayControl::enter()
{
  active_ = true;
  selecting_ = false;
  selectedButton_ = Button::HOME;
  spectrumMode_ = SpectrumMode::NONE;
}

void AudioDisplayControl::rotate(int8_t direction)
{
  if(!active_ || !selecting_ || direction == 0)
    return;

  selectedButton_ = nextButton(selectedButton_, direction);
}

AudioDisplayControl::Action AudioDisplayControl::press()
{
  if(!active_)
    return Action::NONE;

  if(!selecting_)
  {
    selecting_ = true;
    selectedButton_ = Button::HOME;
    return Action::NONE;
  }

  const Button activated = selectedButton_;
  clearSelection();

  switch(activated)
  {
    case Button::HOME:
      // HOME leaves Audio Display before the main menu is opened.
      // Closing that menu therefore returns to the normal radio layout.
      exitToRadio();
      return Action::OPEN_MAIN_MENU;

    case Button::VOLUME:
      // The caller opens the existing volume popup; no new popup is created.
      return Action::OPEN_VOLUME_POPUP;

    case Button::SPECTRUM:
      if(spectrumMode_ == SpectrumMode::NONE)
        spectrumMode_ = SpectrumMode::RIDGE_3D;
      else if(spectrumMode_ == SpectrumMode::RIDGE_3D)
        spectrumMode_ = SpectrumMode::FILLED;
      else if(spectrumMode_ == SpectrumMode::FILLED)
        spectrumMode_ = SpectrumMode::NEON_BARS;
      else
      {
        // One further SPECTRUM activation after the three modes returns
        // to the standard radio layout.
        exitToRadio();
        return Action::EXIT_TO_RADIO;
      }
      return Action::SHOW_SPECTRUM;

    case Button::EXIT:
      exitToRadio();
      return Action::EXIT_TO_RADIO;

    case Button::COUNT:
    default:
      return Action::NONE;
  }
}

void AudioDisplayControl::volumePopupClosed()
{
  if(!active_)
    return;

  clearSelection();
}

AudioDisplayControl::State AudioDisplayControl::state() const
{
  State result;
  result.active = active_;
  result.selecting = selecting_;
  result.selectedButton = selectedButton_;
  result.spectrumMode = spectrumMode_;
  return result;
}

void AudioDisplayControl::clearSelection()
{
  selecting_ = false;
}

void AudioDisplayControl::exitToRadio()
{
  active_ = false;
  clearSelection();
  selectedButton_ = Button::HOME;
  spectrumMode_ = SpectrumMode::NONE;
}

AudioDisplayControl::Button AudioDisplayControl::nextButton(
  Button button,
  int8_t direction)
{
  const int8_t count = static_cast<int8_t>(Button::COUNT);
  int8_t index = static_cast<int8_t>(button);
  index = static_cast<int8_t>((index + (direction > 0 ? 1 : count - 1)) % count);
  return static_cast<Button>(index);
}
