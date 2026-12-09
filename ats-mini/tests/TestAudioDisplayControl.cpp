// Host-side state-machine tests for the isolated Audio Display controller.
// These tests do not link radio, display, encoder, audio, or decoder code.
#include "../AudioDisplayControl.h"
#include <assert.h>
#include <stdio.h>

using Controller = AudioDisplayControl;

static void selectButton(Controller& controller, Controller::Button button)
{
  if(!controller.state().selecting)
    assert(controller.press() == Controller::Action::NONE);

  while(controller.state().selectedButton != button)
    controller.rotate(1);
}

int main()
{
  Controller controller;
  assert(!controller.state().active);
  assert(controller.press() == Controller::Action::NONE);

  controller.enter();
  auto state = controller.state();
  assert(state.active);
  assert(!state.selecting);
  assert(state.selectedButton == Controller::Button::HOME);
  assert(state.spectrumMode == Controller::SpectrumMode::NONE);

  // Rotation is ignored outside selection mode.
  controller.rotate(1);
  assert(controller.state().selectedButton == Controller::Button::HOME);

  // Enter selection and verify forward/backward rotation and wraparound.
  assert(controller.press() == Controller::Action::NONE);
  assert(controller.state().selecting);
  assert(controller.state().selectedButton == Controller::Button::HOME);
  controller.rotate(1);
  assert(controller.state().selectedButton == Controller::Button::VOLUME);
  controller.rotate(-1);
  assert(controller.state().selectedButton == Controller::Button::HOME);
  controller.rotate(-1);
  assert(controller.state().selectedButton == Controller::Button::EXIT);
  controller.rotate(1);
  assert(controller.state().selectedButton == Controller::Button::HOME);
  controller.rotate(0);
  assert(controller.state().selectedButton == Controller::Button::HOME);

  // Volume uses the existing popup; dismissal clears selection only.
  selectButton(controller, Controller::Button::VOLUME);
  assert(controller.press() == Controller::Action::OPEN_VOLUME_POPUP);
  state = controller.state();
  assert(state.active && !state.selecting);
  controller.volumePopupClosed();
  assert(controller.state().active && !controller.state().selecting);

  // Spectrum sequence follows the three supplied visual references.
  selectButton(controller, Controller::Button::SPECTRUM);
  assert(controller.press() == Controller::Action::SHOW_SPECTRUM);
  assert(controller.state().spectrumMode == Controller::SpectrumMode::RIDGE_3D);

  selectButton(controller, Controller::Button::SPECTRUM);
  assert(controller.press() == Controller::Action::SHOW_SPECTRUM);
  assert(controller.state().spectrumMode == Controller::SpectrumMode::FILLED);

  selectButton(controller, Controller::Button::SPECTRUM);
  assert(controller.press() == Controller::Action::SHOW_SPECTRUM);
  assert(controller.state().spectrumMode == Controller::SpectrumMode::NEON_BARS);

  selectButton(controller, Controller::Button::SPECTRUM);
  assert(controller.press() == Controller::Action::EXIT_TO_RADIO);
  assert(!controller.state().active);
  assert(controller.state().spectrumMode == Controller::SpectrumMode::NONE);

  // Re-entry starts fresh; HOME closes Audio Display before opening the menu.
  controller.enter();
  selectButton(controller, Controller::Button::HOME);
  assert(controller.press() == Controller::Action::OPEN_MAIN_MENU);
  assert(!controller.state().active);

  // X/EXIT also returns to the normal radio layout.
  controller.enter();
  selectButton(controller, Controller::Button::EXIT);
  assert(controller.press() == Controller::Action::EXIT_TO_RADIO);
  assert(!controller.state().active);
  assert(!controller.state().selecting);

  puts("TestAudioDisplayControl: all tests passed");
  return 0;
}
