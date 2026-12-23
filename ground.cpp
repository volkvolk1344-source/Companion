#include <Arduino.h>
#include <TFT_eSPI.h>
#include "ground.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "settings.h"

extern TFT_eSPI tft;

static int step = 0;

static const char* stepTitle[5] = {
  "Шаг 1 / 5",
  "Шаг 2 / 5",
  "Шаг 3 / 5",
  "Шаг 4 / 5",
  "Шаг 5 / 5"
};

static const char* stepLine1[5] = {
  "5 вещей,",
  "4 вещи,",
  "3 звука,",
  "2 запаха,",
  "1 вещь,"
};

static const char* stepLine2[5] = {
  "которые",
  "которые можешь",
  "которые",
  "которые",
  "которую можешь"
};

static const char* stepLine3[5] = {
  "ВИДИШЬ",
  "ПОТРОГАТЬ",
  "СЛЫШИШЬ",
  "ЧУВСТВУЕШЬ",
  "ПОПРОБОВАТЬ"
};

// ============ ЭКРАН ИНСТРУКЦИИ ============
void ground_intro_draw() {
  tft.fillScreen(COLOR_BG);

  fcolor(COLOR_ACCENT);
  int w = fwidth("Техника 5-4-3-2-1");
  ftext("Техника 5-4-3-2-1", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Это упражнение помогает",
    "при тревоге и стрессе.",
    "",
    "Назови вслух или про себя:",
    "",
    "5 вещей, которые ВИДИШЬ",
    "4 вещи, которые можешь",
    "   ПОТРОГАТЬ",
    "3 звука, которые СЛЫШИШЬ",
    "2 запаха, которые ЧУВСТВУЕШЬ",
    "1 вещь, которую можешь",
    "   ПОПРОБОВАТЬ",
    "",
    "Двигайся в своём темпе."
  };

  int y = 40;
  for (int i = 0; i < 14; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }  // было 8
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 12;  // было 14
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

void ground_intro_touch(int x, int y) {
  extern void goMain();

  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.groundIntroSeen = true;
    settings_save();
    step = 0;
    ground_draw();  // теперь покажет упражнение
  }
}

// ============ ЭКРАН УПРАЖНЕНИЯ ============
void ground_draw() {
  // Если инструкция ещё не показана — показываем её
  if (!cfg.groundIntroSeen) {
    ground_intro_draw();
    return;
  }

  tft.fillScreen(COLOR_BG);

  fcolor(COLOR_ACCENT);
  int w = fwidth(stepTitle[step]);
  ftext(stepTitle[step], 160 - w / 2, 30);

  fcolor(COLOR_TEXT);
  w = fwidth(stepLine1[step]);
  ftext(stepLine1[step], 160 - w / 2, 80);
  w = fwidth(stepLine2[step]);
  ftext(stepLine2[step], 160 - w / 2, 100);
  w = fwidth(stepLine3[step]);
  ftext(stepLine3[step], 160 - w / 2, 120);

  // Прогресс-бар шагов
  for (int i = 0; i < 5; i++) {
    int bx = 40 + i * 50;
    tft.fillRect(bx, 160, 40, 8, i <= step ? COLOR_OK : COLOR_DIM);
  }

  // Кнопка
  if (step < 4) {
    ui_button(130, 190, 60, 30, "Дальше");
  } else {
    ui_button(110, 190, 100, 30, "Готово");
  }
}

void ground_touch(int x, int y) {
  extern void goMain();

  // Если инструкция ещё не показана — обрабатываем её
  if (!cfg.groundIntroSeen) {
    ground_intro_touch(x, y);
    return;
  }

  if (y >= 190 && y <= 220) {
    if (step < 4) {
      step++;
    } else {
      step = 0;
      goMain();
      return;
    }
    ground_draw();
  }
}