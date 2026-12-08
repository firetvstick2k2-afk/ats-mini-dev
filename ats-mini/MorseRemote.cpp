#include "Common.h"
#include "Menu.h"
#include "MorseRemote.h"
#include "Phys1csGraphics.h"
#include "Themes.h"
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

static volatile uint32_t webSeenAt = 0;
static volatile bool closeRequested = false;
static bool previousConnected = false;
static bool paddleWasPressed = false;
static uint32_t paddlePressedAt = 0;
static uint16_t paddleQueue[8] = {};
static volatile uint8_t paddleRead = 0, paddleWrite = 0;
static portMUX_TYPE paddleMux = portMUX_INITIALIZER_UNLOCKED;

bool morseRemoteActive() { return currentCmd == CMD_MORSE_REMOTE; }

void morseRemoteOpen()
{
  webSeenAt = 0;
  closeRequested = false;
  paddleWasPressed = false;
  paddleRead = paddleWrite = 0;
  currentCmd = CMD_MORSE_REMOTE;
}

void morseRemoteWebPoll()
{
  webSeenAt = millis();
}

void morseRemoteInput(bool pressed, uint32_t now)
{
  if(!morseRemoteActive()) { paddleWasPressed = false; return; }
  if(pressed && !paddleWasPressed)
  {
    paddleWasPressed = true;
    paddlePressedAt = now;
  }
  else if(!pressed && paddleWasPressed)
  {
    paddleWasPressed = false;
    uint32_t duration = now - paddlePressedAt;
    duration = constrain(duration, 35UL, 2500UL);
    portENTER_CRITICAL(&paddleMux);
    uint8_t next = (paddleWrite + 1) & 7;
    if(next != paddleRead)
    {
      paddleQueue[paddleWrite] = (uint16_t)duration;
      paddleWrite = next;
    }
    portEXIT_CRITICAL(&paddleMux);
  }
}

bool morseRemoteTakePaddleEvent(uint16_t &durationMs)
{
  bool available = false;
  portENTER_CRITICAL(&paddleMux);
  if(paddleRead != paddleWrite)
  {
    durationMs = paddleQueue[paddleRead];
    paddleRead = (paddleRead + 1) & 7;
    available = true;
  }
  portEXIT_CRITICAL(&paddleMux);
  return available;
}

void morseRemoteRequestClose() { closeRequested = true; }

bool morseRemoteTick(uint32_t now)
{
  if(!morseRemoteActive()) return false;
  if(closeRequested)
  {
    closeRequested = false;
    currentCmd = CMD_NONE;
    paddleWasPressed = false;
    return true;
  }
  bool connected = webSeenAt && (now - webSeenAt < 2500);
  bool changed = connected != previousConnected;
  previousConnected = connected;
  return changed;
}

static void morseText(const char *value, int x, int y, uint16_t color, const lgfx::IFont *font)
{
  spr.setTextDatum(TL_DATUM);
  spr.setFont(font);
  spr.setTextColor(color, TFT_BLACK);
  spr.drawString(value, x, y);
}

void morseRemoteDraw()
{
  const bool connected = webSeenAt && (millis() - webSeenAt < 2500);
  const uint16_t cyan = 0x07FF, blue = 0x087F, muted = 0x9CF3, green = 0x07E0;
  spr.fillSprite(TFT_BLACK);
  spr.drawRoundRect(7, 7, spr.width()-14, spr.height()-14, 8, cyan);
  spr.drawFastHLine(16, 37, spr.width()-32, blue);
  morseText("CW TRAINER", 17, 15, cyan, &lgfx::fonts::Font2);
  morseText("WEB TRAINING CONTROL", 17, 47, muted, &lgfx::fonts::Font0);
  spr.fillRoundRect(17, 69, spr.width()-34, 39, 5, connected ? 0x0320 : 0x2104);
  morseText(connected ? "WEB COCKPIT CONNECTED" : "PLEASE CONNECT TO WEBSITE", 27, 80, connected ? green : 0xFFE0, &lgfx::fonts::Font0);
  morseText("Open on phone or PC:", 17, 119, muted, &lgfx::fonts::Font0);
  String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() :
              WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA ? WiFi.softAPIP().toString() : String("mini-os.local");
  morseText((ip + "/morse").c_str(), 17, 136, cyan, &lgfx::fonts::Font2);
  morseText(connected ? "Encoder button = Morse paddle" : "Keep this screen open during training", 17, 164, muted, &lgfx::fonts::Font0);
  spr.pushSprite(0, 0);
}
