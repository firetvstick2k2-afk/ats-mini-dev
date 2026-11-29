#include "Common.h"
#include "Menu.h"
#include "Themes.h"
#include "Draw.h"
#include "MultiSpectrumCapture.h"
#include <stdio.h>
#include <math.h>

namespace {
constexpr uint16_t kBg = 0x0000;
constexpr uint16_t kBlue = 0x039F;
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kTeal = 0x05B6;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kOrange = 0xFD20;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kWhite = 0xFFFF;

void drawStatusBox(const char* label, int x, int width)
{
  spr.drawRoundRect(x, 4, width, 25, 4, kBlue);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString(label, x + width / 2, 16);
}

void drawTopStatus()
{
  const Band* band = getCurrentBand();
  const char* bandName = (band && band->bandName) ? band->bandName : "--";
  const char* mode = "AM";
  if(currentMode == FM) mode = "FM";
  else if(currentMode == USB) mode = "USB";
  else if(currentMode == LSB) mode = "LSB";

  drawStatusBox(bandName, 4, 68);
  drawStatusBox(mode, 78, 54);

  if(rdsTimeAvailable())
  {
    const char* rdsClock = getRdsTime();
    if(rdsClock && *rdsClock)
    {
      spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
      spr.setTextDatum(MC_DATUM);
      spr.setTextColor(kWhite);
      spr.drawString(rdsClock, 190, 16);
    }
  }

  drawWiFiIndicator(258, 3);
  static uint8_t percent = 0;
  static uint32_t lastBatterySample = 0;
  const uint32_t now = millis();
  if(lastBatterySample == 0 || now - lastBatterySample >= 10000)
  {
    percent = batteryPercentage();
    lastBatterySample = now;
  }
  spr.drawRoundRect(282, 9, 19, 11, 2, kCyan);
  spr.fillRect(301, 12, 2, 5, kCyan);
  const int fillWidth = static_cast<int>(percent) * 13 / 100;
  if(fillWidth > 0)
    spr.fillRect(285, 12, fillWidth, 5, percent <= 25 ? kOrange : kGreen);
}

void drawFrequencyAndStation()
{
  char frequency[24];
  const char* unit = "kHz";
  if(currentMode == FM)
  {
    snprintf(frequency, sizeof(frequency), "%.2f", currentFrequency / 100.0f);
    unit = "MHz";
  }
  else if(isSSB())
  {
    const int32_t tunedHz = static_cast<int32_t>(currentFrequency) * 1000 + currentBFO;
    const uint32_t absoluteHz = static_cast<uint32_t>(tunedHz >= 0 ? tunedHz : -tunedHz);
    snprintf(frequency, sizeof(frequency), "%lu.%03lu",
      static_cast<unsigned long>(absoluteHz / 1000),
      static_cast<unsigned long>(absoluteHz % 1000));
  }
  else
    snprintf(frequency, sizeof(frequency), "%u", static_cast<unsigned>(currentFrequency));

  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kWhite);
  spr.drawString(frequency, 6, 76);
  const int unitX = 8 + spr.textWidth(frequency, &lgfx::fonts::Orbitron_Light_24) + 7;
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString(unit, unitX, 76);

  const char* station = getStationName();
  if(station && *station)
  {
    spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    spr.setTextDatum(BR_DATUM);
    spr.setTextColor(kWhite);
    spr.drawString(station, 314, 76);
  }
}

void drawNeonBars(const uint8_t* bins)
{
  constexpr int left = 8;
  constexpr int plotWidth = 304;
  constexpr int baseline = 168;
  constexpr int maxHeight = 84;
  constexpr int barWidth = 8;
  constexpr size_t visibleBars = MultiSpectrumCapture::kBinCount / 2;
  constexpr float attackMs = 28.0f;
  constexpr float releaseMs = 180.0f;
  constexpr float visualGain = 2.4f;

  static float liveLevels[MultiSpectrumCapture::kBinCount]{};
  static bool envelopeInitialized = false;
  static uint32_t lastEnvelopeUpdate = 0;
  static uint8_t heldPeaks[MultiSpectrumCapture::kBinCount]{};
  static uint32_t lastPeakDecay = 0;

  const uint32_t now = millis();
  if(!envelopeInitialized)
  {
    for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
      liveLevels[bin] = bins[bin];
    envelopeInitialized = true;
    lastEnvelopeUpdate = now;
    lastPeakDecay = now;
  }

  uint32_t elapsed = now - lastEnvelopeUpdate;
  if(elapsed > 60) elapsed = 60;
  lastEnvelopeUpdate = now;
  const float dt = static_cast<float>(elapsed);
  const float attack = 1.0f - expf(-dt / attackMs);
  const float release = 1.0f - expf(-dt / releaseMs);

  if(now - lastPeakDecay >= 45)
  {
    const uint32_t decaySteps = (now - lastPeakDecay) / 45;
    lastPeakDecay += decaySteps * 45;
    for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
    {
      const uint32_t drop = decaySteps > 255 ? 255 : decaySteps;
      heldPeaks[bin] = heldPeaks[bin] > drop ?
        static_cast<uint8_t>(heldPeaks[bin] - drop) : 0;
    }
  }

  for(size_t bar = 0; bar < visibleBars; ++bar)
  {
    const size_t bin = bar * 2;
    const float target = static_cast<float>(bins[bin]);
    const float coefficient = target > liveLevels[bin] ? attack : release;
    liveLevels[bin] += (target - liveLevels[bin]) * coefficient;

    int height = static_cast<int>(liveLevels[bin] * visualGain * maxHeight / 255.0f + 0.5f);
    height = constrain(height, 0, maxHeight);
    if(height > heldPeaks[bin]) heldPeaks[bin] = static_cast<uint8_t>(height);

    const int x = left + static_cast<int>(bar) * (plotWidth - barWidth) /
      static_cast<int>(visibleBars - 1);

    // Classic single-colour equalizer bars: solid, thick columns rising from black.
    if(height > 0)
      spr.fillRect(x, baseline - height, barWidth, height, kCyan);

    // Keep the requested orange/red peak-hold ticks and their slow downward fall.
    const int peakHeight = heldPeaks[bin];
    if(peakHeight >= 12)
      spr.fillRect(x, baseline - peakHeight, barWidth, 3,
        peakHeight >= 42 ? kRed : kOrange);
  }
}
}

void drawLayoutMultiSpectrum()
{
  uint8_t bins[MultiSpectrumCapture::kBinCount]{};
  uint8_t history[MultiSpectrumCapture::kHistoryRows * MultiSpectrumCapture::kBinCount]{};
  multiSpectrumCapture().copySnapshot(bins, history, sizeof(history));
  spr.fillSprite(kBg);
  drawTopStatus();
  drawFrequencyAndStation();
  drawNeonBars(bins);
}
