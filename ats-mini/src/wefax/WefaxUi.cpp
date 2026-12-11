#include "WefaxUi.h"
#include "WefaxService.h"
#include "../DecoderMenuUi.h"
#include "../radio/DecoderFrequencyList.h"
#include "Common.h"
#include "Menu.h"
#include "Utils.h"
#include "../../MultiSpectrumCapture.h"
#include <stdio.h>
#include <string.h>

extern bool updateBFO(int newBFO, bool wrap);

namespace {
WefaxService& service = sharedWefaxService();
bool pageActive = false;
bool menuOpen = false;
bool menuEditing = false;
bool presetMenuOpen = false;
uint8_t menuIndex = 0;
uint8_t presetSelection = 0;
int viewOffset = 0;
uint8_t restoreNetworkMode = NET_OFF;
uint32_t lastRefresh = 0;
constexpr uint32_t kWefaxPresetPreviewDelayMs = 2000;
constexpr uint8_t kMenuCount = 6;
VfoState presetOriginalVfo{};
int16_t presetOriginalBfo = 0;
bool presetOriginalValid = false;
Band presetTargetBandOriginal{};
int presetTargetBandIndex = -1;
bool presetTargetBandSnapshotValid = false;
bool presetPreviewPending = false;
bool presetPreviewActive = false;
uint32_t presetPreviewStartedAt = 0;
bool presetPreviewSpeakerWasEnabled = true;
bool presetPreviewSpeakerForced = false;
bool presetPreviewSelectionMuted = false;
bool presetPreviewAmpWasEnabled = true;
bool presetPreviewAmpForced = false;
bool wefaxAudioMuteBefore = true;
bool wefaxAmpBefore = true;
bool wefaxAudioStateSaved = false;
constexpr uint16_t kImageWidth = 280;
constexpr uint16_t kImageHeight = 104;

uint8_t presetCount() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i)
    if (kDecoderFrequencyPresets[i].decoder == DecoderKind::WEFAX) ++count;
  return count;
}

const DecoderFrequencyPreset* presetAt(uint8_t wanted) {
  uint8_t index = 0;
  for (uint8_t i = 0; i < kDecoderFrequencyPresetCount; ++i) {
    if (kDecoderFrequencyPresets[i].decoder != DecoderKind::WEFAX) continue;
    if (index++ == wanted) return &kDecoderFrequencyPresets[i];
  }
  return nullptr;
}

bool applyPreset(const DecoderFrequencyPreset& preset);
void restoreWefaxPresetPreviewAudio() {
  if (presetPreviewSpeakerForced || presetPreviewSelectionMuted) {
    digitalWrite(AUDIO_MUTE, presetPreviewSpeakerWasEnabled ? LOW : HIGH);
    presetPreviewSpeakerForced = false;
    presetPreviewSelectionMuted = false;
  }
  if (presetPreviewAmpForced) {
    if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, presetPreviewAmpWasEnabled ? HIGH : LOW);
    presetPreviewAmpForced = false;
  }
}
void enableWefaxPresetPreviewAudio() {
  if (digitalRead(AUDIO_MUTE) != LOW && !presetPreviewSelectionMuted && !presetPreviewSpeakerForced) {
    presetPreviewSpeakerWasEnabled = false;
    presetPreviewSpeakerForced = true;
  }
  if (PIN_AMP_EN >= 0 && digitalRead(PIN_AMP_EN) != HIGH && !presetPreviewAmpForced) {
    presetPreviewAmpWasEnabled = false;
    presetPreviewAmpForced = true;
  }
  if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, HIGH);
  presetPreviewSelectionMuted = false;
  digitalWrite(AUDIO_MUTE, LOW);
}
void restoreWefaxPresetTargetBand() {
  if (presetTargetBandSnapshotValid && presetTargetBandIndex >= 0 &&
      presetTargetBandIndex < getTotalBands())
    bands[presetTargetBandIndex] = presetTargetBandOriginal;
  presetTargetBandIndex = -1;
  presetTargetBandSnapshotValid = false;
}
void restoreWefaxPresetPreview() {
  if (presetOriginalValid && presetPreviewActive) {
    restoreWefaxPresetTargetBand();
    Band& saved = bands[presetOriginalVfo.band];
    saved.currentFreq = presetOriginalVfo.freq;
    saved.bandMode = presetOriginalVfo.mode;
    saved.currentStepIdx = presetOriginalVfo.stepIdx;
    saved.bandwidthIdx = presetOriginalVfo.bandwidthIdx;
    selectBand(presetOriginalVfo.band, false);
    if (currentBFO != presetOriginalBfo) updateBFO(presetOriginalBfo, true);
  }
  presetOriginalValid = false;
  presetPreviewPending = false;
  presetPreviewActive = false;
  presetPreviewStartedAt = 0;
  restoreWefaxPresetTargetBand();
  restoreWefaxPresetPreviewAudio();
}
void scheduleWefaxPresetPreview(uint32_t now) {
  if (!presetOriginalValid) {
    presetOriginalVfo = captureVfo();
    presetOriginalBfo = currentBFO;
    presetOriginalValid = true;
  }
  presetPreviewPending = true;
  presetPreviewStartedAt = now;
}
void startWefaxPresetPreview() {
  restoreWefaxPresetTargetBand();
  const DecoderFrequencyPreset* preset = presetAt(presetSelection);
  if (!preset || !presetOriginalValid) { presetPreviewPending = false; return; }
  presetPreviewActive = true;
  if (!applyPreset(*preset)) { restoreWefaxPresetPreview(); return; }
  presetPreviewPending = false;
  enableWefaxPresetPreviewAudio();
}
void commitWefaxPresetPreview() {
  presetOriginalValid = false;
  presetTargetBandIndex = -1;
  presetTargetBandSnapshotValid = false;
  presetPreviewPending = false;
  presetPreviewActive = false;
  presetPreviewStartedAt = 0;
  restoreWefaxPresetPreviewAudio();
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
  presetTargetBandIndex = bestBand;
  presetTargetBandOriginal = bands[bestBand];
  presetTargetBandSnapshotValid = true;
  bands[bestBand].currentFreq = static_cast<uint16_t>(preset.frequencyKHz);
  bands[bestBand].bandMode = preset.modulation;
  bands[bestBand].bandwidthIdx = preset.bandwidthChoice;
  selectBand(static_cast<uint8_t>(bestBand), false);
  currentMode = preset.modulation;
  currentFrequency = rx.getFrequency();
  if (currentBFO != preset.recommendedBfoHz)
    updateBFO(preset.recommendedBfoHz, true);
  currentFrequency = rx.getFrequency();
  bands[bandIdx].currentFreq = currentFrequency;
  return currentFrequency == preset.frequencyKHz;
}

void drawImage(const WefaxStatus& status) {
  spr.fillSprite(0x0000);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0xFFFF);
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  char frequency[24];
  const int32_t dialMilliKHz = static_cast<int32_t>(currentFrequency) * 1000 + currentBFO;
  snprintf(frequency, sizeof(frequency), "%ld.%03ld",
           static_cast<long>(dialMilliKHz / 1000),
           static_cast<long>(abs(dialMilliKHz % 1000)));
  const int width = spr.drawString(frequency, 8, 4);
  spr.setFont(FONT_SMALL);
  spr.setTextColor(DecoderMenuUi::kCyan);
  spr.drawString("kHz", 12 + width, 16);
  const char* state = status.state == wefax::IMAGE ? "RECEIVING IMAGE" :
                      status.state == wefax::PHASING ? "PHASING" :
                      status.state == wefax::START ? "START TONE" : "WAITING";
  spr.setTextDatum(TR_DATUM);
  spr.drawString(state, 312, 10);
  char detail[48];
  snprintf(detail, sizeof(detail), "ROWS %lu  OFFSET %+d Hz  SLANT %+d ppm",
           static_cast<unsigned long>(status.totalRows),
           static_cast<int>(status.offsetHz), static_cast<int>(status.ppm));
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(DecoderMenuUi::kMuted);
  spr.drawString(detail, 8, 34);

  spr.drawRect(19, 51, kImageWidth + 2, kImageHeight + 2, DecoderMenuUi::kBlue);
  uint8_t row[wefax::WIDTH];
  uint16_t pixels[kImageWidth];
  const uint32_t available = status.totalRows - status.oldestRow;
  const uint32_t viewRows = available > static_cast<uint32_t>(viewOffset)
    ? available - static_cast<uint32_t>(viewOffset) : 0;
  const uint16_t shown = static_cast<uint16_t>(viewRows < kImageHeight ? viewRows : kImageHeight);
  const uint32_t newest = status.totalRows ? status.totalRows - 1 - static_cast<uint32_t>(viewOffset) : 0;
  const uint16_t top = kImageHeight - shown;
  for (uint16_t y = 0; y < shown; ++y) {
    const uint32_t rowNumber = newest - (shown - 1 - y);
    if (!service.copyRow(rowNumber, row, sizeof(row))) continue;
    for (uint16_t x = 0; x < kImageWidth; ++x) {
      const uint8_t grey = row[(static_cast<uint32_t>(x) * wefax::WIDTH) / kImageWidth];
      pixels[x] = static_cast<uint16_t>(((grey >> 3) << 11) | ((grey >> 2) << 5) | (grey >> 3));
    }
    spr.pushImage(20, 52 + top + y, kImageWidth, 1, pixels);
  }
  spr.setFont(FONT_SMALL);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(DecoderMenuUi::kMuted);
  spr.drawString("CLICK: ACTIONS   TURN: SCROLL IMAGE   HOLD: EXIT", 160, 170);
}

void drawActionsMenu() {
  static const char* const labels[kMenuCount] = {
    "WEFAX FREQUENCIES", "START FROM HERE", "STOP RECEIVING",
    "CLEAR IMAGE", "SLANT CORRECTION", "EXIT WEFAX"
  };
  static char ppm[16];
  snprintf(ppm, sizeof(ppm), "%+d ppm", service.slantPpm());
  const char* values[kMenuCount] = {nullptr, nullptr, nullptr, nullptr, ppm, nullptr};
  DecoderMenuUi::draw("WEFAX ACTIONS", labels, values, kMenuCount, menuIndex,
                      "TURN: SELECT", menuEditing ? "TURN: ADJUST" : "CLICK: OPEN");
}

void drawPresetMenu() {
  const uint8_t count = presetCount();
  const uint8_t first = DecoderMenuUi::firstVisible(presetSelection, count);
  const uint8_t visible = count < DecoderMenuUi::kVisibleRows ? count : DecoderMenuUi::kVisibleRows;
  static char labels[3][40];
  const char* rows[3] = {nullptr, nullptr, nullptr};
  for (uint8_t row = 0; row < visible; ++row) {
    const auto* preset = presetAt(first + row);
    if (!preset) continue;
    snprintf(labels[row], sizeof(labels[row]), "%s", preset->label);
    rows[row] = labels[row];
  }
  spr.fillSprite(0x0000);
  const char* previewStatus = presetPreviewPending ? "TUNING..." : presetPreviewActive ? "TUNED" : "READY";
  DecoderMenuUi::draw("WEFAX FREQUENCIES", rows, nullptr, visible,
                      static_cast<uint8_t>(presetSelection - first),
                      "TURN: FREQUENCY", "CLICK: APPLY", previewStatus);
  char counter[24];
  snprintf(counter, sizeof(counter), "%u / %u",
           static_cast<unsigned>(presetSelection + 1), static_cast<unsigned>(count));
  spr.setFont(FONT_SMALL);
  spr.setTextColor(DecoderMenuUi::kCyan);
  spr.setTextDatum(TR_DATUM);
  spr.drawString(counter, 296, 15);
}
}

bool wefaxUiOpen() {
  if (decoderInputBlockedByLayout()) {
    statusShow("Please change layout first", "GPIO 11 is used by Multi-Spectrum");
    return false;
  }
  restoreNetworkMode = wifiModeIdx;
  netStop();
  wefaxAudioMuteBefore = digitalRead(AUDIO_MUTE) == HIGH;
  wefaxAmpBefore = PIN_AMP_EN < 0 || digitalRead(PIN_AMP_EN) == HIGH;
  if (getWiFiStatus() != 0 || !service.enter()) {
    service.exit();
    netInit(restoreNetworkMode);
    statusShow("WEFAX decoder start failed", "Check audio input and Wi-Fi");
    return false;
  }
  wefaxAudioStateSaved = true;
  if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, HIGH);
  digitalWrite(AUDIO_MUTE, LOW);
  presetPreviewSpeakerWasEnabled = true;
  presetPreviewAmpWasEnabled = true;
  currentFrequency = rx.getFrequency();
  bands[bandIdx].currentFreq = currentFrequency;
  presetOriginalValid = false;
  presetTargetBandIndex = -1;
  presetTargetBandSnapshotValid = false;
  presetPreviewPending = presetPreviewActive = false;
  presetPreviewSpeakerForced = presetPreviewSelectionMuted = false;
  presetPreviewAmpForced = false;
  pageActive = true;
  menuOpen = false;
  menuEditing = false;
  presetMenuOpen = false;
  menuIndex = 0;
  presetSelection = 0;
  viewOffset = 0;
  lastRefresh = 0;
  return true;
}

void wefaxUiExit() {
  if (!pageActive) return;
  restoreWefaxPresetPreview();
  pageActive = false;
  service.exit();
  if (wefaxAudioStateSaved) {
    digitalWrite(AUDIO_MUTE, wefaxAudioMuteBefore ? HIGH : LOW);
    if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, wefaxAmpBefore ? HIGH : LOW);
    wefaxAudioStateSaved = false;
  }
  currentFrequency = rx.getFrequency();
  bands[bandIdx].currentFreq = currentFrequency;
  menuOpen = menuEditing = presetMenuOpen = false;
  netInit(restoreNetworkMode);
  currentCmd = CMD_NONE;
}

void wefaxUiRotate(int16_t delta) {
  if (!pageActive || !delta) return;
  if (menuOpen) {
    if (presetMenuOpen) {
      if (presetPreviewActive) {
        digitalWrite(AUDIO_MUTE, HIGH);
        presetPreviewSelectionMuted = true;
      }
      const int count = presetCount();
      int next = static_cast<int>(presetSelection) + (delta > 0 ? 1 : -1);
      if (next < 0) next = count - 1;
      if (next >= count) next = 0;
      presetSelection = static_cast<uint8_t>(next);
      scheduleWefaxPresetPreview(millis());
      return;
    }
    if (menuEditing && menuIndex == 4) {
      service.setSlantPpm(service.slantPpm() + (delta > 0 ? 25 : -25));
      return;
    }
    int next = static_cast<int>(menuIndex) + (delta > 0 ? 1 : -1);
    if (next < 0) next = kMenuCount - 1;
    if (next >= kMenuCount) next = 0;
    menuIndex = static_cast<uint8_t>(next);
    return;
  }
  viewOffset += delta > 0 ? 10 : -10;
  if (viewOffset < 0) viewOffset = 0;
  WefaxStatus status;
  service.getStatus(status);
  const uint32_t available = status.totalRows - status.oldestRow;
  const int maxOffset = static_cast<int>(available > kImageHeight
    ? available - kImageHeight : 0);
  if (viewOffset > maxOffset) viewOffset = maxOffset;
}

void wefaxUiClick() {
  if (!pageActive) return;
  if (!menuOpen) { menuOpen = true; menuIndex = 0; return; }
  if (presetMenuOpen) {
    const auto* preset = presetAt(presetSelection);
    bool applied = presetPreviewActive && !presetPreviewPending;
    if (!applied && preset) {
      restoreWefaxPresetTargetBand();
      presetPreviewActive = true;
      applied = applyPreset(*preset);
      if (applied) enableWefaxPresetPreviewAudio();
    }
    if (applied) {
      commitWefaxPresetPreview();
      service.clear();
      viewOffset = 0;
      presetMenuOpen = false;
      menuOpen = false;
    } else {
      restoreWefaxPresetPreview();
      statusShow("WEFAX preset failed", "No matching receiver band");
    }
    return;
  }
  if (menuEditing) { menuEditing = false; return; }
  switch (menuIndex) {
    case 0:
      presetMenuOpen = true;
      presetSelection = 0;
      scheduleWefaxPresetPreview(millis());
      break;
    case 1: service.start(); menuOpen = false; break;
    case 2: service.stop(); menuOpen = false; break;
    case 3: service.clear(); viewOffset = 0; menuOpen = false; break;
    case 4: menuEditing = true; break;
    case 5: wefaxUiExit(); break;
  }
}

bool wefaxUiTick(uint32_t now) {
  if (!pageActive) return false;
  bool changed = false;
  if (presetMenuOpen && presetPreviewPending &&
      static_cast<uint32_t>(now - presetPreviewStartedAt) >= kWefaxPresetPreviewDelayMs) {
    startWefaxPresetPreview();
    changed = true;
  }
  if (static_cast<uint32_t>(now - lastRefresh) < 150) return changed;
  lastRefresh = now;
  return true;
}

void drawWefaxDecoderPage() {
  if (!pageActive) return;
  if (presetMenuOpen) { drawPresetMenu(); return; }
  if (menuOpen) { drawActionsMenu(); return; }
  WefaxStatus status;
  service.getStatus(status);
  drawImage(status);
}
