#ifndef AUDIO_DISPLAY_CONTROL_H
#define AUDIO_DISPLAY_CONTROL_H

#include <stdint.h>

// Standalone input/state controller for Multi Spectrum.
// No dependency on the radio, encoder, display, decoder, or capture service.
class AudioDisplayControl
{
public:
  enum class Button : uint8_t
  {
    HOME = 0,
    VOLUME,
    SPECTRUM,
    EXIT,
    COUNT
  };

  enum class SpectrumMode : uint8_t
  {
    NONE = 0,
    RIDGE_3D,
    FILLED,
    NEON_BARS
  };

  enum class Action : uint8_t
  {
    NONE = 0,
    OPEN_MAIN_MENU,
    OPEN_VOLUME_POPUP,
    SHOW_SPECTRUM,
    EXIT_TO_RADIO
  };

  struct State
  {
    bool active;
    bool selecting;
    bool selectingSpectrum;
    Button selectedButton;
    SpectrumMode spectrumMode;
  };

  AudioDisplayControl();

  void enter();
  void rotate(int8_t direction);
  Action press();
  void volumePopupClosed();
  State state() const;

private:
  bool active_;
  bool selecting_;
  bool selectingSpectrum_;
  Button selectedButton_;
  SpectrumMode spectrumMode_;

  void clearSelection();
  void exitToRadio();
  static Button nextButton(Button button, int8_t direction);
  static SpectrumMode nextSpectrum(SpectrumMode mode, int8_t direction);
};

#endif // AUDIO_DISPLAY_CONTROL_H
