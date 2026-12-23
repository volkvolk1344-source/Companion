#ifndef SETTINGS_H
#define SETTINGS_H
#include <Arduino.h>

struct RemCfg { bool on; int interval; uint32_t last; };
struct DaySchedule { int sh, sm, eh, em; bool on; };

#define CFG_MAGIC 0xCAFE0007

struct Settings {
  uint32_t magic;
  char name[25];
  char ssid[33];
  char pass[65];
  char otaUrl[128];
  char otaPrevUrl[128];
  DaySchedule week[7];
  RemCfg rem[4];
  int tasksDone;
  bool groundIntroSeen, quoteIntroSeen, dayIntroSeen;
  bool breatheIntroSeen, remindIntroSeen, moodIntroSeen;
};

extern Settings cfg;
extern const char* dowNames[7];

void settings_load();
void settings_save();
void settings_reset_intros();
void settings_open();
void setup_draw();
void setup_touch(int x, int y);
void settings_tick();
bool settings_updateAvailable();
#endif