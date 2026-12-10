#pragma once
// Amberwave 2.41-beta.4 CW decoder interface.
// Copyright (c) 2025 ESP32-SI4732 Radio. MIT License; see repository LICENSE.
#include <stddef.h>
#include <stdint.h>
namespace cw {
static const int SAMPLE_RATE=6000;
class Decoder {
public:
 void reset();
 void process(const int16_t* samples,size_t count);
 void (*onChar)(void* ctx,char c)=nullptr;
 void* ctx=nullptr;
 bool locked() const;
 bool keyed() const;
 float pitchHz() const;
 int wpm() const;
};
}
