#include "CwDecoderService.h"
#include <math.h>
#include <string.h>
bool CwDecoderService::begin(AudioCaptureService&capture){
 (void)capture;
 if(initialized_)return mutex_!=nullptr;
 mutex_=xSemaphoreCreateMutex();if(!mutex_)return false;
 decoder_.ctx=this;decoder_.onChar=onDecodedChar;decoder_.reset();initialized_=true;return true;
}
bool CwDecoderService::enter(AudioCaptureService&capture,bool wifiOff){
 exit();
#if defined(LILYGO_SI473X)
 (void)capture;(void)wifiOff;wifiBlocked_=true;return false;
#else
 wifiBlocked_=!wifiOff;if(wifiBlocked_)return false;
 if(!begin(capture)||!capture_.begin())return false;
 xSemaphoreTake(mutex_,portMAX_DELAY);
 decoder_.reset();shownText_[0]=0;wpm_=0;dcEstimate_=2048.0f;devSum_=0;devCount_=0;
 xSemaphoreGive(mutex_);
 spectrum_.setSampleRate(kSampleRate);spectrum_.reset();audioLevel_=0;signal_=false;
 lastToneMs_=0;lastUiMs_=millis();active_=true;
 if(!capture_.subscribe(this,onAudioSamples)){active_=false;return false;}
 return true;
#endif
}
void CwDecoderService::exit(){active_=false;capture_.unsubscribe(this);wifiBlocked_=false;}
void CwDecoderService::onDecodedChar(void*context,char c){
 if(!context)return;CwDecoderService*self=static_cast<CwDecoderService*>(context);
 size_t n=strlen(self->shownText_);
 if(c==' '&&(n==0||self->shownText_[n-1]==' '))return;
 if(n>=TEXT_MAX){memmove(self->shownText_,self->shownText_+1,TEXT_MAX-1);n=TEXT_MAX-1;}
 self->shownText_[n]=c;self->shownText_[n+1]=0;
}
void CwDecoderService::setTone(float toneHz){
 (void)toneHz;
 if(!mutex_||!initialized_)return;
 xSemaphoreTake(mutex_,portMAX_DELAY);decoder_.reset();shownText_[0]=0;wpm_=0;signal_=false;lastToneMs_=0;xSemaphoreGive(mutex_);
}
void CwDecoderService::resetDecoder(){
 if(!mutex_||!initialized_)return;
 xSemaphoreTake(mutex_,portMAX_DELAY);decoder_.reset();shownText_[0]=0;wpm_=0;xSemaphoreGive(mutex_);
}
void CwDecoderService::clearText(){
 if(!mutex_)return;xSemaphoreTake(mutex_,portMAX_DELAY);shownText_[0]=0;xSemaphoreGive(mutex_);
}
void CwDecoderService::update(){
 if(!active_||millis()-lastUiMs_<100)return;lastUiMs_=millis();
 xSemaphoreTake(mutex_,portMAX_DELAY);wpm_=decoder_.wpm();bool key=decoder_.keyed();xSemaphoreGive(mutex_);
 if(key)lastToneMs_=millis();signal_=lastToneMs_&&millis()-lastToneMs_<1200;
}
void CwDecoderService::onAudioSamples(void*context,const int16_t*samples,size_t count,int64_t utcStartMicros){
 (void)utcStartMicros;if(context)static_cast<CwDecoderService*>(context)->consumeSamples(samples,count);
}
void CwDecoderService::consumeSamples(const int16_t*samples,size_t count){
 if(!active_||!mutex_||!samples||xSemaphoreTake(mutex_,0)!=pdTRUE)return;
 decoder_.process(samples,count);
 for(size_t i=0;i<count;i++){
  float value=static_cast<float>(samples[i]);spectrum_.push((value-dcEstimate_)/2048.0f);
  dcEstimate_+=(value-dcEstimate_)*0.001f;devSum_+=fabsf(value-dcEstimate_);
  if(++devCount_>=kSampleRate/2){audioLevel_=static_cast<uint16_t>(devSum_/devCount_);devSum_=0;devCount_=0;}
 }
 xSemaphoreGive(mutex_);
}
