#include "Common.h"
#include "Themes.h"
#include "Draw.h"
#include "AudioDisplayControl.h"
#include "MultiSpectrumCapture.h"

extern AudioDisplayControl audioDisplayControl;

namespace {
constexpr uint16_t kBg = 0x0000;
constexpr uint16_t kBlue = 0x001F;
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kDim = 0x4208;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kOrange = 0xFD20;
constexpr uint16_t kRed = 0xF800;

void drawTopButton(const char* label, int x, int width, bool selected)
{
  const int y = 3;
  const int height = 21;
  spr.fillRoundRect(x, y, width, height, 4, selected ? kCyan : kBg);
  spr.drawRoundRect(x, y, width, height, 4, selected ? kCyan : kBlue);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(selected ? kBg : kWhite);
  spr.drawString(label, x + width / 2, y + height / 2);
}

uint16_t barColor(uint8_t value)
{
  if(value >= 210) return kRed;
  if(value >= 155) return kOrange;
  return kCyan;
}
}

void drawLayoutMultiSpectrum()
{
  uint8_t bins[MultiSpectrumCapture::kBinCount]{};
  uint8_t history[MultiSpectrumCapture::kHistoryRows * MultiSpectrumCapture::kBinCount]{};
  multiSpectrumCapture().copySnapshot(bins, history, sizeof(history));

  const AudioDisplayControl::State state = audioDisplayControl.state();
  spr.fillSprite(kBg);

  drawTopButton("HOME", 5, 70,
    state.selecting && state.selectedButton == AudioDisplayControl::Button::HOME);
  drawTopButton("VOLUME", 82, 70,
    state.selecting && state.selectedButton == AudioDisplayControl::Button::VOLUME);
  drawTopButton("SPECTRUM", 159, 91,
    state.selecting && state.selectedButton == AudioDisplayControl::Button::SPECTRUM);
  drawTopButton("X", 257, 58,
    state.selecting && state.selectedButton == AudioDisplayControl::Button::EXIT);

  spr.drawFastHLine(7, 29, 306, kBlue);
  spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString("MULTI SPECTRUM", 9, 34);

  if(state.spectrumMode == AudioDisplayControl::SpectrumMode::RIDGE_3D)
  {
    // Cyan 3D ridge: recent frames are drawn as offset traces.
    for(size_t row = 0; row < MultiSpectrumCapture::kHistoryRows; ++row)
    {
      const int yBase = 154 - static_cast<int>(row) * 3;
      const int xOffset = static_cast<int>(row) / 3;
      const uint16_t color = row < 3 ? kCyan : (row < 12 ? 0x05B6 : kBlue);
      for(size_t bin = 1; bin < MultiSpectrumCapture::kBinCount; ++bin)
      {
        const uint8_t a = history[row * MultiSpectrumCapture::kBinCount + bin - 1];
        const uint8_t b = history[row * MultiSpectrumCapture::kBinCount + bin];
        const int x1 = 8 + static_cast<int>(bin - 1) * 4 + xOffset;
        const int x2 = 8 + static_cast<int>(bin) * 4 + xOffset;
        const int y1 = yBase - static_cast<int>(a) * 82 / 255;
        const int y2 = yBase - static_cast<int>(b) * 82 / 255;
        spr.drawLine(x1, y1, x2, y2, color);
      }
    }
  }
  else if(state.spectrumMode == AudioDisplayControl::SpectrumMode::FILLED)
  {
    const int baseline = 158;
    for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
    {
      const int height = static_cast<int>(bins[bin]) * 105 / 255;
      const int x = 8 + static_cast<int>(bin) * 4;
      spr.fillRect(x, baseline - height, 3, height, kCyan);
    }
    spr.drawFastHLine(8, baseline, 304, kBlue);
  }
  else if(state.spectrumMode == AudioDisplayControl::SpectrumMode::NEON_BARS)
  {
    const int baseline = 158;
    for(size_t bin = 0; bin < MultiSpectrumCapture::kBinCount; ++bin)
    {
      const int height = static_cast<int>(bins[bin]) * 105 / 255;
      const int x = 8 + static_cast<int>(bin) * 4;
      const uint16_t color = barColor(bins[bin]);
      spr.fillRect(x, baseline - height, 3, height, color);
      if(height > 8) spr.drawFastVLine(x + 1, baseline - height, height, kWhite);
    }
    spr.drawFastHLine(8, baseline, 304, kBlue);
  }
  else
  {
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(kDim);
    spr.setFont(&lgfx::fonts::FreeSansBold9pt7b);
    spr.drawString("PRESS SPECTRUM TO START", 160, 102);
  }

  spr.setFont(FONT_DEFAULT);
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kCyan);
  spr.drawString("250 Hz", 8, 167);
  spr.setTextDatum(BR_DATUM);
  spr.drawString("3.4 kHz", 312, 167);
}
