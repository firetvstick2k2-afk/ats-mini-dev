#include "AmberwaveFtxLayout.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Common.h"

namespace {
constexpr uint16_t kBg = 0x0000;
constexpr uint16_t kPanel = 0x0861;
constexpr uint16_t kGrid = 0x2124;
constexpr uint16_t kText = 0xFFFF;
constexpr uint16_t kMuted = 0x7BEF;
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kYellow = 0xFFE0;
constexpr uint16_t kRed = 0xF800;
AmberwaveFtxView selectedView = AmberwaveFtxView::Split;

uint16_t waterfallColor(uint8_t value) {
  if (value < 48) return static_cast<uint16_t>(0x0000 | ((value >> 2) & 0x1F));
  if (value < 112) {
    const uint8_t v = value - 48;
    return static_cast<uint16_t>(((v >> 1) << 11) | ((v >> 1) << 5) | 0x001F);
  }
  if (value < 192) {
    const uint8_t v = value - 112;
    return static_cast<uint16_t>(0xF800 | ((v >> 1) << 5));
  }
  const uint8_t v = value - 192;
  return static_cast<uint16_t>(0xF800 | (0x07E0 & (v << 3)));
}

void drawHeader(const char* viewName, const AmberwaveFtxPresentation::Snapshot& s) {
  char freq[20], stats[28];
  snprintf(freq, sizeof(freq), "%u.%03u", currentFrequency / 1000, currentFrequency % 1000);
  snprintf(stats, sizeof(stats), "DEC %lu  SNR %u", static_cast<unsigned long>(s.decodedSlots), s.audioLevel);
  spr.fillSprite(kBg);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(kText, kBg);
  spr.setFont(&lgfx::fonts::Orbitron_Light_24);
  spr.drawString(freq, 7, 3);
  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(kCyan, kBg);
  spr.setFont(FONT_SMALL);
  spr.drawString("kHz", 127, 13);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(kCyan, kBg);
  spr.drawString(viewName, 204, 12);
  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(kMuted, kBg);
  spr.drawString(stats, 313, 12);
  spr.drawFastHLine(7, 31, 306, kGrid);
}

void drawWaterfall(const AmberwaveFtxPresentation::Snapshot& s, int x, int y, int w, int h) {
  spr.fillRect(x, y, w, h, kBg);
  if (!s.waterfallRows || !s.waterfallBins) {
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(kMuted, kBg);
    spr.drawString("WAITING FOR WATERFALL", x + w / 2, y + h / 2);
    return;
  }
  const uint16_t rows = s.waterfallRows > AmberwaveFtxPresentation::kWaterfallRows ?
    AmberwaveFtxPresentation::kWaterfallRows : s.waterfallRows;
  const uint16_t bins = s.waterfallBins > AmberwaveFtxPresentation::kWaterfallBins ?
    AmberwaveFtxPresentation::kWaterfallBins : s.waterfallBins;
  for (int py = 0; py < h; ++py) {
    const uint16_t row = static_cast<uint16_t>((static_cast<uint32_t>(py) * rows) / h);
    for (int px = 0; px < w; ++px) {
      const uint16_t bin = static_cast<uint16_t>((static_cast<uint32_t>(px) * bins) / w);
      spr.drawPixel(x + px, y + py,
        waterfallColor(s.waterfall[row * AmberwaveFtxPresentation::kWaterfallBins + bin]));
    }
  }
}

void drawMessages(const AmberwaveFtxPresentation::Snapshot& s, int x, int y, int w, int rows, int rowHeight) {
  const size_t count = s.messageCount < static_cast<size_t>(rows) ? s.messageCount : static_cast<size_t>(rows);
  for (size_t i = 0; i < count; ++i) {
    const auto& m = s.messages[s.messageCount - count + i];
    const int yy = y + static_cast<int>(i) * rowHeight;
    spr.setTextDatum(TL_DATUM);
    spr.setFont(FONT_DEFAULT);
    spr.setTextColor(m.snrDb >= -10.0f ? kGreen : m.snrDb >= -18.0f ? kYellow : kText, kBg);
    char snr[10];
    snprintf(snr, sizeof(snr), "%+.0f", m.snrDb);
    spr.drawString(snr, x, yy);
    spr.setTextColor(kText, kBg);
    spr.drawString(m.text, x + 29, yy);
    spr.setTextDatum(TR_DATUM);
    char hz[12];
    snprintf(hz, sizeof(hz), "%.0f", m.audioFrequencyHz);
    spr.setTextColor(kCyan, kBg);
    spr.drawString(hz, x + w, yy);
  }
  if (!count) {
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(kMuted, kBg);
    spr.drawString("Waiting for decoded stations...", x, y);
  }
}

bool maidenheadToLatLon(const char* locator, float& lat, float& lon) {
  if (!locator || strlen(locator) < 4) return false;
  const char a = static_cast<char>(toupper(locator[0]));
  const char b = static_cast<char>(toupper(locator[1]));
  const char c = locator[2], d = locator[3];
  if (a < 'A' || a > 'R' || b < 'A' || b > 'R' || c < '0' || c > '9' || d < '0' || d > '9') return false;
  lon = -180.0f + (a - 'A') * 20.0f + (c - '0') * 2.0f + 1.0f;
  lat = -90.0f + (b - 'A') * 10.0f + (d - '0') + 0.5f;
  if (strlen(locator) >= 6 && isalpha(locator[4]) && isalpha(locator[5])) {
    lon += (toupper(locator[4]) - 'A' - 2.5f) * (2.0f / 24.0f);
    lat += (toupper(locator[5]) - 'A' - 2.5f) * (1.0f / 24.0f);
  }
  return true;
}

void drawMap(const AmberwaveFtxPresentation::Snapshot& s) {
  constexpr int x = 8, y = 39, w = 304, h = 119;
  spr.fillRoundRect(x, y, w, h, 3, kPanel);
  // A restrained graticule gives the Maidenhead points geographic context.
  for (int i = 1; i < 6; ++i) spr.drawFastVLine(x + i * w / 6, y, h, kGrid);
  for (int i = 1; i < 4; ++i) spr.drawFastHLine(x, y + i * h / 4, w, kGrid);
  size_t plotted = 0;
  for (size_t i = 0; i < s.messageCount; ++i) {
    const char* p = s.messages[i].text;
    float lat = 0.0f, lon = 0.0f;
    // Search tokens for a Maidenhead locator (4- or 6-character form).
    char token[7] = {};
    while (*p) {
      while (*p && !isalnum(static_cast<unsigned char>(*p))) ++p;
      size_t n = 0;
      while (*p && isalnum(static_cast<unsigned char>(*p)) && n < 6) token[n++] = *p++;
      token[n] = 0;
      if ((n == 4 || n == 6) && maidenheadToLatLon(token, lat, lon)) break;
      memset(token, 0, sizeof(token));
    }
    if (!token[0] || !maidenheadToLatLon(token, lat, lon)) continue;
    const int px = x + static_cast<int>((lon + 180.0f) * (w - 4) / 360.0f) + 2;
    const int py = y + static_cast<int>((90.0f - lat) * (h - 4) / 180.0f) + 2;
    spr.fillCircle(px, py, 2, kCyan);
    ++plotted;
  }
  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(kMuted, kBg);
  char label[32];
  snprintf(label, sizeof(label), "%u STATIONS", static_cast<unsigned>(plotted));
  spr.drawString(label, 311, 163);
  if (!plotted) {
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(kMuted, kPanel);
    spr.drawString("MAP APPEARS WITH LOCATOR DECODES", x + w / 2, y + h / 2);
  }
}
}

void amberwaveFtxLayoutReset() { selectedView = AmberwaveFtxView::Split; }

void amberwaveFtxLayoutRotate(int steps) {
  while (steps > 0) {
    selectedView = static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView) + 1) % 4);
    --steps;
  }
  while (steps < 0) {
    selectedView = static_cast<AmberwaveFtxView>((static_cast<uint8_t>(selectedView) + 3) % 4);
    ++steps;
  }
}

AmberwaveFtxView amberwaveFtxLayoutView() { return selectedView; }

void drawAmberwaveFtxLayout(const AmberwaveFtxPresentation::Snapshot& s) {
  switch (selectedView) {
    case AmberwaveFtxView::Waterfall:
      drawHeader("WATERFALL", s);
      drawWaterfall(s, 7, 38, 306, 119);
      break;
    case AmberwaveFtxView::Log:
      drawHeader("LOG", s);
      drawMessages(s, 9, 39, 302, 8, 15);
      break;
    case AmberwaveFtxView::Map:
      drawHeader("MAP", s);
      drawMap(s);
      break;
    case AmberwaveFtxView::Split:
    default:
      drawHeader("SPLIT", s);
      drawWaterfall(s, 7, 38, 174, 119);
      spr.drawFastVLine(187, 38, 119, kGrid);
      drawMessages(s, 194, 40, 118, 7, 16);
      break;
  }
  spr.setTextDatum(BL_DATUM);
  spr.setTextColor(kMuted, kBg);
  spr.setFont(FONT_DEFAULT);
  spr.drawString("ROTATE: VIEW   PRESS: ACTIONS", 8, 168);
}
