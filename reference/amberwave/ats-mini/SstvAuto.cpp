#include "SstvAuto.h"

#if defined(BOARD_V3S)

#include "Common.h"
#include "Menu.h"
#include "MenuScreen.h"
#include "Options.h"
#include "AutoCal.h"
#include "Layout-FT8.h"
#include "SstvRx.h"
#include "SstvAutoDetect.h"

// The detector runs in the sampler task while armed; the loop task arms it and acts on a hit
static sstvauto::Detector detector;
static volatile bool armed = false;
static volatile bool heard = false;

// The automatic session: what the radio was on, to see a change by the user
static bool running = false;
static uint8_t wasMode;
static int wasBand;
static uint16_t wasFreq;
static uint32_t lastActivity;     // millis() of the last picture progress
static uint32_t seenRevision;
static bool seenPicture;

static const uint32_t IDLE_MS = 180000;   // no picture for 3 min: back to listening
static const uint32_t DONE_MS = 2000;     // after a picture ends

void sstvAutoFeed(float sample)
{
  if(!armed) return;
  if(detector.feed(sample)) { armed = false; heard = true; }
}

bool sstvAutoRunning() { return running; }

// Listening: voice modes only, no decoder, not borrowed, on the main screen
static bool canListen()
{
  return optionSstvAuto() && (currentMode == USB || currentMode == LSB) &&
         ft8GetDigitalMode() == FT8_DIG_OFF && !autoCalActive();
}

static void start()
{
  wasMode = currentMode;
  wasBand = bandIdx;
  wasFreq = currentFrequency;
  seenPicture = false;
  lastActivity = millis();
  SstvStatus st;
  sstvGetStatus(st);
  seenRevision = st.revision;
  // No retune: the decoder starts on the tuned frequency, in the mode the radio is in
  ft8SetDigitalMode(FT8_DIG_SSTV);
  running = true;
  v3sShowNote("Auto SSTV: receiving", true);
  ft8AddLog("[SSTV] auto start at %u kHz %s", (unsigned)currentFrequency, currentMode == LSB ? "LSB" : "USB");
}

static void stop(const char *why)
{
  running = false;
  ft8SetDigitalMode(FT8_DIG_OFF);
  v3sShowNote("Auto SSTV: back", true);
  ft8AddLog("[SSTV] auto stop: %s", why);
}

void sstvAutoTick()
{
  if(!running)
  {
    if(!canListen()) { armed = false; heard = false; return; }
    if(heard)
    {
      heard = false;
      // Not while a menu or editor is open: it keeps its own copy of the mode
      if(currentCmd == CMD_NONE || currentCmd == CMD_TABS) { start(); return; }
    }
    if(!armed) { detector.reset(); armed = true; }
    return;
  }

  // The user moved on: keep what they chose
  if(ft8GetDigitalMode() != FT8_DIG_SSTV || currentMode != wasMode || bandIdx != wasBand || currentFrequency != wasFreq)
  {
    running = false;
    ft8AddLog("[SSTV] auto session taken over by the user");
    return;
  }

  SstvStatus st;
  sstvGetStatus(st);
  uint32_t now = millis();
  if(st.revision != seenRevision) { seenRevision = st.revision; lastActivity = now; }
  if(st.receiving) { seenPicture = true; lastActivity = now; }
  if(!optionSstvAuto()) stop("switched off");
  else if(seenPicture && !st.receiving && now - lastActivity > DONE_MS) stop("picture done");
  else if(now - lastActivity > IDLE_MS) stop("no picture for 3 min");
}

#endif // BOARD_V3S
