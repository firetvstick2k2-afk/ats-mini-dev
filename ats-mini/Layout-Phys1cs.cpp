#include "Common.h"
#include "Themes.h"
#include "Menu.h"
#include "Utils.h"
#include "Draw.h"
#include "Phys1csGraphics.h"
#include "Phys1cs.h"

// Original phys1cs.com r0.13 palette, scoped to this layout only.
// Values are copied from the upstream Themes.cpp entry. Do not route these
// through the global theme selector: other ATS Mini layouts remain untouched.
static const ColorTheme PHYS1CS_LAYOUT_THEME = {
  "phys1cs.com",
  0x0062, // bg
  0xEFFF, // text
  0x95F8, // text_muted
  0xFD6A, // text_warn
  0x773D, // smeter_icon
  0x773D, // smeter_bar
  0xEFFF, // smeter_bar_plus
  0x1187, // smeter_bar_empty
  0x773D, // save_icon
  0x773D, // stereo_icon
  0x3BCF, // rf_icon
  0x773D, // rf_icon_conn
  0x95F8, // batt_voltage
  0x95F8, // batt_border
  0x773D, // batt_full
  0xFD6A, // batt_low
  0x0986, // batt_charge
  0x773D, // batt_icon
  0x773D, // band_text
  0x773D, // mode_text
  0x2229, // mode_border
  0x0062, // box_bg
  0x2229, // box_border
  0x95F8, // box_text
  0x0986, // box_off_bg
  0x773D, // box_off_text
  0x0062, // menu_bg
  0x3BCF, // menu_border
  0x773D, // menu_hdr
  0x95F8, // menu_item
  0x0986, // menu_hl_bg
  0xEFFF, // menu_hl_text
  0x773D, // menu_param
  0xEFFF, // freq_text
  0x773D, // funit_text
  0x773D, // freq_hl
  0xFD6A, // freq_hl_sel
  0x95F8, // rds_text
  0x95F8, // scale_text
  0x773D, // scale_pointer
  0x2229, // scale_line
  0x2229, // scan_grid
  0x773D, // scan_snr
  0xEFFF  // scan_rssi
};


// ATS Mini adaptation of the phys1cs r0.13 seven-area radio layout.
// Input handling remains with the existing ATS Mini menu/encoder code.
// Compact footer information using APIs already present in the ATS Mini tree.
// FM prioritizes broadcast metadata; other modes show receiver status.
static void drawPhys1csFooter()
{
  char footer[96] = "";
  const char *station = getStationName();
  const char *program = getProgramInfo();
  const char *radioText = getRadioText();

  if(station && (uint8_t)*station == 0xFF) ++station;
  if(currentMode == FM)
  {
    if(station && *station) strlcat(footer, station, sizeof(footer));
    if(program && *program)
    {
      if(*footer) strlcat(footer, "  |  ", sizeof(footer));
      strlcat(footer, program, sizeof(footer));
    }
    // RadioText is one bounded, NUL-terminated buffer. Preserve embedded
    // line breaks as readable separators; never walk beyond its terminator.
    if(radioText && *radioText)
    {
      if(*footer) strlcat(footer, "  |  ", sizeof(footer));
      for(const char *p = radioText; *p && strlen(footer) < sizeof(footer) - 2; ++p)
      {
        char ch = (*p == '\n' || *p == '\r') ? ' ' : *p;
        char piece[2] = {ch, 0};
        strlcat(footer, piece, sizeof(footer));
      }
    }
  }

  else
  {
    if(station && *station) strlcat(footer, station, sizeof(footer));
    else
    {
      const char *bandLabel = getBandLabelForFrequency(isSSB() ? currentFrequency + currentBFO / 1000 : currentFrequency);
      if(bandLabel) strlcat(footer, bandLabel, sizeof(footer));
    }
  }

  if(!*footer)
  {
    const char *clock = clockGet();
    const Bandwidth *bandwidth = getCurrentBandwidth();
    snprintf(footer, sizeof(footer), "%s%sBW %s   VFO %c",
             clock && *clock ? clock : "",
             clock && *clock ? "   " : "",
             bandwidth && bandwidth->desc ? bandwidth->desc : "--",
             vfoIdx ? 'B' : 'A');
  }

  // Fit the line to the available 306-pixel strip without clipping text.
  while(*footer && phys1csTextWidth(footer, PHYS_SMALL) > 306)
    footer[strlen(footer) - 1] = 0;
  phys1csText(footer, 160, 151, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.rds_text, PHYS1CS_LAYOUT_THEME.bg, 1);
}

static int physDigitX(uint8_t digit, bool compact)
{
  return (compact ? 97 : 72) + digit * (compact ? 29 : 34) +
         (currentMode == FM && digit >= 3 ? 6 : 0);
}

void drawLayoutPhys1cs()
{
  const bool menuOpen = (currentCmd >= CMD_BAND && currentCmd <= CMD_SQUELCH &&
                         currentCmd != CMD_VOLUME && currentCmd != CMD_SEEK &&
                         currentCmd != CMD_SCAN) || currentCmd == CMD_BFO;
  const bool compact = menuOpen;
  const int mainX = compact ? 97 : 72;
  const uint16_t bg = PHYS1CS_LAYOUT_THEME.bg;

  phys1csText("MINI-OS", 8, 5, PHYS_BODY, PHYS1CS_LAYOUT_THEME.text_muted, bg);
  phys1csText("13HN2709", 151, 7, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.text_muted, bg);
  drawSaveIndicator(190, 0);
  drawBleIndicator(207, 0);
  drawWiFiIndicator(233, 0);

  // Battery/USB indicator adapted from the original r0.13 layout.
  float batteryVoltage = batteryMonitor();
  char batteryText[8];
  if(batteryVoltage > 4.3f) strlcpy(batteryText, "USB", sizeof(batteryText));
  else snprintf(batteryText, sizeof(batteryText), "%.2f", batteryVoltage);
  phys1csText(batteryText, 283, 6, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.batt_voltage, bg, 1);
  spr.drawRoundRect(289, 4, 24, 12, 1, PHYS1CS_LAYOUT_THEME.batt_border);
  spr.fillRect(314, 7, 2, 6, PHYS1CS_LAYOUT_THEME.batt_border);
  int batteryLevel = batteryVoltage > 3.88f ? 20 : batteryVoltage > 3.78f ? 15 :
                     batteryVoltage > 3.68f ? 10 : 5;
  spr.fillRect(291, 6, batteryLevel, 8,
               batteryVoltage < 3.68f ? PHYS1CS_LAYOUT_THEME.batt_low : PHYS1CS_LAYOUT_THEME.batt_full);

  phys1csText("MODE", 8, 31, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.mode_text, bg);
  phys1csText(currentMode == FM ? "FM" : currentMode == AM ? "AM" :
              currentMode == LSB ? "LSB" : "USB", 54, 22, PHYS_LARGE, PHYS1CS_LAYOUT_THEME.mode_text, bg);
  spr.fillRoundRect(139, 27, 175, 19, 1, PHYS1CS_LAYOUT_THEME.box_off_bg);
  phys1csText(isSSB() ? "SSB: ON" : "SSB: OFF", 146, 32, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.mode_text, PHYS1CS_LAYOUT_THEME.box_off_bg);

  phys1csText("BAND", 8, 59, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.text_muted, bg);
  spr.fillRoundRect(8, 72, 43, 22, 1, PHYS1CS_LAYOUT_THEME.box_off_bg);
  spr.drawRoundRect(8, 72, 43, 22, 1, PHYS1CS_LAYOUT_THEME.box_border);
  const char *bandName = bands[bandIdx].bandName;
  char bandLabel[8];
  strlcpy(bandLabel, bandName ? bandName : "-", sizeof(bandLabel));
  while(phys1csTextWidth(bandLabel, PHYS_BODY) > 39 && strlen(bandLabel) > 1)
    bandLabel[strlen(bandLabel) - 1] = 0;
  phys1csText(bandLabel, 30, 78, PHYS_BODY, PHYS1CS_LAYOUT_THEME.band_text, PHYS1CS_LAYOUT_THEME.box_off_bg, 0);

  spr.fillRoundRect(8, 101, 43, 47, 1, PHYS1CS_LAYOUT_THEME.box_off_bg);
  spr.drawRoundRect(8, 101, 43, 47, 1, PHYS1CS_LAYOUT_THEME.box_border);
  char volumeText[8];
  snprintf(volumeText, sizeof(volumeText), "%u", (unsigned)volume);
  phys1csText(volumeText, 31, 104, PHYS_VOLUME, PHYS1CS_LAYOUT_THEME.band_text, PHYS1CS_LAYOUT_THEME.box_off_bg, 0);
  phys1csText(muteOn(MUTE_MAIN) || muteOn(MUTE_SQUELCH) ? "MUTE" : "VOL",
              30, 133, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.funit_text, PHYS1CS_LAYOUT_THEME.box_off_bg, 0);
  spr.fillRect(59, 55, 4, 93, PHYS1CS_LAYOUT_THEME.box_border);

  spr.drawRoundRect(mainX, 55, 165 - mainX, 22, 1, PHYS1CS_LAYOUT_THEME.box_border);
  phys1csText("S/N", mainX + 5, 61, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.text_muted, bg);
  char value[12];
  snprintf(value, sizeof(value), "%d", (int)rx.getCurrentSNR());
  phys1csText(value, 160, 59, PHYS_BODY, PHYS1CS_LAYOUT_THEME.text, bg, 1);
  spr.drawRoundRect(173, 55, 141, 30, 1, PHYS1CS_LAYOUT_THEME.box_border);
  phys1csText("S-METER", 179, 61, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.text_muted, bg);
  snprintf(value, sizeof(value), "%d", (int)rx.getCurrentRSSI());
  phys1csText(value, 308, 59, PHYS_BODY, PHYS1CS_LAYOUT_THEME.text, bg, 1);
  spr.fillRoundRect(179, 78, 129, 5, 1, PHYS1CS_LAYOUT_THEME.smeter_bar_empty);
  int strength = constrain(getStrength(rx.getCurrentRSSI()), 0, 17);
  if(strength) spr.fillRoundRect(179, 78, 129 * strength / 17, 5, 1, PHYS1CS_LAYOUT_THEME.smeter_bar);

  phys1csText(menuOpen ? "FREQ" : "FREQUENCY", mainX, 82, PHYS_BODY, PHYS1CS_LAYOUT_THEME.funit_text, bg);
  char digits[8];
  // currentFrequency already uses the radio core's display units:
  // 10-kHz units for FM and kHz for AM/SSB. Do not divide it again.
  snprintf(digits, sizeof(digits), "%05u", (unsigned)currentFrequency);
  for(uint8_t digit = 0; digit < 5; ++digit)
  {
    char glyph[2] = {digits[digit], 0};
    const int digitX = physDigitX(digit, compact);
    const bool digitEditing = currentCmd == CMD_FREQ &&
                              phys1csSelection() == digit + 1;
    if(digitEditing)
      spr.fillRoundRect(digitX - 2, 97, compact ? 29 : 32, 52, 2, PHYS1CS_LAYOUT_THEME.freq_hl);
    phys1csText(glyph, digitX, 99,
      compact ? PHYS_COMPACT : PHYS_DIGITS,
      digitEditing ? PHYS1CS_LAYOUT_THEME.bg : PHYS1CS_LAYOUT_THEME.freq_text,
      digitEditing ? PHYS1CS_LAYOUT_THEME.freq_hl : bg);
    if(currentMode == FM && digit == 2)
      spr.fillSmoothRoundRect(physDigitX(digit, compact) + (compact ? 26 : 29),
                              143, 3, 4, 1, PHYS1CS_LAYOUT_THEME.freq_text);
  }
  phys1csText(currentMode == FM ? "MHz" : "kHz", 266, 99, PHYS_BODY, PHYS1CS_LAYOUT_THEME.funit_text, bg);
  if(isSSB())
  {
    const unsigned long bfoMagnitude = currentBFO < 0
      ? (unsigned long)(-(int32_t)currentBFO) : (unsigned long)currentBFO;
    snprintf(value, sizeof(value), "%s.%03lu", currentBFO < 0 ? "-" : "", bfoMagnitude);
    phys1csText(value, 266, 112, PHYS_BODY, PHYS1CS_LAYOUT_THEME.freq_text, bg);
  }

  uint8_t utcHour = 0, utcMinute = 0;
  char utcClock[16];
  if(clockGetHM(&utcHour, &utcMinute))
    snprintf(utcClock, sizeof(utcClock), "%02u:%02u UTC", utcHour, utcMinute);
  else strlcpy(utcClock, "--:-- UTC", sizeof(utcClock));
  phys1csText(utcClock, 310, 87, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.text_muted, bg, 1);

  spr.fillRoundRect(264, 125, 50, 12, 1, PHYS1CS_LAYOUT_THEME.box_off_bg);
  phys1csText(seekMode() == SEEK_SCHEDULE ? "EiBi" : "SEEK",
              289, 127, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.funit_text, PHYS1CS_LAYOUT_THEME.box_off_bg, 0);
  spr.fillRoundRect(264, 138, 50, 12, 1, PHYS1CS_LAYOUT_THEME.box_off_bg);
  phys1csText(currentMode == FM ? "N/A" : isSSB() ? "SSB" : "AM",
              289, 140, PHYS_SMALL, PHYS1CS_LAYOUT_THEME.funit_text, PHYS1CS_LAYOUT_THEME.box_off_bg, 0);

  spr.fillRect(8, 151, 306, 12, bg);
  drawPhys1csFooter();
  const int selectedArea = phys1csSelection();
  const bool editingArea = phys1csEditing();
  for(uint8_t area = 0; area < 7; ++area)
  {
    const int x = area == 0 ? 8 : area == 6 ? 264 : physDigitX(area - 1, compact);
    const int width = area == 0 ? 43 : area == 6 ? 50 : compact ? 25 : 28;
    if(selectedArea == area && !editingArea)
      spr.drawRoundRect(x, 164, width, 6, 1, PHYS1CS_LAYOUT_THEME.scale_pointer);
    else
      spr.fillRoundRect(x, selectedArea == area ? 164 : 165, width,
                        selectedArea == area ? 5 : 4, 1,
                        selectedArea == area ? PHYS1CS_LAYOUT_THEME.scale_pointer : PHYS1CS_LAYOUT_THEME.smeter_bar_empty);
  }
  if(menuOpen) drawSideBar(currentCmd, MENU_OFFSET_X, MENU_OFFSET_Y, MENU_DELTA_X);
}
