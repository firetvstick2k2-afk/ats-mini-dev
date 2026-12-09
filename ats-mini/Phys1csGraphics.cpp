#include "Phys1csGraphics.h"
#include "Phys1csFontData.h"

static const Phys1csFont *const faces[] = {&physSmall, &physBody, &physLarge, &physDigits, &physCompact, &physVolume};

int phys1csTextWidth(const char *text, Phys1csTypeface face)
{
  const Phys1csFont &font = *faces[face];
  int width = 0;
  for(; *text; text++)
  {
    uint8_t code = (uint8_t)*text;
    if(code < font.first || code >= font.first + font.count) code = '?';
    if(code >= font.first && code < font.first + font.count)
      width += font.glyphs[code - font.first].advance;
  }
  return width;
}

void phys1csText(const char *text, int x, int y, Phys1csTypeface face,
                 uint16_t foreground, uint16_t background, int align)
{
  const Phys1csFont &font = *faces[face];
  int width = phys1csTextWidth(text, face);
  x -= align == 0 ? width / 2 : align > 0 ? width : 0;

  // A 32-byte stack palette avoids per-pixel color conversion and heap use.
  uint16_t colors[16];
  for(int alpha = 0; alpha < 16; alpha++)
  {
    int red = (((foreground >> 11) * alpha) + ((background >> 11) * (15 - alpha)) + 7) / 15;
    int green = ((((foreground >> 5) & 63) * alpha) + (((background >> 5) & 63) * (15 - alpha)) + 7) / 15;
    int blue = (((foreground & 31) * alpha) + ((background & 31) * (15 - alpha)) + 7) / 15;
    colors[alpha] = (red << 11) | (green << 5) | blue;
  }

  for(; *text; text++)
  {
    uint8_t code = (uint8_t)*text;
    if(code < font.first || code >= font.first + font.count) code = '?';
    if(code < font.first || code >= font.first + font.count) continue;
    const Phys1csGlyph &glyph = font.glyphs[code - font.first];
    const uint8_t *data = font.data + glyph.offset;
    for(int row = 0; row < font.height; row++)
    {
      int run = 0;
      int previous = 0;
      for(int column = 0; column <= glyph.width; column++)
      {
        int alpha = 0;
        if(column < glyph.width)
        {
          int pixel = row * glyph.width + column;
          alpha = (data[pixel / 2] >> (pixel % 2 ? 0 : 4)) & 15;
        }
        if(alpha != previous)
        {
          if(previous) spr.drawFastHLine(x + run, y + row, column - run, colors[previous]);
          run = column;
          previous = alpha;
        }
      }
    }
    x += glyph.advance;
  }
}
