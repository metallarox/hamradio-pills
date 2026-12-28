// Creato da Elia Parussini (IV3HGA). Esegue il firmware vero contro un modello della scheda:
// due 74HC595, otto ponti H e otto sezioni bistabili che si muovono solo se ricevono un impulso abbastanza lungo.
#include "Arduino.h"
#include "EEPROM.h"
#include "ESP8266WiFi.h"
#include "ESP8266WebServer.h"
#include "ESP8266mDNS.h"
#include <deque>
Gp16 GP16O; SerialT Serial; EspT ESP; EEPROMT EEPROM; WiFiT WiFi; MDNST MDNS;
void setup(); void loop(); extern ESP8266WebServer server;
extern "C" { void hostFrame(uint32_t t, const uint8_t *p); void hostCoil(uint32_t t, int mask, int sec, int ins); void hostSerial(int c); }
static uint64_t us = 0; static void (*isr)() = nullptr; static uint32_t rnd = 2463534242u;
static int pin[18], pmode[18], ea = 1, eb = 1, esw = 1, rfClosed = 1; static float volts = 24.1f; static std::deque<int> knobQ; static int knobDiv = 0;
static uint16_t sh = 0, lat = 0; static uint64_t oeT = 0; static bool oeOn = false; static uint8_t mech = 0; static int faults = 0; static std::deque<char> rx;
static const float MIN_PULSE_US = 15000;
static void coilEnd() { if (!oeOn) return; oeOn = false; float w = us - oeT;
  int n = 0; for (int i = 0; i < 8; i++) { int d = (lat >> (2 * i)) & 3; if (!d) continue; n++; if (d == 3) { faults++; continue; }
    if (w >= MIN_PULSE_US && volts > 20) { if (d == 1) mech |= 1 << i; else mech &= ~(1 << i); hostCoil(us / 1000, mech, i, d == 1); } }
  if (n > 1 || w > 110000) faults++; }
static void tick() { us += 500; if (!knobQ.empty() && ++knobDiv >= 3) { knobDiv = 0; int s = knobQ.front(); knobQ.pop_front(); ea = s >> 1; eb = s & 1; } if (isr) isr(); }
uint32_t millis() { return us / 1000; }
void delay(uint32_t ms) { for (uint32_t i = 0; i < ms * 2; i++) tick(); }
void timer1_attachInterrupt(void (*f)()) { isr = f; }
uint32_t EspT::random() { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return rnd; }
void pinMode(int p, int m) { pmode[p] = m; }
void digitalWrite(int p, int v) { int o = pin[p]; pin[p] = v;
  if (p == D4 && !o && v) sh = (sh << 1) | pin[D7]; if (p == D8 && !o && v) lat = sh;
  if (p == D0) { if (o && !v) { oeOn = true; oeT = us; } if (!o && v) coilEnd(); } }
int digitalRead(int p) { if (p == D7) return pmode[p] == OUTPUT ? pin[p] : !rfClosed; return (readGPI() >> p) & 1; }
uint32_t readGPI() { return (ea << D5) | (eb << D6) | (esw << D3); }
int analogRead(int) { float v = volts / (3.2f * 11.31f) * 1023; return v > 1023 ? 1023 : (int)(v + .5f); }
int SerialT::available() { return rx.size(); } int SerialT::read() { int c = rx.front(); rx.pop_front(); return c; }
void SerialT::print(const String &s) { for (unsigned i = 0; i < s.length(); i++) hostSerial((unsigned char)s[i]); }
void oledFrame(const uint8_t *p) { hostFrame(us / 1000, p); }
#define X extern "C" __attribute__((visibility("default"), used))
X void sim_init(int rf, int mask) { for (int &p : pin) p = 1; rfClosed = rf; mech = mask; us = 0; setup(); }
X void sim_run(uint32_t until) { while (us / 1000 < until) loop(); }
X uint32_t sim_now() { return us / 1000; }
X void sim_knob(int d) { static const int cw[4] = {1, 0, 2, 3}, cc[4] = {2, 0, 1, 3}; if (knobQ.size() < 400) for (int i = 0; i < 4; i++) knobQ.push_back(d > 0 ? cw[i] : cc[i]); }
X void sim_button(int down) { esw = !down; }
X void sim_rf(int closed) { rfClosed = closed; }
X void sim_volts(float v) { volts = v; }
X int sim_mask() { return mech; }
X int sim_faults() { return faults; }
X int sim_radio() { return WiFi.radio; }
X void sim_serial(int c) { rx.push_back((char)c); }
static char inb[4096];
X char *sim_inbuf() { return inb; }
// inb: "POST\n/percorso\nintestazione\nchiave=valore\n..." ; restituisce il codice HTTP, 0 se il server è spento
X int sim_http() { if (!server.up) return 0; std::vector<std::string> l; std::string s = inb; size_t i = 0, j; while ((j = s.find('\n', i)) != std::string::npos) { l.push_back(s.substr(i, j - i)); i = j + 1; }
  server.a.clear(); server.code = 404; server.body = ""; if (l.size() < 3) return 400; server.hdr = l[2];
  for (size_t k = 3; k < l.size(); k++) { auto e = l[k].find('='); if (e != std::string::npos) server.a[l[k].substr(0, e)] = l[k].substr(e + 1); }
  for (auto &r : server.r) if (r.u == l[1] && r.m == (l[0] == "POST")) { r.f(); break; } return server.code; }
X const char *sim_body() { return server.body.c_str(); }
