#include "Common.h"
#include "Themes.h"
#include "Utils.h"
#include "Menu.h"
#include "Draw.h"

extern uint32_t lastTuneTime;

void drawLayoutDefault()
{
  // Draw preferences write request icon
  drawSaveIndicator(SAVE_OFFSET_X, SAVE_OFFSET_Y);

  // Draw BLE icon
  drawBleIndicator(BLE_OFFSET_X, BLE_OFFSET_Y);

  // Draw battery indicator & voltage
  bool has_voltage = drawBattery(BATT_OFFSET_X, BATT_OFFSET_Y);

  // Draw WiFi icon
  drawWiFiIndicator(has_voltage ? WIFI_OFFSET_X : BATT_OFFSET_X - 13, WIFI_OFFSET_Y);

  // Set font we are going to use
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);

  // Draw band and mode
  drawBandAndMode(
    getCurrentBand()->bandName,
    bandModeDesc[currentMode],
    BAND_OFFSET_X, BAND_OFFSET_Y
  );

  if(switchThemeEditor())
  {
    spr.setTextDatum(TR_DATUM);
    spr.setTextColor(TH.text_warn);
    spr.drawString(TH.name, 319, BATT_OFFSET_Y + 17, FONT_SMALL);
  }

  // Draw frequency, units, and optionally highlight a digit
  drawFrequency(
    currentFrequency,
    FREQ_OFFSET_X, FREQ_OFFSET_Y,
    FUNIT_OFFSET_X, FUNIT_OFFSET_Y,
    currentCmd == CMD_FREQ ? getFreqInputPos() + (pushAndRotate ? 0x80 : 0) : 100
  );

  // Show station or channel name, if present (mit -4 Offset für den perfekten Zwischenraum)
  const char *stationName = getStationName();
  if(*stationName == 0xFF)
    drawLongStationName(stationName + 1, MENU_OFFSET_X + 1 + 76 + MENU_DELTA_X + 2, RDS_OFFSET_Y - 4);
  else if(*stationName)
    drawStationName(stationName, RDS_OFFSET_X, RDS_OFFSET_Y - 4);
  else if(getCurrentBand()->bandType != FM_BAND_TYPE)
  {
    const char *bandLabel = getBandLabelForFrequency(isSSB() ? currentFrequency + currentBFO / 1000 : currentFrequency);
    if(bandLabel)
    {
      spr.setTextDatum(TC_DATUM);
      spr.setTextColor(TH.rds_text);
      spr.drawString(bandLabel, RDS_OFFSET_X, RDS_OFFSET_Y - 4, FONT_SMALL);
    }
  }

  // Draw left-side menu/info bar
  drawSideBar(currentCmd, MENU_OFFSET_X, MENU_OFFSET_Y, MENU_DELTA_X);

  // Draw S-meter mit direktem Signalwert vom RX
  drawSMeter(rx.getCurrentRSSI(), METER_OFFSET_X, METER_OFFSET_Y);

  // Indicate FM pilot detection, unless the audio is pinned to mono
  drawStereoIndicator(METER_OFFSET_X, METER_OFFSET_Y,
    (currentMode==FM) && (fmStereoIdx!=FM_STEREO_MONO) && rx.getCurrentPilot());

  if(currentCmd == CMD_SCAN)
  {
    drawScanGraphs(isSSB()? (currentFrequency + currentBFO/1000) : currentFrequency);
  }
  else if(!drawStatus(STATUS_OFFSET_X, STATUS_OFFSET_Y))
  {
    const char *rt = getRadioText();
    const char *pi = getProgramInfo();

    // 1. Wenn RDS oder ProgramInfo vorhanden ist: RDS-Text anzeigen & Skala ausblenden
    if((rt && *rt) || (pi && *pi))
    {
      drawRadioText(130, 150);
    }
    // 2. Wenn KEIN RDS vorhanden ist: Signalwerte anzeigen und Röhrenskala unten rendern
    else
    {
      drawRadioText(118, 138);
      drawScale(isSSB()? (currentFrequency + currentBFO/1000) : currentFrequency);
    }
  }
}
