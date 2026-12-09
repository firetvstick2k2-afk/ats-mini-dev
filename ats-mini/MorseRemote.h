#ifndef MORSE_REMOTE_H
#define MORSE_REMOTE_H

#include <stdint.h>

void morseRemoteOpen();
bool morseRemoteActive();
bool morseRemoteTick(uint32_t now);
void morseRemoteDraw();
void morseRemoteInput(bool pressed, uint32_t now);
void morseRemoteWebPoll();
bool morseRemoteTakePaddleEvent(uint16_t &durationMs);
void morseRemoteRequestClose();

#endif
