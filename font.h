#ifndef FONT_H
#define FONT_H

#include <Arduino.h>

void font_init();
void fcolor(uint16_t c);
void ftext(const char* s, int x, int y);   // y = базовая линия
int  fwidth(const char* s);
void fsetScale(int s);                     // 1 = мелко, 2 = крупно

#endif