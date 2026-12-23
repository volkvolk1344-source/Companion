#include <Arduino.h>
#include <LittleFS.h>
#include <TFT_eSPI.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "settings.h"
#include "config.h"
#include "ui.h"
#include "font.h"
#include "clock.h"
#include "timeinput.h"
#include "myquotes.h"
#include "wifimgr.h"
#include "night.h"

extern TFT_eSPI tft;
extern int currentScreen;

Settings cfg;
const char* dowNames[7] = { "Пн","Вт","Ср","Чт","Пт","Сб","Вс" };

static int page = 0;
static int prevPage = 0;
static int editDay = 0;
static char qbuf[200];

static String releaseTags[20];
static String releaseUrls[20];
static int releaseCount = 0;
static int releasePage = 0;
static int releaseOffset = 0;
static bool releasesFetched = false;
static bool pendingFetch = false;
static int releasesError = 0;
static bool updateAvailable = false;
static bool bgPending = false;
static uint32_t lastBgCheck = 0;

static char* editBuf = nullptr;
static int editBufMax = 0;
static char inputBackup[128];
static int editKind = 0;

static char syncMsg[40] = "";
static char otaMsg[40] = "";

static String nets[16];
static int netN = 0;
static int scanOff = 0;

static bool kbLang=false, kbUpper=false, kbSym=false;

static const char* kbRuLow[5][8] = {
  {"й","ц","у","к","е","н","г","ш"},{"щ","з","х","ъ","ф","ы","в","а"},
  {"п","р","о","л","д","ж","э","ё"},{"я","ч","с","м","и","т","ь","б"},
  {"ю",",",".","!","?","-",":","_"}
};
static const char* kbRuUp[5][8] = {
  {"Й","Ц","У","К","Е","Н","Г","Ш"},{"Щ","З","Х","Ъ","Ф","Ы","В","А"},
  {"П","Р","О","Л","Д","Ж","Э","Ё"},{"Я","Ч","С","М","И","Т","Ь","Б"},
  {"Ю",",",".","!","?","-",":","_"}
};
static const char* kbEnLow[5][8] = {
  {"q","w","e","r","t","y","u","i"},{"o","p","a","s","d","f","g","h"},
  {"j","k","l","z","x","c","v","b"},{"n","m",",",".","!","?","-",":"},
  {"_","\"","'","(",")","/","\\","@"}
};
static const char* kbEnUp[5][8] = {
  {"Q","W","E","R","T","Y","U","I"},{"O","P","A","S","D","F","G","H"},
  {"J","K","L","Z","X","C","V","B"},{"N","M",",",".","!","?","-",":"},
  {"_","\"","'","(",")","/","\\","@"}
};
static const char* kbSymK[5][8] = {
  {"1","2","3","4","5","6","7","8"},{"9","0","-","_","=","+","<",">"},
  {"#","$","%","&","*","@","|","\\"},{"/",":",";","\"","'","`","~","^"},
  {"(",")","[","]","{","}","!","?"}
};
static const char* (*kbCur())[8] {
  if (kbSym) return kbSymK;
  if (kbLang) return kbUpper ? kbEnUp : kbEnLow;
  return kbUpper ? kbRuUp : kbRuLow;
}

// сравнение версий: a новее b? ("v1.0.2" vs "1.0.1")
static int verPart(const char* s, int idx){
  int v=0,ci=0;
  while(*s=='v'||*s=='V')s++;
  while(*s){
    if(*s=='.'){ if(ci==idx)break; ci++; s++; continue; }
    if(ci==idx && *s>='0' && *s<='9') v=v*10+(*s-'0');
    s++;
  }
  return v;
}
static bool versionNewer(const char* a, const char* b){
  for(int i=0;i<3;i++){
    int va=verPart(a,i), vb=verPart(b,i);
    if(va!=vb) return va>vb;
  }
  return false;
}
bool settings_updateAvailable(){ return updateAvailable; }

static void defaults() {
  cfg.magic = CFG_MAGIC;
  strcpy(cfg.name, "Волчонок");
  cfg.ssid[0]=0; cfg.pass[0]=0;
  strcpy(cfg.otaUrl,     "https://github.com/volkvolk1344-source/Companion/releases/download/v1.0.0/Companion.ino.bin");
  strcpy(cfg.otaPrevUrl, "https://github.com/volkvolk1344-source/Companion/releases/download/v1.0.0/Companion.ino.bin");
  for (int i=0;i<7;i++) {
    if (i<=3) cfg.week[i]={9,0,18,0,true};
    else if (i==4) cfg.week[i]={9,0,17,0,true};
    else cfg.week[i]={10,0,16,0,false};
  }
  cfg.rem[0]={true,60,0}; cfg.rem[1]={true,240,0}; cfg.rem[2]={true,90,0}; cfg.rem[3]={true,45,0};
  cfg.tasksDone=0;
  cfg.groundIntroSeen=false; cfg.quoteIntroSeen=false; cfg.dayIntroSeen=false;
  cfg.breatheIntroSeen=false; cfg.remindIntroSeen=false; cfg.moodIntroSeen=false;
}

void settings_load() {
  defaults();
  if (LittleFS.begin()) {
    File f=LittleFS.open("/cfg.bin","r");
    if (f) { Settings t; f.readBytes((char*)&t,sizeof(t)); f.close(); if (t.magic==CFG_MAGIC) cfg=t; }
  }
  wifi_store_load();
  for (int i=0;i<4;i++) cfg.rem[i].last=millis();
  settings_save();
}
void settings_save() {
  if (!LittleFS.begin()) return;
  File f=LittleFS.open("/cfg.bin","w");
  if (f) { f.write((uint8_t*)&cfg,sizeof(cfg)); f.close(); }
}
void settings_reset_intros() {
  cfg.groundIntroSeen=false; cfg.quoteIntroSeen=false; cfg.dayIntroSeen=false;
  cfg.breatheIntroSeen=false; cfg.remindIntroSeen=false; cfg.moodIntroSeen=false;
  settings_save();
}
void settings_open() { page=0; releasesFetched=false; releaseCount=0; releasesError=0; pendingFetch=false; releaseOffset=0; setup_draw(); }

static void bump(int*h,int*m,int step){ int t=*h*60+*m+step; if(t<0)t+=1440; if(t>=1440)t-=1440; *h=t/60; *m=t%60; }
static void rowTime(int y,const char*label,int h,int m){
  fcolor(COLOR_TEXT); ftext(label,16,y+16);
  ui_button(150,y,34,30,"-"); ui_button(236,y,34,30,"+");
  char b[10]; sprintf(b,"%02d:%02d",h,m);
  fcolor(COLOR_ACCENT); ftext(b,192,y+16);
}
static void bufBackspace(char* b){ int len=strlen(b); if(len<=0)return; if((uint8_t)b[len-1]>=0x80)len-=2; else len-=1; if(len<0)len=0; b[len]=0; }
static void bufAppend(char* b,int max,const char* ch){ int len=strlen(b); int add=strlen(ch); if(len+add>max)return; strcpy(b+len,ch); }
static void inputOpen(char* buf,int max,int back,int kind,bool startSym){
  editBuf=buf; editBufMax=max; strncpy(inputBackup,buf,127); inputBackup[127]=0;
  prevPage=back; editKind=kind; kbSym=startSym; page=8; setup_draw();
}
static void drawPreview(const char* src,int boxY){
  tft.fillRect(8,boxY,304,36,COLOR_BG); tft.drawRect(8,boxY,304,36,COLOR_ACCENT);
  char l1[40],l2[40],cur[40]; l1[0]=l2[0]=cur[0]=0;
  int ci=0,len=strlen(src);
  for(int i=0;i<=len;i++){ if(ci==36||i==len){cur[ci]=0; if(ci>0||i==len){strcpy(l1,l2);strcpy(l2,cur);} ci=0; if(i==len)break;} cur[ci++]=src[i]; }
  fcolor(COLOR_TEXT); ftext(l1,12,boxY+14); ftext(l2,12,boxY+28);
}
static void drawKeyboard(int keyY){
  const char* (*kb)[8]=kbCur();
  for(int r=0;r<5;r++) for(int c=0;c<8;c++) ui_button(4+c*39,keyY+r*22,37,20,kb[r][c]);
  int ay=keyY+5*22+4;
  ui_button(8,ay,96,22,kbLang?"eng":"рус");
  if(kbSym){ tft.fillRect(112,ay,96,22,0x3A09); tft.drawRect(112,ay,96,22,COLOR_DIM); fcolor(COLOR_DIM); ftext("---",144,ay+15); }
  else ui_button(112,ay,96,22,kbUpper?(kbLang?"ABC":"АБВ"):(kbLang?"abc":"абв"));
  ui_button(216,ay,96,22,kbSym?(kbLang?"abc":"абв"):"123");
  int by=ay+24;
  ui_button(8,by,70,22,"<-"); ui_button(82,by,110,22,"Пробел"); ui_button(196,by,120,22,"ОК");
}
static void drawQuotesPage(){
  fcolor(COLOR_ACCENT); ftext("Личные цитаты",16,20);
  char b[24]; sprintf(b,"Цитат: %d",myq_count());
  fcolor(COLOR_TEXT); ftext(b,16,50);
  ui_button(60,80,200,30,"Добавить"); ui_button(60,120,200,30,"Удалить последнюю"); ui_button(130,180,60,30,"Назад");
}
static void drawWifiPage(){
  fcolor(COLOR_ACCENT); ftext("Wi-Fi",16,20);
  if (wifi_connected()){ char ip[20]; wifi_ip(ip); fcolor(COLOR_OK); ftext(ip,16,48); }
  else { fcolor(COLOR_DIM); ftext("Не подключено",16,48); }
  ui_button(60,66,200,26,"Поиск сетей");
  ui_button(60,96,200,26,"Сохранённые");
  ui_button(60,126,200,26,"SSID");
  ui_button(60,156,200,26,"Пароль");
  ui_button(60,186,200,26,"Подключиться");
  ui_button(130,216,60,22,"Назад");
}
static void drawSavedPage(){
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT); ftext("Сохранённые сети",16,16);
  char cnt[24]; sprintf(cnt,"Всего: %d", wifi_store_count());
  fcolor(COLOR_DIM); ftext(cnt,200,16);
  int c=wifi_store_count();
  if(c==0){ fcolor(COLOR_DIM); ftext("Пусто",140,80); }
  char ssid[33], pass[65];
  for(int i=0;i<c && i<5;i++){
    wifi_store_get(i,ssid,pass);
    ui_button(20,40+i*34,240,30,ssid);
    ui_button(264,40+i*34,40,30,"x");
  }
  ui_button(130,210,60,26,"Назад");
}
static void drawNetListPage(){
  tft.fillScreen(COLOR_BG);
  fcolor(COLOR_ACCENT); ftext("Сети Wi-Fi",16,16);
  char cnt[24]; sprintf(cnt,"Найдено:%d",netN);
  fcolor(COLOR_DIM); ftext(cnt,220,16);
  int show=netN-scanOff; if(show>6)show=6;
  for(int r=0;r<show;r++) ui_button(20,40+r*26,280,24,nets[scanOff+r].c_str());
  if(show==0){ fcolor(COLOR_DIM); ftext("Пусто",140,60); }
  ui_button(20,206,60,26,"<"); ui_button(110,206,100,26,"Назад"); ui_button(240,206,60,26,">");
}
static void drawSyncPage(){
  fcolor(COLOR_ACCENT); ftext("Синхронизация",16,20);
  fcolor(COLOR_TEXT); ftext(syncMsg,16,50);
  ui_button(60,90,200,30,"Синхр. время (NTP)"); ui_button(130,180,60,26,"Назад");
}
static void drawUpdatePage(){
  fcolor(COLOR_ACCENT); ftext("Обновление",16,20);
  char vb[24]; sprintf(vb,"Версия: %s",FW_VERSION);
  fcolor(COLOR_TEXT); ftext(vb,16,44);
  if (releasePage==1){ fcolor(COLOR_TEXT); ftext(otaMsg,16,80); ui_button(130,180,60,26,"Назад"); return; }
  if (!releasesFetched){ fcolor(COLOR_DIM); ftext("Загрузка списка...",16,62); ui_button(130,180,60,26,"Назад"); return; }
  if (releasesError){ fcolor(COLOR_WARN); ftext("Нет сети / ошибка",16,62); ui_button(60,90,200,26,"Повторить"); ui_button(130,180,60,26,"Назад"); return; }
  if (releaseCount==0){ fcolor(COLOR_DIM); ftext("Нет релизов",16,62); ui_button(60,90,200,26,"Обновить список"); ui_button(130,180,60,26,"Назад"); return; }
  fcolor(COLOR_DIM); ftext("Выбери версию:",16,62);
  int show=releaseCount-releaseOffset; if(show>4)show=4;
  for(int i=0;i<show;i++){
    char lbl[32];
    sprintf(lbl,"%s%s",releaseTags[releaseOffset+i].c_str(),
            (releaseOffset==0 && i==0)?" (нов.)":"");
    ui_button(60,78+i*26,200,24,lbl);
  }
  if(releaseCount>4){
    char pg[12]; sprintf(pg,"%d/%d",releaseOffset/4+1,(releaseCount+3)/4);
    ui_button(40,184,40,24,"<"); ui_button(240,184,40,24,">");
    fcolor(COLOR_TEXT); int w=fwidth(pg); ftext(pg,160-w/2,198);
  }
  ui_button(8,210,150,24,"URL вручную");
  ui_button(162,210,150,24,"Назад");
}
static void drawResetPage(){
  fcolor(COLOR_ACCENT); ftext("Сброс счётчика",16,20);
  char b[24]; sprintf(b,"Готово: %d",cfg.tasksDone);
  fcolor(COLOR_TEXT); ftext(b,16,60); ftext("Сбросить на 0?",16,90);
  ui_button(60,150,90,30,"Да"); ui_button(170,150,90,30,"Нет");
}
static const char* menuItems[10]={"Время и дата","Имя волка","Цитаты","Расписание","Wi-Fi","Синхр.","Обновление","Инструкции","Сброс задач","Назад"};
static void menuRect(int i,int& bx,int& by){ bx=(i%2==0)?8:166; by=32+(i/2)*40; }

static void fetchReleases() {
  releaseCount=0; releasesError=0;
  if (!wifi_connected()){ if(!wifi_connect(8000)) { releasesError=1; releasesFetched=true; return; } }
  HTTPClient http;
  http.setTimeout(12000);
  WiFiClientSecure client;
  client.setInsecure();
  if (!http.begin(client,"https://api.github.com/repos/volkvolk1344-source/Companion/releases")) { releasesError=2; releasesFetched=true; return; }
  int code=http.GET();
  if (code!=HTTP_CODE_OK){ http.end(); releasesError=2; releasesFetched=true; return; }
  String payload=http.getString();
  http.end();
  DynamicJsonDocument doc(16384);
  DeserializationError err=deserializeJson(doc,payload);
  if (err){ releasesError=3; releasesFetched=true; return; }
  for (int i=0;i<doc.size() && releaseCount<20;i++){
    if (doc[i]["assets"].size()>0){
      const char* tag=doc[i]["tag_name"];
      const char* url=doc[i]["assets"][0]["browser_download_url"];
      if (tag && url){ releaseTags[releaseCount]=String(tag); releaseUrls[releaseCount]=String(url); releaseCount++; }
    }
  }
  updateAvailable = (releaseCount>0) && versionNewer(releaseTags[0].c_str(), FW_VERSION);
  releasesFetched=true;
}

void setup_draw() {
  tft.fillScreen(COLOR_BG);
  if (page==0){
    fcolor(COLOR_ACCENT); ftext("Настройки",16,16);
    for (int i=0;i<10;i++){ int bx,by; menuRect(i,bx,by); ui_button(bx,by,150,36,menuItems[i]); }
    return;
  }
  if (page==1){
    fcolor(COLOR_ACCENT); ftext("Расписание",16,20);
    ui_button(60,45,34,30,"<"); ui_button(220,45,34,30,">");
    fcolor(COLOR_ACCENT); int w=fwidth(dowNames[editDay]); ftext(dowNames[editDay],160-w/2,61);
    DaySchedule& d=cfg.week[editDay];
    rowTime(95,"Начало",d.sh,d.sm); rowTime(135,"Конец",d.eh,d.em);
    ui_button(60,170,90,26,d.on?"Вкл":"Выкл"); ui_button(170,170,60,26,"Назад");
    return;
  }
  if (page==2){ drawWifiPage(); return; }
  if (page==3){ drawSyncPage(); return; }
  if (page==4){ if(!releasesFetched && !pendingFetch) pendingFetch=true; drawUpdatePage(); return; }
  if (page==6){ drawQuotesPage(); return; }
  if (page==7){ drawPreview(qbuf,24); drawKeyboard(64); return; }
  if (page==8){ fcolor(COLOR_ACCENT); ftext("Ввод текста",16,16); drawPreview(editBuf,26); drawKeyboard(64); return; }
  if (page==9){ drawNetListPage(); return; }
  if (page==10){ drawResetPage(); return; }
  if (page==11){ drawSavedPage(); return; }
  page=0; setup_draw();
}

static int keyboardTouch(int x,int y,char* buf,int max){
  if(y>=64&&y<=172){ int r=(y-64)/22; if((y-64)%22<=20){ int c=(x-4)/39; if(r>=0&&r<5&&c>=0&&c<8){ int kx=4+c*39; if(x>=kx&&x<=kx+37){ bufAppend(buf,max,kbCur()[r][c]); return 1; } } } return 0; }
  int ay=64+5*22+4;
  if(y>=ay&&y<=ay+22){ if(x>=8&&x<=104){ kbLang=!kbLang; return 3; } if(x>=112&&x<=208){ if(!kbSym){ kbUpper=!kbUpper; return 3; } return 0; } if(x>=216&&x<=312){ kbSym=!kbSym; return 3; } return 0; }
  int by=ay+24;
  if(y>=by&&y<=by+22){ if(x>=8&&x<=78){ bufBackspace(buf); return 1; } if(x>=82&&x<=192){ bufAppend(buf,max," "); return 1; } if(x>=196&&x<=316){ return 2; } }
  return 0;
}

void setup_touch(int x,int y) {
  extern void goMain();
  if (page==0){
    for (int i=0;i<10;i++){ int bx,by; menuRect(i,bx,by); if(x>=bx&&x<=bx+150&&y>=by&&y<=by+36){
      if(i==9){goMain();return;} if(i==8){page=10;setup_draw();return;} if(i==7){settings_reset_intros();setup_draw();return;}
      if(i==0){currentScreen=SCREEN_TIMEINPUT;timeinput_open();return;} if(i==1){inputOpen(cfg.name,24,0,0,false);return;}
      if(i==2){page=6;setup_draw();return;} if(i==3){page=1;editDay=(clock_weekdayNum()+6)%7;setup_draw();return;}
      if(i==4){page=2;setup_draw();return;} if(i==5){page=3;setup_draw();return;} if(i==6){page=4;setup_draw();return;}
    }} return;
  }
  if (page==1){
    if(y>=45&&y<=75){ if(x>=60&&x<=94){editDay=(editDay+6)%7;setup_draw();return;} if(x>=220&&x<=254){editDay=(editDay+1)%7;setup_draw();return;} }
    DaySchedule& d=cfg.week[editDay];
    if(y>=95&&y<=125){ if(x>=150&&x<=184){bump(&d.sh,&d.sm,-15);settings_save();setup_draw();return;} if(x>=236&&x<=270){bump(&d.sh,&d.sm,15);settings_save();setup_draw();return;} }
    if(y>=135&&y<=165){ if(x>=150&&x<=184){bump(&d.eh,&d.em,-15);settings_save();setup_draw();return;} if(x>=236&&x<=270){bump(&d.eh,&d.em,15);settings_save();setup_draw();return;} }
    if(y>=170&&y<=196){ if(x>=60&&x<=150){d.on=!d.on;settings_save();setup_draw();return;} if(x>=170&&x<=230){page=0;setup_draw();return;} }
    return;
  }
  if (page==2){
    if(x>=60&&x<=260&&y>=66&&y<=92){ tft.fillRect(8,44,300,14,COLOR_BG); fcolor(COLOR_ACCENT); ftext("Поиск сетей...",16,48); netN=wifi_scanNet(nets,16); scanOff=0; page=9; setup_draw(); return; }
    if(x>=60&&x<=260&&y>=96&&y<=122){ page=11; setup_draw(); return; }
    if(x>=60&&x<=260&&y>=126&&y<=152){ inputOpen(cfg.ssid,32,2,1,false); return; }
    if(x>=60&&x<=260&&y>=156&&y<=182){ inputOpen(cfg.pass,64,2,2,false); return; }
    if(x>=60&&x<=260&&y>=186&&y<=212){
      tft.fillRect(8,44,300,14,COLOR_BG); fcolor(COLOR_ACCENT); ftext("Подключение...",16,48);
      if (wifi_connect(10000)) wifi_saveNet(cfg.ssid,cfg.pass);
      setup_draw(); return;
    }
    if(x>=130&&x<=190&&y>=216&&y<=238){ page=0; setup_draw(); return; }
    return;
  }
  if (page==3){
    if(x>=60&&x<=260&&y>=90&&y<=120){
      strcpy(syncMsg,"Подключение..."); setup_draw();
      if(!wifi_connected()) wifi_connect(10000);
      uint32_t ep=0;
      if(wifi_connected() && ntp_sync(&ep)){ clock_setFromEpoch(ep); sprintf(syncMsg,"Готово: %02d:%02d %02d.%02d",clock_hour(),clock_min(),clock_day(),clock_month()); }
      else strcpy(syncMsg,"Ошибка NTP");
      setup_draw(); return;
    }
    if(x>=130&&x<=190&&y>=180&&y<=206){ page=0; setup_draw(); return; }
    return;
  }
  if (page==4){
    if (releasePage==0){
      if (releasesError || releaseCount==0){
        if(x>=60&&x<=260&&y>=90&&y<=116){ releasesFetched=false; pendingFetch=true; setup_draw(); return; }
        if(x>=162&&x<=312&&y>=210&&y<=234){ page=0; setup_draw(); return; }
        return;
      }
      int show=releaseCount-releaseOffset; if(show>4)show=4;
      for(int i=0;i<show;i++){
        if(x>=60&&x<=260&&y>=78+i*26&&y<=102+i*26){
          int idx=releaseOffset+i;
          releasePage=1; strcpy(otaMsg,"Загрузка:   0%"); setup_draw();
          if(!wifi_connected()) wifi_connect(10000);
          int r=ota_update_with_progress(releaseUrls[idx].c_str(),[](int d,int t){
            if(t>0){ int pct=(d*100)/t; sprintf(otaMsg,"Загрузка: %3d%%",pct); }
            else sprintf(otaMsg,"Загрузка: %d КБ",d/1024);
            tft.fillRect(16,68,288,26,COLOR_BG);
            fcolor(COLOR_TEXT); ftext(otaMsg,16,80);
          });
          if(r==0){ strcpy(otaMsg,"Успех! Перезагрузка"); setup_draw(); delay(1200); ESP.restart(); }
          else if(r==-1) strcpy(otaMsg,"Нет сети");
          else if(r==-2) strcpy(otaMsg,"Ошибка HTTP");
          else if(r==-3) strcpy(otaMsg,"Ошибка прошивки");
          else sprintf(otaMsg,"Ошибка %d",r);
          setup_draw(); delay(2000); releasePage=0; setup_draw(); return;
        }
      }
      if(releaseCount>4 && y>=184 && y<=208){
        if(x>=40&&x<=80){ releaseOffset-=4; if(releaseOffset<0)releaseOffset=0; setup_draw(); return; }
        if(x>=240&&x<=280){ releaseOffset+=4; if(releaseOffset>releaseCount-4)releaseOffset=(releaseCount>4)?releaseCount-4:0; setup_draw(); return; }
      }
      if(x>=8&&x<=158&&y>=210&&y<=234){ inputOpen(cfg.otaUrl,127,4,3,false); return; }
      if(x>=162&&x<=312&&y>=210&&y<=234){ page=0; setup_draw(); return; }
      return;
    }
    return;
  }
  if (page==6){
    if(x>=60&&x<=260&&y>=80&&y<=110){ qbuf[0]=0; kbSym=false; page=7; setup_draw(); return; }
    if(x>=60&&x<=260&&y>=120&&y<=150){ myq_deleteLast(); setup_draw(); return; }
    if(x>=130&&x<=190&&y>=180&&y<=210){ page=0; setup_draw(); return; }
    return;
  }
  if (page==7){
    if(y<62){ page=6; setup_draw(); return; }
    int r=keyboardTouch(x,y,qbuf,199);
    if(r==1){ drawPreview(qbuf,24); return; }
    if(r==3){ drawKeyboard(64); return; }
    if(r==2){ if(strlen(qbuf)>=3) myq_add(qbuf); page=6; setup_draw(); return; }
    return;
  }
  if (page==8){
    if(y<62){ strcpy(editBuf,inputBackup); page=prevPage; setup_draw(); return; }
    int r=keyboardTouch(x,y,editBuf,editBufMax);
    if(r==1){ drawPreview(editBuf,26); return; }
    if(r==3){ drawKeyboard(64); return; }
    if(r==2){
      if(editKind==2 && strlen(cfg.ssid)>0) wifi_saveNet(cfg.ssid,cfg.pass);
      settings_save(); page=prevPage; setup_draw(); return;
    }
    return;
  }
  if (page==9){
    int show=netN-scanOff; if(show>6)show=6;
    if(y>=40&&y<=196){ int r=(y-40)/26; if((y-40)%26<=24&&r>=0&&r<show){ strncpy(cfg.ssid,nets[scanOff+r].c_str(),32); cfg.ssid[32]=0; settings_save(); inputOpen(cfg.pass,64,2,2,false); return; } return; }
    if(y>=206&&y<=232){ if(x>=20&&x<=80){ scanOff-=6; if(scanOff<0)scanOff=0; setup_draw(); return; } if(x>=110&&x<=210){ page=2; setup_draw(); return; } if(x>=240&&x<=300){ scanOff+=6; if(scanOff>netN-6)scanOff=(netN>6)?netN-6:0; setup_draw(); return; } }
    return;
  }
  if (page==10){
    if(x>=60&&x<=150&&y>=150&&y<=180){ cfg.tasksDone=0; settings_save(); night_resetBaseline(); page=0; setup_draw(); return; }
    if(x>=170&&x<=260&&y>=150&&y<=180){ page=0; setup_draw(); return; }
    return;
  }
  if (page==11){
    int c=wifi_store_count(); char ssid[33],pass[65];
    for(int i=0;i<c&&i<5;i++){
      if(y>=40+i*34&&y<=70+i*34){
        if(x>=20&&x<=260){ wifi_store_get(i,ssid,pass); strcpy(cfg.ssid,ssid); strcpy(cfg.pass,pass); settings_save();
          tft.fillRect(8,16,300,14,COLOR_BG); fcolor(COLOR_ACCENT); ftext("Подключение...",16,20);
          if(wifi_connect(10000)) wifi_saveNet(ssid,pass);
          setup_draw(); return;
        }
        if(x>=264&&x<=304){ wifi_store_remove(i); setup_draw(); return; }
      }
    }
    if(x>=130&&x<=190&&y>=210&&y<=236){ page=2; setup_draw(); return; }
    return;
  }
  if(x>=130&&x<=190&&y>=180&&y<=210){page=0;setup_draw();return;}
}

void settings_tick() {
  if (page==4 && pendingFetch) { pendingFetch=false; fetchReleases(); setup_draw(); return; }
  // фоновая проверка обновления раз в час при подключённом Wi-Fi
  if (wifi_connected() && !pendingFetch && millis()-lastBgCheck>3600000UL) {
    lastBgCheck=millis();
    fetchReleases();
  }
}