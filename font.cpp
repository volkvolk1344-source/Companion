#include <Arduino.h>
#include <TFT_eSPI.h>
#include "font.h"
#include "pixfont_data.h"

extern TFT_eSPI tft;

static uint16_t curCol = 0xFFFF;
static int scale = 1;

void font_init() {}
void fcolor(uint16_t c) { curCol = c; }
void fsetScale(int s) { scale = s; }

static const PixGlyph* findGlyph(uint16_t cp) {
  for (int i = 0; i < PIXGLYPH_COUNT; i++) {
    if (pixglyphs[i].cp == cp) return &pixglyphs[i];
  }
  return nullptr;
}

static uint16_t decodeUTF8(const char* s, int* i) {
  uint8_t c = s[*i];
  if (c < 0x80) { (*i)++; return c; }
  if ((c & 0xE0) == 0xC0) {
    uint16_t cp = (c & 0x1F) << 6; (*i)++;
    cp |= (s[*i] & 0x3F); (*i)++;
    return cp;
  }
  if ((c & 0xF0) == 0xE0) {
    uint16_t cp = (c & 0x0F) << 12; (*i)++;
    cp |= (s[*i] & 0x3F) << 6; (*i)++;
    cp |= (s[*i] & 0x3F); (*i)++;
    return cp;
  }
  (*i)++;
  return 0;
}

void ftext(const char* s, int x, int y) {
  // y — базовая линия. Глиф 10 строк по 8px = 80px высоты.
  // Рисуем от y-9*scale вверх.
  int top = y - 9 * scale;
  int cx = x;
  int i = 0;
  while (s[i]) {
    uint16_t cp = decodeUTF8(s, &i);
    const PixGlyph* g = findGlyph(cp);
    if (g) {
      for (int r = 0; r < 10; r++) {   // было 8, стало 10
        uint8_t row = g->rows[r];
        for (int b = 0; b < 8; b++) {
          if (row & (0x80 >> b)) {
            tft.fillRect(cx + b * scale, top + r * scale, scale, scale, curCol);
          }
        }
      }
    }
    cx += 8 * scale;
  }
}

int fwidth(const char* s) {
  int n = 0, i = 0;
  while (s[i]) { decodeUTF8(s, &i); n++; }
  return n * 8 * scale;
}