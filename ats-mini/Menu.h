#ifndef MENU_H
#define MENU_H

#include "Common.h"

// Band Types
#define FM_BAND_TYPE  0
#define MW_BAND_TYPE  1
#define SW_BAND_TYPE  2
#define LW_BAND_TYPE  3

// Commands
#define CMD_NONE       0x0000
#define CMD_FREQ       0x0100
#define CMD_BAND       0x1000 //-MENU MODE starts here
#define CMD_VOLUME     0x1100 // |
#define CMD_AGC        0x1200 // |
#define CMD_BANDWIDTH  0x1300 // |
#define CMD_STEP       0x1400 // |
#define CMD_MODE       0x1500 // |
#define CMD_MENU       0x1600 // |
#define CMD_SOFTMUTE   0x1700 // |
#define CMD_AVC        0x1800 // |
#define CMD_MEMORY     0x1900 // |
#define CMD_SEEK       0x1A00 // |
#define CMD_SCAN       0x1B00 // |
#define CMD_SQUELCH    0x1C00 //-+
#define CMD_SETTINGS   0x2000 //-SETTINGS MODE starts here
#define CMD_BRT        0x2100 // |
#define CMD_CAL        0x2200 // |
#define CMD_RDS        0x2300 // |
#define CMD_UTCOFFSET  0x2400 // |
#define CMD_FM_REGION  0x2500 // |
#define CMD_THEME      0x2600 // |
#define CMD_UI         0x2700 // |
#define CMD_ZOOM       0x2800 // |
#define CMD_SCROLL     0x2900 // |
#define CMD_SLEEP      0x2A00 // |
#define CMD_SLEEPMODE  0x2B00 // |
#define CMD_LOADEIBI   0x2C00 // |
#define CMD_USBMODE    0x2D00 // |
#define CMD_TCPMODE    0x2E00 // |
#define CMD_BLEMODE    0x2F00 // |
#define CMD_WIFIMODE   0x3000 // |
#define CMD_DATETIME   0x3100 // |
#define CMD_UPDATEFW   0x3200 // |
#define CMD_FM_STEREO  0x3300 // |
#define CMD_DSP_PATCHES 0x3400 // |
#define CMD_ABOUT      0x3500 //-+
#define CMD_FREQ_KEYPAD 0x3600 // |
#define CMD_BFO         0x3700 // |
#define CMD_DUAL_RX     0x3800 // DUAL RX screen
#define CMD_SPECTRUM    0x3900 // Native spectrum scanner
#define CMD_SPECTRUM_MENU 0x3A00 // Spectrum submenu
#define CMD_SPECTRUM_INPUT 0x3B00 // Independent VHF scanner frequency keypad
#define CMD_ALL_SPECTRUM 0x3C00 // Isolated ALL Band Spectrum graph
#define CMD_ALL_SPECTRUM_INPUT 0x3D00 // Isolated ALL Band Spectrum keypad
#define CMD_DECODER_FREQUENCIES 0x3E00 // Decoder frequency categories and presets
#define CMD_FTX_DECODER 0x3F00 // FT8/FT4 decoder screen
#define CMD_RTTY_DECODER 0x4000 // RTTY decoder screen
#define CMD_CW_DECODER   0x4100 // CW decoder screen
#define CMD_DECODER_MENU 0x4300 // Scrolling decoder submenu
#define CMD_FM_DX       0x4400 // FM adaptive DX reception screen
#define CMD_BAND_OPENING 0x4A00 // HF Bandmonitor screen
#define CMD_PROGRAMMES  0x4B00 // Dedicated extra programmes submenu
#define CMD_WIFI_INFO  0x4C00 // Read-only Wi-Fi connection information
#define CMD_RF_MONITOR_MENU 0x4D00 // RF-Monitor tools submenu
#define CMD_RF_MONITOR 0x4E00 // RF-Monitor visualization
#define CMD_MORSE_REMOTE 0x4F00 // Browser-based CW Trainer paddle remote
#define CMD_AMBERWAVE_FTX 0x5000 // Isolated Amberwave FT8 four-view screen
#define CMD_WEFAX_DECODER 0x5100 // Amberwave WEFAX image receiver
#define CMD_NAVTEX_DECODER 0x5200 // Amberwave NAVTEX SITOR-B receiver
#define CMD_EIBI_ON_AIR 0x5300 // EiBi scheduled on-air station browser
#define CMD_WEATHER 0x5400 // On-demand weather report screen
#define CMD_MOON_CALENDAR 0x5500 // On-demand Moon phase and next-event calendar
bool tuneEiBiFrequency(uint16_t frequencyKHz);
enum EiBiUiTextId : uint8_t {
  EIBI_UI_TUNE, EIBI_UI_BAND, EIBI_UI_LANGUAGE, EIBI_UI_REFRESH,
  EIBI_UI_BACK, EIBI_UI_EXIT, EIBI_UI_TITLE, EIBI_UI_BAND_LABEL,
  EIBI_UI_LANGUAGE_LABEL, EIBI_UI_ALL, EIBI_UI_MISSING_TITLE,
  EIBI_UI_MISSING_BODY, EIBI_UI_CLOCK_MISSING, EIBI_UI_SYNC_CLOCK,
  EIBI_UI_NO_STATIONS, EIBI_UI_CHANGE_FILTER, EIBI_UI_TUNE_FAILED,
  EIBI_UI_NO_BAND, EIBI_UI_TURN_STATION, EIBI_UI_CLICK_ACTIONS,
  EIBI_UI_LONG_EXIT, EIBI_UI_ACTIONS, EIBI_UI_TURN_SELECT,
  EIBI_UI_CLICK_OPEN, EIBI_UI_ON_AIR_STATION
};
const char *eibiOnAirUiText(uint8_t id);



// UI Layouts
#define UI_DEFAULT  0
#define UI_SMETER   1
#define UI_TINYRADIO 6
#define UI_PHYS1CS 10

// Seek modes
#define SEEK_DEFAULT  0
#define SEEK_SCHEDULE 1

//
// Data Types
//

typedef struct
{
  uint8_t idx;      // SI473X device bandwidth index
  const char *desc; // Bandwidth description
} Bandwidth;

typedef struct
{
  uint16_t freq;       // Frequency in kHz
  uint8_t band;
  uint8_t mode;
  int8_t stepIdx;
  int8_t bandwidthIdx;
} VfoState;
const Bandwidth *getCurrentBandwidth();

typedef struct
{
  int step;         // Step
  const char *desc; // Step description
  uint8_t spacing;  // Seek spacing
} Step;

typedef struct
{
  uint8_t mode;     // Combination of RDS_* values
  const char *desc; // Mode description
} RDSMode;

//
// Global Variables
//

extern Band bands[];
extern uint8_t memoryIdx;
extern const UTCOffset utcOffsets[];
extern const char *bandModeDesc[];
extern const FMRegion fmRegions[];
extern int bandIdx;
extern VfoState vfos[2];
extern uint8_t vfoIdx;
extern bool vfoInitialized;

void initVfo();
VfoState captureVfo();
void dualRxStart();
void dualRxStop();
bool dualRxTick(uint32_t now);
extern uint8_t dualRxDisplaySlot;
extern VfoState dualRxVfos[2];
extern uint8_t dualRxSetupStage;
void dualRxKeypadComplete(const VfoState &configured);
void dualRxBeginScan();

// These are menu commands
static inline bool isMenuMode(uint16_t cmd)
{
  return((cmd>=CMD_BAND) && (cmd<CMD_SETTINGS)) ||
         cmd == CMD_SPECTRUM_MENU || cmd == CMD_DECODER_MENU || cmd == CMD_PROGRAMMES || cmd == CMD_RF_MONITOR_MENU;
}

// These are settings
static inline bool isSettingsMode(uint16_t cmd)
{
  return((cmd>=CMD_SETTINGS) && (cmd<CMD_ABOUT));
}

uint8_t seekMode(bool toggle = false);
void drawSideBar(uint16_t cmd, int x, int y, int sx);
void drawFullScreenMenu(uint16_t cmd);
void drawVolumePopup();
void drawBrightnessPopup();
void drawSettingsPopup(uint16_t cmd);
void drawRadioMenuPopup(uint16_t cmd);
void drawDecoderFrequencyMenu();
void decoderFrequencyOpen();
bool decoderFrequencyRotate(int16_t enc);
bool decoderFrequencyClick();
bool decoderFrequencyBack();
bool decoderFrequencyTick(uint32_t now);
bool doSideBar(uint16_t cmd, int16_t enc, int16_t enca);
void doSelectDigit(int16_t enc);
void resetFreqInputPos();
bool clickHandler(uint16_t cmd, bool shortPress);
void selectBand(uint8_t idx, bool drawLoadingPatch = true);
extern bool webDiagEnabled;
void webDiagLog(const char *event);
void applyFmStereo();
int getTotalBands();
int getTotalModes();
Band *getCurrentBand();
uint8_t getFreqInputPos();
int getFreqInputStep();
const Step *getCurrentStep();
const Bandwidth *getCurrentBandwidth();
uint8_t getRDSMode();

int8_t getCurrentUTCOffset();
int getTotalUTCOffsets();

void doSoftMute(int16_t enc);
void doAgc(int16_t enc);
void doAvc(int16_t enc);
void doFmRegion(int16_t enc);
void doFmStereo(int16_t enc);
void doBandwidth(int16_t enc);
void doVolume(int16_t enc);
void doBrt(int16_t enc);
void doCal(int16_t enc);
void doStep(int16_t enc);
void doMode(int16_t enc);
void doBand(int16_t enc);

#endif // MENU_H
