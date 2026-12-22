// =================================
// INCLUDE FILES
// =================================

#include "Common.h"
#include <Wire.h>
#include "Rotary.h"
#include "Button.h"
#include "Menu.h"
#include "Phys1cs.h"
#include "Memories.h"
#include "Patches.h"
#include "Draw.h"
#include "Storage.h"
#include "Themes.h"
#include "Utils.h"
#include "EIBI.h"
#include "Remote.h"
#include "BleMode.h"
#include "TcpMode.h"
#include "Splash.h"
#include <stdlib.h>
#include <time.h>
#include "FreqKeypad.h"
#include "SpectrumScanner.h"
#include "AllBandSpectrum.h"
#include "MultiSpectrumCapture.h"
#include "src/ftx/FtxUi.h"
#include "src/ftx/AmberwaveFtxUi.h"
#include "src/rtty/RttyUi.h"
#include "src/wefax/WefaxUi.h"
#include "src/navtex/NavtexUi.h"
#include "src/radio/EibiOnAirUi.h"
#include "src/cw/CwUi.h"
#include "src/radio/FmDxController.h"
#include "src/radio/FmDxUi.h"
#include "src/radio/BandOpeningService.h"
#include "src/weather/WeatherUi.h"
#include "src/weather/WeatherService.h"
#include "src/moon/MoonUi.h"
#include "StationLogoClient.h"
#include "RfMonitor.h"
#include "MorseRemote.h"


// SI473/5 and UI
#define MIN_ELAPSED_TIME         5  // 300
#define MIN_ELAPSED_RSSI_TIME  200  // RSSI check uses IN_ELAPSED_RSSI_TIME * 6 = 1.2s
#define ELAPSED_COMMAND      10000  // time to turn off the last command controlled by encoder. Time to goes back to the VFO control // G8PTN: Increased time and corrected comment
#define DEFAULT_VOLUME          35  // change it for your favorite sound volume
#define DEFAULT_SLEEP            0  // Default sleep interval, range = 0 (off) to 255 in steps of 5
#define RDS_CHECK_TIME         250  // Increased from 90
#define SEEK_TIMEOUT        600000  // Max seek timeout (ms)
#define NTP_CHECK_TIME       60000  // NTP time refresh period (ms)
#define SCHEDULE_CHECK_TIME   2000  // How often to identify the same frequency (ms)
#define BACKGROUND_REFRESH_TIME 5000    // Background screen refresh time. Covers the situation where there are no other events causing a refresh

// =================================
// CONSTANTS AND VARIABLES
// =================================

int8_t agcIdx = 0;
uint8_t disableAgc = 0;
int8_t agcNdx = 0;
int8_t softMuteMaxAttIdx = 4;

volatile bool seekStop = false; // G8PTN: Added flag to abort seeking on rotary encoder detection
bool pushAndRotate = false;   // Push and rotate is active, ignore the long press

long elapsedRSSI = millis();
long elapsedButton = millis();

long lastStrengthCheck = millis();
long lastRDSCheck = millis();
long lastNTPCheck = millis();
long lastScheduleCheck = millis();

long elapsedCommand = millis();
volatile int16_t encoderCount = 0;
volatile int16_t encoderCountAccel = 0;
uint16_t currentFrequency;

// AGC/ATTN index per mode (FM/AM/SSB)
int8_t FmAgcIdx = 0;                    // Default FM  AGGON  : Range = 0 to 37, 0 = AGCON, 1 - 27 = ATTN 0 to 26
int8_t AmAgcIdx = 0;                    // Default AM  AGCON  : Range = 0 to 37, 0 = AGCON, 1 - 37 = ATTN 0 to 36
int8_t SsbAgcIdx = 0;                   // Default SSB AGCON  : Range = 0 to 1,  0 = AGCON,      1 = ATTN 0

// AVC index per mode (AM/SSB)
int8_t AmAvcIdx = 48;                   // Default AM  = 48 (as per AN332), range = 12 to 90 in steps of 2
int8_t SsbAvcIdx = 48;                  // Default SSB = 48, range = 12 to 90 in steps of 2
bool ssbAvcHold = false;                // Temporary; cleared when the band/mode is reinitialized

// SoftMute index per mode (AM/SSB)
int8_t AmSoftMuteIdx = 4;               // Default AM  = 4, range = 0 to 32
int8_t SsbSoftMuteIdx = 4;              // Default SSB = 4, range = 0 to 32

// Menu options
uint8_t volume = DEFAULT_VOLUME;        // Volume, range = 0 (muted) - 63
uint8_t currentSquelch[4] = {0};        // Squelch per mode: lower 7 bits = threshold, high bit selects SNR (1) vs RSSI (0)
uint8_t FmRegionIdx = 0;                // FM Region

uint16_t currentBrt = 130;              // Display brightness, range = 10 to 255 in steps of 5
uint16_t currentSleep = DEFAULT_SLEEP;  // Display sleep timeout, range = 0 to 255 in steps of 5
long elapsedSleep = millis();           // Display sleep timer
bool zoomMenu = false;                  // Display zoomed menu item
int8_t scrollDirection = 1;             // Menu scroll direction
#if defined(LILYGO_SI473X)
bool encoderHalfStep = true;             // T-Embed defaults to half-step decoding
#else
bool encoderHalfStep = false;            // Standard hardware defaults to full-step decoding
#endif

// Background screen refresh
uint32_t background_timer = millis();   // Background screen refresh timer.

//
// Current parameters
//
uint16_t currentCmd  = CMD_NONE;
uint8_t  currentMode = FM;
int16_t  currentBFO  = 0;

uint8_t  rssi = 0;
uint8_t  snr  = 0;

//
// Devices
//
Rotary encoder  = Rotary(ENCODER_PIN_B, ENCODER_PIN_A, encoderHalfStep);
ButtonTracker pb1 = ButtonTracker();
LGFX tft;
LGFX_Sprite spr(&tft);
SI4735_fixed rx;

// Multi Spectrum owns its input state and capture path; decoder services are not used.
static uint32_t multiSpectrumPreviousCpuMHz = 0;

static void setMultiSpectrumCpuBoost(bool enabled)
{
  if(enabled)
  {
    if(multiSpectrumPreviousCpuMHz == 0)
    {
      multiSpectrumPreviousCpuMHz = getCpuFrequencyMhz();
      setCpuFrequencyMhz(240);
    }
  }
  else if(multiSpectrumPreviousCpuMHz != 0)
  {
    setCpuFrequencyMhz(multiSpectrumPreviousCpuMHz);
    multiSpectrumPreviousCpuMHz = 0;
  }
}

// ============================================================================
// SKIZZEN-WASSERFALL (ECO-MODE) CONFIG & HELPERS (ORIGINAL BEHALTEN)
// ============================================================================
#define WATERFALL_HEIGHT  35
#define WATERFALL_WIDTH   (DISPLAY_WIDTH - 20) 
#define X_MID_START      100 
#define X_MID_WIDTH      60  

uint16_t getSketchedColor(uint8_t rssiVal) {
  if (rssiVal < 5)   return TFT_BLACK; 
  if (rssiVal < 20)  return 0xF800; // Rot   (TFT_RED)
  if (rssiVal < 30)  return 0xFFE0; // Gelb  (TFT_YELLOW)
  return 0x07E0;                    // Grün  (TFT_GREEN)
}

void drawEcoWaterfallStep(LGFX_Sprite &targetSprite, uint8_t currentRssi) {
    int wfX = 10; 
    int wfY = DISPLAY_HEIGHT - WATERFALL_HEIGHT - 5; 
    int xStart = wfX + X_MID_START;

    targetSprite.fillRect(xStart, wfY, X_MID_WIDTH, WATERFALL_HEIGHT, 0x0000); 
    
    uint16_t sigColor = getSketchedColor(currentRssi);
    int barH = map(currentRssi, 0, 45, 0, WATERFALL_HEIGHT);
    barH = constrain(barH, 0, WATERFALL_HEIGHT);
    
    targetSprite.fillRect(xStart + 10, wfY + WATERFALL_HEIGHT - barH, X_MID_WIDTH - 20, barH, sigColor);
}

void drawEcoWaterfallStatic(LGFX_Sprite &targetSprite) {
    int wfX = 10;
    int wfY = DISPLAY_HEIGHT - WATERFALL_HEIGHT - 5;

    targetSprite.drawRect(wfX, wfY, WATERFALL_WIDTH, WATERFALL_HEIGHT, 0xFFFF);
    targetSprite.fillRect(wfX, wfY, X_MID_START, WATERFALL_HEIGHT, 0x001F);
    targetSprite.fillRect(wfX + X_MID_START + X_MID_WIDTH, wfY, WATERFALL_WIDTH - (X_MID_START + X_MID_WIDTH), WATERFALL_HEIGHT, 0x001F);
}

//
// Hardware initialization and setup
//
void setup()
{
  setenv("TZ", "UTC0", 1);
  tzset();

  Serial.begin(115200);

  pinMode(ENCODER_PUSH_BUTTON, INPUT_PULLUP);
  pinMode(ENCODER_PIN_A, INPUT_PULLUP);
  pinMode(ENCODER_PIN_B, INPUT_PULLUP);

  if(PIN_AMP_EN >= 0)
  {
    pinMode(PIN_AMP_EN, OUTPUT);
    digitalWrite(PIN_AMP_EN, LOW);
  }

  pinMode(AUDIO_MUTE, OUTPUT);
  digitalWrite(AUDIO_MUTE, HIGH);

  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  delay(100);

  Wire.begin(ESP32_I2C_SDA, ESP32_I2C_SCL);

  ledcAttach(PIN_LCD_BL, 16000, 8);
  ledcWrite(PIN_LCD_BL, 0);

  tft.init();
  tft.setRotation(3);

  tft.fillScreen(TH.bg);
  spr.setPsram(true);
  spr.setColorDepth(16);
  spr.createSprite(DISPLAY_WIDTH, DISPLAY_HEIGHT);
  spr.setTextDatum(MC_DATUM);
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  spr.setTextColor(TH.text, TH.bg);

  if(digitalRead(ENCODER_PUSH_BUTTON)==LOW)
  {
    nvsErase();
    diskInit(true);

    ledcWrite(PIN_LCD_BL, 255);
    tft.setTextSize(2);
    tft.setTextColor(TH.text_warn, TH.bg);
    tft.println(getVersion(true));
    tft.println();
    tft.setTextColor(TH.text_warn, TH.bg);
    tft.print("Resetting Preferences");
    while(digitalRead(ENCODER_PUSH_BUTTON) == LOW) delay(100);
  }

  diskInit();
  logosInit();  // Prepare /logos and migrate legacy root-level PNG logos.
  dabLogoBegin();

  if(!ESP.getPsramSize() || !memoriesInit()) {
    ledcWrite(PIN_LCD_BL, 255);
    tft.setTextSize(2);
    tft.setTextColor(TH.text_warn, TH.bg);
    tft.println("PSRAM not detected");
#ifdef CONFIG_SPIRAM_MODE_OCT
    tft.println("(try the QSPI f/w version)");
#else
    tft.println("(try the OSPI f/w version)");
#endif
  while(1);
  }

  rx.setI2CFastModeCustom(800000UL);

  int16_t si4735Addr = rx.getDeviceI2CAddress(RESET_PIN);
  if(!si4735Addr)
  {
    ledcWrite(PIN_LCD_BL, 255);
    tft.setTextSize(2);
    tft.setTextColor(TH.text_warn, TH.bg);
    tft.println("Si4732 not detected");
    while(1);
  }

  rx.setup(RESET_PIN, MW_BAND_TYPE);

  if(!prefsLoad(SAVE_SETTINGS|SAVE_VERIFY))
  {
    prefsSave(SAVE_SETTINGS);
    spr.fillSprite(TH.bg);
    ledcWrite(PIN_LCD_BL, currentBrt);
    drawAboutHelp(0);
    while(digitalRead(ENCODER_PUSH_BUTTON)!=LOW) delay(100);
    while(digitalRead(ENCODER_PUSH_BUTTON)==LOW) delay(100);
  }

  // prefsLoad(SAVE_SETTINGS) above restores the user's last saved volume.
  // DEFAULT_VOLUME (35) is used only when no valid setting exists.

  webDiagLog("BOOT: startup");

  if(!prefsLoad(SAVE_MEMORIES|SAVE_VERIFY)) prefsSave(SAVE_MEMORIES);
  if(!prefsLoad(SAVE_BANDS|SAVE_VERIFY)) prefsSave(SAVE_BANDS);

  if(PIN_AMP_EN >= 0) digitalWrite(PIN_AMP_EN, HIGH);

  patchesInit();

  initVfo();
  delay(50);
  rx.setVolume(volume);
  rx.setMaxSeekTime(SEEK_TIMEOUT);

  if(splashDraw())
  {
    ledcWrite(PIN_LCD_BL, currentBrt);
    delay(3000);
  }
  drawScreen();
  ledcWrite(PIN_LCD_BL, currentBrt);

  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), rotaryEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_B), rotaryEncoder, CHANGE);

  netInit(wifiModeIdx);
  bleInit(bleModeIdx);
}


int16_t accelerateEncoder(int8_t dir)
{
  const uint32_t speedThresholds[] = {350, 60, 45, 35, 25};
  const uint16_t accelFactors[] =      {1,  2,  4,  8, 16};
  static uint32_t lastEncoderTime = 0;
  static uint32_t lastSpeed = speedThresholds[0];
  static uint16_t lastAccelFactor = accelFactors[0];
  static int8_t lastEncoderDir = 0;

  uint32_t currentTime = millis();
  lastSpeed = ((currentTime - lastEncoderTime) * 7 + lastSpeed * 3) / 10;

  if (lastSpeed > speedThresholds[0] || lastEncoderDir != dir) {
    lastSpeed = speedThresholds[0];
    lastAccelFactor = accelFactors[0];
  } else {
    for (int8_t i = LAST_ITEM(speedThresholds); i >= 0; i--) {
      if (lastSpeed <= speedThresholds[i] && lastAccelFactor < accelFactors[i]) {
        lastAccelFactor = accelFactors[i];
        break;
      }
    }
  }
  lastEncoderTime = currentTime;
  lastEncoderDir = dir;

  return(dir * lastAccelFactor);
}

ICACHE_RAM_ATTR void rotaryEncoder()
{
  uint8_t encoderStatus = encoder.process();
  if(encoderStatus)
  {
    int8_t delta = encoderStatus==DIR_CW? 1 : -1;
    int16_t accelDelta = accelerateEncoder(delta);

    if(abs(encoderCount) < 5)
    {
      encoderCount += delta;
      encoderCountAccel += accelDelta;
    }

    seekStop = true;
  }
}

void setEncoderHalfStep(bool enabled)
{
  noInterrupts();
  encoder.setHalfStep(enabled);
  encoderHalfStep = enabled;
  encoderCount = 0;
  encoderCountAccel = 0;
  interrupts();
}

uint32_t consumeEncoderCounts()
{
  int16_t encCount, encCountAccel;
  noInterrupts();
  encCount = encoderCount;
  encCountAccel = encoderCountAccel;
  encoderCount = 0;
  encoderCountAccel = 0;
  interrupts();
  return ((uint32_t)encCountAccel << 16) | ((uint16_t)encCount & 0xFFFF);
}

//
// Switch radio to given band (Original)
//
void useBand(const Band *band)
{
  currentFrequency = band->currentFreq;
  currentMode = band->bandMode;
  currentBFO = 0;
  ssbAvcHold = false;

  if(band->bandMode==FM)
  {
    rx.setFM(band->minimumFreq, band->maximumFreq, band->currentFreq, getCurrentStep()->step);
    rx.setTuneFrequencyAntennaCapacitor(1); 
    rx.setSeekFmLimits(band->minimumFreq, band->maximumFreq);
    rx.setSeekFmRssiThreshold(0);
    rx.setSeekFmSNRThreshold(1);
    rx.setFMDeEmphasis(fmRegions[FmRegionIdx].value);
    applyFmStereo();
    rx.RdsInit();
    rx.setRdsConfig(1, 2, 2, 2, 2);
    rx.setGpioCtl(1, 0, 0);
    rx.setGpio(0, 0, 0);
  }
  else
  {
    if(band->bandMode==AM)
    {
      rx.setAM(band->minimumFreq, band->maximumFreq, band->currentFreq, getCurrentStep()->step);
      rx.setSeekAmRssiThreshold(10);
      rx.setSeekAmSNRThreshold(3);
    }
    else
    {
      rx.setSSB(band->minimumFreq, band->maximumFreq, band->currentFreq, 0, currentMode);
      rx.setSSBConfig(getCurrentBandwidth()->idx, 1, 0, 1, 0, 1);
      if (currentMode == USB)
        rx.setSSBBfo(-(currentBFO + band->usbCal));
      else if (currentMode == LSB)
        rx.setSSBBfo(-(currentBFO + band->lsbCal));
      else
        rx.setSSBBfo(-currentBFO);
    }

    rx.setGpioCtl(1, 0, 0);
    rx.setGpio(1, 0, 0);
    rx.setSeekAmLimits(band->minimumFreq, band->maximumFreq);
  }

  doStep(0);
  doSoftMute(0);
  doAgc(0);
  doAvc(0);
  delay(100);
  rssi = 0;
  snr  = 0;
}

//
// Tune using BFO (Original ohne Auto-Mode Bug)
//
bool updateBFO(int newBFO, bool wrap)
{
  Band *band = getCurrentBand();
  int newFreq = currentFrequency;

  if(!isSSB()) newBFO = 0;

  if(newBFO > MAX_BFO || newBFO < -MAX_BFO)
  {
    int fCorrect = (newBFO / MAX_BFO) * MAX_BFO;
    newFreq += fCorrect / 1000;
    newBFO  -= fCorrect;
  }

  int f = newFreq * 1000 + newBFO;
  if(f < band->minimumFreq * 1000)
  {
    if(!wrap) return false;
    newFreq = band->maximumFreq;
    newBFO  = 0;
  }
  else if(f > band->maximumFreq * 1000)
  {
    if(!wrap) return false;
    newFreq = band->minimumFreq;
    newBFO  = 0;
  }

  if(newFreq != currentFrequency)
  {
    rx.setFrequency(newFreq);
    doAgc(0);
    currentFrequency = rx.getFrequency();
  }

  currentBFO = newBFO;

  if (currentMode == USB)
    rx.setSSBBfo(-(currentBFO + band->usbCal));
  else if (currentMode == LSB)
    rx.setSSBBfo(-(currentBFO + band->lsbCal));
  else
    rx.setSSBBfo(-currentBFO);

  band->currentFreq = currentFrequency + currentBFO / 1000;
  return true;
}

//
// Tune to a new frequency (Original)
//
bool updateFrequency(int newFreq, bool wrap)
{
  Band *band = getCurrentBand();

  if(newFreq < band->minimumFreq)
  {
    if(!wrap) return false; else newFreq = band->maximumFreq;
  }
  else if(newFreq > band->maximumFreq)
  {
    if(!wrap) return false; else newFreq = band->minimumFreq;
  }

  rx.setFrequency(newFreq);

  if(currentBFO) updateBFO(0, true);

  currentFrequency = rx.getFrequency();
  band->currentFreq = currentFrequency + currentBFO / 1000;
  return true;
}

bool consumeAbortPending()
{
  if(seekStop)
  {
    seekStop = false;
    return true;
  }
  if(bleConsumeAbortPending(bleModeIdx)) return true;
  if(serialConsumeAbortPending(usbModeIdx)) return true;
  if(tcpConsumeAbortPending(tcpModeIdx)) return true;

  if(pb1.update(digitalRead(ENCODER_PUSH_BUTTON) == LOW, 0).isPressed)
  {
    while(pb1.update(digitalRead(ENCODER_PUSH_BUTTON) == LOW).isPressed)
      delay(100);
    return true;
  }

  return false;
}

void showFrequencySeek(uint16_t freq)
{
  // The target firmware keeps currentFrequency in receiver units
  // (kHz for AM/SSB, 10 kHz units for FM), unlike upstream's Hz model.
  currentFrequency = freq;
  drawScreen();
}

// Hardware station seek for AM/FM. Keep the receiver's native frequency
// units here; updateFrequency() performs the final hardware/software sync.
static bool seekStation(bool up)
{
  if(currentMode != FM && currentMode != AM) return false;

  muteOn(MUTE_TEMP, true);
  clearStationInfo();
  rssi = snr = 0;

  // Clear a stale stop request, but do not discard a new pending user input.
  seekStop = false;
  if(!consumeAbortPending())
  {
    const uint16_t savedFrequency = currentFrequency;
    rx.seekStationProgress(showFrequencySeek, consumeAbortPending, up ? 1 : 0);

    // Reconcile the final hardware frequency even when the progress callback
    // was interrupted before it could report the receiver's final position.
    const uint16_t targetFrequency = rx.getCurrentFrequency();
    currentFrequency = savedFrequency;
    updateFrequency(targetFrequency, true);
  }

  clearStationInfo();
  identifyFrequency(currentFrequency + currentBFO / 1000);
  muteOn(MUTE_TEMP, false);
  return true;
}

bool doSeek(int16_t enc, int16_t enca)
{
  // Keep CMD_SEEK active while seeking. The main encoder loop must continue
  // routing unpressed encoder turns here instead of falling back to doTune().
  uiLayoutIdx = UI_DEFAULT;

  const bool scheduleSeek = seekMode() == SEEK_SCHEDULE;
  if(!scheduleSeek && !isSSB())
    return seekStation(enc > 0);

  muteOn(MUTE_TEMP, true);
  if(!scheduleSeek)
  {
    updateBFO(currentBFO + enca * getCurrentStep()->step, true);
  }
  else if(enc)
  {
    uint8_t hour, minute;
    clockGetHM(&hour, &minute);

    size_t offset = -1;
    const StationSchedule *schedule = enc > 0 ?
      eibiNext(currentFrequency + currentBFO / 1000, hour, minute, &offset) :
      eibiPrev(currentFrequency + currentBFO / 1000, hour, minute, &offset);

    if(schedule) updateFrequency(schedule->freq, false);
  }

  clearStationInfo();
  identifyFrequency(currentFrequency + currentBFO / 1000);
  muteOn(MUTE_TEMP, false);
  return true;
}

bool doTune(int16_t enc)
{
  if(isSSB())
  {
    uint32_t step = getCurrentStep()->step;
    uint32_t stepAdjust = (currentFrequency * 1000 + currentBFO) % step;
    step = !stepAdjust? step : enc>0? step - stepAdjust : stepAdjust;

    updateBFO(currentBFO + enc * step, true);
  }
  else
  {
    uint16_t step = getCurrentStep()->step;
    uint16_t stepAdjust = currentFrequency % step;
    stepAdjust = (currentMode==FM) && (step==20)? (stepAdjust+10) % step : stepAdjust;
    step = !stepAdjust? step : enc>0? step - stepAdjust : stepAdjust;

    updateFrequency(currentFrequency + step * enc, true);
  }

  clearStationInfo();
  identifyFrequency(currentFrequency + currentBFO / 1000);
  return(true);
}

bool doDigit(int16_t enc)
{
  bool updated = false;

  if(isSSB())
  {
    updated = updateBFO(currentBFO + enc * getFreqInputStep(), false);
  }
  else
  {
    updated = updateFrequency(currentFrequency + enc * getFreqInputStep(), false);
  }

  if (updated) {
    clearStationInfo();
    identifyFrequency(currentFrequency + currentBFO / 1000);
  }

  return(updated);
}

bool clickFreq(bool shortPress)
{
  if (shortPress) {
    bool updated = false;

     if(isSSB()) {
       updated = updateBFO(currentBFO - (currentFrequency * 1000 + currentBFO) % getFreqInputStep(), false);
     } else {
       updated = updateFrequency(currentFrequency - currentFrequency % getFreqInputStep(), false);
     }

     if (updated) {
       clearStationInfo();
       identifyFrequency(currentFrequency + currentBFO / 1000);
     }
     return true;
  }
  return false;
}

bool processRssiSnr()
{
  static uint32_t updateCounter = 0;
  bool needRedraw = false;

  rx.getCurrentReceivedSignalQuality();
  int newRSSI = rx.getCurrentRSSI();
  int newSNR = rx.getCurrentSNR();

  uint8_t squelchValue = currentSquelch[currentMode] & 0x7f;
  uint8_t squelchParam = (currentSquelch[currentMode] & 0x80)? newSNR:newRSSI;
  if(squelchValue)
  {
    if(squelchParam >= squelchValue && muteOn(MUTE_SQUELCH))
    {
      muteOn(MUTE_SQUELCH, false);
    }
    else if(squelchParam < squelchValue && !muteOn(MUTE_SQUELCH))
    {
      muteOn(MUTE_SQUELCH, true);
    }
  }
  else if(muteOn(MUTE_SQUELCH))
  {
    muteOn(MUTE_SQUELCH, false);
  }

  if(!(updateCounter++ & 7))
  {
    if(newRSSI != rssi)
    {
      rssi = newRSSI;
      needRedraw = true;
    }
    if(newSNR != snr)
    {
      snr = newSNR;
      needRedraw = true;
    }
  }
  
  if(currentMode == FM && fmDxActive()) fmDxTick(static_cast<uint8_t>(newRSSI), static_cast<uint8_t>(newSNR), millis());

  // Eco-Waterfall beibehalten
  drawEcoWaterfallStep(spr, rssi);

  return needRedraw;
}

void loop()
{
  static bool decoderMenuLongPressHandled = false;
  uint32_t currentTime = millis();
  // Remember the last band and frequency used for frequency-dependent layout hints.
  static uint32_t lastBandplanDisplayFrequency = UINT32_MAX;
  static const Band *lastBandplanDisplayBand = nullptr;
  bool needRedraw = false;

  uint32_t encCounts = consumeEncoderCounts();
  int16_t encCount = (int16_t)(encCounts & 0xFFFF);
  int16_t encCountAccel = (int16_t)(encCounts >> 16);

  ButtonTracker::State pb1st = pb1.update(digitalRead(ENCODER_PUSH_BUTTON) == LOW);
  if(!pb1st.isPressed) decoderMenuLongPressHandled = false;

  // Neon Bars behaves like a normal radio layout; only its independent sampler is managed here.
  if(uiLayoutIdx == 9 && !multiSpectrumCapture().active())
  {
    if(multiSpectrumCapture().begin())
      setMultiSpectrumCpuBoost(true);
    else
    {
      uiLayoutIdx = 6;
      prefsRequestSave(SAVE_SETTINGS, true);
      setMultiSpectrumCpuBoost(false);
      needRedraw = true;
    }
  }
  else if(uiLayoutIdx != 9 && multiSpectrumCapture().active())
  {
    multiSpectrumCapture().end();
    setMultiSpectrumCpuBoost(false);
  }

  // RF-Monitor tools (Waterfall, Signal History, Band Monitor) share one reliable long-press exit.
  // Handle it immediately after sampling the physical button, before encoder/menu paths can consume it.
  if(currentCmd == CMD_RF_MONITOR && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    rfMonitorClick(false);
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  // Handle HF Bandmonitor exit immediately after sampling the physical button.
  if(currentCmd == CMD_BAND_OPENING && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    bandOpeningUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if(currentCmd == CMD_WEATHER && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    weatherUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if(currentCmd == CMD_MOON_CALENDAR && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    moonUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  // Handle FM DX screen exit immediately after sampling the physical button.
  if(currentCmd == CMD_FM_DX && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    fmDxUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  // Handle CW exit immediately after sampling the physical button.
  if(currentCmd == CMD_CW_DECODER && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    cwUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  // Handle RTTY exit immediately after sampling the physical button. Keep this
  // ahead of encoder/remote input processing so a long hold cannot be consumed
  // by another input path before the decoder gets a chance to close cleanly.
  if(currentCmd == CMD_NAVTEX_DECODER && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    navtexUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if(currentCmd == CMD_EIBI_ON_AIR && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    eibiOnAirUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if(currentCmd == CMD_RTTY_DECODER && pb1st.isLongPressed && !decoderMenuLongPressHandled)
  {
    decoderMenuLongPressHandled = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    rttyUiExit();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  int ser_event = serialLoop(usbModeIdx);
  needRedraw |= !!(ser_event & REMOTE_CHANGED);
  pb1st.isPressed |= !!(ser_event & REMOTE_PRESSED);
  pb1st.wasClicked |= !!(ser_event & REMOTE_CLICK);
  pb1st.wasShortPressed |= !!(ser_event & REMOTE_SHORT_PRESS);
  int ser_direction = ser_event >> REMOTE_DIRECTION;
  encCount = ser_direction? ser_direction : encCount;
  encCountAccel = ser_direction? ser_direction : encCountAccel;
  if(ser_event & REMOTE_PREFS) prefsRequestSave(SAVE_ALL);

  int ble_event = bleLoop(bleModeIdx);
  needRedraw |= !!(ble_event & REMOTE_CHANGED);
  pb1st.isPressed |= !!(ble_event & REMOTE_PRESSED);
  pb1st.wasClicked |= !!(ble_event & REMOTE_CLICK);
  pb1st.wasShortPressed |= !!(ble_event & REMOTE_SHORT_PRESS);
  int ble_direction = ble_event >> REMOTE_DIRECTION;
  encCount = ble_direction? ble_direction : encCount;
  encCountAccel = ble_direction? ble_direction : encCountAccel;
  if(ble_event & REMOTE_PREFS) prefsRequestSave(SAVE_ALL);

  int tcp_event = tcpLoop(tcpModeIdx);
  needRedraw |= !!(tcp_event & REMOTE_CHANGED);
  pb1st.isPressed |= !!(tcp_event & REMOTE_PRESSED);
  pb1st.wasClicked |= !!(tcp_event & REMOTE_CLICK);
  pb1st.wasShortPressed |= !!(tcp_event & REMOTE_SHORT_PRESS);
  int tcp_direction = tcp_event >> REMOTE_DIRECTION;
  encCount = tcp_direction? tcp_direction : encCount;
  encCountAccel = tcp_direction? tcp_direction : encCountAccel;
  if(tcp_event & REMOTE_PREFS) prefsRequestSave(SAVE_ALL);

  if(encCount && sleepOn() && sleepModeIdx==SLEEP_LOCKED) encCount = encCountAccel = 0;

  // The Quick Menu is opened by a long press from the normal radio screen.
  // It owns encoder/button input until an item is selected or the menu closes.
  if(quickMenuIsActive())
  {
    if(encCount) { quickMenuRotate(encCount); needRedraw = true; encCount = encCountAccel = 0; }
    if(pb1st.isLongPressed && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      quickMenuClose();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
      needRedraw = true;
    }
    else if(pb1st.wasClicked || pb1st.wasShortPressed)
    {
      quickMenuSelect();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    encCount = encCountAccel = 0;
  }
  else if(currentCmd == CMD_NONE && pb1st.isLongPressed && !decoderMenuLongPressHandled && !sleepOn())
  {
    decoderMenuLongPressHandled = true;
    quickMenuOpen();
    pb1st.wasClicked = pb1st.wasShortPressed = false;
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if (encCount && pb1st.isPressed) pushAndRotate = true;

  if(!pb1st.isPressed && pushAndRotate)
  {
    pushAndRotate = false;
    needRedraw = true;
  }

  if(currentCmd == CMD_DUAL_RX)
  {
    // Handle a long press only once per physical press. ButtonTracker reports
    // isLongPressed continuously while the encoder remains held.
    static bool dualRxLongPressHandled = false;
    if(!pb1st.isPressed) dualRxLongPressHandled = false;

    if(pb1st.isLongPressed && !dualRxLongPressHandled)
    {
      dualRxLongPressHandled = true;
      // Long press only dims/wakes the display; Dual RX keeps scanning in the background.
      sleepOn(!sleepOn());
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = false;
      pb1st.wasShortPressed = false;
      needRedraw = true;
    }
    else if(pb1st.wasClicked || pb1st.wasShortPressed)
    {
      if(dualRxSetupStage == 1 || dualRxSetupStage == 2)
      {
        currentCmd = CMD_FREQ_KEYPAD;
        freqKeypadReset();
      }
      else if(dualRxSetupStage == 3) dualRxBeginScan();
      else if(dualRxSetupStage == 4)
      {
        // A short click stops the scan and wakes the display if it was dimmed.
        if(sleepOn()) sleepOn(false);
        dualRxStop();
      }
      needRedraw = true;
      elapsedCommand = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = pb1st.isLongPressed = false;
    }
    encCount = encCountAccel = 0;
  }

  // Prioritize encoder input before a Dual RX band switch. selectBand() can
  // block while retuning; avoid starting that work while the physical button is held.
  if(currentCmd == CMD_DUAL_RX && digitalRead(ENCODER_PUSH_BUTTON) != LOW && dualRxTick(currentTime))
    needRedraw = true;

  if(currentCmd == CMD_BAND_OPENING)
    bandOpeningService.update(getWiFiStatus() == 2);
  if(currentCmd == CMD_WEATHER)
    weatherService.update(getWiFiStatus() == 2);

  // Keep the weather artwork animated only while its screen is visible.
  if(currentCmd == CMD_WEATHER && weatherUiTick(currentTime))
    needRedraw = true;

  if(currentCmd == CMD_RF_MONITOR && rfMonitorTick(currentTime))
    needRedraw = true;

  if(currentCmd == CMD_MORSE_REMOTE)
  {
    morseRemoteInput(pb1st.isPressed, currentTime);
    pb1st.wasClicked = pb1st.wasShortPressed = pb1st.isLongPressed = false;
    encCount = encCountAccel = 0;
    if(morseRemoteTick(currentTime)) needRedraw = true;
  }

  if(currentCmd == CMD_RF_MONITOR && encCount)
  {
    rfMonitorRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_BAND_OPENING && encCount)
  {
    bandOpeningUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_WEATHER && encCount)
  {
    weatherUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_MOON_CALENDAR && encCount)
  {
    encCount = encCountAccel = 0;
    elapsedSleep = elapsedCommand = currentTime;
  }

  if(currentCmd == CMD_FM_DX && encCount)
  {
    fmDxUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_FTX_DECODER && encCount)
  {
    ftxUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_AMBERWAVE_FTX && encCount)
  {
    amberwaveFtxUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_CW_DECODER && encCount)
  {
    cwUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_WEFAX_DECODER && encCount)
  {
    wefaxUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_NAVTEX_DECODER && encCount)
  {
    navtexUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_EIBI_ON_AIR && encCount)
  {
    eibiOnAirUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_RTTY_DECODER && encCount)
  {
    rttyUiRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_DECODER_FREQUENCIES && encCount)
  {
    decoderFrequencyRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_ALL_SPECTRUM_INPUT && encCount)
  {
    allBandSpectrumInputRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_ALL_SPECTRUM && encCount)
  {
    allBandSpectrumRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
  }

  if(currentCmd == CMD_SPECTRUM_INPUT && encCount)
  {
    spectrumScannerInputRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
    encCount = encCountAccel = 0;
  }

  if(currentCmd == CMD_SPECTRUM && encCount)
  {
    spectrumScannerRotate(encCount);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime;
  }

  if(currentCmd != CMD_DUAL_RX && currentCmd != CMD_SPECTRUM && currentCmd != CMD_SPECTRUM_INPUT && currentCmd != CMD_ALL_SPECTRUM && currentCmd != CMD_ALL_SPECTRUM_INPUT && pushAndRotate)
  {
    if(encCount)
    {
      switch(currentCmd)
      {
        case CMD_NONE:
          currentCmd = CMD_FREQ_KEYPAD;
          freqKeypadReset();
          needRedraw = true;
          break;
        case CMD_FREQ:
          doSelectDigit(encCount);
          needRedraw = true;
          break;
        case CMD_SEEK:
          needRedraw |= doTune(encCount);
          prefsRequestSave(SAVE_CUR_BAND);
          break;
      }
    }
    elapsedSleep = elapsedCommand = currentTime;
  }
  else if(currentCmd != CMD_DUAL_RX && currentCmd != CMD_SPECTRUM && currentCmd != CMD_SPECTRUM_MENU && currentCmd != CMD_SPECTRUM_INPUT && currentCmd != CMD_ALL_SPECTRUM && currentCmd != CMD_ALL_SPECTRUM_INPUT)
  {
    if(encCount)
    {
      switch(currentCmd)
      {
        case CMD_NONE:
          if(uiLayoutIdx == UI_PHYS1CS)
            needRedraw |= phys1csBrowse(encCount);
          else
          {
            needRedraw |= doTune(encCountAccel);
            prefsRequestSave(SAVE_CUR_BAND);
          }
          break;
        case CMD_SCAN:
          needRedraw |= doTune(encCountAccel);
          prefsRequestSave(SAVE_CUR_BAND);
          break;
        case CMD_FREQ_KEYPAD:
          doFreqKeypad(encCount);
          needRedraw = true;
          break;
        case CMD_FREQ:
          if(uiLayoutIdx == UI_PHYS1CS)
            needRedraw |= phys1csDoDigit(encCount);
          else
            needRedraw |= doDigit(encCount);
          prefsRequestSave(SAVE_CUR_BAND);
          break;
        case CMD_SEEK:
          needRedraw |= doSeek(encCount, encCountAccel);
          currentTime = millis();
          prefsRequestSave(SAVE_CUR_BAND);
          break;
        default:
          needRedraw |= doSideBar(currentCmd, encCount, encCountAccel);
          prefsRequestSave(SAVE_ALL);
          break;
      }

      elapsedSleep = elapsedCommand = currentTime;
    }
    else if(currentCmd == CMD_FREQ_KEYPAD && pb1st.isLongPressed)
    {
      // Cancelling keypad input during DUAL RX setup must also restore the
      // radio state that was active before entering the setup wizard.
      if(dualRxSetupStage == 1 || dualRxSetupStage == 2)
        dualRxStop();
      else
        currentCmd = CMD_NONE;
      needRedraw = true;
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_FTX_DECODER && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      ftxUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_AMBERWAVE_FTX && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      amberwaveFtxUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_CW_DECODER && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      cwUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_NAVTEX_DECODER && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      navtexUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_RTTY_DECODER && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      rttyUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_WEFAX_DECODER && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      wefaxUiExit();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    else if(pb1st.isLongPressed && currentCmd == CMD_DECODER_FREQUENCIES && !decoderMenuLongPressHandled)
    {
      decoderMenuLongPressHandled = true;
      needRedraw |= decoderFrequencyBack();
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    // Legacy global long-press display sleep is intentionally disabled.
    // Keep this implementation commented out so it can be restored if needed.
    /*
    else if(pb1st.isLongPressed && !decoderMenuLongPressHandled)
    {
      sleepOn(!sleepOn());
      elapsedSleep = elapsedCommand = currentTime = millis();
    }
    */
    else if(currentCmd == CMD_FREQ_KEYPAD && (pb1st.wasClicked || pb1st.wasShortPressed))
    {
      clickFreqKeypad(true);
      needRedraw = true;
    }
    // The HF Bandmonitor uses a click to request a manual refresh.
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_RF_MONITOR)
    {
      rfMonitorClick(pb1st.wasShortPressed);
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_BAND_OPENING)
    {
      bandOpeningUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_WEATHER)
    {
      weatherUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_MOON_CALENDAR)
    {
      moonUiRefresh();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    // The native Spectrum keypad handles its own encoder clicks below.
    // Do not let the generic click handler clear CMD_SPECTRUM_INPUT first.
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_FM_DX)
    {
      fmDxUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_FTX_DECODER)
    {
      ftxUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_AMBERWAVE_FTX)
    {
      amberwaveFtxUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_CW_DECODER)
    {
      cwUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_NAVTEX_DECODER)
    {
      navtexUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_EIBI_ON_AIR)
    {
      eibiOnAirUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_RTTY_DECODER)
    {
      rttyUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd == CMD_WEFAX_DECODER)
    {
      wefaxUiClick();
      needRedraw = true;
      elapsedSleep = elapsedCommand = currentTime = millis();
      pb1st.wasClicked = pb1st.wasShortPressed = false;
    }
    else if((pb1st.wasClicked || pb1st.wasShortPressed) && currentCmd != CMD_SPECTRUM_INPUT)
    {
      elapsedSleep = elapsedCommand = currentTime;

      if(sleepOn())
      {
        if(currentSleep)
        {
          sleepOn(false);
          needRedraw = true;
        }
        else if(sleepModeIdx == SLEEP_UNLOCKED)
        {
          if(pb1st.wasShortPressed && currentCmd==CMD_NONE)
            currentCmd = CMD_VOLUME;
          else if(currentCmd==CMD_VOLUME)
            clickHandler(currentCmd, pb1st.wasShortPressed);

          needRedraw = true;
        }
      }
      else if(currentCmd == CMD_ALL_SPECTRUM_INPUT || currentCmd == CMD_ALL_SPECTRUM)
      { /* Dedicated ALL Band handlers below own these clicks. */ }
      else if(uiLayoutIdx == UI_PHYS1CS && phys1csClick(pb1st.wasShortPressed))
      {
        needRedraw = true;
        elapsedSleep = elapsedCommand = currentTime = millis();
      }
      else if(clickHandler(currentCmd, pb1st.wasShortPressed))
      {
        needRedraw = true;
        elapsedSleep = elapsedCommand = currentTime = millis();

        // Opening Spectrum from the menu uses this same encoder click.
        // Consume it here so it cannot immediately accept/close the scanner below.
        if(currentCmd == CMD_SPECTRUM || currentCmd == CMD_SPECTRUM_MENU || currentCmd == CMD_SPECTRUM_INPUT || currentCmd == CMD_ALL_SPECTRUM || currentCmd == CMD_ALL_SPECTRUM_INPUT)
          pb1st.wasClicked = pb1st.wasShortPressed = false;
      }
      else if(currentCmd != CMD_NONE)
      {
        currentCmd = CMD_NONE;
        needRedraw = true;
      }
      else if(pb1st.wasShortPressed)
      {
        currentCmd = CMD_VOLUME;
        needRedraw = true;
      }
      else
      {
        currentCmd = CMD_MENU;
        needRedraw = true;
      }
    }
  }

  if(currentCmd == CMD_ALL_SPECTRUM_INPUT && (pb1st.wasClicked || pb1st.wasShortPressed))
  {
    allBandSpectrumInputClick(true);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }
  else if(currentCmd == CMD_ALL_SPECTRUM_INPUT && pb1st.isLongPressed)
  {
    allBandSpectrumCancel();
    needRedraw = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }

  if(currentCmd == CMD_ALL_SPECTRUM && (pb1st.wasClicked || pb1st.wasShortPressed))
  {
    allBandSpectrumSelect();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }
  else if(currentCmd == CMD_ALL_SPECTRUM && pb1st.isLongPressed)
  {
    allBandSpectrumCancel();
    needRedraw = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }


  if(currentCmd == CMD_SPECTRUM_INPUT && (pb1st.wasClicked || pb1st.wasShortPressed))
  {
    spectrumScannerInputClick(true);
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }
  else if(currentCmd == CMD_SPECTRUM_INPUT && pb1st.isLongPressed)
  {
    spectrumScannerInputCancel();
    needRedraw = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }

  if(currentCmd == CMD_SPECTRUM && (pb1st.wasClicked || pb1st.wasShortPressed))
  {
    spectrumScannerSelect();
    needRedraw = true;
    elapsedSleep = elapsedCommand = currentTime = millis();
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }
  else if(currentCmd == CMD_SPECTRUM && pb1st.isLongPressed)
  {
    // Leave the graph without tuning; only a short click accepts a point.
    currentCmd = CMD_NONE;
    needRedraw = true;
    pb1st.wasClicked = pb1st.wasShortPressed = false;
  }

  if(currentCmd == CMD_FM_DX && fmDxUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_FTX_DECODER && ftxUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_AMBERWAVE_FTX && amberwaveFtxUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_NAVTEX_DECODER && navtexUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_EIBI_ON_AIR && eibiOnAirUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_RTTY_DECODER && rttyUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_WEFAX_DECODER && wefaxUiTick(currentTime))
    needRedraw = true;
  if(currentCmd == CMD_CW_DECODER && cwUiTick(currentTime))
    needRedraw = true;

  if(currentCmd == CMD_DECODER_FREQUENCIES && decoderFrequencyTick(currentTime))
    needRedraw = true;

  if((currentTime - elapsedCommand) > ELAPSED_COMMAND)
  {
    if(currentCmd != CMD_NONE && currentCmd != CMD_SEEK && currentCmd != CMD_SCAN && currentCmd != CMD_MEMORY && currentCmd != CMD_DUAL_RX && currentCmd != CMD_SPECTRUM && currentCmd != CMD_SPECTRUM_MENU && currentCmd != CMD_SPECTRUM_INPUT && currentCmd != CMD_ALL_SPECTRUM && currentCmd != CMD_ALL_SPECTRUM_INPUT && currentCmd != CMD_DECODER_FREQUENCIES && currentCmd != CMD_FTX_DECODER && currentCmd != CMD_AMBERWAVE_FTX && currentCmd != CMD_RTTY_DECODER && currentCmd != CMD_NAVTEX_DECODER && currentCmd != CMD_EIBI_ON_AIR && currentCmd != CMD_WEFAX_DECODER && currentCmd != CMD_CW_DECODER && currentCmd != CMD_WIFI_INFO && currentCmd != CMD_FM_DX && currentCmd != CMD_BAND_OPENING && currentCmd != CMD_WEATHER && currentCmd != CMD_MOON_CALENDAR && currentCmd != CMD_RF_MONITOR && currentCmd != CMD_MORSE_REMOTE && currentCmd != CMD_VOLUME)
    {
      currentCmd = CMD_NONE;
      needRedraw = true;
    }

    elapsedCommand = currentTime;
  }

  if(currentSleep && !sleepOn() && ((currentTime - elapsedSleep) > currentSleep * 1000))
  {
    sleepOn(true);
    elapsedSleep = elapsedCommand = currentTime = millis();
  }

  if((currentTime - elapsedRSSI) > MIN_ELAPSED_RSSI_TIME)
  {
    needRedraw |= processRssiSnr();
    elapsedRSSI = currentTime;
  }

  if((currentTime - lastRDSCheck) > RDS_CHECK_TIME)
  {
    needRedraw |= (currentMode == FM) && checkRds();
    lastRDSCheck = currentTime;
  }

  if((currentTime - lastScheduleCheck) > SCHEDULE_CHECK_TIME)
  {
    needRedraw |= identifyFrequency(currentFrequency + currentBFO / 1000, true);
    lastScheduleCheck = currentTime;
  }

  // Refresh frequency-dependent hints immediately after tuning changes.
  const uint32_t bandplanDisplayFrequency =
    currentFrequency + currentBFO / 1000;
  const Band *bandplanDisplayBand = getCurrentBand();
  if(bandplanDisplayFrequency != lastBandplanDisplayFrequency ||
     bandplanDisplayBand != lastBandplanDisplayBand)
  {
    lastBandplanDisplayFrequency = bandplanDisplayFrequency;
    lastBandplanDisplayBand = bandplanDisplayBand;
    needRedraw = true;
  }

  if((currentTime - lastNTPCheck) > NTP_CHECK_TIME)
  {
    needRedraw |= ntpSyncTime();
    lastNTPCheck = currentTime;
  }

  prefsTickTime();
  netTickTime();
  webSpectrumTick();
  needRedraw |= patchesTick();
  needRedraw |= clockUpdate();

  if(needRedraw) background_timer = currentTime;
  if((currentTime - background_timer) > BACKGROUND_REFRESH_TIME)
  {
    if(currentCmd == CMD_NONE) needRedraw = true;
    background_timer = currentTime;
  }

  needRedraw |= statusTick(millis());

  // Neon Bars is a live instrument: redraw it independently of the normal
  // five-second idle refresh used by static radio layouts.
  static uint32_t lastNeonBarsFrame = 0;
  const uint32_t neonBarsNow = millis();
  if(uiLayoutIdx == 9 && currentCmd == CMD_NONE &&
     neonBarsNow - lastNeonBarsFrame >= 33)
  {
    lastNeonBarsFrame = neonBarsNow;
    needRedraw = true;
  }

  if(needRedraw) {
    drawScreen();
    // The RF-Monitor owns the full sprite while its plots are visible.
    // Keep the Eco-Waterfall frame from being painted over that screen.
    if(currentCmd != CMD_RF_MONITOR && currentCmd != CMD_MORSE_REMOTE)
      drawEcoWaterfallStatic(spr);
  }

  delay(5);
}