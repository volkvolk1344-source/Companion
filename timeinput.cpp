#include <Arduino.h>
#include <TFT_eSPI.h>
#include "timeinput.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "clock.h"
#include "settings.h"

extern TFT_eSPI tft;
extern int currentScreen;

static int eh, em, ed, emo, ey;

void timeinput_open() {
  eh = clock_hour(); em = clock_min();
  ed = clock_day();  emo = clock_month(); ey = clock_year();
  timeinput_draw();
}

static void row(int y, const char* label, const char* val) {
  fcolor(COLOR_TEXT);
  ftext(label, 16, y + 16);
  ui_button(150, y, 34, 30, "-");
  ui_button(236, y, 34, 30, "+");
  fcolor(COLOR_ACCENT);
  ftext(val, 192, y + 16);
}

void timeinput_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  ftext("Время и дата", 16, 20);
  char b[10];
  sprintf(b, "%02d:%02d", eh, em);  row(40,  "Время", b);
  sprintf(b, "%02d", ed);           row(75,  "День",  b);
  sprintf(b, "%02d", emo);          row(110, "Месяц", b);
  sprintf(b, "%04d", ey);           row(145, "Год",   b);
  fcolor(COLOR_DIM);
  ftext(clock_weekday(), 16, 190);
  ui_button(40,  195, 110, 28, "Сохранить");
  ui_button(170, 195, 80, 28, "Назад");
}

static void backToSettings() {
  currentScreen = SCREEN_SET;
  settings_open();
}

void timeinput_touch(int x, int y) {
  bool minus = (x >= 150 && x <= 184);
  bool plus  = (x >= 236 && x <= 270);
  int step = plus ? 1 : -1;
  if (minus || plus) {
    if (y >= 40 && y <= 70) {
      int t = eh * 60 + em + step * 5;
      if (t < 0) t += 1440; if (t >= 1440) t -= 1440;
      eh = t / 60; em = t % 60;
    } else if (y >= 75 && y <= 105) {
      ed += step; if (ed < 1) ed = 31; if (ed > 31) ed = 1;
    } else if (y >= 110 && y <= 140) {
      emo += step; if (emo < 1) emo = 12; if (emo > 12) emo = 1;
    } else if (y >= 145 && y <= 175) {
      ey += step; if (ey < 2020) ey = 2099; if (ey > 2099) ey = 2020;
    }
    timeinput_draw();
    return;
  }
  if (x >= 40 && x <= 150 && y >= 195 && y <= 223) {
    clock_set(eh, em);
    clock_setDate(ed, emo, ey);
    backToSettings();
    return;
  }
  if (x >= 170 && x <= 250 && y >= 195 && y <= 223) {
    backToSettings();
    return;
  }
}