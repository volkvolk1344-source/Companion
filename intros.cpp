#include <Arduino.h>
#include <TFT_eSPI.h>
#include "intros.h"
#include "settings.h"
#include "config.h"
#include "ui.h"
#include "font.h"

extern TFT_eSPI tft;

bool intro_needed(bool flag) {
  return !flag;
}

// ============ ЦИТАТА ============
void intro_quote_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Цитата");
  ftext("Цитата", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Цитата поддержки",
    "открывается кнопкой",
    "\"Цитата\" в меню.",
    "",
    "Держится 15 секунд.",
    "",
    "Тап по экрану —",
    "вернуться раньше."
  };

  int y = 50;
  for (int i = 0; i < 8; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 14;
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

bool intro_quote_touch(int x, int y) {
  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.quoteIntroSeen = true;
    settings_save();
    return true;
  }
  return false;
}

// ============ ДЕНЬ ============
void intro_day_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("День");
  ftext("День", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Зелёная полоса —",
    "прогресс раб. дня.",
    "",
    "Ряд +1м...+1ч —",
    "продлить раб. день.",
    "",
    "Ряд +1...+60 —",
    "таймер задачи.",
    "",
    "\"Сделала!\" — закрыть",
    "задачу, +1 к счётчику."
  };

  int y = 42;
  for (int i = 0; i < 11; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 13;
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

bool intro_day_touch(int x, int y) {
  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.dayIntroSeen = true;
    settings_save();
    return true;
  }
  return false;
}

// ============ ДЫШИ ============
void intro_breathe_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Дыши");
  ftext("Дыши", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Техника дыхания",
    "4-7-8 для снятия",
    "тревоги.",
    "",
    "Тап по квадрату —",
    "начать.",
    "",
    "Растёт — вдох 4с",
    "Стоит — 7с",
    "Сжимается — выдох 8с",
    "",
    "Тап ещё раз —",
    "остановить."
  };

  int y = 40;
  for (int i = 0; i < 13; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 12;
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

bool intro_breathe_touch(int x, int y) {
  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.breatheIntroSeen = true;
    settings_save();
    return true;
  }
  return false;
}

// ============ НАПОМИНАНИЯ ============
void intro_remind_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Напоминания");
  ftext("Напоминания", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Настройка напоминаний:",
    "",
    "Вода — каждый час",
    "Еда — каждые 4 часа",
    "Разминка — 90 мин",
    "Глаза — 45 мин",
    "",
    "Кнопки -/+ меняют",
    "интервал.",
    "",
    "Зелёный квадрат —",
    "вкл/выкл."
  };

  int y = 40;
  for (int i = 0; i < 12; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 12;
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

bool intro_remind_touch(int x, int y) {
  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.remindIntroSeen = true;
    settings_save();
    return true;
  }
  return false;
}

// ============ НАСТРОЕНИЕ ============
void intro_mood_draw() {
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT);
  int w = fwidth("Как я?");
  ftext("Как я?", 160 - w / 2, 20);

  fcolor(COLOR_TEXT);
  const char* lines[] = {
    "Отметь состояние:",
    "",
    "бирюза — отлично",
    "зелёный — хорошо",
    "жёлтый — норм",
    "оранж — устала",
    "красный — плохо",
    "фиолет — тревога",
    "",
    "Сохраняется",
    "в памяти."
  };

  int y = 40;
  for (int i = 0; i < 11; i++) {
    if (strlen(lines[i]) == 0) { y += 6; continue; }
    w = fwidth(lines[i]);
    ftext(lines[i], 160 - w / 2, y);
    y += 12;
  }

  ui_button(110, 200, 100, 30, "Понятно");
}

bool intro_mood_touch(int x, int y) {
  if (x >= 110 && x <= 210 && y >= 200 && y <= 230) {
    cfg.moodIntroSeen = true;
    settings_save();
    return true;
  }
  return false;
}