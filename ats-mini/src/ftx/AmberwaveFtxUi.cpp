#include "AmberwaveFtxUi.h"

#include "AmberwaveFtxLayout.h"
#include "FtxDecoderService.h"
#include "../audio/AudioCaptureService.h"
#include "Common.h"
#include "Menu.h"
#include "Utils.h"

namespace {
FtxDecoderService decoderService;
AmberwaveFtxPresentation presentation;
AmberwaveFtxPresentation::Snapshot snapshot{};
bool pageActive = false;
bool actionsOpen = false;
uint8_t actionSelection = 0;
uint8_t restoreNetworkMode = NET_OFF;
bool speakerAmpBefore = true;
bool audioMuteBefore = true;
uint32_t lastSnapshotAt = 0;

constexpr uint32_t kSnapshotRefreshMs = 180;
constexpr uint8_t kActionCount = 3;

void drawActionsOverlay() {
  if (!actionsOpen) return;
  const int w = 190, h = 88;
  const int x = (spr.width() - w) / 2;
  const int y = (spr.height() - h) / 2;
  spr.fillRoundRect(x, y, w, h, 7, 0x0841);
  spr.drawRoundRect(x, y, w, h, 7, 0x07FF);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0x07FF, 0x0841);
  spr.drawString("AMBERWAVE ACTIONS", x + w / 2, y + 11, FONT_SMALL);
  const char* labels[kActionCount] = {"NEXT VIEW", "EXIT", "BACK"};
  for (uint8_t i = 0; i < kActionCount; ++i) {
    const int rowY = y + 25 + i * 18;
    if (i == actionSelection) {
      spr.fillRoundRect(x + 8, rowY, w - 16, 17, 3, 0x001F);
      spr.setTextColor(0xFFFF, 0x001F);
    } else {
      spr.setTextColor(0xFFFF, 0x0841);
    }
    spr.drawString(labels[i], x + w / 2, rowY + 8, FONT_SMALL);
  }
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
  audioMuteBefore = digitalRead(AUDIO_MUTE) == HIGH;
  if (PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, HIGH);
  digitalWrite(AUDIO_MUTE, HIGH);

  amberwaveFtxLayoutReset();
  memset(&snapshot, 0, sizeof(snapshot));
  actionsOpen = false;
  actionSelection = 0;
  lastSnapshotAt = 0;
  pageActive = true;
  return true;
}

void amberwaveFtxUiExit() {
  if (!pageActive) return;
  pageActive = false;
  actionsOpen = false;
  decoderService.exit();
  digitalWrite(AUDIO_MUTE, audioMuteBefore ? HIGH : LOW);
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
    return;
  }
  switch (actionSelection) {
    case 0:
      amberwaveFtxLayoutRotate(1);
      actionsOpen = false;
      break;
    case 1:
      amberwaveFtxUiExit();
      break;
    default:
      actionsOpen = false;
      break;
  }
}

bool amberwaveFtxUiTick(uint32_t now) {
  if (!pageActive || static_cast<uint32_t>(now - lastSnapshotAt) < kSnapshotRefreshMs)
    return false;
  lastSnapshotAt = now;
  presentation.capture(decoderService, snapshot);
  return true;
}

void drawAmberwaveFtxUi() {
  if (!pageActive) return;
  drawAmberwaveFtxLayout(snapshot);
  drawActionsOverlay();
}
