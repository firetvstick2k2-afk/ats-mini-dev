#include "RttyService.h"
#include <math.h>
#include <string.h>
#include <esp_timer.h>

namespace {
constexpr int kShiftAmateurHz=170;
constexpr int kShiftDwdHz=450;
}

bool RttyService::begin() {
#if defined(LILYGO_SI473X)
  return false; // GPIO11 is SPI MOSI on this hardware profile.
#else
  if(initialized_) return decoderMutex_!=nullptr && captureTask_!=nullptr;
  decoderMutex_=xSemaphoreCreateMutex();
  workerStopped_=xSemaphoreCreateBinary();
  if(!decoderMutex_ || !workerStopped_) {
    if(decoderMutex_) vSemaphoreDelete(decoderMutex_);
    if(workerStopped_) vSemaphoreDelete(workerStopped_);
    decoderMutex_=nullptr;
    workerStopped_=nullptr;
    return false;
  }
  stopRequested_=false;
  pinMode(kAudioPin,INPUT);
  if(xTaskCreatePinnedToCore(captureTaskEntry,"rtty-6k-capture",4096,this,3,&captureTask_,0)!=pdPASS) {
    vSemaphoreDelete(decoderMutex_);
    vSemaphoreDelete(workerStopped_);
    decoderMutex_=nullptr;
    workerStopped_=nullptr;
    captureTask_=nullptr;
    return false;
  }
  initialized_=true;
  return true;
#endif
}

bool RttyService::enter() {
  exit();
  if(!begin()) return false;
  xSemaphoreTake(decoderMutex_,portMAX_DELAY);
  shownText_[0]=0;
  dc_=2048.0f;
  baud_=45.45f;
  polarity_=0;
  decoder_.setReverse(false);
  decoder_.ctx=this;
  decoder_.onChar=onDecodedChar;
  decoder_.configure(static_cast<int>(lroundf(kSampleRate/baud_)),2125.0f,400.0f,
                     2700.0f-kShiftAmateurHz,kShiftAmateurHz);
  decoder_.reset();
  xSemaphoreGive(decoderMutex_);
  spectrum_.setSampleRate(kSampleRate);
  spectrum_.reset();
  lastUiMs_=millis();
  active_=true;
  return true;
}

void RttyService::exit() {
  active_=false;
  if(!initialized_ && !captureTask_) return;
  stopRequested_=true;
  if(captureTask_ && workerStopped_) {
    if(xSemaphoreTake(workerStopped_,portMAX_DELAY)==pdTRUE)
      captureTask_=nullptr;
  }
  if(decoderMutex_) { vSemaphoreDelete(decoderMutex_); decoderMutex_=nullptr; }
  if(workerStopped_) { vSemaphoreDelete(workerStopped_); workerStopped_=nullptr; }
  initialized_=false;
  stopRequested_=false;
}

void RttyService::captureTaskEntry(void* arg) {
  static_cast<RttyService*>(arg)->captureTask();
}

void RttyService::captureTask() {
  constexpr size_t kBlock=30;
  int16_t samples[kBlock];
  size_t count=0;
  int64_t base=0,next=0;
  uint64_t index=0;
  for(;;) {
    if(stopRequested_) {
      if(workerStopped_) xSemaphoreGive(workerStopped_);
      vTaskDelete(nullptr);
      return;
    }
    if(!active_) {
      count=0; base=next=0; index=0;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    if(!base) { base=next=esp_timer_get_time(); index=0; }
    while(esp_timer_get_time()<next) taskYIELD();
    ++index;
    next=base+static_cast<int64_t>(index*1000000ULL/kSampleRate);
    int value=analogRead(kAudioPin);
    if(value<0) value=2048;
    samples[count++]=static_cast<int16_t>(value);
    if(count==kBlock) {
      processSamples(samples,count);
      count=0;
    }
    if(index%(kSampleRate/2)==0) {
      vTaskDelay(1);
      base=next=esp_timer_get_time();
      index=0;
    }
    if(esp_timer_get_time()-next>10000) {
      base=next=esp_timer_get_time();
      index=0;
    }
  }
}

void RttyService::processSamples(const int16_t* samples,size_t count) {
  if(!active_ || !samples || !decoderMutex_) return;
  if(xSemaphoreTake(decoderMutex_,0)!=pdTRUE) return;
  if(active_) {
    decoder_.process(samples,count);
    for(size_t i=0;i<count;++i) {
      const float raw=static_cast<float>(samples[i]);
      dc_+=(raw-dc_)*0.001f;
      spectrum_.push((raw-dc_)/2048.0f);
    }
  }
  xSemaphoreGive(decoderMutex_);
}

void RttyService::onDecodedChar(void* context,char c) {
  if(context) static_cast<RttyService*>(context)->appendChar(c);
}

void RttyService::appendChar(char c) {
  if(c=='\r') return;
  size_t n=strlen(shownText_);
  if(n>=TEXT_MAX) {
    memmove(shownText_,shownText_+1,TEXT_MAX-1);
    n=TEXT_MAX-1;
  }
  shownText_[n]=c;
  shownText_[n+1]=0;
}

void RttyService::setBaud(float value) {
  if(value!=45.45f && value!=50.0f) return;
  baud_=value;
  if(!decoderMutex_) return;
  xSemaphoreTake(decoderMutex_,portMAX_DELAY);
  const int shift=(value==50.0f)?kShiftDwdHz:kShiftAmateurHz;
  const float maxLower=static_cast<float>(kSampleRate/2-100-shift);
  decoder_.configure(static_cast<int>(lroundf(kSampleRate/value)),2125.0f,400.0f,maxLower,shift);
  decoder_.reset();
  shownText_[0]=0;
  xSemaphoreGive(decoderMutex_);
}

void RttyService::setPolarity(uint8_t value) {
  if(value>1) return;
  polarity_=value;
  if(!decoderMutex_) return;
  xSemaphoreTake(decoderMutex_,portMAX_DELAY);
  decoder_.setReverse(value==1);
  decoder_.reset();
  shownText_[0]=0;
  xSemaphoreGive(decoderMutex_);
}

void RttyService::clearText() {
  if(!decoderMutex_) { shownText_[0]=0; return; }
  xSemaphoreTake(decoderMutex_,portMAX_DELAY);
  shownText_[0]=0;
  xSemaphoreGive(decoderMutex_);
}

void RttyService::resetDecoder() {
  if(!decoderMutex_) return;
  xSemaphoreTake(decoderMutex_,portMAX_DELAY);
  decoder_.reset();
  shownText_[0]=0;
  xSemaphoreGive(decoderMutex_);
}

void RttyService::update() {
  if(!active_ || millis()-lastUiMs_<100) return;
  lastUiMs_=millis();
}

float RttyService::markHz() const {
  if(!decoder_.locked()) return 0;
  return polarity_==1?decoder_.spaceHz():decoder_.markHz();
}
float RttyService::spaceHz() const {
  if(!decoder_.locked()) return 0;
  return polarity_==1?decoder_.markHz():decoder_.spaceHz();
}
float RttyService::toneCenterHz() const {
  if(!decoder_.locked()) return 0;
  return (decoder_.markHz()+decoder_.spaceHz())*0.5f;
}
bool RttyService::signal() const { return active_ && decoder_.locked(); }
