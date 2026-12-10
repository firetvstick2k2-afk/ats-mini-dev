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
constexpr uint8_t kMenuCount=5;
const char* const kActions[kMenuCount]={"NAVTEX FREQUENCIES","CLEAR TEXT","RESET DECODER","BACK","EXIT NAVTEX"};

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
bool tunePreset(const DecoderFrequencyPreset& preset) {
  int best=-1; uint16_t span=UINT16_MAX;
  for(int i=0;i<getTotalBands();++i) {
    if(bands[i].bandType==FM_BAND_TYPE || preset.frequencyKHz<bands[i].minimumFreq ||
       preset.frequencyKHz>bands[i].maximumFreq) continue;
    uint16_t candidate=bands[i].maximumFreq-bands[i].minimumFreq;
    if(candidate<span) { span=candidate; best=i; }
  }
  if(best<0) return false;
  bands[best].currentFreq=static_cast<uint16_t>(preset.frequencyKHz);
  bands[best].bandMode=preset.modulation;
  bands[best].bandwidthIdx=preset.bandwidthChoice;
  currentBFO=0;
  selectBand(static_cast<uint8_t>(best),false);
  currentMode=preset.modulation;
  currentFrequency=rx.getFrequency();
  return currentFrequency==preset.frequencyKHz;
}
}

bool navtexUiOpen() {
  if(decoderInputBlockedByLayout()) {
    statusShow("Please change layout first","GPIO 11 is used by Multi-Spectrum");
    return false;
  }
  restoreNetworkMode=wifiModeIdx;
  netStop();
  if(getWiFiStatus()!=0 || !service.enter()) {
    service.exit(); netInit(restoreNetworkMode);
    statusShow("NAVTEX decoder start failed","Check Wi-Fi and GPIO 11 audio input");
    return false;
  }
  currentFrequency=rx.getFrequency();
  bands[bandIdx].currentFreq=currentFrequency;
  menuOpen=presetMenuOpen=false;
  menuIndex=presetIndex=0;
  pageActive=true;
  lastRefresh=0;
  return true;
}
void navtexUiExit() {
  if(!pageActive) return;
  pageActive=false; menuOpen=presetMenuOpen=false;
  service.exit();
  currentFrequency=rx.getFrequency();
  bands[bandIdx].currentFreq=currentFrequency;
  netInit(restoreNetworkMode);
  currentCmd=CMD_NONE;
}
void navtexUiRotate(int16_t delta) {
  if(!pageActive || !delta) return;
  if(presetMenuOpen) {
    int next=static_cast<int>(presetIndex)+(delta>0?1:-1);
    const int count=presetCount();
    if(next<0) next=count-1;
    if(next>=count) next=0;
    presetIndex=static_cast<uint8_t>(next);
  } else if(menuOpen) {
    int next=static_cast<int>(menuIndex)+delta;
    while(next<0) next+=kMenuCount;
    menuIndex=static_cast<uint8_t>(next%kMenuCount);
  }
}
void navtexUiClick() {
  if(!pageActive) return;
  if(!menuOpen) { menuOpen=true; menuIndex=0; return; }
  if(presetMenuOpen) {
    const DecoderFrequencyPreset* p=presetAt(presetIndex);
    if(p && !tunePreset(*p)) statusShow("NAVTEX tune failed","No matching receiver band");
    presetMenuOpen=false; menuOpen=false; service.resetDecoder(); return;
  }
  switch(menuIndex) {
    case 0: presetMenuOpen=true; presetIndex=0; break;
    case 1: service.clearText(); break;
    case 2: service.resetDecoder(); break;
    case 3: menuOpen=false; break;
    case 4: navtexUiExit(); break;
  }
}
bool navtexUiTick(uint32_t now) {
  if(!pageActive || static_cast<uint32_t>(now-lastRefresh)<100) return false;
  lastRefresh=now; service.update(); return true;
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
      const char* labels[3]={};
      for(uint8_t i=0;i<count && i<3;++i) {
        const auto* p=presetAt(i);
        labels[i]=p?p->label:"";
      }
      DecoderMenuUi::draw("NAVTEX FREQUENCIES",labels,nullptr,count,presetIndex,
        "TURN: SELECT","CLICK: TUNE","USB DIAL FREQUENCIES");
    } else {
      DecoderMenuUi::draw("NAVTEX ACTIONS",kActions,nullptr,kMenuCount,menuIndex,
        "TURN: SELECT","CLICK: OPEN","SITOR-B / CCIR 476",true);
    }
  }
}
