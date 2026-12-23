#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <Update.h>
#include <LittleFS.h>
#include "wifimgr.h"
#include "settings.h"
#include "config.h"

struct WifiNet { char ssid[33]; char pass[65]; };
struct WifiStore { uint32_t magic; int count; WifiNet nets[MAX_WIFI_NETS]; };
static WifiStore store;
#define WSTORE_MAGIC 0x57494631

static int autoIdx = -1;
static uint32_t autoT0 = 0;
static bool autoActive = false;

bool wifi_connected() { return WiFi.status() == WL_CONNECTED; }

void wifi_store_load() {
  store.magic = WSTORE_MAGIC;
  store.count = 0;
  for (int i=0;i<MAX_WIFI_NETS;i++){ store.nets[i].ssid[0]=0; store.nets[i].pass[0]=0; }
  if (LittleFS.begin()) {
    File f = LittleFS.open("/wifi.bin","r");
    if (f) { WifiStore t; f.readBytes((char*)&t,sizeof(t)); f.close(); if (t.magic==WSTORE_MAGIC && t.count>=0 && t.count<=MAX_WIFI_NETS) store=t; }
  }
}

static void store_save() {
  if (!LittleFS.begin()) return;
  File f = LittleFS.open("/wifi.bin","w");
  if (f) { f.write((uint8_t*)&store,sizeof(store)); f.close(); }
}

int wifi_store_count() { return store.count; }

void wifi_store_get(int i, char* ssid, char* pass) {
  if (i<0 || i>=store.count) { ssid[0]=0; pass[0]=0; return; }
  strcpy(ssid, store.nets[i].ssid);
  strcpy(pass, store.nets[i].pass);
}

void wifi_saveNet(const char* ssid, const char* pass) {
  if (!ssid || ssid[0]==0) return;
  for (int i=0;i<store.count;i++) {
    if (strcmp(store.nets[i].ssid, ssid)==0) { strcpy(store.nets[i].pass, pass?pass:""); store_save(); return; }
  }
  if (store.count < MAX_WIFI_NETS) {
    strncpy(store.nets[store.count].ssid, ssid, 32); store.nets[store.count].ssid[32]=0;
    strncpy(store.nets[store.count].pass, pass?pass:"", 64); store.nets[store.count].pass[64]=0;
    store.count++;
    store_save();
  }
}

void wifi_store_remove(int i) {
  if (i<0 || i>=store.count) return;
  for (int j=i;j<store.count-1;j++) store.nets[j]=store.nets[j+1];
  store.count--;
  store_save();
}

void wifi_autoStart() {
  if (store.count==0 || wifi_connected()) return;
  autoIdx=0; autoActive=true; autoT0=millis();
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(store.nets[0].ssid, store.nets[0].pass);
}

void wifi_autoTick() {
  if (!autoActive) return;
  if (wifi_connected()) { autoActive=false; WiFi.setSleep(true); return; }
  if (millis()-autoT0 > 8000) {
    autoIdx++;
    if (autoIdx>=store.count) { autoActive=false; WiFi.mode(WIFI_OFF); return; }
    WiFi.begin(store.nets[autoIdx].ssid, store.nets[autoIdx].pass);
    autoT0=millis();
  }
}

bool wifi_autoActive() { return autoActive; }

bool wifi_connect(uint32_t timeoutMs) {
  autoActive=false;  // ручное подключение отменяет авто
  if (wifi_connected()) return true;
  if (strlen(cfg.ssid) == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(cfg.ssid, cfg.pass);
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) { WiFi.setSleep(true); return true; }
    delay(100);
  }
  return wifi_connected();
}

int wifi_scanNet(String* out, int max) {
  autoActive=false;
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  int n = WiFi.scanNetworks(false, false, true, 120);
  digitalWrite(TFT_BL, HIGH);
  if (n < 0) n = 0;
  if (n > max) n = max;
  for (int i = 0; i < n; i++) out[i] = WiFi.SSID(i);
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
  return n;
}

void wifi_ip(char* buf) {
  if (!wifi_connected()) { buf[0] = 0; return; }
  IPAddress ip = WiFi.localIP();
  sprintf(buf, "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
}

bool ntp_sync(uint32_t* epochOut) {
  if (!wifi_connected()) return false;
  WiFiUDP udp;
  udp.begin(2390);
  IPAddress ip;
  if (!WiFi.hostByName("ru.pool.ntp.org", ip)) { udp.stop(); return false; }
  uint8_t buf[48];
  memset(buf, 0, 48);
  buf[0] = 0x1B;
  udp.beginPacket(ip, 123);
  udp.write(buf, 48);
  udp.endPacket();
  uint32_t t0 = millis();
  while (millis() - t0 < 4000) {
    if (udp.parsePacket()) {
      udp.read(buf, 48);
      uint32_t secs = ((uint32_t)buf[40] << 24) | ((uint32_t)buf[41] << 16)
                    | ((uint32_t)buf[42] << 8)  |  (uint32_t)buf[43];
      secs -= 2208988800UL;
      secs += 3 * 3600;
      if (epochOut) *epochOut = secs;
      udp.stop();
      return true;
    }
    delay(10);
  }
  udp.stop();
  return false;
}

int ota_update_with_progress(const char* url, ProgressCallback cb) {
  if (!wifi_connected()) return -1;
  HTTPClient http;
  http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setRedirectLimit(5);
  WiFiClientSecure client;
  client.setInsecure();
  if (!http.begin(client, url)) return -2;
  int code = http.GET();
  if (code != HTTP_CODE_OK) { http.end(); return -2; }
  int len = http.getSize();
  if (!Update.begin(len > 0 ? (size_t)len : UPDATE_SIZE_UNKNOWN)) { http.end(); return -3; }
  WiFiClient* s = http.getStreamPtr();
  uint8_t buf[512];
  int downloaded = 0;
  int remaining = len;
  while (http.connected() && (remaining > 0 || len == -1)) {
    size_t size = s->available();
    if (size) {
      int c = s->readBytes(buf, ((size > sizeof(buf)) ? sizeof(buf) : size));
      Update.write(buf, c);
      downloaded += c;
      if (cb) cb(downloaded, len);
      if (len > 0) remaining -= c;
    } else delay(10);
  }
  if (!Update.end(true)) { http.end(); return -3; }
  if (!Update.isFinished()) { http.end(); return -3; }
  http.end();
  return 0;
}

int ota_update(const char* url) { return ota_update_with_progress(url, nullptr); }