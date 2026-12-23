#include <Arduino.h>
#include <LittleFS.h>
#include <TFT_eSPI.h>
#include "night.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "clock.h"
#include "settings.h"

extern TFT_eSPI tft;
extern int currentScreen;
extern void goMain();

struct WeekData {
  uint16_t lastDayKey;
  uint16_t lastTasks;
  int8_t mood[7];
  uint16_t tasks[7];
};
static WeekData wk;
static bool loaded = false;

static uint16_t dayKey() { return clock_day() + clock_month() * 32; }
static int weekIdx() { return (clock_weekdayNum() + 6) % 7; }

static void load() {
  if (loaded) return;
  loaded = true;
  wk.lastDayKey = 0;
  wk.lastTasks = 0;
  for (int i = 0; i < 7; i++) { wk.mood[i] = -1; wk.tasks[i] = 0; }
  if (LittleFS.begin()) {
    File f = LittleFS.open("/week.bin", "r");
    if (f) { f.readBytes((char*)&wk, sizeof(wk)); f.close(); }
  }
}

static void save() {
  if (!LittleFS.begin()) return;
  File f = LittleFS.open("/week.bin", "w");
  if (f) { f.write((uint8_t*)&wk, sizeof(wk)); f.close(); }
}

bool night_doneToday() {
  load();
  return wk.lastDayKey == dayKey();
}

void night_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Как прошёл день?");
  ftext("Как прошёл день?", 160 - w / 2, 30);
  ui_button(60, 50, 200, 40, "Хорошо");
  ui_button(60, 100, 200, 40, "Нормально");
  ui_button(60, 150, 200, 40, "Тяжело");
  fcolor(COLOR_DIM);
  w = fwidth("Выбери, чтобы продолжить");
  ftext("Выбери, чтобы продолжить", 160 - w / 2, 220);
}

void night_touch(int x, int y) {
  int choice = -1;
  if (x >= 60 && x <= 260) {
    if (y >= 50 && y <= 90) choice = 0;
    else if (y >= 100 && y <= 140) choice = 1;
    else if (y >= 150 && y <= 190) choice = 2;
  }
  if (choice < 0) return;
  load();
  int idx = weekIdx();
  wk.mood[idx] = choice;
  int delta = (int)cfg.tasksDone - (int)wk.lastTasks;
  if (delta < 0) delta = 0;
  wk.tasks[idx] = delta;
  wk.lastTasks = cfg.tasksDone;
  wk.lastDayKey = dayKey();
  save();
  if (clock_weekdayNum() == 0) {
    currentScreen = SCREEN_STATS;
    stats_draw();
  } else {
    goMain();
  }
}

void stats_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Итоги недели");
  ftext("Итоги недели", 160 - w / 2, 24);
  const char* days[7] = { "Пн","Вт","Ср","Чт","Пт","Сб","Вс" };
  const char* sym[3] = { "+", "o", "-" };
  uint16_t cols[3] = { COLOR_OK, COLOR_ACCENT, COLOR_WARN };
  load();
  int total = 0;
  for (int i = 0; i < 7; i++) {
    int y = 44 + i * 20;
    fcolor(COLOR_TEXT);
    ftext(days[i], 40, y);
    if (wk.mood[i] >= 0 && wk.mood[i] <= 2) {
      fcolor(cols[wk.mood[i]]);
      ftext(sym[wk.mood[i]], 100, y);
    } else {
      fcolor(COLOR_DIM);
      ftext(".", 100, y);
    }
    char buf[8];
    sprintf(buf, "%d", wk.tasks[i]);
    fcolor(COLOR_TEXT);
    ftext(buf, 160, y);
    total += wk.tasks[i];
  }
  fcolor(COLOR_DIM);
  ftext("настроение / задачи", 40, 190);
  char buf[24];
  sprintf(buf, "Всего: %d", total);
  fcolor(COLOR_OK);
  ftext(buf, 220, 190);
  ui_button(130, 205, 60, 28, "Назад");
}

void stats_touch(int x, int y) {
  if (x >= 130 && x <= 190 && y >= 205 && y <= 233) goMain();
}

void night_resetBaseline() {
  load();
  wk.lastTasks = cfg.tasksDone;
  save();
}