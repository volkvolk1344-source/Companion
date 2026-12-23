#include <Arduino.h>
#include "touch.h"

// Создаём ОТДЕЛЬНУЮ шину HSPI для тача
SPIClass touchSPI(HSPI);

XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);

void touch_init() {
  // Инициализируем SPI именно на пинах тача: SCK, MISO, MOSI, CS
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchSPI);   // ← передаём нашу шину!
  ts.setRotation(1);
  Serial.println("Touch initialized on HSPI (pins 25/39/32/33)");
}

TouchPoint touch_getPoint() {
  TouchPoint result = {0, 0, false};
  
  if (ts.tirqTouched() && ts.touched()) {
    TS_Point p = ts.getPoint();
    
    // ОТЛАДКА: сырые значения АЦП (должны быть ~200..3800 при касании)
    Serial.printf("RAW: x=%d, y=%d\n", p.x, p.y);
    
    // Защита от мусора: сырые значения АЦП 12 бит = 0..4095
    if (p.x <= 0 || p.x >= 4095 || p.y <= 0 || p.y >= 4095) {
      return result;  // это мусор, игнорируем
    }
    
    result.x = map(p.x, TS_MINX, TS_MAXX, 0, SCREEN_WIDTH);
    result.y = map(p.y, TS_MINY, TS_MAXY, 0, SCREEN_HEIGHT);
    
    // Ограничиваем диапазон
    result.x = constrain(result.x, 0, SCREEN_WIDTH - 1);
    result.y = constrain(result.y, 0, SCREEN_HEIGHT - 1);
    result.pressed = true;
  }
  
  return result;
}

bool touch_inRect(TouchPoint p, int x, int y, int w, int h) {
  if (!p.pressed) return false;
  return (p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h);
}

bool touch_inCircle(TouchPoint p, int cx, int cy, int radius) {
  if (!p.pressed) return false;
  int dx = p.x - cx;
  int dy = p.y - cy;
  return (dx * dx + dy * dy) <= (radius * radius);
}