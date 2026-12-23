#include <Arduino.h>
#include <TFT_eSPI.h>
#include "remind.h"
#include "settings.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "pet.h"

extern TFT_eSPI tft;

static const char* remName[4] = { "Вода", "Еда", "Разминка", "Глаза" };
static const char* remHint[4] = {
  "Попей воды",
  "Пора перекусить",
  "Встань и разомнись",
  "Отведи взгляд от экрана"
};

static const char* remIcon[4] = {
  ".OOOOOO."
  "O.WWWWO."
  "O.WWWWO."
  "O.WWWWO."
  "O.WWWWO."
  "O.WWWWO."
  ".OOOOOO."
  "........",
  "..O.O..."
  ".OOOOO.."
  "OWWWWWO."
  "OWWWWWO."
  "OWWWWWO."
  ".OOOOO.."
  "........"
  "........",
  "...OO..."
  "..OWWO.."
  ".OWWWWO."
  "...WW..."
  "...WW..."
  "...WW..."
  "........"
  "........",
  "........"
  ".OO.OO.."
  "OWWOWWO."
  "OWWOWWO."
  ".OO.OO.."
  "........"
  "........"
  "........"
};

static void drawIcon(const char* icon, int x, int y, int s) {
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      char ch = icon[r * 8 + c];
      uint16_t col;
      if (ch == 'O') col = COLOR_ACCENT;
      else if (ch == 'W') col = COLOR_TEXT;
      else continue;
      tft.fillRect(x + c * s, y + r * s, s, s, col);
    }
  }
}

void remind_tick() {
  for (int i = 0; i < 4; i++) {
    if (!cfg.rem[i].on) continue;
    uint32_t due = cfg.rem[i].last + (uint32_t)cfg.rem[i].interval * 60000UL;
    if (millis() >= due) {
      extern void goAlert(int idx);
      goAlert(i);
      return;
    }
  }
}

void remind_drawAlert(int idx) {
  tft.fillScreen(COLOR_BG);

  // Пульсирующая рамка
  static uint32_t lastBlink = 0;
  static bool blinkOn = true;
  if (millis() - lastBlink > 500) {
    blinkOn = !blinkOn;
    lastBlink = millis();
  }
  
  uint16_t frameColor = blinkOn ? COLOR_WARN : COLOR_BG;
  tft.drawRect(8, 8, SCREEN_WIDTH - 16, SCREEN_HEIGHT - 16, frameColor);
  tft.drawRect(12, 12, SCREEN_WIDTH - 24, SCREEN_HEIGHT - 24, frameColor);

  drawIcon(remIcon[idx], 136, 30, 6);

  fcolor(COLOR_WARN);
  int w = fwidth(remName[idx]);
  ftext(remName[idx], 160 - w / 2, 105);

  fcolor(COLOR_TEXT);
  w = fwidth(remHint[idx]);
  ftext(remHint[idx], 160 - w / 2, 128);

  ui_button(50, 170, 100, 40, "Готово");
  ui_button(180, 170, 100, 40, "Позже");
}

void remind_touchAlert(int idx, int x, int y) {
  extern void goMain();
  if (x >= 50 && x <= 150 && y >= 170 && y <= 210) {
    cfg.rem[idx].last = millis();
    settings_save();
    pet_setHappy(1500);
    goMain();
  } else if (x >= 180 && x <= 280 && y >= 170 && y <= 210) {
    cfg.rem[idx].last = millis() - ((uint32_t)cfg.rem[idx].interval - SNOOZE_MIN) * 60000UL;
    settings_save();
    goMain();
  }
}

static void drawRemRow(int i) {
  int y = 50 + i * 38;
  fcolor(cfg.rem[i].on ? COLOR_TEXT : COLOR_DIM);
  ftext(remName[i], 16, y + 20);

  ui_button(110, y, 30, 30, "-");
  ui_button(200, y, 30, 30, "+");

  char buf[5];
  sprintf(buf, "%3d", cfg.rem[i].interval);
  fcolor(COLOR_ACCENT);
  ftext(buf, 150, y + 20);
  ftext("м", 182, y + 20);

  tft.fillRect(250, y + 5, 20, 20, cfg.rem[i].on ? COLOR_OK : COLOR_DIM);
  tft.drawRect(250, y + 5, 20, 20, COLOR_TEXT);
}

void remind_drawEdit() {
  tft.fillScreen(COLOR_BG);

  fcolor(COLOR_ACCENT);
  ftext("Напоминания", 16, 24);

  for (int i = 0; i < 4; i++) drawRemRow(i);

  ui_button(130, 205, 60, 30, "Назад");
}

void remind_touchEdit(int x, int y) {
  extern void goMain();

  for (int i = 0; i < 4; i++) {
    int ry = 50 + i * 38;
    if (y >= ry && y <= ry + 30) {
      if (x >= 110 && x <= 140) {
        cfg.rem[i].interval -= 5;
        if (cfg.rem[i].interval < 10) cfg.rem[i].interval = 10;
        settings_save(); remind_drawEdit(); return;
      }
      if (x >= 200 && x <= 230) {
        cfg.rem[i].interval += 5;
        if (cfg.rem[i].interval > 480) cfg.rem[i].interval = 480;
        settings_save(); remind_drawEdit(); return;
      }
      if (x >= 250 && x <= 270) {
        cfg.rem[i].on = !cfg.rem[i].on;
        cfg.rem[i].last = millis();
        settings_save(); remind_drawEdit(); return;
      }
    }
  }

  if (x >= 130 && x <= 190 && y >= 205 && y <= 235) goMain();
}