#include "AmberwaveFtxUi.h"

#include "AmberwaveFtxLayout.h"
#include "FtxDecoderService.h"
#include "../audio/AudioCaptureService.h"
#include "../DecoderMenuUi.h"
#include "../radio/DecoderFrequencyList.h"
#include "Common.h"
#include "Menu.h"
#include "Storage.h"
#include "Utils.h"

#include <stdio.h>
#include <string.h>

namespace {
FtxDecoderService decoderService;
AmberwaveFtxPresentation presentation;
AmberwaveFtxPresentation::Snapshot snapshot{};
bool pageActive = false;
bool actionsOpen = false;
bool presetMenuOpen = false;
bool volumeAdjusting = false;
uint8_t actionSelection = 0;
uint8_t presetSelection = 0;
uint8_t presetScroll = 0;
DecoderKind presetDecoder = DecoderKind::FT8;
uint8_t restoreNetworkMode = NET_OFF;
bool speakerAmpBefore = true;
bool speakerEnabled = true;
uint32_t lastSnapshotAt = 0;
uint32_t previewStartedAt = 0;
bool previewPending = false;
bool previewActive = false;
bool previewSpeakerWasEnabled = true;
VfoState previewOriginalVfo{};
int16_t previewOriginalBfo = 0;
Band previewTargetBandOriginal{};
int previewTargetBandIndex = -1;
bool previewTargetBandSnapshotValid = false;

constexpr uint32_t kSnapshotRefreshMs = 180;
constexpr uint32_t kPresetPreviewDelayMs = 2000;
constexpr uint8_t kActionCount = 7;

uint8_t presetCount() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i)
    if (kDecoderFrequencyPresets[i].decoder == presetDecoder) ++count;
  if (presetDecoder == DecoderKind::FT8) count += 2;
  return count;
}

const DecoderFrequencyPreset* presetAt(uint8_t wanted) {
  uint8_t index = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i) {
    if (kDecoderFrequencyPresets[i].decoder != presetDecoder) continue;
    if (index++ == wanted) return &kDecoderFrequencyPresets[i];
  }
  if (presetDecoder == DecoderKind::FT8) {
    static const DecoderFrequencyPreset cbPresets[] = {
      {"FT8 11m CH24", 27235, USB, 4, DecoderKind::FT8},
      {"FT8 11m CH25", 27245, USB, 4, DecoderKind::FT8}
    };
    const uint8_t cbIndex = wanted - index;
    if (cbIndex < sizeof(cbPresets) / sizeof(cbPresets[0])) return &cbPresets[cbIndex];
  }
  return nullptr;
}

void setSpeaker(bool enabled) {
  speakerEnabled = enabled;
  // GPIO3 mutes only the L/R speaker output; GPIO11 decoder capture stays live.
  digitalWrite(AUDIO_MUTE, enabled ? LOW : HIGH);
}

void restorePreviewSpeaker() {
  setSpeaker(previewSpeakerWasEnabled);
}

void restorePresetPreview(bool clearSnapshot = true) {
  if (previewActive) {
    if (previewTargetBandSnapshotValid && previewTargetBandIndex >= 0 &&
        previewTargetBandIndex < getTotalBands())
      bands[previewTargetBandIndex] = previewTargetBandOriginal;
    bands[previewOriginalVfo.band].currentFreq = previewOriginalVfo.freq;
    bands[previewOriginalVfo.band].bandMode = previewOriginalVfo.mode;
    bands[previewOriginalVfo.band].currentStepIdx = previewOriginalVfo.stepIdx;
    bands[previewOriginalVfo.band].bandwidthIdx = previewOriginalVfo.bandwidthIdx;
    selectBand(previewOriginalVfo.band, false);
    if (currentBFO != previewOriginalBfo) updateBFO(previewOriginalBfo, true);
  }
  previewPending = false;
  previewActive = false;
  previewStartedAt = 0;
  previewTargetBandIndex = -1;
  previewTargetBandSnapshotValid = false;
  if (clearSnapshot) restorePreviewSpeaker();
}

bool applyPreset(const DecoderFrequencyPreset& preset) {
  int bestBand = -1;
  uint16_t bestSpan = UINT16_MAX;
  for (int i = 0; i < getTotalBands(); ++i) {
    if (bands[i].bandType == FM_BAND_TYPE ||
        preset.frequencyKHz < bands[i].minimumFreq ||
        preset.frequencyKHz > bands[i].maximumFreq) continue;
    const uint16_t span = bands[i].maximumFreq - bands[i].minimumFreq;
    if (span < bestSpan) { bestSpan = span; bestBand = i; }
  }
  if (bestBand < 0) return false;

  previewTargetBandIndex = bestBand;
  previewTargetBandOriginal = bands[bestBand];
  previewTargetBandSnapshotValid = true;
  bands[bestBand].currentFreq = static_cast<uint16_t>(preset.frequencyKHz);
  bands[bestBand].bandMode = preset.modulation;
  bands[bestBand].bandwidthIdx = preset.bandwidthChoice;
  currentBFO = 0;
  selectBand(static_cast<uint8_t>(bestBand), false);
  currentMode = preset.modulation;
  currentFrequency = rx.getFrequency();
  return currentFrequency == preset.frequencyKHz;
}

void schedulePresetPreview(uint32_t now) {
  if (!previewActive && !previewPending) {
    previewOriginalVfo = captureVfo();
    previewOriginalBfo = currentBFO;
  }
  previewPending = true;
  previewStartedAt = now;
}

void startPresetPreview() {
  const DecoderFrequencyPreset* preset = presetAt(presetSelection);
  if (!preset) { previewPending = false; return; }
  previewActive = true;
  if (!applyPreset(*preset)) {
    restorePresetPreview(false);
    return;
  }
  previewPending = false;
  // Briefly open the speaker so the selected frequency can be auditioned.
  previewSpeakerWasEnabled = speakerEnabled;
  setSpeaker(true);
}

void commitPresetPreview() {
  previewPending = false;
  previewActive = false;
  previewStartedAt = 0;
  previewTargetBandIndex = -1;
  previewTargetBandSnapshotValid = false;
  restorePreviewSpeaker();
}

void drawActionsOverlay() {
  if (!actionsOpen) return;
  if (presetMenuOpen) {
    const uint8_t count = presetCount();
    char storage[kDecoderFrequencyPresetCount + 2][40] = {};
    const char* labels[kDecoderFrequencyPresetCount + 2] = {};
    for (uint8_t i = 0; i < count; ++i) {
      const DecoderFrequencyPreset* preset = presetAt(i);
      if (!preset) continue;
      const char* name = preset->label;
      if (!strncmp(name, "FT8 ", 4) || !strncmp(name, "FT4 ", 4)) name += 4;
      snprintf(storage[i], sizeof(storage[i]), "%s  %u.%03u %s", name,
               static_cast<unsigned>(preset->frequencyKHz / 1000),
               static_cast<unsigned>(preset->frequencyKHz % 1000),
               preset->modulation == USB ? "USB" : preset->modulation == LSB ? "LSB" : "AM");
      labels[i] = storage[i];
    }
    const char* title = presetDecoder == DecoderKind::FT4 ? "FT4 FREQUENCIES" : "FT8 FREQUENCIES";
    const char* state = previewPending ? "TUNING..." : previewActive ? "PROBE HEARING" : "READY";
    DecoderMenuUi::draw(title, labels, nullptr, count, presetSelection,
                        "TURN: SELECT / PROBE", "CLICK: APPLY", state);
    return;
  }

  const char* labels[kActionCount] = {
    "FT8 FREQUENCIES", "FT4 FREQUENCIES", "SPEAKER", "VOLUME",
    "NEXT VIEW", "BACK", "EXIT FT8"
  };
  const char* values[kActionCount] = {
    nullptr, nullptr, speakerEnabled ? "ON" : "OFF", nullptr, nullptr, nullptr, nullptr
  };
  char volumeText[8];
  snprintf(volumeText, sizeof(volumeText), "%u", static_cast<unsigned>(volume));
  values[3] = volumeText;
  DecoderMenuUi::draw("AMBERWAVE ACTIONS", labels, values, kActionCount,
                      actionSelection,
                      volumeAdjusting ? "TURN: VOLUME" : "TURN: SELECT",
                      volumeAdjusting ? "CLICK: DONE" : "CLICK: OPEN",
                      volumeAdjusting ? "Shared receiver volume 0-63" : nullptr,
                      true);
}
}

bool amberwaveFtxUiOpen() {
  if (pageActive) return true;
  if (uiLayoutIdx == 9) {
    statusShow("Please change layout first", "GPIO 11 is used by Multi-Spectrum");
    return false;
  }
  if (!clockAvailable()) {
    statusShow("UTC time not available", "Wait for NTP or RDS CT");
    return false;
  }

  restoreNetworkMode = wifiModeIdx;
  netStop();
  if (getWiFiStatus() != 0 ||
      !decoderService.enter(FtxMode::FT8, true, clockAvailable(), false,
                            sharedAudioCapture(), FtxEngine::Experimental)) {
    decoderService.exit();
    netInit(restoreNetworkMode);
    statusShow("Amberwave start failed", "Check UTC and audio input");
    return false;
  }

  speakerAmpBefore = PIN_AMP_EN < 0 || digitalRead(PIN_AMP_EN) == HIGH;
  if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, HIGH);
  // Start audible; this is a decoder-local mute, not the global radio mute.
  setSpeaker(true);
  amberwaveFtxLayoutReset();
  memset(&snapshot, 0, sizeof(snapshot));
  actionsOpen = presetMenuOpen = volumeAdjusting = false;
  actionSelection = presetSelection = presetScroll = 0;
  presetDecoder = DecoderKind::FT8;
  lastSnapshotAt = 0;
  pageActive = true;
  return true;
}

void amberwaveFtxUiExit() {
  if (!pageActive) return;
  restorePresetPreview();
  pageActive = false;
  actionsOpen = presetMenuOpen = volumeAdjusting = false;
  decoderService.exit();
  // Decoder-local mute is always released on exit.
  digitalWrite(AUDIO_MUTE, LOW);
  if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, speakerAmpBefore ? HIGH : LOW);
  netInit(restoreNetworkMode);
  currentCmd = CMD_NONE;
}

void amberwaveFtxUiRotate(int delta) {
  if (!pageActive || !delta) return;
  if (!actionsOpen) {
    amberwaveFtxLayoutRotate(delta);
    return;
  }
  if (volumeAdjusting) {
    int next = static_cast<int>(volume) + (delta > 0 ? 1 : -1);
    if (next < 0) next = 0;
    if (next > 63) next = 63;
    if (next != volume) {
      volume = static_cast<uint8_t>(next);
      rx.setVolume(volume);
      prefsRequestSave(SAVE_SETTINGS);
    }
    return;
  }
  if (presetMenuOpen) {
    const int count = presetCount();
    if (previewActive) {
      restorePresetPreview(false);
      setSpeaker(false);
    }
    int next = static_cast<int>(presetSelection) + (delta > 0 ? 1 : -1);
    if (next < 0) next = count - 1;
    if (next >= count) next = 0;
    presetSelection = static_cast<uint8_t>(next);
    presetScroll = DecoderMenuUi::firstVisible(presetSelection, static_cast<uint8_t>(count));
    schedulePresetPreview(millis());
    return;
  }
  int next = static_cast<int>(actionSelection) + (delta > 0 ? 1 : -1);
  if (next < 0) next = kActionCount - 1;
  if (next >= kActionCount) next = 0;
  actionSelection = static_cast<uint8_t>(next);
}

void amberwaveFtxUiClick() {
  if (!pageActive) return;
  if (!actionsOpen) {
    actionsOpen = true;
    actionSelection = 0;
    volumeAdjusting = presetMenuOpen = false;
    return;
  }
  if (presetMenuOpen) {
    const DecoderFrequencyPreset* preset = presetAt(presetSelection);
    bool applied = previewActive && !previewPending;
    if (!applied && preset) applied = applyPreset(*preset);
    if (applied) commitPresetPreview();
    else restorePresetPreview();
    presetMenuOpen = false;
    actionsOpen = false;
    return;
  }
  if (volumeAdjusting) {
    volumeAdjusting = false;
    return;
  }
  switch (actionSelection) {
    case 0:
    case 1:
      presetDecoder = actionSelection == 0 ? DecoderKind::FT8 : DecoderKind::FT4;
      presetMenuOpen = true;
      presetSelection = presetScroll = 0;
      schedulePresetPreview(millis());
      break;
    case 2:
      setSpeaker(!speakerEnabled);
      break;
    case 3:
      volumeAdjusting = true;
      break;
    case 4:
      amberwaveFtxLayoutRotate(1);
      actionsOpen = false;
      break;
    case 5:
      actionsOpen = false;
      break;
    case 6:
      amberwaveFtxUiExit();
      break;
  }
}

bool amberwaveFtxUiTick(uint32_t now) {
  if (!pageActive) return false;
  bool changed = false;
  if (presetMenuOpen && previewPending &&
      static_cast<uint32_t>(now - previewStartedAt) >= kPresetPreviewDelayMs) {
    startPresetPreview();
    changed = true;
  }
  if (static_cast<uint32_t>(now - lastSnapshotAt) < kSnapshotRefreshMs)
    return changed;
  lastSnapshotAt = now;
  presentation.capture(decoderService, snapshot);
  return true;
}

void drawAmberwaveFtxUi() {
  if (!pageActive) return;
  drawAmberwaveFtxLayout(snapshot);
  drawActionsOverlay();
}
