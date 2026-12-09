#include "AudioDisplayControl.h"

AudioDisplayControl::AudioDisplayControl()
  : active_(false),
    selecting_(false),
    selectingSpectrum_(false),
    selectedButton_(Button::HOME),
    spectrumMode_(SpectrumMode::NONE)
{
}

void AudioDisplayControl::enter()
{
  active_ = true;
  selecting_ = false;
  selectingSpectrum_ = false;
  selectedButton_ = Button::HOME;
  spectrumMode_ = SpectrumMode::NONE;
}

void AudioDisplayControl::rotate(int8_t direction)
{
  if(!active_ || !selecting_ || direction == 0)
    return;

  if(selectingSpectrum_)
    spectrumMode_ = nextSpectrum(spectrumMode_, direction);
  else
    selectedButton_ = nextButton(selectedButton_, direction);
}

AudioDisplayControl::Action AudioDisplayControl::press()
{
  if(!active_)
    return Action::NONE;

  if(!selecting_)
  {
    selecting_ = true;
    selectingSpectrum_ = false;
    selectedButton_ = Button::HOME;
    return Action::NONE;
  }

  if(selectingSpectrum_)
  {
    selectingSpectrum_ = false;
    selecting_ = false;
    return Action::SHOW_SPECTRUM;
  }

  switch(selectedButton_)
  {
    case Button::HOME:
      // Keep Multi Spectrum active while the main menu is open so returning
      // from Wi-Fi or radio settings restores this exact layout and mode.
      clearSelection();
      return Action::OPEN_MAIN_MENU;

    case Button::VOLUME:
      clearSelection();
      return Action::OPEN_VOLUME_POPUP;

    case Button::SPECTRUM:
      if(spectrumMode_ == SpectrumMode::NONE)
        spectrumMode_ = SpectrumMode::RIDGE_3D;
      selectingSpectrum_ = true;
      return Action::NONE;

    case Button::EXIT:
      // X only leaves the top-bar selection mode; Multi Spectrum stays active.
      clearSelection();
      return Action::NONE;

    case Button::COUNT:
    default:
      clearSelection();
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
  result.selectingSpectrum = selectingSpectrum_;
  result.selectedButton = selectedButton_;
  result.spectrumMode = spectrumMode_;
  return result;
}

void AudioDisplayControl::clearSelection()
{
  selecting_ = false;
  selectingSpectrum_ = false;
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

AudioDisplayControl::SpectrumMode AudioDisplayControl::nextSpectrum(
  SpectrumMode mode,
  int8_t direction)
{
  const int8_t count = 3;
  int8_t index = static_cast<int8_t>(mode) - 1;
  index = static_cast<int8_t>((index + (direction > 0 ? 1 : count - 1) + count) % count);
  return static_cast<SpectrumMode>(index + 1);
}
