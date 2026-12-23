#ifndef CLOCK_H
#define CLOCK_H
#include <Arduino.h>
void clock_init();
void clock_set(int h, int m);
void clock_setDate(int d, int mo, int y);
void clock_setFromEpoch(uint32_t e);
int clock_hour();
int clock_min();
int clock_second();
int clock_totalMin();
bool clock_valid();
void clock_syncFromRTC();
int clock_day();
int clock_month();
int clock_year();
int clock_weekdayNum();  // 0=Вс .. 6=Сб
const char* clock_weekday();
#endif