#ifndef CAL_H
#define CAL_H
#include <Arduino.h>
void cal_open();
void cal_draw();
void cal_touch(int x, int y);
void cal_logMood(int mood);   // вызывается из mood.cpp при сохранении
#endif