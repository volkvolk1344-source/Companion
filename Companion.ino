#include <TFT_eSPI.h>
#include <LittleFS.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "config.h"
#include "ui.h"
#include "touch.h"
#include "quotes.h"
#include "myquotes.h"
#include "pet.h"
#include "clock.h"
#include "wifimgr.h"
#include "settings.h"
#include "remind.h"
#include "font.h"
#include "day.h"
#include "breathe.h"
#include "ground.h"
#include "mood.h"
#include "intros.h"
#include "night.h"
#include "timeinput.h"
#include "calendar.h"

TFT_eSPI tft = TFT_eSPI();

int currentScreen = SCREEN_MAIN;
unsigned long quoteShowTime = 0;
unsigned long lastTouchTime = 0;
int alertIdx = 0;
bool showButtons = false;

void showQuote();
void goMain();
void goAlert(int idx);
void handleMainScreen(TouchPoint tp);

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);
  delay(1000);
  Serial.println("Companion starting...");
  if (!LittleFS.begin(true)) { Serial.println("LittleFS formatted!"); LittleFS.begin(); }
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  tft.init();
  tft.setRotation(1);
  tft.invertDisplay(false);
  font_init();
  touch_init();
  settings_load();
  clock_init();
  wifi_autoStart();
  ui_init();
  pet_init(80, 52, 5);
  ui_drawMainScreenMinimal();
  Serial.println("Setup complete!");
}

void loop() {
  wifi_autoTick();
  settings_tick();

  if (currentScreen == SCREEN_MAIN) {
    if (!showButtons) pet_loop();

    // иконки Wi-Fi и обновления
    static bool lastWifi = false;
    static bool lastUpd  = false;
    bool w = wifi_connected();
    bool u = settings_updateAvailable();
    if (w != lastWifi || u != lastUpd) {
      lastWifi = w; lastUpd = u;
      ui_updateStatusIcons();
    }

    day_checkCompletion();

    // после завершения экран мог стать DONE — дальше MAIN-логику не выполняем
    if (currentScreen == SCREEN_MAIN) {
      static int lastShownSec = -1;
      static bool wasActive = false;
      bool isActive = day_taskActive();
      int curSec = day_getRemainingSec();
      if (isActive) {
        if (curSec != lastShownSec) { lastShownSec = curSec; ui_updateTaskTimer(); }
        wasActive = true;
      } else {
        if (wasActive) { ui_updateTaskTimer(); wasActive = false; lastShownSec = -1; }
      }

      static int lastMinute = -1;
      int curMinute = clock_min();
      if (curMinute != lastMinute) { lastMinute = curMinute; ui_updateTopBarTime(); ui_updateTaskTimer(); }

      // тик таймера рабочего дня каждую секунду (даже без активной задачи)
      static int lastDaySec = -1;
      int dsec = clock_second();
      if (dsec != lastDaySec) { lastDaySec = dsec; ui_updateTaskTimer(); }

      // АВТО-ЦИТАТА: несколько раз в день (8:00-21:00), интервал 2-4 часа
      static uint32_t nextQuoteMs = 0;
      if (nextQuoteMs == 0) nextQuoteMs = millis() + 90000;
      int hh = clock_hour();
      if (clock_valid() && hh >= 8 && hh <= 21 && millis() >= nextQuoteMs) {
        nextQuoteMs = millis() + (uint32_t)random(120, 241) * 60000UL;
        showQuote();
      }
    }
  }

  // цитата НЕ исчезает сама — только по тапу
  if (clock_valid() && clock_hour() >= 22 && !night_doneToday()
      && currentScreen != SCREEN_NIGHT && currentScreen != SCREEN_STATS
      && currentScreen != SCREEN_ALERT) {
    currentScreen = SCREEN_NIGHT;
    night_draw();
  }

  if (currentScreen != SCREEN_ALERT && currentScreen != SCREEN_QUOTE
      && currentScreen != SCREEN_NIGHT && currentScreen != SCREEN_STATS) {
    remind_tick();
  }

  if (currentScreen == SCREEN_DAY)    day_tick();
  if (currentScreen == SCREEN_BREATH) breathe_tick();
  if (currentScreen == SCREEN_DONE)   day_doneTick();

  if (millis() - lastTouchTime < DEBOUNCE_MS) { delay(10); return; }
  TouchPoint tp = touch_getPoint();
  if (!tp.pressed) { delay(10); return; }
  lastTouchTime = millis();

  switch (currentScreen) {
    case SCREEN_MAIN:    handleMainScreen(tp); break;
    case SCREEN_QUOTE:
      if (!cfg.quoteIntroSeen) { if (intro_quote_touch(tp.x, tp.y)) showQuote(); }
      else goMain();
      break;
    case SCREEN_DAY:
      if (!cfg.dayIntroSeen) { if (intro_day_touch(tp.x, tp.y)) day_draw(); }
      else day_touch(tp.x, tp.y);
      break;
    case SCREEN_BREATH:
      if (!cfg.breatheIntroSeen) { if (intro_breathe_touch(tp.x, tp.y)) breathe_draw(); }
      else breathe_touch(tp.x, tp.y);
      break;
    case SCREEN_GROUND:  ground_touch(tp.x, tp.y); break;
    case SCREEN_MOOD:
      if (!cfg.moodIntroSeen) { if (intro_mood_touch(tp.x, tp.y)) mood_draw(); }
      else mood_touch(tp.x, tp.y);
      break;
    case SCREEN_REMIND:
      if (!cfg.remindIntroSeen) { if (intro_remind_touch(tp.x, tp.y)) remind_drawEdit(); }
      else remind_touchEdit(tp.x, tp.y);
      break;
    case SCREEN_SET:     setup_touch(tp.x, tp.y); break;
    case SCREEN_ALERT:   remind_touchAlert(alertIdx, tp.x, tp.y); break;
    case SCREEN_TIMEINPUT: timeinput_touch(tp.x, tp.y); break;
    case SCREEN_NIGHT:   night_touch(tp.x, tp.y); break;
    case SCREEN_STATS:   stats_touch(tp.x, tp.y); break;
    case SCREEN_CAL:     cal_touch(tp.x, tp.y); break;
    case SCREEN_DONE:    day_doneTouch(tp.x, tp.y); break;
  }
  delay(10);
}

void goMain() {
  currentScreen = SCREEN_MAIN;
  showButtons = false;
  ui_drawMainScreenMinimal();
}

void goAlert(int idx) {
  alertIdx = idx;
  currentScreen = SCREEN_ALERT;
  remind_drawAlert(idx);
  pet_setAlert(3000);
}

void showQuote() {
  lastTouchTime = millis() + 1000;
  const char* quote;
  int pc = myq_count();
  if (pc > 0 && random(0, 2) == 0) quote = myq_get(random(0, pc));
  else quote = quotes_getRandom();
  currentScreen = SCREEN_QUOTE;
  quoteShowTime = millis();
  ui_drawQuoteScreen(quote);
  pet_setHappy(1500);
}

void handleMainScreen(TouchPoint tp) {
  const int xs[4] = { 2, 80, 158, 236 };
  const int ys[2] = { BTN_Y1, BTN_Y2 };

  if (tp.y < 24 && tp.x >= 200) {
    currentScreen = SCREEN_CAL;
    cal_open();
    return;
  }

  if (!showButtons) {
    if (tp.x >= 8 && tp.x <= 38 && tp.y >= 205 && tp.y <= 235) {
      showButtons = true;
      ui_showMenu();
      return;
    }
    if (tp.x >= 80 && tp.x <= 240 && tp.y >= 52 && tp.y <= 212) pet_tapReaction();
    return;
  }

  if (tp.y < BTN_Y1) {
    showButtons = false;
    ui_hideMenu();
    return;
  }

  for (int i = 0; i < 7; i++) {
    int bx = xs[i % 4], by = ys[i / 4];
    if (touch_inRect(tp, bx, by, BTN_W, BTN_H)) {
      switch (i) {
        case 0:
          if (!cfg.quoteIntroSeen) { currentScreen = SCREEN_QUOTE; intro_quote_draw(); }
          else showQuote();
          return;
        case 1:
          if (!cfg.dayIntroSeen) { currentScreen = SCREEN_DAY; intro_day_draw(); }
          else { currentScreen = SCREEN_DAY; day_draw(); }
          return;
        case 2:
          if (!cfg.breatheIntroSeen) { currentScreen = SCREEN_BREATH; intro_breathe_draw(); }
          else { currentScreen = SCREEN_BREATH; breathe_draw(); }
          return;
        case 3: currentScreen = SCREEN_GROUND; ground_draw(); return;
        case 4:
          if (!cfg.moodIntroSeen) { currentScreen = SCREEN_MOOD; intro_mood_draw(); }
          else { currentScreen = SCREEN_MOOD; mood_draw(); }
          return;
        case 5:
          if (!cfg.remindIntroSeen) { currentScreen = SCREEN_REMIND; intro_remind_draw(); }
          else { currentScreen = SCREEN_REMIND; remind_drawEdit(); }
          return;
        case 6: currentScreen = SCREEN_SET; settings_open(); return;
      }
    }
  }
}