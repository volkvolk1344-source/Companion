#ifndef UI_H
#define UI_H
#include <TFT_eSPI.h>
#include "config.h"
#include "wifimgr.h"
extern TFT_eSPI tft;
void ui_init();
void ui_button(int x,int y,int w,int h,const char* label);
void ui_drawMainScreen();
void ui_drawMainScreenMinimal();
void ui_showMenu();          // открыть меню БЕЗ мигания
void ui_hideMenu();          // закрыть меню БЕЗ мигания
void ui_updateTopBarTime();  // обновить только часы/дату (без стирания всей панели)
void ui_drawQuoteScreen(const char* quote);
void ui_updateTaskTimer();
void ui_updateTopBar();
void ui_updateStatusIcons();
#endif