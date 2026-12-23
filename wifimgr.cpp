#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <Update.h>
#include "wifimgr.h"
#include "settings.h"
#include "config.h"

bool wifi_connected() { return WiFi.status() == WL_CONNECTED; }

bool wifi_connect(uint32_t timeoutMs) {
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
    } else {
      delay(10);
    }
  }
  if (!Update.end(true)) { http.end(); return -3; }
  if (!Update.isFinished()) { http.end(); return -3; }
  http.end();
  return 0;
}

int ota_update(const char* url) {
  return ota_update_with_progress(url, nullptr);
}