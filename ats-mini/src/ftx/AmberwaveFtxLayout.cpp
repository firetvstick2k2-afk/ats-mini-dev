#include "AmberwaveFtxLayout.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "AmberwaveFtxFlags.h"
#include "Ft8MapBits.h"
#include "Common.h"
namespace {
constexpr uint16_t kBg=0x0000,kPanel=0x0861,kGrid=0x2124,kText=0xFFFF,kMuted=0x7BEF,kCyan=0x07FF,kGreen=0x07E0,kYellow=0xFFE0;
AmberwaveFtxView selectedView=AmberwaveFtxView::Split;
uint16_t waterfallColor(uint8_t v){if(v>=224)return 0xFFFF;if(v>=192)return static_cast<uint16_t>(0xF800|(0x07E0&((v-192)<<3)));if(v<48)return static_cast<uint16_t>((v>>2)&0x1F);if(v<112){uint8_t n=v-48;return static_cast<uint16_t>(((n>>1)<<11)|((n>>1)<<5)|0x001F);}uint8_t n=v-112;return static_cast<uint16_t>(0xF800|((n>>1)<<5));}
void drawHeader(const char* name,const AmberwaveFtxPresentation::Snapshot&s){char f[20],st[28];snprintf(f,sizeof(f),"%u.%03u",currentFrequency/1000,currentFrequency%1000);snprintf(st,sizeof(st),"DEC %lu  SNR %u",static_cast<unsigned long>(s.decodedSlots),s.audioLevel);spr.fillSprite(kBg);spr.setFont(&lgfx::fonts::Orbitron_Light_24);spr.setTextDatum(TL_DATUM);spr.setTextColor(kText,kBg);spr.drawString(f,7,3);spr.setFont(FONT_SMALL);spr.setTextColor(kCyan,kBg);spr.setTextDatum(BL_DATUM);spr.drawString("kHz",127,27);spr.drawString(name,166,27);spr.setTextDatum(BR_DATUM);spr.setTextColor(kMuted,kBg);spr.drawString(st,313,27);spr.drawFastHLine(7,31,306,kGrid);}
void drawWaterfall(const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int h){spr.fillRect(x,y,w,h,kBg);if(!s.waterfallRows||!s.waterfallBins){spr.setTextDatum(MC_DATUM);spr.setTextColor(kMuted,kBg);spr.drawString("WAITING FOR WATERFALL",x+w/2,y+h/2);return;}uint16_t rows=s.waterfallRows>AmberwaveFtxPresentation::kWaterfallRows?AmberwaveFtxPresentation::kWaterfallRows:s.waterfallRows,bins=s.waterfallBins>AmberwaveFtxPresentation::kWaterfallBins?AmberwaveFtxPresentation::kWaterfallBins:s.waterfallBins;for(int py=0;py<h;++py){uint16_t row=static_cast<uint16_t>((static_cast<uint32_t>(py)*rows)/h);for(int px=0;px<w;++px){uint16_t bin=static_cast<uint16_t>((static_cast<uint32_t>(px)*bins)/w);const uint8_t level=s.waterfall[row*AmberwaveFtxPresentation::kWaterfallBins+bin];const uint16_t color=waterfallColor(level);spr.drawPixel(x+px,y+py,color);if(level>=224&&px+1<w)spr.drawPixel(x+px+1,y+py,color);}}}
bool validLocator(const char*v){if(!v)return false;size_t n=strlen(v);if(n!=4&&n!=6)return false;char a=toupper(static_cast<unsigned char>(v[0])),b=toupper(static_cast<unsigned char>(v[1]));if(a<'A'||a>'R'||b<'A'||b>'R'||!isdigit(static_cast<unsigned char>(v[2]))||!isdigit(static_cast<unsigned char>(v[3])))return false;return n==4||(toupper(static_cast<unsigned char>(v[4]))>='A'&&toupper(static_cast<unsigned char>(v[4]))<='X'&&toupper(static_cast<unsigned char>(v[5]))>='A'&&toupper(static_cast<unsigned char>(v[5]))<='X');}
bool toLatLon(const char*v,double&lat,double&lon){if(!validLocator(v))return false;lon=-180.0+(toupper(v[0])-'A')*20.0+(v[2]-'0')*2.0+1.0;lat=-90.0+(toupper(v[1])-'A')*10.0+(v[3]-'0')+0.5;if(strlen(v)==6){lon+=(toupper(v[4])-'A'-11.5)*(2.0/24.0);lat+=(toupper(v[5])-'A'-11.5)*(1.0/24.0);}return true;}
bool findLocator(const char*m,char*out,size_t cap){out[0]=0;char cp[FTX_MAX_MESSAGE_LENGTH+1]={};strncpy(cp,m,sizeof(cp)-1);char*save=nullptr;for(char*t=strtok_r(cp," ",&save);t;t=strtok_r(nullptr," ",&save))if(validLocator(t)){strncpy(out,t,cap-1);out[cap-1]=0;return true;}return false;}
void findCall(const char*m,char*out,size_t cap){out[0]=0;char cp[FTX_MAX_MESSAGE_LENGTH+1]={};strncpy(cp,m,sizeof(cp)-1);char*save=nullptr;for(char*t=strtok_r(cp," ",&save);t;t=strtok_r(nullptr," ",&save)){bool d=false,a=false;size_t n=strlen(t);if(n<3||n>12)continue;for(const char*p=t;*p;++p){d|=isdigit(static_cast<unsigned char>(*p));a|=isalpha(static_cast<unsigned char>(*p));}if(d&&a){strncpy(out,t,cap-1);out[cap-1]=0;return;}}}
int distanceKm(double a,double b,double c,double d){const double r=0.017453292519943295,dl=(a-c)*r,dn=(b-d)*r;const double q=sin(dl/2)*sin(dl/2)+cos(a*r)*cos(c*r)*sin(dn/2)*sin(dn/2);return static_cast<int>(6371.0*2.0*atan2(sqrt(q),sqrt(1.0-q))+0.5);}

void drawFitText(const char* text,int x,int y,int maxWidth){
  char fit[FTX_MAX_MESSAGE_LENGTH+1];strncpy(fit,text,sizeof(fit)-1);fit[sizeof(fit)-1]=0;
  while(fit[0]&&spr.textWidth(fit,FONT_DEFAULT)>maxWidth)fit[strlen(fit)-1]=0;
  spr.setTextDatum(TL_DATUM);spr.setFont(FONT_DEFAULT);spr.setTextColor(kText,kBg);spr.drawString(fit,x,y);
}
void drawSplit(const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int rows,int rh){
  size_t n=s.messageCount<static_cast<size_t>(rows)?s.messageCount:static_cast<size_t>(rows);
  double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  for(size_t i=0;i<n;++i){
    const auto&m=s.messages[s.messageCount-n+i];int yy=y+static_cast<int>(i)*rh;
    char loc[8]={},km[16]={};
    if(have&&findLocator(m.text,loc,sizeof(loc))){double lat=0,lon=0;if(toLatLon(loc,lat,lon))snprintf(km,sizeof(km),"%d KM",distanceKm(qlat,qlon,lat,lon));}
    int kmWidth=km[0]?spr.textWidth(km,FONT_DEFAULT)+2:0;
    drawFitText(m.text,x,yy,w-kmWidth-5);
    if(km[0]){spr.setTextDatum(TR_DATUM);spr.setFont(FONT_DEFAULT);spr.setTextColor(kCyan,kBg);spr.drawString(km,x+w,yy);}
  }
  if(!n){spr.setTextDatum(TL_DATUM);spr.setTextColor(kMuted,kBg);spr.drawString("Waiting for decoded stations...",x,y);}
}
void drawLog(const AmberwaveFtxPresentation::Snapshot&s,int x,int y,int w,int rows,int rh){
  double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  spr.setFont(FONT_SMALL);spr.setTextColor(kCyan,kBg);spr.setTextDatum(TL_DATUM);
  spr.drawString("LAND",x,y);spr.drawString("DECODED",x+27,y);
  spr.setTextDatum(TR_DATUM);spr.drawString("Hz",x+w-48,y);spr.drawString("KM",x+w,y);
  size_t n=s.messageCount<static_cast<size_t>(rows)?s.messageCount:static_cast<size_t>(rows);
  for(size_t i=0;i<n;++i){
    const auto&m=s.messages[s.messageCount-n+i];int yy=y+13+static_cast<int>(i)*rh;
    char call[16]={},country[4]={},loc[8]={},dist[12]="---",hz[12]={};
    findCall(m.text,call,sizeof(call));if(call[0])strncpy(country,amberwaveCountryForCall(call),sizeof(country)-1);
    if(have&&findLocator(m.text,loc,sizeof(loc))){double lat=0,lon=0;if(toLatLon(loc,lat,lon))snprintf(dist,sizeof(dist),"%d",distanceKm(qlat,qlon,lat,lon));}
    snprintf(hz,sizeof(hz),"%.0f",m.audioFrequencyHz);
    amberwaveDrawFlag(country,x,yy+0);
    // Center the decoded line vertically against the 14 px flag.
    drawFitText(m.text,x+26,yy+3,w-26-82);
    spr.setTextDatum(TR_DATUM);spr.setFont(FONT_DEFAULT);spr.setTextColor(kCyan,kBg);
    spr.drawString(hz,x+w-48,yy+3);spr.drawString(dist,x+w,yy+3);
  }
  if(!n){spr.setTextDatum(TL_DATUM);spr.setTextColor(kMuted,kBg);spr.drawString("Waiting for decoded stations...",x,y+16);}
}
void drawMap(const AmberwaveFtxPresentation::Snapshot&s){
  const int y0=38,h=119;double qlat=0,qlon=0;bool have=toLatLon(s.qthLocator,qlat,qlon);
  const uint16_t colors[4]={0x0000,0x39E7,0x7BEF,0xFFFF};
  float centerLon=have?static_cast<float>(qlon):0.0f;
  int shift=((static_cast<int>(lroundf(centerLon*(FT8MAP_W/360.0f)))%FT8MAP_W)+FT8MAP_W)%FT8MAP_W;
  for(int y=0;y<h;++y){
    int from=y*FT8MAP_H/h,to=max(from+1,(y+1)*FT8MAP_H/h),runStart=0,last=0;
    for(int x=0;x<=FT8MAP_W;++x){
      int value=0;
      if(x<FT8MAP_W){int sx=x+shift;if(sx>=FT8MAP_W)sx-=FT8MAP_W;
        for(int r=from;r<to;++r){const uint8_t*row=FT8MAP_BITS+r*(FT8MAP_W/4);value=max(value,(pgm_read_byte(row+(sx>>2))>>((sx&3)*2))&3);}
      }
      if(value!=last||x==FT8MAP_W){if(last)spr.drawFastHLine(x==FT8MAP_W?runStart:runStart,y0+y,x-runStart,colors[last]);runStart=x;last=value;}
    }
  }
  auto mapX=[&](double lon){double dx=lon-centerLon;while(dx>180)dx-=360;while(dx< -180)dx+=360;return FT8MAP_W/2+static_cast<int>(dx*(FT8MAP_W/360.0));};
  auto mapY=[&](double lat){return y0+constrain(static_cast<int>((FT8MAP_NORTH-lat)*(h/(FT8MAP_NORTH-FT8MAP_SOUTH))),0,h-1);};
  if(have){int hx=mapX(qlon),hy=mapY(qlat);spr.drawCircle(hx,hy,5,kYellow);spr.drawFastHLine(hx-7,hy,15,kYellow);spr.drawFastVLine(hx,hy-7,15,kYellow);}
  size_t plotted=0;
  for(size_t i=0;i<s.messageCount;++i){char loc[8]={};if(!findLocator(s.messages[i].text,loc,sizeof(loc)))continue;double lat=0,lon=0;if(!toLatLon(loc,lat,lon))continue;
    int px=mapX(lon),py=mapY(lat);if(px<1||px>=FT8MAP_W-1)continue;
    spr.fillCircle(px,py,3,kGreen);++plotted;
  }
  spr.setFont(FONT_SMALL);spr.setTextDatum(TL_DATUM);spr.setTextColor(kCyan,kBg);
  char label[32];snprintf(label,sizeof(label),"QTH %s",s.qthLocator);spr.drawString(label,7,40);
  spr.setTextDatum(BR_DATUM);spr.setTextColor(kMuted,kBg);snprintf(label,sizeof(label),"%u DX",static_cast<unsigned>(plotted));spr.drawString(label,313,168);
  if(!plotted){spr.setTextDatum(MC_DATUM);spr.drawString("WAITING FOR LOCATOR DECODES",160,145);}
}

}
void amberwaveFtxLayoutReset(){selectedView=AmberwaveFtxView::Split;}
void amberwaveFtxLayoutRotate(int steps){while(steps>0){selectedView=static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView)+1)%4);--steps;}while(steps<0){selectedView=static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView)+3)%4);++steps;}}
AmberwaveFtxView amberwaveFtxLayoutView(){return selectedView;}
void drawAmberwaveFtxLayout(const AmberwaveFtxPresentation::Snapshot&s){switch(selectedView){case AmberwaveFtxView::Waterfall:drawHeader("WATERFALL",s);drawWaterfall(s,7,38,306,119);break;case AmberwaveFtxView::Log:drawHeader("LOG",s);drawLog(s,9,37,302,8,14);break;case AmberwaveFtxView::Map:drawHeader("MAP",s);drawMap(s);break;case AmberwaveFtxView::Split:default:drawHeader("SPLIT",s);drawWaterfall(s,7,38,132,119);spr.drawFastVLine(145,38,119,kGrid);drawSplit(s,152,40,160,7,16);break;}spr.setTextDatum(BL_DATUM);spr.setTextColor(kMuted,kBg);spr.setFont(FONT_DEFAULT);spr.drawString("ROTATE: VIEW   PRESS: ACTIONS",8,168);}
