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
struct BandFilter { const char *label; uint16_t min; uint16_t max; };
static const BandFilter bandFilters[] = {
  {"ALLE", 150, 65535},
  {"LW/MW", 150, 3000},
  {"90-60M", 3000, 5100},
  {"49-31M", 5100, 10000},
  {"25-19M", 10000, 16000},
  {"16-13M", 16000, 22000},
  {"12-10M", 22000, 30000}
};
static constexpr uint8_t bandFilterCount = sizeof(bandFilters) / sizeof(bandFilters[0]);
bool active=false, actions=false, clockReady=false;
uint8_t utcDay=0, bandFilterIndex=0, languageIndex=0;
uint16_t utcMinute=0, bandMin=0, bandMax=65535;
size_t selected=0, resultCount=0, languageCount=0;
uint32_t lastRefresh=0;
StationSchedule currentEntry{};
char languageFilter[4] = "";
char languageCodes[64][4] = {};
static constexpr uint8_t actionCount=6;

void loadLanguages() {
  languageCount=eibiLanguageCount();
  if(languageCount>64) languageCount=64;
  for(size_t i=0;i<languageCount;i++) {
    languageCodes[i][0]='\0';
    eibiLanguageRead(i,languageCodes[i]);
    languageCodes[i][3]='\0';
  }
  if(languageIndex>languageCount) languageIndex=0;
  if(languageIndex==0) languageFilter[0]='\0';
  else memcpy(languageFilter,languageCodes[languageIndex-1],sizeof(languageFilter));
}
void applyBandFilter() {
  bandMin=bandFilters[bandFilterIndex].min;
  bandMax=bandFilters[bandFilterIndex].max;
}
void refreshList() {
  clockReady=clockAvailable() && eibiGetUtcNow(utcDay,utcMinute);
  resultCount=clockReady?eibiOnAirCount(utcDay,utcMinute,bandMin,bandMax,
    languageFilter[0]?languageFilter:nullptr):0;
  if(selected>=resultCount) selected=resultCount?resultCount-1:0;
  if(resultCount) eibiOnAirRead(selected,utcDay,utcMinute,currentEntry,bandMin,bandMax,
    languageFilter[0]?languageFilter:nullptr);
}
bool tuneStation(const StationSchedule &entry) {
  return tuneEiBiFrequency(entry.freq);
}
void cycleBandFilter(int16_t delta) {
  int next=static_cast<int>(bandFilterIndex)+delta;
  while(next<0) next+=bandFilterCount;
  bandFilterIndex=static_cast<uint8_t>(next%bandFilterCount);
  applyBandFilter(); selected=0; refreshList();
}
void cycleLanguageFilter(int16_t delta) {
  const int count=static_cast<int>(languageCount)+1;
  int next=static_cast<int>(languageIndex)+delta;
  while(next<0) next+=count;
  languageIndex=static_cast<uint8_t>(next%count);
  loadLanguages(); selected=0; refreshList();
}
}
bool eibiOnAirUiOpen() {
  if(!eibiAvailable()) {
    statusShow(eibiOnAirUiText(EIBI_UI_MISSING_TITLE),eibiOnAirUiText(EIBI_UI_MISSING_BODY));
    return false;
  }
  active=true; actions=false; selected=0; bandFilterIndex=0; languageIndex=0;
  applyBandFilter(); loadLanguages(); refreshList(); lastRefresh=millis(); return true;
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
  eibiOnAirRead(selected,utcDay,utcMinute,currentEntry,bandMin,bandMax,
    languageFilter[0]?languageFilter:nullptr);
}
void eibiOnAirUiClick() {
  if(!active) return;
  if(!actions) { actions=true; selected=0; return; }
  switch(selected) {
    case 0:
      if(resultCount && tuneStation(currentEntry)) { actions=false; currentCmd=CMD_NONE; active=false; }
      else statusShow(eibiOnAirUiText(EIBI_UI_TUNE_FAILED),eibiOnAirUiText(EIBI_UI_NO_BAND));
      break;
    case 1: cycleBandFilter(1); actions=false; break;
    case 2: cycleLanguageFilter(1); actions=false; break;
    case 3: selected=0; actions=false; refreshList(); break;
    case 4: actions=false; selected=0; refreshList(); break;
    case 5: eibiOnAirUiExit(); break;
  }
}
bool eibiOnAirUiTick(uint32_t now) {
  if(!active || actions || static_cast<uint32_t>(now-lastRefresh)<1000) return false;
  lastRefresh=now;
  uint8_t day; uint16_t minute;
  if(clockAvailable() && eibiGetUtcNow(day,minute) && (day!=utcDay || minute!=utcMinute)) {
    refreshList(); return true;
  }
  return false;
}
void drawEibiOnAirPage() {
  spr.fillSprite(0x0000);
  spr.setFont(FONT_SMALL); spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0x07FF);
  spr.drawString(eibiOnAirUiText(EIBI_UI_TITLE),8,5);
  char utc[24];
  if(clockReady) snprintf(utc,sizeof(utc),"UTC %02u:%02u",utcMinute/60,utcMinute%60);
  else snprintf(utc,sizeof(utc),"UTC --:--");
  spr.setTextDatum(TR_DATUM); spr.setTextColor(0xFFFF);
  spr.drawString(utc,312,5);
  spr.drawFastHLine(8,25,304,0x001F);
  char filters[48];
  snprintf(filters,sizeof(filters),"%s: %s  %s: %s",eibiOnAirUiText(EIBI_UI_BAND_LABEL),bandFilters[bandFilterIndex].label,
    eibiOnAirUiText(EIBI_UI_LANGUAGE_LABEL),languageFilter[0]?languageFilter:eibiOnAirUiText(EIBI_UI_ALL));
  spr.setTextDatum(TL_DATUM); spr.setTextColor(0xFFFF);
  spr.drawString(filters,9,27);
  if(!eibiAvailable()) {
    spr.setTextDatum(MC_DATUM); spr.drawString(eibiOnAirUiText(EIBI_UI_MISSING_TITLE),160,80);
    spr.drawString(eibiOnAirUiText(EIBI_UI_MISSING_BODY),160,103);
  } else if(!clockReady) {
    spr.setTextDatum(MC_DATUM); spr.drawString(eibiOnAirUiText(EIBI_UI_CLOCK_MISSING),160,78);
    spr.drawString(eibiOnAirUiText(EIBI_UI_SYNC_CLOCK),160,101);
  } else if(!resultCount) {
    spr.setTextDatum(MC_DATUM); spr.drawString(eibiOnAirUiText(EIBI_UI_NO_STATIONS),160,80);
    spr.drawString(eibiOnAirUiText(EIBI_UI_CHANGE_FILTER),160,103);
  } else {
    const size_t first=selected>1?selected-1:0;
    for(uint8_t row=0;row<3;++row) {
      size_t index=first+row; if(index>=resultCount) break;
      StationSchedule entry{};
      if(!eibiOnAirRead(index,utcDay,utcMinute,entry,bandMin,bandMax,
        languageFilter[0]?languageFilter:nullptr)) continue;
      const int y=43+row*34;
      if(index==selected) { spr.fillRoundRect(6,y-3,308,31,3,0x001F); spr.fillRect(6,y-3,3,31,0x07FF); }
      char freq[18]; snprintf(freq,sizeof(freq),"%u kHz",entry.freq);
      spr.setTextDatum(TL_DATUM); spr.setTextColor(index==selected?0x07FF:0xFFFF);
      spr.drawString(freq,13,y);
      spr.setTextColor(0xFFFF); spr.drawString(entry.name,104,y);
      char meta[24]; snprintf(meta,sizeof(meta),"%s  %s",entry.itu,entry.lang);
      spr.setTextColor(0xFFFF); spr.drawString(meta,104,y+14);
      char time[16]; snprintf(time,sizeof(time),"%02d:%02d-%02d:%02d",
        entry.start_h,entry.start_m,entry.end_h==24?24:entry.end_h,entry.end_m);
      spr.setTextDatum(TR_DATUM); spr.drawString(time,305,y+14);
    }
    char count[24]; snprintf(count,sizeof(count),"%u / %u",static_cast<unsigned>(selected+1),static_cast<unsigned>(resultCount));
    spr.setTextDatum(TR_DATUM); spr.setTextColor(0x07FF); spr.drawString(count,310,149);
  }
  spr.setTextDatum(MC_DATUM); spr.setTextColor(0xFFFF);
  char help[64]; snprintf(help,sizeof(help),"%s  %s  %s",eibiOnAirUiText(EIBI_UI_TURN_STATION),eibiOnAirUiText(EIBI_UI_CLICK_ACTIONS),eibiOnAirUiText(EIBI_UI_LONG_EXIT));
  spr.drawString(help,160,163);
  if(actions) {
    const char *actionLabels[]={eibiOnAirUiText(EIBI_UI_TUNE),eibiOnAirUiText(EIBI_UI_BAND),
      eibiOnAirUiText(EIBI_UI_LANGUAGE),eibiOnAirUiText(EIBI_UI_REFRESH),
      eibiOnAirUiText(EIBI_UI_BACK),eibiOnAirUiText(EIBI_UI_EXIT)};
    DecoderMenuUi::draw(eibiOnAirUiText(EIBI_UI_ACTIONS),actionLabels,nullptr,actionCount,static_cast<uint8_t>(selected),
      eibiOnAirUiText(EIBI_UI_TURN_SELECT),eibiOnAirUiText(EIBI_UI_CLICK_OPEN),eibiOnAirUiText(EIBI_UI_ON_AIR_STATION),true);
  }
}
