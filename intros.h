#ifndef INTROS_H
#define INTROS_H

#include <Arduino.h>

// Проверка: нужно ли показать инструкцию
bool intro_needed(bool flag);

// Рисование инструкций
void intro_quote_draw();
void intro_day_draw();
void intro_breathe_draw();
void intro_remind_draw();
void intro_mood_draw();

// Обработка тапа (возвращает true если инструкция закрыта)
bool intro_quote_touch(int x, int y);
bool intro_day_touch(int x, int y);
bool intro_breathe_touch(int x, int y);
bool intro_remind_touch(int x, int y);
bool intro_mood_touch(int x, int y);

#endif