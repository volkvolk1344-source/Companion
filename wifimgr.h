#ifndef WIFIMGR_H
#define WIFIMGR_H
#include <Arduino.h>

bool wifi_connect(uint32_t timeoutMs);
bool wifi_connected();
void wifi_ip(char* buf);
bool ntp_sync(uint32_t* epochOut);
int  ota_update(const char* url);
int  wifi_scanNet(String* out, int max);

typedef void (*ProgressCallback)(int downloaded, int total);
int  ota_update_with_progress(const char* url, ProgressCallback cb);

// --- сохранённые сети ---
#define MAX_WIFI_NETS 5
void wifi_store_load();
int  wifi_store_count();
void wifi_store_get(int i, char* ssid, char* pass);
void wifi_saveNet(const char* ssid, const char* pass); // добавляет/обновляет
void wifi_store_remove(int i);

// --- автоподключение (не блокирует loop) ---
void wifi_autoStart();
void wifi_autoTick();
bool wifi_autoActive();
#endif