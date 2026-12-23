#include <Arduino.h>
#include <TFT_eSPI.h>
#include <LittleFS.h>
#include "mood.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "calendar.h"

extern TFT_eSPI tft;

#define MOOD_C0 0xFFE0
#define MOOD_C1 0x07E0
#define MOOD_C2 0x07FF
#define MOOD_C3 0x061F
#define MOOD_C4 0x001F
#define MOOD_C5 0xF810

static const uint16_t cols[6] = { MOOD_C0, MOOD_C1, MOOD_C2, MOOD_C3, MOOD_C4, MOOD_C5 };
static const char* labels[6] = { "Отлично", "Хорошо", "Норм", "Устала", "Плохо", "Тревога" };
static const int FX[3] = { 40, 130, 220 };
static const int FY[2] = { 45, 115 };

static void drawMoodFace(int cx, int cy, int R, uint16_t col, int mood) {
  const uint16_t K = 0x0000;
  tft.fillCircle(cx, cy, R, col);

  int ex = R / 2 + 2;
  int ey = R / 4;
  if (mood == 3) {
    tft.drawLine(cx - ex - 4, cy - ey, cx - ex + 4, cy - ey, K);
    tft.drawLine(cx + ex - 4, cy - ey, cx + ex + 4, cy - ey, K);
  } else {
    int er = (mood == 5) ? 4 : 3;
    tft.fillCircle(cx - ex, cy - ey, er, K);
    tft.fillCircle(cx + ex, cy - ey, er, K);
  }

  int my = cy + R / 2;
  switch (mood) {
    case 0: tft.fillCircle(cx, my - 2, R / 2, K); break;
    case 1:
      tft.drawLine(cx - 9, my - 4, cx - 4, my + 2, K);
      tft.drawLine(cx - 4, my + 2, cx + 4, my + 2, K);
      tft.drawLine(cx + 4, my + 2, cx + 9, my - 4, K);
      break;
    case 2: tft.drawLine(cx - 8, my, cx + 8, my, K); break;
    case 3: tft.drawLine(cx - 5, my, cx + 5, my, K); break;
    case 4:
      tft.drawLine(cx - 9, my + 2, cx - 4, my - 3, K);
      tft.drawLine(cx - 4, my - 3, cx + 4, my - 3, K);
      tft.drawLine(cx + 4, my - 3, cx + 9, my + 2, K);
      break;
    case 5:
      tft.drawLine(cx - 9, my, cx - 5, my - 3, K);
      tft.drawLine(cx - 5, my - 3, cx - 1, my, K);
      tft.drawLine(cx - 1, my, cx + 3, my - 3, K);
      tft.drawLine(cx + 3, my - 3, cx + 9, my, K);
      break;
  }

  if (mood == 3) tft.fillCircle(cx + R - 2, cy - R / 2, 3, 0xFFE0);
}

void mood_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Как ты?");
  ftext("Как ты?", 160 - w / 2, 20);

  for (int i = 0; i < 6; i++) {
    int cx = FX[i % 3] + 24;
    int cy = FY[i / 3] + 24;
    drawMoodFace(cx, cy, 22, cols[i], i);
    fcolor(COLOR_TEXT);
    w = fwidth(labels[i]);
    ftext(labels[i], FX[i % 3] + 24 - w / 2, FY[i / 3] + 58);
  }

  fcolor(COLOR_DIM);
  w = fwidth("Тап - назад");
  ftext("Тап - назад", 160 - w / 2, 215);
}

void mood_touch(int x, int y) {
  extern void goMain();
  for (int i = 0; i < 6; i++) {
    int cx = FX[i % 3], cy = FY[i / 3];
    if (x >= cx && x <= cx + 48 && y >= cy && y <= cy + 62) {
      int mood = i;
      if (LittleFS.begin()) {
        fs::File f = LittleFS.open("/mood.bin", "w");
        if (f) { f.write((uint8_t*)&mood, sizeof(mood)); f.close(); }
      }
      cal_logMood(mood);   // точка в календаре
      goMain();
      return;
    }
  }
  if (y >= 205) goMain();
}