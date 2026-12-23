#ifndef DAY_H
#define DAY_H
#include <Arduino.h>
void day_draw();
void day_touch(int x, int y);
void day_tick();
void day_checkCompletion();
int  day_getRemainingSec();
bool day_taskActive();
int  day_getWorkEndRemainingSec();
bool day_workOn();
void day_extendWork(int min);
void day_resetWork();
// экран празднования завершения задачи
void day_doneDraw();
void day_doneTick();
void day_doneTouch(int x, int y);
#endif