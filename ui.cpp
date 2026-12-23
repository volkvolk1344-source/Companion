#include "ui.h"
#include "font.h"
#include "pet.h"
#include "clock.h"
#include "settings.h"
#include "day.h"

#define TFT_GRAY 0x8410
#define COL_BTN_BG 0x3A09

void ui_init(){ tft.fillScreen(COLOR_BG); }

void ui_button(int x,int y,int w,int h,const char* label){
  tft.fillRect(x,y,w,h,COL_BTN_BG);
  tft.drawRect(x,y,w,h,COLOR_ACCENT);
  fcolor(COLOR_TEXT);
  int tw=fwidth(label);
  int tx=x+(w-tw)/2;
  if(tx<x+2)tx=x+2;
  if(tx+tw>x+w-2)tx=x+w-tw-2;
  ftext(label,tx,y+h/2+4);
}
// иконки статуса в верхнем баре: Wi-Fi слева, обновление справа от времени
// иконки статуса: под именем волка, слева (Wi-Fi + стрелка обновления в ряд)
void ui_updateStatusIcons(){
  // Wi-Fi (12x12 в позиции 4,26)
  tft.fillRect(4,26,12,12,COLOR_BG);
  bool on=wifi_connected();
  uint16_t c= on?COLOR_OK:COLOR_DIM;
  tft.fillRect(8,35,2,2,c);     // точка
  tft.fillRect(6,32,6,2,c);     // малая дуга
  tft.fillRect(4,29,10,2,c);    // большая дуга
  // стрелка обновления (12x12 в позиции 18,26)
  tft.fillRect(18,26,12,12,COLOR_BG);
  if(settings_updateAvailable()){
    tft.fillRect(22,27,2,5,COLOR_ACCENT);   // ствол
    tft.fillRect(20,32,6,2,COLOR_ACCENT);   // крылья
    tft.fillRect(21,34,4,2,COLOR_ACCENT);
    tft.fillRect(22,36,2,2,COLOR_ACCENT);   // остриё
  }
}

void ui_updateTopBar(){
  tft.fillRect(0,0,SCREEN_WIDTH,24,0x0000);
  fcolor(COLOR_TEXT); ftext(cfg.name,8,16);
  char tb[10];
  if(clock_valid()) sprintf(tb,"%02d:%02d",clock_hour(),clock_min());
  else sprintf(tb,"--:--");
  fcolor(COLOR_ACCENT); ftext(tb,140,16);
  char db[20];
  sprintf(db,"%s %02d.%02d.%04d",clock_weekday(),clock_day(),clock_month(),clock_year());
  int w=fwidth(db);
  fcolor(COLOR_TEXT); ftext(db,320-w-4,16);
  ui_updateStatusIcons();  // ← добавлено
}

void ui_updateTopBarTime(){
  char tb[10];
  if(clock_valid()) sprintf(tb,"%02d:%02d",clock_hour(),clock_min());
  else sprintf(tb,"--:--");
  tft.fillRect(140,7,44,12,COLOR_BG);
  fcolor(COLOR_ACCENT); ftext(tb,140,16);
  char db[20];
  sprintf(db,"%s %02d.%02d.%04d",clock_weekday(),clock_day(),clock_month(),clock_year());
  int w=fwidth(db);
  int x=320-w-4;
  tft.fillRect(x,7,112,12,COLOR_BG);
  fcolor(COLOR_TEXT); ftext(db,x,16);
}

static void fmtHMS(char* b,int sec){
  sprintf(b,"%02d:%02d:%02d",sec/3600,(sec%3600)/60,sec%60);
}

static void drawCellFrame(int tx,int ty){
  tft.fillRect(tx,ty,BTN_W,BTN_H,COLOR_BG);
  tft.drawRect(tx,ty,BTN_W,BTN_H,COLOR_DIM);
}

static void drawCellTexts(int tx,int ty){
  char b[24];
  int wr=day_getWorkEndRemainingSec();
  tft.fillRect(tx+2,ty+2,BTN_W-4,BTN_H-4,COLOR_BG);
  if(wr>0){ fmtHMS(b,wr); fcolor(COLOR_ACCENT); ftext(b,tx+4,ty+12); }
  else { sprintf(b,"Готово:%d",cfg.tasksDone); fcolor(COLOR_OK); ftext(b,tx+4,ty+12); }
  if(day_taskActive()){ fmtHMS(b,day_getRemainingSec()); fcolor(COLOR_WARN); ftext(b,tx+4,ty+26); }
  else if(wr>0){ sprintf(b,"Готово:%d",cfg.tasksDone); fcolor(COLOR_OK); ftext(b,tx+4,ty+26); }
}

void ui_updateTaskTimer(){ drawCellTexts(236,BTN_Y2); }

void ui_drawMainScreen(){
  tft.fillScreen(COLOR_BG);
  ui_updateTopBar();
  pet_drawNow();
  const char* labels[7]={"Цитата","День","Дыши","Опора","Как я?","Напомин.","Настройки"};
  const int xs[4]={2,80,158,236};
  const int ys[2]={BTN_Y1,BTN_Y2};
  for(int i=0;i<7;i++) ui_button(xs[i%4],ys[i/4],BTN_W,BTN_H,labels[i]);
  drawCellFrame(xs[3],ys[1]);
  drawCellTexts(xs[3],ys[1]);
}

void ui_drawMainScreenMinimal(){
  tft.fillScreen(COLOR_BG);
  ui_updateTopBar();
  pet_drawNow();
  drawCellFrame(236,208);
  drawCellTexts(236,208);
  tft.fillRect(8,208,30,30,COL_BTN_BG);
  tft.drawRect(8,208,30,30,COLOR_ACCENT);
  for(int i=0;i<3;i++) tft.fillRect(13,213+i*6,20,3,COLOR_TEXT);
}

void ui_showMenu(){
  const char* labels[7]={"Цитата","День","Дыши","Опора","Как я?","Напомин.","Настройки"};
  const int xs[4]={2,80,158,236};
  const int ys[2]={BTN_Y1,BTN_Y2};
  for(int i=0;i<7;i++) ui_button(xs[i%4],ys[i/4],BTN_W,BTN_H,labels[i]);
  drawCellFrame(xs[3],ys[1]);
  drawCellTexts(xs[3],ys[1]);
}

void ui_hideMenu(){
  pet_drawNow();
  tft.fillRect(0,170,80,32,COLOR_BG);
  tft.fillRect(240,170,80,32,COLOR_BG);
  tft.fillRect(0,202,320,38,COLOR_BG);
  drawCellFrame(236,208);
  drawCellTexts(236,208);
  tft.fillRect(8,208,30,30,COL_BTN_BG);
  tft.drawRect(8,208,30,30,COLOR_ACCENT);
  for(int i=0;i<3;i++) tft.fillRect(13,213+i*6,20,3,COLOR_TEXT);
}

// Цитата: без заголовка, текст x2 по центру, мини-волк справа внизу
void ui_drawQuoteScreen(const char* quote) {
  const int SW = 140, SH = 58;
  static uint16_t zbuf[SW * SH];

  // 1) текст 1x в левом верхнем углу
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_TEXT);
  int y = 2;
  int maxWidth = SW - 4;
  String text = String(quote), line = "";
  int pos = 0, len = text.length();
  while (pos < len && y < SH - 10) {
    String word = "";
    while (pos < len && text[pos] != ' ') { word += text[pos]; pos++; }
    if (pos < len) pos++;
    String test = line.length() ? line + " " + word : word;
    if (fwidth(test.c_str()) > maxWidth && line.length()) {
      ftext(line.c_str(), 2, y + 8);
      y += 11;
      line = word;
    } else line = test;
  }
  if (line.length() && y < SH - 10) { ftext(line.c_str(), 2, y + 8); y += 11; }
  int usedH = y + 2;
  if (usedH > SH) usedH = SH;
  tft.readRect(0, 0, SW, usedH, zbuf);

  // 2) чистый экран + двойная рамка
  tft.fillScreen(COLOR_BG);
  tft.drawRect(8, 8, SCREEN_WIDTH - 16, SCREEN_HEIGHT - 16, COLOR_ACCENT);
  tft.drawRect(12, 12, SCREEN_WIDTH - 24, SCREEN_HEIGHT - 24, COLOR_ACCENT);

  // 3) текст x2 по центру (без заголовка — начинаем выше)
  int dx = (SCREEN_WIDTH - SW * 2) / 2;
  int dy = 28;
  for (int sy = 0; sy < usedH; sy++)
    for (int sx = 0; sx < SW; sx++) {
      uint16_t c = zbuf[sy * SW + sx];
      if (c != COLOR_BG) tft.fillRect(dx + sx * 2, dy + sy * 2, 2, 2, c);
    }

  // 4) маленький волчонок в правом нижнем углу рамки
  pet_drawSmall(238, 162, 2);

  fcolor(TFT_GRAY);
  int w = fwidth("Тап - вернуться");
  ftext("Тап - вернуться", 160 - w / 2, 216);
}