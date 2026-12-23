#ifndef PET_H
#define PET_H
#include <Arduino.h>
#define PET_IDLE  0
#define PET_BLINK 1
#define PET_HAPPY 2
#define PET_ALERT 3
#define PET_SLEEP 4
void pet_init(int x, int y, int scale);
void pet_loop();
void pet_setHappy(uint32_t ms);
void pet_setAlert(uint32_t ms);
void pet_drawNow();
void pet_tapReaction();
void pet_drawSmall(int x, int y, int scale, uint16_t bg = 0x0000);
#endif