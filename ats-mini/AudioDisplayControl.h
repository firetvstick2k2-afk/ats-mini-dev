#ifndef AUDIO_DISPLAY_CONTROL_H
#define AUDIO_DISPLAY_CONTROL_H

#include <stdint.h>

// Standalone input/state controller for the Audio Display.
// This module deliberately has no dependency on the radio, encoder, display,
// decoder, or audio-capture implementation.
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
    Button selectedButton;
    SpectrumMode spectrumMode;
  };

  AudioDisplayControl();

  // Start a fresh Audio Display session.
  void enter();

  // Encoder input. Rotation direction is normalized to -1 or +1.
  void rotate(int8_t direction);

  // Pressing the encoder enters selection mode, or activates the selection.
  Action press();

  // Call after the existing volume popup has been dismissed.
  // The Audio Display stays active, with no button selected.
  void volumePopupClosed();

  // Read-only state for the eventual UI adapter.
  State state() const;

private:
  bool active_;
  bool selecting_;
  Button selectedButton_;
  SpectrumMode spectrumMode_;

  void clearSelection();
  void exitToRadio();
  static Button nextButton(Button button, int8_t direction);
};

#endif // AUDIO_DISPLAY_CONTROL_H
