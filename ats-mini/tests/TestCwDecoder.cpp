// Host-side regression test for the Amberwave-derived 6 kHz CW decoder.
// Copyright (c) 2025 ESP32-SI4732 Radio. MIT License; see repository LICENSE.
#include "../src/cw/NewCWDecoder.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>
static const char* code(char c){
 static const char* letters[]={".-","-...","-.-.","-..",".","..-.","--.","....","..",".---","-.-",".-..","--","-.","---",".--.","--.-",".-.","...","-","..-","...-",".--","-..-","-.--","--.."};
 static const char* digits[]={"-----",".----","..---","...--","....-",".....","-....","--...","---..","----."};
 if(c>='A'&&c<='Z')return letters[c-'A'];if(c>='0'&&c<='9')return digits[c-'0'];return "";
}
static void emit(std::vector<int16_t>&v,bool on,float units,float wpm,float hz,float&phase){
 int n=(int)(units*1.2f/wpm*6000.0f);
 for(int i=0;i<n;i++){phase+=6.28318530718f*hz/6000.0f;v.push_back((int16_t)(on?12000.0f*sinf(phase):0));}
}
static void collect(void*ctx,char c){static_cast<std::string*>(ctx)->push_back(c);}
int main(){
 const char* message="CQ TEST 123";std::vector<int16_t> pcm;float phase=0;
 emit(pcm,false,20,20,700,phase);
 for(const char*p=message;*p;p++){
  if(*p==' '){emit(pcm,false,7,20,700,phase);continue;}
  const char*m=code(*p);
  for(;*m;m++){emit(pcm,true,*m=='-'?3:1,20,700,phase);emit(pcm,false,1,20,700,phase);}
  emit(pcm,false,3,20,700,phase);
 }
 emit(pcm,false,20,20,700,phase);
 cw::Decoder decoder;std::string decoded;decoder.ctx=&decoded;decoder.onChar=collect;decoder.reset();decoder.process(pcm.data(),pcm.size());
 printf("CW decoded: %s (%d WPM, %.0f Hz)\n",decoded.c_str(),decoder.wpm(),decoder.pitchHz());
 assert(decoded.find("CQ TEST 123")!=std::string::npos);
 puts("TestCwDecoder: passed");return 0;
}
