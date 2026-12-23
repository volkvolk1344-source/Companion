#ifndef REMIND_H
#define REMIND_H

#include <Arduino.h>

void remind_tick();                 // проверять в loop
void remind_drawAlert(int idx);
void remind_drawEdit();
void remind_touchAlert(int idx, int x, int y);
void remind_touchEdit(int x, int y);

#endif