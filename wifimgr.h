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
#endif