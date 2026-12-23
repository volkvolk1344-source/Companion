#include <Arduino.h>
#include <LittleFS.h>
#include "myquotes.h"

#define POOL_SZ 3000
#define MAX_Q 40

static char pool[POOL_SZ];
static int offs[MAX_Q];
static int cnt = -1;

static void load() {
  if (cnt >= 0) return;
  cnt = 0;
  pool[0] = 0;
  if (LittleFS.begin()) {
    File f = LittleFS.open("/myquotes.txt", "r");
    if (f) {
      int pos = 0;
      while (f.available()) {
        String ln = f.readStringUntil('\n');
        ln.trim();
        if (ln.length() > 0 && cnt < MAX_Q && pos + (int)ln.length() + 1 < POOL_SZ) {
          offs[cnt++] = pos;
          strcpy(pool + pos, ln.c_str());
          pos += ln.length() + 1;
        }
      }
      f.close();
    }
  }
}

int myq_count() { load(); return cnt; }

const char* myq_get(int i) {
  load();
  if (i < 0 || i >= cnt) return "";
  return pool + offs[i];
}

void myq_add(const char* s) {
  load();
  if (cnt >= MAX_Q) return;
  if (!LittleFS.begin()) return;
  File f = LittleFS.open("/myquotes.txt", "a");
  if (f) { f.print(s); f.print("\n"); f.close(); }
  cnt = -1; load();
}

void myq_deleteLast() {
  load();
  if (cnt <= 0) return;
  if (!LittleFS.begin()) return;
  File f = LittleFS.open("/myquotes.txt", "w");
  if (f) {
    for (int i = 0; i < cnt - 1; i++) { f.print(pool + offs[i]); f.print("\n"); }
    f.close();
  }
  cnt = -1; load();
}