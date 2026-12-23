#include <Arduino.h>
#include <TFT_eSPI.h>
#include "day.h"
#include "config.h"
#include "settings.h"
#include "ui.h"
#include "font.h"
#include "clock.h"
#include "pet.h"

extern TFT_eSPI tft;
extern int currentScreen;
extern void goMain();

static uint32_t taskEndMs = 0;
static int taskMin = 0;
static int lastShownSec = -1;
static int workOffsetMin = 0;
static int lastTaskW = 0;

static int todayIdx() { return (clock_weekdayNum() + 6) % 7; }
bool day_workOn() { return cfg.week[todayIdx()].on; }

int day_getWorkEndRemainingSec() {
  if (!clock_valid() || !day_workOn()) return 0;
  DaySchedule& d = cfg.week[todayIdx()];
  int end = (d.eh * 60 + d.em + workOffsetMin) * 60;
  int now = clock_totalMin() * 60 + clock_second();
  int left = end - now;
  return left > 0 ? left : 0;
}

void day_extendWork(int min) { workOffsetMin += min; }
void day_resetWork() { workOffsetMin = 0; }

static void drawBar(int x, int y, int w, int h, float frac, uint16_t col) {
  tft.drawRect(x, y, w, h, COLOR_DIM);
  int fill = (int)(w * frac);
  if (fill > 0) tft.fillRect(x, y, fill, h, col);
}

static const int BX[6] = { 8, 58, 108, 158, 208, 258 };

void day_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT); ftext("Рабочий день", 16, 24);
  DaySchedule& d = cfg.week[todayIdx()];
  if (clock_valid() && day_workOn()) {
    int start = d.sh * 60 + d.sm;
    int end = d.eh * 60 + d.em + workOffsetMin;
    int now = clock_totalMin();
    float frac = 0;
    if (end > start) { frac = (float)(now - start) / (end - start); if (frac < 0) frac = 0; if (frac > 1) frac = 1; }
    drawBar(16, 40, SCREEN_WIDTH - 32, 14, frac, COLOR_OK);
    char b[24]; sprintf(b, "%02d:%02d - %02d:%02d", d.sh, d.sm, (end / 60) % 24, end % 60);
    fcolor(COLOR_TEXT); ftext(b, 16, 66);
    const char* ext[6] = { "+1м", "+5м", "+15м", "+30м", "+1ч", "Сбр" };
    for (int i = 0; i < 6; i++) ui_button(BX[i], 82, 48, 24, ext[i]);
  } else {
    fcolor(COLOR_DIM); ftext("Выходной", 16, 66);
  }
  fcolor(COLOR_ACCENT); ftext("Задача", 16, 120);
  if (taskEndMs > 0) {
    int32_t left = (int32_t)(taskEndMs - millis()) / 1000; if (left < 0) left = 0;
    lastShownSec = left;
    char b[10]; sprintf(b, "%d:%02d", left / 60, left % 60);
    fcolor(COLOR_TEXT); ftext(b, 120, 120);
    lastTaskW = fwidth(b);
    int total = taskMin * 60; float frac = (float)(total - left) / total;
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    drawBar(16, 132, SCREEN_WIDTH - 32, 10, frac, COLOR_WARN);
  } else {
    lastShownSec = -1; lastTaskW = 0;
    fcolor(COLOR_DIM); ftext("Не запущена", 120, 120);
  }
  const char* tk[6] = { "+1", "+5", "+15", "+30", "+60", "Сбр" };
  for (int i = 0; i < 6; i++) ui_button(BX[i], 150, 48, 24, tk[i]);
  ui_button(16, 182, 140, 26, "Сделала!");
  ui_button(170, 182, 70, 26, "Назад");
}

void day_tick() {
  if (taskEndMs == 0) return;
  int32_t left = (int32_t)(taskEndMs - millis()) / 1000; if (left < 0) left = 0;
  if (left != lastShownSec) {
    lastShownSec = left;
    char b[10]; sprintf(b, "%d:%02d", left / 60, left % 60);
    int w = fwidth(b);
    tft.fillRect(120, 111, lastTaskW > 0 ? lastTaskW : w, 12, COLOR_BG);
    fcolor(COLOR_TEXT); ftext(b, 120, 120);
    lastTaskW = w;
    int total = taskMin * 60; float frac = (float)(total - left) / total;
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    drawBar(16, 132, SCREEN_WIDTH - 32, 10, frac, COLOR_WARN);
  }
}

static void beepDone() {
#if BUZZER_PIN >= 0
  pinMode(BUZZER_PIN, OUTPUT);
  tone(BUZZER_PIN, 2000, 120);
  delay(140);
  tone(BUZZER_PIN, 2600, 160);
#endif
}

// ===== БЕЛЫЙ экран празднования =====
void day_doneDraw() {
  tft.fillScreen(0xFFFF);
  tft.drawRect(4, 4, SCREEN_WIDTH - 8, SCREEN_HEIGHT - 8, COLOR_OK);
  fcolor(COLOR_OK);
  int w = fwidth("Задача готова!");
  ftext("Задача готова!", 160 - w / 2, 40);
  pet_drawSmall(112, 70, 3, 0xFFFF);          // по центру: (320-96)/2 = 112
  char b[24]; sprintf(b, "Готово: %d", cfg.tasksDone);
  fcolor(COLOR_BG);
  w = fwidth(b); ftext(b, 160 - w / 2, 180);
  fcolor(COLOR_DIM);
  w = fwidth("Тап - назад");
  ftext("Тап - назад", 160 - w / 2, 215);
  beepDone();
}

void day_doneTick() {
  static uint32_t last = 0;
  if (millis() - last > 400) {
    last = millis();
    int dy = ((millis() / 400) % 2) ? -4 : 0;
    tft.fillRect(108, 62, 104, 102, 0xFFFF);  // стираем ВЕСЬ диапазон прыжка — шлейфов нет
    pet_drawSmall(112, 70 + dy, 3, 0xFFFF);
  }
}

void day_doneTouch(int x, int y) { goMain(); }

void day_checkCompletion() {
  if (taskEndMs == 0) return;
  if (millis() >= taskEndMs) {
    taskEndMs = 0; taskMin = 0; lastShownSec = -1;
    cfg.tasksDone++;
    settings_save();
    pet_setHappy(3000);
    currentScreen = SCREEN_DONE;
    day_doneDraw();
  }
}

void day_touch(int x, int y) {
  if (day_workOn() && y >= 82 && y <= 106) {
    for (int i = 0; i < 6; i++) {
      if (x >= BX[i] && x <= BX[i] + 48) {
        if (i == 0) day_extendWork(1);
        else if (i == 1) day_extendWork(5);
        else if (i == 2) day_extendWork(15);
        else if (i == 3) day_extendWork(30);
        else if (i == 4) day_extendWork(60);
        else day_resetWork();
        day_draw(); return;
      }
    }
  }
  if (y >= 150 && y <= 174) {
    for (int i = 0; i < 6; i++) {
      if (x >= BX[i] && x <= BX[i] + 48) {
        if (i == 0) taskMin += 1;
        else if (i == 1) taskMin += 5;
        else if (i == 2) taskMin += 15;
        else if (i == 3) taskMin += 30;
        else if (i == 4) taskMin += 60;
        else { taskMin = 0; taskEndMs = 0; }
        if (i < 5) taskEndMs = millis() + taskMin * 60000UL;
        lastShownSec = -1; day_draw(); return;
      }
    }
  }
  if (x >= 16 && x <= 156 && y >= 182 && y <= 208) {
    cfg.tasksDone++; settings_save();
    pet_setHappy(2000);
    currentScreen = SCREEN_DONE;
    day_doneDraw();
    return;
  }
  if (x >= 170 && x <= 240 && y >= 182 && y <= 208) goMain();
}

int day_getRemainingSec() {
  if (taskEndMs == 0) return 0;
  int32_t left = (int32_t)(taskEndMs - millis()) / 1000;
  return left > 0 ? left : 0;
}
bool day_taskActive() { return taskEndMs > 0; }