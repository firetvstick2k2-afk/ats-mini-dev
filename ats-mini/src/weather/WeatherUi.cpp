#include "WeatherUi.h"
#include "WeatherService.h"
#include "../../Common.h"
#include "../../Menu.h"
#include <WiFi.h>
#include <stdio.h>
static uint8_t weatherPage=0;
static const char* weatherCondition(uint8_t code) {
 if(code==0)return weatherUiText(WEATHER_UI_CLEAR);
 if(code<=3)return weatherUiText(WEATHER_UI_CLOUDY);
 if(code==45||code==48)return weatherUiText(WEATHER_UI_FOG);
 if(code>=51&&code<=57)return weatherUiText(WEATHER_UI_DRIZZLE);
 if(code>=61&&code<=67)return weatherUiText(WEATHER_UI_RAIN_CONDITION);
 if(code>=71&&code<=77)return weatherUiText(WEATHER_UI_SNOW);
 if(code>=80&&code<=82)return weatherUiText(WEATHER_UI_SHOWERS);
 if(code>=85&&code<=86)return weatherUiText(WEATHER_UI_SNOW);
 if(code>=95)return weatherUiText(WEATHER_UI_THUNDER);
 return weatherUiText(WEATHER_UI_NO_DATA);
}
bool weatherUiOpen(){weatherPage=0;weatherService.begin();weatherService.update(WiFi.status()==WL_CONNECTED);return true;}
void weatherUiExit(){weatherService.stop();weatherPage=0;currentCmd=CMD_PROGRAMMES;}
void weatherUiRotate(int16_t delta){while(delta>0){weatherPage=(weatherPage+1)%2;--delta;}while(delta<0){weatherPage=(weatherPage+1)%2;++delta;}}
void weatherUiClick(){weatherPage=(weatherPage+1)%2;}
void drawWeatherPage() {
 const uint16_t bg=0x0000,blue=0x001F,cyan=0x07FF,white=0xFFFF,grey=0x8410,yellow=0xFFE0;
 const WeatherService::Snapshot state=weatherService.snapshot();
 const String postal=weatherService.postalCode();
 spr.fillScreen(bg);spr.drawRoundRect(3,3,spr.width()-6,spr.height()-6,7,blue);
 spr.setTextDatum(TL_DATUM);spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);spr.setTextColor(cyan,bg);
 spr.drawString(weatherUiText(WEATHER_UI_TITLE),10,7);spr.drawFastHLine(9,27,spr.width()-18,blue);
 spr.setFont(&lgfx::fonts::Font0);spr.setTextColor(white,bg);
 spr.drawString(weatherUiText(weatherPage==0?WEATHER_UI_TODAY:WEATHER_UI_NEXT_DAYS),10,32);
 if(postal.length()!=5){spr.setTextColor(yellow,bg);spr.drawString(weatherUiText(WEATHER_UI_POSTAL_MISSING),12,65);spr.setTextColor(white,bg);spr.drawString(weatherUiText(WEATHER_UI_CONFIG_PATH),12,88);spr.drawString(weatherUiText(WEATHER_UI_POSTAL_HELP),12,105);}
 else if(!state.valid&&state.fetching){spr.setTextColor(yellow,bg);spr.drawString(weatherUiText(WEATHER_UI_FETCHING),12,72);}
 else if(!state.valid&&WiFi.status()!=WL_CONNECTED){spr.setTextColor(yellow,bg);spr.drawString(weatherUiText(WEATHER_UI_WIFI_WAIT),12,72);}
 else if(!state.valid){spr.setTextColor(yellow,bg);spr.drawString(weatherUiText(WEATHER_UI_NO_DATA),12,72);}
 else if(weatherPage==0){
  char line[72];snprintf(line,sizeof(line),"%s, %s",state.location,state.country);spr.setTextColor(white,bg);spr.drawString(line,12,49);
  spr.setFont(&lgfx::fonts::Font2);spr.setTextColor(cyan,bg);snprintf(line,sizeof(line),"%d C",state.temperatureC);spr.drawString(line,12,62);
  spr.setFont(&lgfx::fonts::Font0);spr.setTextColor(white,bg);spr.drawString(weatherCondition(state.weatherCode),145,70);
  snprintf(line,sizeof(line),"%s: %d / %d C",weatherUiText(WEATHER_UI_HIGH_LOW),state.days[0].maximumC,state.days[0].minimumC);spr.drawString(line,12,103);
  snprintf(line,sizeof(line),"%s: %u%%   %s: %u km/h",weatherUiText(WEATHER_UI_HUMIDITY),static_cast<unsigned>(state.humidity),weatherUiText(WEATHER_UI_WIND),static_cast<unsigned>(state.windKmh));spr.drawString(line,12,119);
  snprintf(line,sizeof(line),"%s: %u hPa   %s: %u%%",weatherUiText(WEATHER_UI_PRESSURE),static_cast<unsigned>(state.pressureHpa),weatherUiText(WEATHER_UI_RAIN),static_cast<unsigned>(state.precipitation));spr.drawString(line,12,135);
  snprintf(line,sizeof(line),"%s %lu min",weatherUiText(WEATHER_UI_UPDATED),static_cast<unsigned long>((millis()-state.updatedAtMs)/60000UL));spr.setTextColor(grey,bg);spr.drawString(line,12,147);
 }else{
  char line[72];for(uint8_t i=0;i<WeatherService::FORECAST_DAYS;++i){const int y=49+i*19;spr.setTextColor(cyan,bg);spr.drawString(state.weekdays[i],12,y);snprintf(line,sizeof(line),"%d / %d C",state.days[i].maximumC,state.days[i].minimumC);spr.setTextColor(white,bg);spr.drawString(line,82,y);snprintf(line,sizeof(line),"%s %u%%",weatherCondition(state.days[i].weatherCode),static_cast<unsigned>(state.days[i].precipitationChance));spr.setTextColor(grey,bg);spr.drawRightString(line,spr.width()-12,y);}
 }
 spr.setTextDatum(TL_DATUM);spr.setFont(&lgfx::fonts::Font0);spr.setTextColor(grey,bg);
 spr.drawString(weatherUiText(WEATHER_UI_SOURCE),10,155);
 spr.drawString(weatherUiText(WEATHER_UI_BACK_HINT),10,164);
}
