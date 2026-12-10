#include "NewCWCapture.h"
#include <esp_timer.h>
#include <sys/time.h>
bool NewCWCapture::begin(){
#if defined(LILYGO_SI473X)
 return false; // GPIO11 is SPI MOSI on this hardware profile.
#else
 if(initialized_)return true;
 pinMode(kPin,INPUT);
 if(xTaskCreatePinnedToCore(taskEntry,"cw-6k-capture",4096,this,3,nullptr,0)!=pdPASS)return false;
 initialized_=true;return true;
#endif
}
bool NewCWCapture::subscribe(void*context,Consumer consumer){
 if(!initialized_||!context||!consumer)return false;
 portENTER_CRITICAL(&mux_);subscriber_={context,consumer};portEXIT_CRITICAL(&mux_);return true;
}
void NewCWCapture::unsubscribe(void*context){
 portENTER_CRITICAL(&mux_);if(subscriber_.context==context)subscriber_={};portEXIT_CRITICAL(&mux_);
}
void NewCWCapture::taskEntry(void*arg){static_cast<NewCWCapture*>(arg)->sampleTask();}
void NewCWCapture::sampleTask(){
 int16_t samples[kBlockSamples];size_t count=0;int64_t base=0,next=0;uint64_t index=0;
 for(;;){
  Subscriber active{};portENTER_CRITICAL(&mux_);active=subscriber_;portEXIT_CRITICAL(&mux_);
  if(!active.context||!active.consumer){count=0;base=next=0;index=0;vTaskDelay(pdMS_TO_TICKS(25));continue;}
  if(!base){base=next=esp_timer_get_time();index=0;}
  while(esp_timer_get_time()<next)taskYIELD();
  ++index;next=base+static_cast<int64_t>(index*1000000ULL/kSampleRate);
  int value=analogRead(kPin);if(value<0)value=2048;samples[count++]=static_cast<int16_t>(value);
  if(count>=kBlockSamples){
   timeval wall{};gettimeofday(&wall,nullptr);
   int64_t end=static_cast<int64_t>(wall.tv_sec)*1000000LL+wall.tv_usec;
   int64_t start=end-static_cast<int64_t>((count-1)*1000000ULL/kSampleRate);
   portENTER_CRITICAL(&mux_);active=subscriber_;portEXIT_CRITICAL(&mux_);
   if(active.context&&active.consumer)active.consumer(active.context,samples,count,start);
   count=0;
  }
  if(index%(kSampleRate/2)==0){vTaskDelay(1);base=next=esp_timer_get_time();index=0;}
  if(esp_timer_get_time()-next>10000){base=next=esp_timer_get_time();index=0;}
 }
}
