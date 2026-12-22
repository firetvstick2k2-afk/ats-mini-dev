#include "Common.h"
#include "Themes.h"
#include "Storage.h"
#include "Utils.h"
#include "Menu.h"
#include "BleMode.h"
#include "Draw.h"
#include "src/ftx/FtxUi.h"
#include "src/ftx/AmberwaveFtxUi.h"
#include "src/rtty/RttyUi.h"
#include "src/wefax/WefaxUi.h"
#include "src/navtex/NavtexUi.h"
#include "src/radio/EibiOnAirUi.h"
#include "src/cw/CwUi.h"
#include "src/radio/FmDxUi.h"
#include "src/radio/BandOpeningService.h"
#include "src/weather/WeatherUi.h"
#include "src/moon/MoonUi.h"
#include "FreqKeypad.h" // <--- Eingebundenes Keypad-Modul
#include "SpectrumScanner.h"
#include "AllBandSpectrum.h"
#include "Phys1csGraphics.h"
#include "RfMonitor.h"
#include "MorseRemote.h"

// Quick Menu state is kept separate from the radio command state so the
// selected radio layout remains visible behind the centered overlay.
static bool quickMenuActive = false;
static uint8_t quickMenuSelection = 0;
static const char *quickMenuLabels[] = {"Decoder", "Volume", "Band", "Modulation", "Keypad", "Settings", "WEFAX"};
static constexpr uint8_t QUICK_MENU_ITEMS = sizeof(quickMenuLabels) / sizeof(quickMenuLabels[0]);

void quickMenuOpen() { quickMenuActive = true; quickMenuSelection = 0; }
bool quickMenuIsActive() { return quickMenuActive; }
void quickMenuRotate(int16_t steps)
{
  while(steps > 0) { quickMenuSelection = (quickMenuSelection + 1) % QUICK_MENU_ITEMS; --steps; }
  while(steps < 0) { quickMenuSelection = (quickMenuSelection + QUICK_MENU_ITEMS - 1) % QUICK_MENU_ITEMS; ++steps; }
}
void quickMenuClose() { quickMenuActive = false; }
void quickMenuSelect()
{
  quickMenuActive = false;
  switch(quickMenuSelection)
  {
    case 0: currentCmd = CMD_DECODER_MENU; break;
    case 1: currentCmd = CMD_VOLUME; break;
    case 2: currentCmd = CMD_BAND; break;
    case 3: currentCmd = CMD_MODE; break;
    case 4: currentCmd = CMD_FREQ_KEYPAD; freqKeypadReset(); break;
    case 5: currentCmd = CMD_SETTINGS; break;
    case 6: if(wefaxUiOpen()) currentCmd = CMD_WEFAX_DECODER; break;
  }
}

static void drawQuickMenuOverlay()
{
  if(!quickMenuActive) return;
  const int panelW = 224, panelH = 162;
  const int x = (spr.width() - panelW) / 2;
  const int y = (spr.height() - panelH) / 2;
  // Use the active theme palette so the overlay works with every UI theme.
  spr.fillRoundRect(x, y, panelW, panelH, 10, TH.menu_bg);
  spr.drawRoundRect(x, y, panelW, panelH, 10, TH.menu_border);
  spr.setTextDatum(MC_DATUM);
  spr.setFont(&lgfx::fonts::Font0);
  spr.setTextColor(TH.menu_hdr, TH.menu_bg);
  spr.drawString("QUICK MENU", x + panelW / 2, y + 13);
  for(uint8_t i = 0; i < QUICK_MENU_ITEMS; ++i)
  {
    const int rowY = y + 27 + i * 17;
    if(i == quickMenuSelection)
    {
      spr.fillRoundRect(x + 8, rowY, panelW - 16, 19, 4, TH.menu_hl_bg);
      spr.setTextColor(TH.menu_hl_text, TH.menu_hl_bg);
    }
    else spr.setTextColor(TH.menu_item, TH.menu_bg);
    spr.drawString(quickMenuLabels[i], x + panelW / 2, rowY + 9);
  }
  spr.setTextColor(TH.text_muted, TH.menu_bg);
  spr.drawString("Rotate: select   Press: open", x + panelW / 2, y + panelH - 8);
}
#include <WiFi.h>

// Layout-Prototypen
void drawLayoutSmeter();
void drawLayoutNewUI();
void drawLayoutDecoder();
void drawLayoutDefault();
void drawLayoutClean();
void drawLayoutTEF6686();
void drawLayoutTinyRadio();
void drawLayoutHJB();
void drawLayoutDABStyle();
void drawLayoutMultiSpectrum();
void drawLayoutPhys1cs();

uint32_t lastTuneTime = 0;

//
// Draw preferences write indicator
//
void drawSaveIndicator(int x, int y)
{
  if(prefsAreWritten() || switchThemeEditor())
  {
    spr.fillRect(x+3, y+2, 3, 5, TH.save_icon);
    spr.fillTriangle(x+1, y+7, x+7, y+7, x+4, y+10, TH.save_icon);
    spr.drawLine(x, y+12, x, y+13, TH.save_icon);
    spr.drawLine(x, y+13, x+8, y+13, TH.save_icon);
    spr.drawLine(x+8, y+13, x+8, y+12, TH.save_icon);
  }
}

//
// Draw Bluetooth indicator
//
void drawBleIndicator(int x, int y)
{
  int8_t status = getBleStatus();

  if(status || switchThemeEditor())
  {
    uint16_t color = (status>0) ? TH.rf_icon_conn : TH.rf_icon;

    if(switchThemeEditor())
      color = millis()&0x2000? TH.rf_icon_conn : TH.rf_icon;

    spr.drawLine(x+3, y+1, x+3, y+13, color);
    spr.drawLine(x+3, y+1, x+6, y+4, color);
    spr.drawLine(x+6, y+4, x, y+10, color);
    spr.drawLine(x, y+4, x+6, y+10, color);
    spr.drawLine(x+6, y+10, x+3, y+13, color);
  }
}

//
// Draw WiFi indicator
//
void drawWiFiIndicator(int x, int y)
{
  int8_t status = getWiFiStatus();

  if(status || switchThemeEditor())
  {
    uint16_t color = (status>0) ? TH.rf_icon_conn : TH.rf_icon;

    if(switchThemeEditor())
      color = millis()&0x2000? TH.rf_icon_conn : TH.rf_icon;

    spr.fillArc(x, 15+y, 14, 13, 240, 300, color);
    spr.fillArc(x, 15+y, 9, 8, 240, 300, color);
    spr.fillArc(x, 15+y, 4, 3, 240, 300, color);
  }
}

//
// Draw operation status
//
bool drawStatus(int x, int y)
{
  if(statusLines[0][0] || statusLines[1][0])
  {
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor(0x07E0);
    spr.drawString(statusLines[0], x, y, FONT_SMALL);
    spr.drawString(statusLines[1], x, y+17, FONT_SMALL);
    return(true);
  }

  return(false);
}

// Fit overlay text to the available pixel width without splitting a UTF-8
// continuation sequence. Long SSIDs/IP status messages stay inside the popup.
static void fitOverlayText(const char *source, char *target, size_t capacity, int maxWidth)
{
  if(!capacity) return;
  strlcpy(target, source ? source : "", capacity);
  if(spr.textWidth(target, FONT_SMALL) <= maxWidth) return;

  size_t length = strlen(target);
  while(length > 3 && spr.textWidth(target, FONT_SMALL) > maxWidth - 20)
  {
    --length;
    while(length > 0 && (static_cast<uint8_t>(target[length]) & 0xC0) == 0x80)
      --length;
    target[length] = '\0';
  }
  strlcat(target, "...", capacity);
}

// Compact, non-destructive status popup over the active screen.
static void drawStatusOverlay()
{
  if(!statusLines[0][0] && !statusLines[1][0]) return;

  char line1[96], line2[96];
  const bool twoLines = statusLines[0][0] && statusLines[1][0];
  fitOverlayText(statusLines[0], line1, sizeof(line1), 272);
  fitOverlayText(statusLines[1], line2, sizeof(line2), 272);

  int textWidth = spr.textWidth(line1, FONT_SMALL);
  if(twoLines)
  {
    const int secondWidth = spr.textWidth(line2, FONT_SMALL);
    if(secondWidth > textWidth) textWidth = secondWidth;
  }

  int w = textWidth + 28;
  if(w < 168) w = 168;
  if(w > 300) w = 300;
  const int h = twoLines ? 56 : 40;
  const int x = (DISPLAY_WIDTH - w) / 2;
  const int y = (DISPLAY_HEIGHT - h) / 2;

  spr.fillSmoothRoundRect(x, y, w, h, 6, 0x0841);
  spr.drawRoundRect(x, y, w, h, 6, 0x07FF);
  spr.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 5, 0x001F);

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0xFFFF);
  if(twoLines)
  {
    spr.drawString(line1, DISPLAY_WIDTH / 2, y + 9, FONT_SMALL);
    spr.drawString(line2, DISPLAY_WIDTH / 2, y + 30, FONT_SMALL);
  }
  else
  {
    const char *line = line1[0] ? line1 : line2;
    spr.drawString(line, DISPLAY_WIDTH / 2, y + 10, FONT_SMALL);
  }
}

// Read-only WLAN information panel, drawn over the active radio layout.
static void drawWiFiInfoOverlay()
{
  const wifi_mode_t mode = WiFi.getMode();
  const bool apActive = mode == WIFI_AP || mode == WIFI_AP_STA;
  const bool staEnabled = mode == WIFI_STA || mode == WIFI_AP_STA;
  const bool staConnected = staEnabled && WiFi.status() == WL_CONNECTED;
  const bool wifiActive = mode != WIFI_MODE_NULL;

  const char *modeText = "OFF";
  if(mode == WIFI_AP) modeText = "ACCESS POINT";
  else if(mode == WIFI_STA) modeText = "CLIENT";
  else if(mode == WIFI_AP_STA) modeText = "AP + CLIENT";

  const char *statusText = "DISABLED";
  if(staConnected) statusText = apActive ? "CONNECTED / AP ACTIVE" : "CONNECTED";
  else if(apActive) statusText = "ACCESS POINT READY";
  else if(staEnabled) statusText = "NOT CONNECTED";

  String ssid = staConnected ? WiFi.SSID() :
                apActive ? String(RECEIVER_NAME) : String("-");
  String ip = staConnected ? WiFi.localIP().toString() :
              apActive ? WiFi.softAPIP().toString() : String("-");

  char lines[6][96];
  snprintf(lines[0], sizeof(lines[0]), "MODE: %s", modeText);
  snprintf(lines[1], sizeof(lines[1]), "STATUS: %s", statusText);
  snprintf(lines[2], sizeof(lines[2]), "SSID: %s", ssid.c_str());
  snprintf(lines[3], sizeof(lines[3]), "IP: %s", ip.c_str());

  if(apActive)
    snprintf(lines[4], sizeof(lines[4]), "AP: %s  CLIENTS: %u",
      WiFi.softAPIP().toString().c_str(),
      static_cast<unsigned>(WiFi.softAPgetStationNum()));
  else if(staConnected)
    snprintf(lines[4], sizeof(lines[4]), "SIGNAL: %d dBm", static_cast<int>(WiFi.RSSI()));
  else
    snprintf(lines[4], sizeof(lines[4]), "LINK: -");

  snprintf(lines[5], sizeof(lines[5]), "HOST: %s", wifiActive ? "atsmini.local" : "-");

  const int x = 18, y = 15, w = 284, h = 136;
  spr.fillSmoothRoundRect(x, y, w, h, 7, 0x0841);
  spr.drawRoundRect(x, y, w, h, 7, 0x07FF);
  spr.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 6, 0x001F);

  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0x07FF);
  spr.drawString("WLAN INFORMATION", x + 12, y + 7, FONT_SMALL);
  spr.drawFastHLine(x + 10, y + 27, w - 20, 0x001F);

  spr.setTextColor(0xFFFF);
  for(uint8_t i = 0; i < 6; ++i)
  {
    char fitted[96];
    fitOverlayText(lines[i], fitted, sizeof(fitted), w - 26);
    spr.drawString(fitted, x + 13, y + 32 + i * 16, FONT_SMALL);
  }

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0x07FF);
  spr.drawString("CLICK: BACK", DISPLAY_WIDTH / 2, 155, FONT_DEFAULT);
}

//
// Draw zoomed menu item
//
void drawZoomedMenu(const char *text, bool force)
{
  if (!zoomMenu && !force) return;

  spr.fillSmoothRoundRect(RDS_OFFSET_X - 72 + 1, RDS_OFFSET_Y - 3 + 1, 152, 26, 4, TH.menu_bg);
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(TH.menu_item);
  spr.drawString(text, RDS_OFFSET_X + 5, RDS_OFFSET_Y, FONT_LARGE);
  spr.drawRoundRect(RDS_OFFSET_X - 72, RDS_OFFSET_Y - 3, 154, 28, 4, TH.menu_border);
}

// Compact SCAN progress overlay, styled like the volume popup without
// replacing the radio screen underneath it.
void drawScanningPopup()
{
  if(sleepOn()) return;

  const uint16_t bg = 0x0000, panel = 0x0821, blue = 0x001F, cyan = 0x07FF;
  const int w = 208, h = 64;
  const int x = (DISPLAY_WIDTH - w) / 2;
  const int y = (DISPLAY_HEIGHT - h) / 2;

  spr.fillSmoothRoundRect(x, y, w, h, 7, bg);
  spr.drawRoundRect(x, y, w, h, 7, cyan);
  spr.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 6, blue);
  spr.fillRect(x + 9, y + 8, 3, 14, cyan);

  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(cyan);
  spr.drawString("SCAN", x + 19, y + 7, FONT_SMALL);
  spr.drawFastHLine(x + 9, y + 25, w - 18, blue);

  spr.fillRoundRect(x + 10, y + 31, w - 20, 24, 5, panel);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0xFFFF, panel);
  spr.drawString("SCANNING...", DISPLAY_WIDTH / 2, y + 35, FONT_DEFAULT);
  spr.setTextColor(cyan, panel);
  spr.drawString("PLEASE WAIT", DISPLAY_WIDTH / 2, y + 48, FONT_SMALL);
  spr.pushSprite(0, 0);
}

//
// Show overlay message in large letters
//
void drawMessage(const char *msg)
{
  if(sleepOn()) return;

  drawZoomedMenu(msg, true);
  spr.pushSprite(0, 0);
}

//
// Draw band and mode indicators (Farbe auf Weiß 0xFFFF angepasst)
//
void drawBandAndMode(const char *band, const char *mode, int x, int y)
{
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0xFFFF);
  uint16_t band_width = spr.drawString(band, x, y);

  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(0xFFFF);
  spr.drawString(mode, x + band_width / 2 + 10, y);
}

//
// Draw radio text
//
void drawRadioText(int y, int ymax)
{
  const char *rt = getRadioText();
  
  spr.setTextColor(0x07E0);
  spr.setTextSize(1.0);

  if (rt && *rt) 
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(rt, 160, y, 4);
  } 
  else 
  {
    spr.setTextDatum(TL_DATUM);

    char sigBuf[32];
    snprintf(sigBuf, sizeof(sigBuf), "S:%d | SNR:%d dB", rx.getCurrentRSSI(), rx.getCurrentSNR());
    spr.drawString(sigBuf, 90, y - 6, 4);
  }
}

//
// Draw frequency
//
void drawFrequency(uint32_t freq, int x, int y, int ux, int uy, uint8_t hl)
{
  static uint32_t lastFreq = 0;

  if (freq != lastFreq) {
    lastFreq = freq;
    lastTuneTime = millis();
  }

  uint16_t unitColor = ((millis() - lastTuneTime) < 800) ? 0xFFE0 : 0x07E0;

  struct Line { int x, y, w; };

  const Line hlDigitsFM[] =
  {
    { x - 30 - 32 * 0 -  0, y + 28, 27 },
    { x - 30 - 32 * 0 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 1 -  0, y + 28, 27 },
    { x - 30 - 32 * 1 - 22, y + 28, 27 + 22 },
    { x - 30 - 32 * 2 - 12, y + 28, 27 },
    { x - 30 - 32 * 2 - 28, y + 28, 27 + 16 },
    { x - 30 - 32 * 3 - 12, y + 28, 27 },
    { x - 30 - 32 * 3 - 28, y + 28, 27 + 16 },
    { x - 30 - 32 * 4 +  4, y + 28, 11 },
  };

  const Line hlDigitsAMSSB[] =
  {
    { x + 12 + 14 * 2 -  0, y + 28, 12 },
    { x + 12 + 14 * 2 -  7, y + 28, 12 + 7 },
    { x + 12 + 14 * 1 -  0, y + 28, 12 },
    { x + 12 + 14 * 1 -  7, y + 28, 12 + 7 },
    { x + 12 + 14 * 0 -  0, y + 28, 12 },
    { x + 12 + 14 * 0 - 11, y + 28, 12 + 11 },
    { x - 30 - 32 * 0 -  0, y + 28, 27 },
    { x - 30 - 32 * 0 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 1 -  0, y + 28, 27 },
    { x - 30 - 32 * 1 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 2 -  0, y + 28, 27 },
    { x - 30 - 32 * 2 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 3 -  0, y + 28, 27 },
    { x - 30 - 32 * 3 - 16, y + 28, 27 + 16 },
    { x - 30 - 32 * 4 -  0, y + 28, 27 },
  };

  bool selectOn = hl & 0x80;
  const struct Line *li;
  hl &= 0x7F;

  spr.setTextDatum(MR_DATUM);
  spr.setTextColor(TH.freq_text);

  if(currentMode==FM)
  {
    li = hl<ITEM_COUNT(hlDigitsFM)? &hlDigitsFM[hl] : 0;
    spr.drawFloat(freq/100.00, 2, x, y, FONT_DIGITS);
    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(unitColor);
    spr.drawString("MHz", ux, uy + 10, &lgfx::fonts::FreeSansBold9pt7b);
  }
  else
  {
    li = hl<ITEM_COUNT(hlDigitsAMSSB)? &hlDigitsAMSSB[hl] : 0;

    if(isSSB())
    {
      char text[32];
      freq = freq * 1000 + currentBFO;
      sprintf(text, "%3.3lu", freq / 1000);
      spr.drawString(text, x, y, FONT_DIGITS);
      spr.setTextDatum(ML_DATUM);
      sprintf(text, ".%3.3lu", freq % 1000);
      spr.drawString(text, 4+x, 17+y, FONT_LARGE);
    }
    
else
{
  // AM: Ganzzahl ohne künstliche Nachkommastellen
  spr.drawNumber(freq, x, y, FONT_DIGITS);
}

    spr.setTextColor(unitColor);
    spr.setTextDatum(ML_DATUM);
    spr.drawString("kHz", ux, uy + 10, &lgfx::fonts::FreeSansBold9pt7b);
  }

  if(li)
  {
    if(selectOn)
    {
      spr.fillRoundRect(li->x + 1, li->y - 1, li->w - 2, 3, 1, TH.freq_hl_sel);
      spr.fillTriangle(li->x, li->y, li->x + 2, li->y - 2, li->x + 2, li->y - 2, TH.freq_hl_sel);
      spr.fillTriangle(li->x + li->w - 1, li->y, li->x + li->w - 3, li->y - 2, li->x + li->w - 3, li->y + 2, TH.freq_hl_sel);
    }
    else
    {
      spr.fillRoundRect(li->x, li->y - 1, li->w, 3, 1, TH.freq_hl);
    }
  }
}

//
// Draw tuner scale Roehrenradiostyle
//
void drawScale(uint32_t freq)
{
  spr.fillCircle(160, 140, 5, 0xF800);
  spr.drawFastVLine(160, 145, 24, 0xF800);
  spr.drawFastVLine(161, 145, 24, 0xF800);
  spr.drawFastHLine(0, 148, 320, TH.scale_line);
  spr.drawFastHLine(0, 169, 320, TH.scale_line);

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TH.scale_text);

  int16_t slack = 3;
  int16_t offset = ((freq % 10) / 10.0 + slack) * 8;
  freq = freq / 10 - 20 - slack;

  const Band *band = getCurrentBand();
  uint32_t minFreq = band->minimumFreq / 10;
  uint32_t maxFreq = band->maximumFreq / 10;

  for(int i=0 ; i<(slack + 41 + slack) ; i++, freq++)
  {
    int16_t x = i * 8 - offset;
    if(freq >= minFreq && freq <= maxFreq)
    {
      uint16_t lineColor = (i==20) && (!offset || (!(freq%5) && offset==1))?
        0xF800 : TH.scale_line;

      if((freq % 10) == 0)
      {
        spr.drawFastVLine(x, 149, 20, lineColor);
        spr.drawFastVLine(x + 1, 149, 20, lineColor);

        if(currentMode == FM)
          spr.drawFloat(freq / 10.0, 1, x, 140, FONT_SMALL);
        else if(freq >= 100)
          spr.drawFloat(freq / 100.0, 3, x, 140, FONT_SMALL);
        else
          spr.drawNumber(freq * 10, x, 140, FONT_SMALL);
      }
      else if((freq % 5) == 0 && (freq % 10) != 0)
      {
        spr.drawFastVLine(x, 157, 12, lineColor);
      }
      else
      {
        spr.drawFastVLine(x, 162, 7, lineColor);
      }
    }
  }
}

//
// Standard S-Meter
//
void drawSMeter(int strength, int x, int y)
{
  static int peakBar = 0;
  static uint32_t lastPeakTime = 0;
  static uint32_t lastDecayTime = 0;

  uint32_t now = millis();

  if (strength >= peakBar) {
    peakBar = strength;
    lastPeakTime = now;
    lastDecayTime = now;
  } 
  else if (now - lastPeakTime > 1200) {
    if (now - lastDecayTime > 150) {
      if (peakBar > 0) peakBar--;
      lastDecayTime = now;
    }
  }

  spr.drawTriangle(x + 1, y + 1, x + 11, y + 1, x + 6, y + 6, 0xFCA0);
  spr.drawLine(x + 6, y + 1, x + 6, y + 14, 0xFCA0);

  for(int i = 0; i < 17; i++)
  {
    int barX = 15 + x + (i * 4);

    if (i == peakBar && peakBar > 0)
    {
      spr.fillRect(barX, 2 + y, 2, 12, 0xF800);
    }
    else if (i < 10 && i < strength)
    {
      spr.fillRect(barX, 2 + y, 2, 12, 0xFCA0);
    }
    else if (i < strength)
    {
      spr.fillRect(barX, 2 + y, 2, 12, TH.smeter_bar_plus);
    }
    else
    {
      spr.fillRect(barX, 2 + y, 2, 12, TH.smeter_bar_empty);
    }
  }
}

//
// Kompaktes S-Meter im H.J. Berndt Design
//
void drawCompactSMeter(int strength, int x, int y)
{
  int smeterX = x;
  int smeterY = y;

  spr.drawRoundRect(smeterX, smeterY, 96, 22, 2, 0xFFFF);
  
  spr.fillTriangle(smeterX + 6, smeterY + 11, smeterX + 12, smeterY + 6, smeterX + 12, smeterY + 16, 0xFFFF);
  spr.fillTriangle(smeterX + 90, smeterY + 11, smeterX + 84, smeterY + 6, smeterX + 84, smeterY + 16, 0xFFFF);

  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(0xFFFF);
  char sigText[16];
  sprintf(sigText, "SIG %02d/%02d", rx.getCurrentRSSI(), rx.getCurrentSNR());
  spr.drawString(sigText, smeterX + 48, smeterY + 3, FONT_SMALL);

  int bars = map(strength, 0, 60, 0, 10);
  bars = constrain(bars, 0, 10);
  for (int i = 0; i < 10; i++) {
    uint16_t color = (i < bars) ? 0x07E0 : TH.smeter_bar_empty;
    spr.fillRect(smeterX + 16 + (i * 6), smeterY + 14, 4, 6, color);
  }
}

//
// Draw stereo indicator
//
void drawStereoIndicator(int x, int y, bool stereo)
{
  if(stereo)
  {
    spr.fillRect(15 + x, 7 + y, 4 * 17 - 2, 2, TH.bg);
  }
}

//
// Draw RDS station name
//
void drawStationName(const char *name, int x, int y)
{
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(TH.rds_text);
  spr.drawString(name, x, y, FONT_LARGE);
}

//
// Draw long (EIBI) station name
//
void drawLongStationName(const char *name, int x, int y)
{
  int width = spr.textWidth(name, FONT_SMALL);
  spr.setTextColor(TH.rds_text);

  if((x + width) >= 320)
  {
    spr.setTextDatum(TL_DATUM);
    spr.drawString(name, x, y, FONT_SMALL);
  }
  else if(width <= 60)
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(name, x + (320 - x) / 3, y, FONT_SMALL);
  }
  else
  {
    spr.setTextDatum(TC_DATUM);
    spr.drawString(name, x + (320 - x + width) / 4, y, FONT_SMALL);
  }
}

//
// Draw scan graphs
//
void drawScanGraphs(uint32_t freq)
{
  int16_t offset = (freq % 10) / 10.0 * 8;
  freq = freq / 10 - 20;

  const Band *band = getCurrentBand();
  uint32_t minFreq = band->minimumFreq / 10;
  uint32_t maxFreq = band->maximumFreq / 10;

  for(int i=0 ; i<41 ; i++, freq++)
  {
    int16_t x = i * 8 - offset;

    if(freq >= minFreq && freq <= maxFreq)
    {
      if((freq % 5) == 0) {
        for(int y=0; y<42; y+=2) {
          spr.drawPixel(x, 169-y, TH.scan_grid);
        }
      }

      if((freq+1) <= maxFreq) {
        for(int xd=x; xd<(x+8); xd+=2) {
          spr.drawPixel(xd, 169-40, TH.scan_grid);
          spr.drawPixel(xd, 169-30, TH.scan_grid);
          spr.drawPixel(xd, 169-20, TH.scan_grid);
          spr.drawPixel(xd, 169-10, TH.scan_grid);
          spr.drawPixel(xd, 169-0, TH.scan_grid);
        }
        int snr1 = 40 * scanGetSNR(freq * 10);
        int snr2 = 40 * scanGetSNR((freq+1) * 10);
        spr.drawLine(x, 169-snr1, x+8, 169-snr2, TH.scan_snr);
        int rssi1 = 40 * scanGetRSSI(freq * 10);
        int rssi2 = 40 * scanGetRSSI((freq+1) * 10);
        spr.drawLine(x, 169-rssi1, x+8, 169-rssi2, TH.scan_rssi);
      }
    }
  }
  spr.fillTriangle(156, 125, 160, 130, 164, 125, TH.scale_pointer);
  spr.drawLine(160, 130, 160, 169, TH.scale_pointer);
}

static void drawDualRxScreen()
{
  const uint16_t panelBg = 0x0861, frameBlue = 0x001F, brightBlue = 0x07FF;
  // Dual RX alternates between A and B, so retain each slot's last measured RSSI.
  static int slotStrength[2] = {0, 0};
  if (dualRxSetupStage == 4 && dualRxDisplaySlot < 2)
    slotStrength[dualRxDisplaySlot] = rx.getCurrentRSSI();

  spr.fillSprite(0x0000);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(brightBlue);
  // TEF6686 layout uses FreeSans Bold for status text and the MHz/kHz label.
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.drawString("DUAL RX", 160, 12);
  spr.drawFastHLine(12, 27, 296, frameBlue);
  if(dualRxSetupStage < 3)
  {
    spr.setFont(FONT_SMALL);
    spr.setTextColor(0xFFFF);
    spr.drawString(dualRxSetupStage == 1 ? "SET FREQUENCY AND MODE A" : "SET FREQUENCY AND MODE B", 160, 58);
    spr.setTextColor(0xBDF7);
    if(dualRxSetupStage == 1)
    {
      spr.drawString("Press encoder to open frequency keypad", 160, 86);
      spr.drawString("Choose frequency, mode and press OK", 160, 106);
    }
    else
    {
      char savedA[40];
      const VfoState &a = dualRxVfos[0];
      const bool aIsFm = a.band < getTotalBands() && bands[a.band].bandType == FM_BAND_TYPE;
      if(aIsFm) snprintf(savedA, sizeof(savedA), "A: %.2f MHz  %s", a.freq / 100.0f, bandModeDesc[a.mode]);
      else snprintf(savedA, sizeof(savedA), "A: %u kHz  %s", a.freq, bandModeDesc[a.mode]);
      spr.setTextColor(0x07E0);
      spr.drawString(savedA, 160, 84);
      spr.setTextColor(0xBDF7);
      spr.drawString("Press encoder to enter frequency B", 160, 108);
    }
    spr.setTextColor(brightBlue);
    spr.drawString(dualRxSetupStage == 1 ? "STEP 1 OF 2" : "STEP 2 OF 2", 160, 139);
    return;
  }
  for(uint8_t i=0; i<2; ++i)
  {
    int y = i == 0 ? 32 : 99;
    const VfoState &v = dualRxVfos[i];
    spr.fillRect(10, y, 300, 56, panelBg);
    spr.drawRect(10, y, 300, 56, frameBlue);
    spr.drawRect(11, y+1, 298, 54, brightBlue);
    spr.setFont(FONT_SMALL);
    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(0xBDF7);
    // Move the complete A/B + RX/WAIT labels slightly down so they clear the top frame.
    spr.drawString(i == 0 ? "A" : "B", 19, y+12);
    spr.setTextColor((dualRxSetupStage == 4 && i == dualRxDisplaySlot) ? 0x07E0 : 0x7BEF);
    spr.drawString((dualRxSetupStage == 4 && i == dualRxDisplaySlot) ? "RX" : "WAIT", 36, y+12);
    char freqText[24];
    bool isFm = v.band < getTotalBands() && bands[v.band].bandType == FM_BAND_TYPE;
    if(isFm) snprintf(freqText, sizeof(freqText), "%.2f", v.freq / 100.0f);
    else snprintf(freqText, sizeof(freqText), "%u", v.freq);
    // Keep the exact 7-segment FONT_DIGITS used by Layout-Default.
    // MR_DATUM is vertically centered, so y+28 centers the 48px digits in the 56px frame.
    spr.setFont(FONT_DIGITS);
    spr.setTextDatum(MR_DATUM);
    spr.setTextColor(0xFFFF);
    spr.drawString(freqText, 258, y+28);
    spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(0x07E0);
    spr.drawString(isFm ? "MHz" : "kHz", 265, y+27);
    spr.setFont(FONT_SMALL);
    spr.setTextColor(0xBDF7);
    spr.drawString(v.mode < getTotalModes() ? bandModeDesc[v.mode] : "?", 265, y+41);

    // Compact per-slot S-meter at lower left. Values are retained between A/B scans.
    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(0xBDF7);
    spr.drawString("S", 19, y+25);
    int bars = constrain(map(slotStrength[i], 0, 60, 0, 10), 0, 10);
    for (int bar = 0; bar < 10; ++bar) {
      uint16_t barColor = bar < bars ? (bar < 7 ? 0x07E0 : 0xFFE0) : 0x4208;
      spr.fillRect(31 + bar * 5, y+40, 3, 9, barColor);
    }
  }
  // Keep the encoder instruction visible within the 170px display height.
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0x07E0);
  spr.drawString(dualRxSetupStage == 4 ? "Click Encoder to Stop Dual RX" : "Click Encoder to Start", 160, 165);
}

static void drawBandOpeningScreen(const BandOpeningService::Snapshot* snapshot, uint8_t page) {
  constexpr uint16_t BLUE=0x001F, CYAN=0x07FF, GREEN=0x07E0;
  constexpr uint16_t YELLOW=0xFFE0, RED=0xF800, GREY=0x8410, WHITE=0xFFFF, DARK=0x0000;
  spr.fillScreen(DARK);
  spr.drawRoundRect(3,3,spr.width()-6,spr.height()-6,7,BLUE);
  spr.setTextDatum(TL_DATUM);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextColor(CYAN,DARK);
  spr.drawString("HF BANDMONITOR",10,7);
  // Keep the title clear; the page counter is placed in the bottom status row.
  spr.drawFastHLine(9,27,spr.width()-18,BLUE);

  // Show a dedicated connection/data wait screen instead of 29 misleading grey rows.
  if (!snapshot || !snapshot->valid) {
    spr.setTextDatum(MC_DATUM);
    spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    if (!snapshot || snapshot->waitingForWifi) {
      spr.setTextColor(YELLOW,DARK);
      spr.drawCenterString("WARTE AUF WLAN",spr.width()/2,67);
      spr.setFont(&lgfx::fonts::Font2); spr.setTextColor(WHITE,DARK);
      spr.drawCenterString("Verbinde mit gespeichertem Netzwerk",spr.width()/2,94);
      spr.drawCenterString("Die Abfrage startet automatisch",spr.width()/2,114);
    } else if (snapshot->fetching) {
      spr.setTextColor(GREEN,DARK);
      spr.drawCenterString("WLAN VERBUNDEN",spr.width()/2,67);
      spr.setFont(&lgfx::fonts::Font2); spr.setTextColor(WHITE,DARK);
      spr.drawCenterString("Lade HF-Banddaten ...",spr.width()/2,96);
    } else if (snapshot->fetchFailed) {
      spr.setTextColor(RED,DARK);
      spr.drawCenterString("HF-DATEN NICHT ERHALTEN",spr.width()/2,67);
      spr.setFont(&lgfx::fonts::Font2); spr.setTextColor(WHITE,DARK);
      spr.drawCenterString("Neuer Versuch in 5 Minuten",spr.width()/2,96);
    } else {
      spr.setTextColor(YELLOW,DARK);
      spr.drawCenterString("WLAN VERBUNDEN",spr.width()/2,67);
      spr.setFont(&lgfx::fonts::Font2); spr.setTextColor(WHITE,DARK);
      spr.drawCenterString("Bereite HF-Abfrage vor ...",spr.width()/2,96);
    }
    spr.drawFastHLine(9,145,spr.width()-18,BLUE);
    spr.setFont(&lgfx::fonts::Font0); spr.setTextColor(GREY,DARK);
    spr.drawCenterString("Bitte warten",spr.width()/2,153);
    char waitingPageText[16]; snprintf(waitingPageText,sizeof(waitingPageText),"%u/%u",static_cast<unsigned>(page+1),static_cast<unsigned>(BandOpeningService::kPageCount));
    spr.setTextDatum(TR_DATUM); spr.setTextColor(WHITE,DARK);
    spr.drawRightString(waitingPageText,spr.width()-10,153);
    return;
  }

  const uint8_t first=static_cast<uint8_t>(page*BandOpeningService::kBandsPerPage);
  for(uint8_t slot=0;slot<BandOpeningService::kBandsPerPage;++slot) {
    const uint8_t index=static_cast<uint8_t>(first+slot);
    if(index>=BandOpeningService::kBandCount) break;
    const auto& band=BandOpeningService::band(index);
    const int y=39+slot*53;
    const auto row=snapshot->rows[index];
    auto overall=row.day;
    if(overall==BandOpeningService::Status::Unknown) overall=row.night;
    else if(row.night!=BandOpeningService::Status::Unknown && static_cast<uint8_t>(row.night)<static_cast<uint8_t>(overall)) overall=row.night;
    uint16_t dot=GREY;
    if(overall==BandOpeningService::Status::Poor) dot=RED;
    else if(overall==BandOpeningService::Status::Fair) dot=YELLOW;
    else if(overall==BandOpeningService::Status::Good) dot=GREEN;
    spr.fillCircle(24,y+17,13,dot); spr.drawCircle(24,y+17,14,WHITE);
    spr.setTextDatum(TL_DATUM); spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    spr.setTextColor(WHITE,DARK); spr.drawString(band.name,49,y+1);
    spr.setFont(&lgfx::fonts::Font2); spr.setTextColor(CYAN,DARK);
    char range[40];
    if(band.minimumKHz>=1000)
      snprintf(range,sizeof(range),"%.3f - %.3f MHz",band.minimumKHz/1000.0f,band.maximumKHz/1000.0f);
    else snprintf(range,sizeof(range),"%lu - %lu kHz",static_cast<unsigned long>(band.minimumKHz),static_cast<unsigned long>(band.maximumKHz));
    spr.drawString(range,49,y+23);
    spr.setTextDatum(TR_DATUM); spr.setTextColor(GREY,DARK);
    spr.drawString(band.type,spr.width()-10,y+23);
    spr.drawFastHLine(49,y+48,spr.width()-61,0x2104);
  }
  spr.drawFastHLine(9,145,spr.width()-18,BLUE);
  spr.setTextDatum(TL_DATUM); spr.setFont(&lgfx::fonts::Font0); spr.setTextColor(GREY,DARK);
  int year=0,month=0,day=0,hour=0,minute=0;
  char stamp[32] = "Zeitstempel unbekannt";
  if(sscanf(snapshot->sourceUpdated,"%4d-%2d-%2dT%2d:%2d",&year,&month,&day,&hour,&minute)==5)
    snprintf(stamp,sizeof(stamp),"Stand: %02d.%02d.%04d %02d:%02d UTC",day,month,year,hour,minute);
  spr.drawString(stamp,10,150);
  char pageText[16]; snprintf(pageText,sizeof(pageText),"%u/%u",static_cast<unsigned>(page+1),static_cast<unsigned>(BandOpeningService::kPageCount));
  spr.setTextDatum(TR_DATUM); spr.setFont(&lgfx::fonts::Font0); spr.setTextColor(WHITE,DARK);
  if(snapshot->stale) spr.drawString("STALE",spr.width()-65,150);
  spr.drawRightString(pageText,spr.width()-10,150);
}


//
// Draw screen according to given command
//
void drawScreen()
{
  if(sleepOn()) return;

  // Full-screen TEF6686-style menu replaces the compact sidebar menu.
  if(currentCmd == CMD_MENU || currentCmd == CMD_SETTINGS || currentCmd == CMD_SPECTRUM_MENU || currentCmd == CMD_DECODER_MENU || currentCmd == CMD_PROGRAMMES || currentCmd == CMD_RF_MONITOR_MENU)
  {
    drawFullScreenMenu(currentCmd);
    drawStatusOverlay();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_RF_MONITOR)
  {
    rfMonitorDraw();
    return;
  }

  if(currentCmd == CMD_MORSE_REMOTE)
  {
    morseRemoteDraw();
    return;
  }

  if(currentCmd == CMD_VOLUME)
  {
    drawVolumePopup();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_BRT)
  {
    drawBrightnessPopup();
    spr.pushSprite(0, 0);
    return;
  }

  // Radio controls share one full-screen value/slider popup.
  if((currentCmd >= CMD_BAND && currentCmd <= CMD_SQUELCH && currentCmd != CMD_SCAN && currentCmd != CMD_SEEK) || currentCmd == CMD_BFO)
  {
    drawRadioMenuPopup(currentCmd);
    spr.pushSprite(0, 0);
    return;
  }

  // All settings submenus use the same full-screen popup renderer instead of
  // falling back to the legacy compact sidebar widgets.
  if(currentCmd > CMD_SETTINGS && currentCmd < CMD_ABOUT)
  {
    drawSettingsPopup(currentCmd);
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_FTX_DECODER)
  {
    drawFtxDecoderPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_AMBERWAVE_FTX)
  {
    drawAmberwaveFtxUi();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_RTTY_DECODER)
  {
    drawRttyDecoderPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_WEFAX_DECODER)
  {
    drawWefaxDecoderPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_NAVTEX_DECODER)
  {
    drawNavtexDecoderPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_EIBI_ON_AIR)
  {
    drawEibiOnAirPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_WEATHER)
  {
    drawWeatherPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_MOON_CALENDAR)
  {
    drawMoonCalendarPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_BAND_OPENING)
  {
    const BandOpeningService::Snapshot bandState = bandOpeningService.snapshot();
    drawBandOpeningScreen(&bandState, bandOpeningPage);
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_FM_DX)
  {
    drawFmDxPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_CW_DECODER)
  {
    drawCwDecoderPage();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_DECODER_FREQUENCIES)
  {
    drawDecoderFrequencyMenu();
    spr.pushSprite(0, 0);
    return;
  }

  // Dedicated scanner keypad; independent from radio/Dual RX keypad.
  if(currentCmd == CMD_ALL_SPECTRUM_INPUT)
  {
    drawAllBandSpectrumInput();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_SPECTRUM_INPUT)
  {
    drawSpectrumScannerInput();
    spr.pushSprite(0, 0);
    return;
  }

  // Keypad-Overlay sofort zeichnen und anzeigen, wenn aktiv
  if(currentCmd == CMD_FREQ_KEYPAD)
  {
    drawFreqKeypad();
    spr.pushSprite(0, 0);
    return;
  }

  spr.fillSprite(TH.bg);

  if(currentCmd == CMD_ALL_SPECTRUM)
  {
    drawAllBandSpectrum();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_SPECTRUM)
  {
    drawSpectrumScanner();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd == CMD_DUAL_RX)
  {
    drawDualRxScreen();
    spr.pushSprite(0, 0);
    return;
  }

  if(currentCmd==CMD_ABOUT)
  {
    drawAbout();
    return;
  }

    
  if(uiLayoutIdx == 8)
  {
    if(currentMode == FM) drawLayoutDABStyle();
    else drawLayoutTinyRadio(); // DAB Style is FM-only; TinyRadio is the selected alternative for non-FM bands.
  }
  else switch(uiLayoutIdx)
  {
    case 1:
      drawLayoutSmeter();
      break;
    case 2:
      drawLayoutNewUI();
      break;
    case 3:
      drawLayoutDecoder();
      break;
    case 4:
      drawLayoutClean();
      break;
    case 5:
      drawLayoutTEF6686();
      break;
    case 6:
      drawLayoutTinyRadio();
      break;
    case 7:
      drawLayoutHJB();
      break;
    case 9:
      drawLayoutMultiSpectrum();
      break;
    case 10:
      drawLayoutPhys1cs();
      break;
    default:
      // UI_DEFAULT (index 0) is the original Layout-Default.
      // TEF6686 is selected explicitly at index 5 and remains the fresh-install default.
      drawLayoutDefault();
      break;
  }


  drawStatusOverlay();
  if(currentCmd == CMD_WIFI_INFO) drawWiFiInfoOverlay();
  drawQuickMenuOverlay();
  spr.pushSprite(0, 0);
}
