#ifndef TOUCH_H
#define TOUCH_H

#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"

// Отдельная SPI-шина для тача (дисплей занимает VSPI)
extern SPIClass touchSPI;
extern XPT2046_Touchscreen ts;

struct TouchPoint {
  int x;
  int y;
  bool pressed;
};

void touch_init();
TouchPoint touch_getPoint();
bool touch_inRect(TouchPoint p, int x, int y, int w, int h);
bool touch_inCircle(TouchPoint p, int cx, int cy, int radius);

#endif