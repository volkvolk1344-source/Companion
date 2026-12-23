#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include "clock.h"

static RTC_DS3231 rtc;
static int h = 0, m = 0, s = 0;
static int d = 1, mo = 1, y = 2026;
static int wd = 0;
static bool valid = false;
static uint32_t lastSync = 0;
static bool rtcFound = false;

#define I2C_SDA 27
#define I2C_SCL 22

static const char* weekdays_ru[] = { "Вс","Пн","Вт","Ср","Чт","Пт","Сб" };

void clock_init() {
  Serial.println("Initializing RTC...");
  Wire.begin(I2C_SDA, I2C_SCL);
  delay(100);
  if (!rtc.begin()) {
    Serial.println("RTC not found!");
    valid = false;
    rtcFound = false;
    return;
  }
  Serial.println("RTC found!");
  rtcFound = true;
  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting to compile time");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  clock_syncFromRTC();
}

void clock_syncFromRTC() {
  if (!rtcFound) return;
  DateTime now = rtc.now();
  h = now.hour();
  m = now.minute();
  s = now.second();
  d = now.day();
  mo = now.month();
  y = now.year();
  wd = now.dayOfTheWeek();
  valid = true;
  lastSync = millis();
}

void clock_set(int hour, int minute) {
  h = hour;
  m = minute;
  valid = true;
  if (rtcFound) {
    DateTime now = rtc.now();
    rtc.adjust(DateTime(now.year(), now.month(), now.day(), h, m, now.second()));
  }
  lastSync = millis();
}

void clock_setDate(int dd, int mm, int yy) {
  d = dd; mo = mm; y = yy;
  valid = true;
  if (rtcFound) {
    DateTime now = rtc.now();
    rtc.adjust(DateTime(yy, mm, dd, now.hour(), now.minute(), now.second()));
    clock_syncFromRTC();
  }
}

void clock_setFromEpoch(uint32_t e) {
  DateTime dt(e);
  if (rtcFound) rtc.adjust(dt);
  clock_syncFromRTC();
}

int clock_hour()   { if (millis()-lastSync>10000) clock_syncFromRTC(); return h; }
int clock_min()    { if (millis()-lastSync>10000) clock_syncFromRTC(); return m; }
int clock_second() { if (millis()-lastSync>1000)  clock_syncFromRTC(); return s; }
int clock_day()    { if (millis()-lastSync>10000) clock_syncFromRTC(); return d; }
int clock_month()  { if (millis()-lastSync>10000) clock_syncFromRTC(); return mo; }
int clock_year()   { if (millis()-lastSync>10000) clock_syncFromRTC(); return y; }
const char* clock_weekday() { if (millis()-lastSync>10000) clock_syncFromRTC(); return weekdays_ru[wd]; }
int clock_totalMin() { return clock_hour()*60 + clock_min(); }
bool clock_valid() { return valid; }
int clock_weekdayNum() { if (millis()-lastSync>10000) clock_syncFromRTC(); return wd; }