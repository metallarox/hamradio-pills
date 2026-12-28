#pragma once
#include "Arduino.h"
enum { WIFI_OFF, WIFI_STA, WIFI_AP }; enum { WL_IDLE, WL_CONNECTED = 3 };
struct IPAddress { const char *s; String toString() const { return s; } };
struct WiFiT { int m = WIFI_OFF; bool ok = false; uint32_t t0 = 0; int radio = 0;
  void persistent(bool) {} void setAutoReconnect(bool) {} void hostname(const char *) {}
  void mode(int x) { m = x; } void forceSleepBegin() { radio = 0; } void forceSleepWake() { radio = 1; }
  void begin(const char *, const char *) { t0 = millis(); ok = true; } int status() { return m == WIFI_STA && ok && millis() - t0 > 1200 ? WL_CONNECTED : WL_IDLE; }
  void softAP(const char *, const char *) {} void softAPdisconnect(bool) {} void disconnect(bool) { ok = false; }
  IPAddress softAPIP() { return {"192.168.4.1"}; } IPAddress localIP() { return {"192.168.1.57"}; } };
extern WiFiT WiFi;
