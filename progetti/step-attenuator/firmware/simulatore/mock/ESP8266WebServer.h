#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
#include <vector>
enum { HTTP_GET, HTTP_POST };
struct ESP8266WebServer { struct R { std::string u; int m; std::function<void()> f; }; std::vector<R> r; std::map<std::string, std::string> a; std::string hdr, body, type; int code = 0; bool up = false;
  ESP8266WebServer(int) {} void begin() { up = true; } void stop() { up = false; } void handleClient() {} void collectHeaders(const char *) {}
  void on(const char *u, int m, std::function<void()> f) { r.push_back({u, m, f}); }
  String arg(const char *k) { return String(a.count(k) ? a[k] : std::string()); } String header(const char *) { return String(hdr); }
  void sendHeader(const char *, const char *) {} void send(int c, const char *t, const String &b) { code = c; type = t; body = b.c_str(); } void send_P(int c, const char *t, const char *b) { code = c; type = t; body = b; } };
