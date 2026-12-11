#include "NavtexUi.h"
#include "NavtexService.h"
#include "../DecoderMenuUi.h"
#include "../DecoderPageLayout.h"
#include "../../MultiSpectrumCapture.h"
#include "../radio/DecoderFrequencyList.h"
#include "Common.h"
#include "Menu.h"
#include "Utils.h"
#include <stdio.h>
#include <string.h>

extern bool updateBFO(int newBFO, bool wrap);

namespace {
NavtexService service;
bool pageActive=false, menuOpen=false, presetMenuOpen=false;
uint8_t menuIndex=0, presetIndex=0;
uint8_t restoreNetworkMode=NET_OFF;
uint32_t lastRefresh=0;
constexpr uint32_t kNavtexPresetPreviewDelayMs=2000;
constexpr uint8_t kMenuCount=5;
const char* const kActions[kMenuCount]={"NAVTEX FREQUENCIES","CLEAR TEXT","RESET DECODER","BACK","EXIT NAVTEX"};
VfoState presetOriginalVfo{};
int16_t presetOriginalBfo=0;
bool presetOriginalValid=false;
Band presetTargetBandOriginal{};
int presetTargetBandIndex=-1;
bool presetTargetBandSnapshotValid=false;
bool presetPreviewPending=false, presetPreviewActive=false;
uint32_t presetPreviewStartedAt=0;
bool presetPreviewSpeakerWasEnabled=true, presetPreviewSpeakerForced=false, presetPreviewSelectionMuted=false;
bool presetPreviewAmpWasEnabled=true, presetPreviewAmpForced=false;
bool navtexAudioMuteBefore=true, navtexAmpBefore=true, navtexAudioStateSaved=false;

uint8_t presetCount() {
  uint8_t count=0;
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i)
    if(kDecoderFrequencyPresets[i].decoder==DecoderKind::NAVTEX) ++count;
  return count;
}
const DecoderFrequencyPreset* presetAt(uint8_t wanted) {
  uint8_t index=0;
  for(uint8_t i=0;i<kDecoderFrequencyPresetCount;++i) {
    if(kDecoderFrequencyPresets[i].decoder!=DecoderKind::NAVTEX) continue;
    if(index++==wanted) return &kDecoderFrequencyPresets[i];
  }
  return nullptr;
}
void restoreNavtexPresetPreviewAudio() {
  if(presetPreviewSpeakerForced || presetPreviewSelectionMuted) {
    digitalWrite(AUDIO_MUTE,presetPreviewSpeakerWasEnabled?LOW:HIGH);
    presetPreviewSpeakerForced=false;
    presetPreviewSelectionMuted=false;
  }
  if(presetPreviewAmpForced) {
    if(PIN_AMP_EN>=0) digitalWrite(PIN_AMP_EN,presetPreviewAmpWasEnabled?HIGH:LOW);
    presetPreviewAmpForced=false;
  }
}
void enableNavtexPresetPreviewAudio() {
  if(digitalRead(AUDIO_MUTE)!=LOW && !presetPreviewSelectionMuted && !presetPreviewSpeakerForced) {
    presetPreviewSpeakerWasEnabled=false;
    presetPreviewSpeakerForced=true;
  }
  if(PIN_AMP_EN>=0 && digitalRead(PIN_AMP_EN)!=HIGH && !presetPreviewAmpForced) {
    presetPreviewAmpWasEnabled=false;
    presetPreviewAmpForced=true;
  }
  if(PIN_AMP_EN>=0) digitalWrite(PIN_AMP_EN,HIGH);
  presetPreviewSelectionMuted=false;
  digitalWrite(AUDIO_MUTE,LOW);
}
void restorePresetTargetBand() {
  if(presetTargetBandSnapshotValid && presetTargetBandIndex>=0 && presetTargetBandIndex<getTotalBands())
    bands[presetTargetBandIndex]=presetTargetBandOriginal;
  presetTargetBandIndex=-1;
  presetTargetBandSnapshotValid=false;
}
void restoreNavtexPresetPreview() {
  if(presetOriginalValid && presetPreviewActive) {
    restorePresetTargetBand();
    Band& saved=bands[presetOriginalVfo.band];
    saved.currentFreq=presetOriginalVfo.freq;
    saved.bandMode=presetOriginalVfo.mode;
    saved.currentStepIdx=presetOriginalVfo.stepIdx;
    saved.bandwidthIdx=presetOriginalVfo.bandwidthIdx;
    selectBand(presetOriginalVfo.band,false);
    if(currentBFO!=presetOriginalBfo) updateBFO(presetOriginalBfo,true);
  }
  presetOriginalValid=false;
  presetPreviewPending=false;
  presetPreviewActive=false;
  presetPreviewStartedAt=0;
  restorePresetTargetBand();
  restoreNavtexPresetPreviewAudio();
}
void scheduleNavtexPresetPreview(uint32_t now) {
  if(!presetOriginalValid) {
    presetOriginalVfo=captureVfo();
    presetOriginalBfo=currentBFO;
    presetOriginalValid=true;
  }
  presetPreviewPending=true;
  presetPreviewStartedAt=now;
}
bool tunePreset(const DecoderFrequencyPreset& preset) {
  int best=-1;
  uint16_t span=UINT16_MAX;
  for(int i=0;i<getTotalBands();++i) {
    if(bands[i].bandType==FM_BAND_TYPE || preset.frequencyKHz<bands[i].minimumFreq ||
       preset.frequencyKHz>bands[i].maximumFreq) continue;
    uint16_t candidate=bands[i].maximumFreq-bands[i].minimumFreq;
    if(candidate<span) { span=candidate; best=i; }
  }
  if(best<0) return false;
  presetTargetBandIndex=best;
  presetTargetBandOriginal=bands[best];
  presetTargetBandSnapshotValid=true;
  bands[best].currentFreq=static_cast<uint16_t>(preset.frequencyKHz);
  bands[best].bandMode=preset.modulation;
  bands[best].bandwidthIdx=preset.bandwidthChoice;
  currentBFO=0;
  selectBand(static_cast<uint8_t>(best),false);
  currentMode=preset.modulation;
  currentFrequency=rx.getFrequency();
  return currentFrequency==preset.frequencyKHz;
}
void startNavtexPresetPreview() {
  restorePresetTargetBand();
  const DecoderFrequencyPreset* preset=presetAt(presetIndex);
  if(!preset || !presetOriginalValid) { presetPreviewPending=false; return; }
  presetPreviewActive=true;
  if(!tunePreset(*preset)) { restoreNavtexPresetPreview(); return; }
  presetPreviewPending=false;
  enableNavtexPresetPreviewAudio();
}
void commitNavtexPresetPreview() {
  presetOriginalValid=false;
  presetTargetBandIndex=-1;
  presetTargetBandSnapshotValid=false;
  presetPreviewPending=false;
  presetPreviewActive=false;
  presetPreviewStartedAt=0;
  restoreNavtexPresetPreviewAudio();
}
void acceptNavtexPreset() {
  const DecoderFrequencyPreset* preset=presetAt(presetIndex);
  bool applied=presetPreviewActive && !presetPreviewPending;
  if(!applied && preset) {
    restorePresetTargetBand();
    presetPreviewActive=true;
    applied=tunePreset(*preset);
    if(applied) enableNavtexPresetPreviewAudio();
  }
  if(applied) commitNavtexPresetPreview();
  else { restoreNavtexPresetPreview(); statusShow("NAVTEX tune failed","No matching receiver band"); }
  presetMenuOpen=false;
  menuOpen=false;
  service.resetDecoder();
}
}

bool navtexUiOpen() {
  if(decoderInputBlockedByLayout()) {
    statusShow("Please change layout first","GPIO 11 is used by Multi-Spectrum");
    return false;
  }
  restoreNetworkMode=wifiModeIdx;
  netStop();
  navtexAudioMuteBefore=digitalRead(AUDIO_MUTE)==HIGH;
  navtexAmpBefore=PIN_AMP_EN<0 || digitalRead(PIN_AMP_EN)==HIGH;
  if(getWiFiStatus()!=0 || !service.enter()) {
    service.exit(); netInit(restoreNetworkMode);
    statusShow("NAVTEX decoder start failed","Check Wi-Fi and GPIO 11 audio input");
    return false;
  }
  navtexAudioStateSaved=true;
  if(PIN_AMP_EN>=0) digitalWrite(PIN_AMP_EN,HIGH);
  digitalWrite(AUDIO_MUTE,LOW);
  presetPreviewSpeakerWasEnabled=true;
  presetPreviewAmpWasEnabled=true;
  currentFrequency=rx.getFrequency();
  bands[bandIdx].currentFreq=currentFrequency;
  menuOpen=presetMenuOpen=false;
  menuIndex=presetIndex=0;
  presetOriginalValid=false;
  presetTargetBandIndex=-1;
  presetTargetBandSnapshotValid=false;
  presetPreviewPending=presetPreviewActive=false;
  presetPreviewSpeakerForced=presetPreviewSelectionMuted=false;
  presetPreviewAmpForced=false;
  pageActive=true;
  lastRefresh=0;
  return true;
}
void navtexUiExit() {
  if(!pageActive) return;
  restoreNavtexPresetPreview();
  pageActive=false; menuOpen=presetMenuOpen=false;
  service.exit();
  if(navtexAudioStateSaved) {
    digitalWrite(AUDIO_MUTE,navtexAudioMuteBefore?HIGH:LOW);
    if(PIN_AMP_EN>=0) digitalWrite(PIN_AMP_EN,navtexAmpBefore?HIGH:LOW);
    navtexAudioStateSaved=false;
  }
  currentFrequency=rx.getFrequency();
  bands[bandIdx].currentFreq=currentFrequency;
  netInit(restoreNetworkMode);
  currentCmd=CMD_NONE;
}
void navtexUiRotate(int16_t delta) {
  if(!pageActive || !delta) return;
  if(presetMenuOpen) {
    if(presetPreviewActive) { digitalWrite(AUDIO_MUTE,HIGH); presetPreviewSelectionMuted=true; }
    const int count=presetCount();
    if(count==0) return;
    int next=static_cast<int>(presetIndex)+(delta>0?1:-1);
    if(next<0) next=count-1;
    if(next>=count) next=0;
    presetIndex=static_cast<uint8_t>(next);
    scheduleNavtexPresetPreview(millis());
  } else if(menuOpen) {
    int next=static_cast<int>(menuIndex)+delta;
    while(next<0) next+=kMenuCount;
    menuIndex=static_cast<uint8_t>(next%kMenuCount);
  }
}
void navtexUiClick() {
  if(!pageActive) return;
  if(!menuOpen) { menuOpen=true; menuIndex=0; return; }
  if(presetMenuOpen) { acceptNavtexPreset(); return; }
  switch(menuIndex) {
    case 0: presetMenuOpen=true; presetIndex=0; scheduleNavtexPresetPreview(millis()); break;
    case 1: service.clearText(); break;
    case 2: service.resetDecoder(); break;
    case 3: menuOpen=false; break;
    case 4: navtexUiExit(); break;
  }
}
bool navtexUiTick(uint32_t now) {
  if(!pageActive) return false;
  bool changed=false;
  if(presetMenuOpen && presetPreviewPending &&
     static_cast<uint32_t>(now-presetPreviewStartedAt)>=kNavtexPresetPreviewDelayMs) {
    startNavtexPresetPreview();
    changed=true;
  }
  if(static_cast<uint32_t>(now-lastRefresh)<100) return changed;
  lastRefresh=now;
  service.update();
  return true;
}
void drawNavtexDecoderPage() {
  const bool locked=service.signal();
  const bool synced=service.synced();
  navtex::Header header=service.header();
  char status[64];
  if(header.station) {
    snprintf(status,sizeof(status),"%s  STN %c  %s  %02u",
      synced?"SYNC":"SEARCH",header.station,navtex::typeName(header.type),
      static_cast<unsigned>(header.serial));
  } else snprintf(status,sizeof(status),"%s  SITOR-B  100 Bd",synced?"SYNC":locked?"SIGNAL":"SEARCH");
  DecoderPageLayout::draw(currentFrequency,status,service.text(),
    "WAITING FOR NAVTEX SIGNAL...",locked?500:0,500,nullptr,true);
  spr.setTextDatum(MC_DATUM); spr.setTextColor(0x07FF); spr.setFont(FONT_SMALL);
  spr.drawString("CLICK: ACTIONS  LONG PRESS: EXIT",160,162);
  if(menuOpen) {
    if(presetMenuOpen) {
      const uint8_t count=presetCount();
      const char* labels[kDecoderFrequencyPresetCount]={};
      for(uint8_t i=0;i<count && i<kDecoderFrequencyPresetCount;++i) {
        const auto* p=presetAt(i);
        labels[i]=p?p->label:"";
      }
      const char* previewStatus=presetPreviewPending?"TUNING...":presetPreviewActive?"TUNED":"READY";
      DecoderMenuUi::draw("NAVTEX FREQUENCIES",labels,nullptr,count,presetIndex,
        "TURN: SELECT","CLICK: APPLY",previewStatus);
    } else {
      DecoderMenuUi::draw("NAVTEX ACTIONS",kActions,nullptr,kMenuCount,menuIndex,
        "TURN: SELECT","CLICK: OPEN","SITOR-B / CCIR 476",true);
    }
  }
}
