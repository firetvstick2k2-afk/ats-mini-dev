#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
class NewCWCapture {
public:
 static constexpr uint32_t kSampleRate=6000;
 static constexpr uint8_t kPin=11;
 static constexpr size_t kBlockSamples=30;
 using Consumer=void(*)(void*,const int16_t*,size_t,int64_t);
 bool begin();
 bool subscribe(void* context,Consumer consumer);
 void unsubscribe(void* context);
private:
 struct Subscriber{void*context=nullptr;Consumer consumer=nullptr;};
 static void taskEntry(void*arg);
 void sampleTask();
 Subscriber subscriber_{};
 portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
 bool initialized_=false;
};
