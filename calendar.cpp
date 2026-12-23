#include <Arduino.h>
#include <LittleFS.h>
#include <TFT_eSPI.h>
#include "calendar.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "clock.h"

extern TFT_eSPI tft;

#define COL_WEEKEND 0xAD55

static int vY = 2026, vM = 1;

struct Entry { uint16_t key; int8_t mood; };
static Entry mlog[120];
static int mlogN = 0;
static bool logLoaded = false;

static const char* monNames[12] = {
  "Январь","Февраль","Март","Апрель","Май","Июнь",
  "Июль","Август","Сентябрь","Октябрь","Ноябрь","Декабрь"
};
static const char* wdHdr[7] = { "Пн","Вт","Ср","Чт","Пт","Сб","Вс" };
static const uint16_t moodCols[6] = { 0xFFE0, 0x07E0, 0x07FF, 0x061F, 0x001F, 0xF810 };

static void logLoad() {
  if (logLoaded) return;
  logLoaded = true;
  mlogN = 0;
  if (LittleFS.begin()) {
    File f = LittleFS.open("/mlog.bin", "r");
    if (f) {
      f.readBytes((char*)&mlogN, 2);
      if (mlogN < 0 || mlogN > 120) mlogN = 0;
      f.readBytes((char*)&mlog, mlogN * sizeof(Entry));
      f.close();
    }
  }
}

static void logSave() {
  if (!LittleFS.begin()) return;
  File f = LittleFS.open("/mlog.bin", "w");
  if (f) {
    f.write((uint8_t*)&mlogN, 2);
    f.write((uint8_t*)mlog, mlogN * sizeof(Entry));
    f.close();
  }
}

void cal_logMood(int mood) {
  logLoad();
  uint16_t k = clock_day() + clock_month() * 32;
  for (int i = 0; i < mlogN; i++) {
    if (mlog[i].key == k) { mlog[i].mood = mood; logSave(); return; }
  }
  if (mlogN >= 120) {
    for (int i = 1; i < 120; i++) mlog[i-1] = mlog[i];
    mlogN = 119;
  }
  mlog[mlogN].key = k;
  mlog[mlogN].mood = mood;
  mlogN++;
  logSave();
}

static int moodOfKey(uint16_t k) {
  logLoad();
  for (int i = mlogN - 1; i >= 0; i--) if (mlog[i].key == k) return mlog[i].mood;
  return -1;
}

static int sakamoto(int y, int m, int d) {
  static int t[] = {0,3,2,5,0,3,5,1,4,6,2,4};
  if (m < 3) y--;
  return (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
}

static int daysInMonth(int y, int m) {
  static int dim[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m == 2 && ((y%4==0 && y%100!=0) || y%400==0)) return 29;
  return dim[m-1];
}

void cal_open() {
  vY = clock_year();
  vM = clock_month();
  cal_draw();
}

void cal_draw() {
  tft.fillScreen(COLOR_BG);
  ui_button(30, 14, 34, 26, "<");
  ui_button(256, 14, 34, 26, ">");
  char title[32];
  sprintf(title, "%s %d", monNames[vM-1], vY);
  fcolor(COLOR_ACCENT);
  int w = fwidth(title);
  ftext(title, 160 - w/2, 30);
  for (int c = 0; c < 7; c++) {
    fcolor(c >= 5 ? COL_WEEKEND : COLOR_TEXT);
    ftext(wdHdr[c], 6 + c*44 + 14, 56);
  }
  int fb = (sakamoto(vY, vM, 1) + 6) % 7;
  int dim = daysInMonth(vY, vM);
  bool curMonth = (vY == clock_year() && vM == clock_month());
  int today = clock_day();
  for (int d = 1; d <= dim; d++) {
    int idx = fb + d - 1;
    int r = idx / 7, c = idx % 7;
    int x = 6 + c*44, y = 66 + r*24;
    if (curMonth && d == today) tft.drawRect(x+2, y+1, 40, 21, COLOR_ACCENT);
    char nb[3];
    sprintf(nb, "%2d", d);
    fcolor(c >= 5 ? COL_WEEKEND : COLOR_TEXT);
    ftext(nb, x + 14, y + 14);
    int m = moodOfKey(d + vM*32);
    if (m >= 0 && m < 6) tft.fillRect(x + 2, y + 18, 40, 5, moodCols[m]);
  }
  ui_button(130, 214, 60, 24, "Назад");
}

void cal_touch(int x, int y) {
  extern void goMain();
  if (x >= 30 && x <= 64 && y >= 14 && y <= 40) { vM--; if (vM < 1) { vM = 12; vY--; } cal_draw(); return; }
  if (x >= 256 && x <= 290 && y >= 14 && y <= 40) { vM++; if (vM > 12) { vM = 1; vY++; } cal_draw(); return; }
  if (x >= 130 && x <= 190 && y >= 214 && y <= 238) goMain();
}