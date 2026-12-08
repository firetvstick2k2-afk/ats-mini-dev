#include "RfMonitor.h"
#include "Common.h"
#include "Menu.h"
#include "Themes.h"
#include "Utils.h"
#include "Storage.h"
#include "Phys1csGraphics.h"
#include <algorithm>
#include <string.h>
#include <stdio.h>

static constexpr uint16_t RF_WIDTH = 300;
static constexpr uint16_t RF_HEIGHT = 96;
static constexpr uint16_t RF_HISTORY_POINTS = 300;
static constexpr uint8_t RF_EMPTY = 255;

struct RfHistoryPoint { uint32_t time; uint8_t rssi; uint8_t snr; };

static bool active = false;
static bool paused = false;
static bool rawTuned = false;
static bool waiting = false;
static bool scanning = false;
static uint32_t nextPass = 0;
static uint8_t spanIndex = 1;
struct RfSweepSpeed { const char *name; uint8_t points, fmDelay, amDelay; };
static const RfSweepSpeed rfSweepSpeeds[] = {
  {"Detail",120,60,80}, {"Balanced",80,40,55}, {"Fast",40,25,35}, {"Turbo",20,10,15}
};
static uint8_t sweepSpeed = 0, scanSetting = 0, pendingSpeed = 0, pendingSpan = 1;
static RfMonitorTool selectedTool = RF_MONITOR_WATERFALL;
static uint8_t *image = nullptr;
static RfHistoryPoint *history = nullptr;
static uint16_t historyHead = 0, historyCount = 0;
static uint32_t lastSample = 0, lastDraw = 0, tuneStarted = 0;
static uint32_t startFreq = 0, endFreq = 0, sweepStep = 0, cursorFrequency = 0;
static uint16_t sampleCount = 0, sampleIndex = 0, monitorColumn = 0;
static uint32_t monitorStarted = 0, monitorMinute = UINT32_MAX;
static uint32_t completedPasses = 0, lastSweepMs = 0, passStarted = 0;
static uint8_t sweepValues[120];

static void rfText(const char *value, int x, int y, uint16_t color, Phys1csTypeface face = PHYS_SMALL)
{
  phys1csText(value, x, y, face, color, TH.bg);
}

static void formatFrequency(char *out, size_t size, uint32_t frequency)
{
  if(currentMode == FM)
    snprintf(out, size, "%lu.%02lu MHz", (unsigned long)(frequency / 1000), (unsigned long)((frequency % 1000) / 10));
  else
    snprintf(out, size, "%lu kHz", (unsigned long)frequency);
}

static void restoreReceiver()
{
  if(!rawTuned) return;
  rx.setMaxDelaySetFrequency(30);
  rx.setFrequency(currentFrequency);
  if(isSSB())
  {
    rx.setSSBBfo(currentBFO);
    doAgc(0);
  }
  clearStationInfo();
  rssi = snr = 0;
  rawTuned = waiting = false;
  muteOn(MUTE_TEMP, false);
}

static void closeInternal(bool restore)
{
  if(!active) return;
  (void)restore;
  restoreReceiver();
  active = false;
  paused = false;
  scanning = false;
  currentCmd = CMD_NONE;
  prefsRequestSave(SAVE_CUR_BAND);
}

static void calculateBounds()
{
  const Band *band = getCurrentBand();
  const uint32_t low = band->minimumFreq;
  const uint32_t high = band->maximumFreq;
  const uint32_t unit = currentMode == FM ? 10 : 1;
  static const uint32_t fmSpans[] = {1000, 2000, 4000};
  // Narrow shortwave windows make each displayed sample useful for fine tuning.
  static const uint32_t amSpans[] = {25, 50, 100};
  const uint32_t span = (currentMode == FM ? fmSpans : amSpans)[spanIndex];
  const uint16_t points = std::min<int>(rfSweepSpeeds[sweepSpeed].points,
    selectedTool == RF_MONITOR_BAND ? RF_HEIGHT : 120);
  const uint32_t desired = std::min(span, high - low);
  sweepStep = std::max(unit, ((desired + (points - 1) * unit - 1) / ((points - 1) * unit)) * unit);
  // Limit the sample count to the requested window, not the entire radio band.
  // For the 50 kHz default in AM/SSB this gives 51 samples at 1 kHz spacing.
  sampleCount = std::min<uint32_t>(points, desired / sweepStep + 1);
  sampleCount = std::max<uint16_t>(2, sampleCount);
  const uint32_t actual = (sampleCount - 1) * sweepStep;
  int64_t first = int64_t(currentFrequency) - actual / 2;
  first = std::max(int64_t(low), std::min(first, int64_t(high) - actual));
  startFreq = ((first + unit - 1) / unit) * unit;
  if(startFreq + actual > high) startFreq -= unit;
  endFreq = startFreq + actual;
  cursorFrequency = currentFrequency;
}

static void beginSweep()
{
  passStarted = millis();
  sampleIndex = 0;
  scanning = true;
  waiting = false;
  memset(sweepValues, RF_EMPTY, sizeof(sweepValues));
  if(!rawTuned) muteOn(MUTE_TEMP, true);
  rawTuned = true;
  rx.setMaxDelaySetFrequency(0);
  if(isSSB()) rx.setSSBBfo(0);
}

void rfMonitorOpen(RfMonitorTool requested)
{
  if(active) closeInternal(true);
  if(!image) image = static_cast<uint8_t *>(ps_malloc(RF_WIDTH * RF_HEIGHT));
  if(!history) history = static_cast<RfHistoryPoint *>(ps_malloc(RF_HISTORY_POINTS * sizeof(RfHistoryPoint)));
  if(!image || !history)
  {
    statusShow("RF-Monitor unavailable", "Not enough PSRAM", 3000);
    return;
  }
  selectedTool = requested;
  active = true;
  paused = rawTuned = waiting = false;
  historyHead = historyCount = 0;
  completedPasses = 0;
  monitorStarted = millis();
  monitorMinute = UINT32_MAX;
  lastSample = lastDraw = millis();
  memset(image, RF_EMPTY, RF_WIDTH * RF_HEIGHT);
  calculateBounds();
  currentCmd = CMD_RF_MONITOR;
  statusShow(nullptr);
  if(selectedTool != RF_MONITOR_HISTORY) { nextPass = millis(); beginSweep(); }
}

bool rfMonitorActive() { return active; }

bool rfMonitorTick(uint32_t now)
{
  if(!active) return false;
  if(currentCmd != CMD_RF_MONITOR || sleepOn())
  {
    closeInternal(true);
    return true;
  }
  if(!paused)
  {
    if(selectedTool != RF_MONITOR_HISTORY && !scanning && int32_t(now - nextPass) >= 0)
      beginSweep();
    if(selectedTool == RF_MONITOR_HISTORY && now - lastSample >= 200)
    {
      rx.getCurrentReceivedSignalQuality();
      history[historyHead] = {now, rx.getCurrentRSSI(), rx.getCurrentSNR()};
      historyHead = (historyHead + 1) % RF_HISTORY_POINTS;
      historyCount = std::min<uint16_t>(RF_HISTORY_POINTS, historyCount + 1);
      lastSample = now;
    }
    else if(selectedTool != RF_MONITOR_HISTORY && scanning)
    {
      if(waiting)
      {
        const uint32_t elapsed = now - tuneStarted;
        const uint32_t settle = currentMode == FM ? rfSweepSpeeds[sweepSpeed].fmDelay : rfSweepSpeeds[sweepSpeed].amDelay;
        if(elapsed < settle) return false;
        rx.getStatus(0, 0);
        const bool valid = rx.getTuneCompleteTriggered();
        if(!valid && elapsed < 140) return false;
        uint8_t strength = RF_EMPTY;
        rx.getCurrentReceivedSignalQuality();
        strength = rx.getCurrentRSSI();
        if(selectedTool == RF_MONITOR_WATERFALL) sweepValues[sampleIndex] = strength;
        else
        {
          const int from = sampleIndex * RF_HEIGHT / sampleCount;
          const int to = (sampleIndex + 1) * RF_HEIGHT / sampleCount;
          for(int y = from; y < to; ++y)
            image[(RF_HEIGHT - 1 - y) * RF_WIDTH + monitorColumn] = strength;
        }
        waiting = false;
        if(++sampleIndex >= sampleCount)
        {
          lastSweepMs = now - passStarted;
          ++completedPasses;
          scanning = false;
          if(selectedTool == RF_MONITOR_WATERFALL)
          {
            memmove(image + RF_WIDTH, image, RF_WIDTH * (RF_HEIGHT - 1));
            for(int x = 0; x < RF_WIDTH; ++x)
              image[x] = sweepValues[x * sampleCount / RF_WIDTH];
            nextPass = now + 30;
          }
          else
          {
            restoreReceiver();
            const uint32_t minute = (now - monitorStarted) / 60000;
            monitorColumn = minute % RF_WIDTH;
            monitorMinute = minute;
            nextPass = monitorStarted + (monitorMinute + 1) * 60000UL;
          }
          return true;
        }
      }
      else
      {
        if(selectedTool == RF_MONITOR_BAND)
        {
          const uint32_t minute = (now - monitorStarted) / 60000;
          if(minute != monitorMinute)
          {
            monitorColumn = minute % RF_WIDTH;
            for(int y = 0; y < RF_HEIGHT; ++y) image[y * RF_WIDTH + monitorColumn] = RF_EMPTY;
            monitorMinute = minute;
          }
        }
        rx.setFrequency(freqFromHz(startFreq + sampleIndex * sweepStep, currentMode));
        tuneStarted = now;
        waiting = true;
      }
    }
  }
  if(now - lastDraw < 100) return false;
  lastDraw = now;
  return true;
}

bool rfMonitorRotate(int16_t encoder)
{
  if(!active || !encoder) return false;
  if(selectedTool == RF_MONITOR_HISTORY)
  {
    updateFrequency((int32_t)currentFrequency + (int32_t)encoder * getCurrentStep()->step, false);
    clearStationInfo();
    historyHead = historyCount = 0;
    lastSample = millis();
    return true;
  }
  if(scanSetting == 1) { pendingSpeed = (pendingSpeed + 4 + (encoder > 0 ? 1 : -1)) % 4; return true; }
  if(scanSetting == 2) { pendingSpan = (pendingSpan + 3 + (encoder > 0 ? 1 : -1)) % 3; return true; }
  const int64_t index = (int64_t(cursorFrequency) - startFreq + sweepStep / 2) / sweepStep + encoder;
  cursorFrequency = std::max<int64_t>(startFreq, std::min<int64_t>(endFreq, int64_t(startFreq) + std::max<int64_t>(0, std::min<int64_t>(sampleCount - 1, index)) * sweepStep));
  if(paused)
  {
    restoreReceiver();
    rx.setFrequency(cursorFrequency);
    currentFrequency = rx.getFrequency();
    if(isSSB()) rx.setSSBBfo(currentBFO);
    getCurrentBand()->currentFreq = currentFrequency + currentBFO / 1000;
  }
  return true;
}

bool rfMonitorClick(bool shortPress)
{
  if(!active) return false;
  if(selectedTool == RF_MONITOR_HISTORY)
  {
    if(shortPress)
    {
      if(paused) { closeInternal(true); return true; }
      historyHead = historyCount = 0; lastSample = millis();
    }
    else paused = !paused;
    return true;
  }
  if(shortPress)
  {
    if(paused && !scanSetting) { closeInternal(true); return true; }
    if(!scanSetting) { scanSetting = 1; pendingSpeed = sweepSpeed; pendingSpan = spanIndex; }
    else
    {
      scanSetting = 0;
      if(sweepSpeed != pendingSpeed || spanIndex != pendingSpan)
      {
        sweepSpeed = pendingSpeed; spanIndex = pendingSpan;
        const uint32_t center = cursorFrequency;
        scanning = waiting = false; restoreReceiver();
        updateFrequency(center, false);
        calculateBounds();
        cursorFrequency = std::max(startFreq, std::min(endFreq, center));
        memset(image, RF_EMPTY, RF_WIDTH * RF_HEIGHT);
        completedPasses = 0; lastSweepMs = 0; monitorStarted = millis();
        monitorMinute = UINT32_MAX; monitorColumn = 0;
        nextPass = millis();
        if(!paused) beginSweep();
      }
    }
    return true;
  }
  if(scanSetting) { scanSetting = scanSetting == 1 ? 2 : 1; return true; }
  {
    paused = !paused;
    if(paused)
    {
      waiting = false;
      restoreReceiver();
      if(selectedTool != RF_MONITOR_HISTORY)
      {
        rx.setFrequency(cursorFrequency);
        currentFrequency = rx.getFrequency();
        if(isSSB()) rx.setSSBBfo(currentBFO);
        getCurrentBand()->currentFreq = currentFrequency + currentBFO / 1000;
      }
    }
    else if(selectedTool != RF_MONITOR_HISTORY) beginSweep();
    return true;
  }
}

static uint16_t rfSignalColor(uint8_t value)
{
  if(value == RF_EMPTY) return TH.bg;
  const int level = std::min(100, int(value));
  if(level < 25) return tft.color565(0, 0, level * 5);
  if(level < 50) return tft.color565(0, (level - 25) * 10, 125 + (level - 25) * 5);
  if(level < 75) return tft.color565((level - 50) * 10, 250, 250 - (level - 50) * 10);
  return tft.color565(250, 250 - (level - 75) * 9, 0);
}

void rfMonitorDraw()
{
  if(!active) return;
  spr.fillSprite(TH.bg);
  const char *title = selectedTool == RF_MONITOR_HISTORY ? "SIGNAL HISTORY" :
                      selectedTool == RF_MONITOR_BAND ? "BAND MONITOR" : "RF WATERFALL";
  rfText(RECEIVER_NAME, 8, 5, TH.text_muted);
  rfText(title, 112, 3, TH.funit_text, PHYS_BODY);
  rfText(paused ? "PAUSE" : "LIVE", 275, 5, TH.text_muted);
  spr.drawFastHLine(8, 22, 304, TH.box_border);
  char label[48];
  formatFrequency(label, sizeof(label), currentFrequency);
  rfText(label, 8, 27, TH.freq_text, PHYS_BODY);
  snprintf(label, sizeof(label), "%s  S %u  N %u", bandModeDesc[currentMode], rssi, snr);
  rfText(label, 188, 29, TH.text_muted);
  if(selectedTool == RF_MONITOR_HISTORY)
  {
    rfText("RSSI 0-100 dBuV", 8, 49, TH.scan_rssi);
    rfText("SNR 0-50 dB", 186, 49, TH.scan_snr);
    for(int y = 0; y <= 4; ++y) spr.drawFastHLine(10, 68 + 16 * y, 300, TH.box_border);
    const uint32_t now = paused ? lastSample : millis();
    int px = -1, pr = 0, pn = 0;
    for(int n = 0; n < historyCount; ++n)
    {
      const RfHistoryPoint &p = history[(historyHead + RF_HISTORY_POINTS - historyCount + n) % RF_HISTORY_POINTS];
      const uint32_t age = now - p.time;
      if(age > 60000) continue;
      const int x = 309 - age / 200;
      const int yr = 132 - std::min(100, int(p.rssi)) * 64 / 100;
      const int yn = 132 - std::min(50, int(p.snr)) * 64 / 50;
      if(px >= 0 && x - px <= 3) { spr.drawLine(px, pr, x, yr, TH.scan_rssi); spr.drawLine(px, pn, x, yn, TH.scan_snr); }
      else { spr.drawPixel(x, yr, TH.scan_rssi); spr.drawPixel(x, yn, TH.scan_snr); }
      px = x; pr = yr; pn = yn;
    }
    rfText("-60s", 12, 139, TH.text_muted);
    rfText("now", 288, 139, TH.text_muted);
  }
  else
  {
    char first[24], last[24];
    formatFrequency(first, sizeof(first), startFreq);
    formatFrequency(last, sizeof(last), endFreq);
    snprintf(label, sizeof(label), "%s - %s", first, last);
    rfText(label, 8, 47, TH.text_muted);
    for(int y = 0; y < RF_HEIGHT; ++y)
      for(int x = 0; x < RF_WIDTH; ++x)
        spr.drawPixel(10 + x, 60 + y * 70 / RF_HEIGHT, rfSignalColor(image[y * RF_WIDTH + x]));
    const int cursor = (uint64_t)(cursorFrequency - startFreq) * 299 / std::max<uint32_t>(1, endFreq - startFreq);
    for(int y = 60; y < 130; y += 4) spr.drawFastVLine(10 + cursor, y, 2, TH.freq_text);
    snprintf(label, sizeof(label), "PASS %lu   %lu.%lus", (unsigned long)completedPasses, (unsigned long)(lastSweepMs / 1000), (unsigned long)((lastSweepMs % 1000) / 100));
    rfText(label, 10, 134, TH.text_muted);
    formatFrequency(label, sizeof(label), cursorFrequency);
    rfText(label, 198, 134, TH.freq_text);
  }
  if(scanSetting)
  {
    spr.fillRoundRect(8, 94, 304, 50, 3, TH.bg);
    spr.drawRoundRect(8, 94, 304, 50, 3, TH.box_border);
    snprintf(label, sizeof(label), "%c Speed: %s (%u points)", scanSetting == 1 ? '>' : ' ',
      rfSweepSpeeds[pendingSpeed].name,
      std::min<int>(rfSweepSpeeds[pendingSpeed].points, selectedTool == RF_MONITOR_BAND ? RF_HEIGHT : 120));
    rfText(label, 15, 101, TH.funit_text);
    snprintf(label, sizeof(label), "%c Span: %u kHz", scanSetting == 2 ? '>' : ' ',
      (currentMode == FM ? 1000 : 25) << pendingSpan);
    rfText(label, 15, 121, TH.funit_text);
    rfText("Turn: change  Click: field  Hold: apply", 8, 156, TH.funit_text);
  }
  else
  {
    snprintf(label, sizeof(label), "%s %lu.%lus #%lu%s", rfSweepSpeeds[sweepSpeed].name,
      (unsigned long)(lastSweepMs / 1000), (unsigned long)((lastSweepMs % 1000) / 100),
      (unsigned long)completedPasses, isSSB() ? " ~" : "");
    rfText(label, 10, 134, TH.text_muted);
    formatFrequency(label, sizeof(label), cursorFrequency);
    rfText(label, 198, 134, TH.freq_text);
    rfText(paused ? "Turn: fine tune  Click: scan  Hold: settings" :
      "Turn: cursor  Click: tune  Hold: settings", 8, 156, TH.funit_text);
  }
  spr.drawFastHLine(8, 149, 304, TH.box_border);
  spr.pushSprite(0, 0);
}

void rfMonitorClose()
{
  closeInternal(true);
}
