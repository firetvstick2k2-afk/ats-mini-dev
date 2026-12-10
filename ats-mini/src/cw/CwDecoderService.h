#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "NewCWDecoder.h"
#include "NewCWCapture.h"
#include "../DecoderSpectrum.h"
#include "../audio/AudioCaptureService.h"
class CwDecoderService {
public:
 bool begin(AudioCaptureService& capture);
 bool enter(AudioCaptureService& capture,bool wifiOff);
 void exit();
 bool active()const{return active_;}
 bool wifiBlocked()const{return wifiBlocked_;}
 void clearText();
 void setTone(float toneHz);
 void resetDecoder();
 float tone()const{return decoder_.pitchHz();}
 void update();
 const char* text()const{return shownText_;}
 bool signal()const{return signal_;}
 uint16_t audioLevel()const{return audioLevel_;}
 int wpm()const{return wpm_;}
 void updateSpectrum(){spectrum_.update();}
 const uint8_t* spectrumBins()const{return spectrum_.bins();}
private:
 static void onAudioSamples(void*context,const int16_t*samples,size_t count,int64_t utcStartMicros);
 static void onDecodedChar(void*context,char c);
 void consumeSamples(const int16_t*samples,size_t count);
 static constexpr uint32_t kSampleRate=NewCWCapture::kSampleRate;
 cw::Decoder decoder_;
 NewCWCapture capture_;
 DecoderSpectrum spectrum_;
 SemaphoreHandle_t mutex_=nullptr;
 volatile bool active_=false;
 bool initialized_=false,wifiBlocked_=false,signal_=false;
 volatile uint16_t audioLevel_=0;
 float dcEstimate_=2048.0f,devSum_=0.0f;
 uint32_t devCount_=0;
 static constexpr size_t TEXT_MAX=192;
 char shownText_[TEXT_MAX+1]={};
 int wpm_=0;
 uint32_t lastUiMs_=0,lastToneMs_=0;
};
