#ifndef NIGHT_H
#define NIGHT_H
#include <Arduino.h>
void night_draw();
void night_touch(int x, int y);
bool night_doneToday();
void stats_draw();
void stats_touch(int x, int y);
void night_resetBaseline();   // после сброса счётчика задач
#endif