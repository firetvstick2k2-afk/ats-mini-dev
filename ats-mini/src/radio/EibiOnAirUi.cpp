#include "EibiOnAirUi.h"
#include "../../Common.h"
#include "../../Menu.h"
#include "../../EIBI.h"
#include "../../Utils.h"
#include "../DecoderMenuUi.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

namespace {
bool active=false, actions=false, clockReady=false;
uint8_t utcDay=0;
uint16_t utcMinute=0;
uint16_t bandMin=0, bandMax=65535;
size_t selected=0, resultCount=0;
uint32_t lastRefresh=0;
StationSchedule currentEntry{};
static const char* actionLabels[]={"TUNE STATION","REFRESH LIST","BACK","EXIT"};
static constexpr uint8_t actionCount=4;

void refreshList() {
  clockReady=eibiGetUtcNow(utcDay,utcMinute);
  resultCount=clockReady?eibiOnAirCount(utcDay,utcMinute,bandMin,bandMax,nullptr):0;
  if(selected>=resultCount) selected=resultCount?resultCount-1:0;
  if(resultCount) eibiOnAirRead(selected,utcDay,utcMinute,currentEntry,bandMin,bandMax,nullptr);
}
bool tuneStation(const StationSchedule &entry) {
  int best=-1; uint32_t width=UINT32_MAX;
  for(int i=0;i<getTotalBands();++i) {
    const Band &candidate=bands[i];
    if(candidate.bandType==FM_BAND_TYPE || entry.freq<candidate.minimumFreq || entry.freq>candidate.maximumFreq) continue;
    const uint32_t span=candidate.maximumFreq-candidate.minimumFreq;
    if(span<width) { width=span; best=i; }
  }
  if(best<0) return false;
  Band &target=bands[best];
  target.bandMode=AM;
  target.currentFreq=entry.freq;
  target.bandwidthIdx=defaultBwIdx[AM];
  target.currentStepIdx=defaultStepIdx[AM];
  selectBand(static_cast<uint8_t>(best),false);
  clearStationInfo();
  identifyFrequency(currentFrequency+currentBFO/1000);
  return true;
}
}

bool eibiOnAirUiOpen() {
  if(!eibiAvailable()) {
    statusShow("EiBi schedule missing","Load the latest EiBi schedule first");
    return false;
  }
  active=true; actions=false; selected=0; bandMin=0; bandMax=65535;
  refreshList(); lastRefresh=millis(); return true;
}
void eibiOnAirUiExit() { active=false; actions=false; currentCmd=CMD_NONE; }
void eibiOnAirUiRotate(int16_t delta) {
  if(!active || !delta) return;
  if(actions) {
    int next=static_cast<int>(selected)+delta;
    while(next<0) next+=actionCount;
    selected=static_cast<size_t>(next%actionCount);
    return;
  }
  if(!resultCount) return;
  int next=static_cast<int>(selected)+delta;
  while(next<0) next+=static_cast<int>(resultCount);
  selected=static_cast<size_t>(next%resultCount);
  eibiOnAirRead(selected,utcDay,utcMinute,currentEntry,bandMin,bandMax,nullptr);
}
void eibiOnAirUiClick() {
  if(!active) return;
  if(!actions) { actions=true; selected=0; return; }
  switch(selected) {
    case 0:
      if(resultCount && tuneStation(currentEntry)) { actions=false; currentCmd=CMD_NONE; active=false; }
      else statusShow("EiBi tune failed","No compatible receiver band");
      break;
    case 1: selected=0; actions=false; refreshList(); break;
    case 2: actions=false; selected=0; refreshList(); break;
    case 3: eibiOnAirUiExit(); break;
  }
}
bool eibiOnAirUiTick(uint32_t now) {
  if(!active || actions || static_cast<uint32_t>(now-lastRefresh)<1000) return false;
  lastRefresh=now;
  uint8_t day; uint16_t minute;
  if(eibiGetUtcNow(day,minute) && (day!=utcDay || minute!=utcMinute)) {
    refreshList(); return true;
  }
  return false;
}
void drawEibiOnAirPage() {
  spr.fillSprite(0x0000);
  spr.setFont(FONT_SMALL); spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0x07FF);
  spr.drawString("EiBi  ON AIR",8,5);
  char utc[24];
  if(clockReady) snprintf(utc,sizeof(utc),"UTC %02u:%02u",utcMinute/60,utcMinute%60);
  else snprintf(utc,sizeof(utc),"UTC CLOCK NOT SET");
  spr.setTextDatum(TR_DATUM); spr.setTextColor(0xFFFF);
  spr.drawString(utc,312,5);
  spr.drawFastHLine(8,25,304,0x001F);
  if(!eibiAvailable()) {
    spr.setTextDatum(MC_DATUM); spr.drawString("NO EIBI SCHEDULE",160,80);
    spr.drawString("LOAD SCHEDULE IN SETTINGS",160,103);
  } else if(!clockReady) {
    spr.setTextDatum(MC_DATUM); spr.drawString("UTC TIME UNAVAILABLE",160,78);
    spr.drawString("SYNCHRONIZE CLOCK FIRST",160,101);
  } else if(!resultCount) {
    spr.setTextDatum(MC_DATUM); spr.drawString("NO STATIONS ON AIR",160,80);
    spr.drawString("TRY ANOTHER TIME OR BAND",160,103);
  } else {
    const size_t first=selected>1?selected-1:0;
    for(uint8_t row=0;row<3;++row) {
      size_t index=first+row; if(index>=resultCount) break;
      StationSchedule entry{};
      if(!eibiOnAirRead(index,utcDay,utcMinute,entry,bandMin,bandMax,nullptr)) continue;
      const int y=34+row*36;
      if(index==selected) { spr.fillRoundRect(6,y-3,308,32,3,0x001F); spr.fillRect(6,y-3,3,32,0x07FF); }
      char freq[18]; snprintf(freq,sizeof(freq),"%u kHz",entry.freq);
      spr.setTextDatum(TL_DATUM); spr.setTextColor(index==selected?0x07FF:0xFFFF);
      spr.drawString(freq,13,y);
      spr.setTextColor(0xFFFF); spr.drawString(entry.name,104,y);
      char meta[24]; snprintf(meta,sizeof(meta),"%s  %s",entry.itu,entry.lang);
      spr.setTextColor(0x7BEF); spr.drawString(meta,104,y+15);
      char time[16]; snprintf(time,sizeof(time),"%02d:%02d-%02d:%02d",
        entry.start_h,entry.start_m,entry.end_h==24?0:entry.end_h,entry.end_m);
      spr.setTextDatum(TR_DATUM); spr.drawString(time,305,y+15);
    }
    char count[24]; snprintf(count,sizeof(count),"%u / %u",static_cast<unsigned>(selected+1),static_cast<unsigned>(resultCount));
    spr.setTextDatum(TR_DATUM); spr.setTextColor(0x07FF); spr.drawString(count,310,145);
  }
  spr.setTextDatum(MC_DATUM); spr.setTextColor(0x7BEF);
  spr.drawString("TURN: STATION  CLICK: ACTIONS  LONG: EXIT",160,162);
  if(actions) DecoderMenuUi::draw("EiBi ACTIONS",actionLabels,nullptr,actionCount,static_cast<uint8_t>(selected),
    "TURN: SELECT","CLICK: OPEN","ON-AIR STATION",true);
}
