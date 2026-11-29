#include "Common.h"
#include "Themes.h"
#include "Draw.h"
#include "AudioDisplayControl.h"
#include "MultiSpectrumCapture.h"
#include <stdio.h>
#include <math.h>

extern AudioDisplayControl audioDisplayControl;


namespace {
constexpr uint16_t kBg = 0x0000;
constexpr uint16_t kPanel = 0x0841;
constexpr uint16_t kBlue = 0x039F;
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kTeal = 0x05B6;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kOrange = 0xFD20;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kWhite = 0xFFFF;

void drawTopButton(const char* label, int x, int width, bool selected, bool neonBars)
{
  const int y = 2;
  const int height = neonBars ? 25 : 23;
  spr.fillRoundRect(x, y, width, height, 4, selected ? kCyan : kPanel);
  spr.drawRoundRect(x, y, width, height, 4, selected ? kCyan : kBlue);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(selected ? kBg : kWhite);
  spr.drawString(label, x + width / 2, y + height / 2);
}

void drawBatteryPercent(bool neonBars)
{
  static uint8_t percent = 0;
  static uint32_t lastSample = 0;
  const uint32_t now = millis();
  if(lastSample == 0 || now - lastSample >= 10000)
  {
    percent = batteryPercentage();
    lastSample = now;
  }

  const int x = neonBars ? 268 : 280;
  const int y = 7;
  spr.drawRoundRect(x, y, 17, 11, 2, kCyan);
  spr.fillRect(x + 17, y + 3, 2, 5, kCyan);
  const int fillWidth = static_cast<int>(percent) * 11 / 100;
  if(fillWidth > 0)
    spr.fillRect(x + 3, y + 3, fillWidth, 5, percent <= 25 ? kOrange : kGreen);

  char text[6];
  snprintf(text, sizeof(text), "%u%%", static_cast<unsigned>(percent));
  spr.setFont(FONT_SMALL);
  spr.setTextDatum(neonBars ? TL_DATUM : MR_DATUM);
  spr.setTextColor(kWhite);
  spr.drawString(text, neonBars ? 291 : 319, neonBars ? 6 : 13);
}

void drawRadioHeader(bool neonBars)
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
    const uint32_t whole = static_cast<uint32_t>(tunedHz >= 0 ? tunedHz : -tunedHz) / 1000;
    const uint32_t fraction = static_cast<uint32_t>(tunedHz >= 0 ? tunedHz : -tunedHz) % 1000;
    snprintf(frequency, sizeof(frequency), "%lu.%03lu",
      static_cast<unsigned long>(whole), static_cast<unsigned long>(fraction));
  }
  else
    snprintf(frequency, sizeof(frequency), "%u", static_cast<unsigned>(currentFrequency));

  // Keep frequency, unit and modulation on one shared visual baseline.
  constexpr int headerBaseline = 53;
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kWhite);
  spr.drawString(frequency, 7, headerBaseline);

  const int unitX = 8 + spr.textWidth(frequency, &lgfx::fonts::Orbitron_Light_24) + 4;
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString(unit, unitX, headerBaseline);

  const char* mode = "AM";
  if(currentMode == FM) mode = "FM";
  else if(currentMode == USB) mode = "USB";
  else if(currentMode == LSB) mode = "LSB";

  spr.setTextDatum(BR_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString(mode, 314, headerBaseline);

  spr.drawFastHLine(5, 57, 310, kBlue);
}



void drawNeonBars(const uint8_t* bins)
{
  constexpr int left = 8;
  constexpr int plotWidth = 304;
  constexpr int baseline = 168;
  constexpr int maxHeight = 100;
  constexpr int barWidth = 8;
  constexpr float attackMs = 35.0f;
  constexpr float releaseMs = 220.0f;

  // Per-bin envelope: quick attack, smoother/slower release like an audio EQ.
  static float liveLevels[MultiSpectrumCapture::kBinCount]{};
  static bool envelopeInitialized = false;
  static uint32_t lastEnvelopeUpdate = 0;

  // Retain the slow-falling orange/red peak markers above the live bars.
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
  if(elapsed > 60)
    elapsed = 60;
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

  const uint16_t bands[] = {0x001F, 0x07FF, 0x05B6, 0x07E0};
  for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
  {
    const float target = static_cast<float>(bins[bin]);
    const float coefficient = target > liveLevels[bin] ? attack : release;
    liveLevels[bin] += (target - liveLevels[bin]) * coefficient;

    int height = static_cast<int>(liveLevels[bin] * maxHeight / 255.0f + 0.5f);
    height = constrain(height, 0, maxHeight);
    if(height > heldPeaks[bin])
      heldPeaks[bin] = static_cast<uint8_t>(height);

    const int x = left + static_cast<int>(bin) * (plotWidth - barWidth) /
      static_cast<int>(MultiSpectrumCapture::kBinCount - 1);

    int y = baseline;
    int remaining = height;
    for(size_t band = 0; band < 4 && remaining > 0; ++band)
    {
      const int segment = remaining > 12 ? 12 : remaining;
      y -= segment;
      spr.fillRect(x, y, barWidth, segment, bands[band]);
      remaining -= segment;
    }

    // Thin orange/red peak tick with a deliberately slow fall.
    const int peakHeight = heldPeaks[bin];
    if(peakHeight >= 15)
      spr.fillRect(x, baseline - peakHeight, barWidth, 3,
        peakHeight >= 48 ? 0xF800 : 0xFD20);
  }
}

void drawBatteryAndWifi(bool neonBars)
{
  drawWiFiIndicator(neonBars ? 238 : 250, 0);
  drawBatteryPercent(neonBars);
}
}

void drawLayoutMultiSpectrum()
{
  uint8_t bins[MultiSpectrumCapture::kBinCount]{};
  uint8_t history[MultiSpectrumCapture::kHistoryRows * MultiSpectrumCapture::kBinCount]{};
  multiSpectrumCapture().copySnapshot(bins, history, sizeof(history));

  const AudioDisplayControl::State state = audioDisplayControl.state();
  const bool neonBars = state.spectrumMode == AudioDisplayControl::SpectrumMode::NEON_BARS;
  const bool expandedLayout = neonBars || state.spectrumMode == AudioDisplayControl::SpectrumMode::FILLED;
  spr.fillSprite(kBg);

  drawTopButton("HOME", 4, expandedLayout ? 57 : 52,
    state.selecting && !state.selectingSpectrum &&
      state.selectedButton == AudioDisplayControl::Button::HOME, expandedLayout);
  drawTopButton("VOL", expandedLayout ? 64 : 59, expandedLayout ? 45 : 40,
    state.selecting && !state.selectingSpectrum &&
      state.selectedButton == AudioDisplayControl::Button::VOLUME, expandedLayout);
  drawTopButton("SPEC", expandedLayout ? 112 : 102, expandedLayout ? 54 : 47,
    state.selecting && state.selectedButton == AudioDisplayControl::Button::SPECTRUM, expandedLayout);
  drawTopButton("X", expandedLayout ? 169 : 152, expandedLayout ? 30 : 25,
    state.selecting && !state.selectingSpectrum &&
      state.selectedButton == AudioDisplayControl::Button::EXIT, expandedLayout);

  drawBatteryAndWifi(expandedLayout);
  spr.drawFastHLine(4, 27, 312, kBlue);
  drawRadioHeader(expandedLayout);

  if(state.spectrumMode == AudioDisplayControl::SpectrumMode::NONE)
  {
    drawNormalSpectrumLowerArea();
  }
  else
  {
    // Neon Bars only: no grid, labels or peak ticks.
    drawNeonBars(bins);
  }
}
