/*
  Programmable Step Attenuator V2.1 - Wemos D1 mini / D1 mini Pro (ESP8266)
  Creato da Elia Parussini (IV3HGA)

  Encoder: giri = scegli il valore, premi = conferma. Per 0 dB serve una seconda conferma.
           Pressione lunga = passo 1 dB / 10 dB.
  Selettore RF/WiFi: RF = WiFi spento. WiFi = pagina web e API. Si può spostare a scheda accesa.
  USB del Wemos: comandi testuali a 115200 baud (scrivi HELP).

  Scheda Arduino: "LOLIN(WEMOS) D1 R2 & mini" (va bene anche per il Pro)
  Libreria richiesta: U8g2
*/
#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <U8g2lib.h>
#include "att_logic.h"
#include "web_page.h"

#define FW_VERSION "2.1"

// ---------- pin (vedi schema V2.1) ----------
const int PIN_ENC_A = D5, PIN_ENC_B = D6, PIN_ENC_SW = D3;
const int PIN_OE = D0, PIN_SER = D7, PIN_CLK = D4, PIN_LATCH = D8;   // SER a riposo legge il selettore RF/WiFi
const int PIN_SDA = D2, PIN_SCL = D1, PIN_V24 = A0;

// ---------- parametri ----------
const float V24_MIN = 20.0, V24_MAX = 30.5;   // fuori da qui non muove le bobine
const float V24_FULL = 3.2 * 11.31;           // fondo scala: A0 3,2 V, partitore 100k / (10k || 320k del Wemos)
const int ENC_STEPS = 4;                      // fronti per scatto (2 se fa uno scatto ogni due)
const uint32_t SEL_TIMEOUT = 20000, ZERO_TIMEOUT = 8000, LONG_PRESS = 700;
const uint16_t GAP_MS = 8;                    // pausa fra una sezione e l'altra

// Per display 1.3" SH1106 usare U8G2_SH1106_128X64_NONAME_F_HW_I2C
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
ESP8266WebServer server(80);

struct Config { uint32_t magic; uint16_t pulse; uint8_t inv; char ssid[33], pass[64], apkey[12]; float vcal; } cfg;
const uint32_t CFG_MAGIC = 0x53414232;
void saveCfg() { EEPROM.put(0, cfg); EEPROM.commit(); }

// ---------- stato ----------
uint8_t curMask = 0xFF, invMask = 0;
bool known = false;            // false finché non ho pilotato tutte le sezioni almeno una volta
uint16_t pulseMs = 40;
bool rfOnly = true, apMode = false, webReady = false;
int sel = ATT_MAX, stepDb = 1;
bool zeroAsk = false;
uint32_t selT = 0, zeroT = 0, activityT = 0, msgT = 0;
String msg, wSsid, wPass, apSsid, apPass;
bool redraw = true;
float vin = 0;

bool vinOk() { return vin >= V24_MIN && vin <= V24_MAX; }
int curDb() { return maskToDb(curMask); }

// ================== bobine ==================
volatile uint16_t coilTicks = 0;      // in unità da 0,5 ms
volatile int encCount = 0;
volatile bool btnState = false;

// Interrupt hardware ogni 0,5 ms: legge l'encoder e spegne le bobine a fine impulso,
// anche se il programma principale o il WiFi sono in ritardo.
void IRAM_ATTR tickIsr() {
  if (coilTicks && --coilTicks == 0) GP16O |= 1;                       // OE alto = ponti spenti
  static const int8_t T[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  static uint8_t st = 3, db = 0;
  uint32_t in = GPI;
  uint8_t ab = (((in >> PIN_ENC_A) & 1) << 1) | ((in >> PIN_ENC_B) & 1);
  st = ((st << 2) | ab) & 15;
  encCount = encCount + T[st];
  bool p = !((in >> PIN_ENC_SW) & 1);
  if (p == btnState) db = 0; else if (++db >= 30) { btnState = p; db = 0; }   // 15 ms
}

void shiftWord(uint16_t w) {
  pinMode(PIN_SER, OUTPUT);
  for (int b = 15; b >= 0; b--) {
    digitalWrite(PIN_SER, (w >> b) & 1);
    digitalWrite(PIN_CLK, LOW); delayMicroseconds(1);
    digitalWrite(PIN_CLK, HIGH);                     // a riposo alto: il LED del Wemos resta spento
  }
  digitalWrite(PIN_LATCH, HIGH); delayMicroseconds(1);
  digitalWrite(PIN_LATCH, LOW);
  pinMode(PIN_SER, INPUT);
}

// Selettore a massa = solo RF. Legge la linea dati quando i registri sono a riposo.
bool readRfSwitch() { return !digitalRead(PIN_SER); }

void pulseSection(int i, bool insert) {
  digitalWrite(PIN_OE, HIGH);
  shiftWord(driveWord(i, insert, invMask & (1 << i)));
  coilTicks = pulseMs * 2 + 1;
  digitalWrite(PIN_OE, LOW);
  delay(pulseMs + 1);
  digitalWrite(PIN_OE, HIGH);
  shiftWord(0);
  delay(GAP_MS);
}

float readVin() {
  uint32_t s = 0;
  for (int i = 0; i < 4; i++) s += analogRead(PIN_V24);
  return s / 4.0f / 1023.0f * V24_FULL * cfg.vcal;
}

void notify(const String &s) { msg = s; msgT = millis(); redraw = true; }

// Restituisce "" se tutto bene, altrimenti il motivo
String applyMask(uint8_t to, bool force) {
  vin = readVin();
  if (!vinOk()) return "alimentazione 24 V assente o fuori limite";
  if (!known) force = true;
  Step st[NSEC];
  int n = planSteps(curMask, to, force, st);
  for (int k = 0; k < n; k++) {
    pulseSection(st[k].sec, st[k].insert);
    if (st[k].insert) curMask |= 1 << st[k].sec; else curMask &= ~(1 << st[k].sec);
  }
  known = true;
  sel = curDb(); zeroAsk = false; activityT = millis(); redraw = true;
  return "";
}

String setAtt(int db, bool confirmed) {
  if (db < 0 || db > ATT_MAX) return "valore fuori scala (0-121 dB)";
  if (db == 0 && !confirmed && !(known && curDb() == 0)) return "0 dB richiede conferma";
  return applyMask(dbToMask(db), false);
}

// ================== encoder ==================
int encDelta() {
  static int last = 0;
  int d = (encCount - last) / ENC_STEPS;
  last += d * ENC_STEPS;
  return d;
}

// ================== display ==================
void center(const char *s, int y) { oled.drawStr((128 - oled.getStrWidth(s)) / 2, y, s); }

void draw() {
  char b[32];
  oled.clearBuffer();
  if (zeroAsk) {
    oled.setFont(u8g2_font_helvB14_tr); center("0 dB ?", 18);
    oled.setFont(u8g2_font_6x12_tr); center("Segnale NON attenuato", 34);
    center("Premi = conferma", 49); center("Gira = annulla", 62);
    oled.sendBuffer(); return;
  }
  oled.setFont(u8g2_font_6x12_tr);
  oled.drawStr(0, 9, rfOnly ? "RF" : (apMode ? "AP" : (WiFi.status() == WL_CONNECTED ? "WiFi" : "WiFi...")));
  snprintf(b, sizeof b, "passo %d", stepDb); oled.drawStr(48, 9, b);
  snprintf(b, sizeof b, "%.0fV", vin); oled.drawStr(128 - oled.getStrWidth(b), 9, b);
  bool pending = !known || sel != curDb();
  snprintf(b, sizeof b, "%d", pending ? sel : curDb());
  oled.setFont(u8g2_font_logisoso32_tn);
  int w = oled.getStrWidth(b); int x = (100 - w) / 2;
  oled.drawStr(x, 47, b);
  oled.setFont(u8g2_font_helvB12_tr); oled.drawStr(x + w + 6, 47, "dB");
  oled.setFont(u8g2_font_6x12_tr);
  if (msg.length()) center(msg.c_str(), 62);
  else if (!vinOk()) center("MANCA 24 V", 62);
  else if (pending) {
    if (known) snprintf(b, sizeof b, "ora %d - premi = ok", curDb()); else snprintf(b, sizeof b, "premi = ok");
    center(b, 62);
  } else {
    for (int i = 0; i < NSEC; i++) {                 // stato delle 8 sezioni
      if (curMask & (1 << i)) oled.drawBox(8 + i * 14, 55, 11, 7); else oled.drawFrame(8 + i * 14, 55, 11, 7);
    }
  }
  oled.sendBuffer();
}

// ================== comandi USB ==================
String fmtState() {
  String s = "ATT="; s += known ? String(curDb()) : String("?");
  s += " VIN=" + String(vin, 1) + " MODE=" + (rfOnly ? "RF" : "WIFI") + " PULSE=" + String(pulseMs) + " INV=";
  for (int i = 0; i < NSEC; i++) s += (invMask >> i) & 1;
  return s;
}

String saveWifi(const String &ss, const String &pw) {
  if (ss.length() > 32) return "nome rete troppo lungo";
  if (pw.length() && (pw.length() < 8 || pw.length() > 63)) return "password: 8-63 caratteri";
  strlcpy(cfg.ssid, ss.c_str(), sizeof cfg.ssid); strlcpy(cfg.pass, pw.c_str(), sizeof cfg.pass); saveCfg();
  wSsid = ss; wPass = pw;
  return "";
}
bool wifiRestart = false;      // applicata nel loop, dopo aver risposto

void reply(const String &err) { Serial.println(err.length() ? "ERR " + err : String("OK")); }

void command(String line) {
  line.trim(); if (!line.length()) return;
  activityT = millis();
  int sp = line.indexOf(' ');
  String c = sp < 0 ? line : line.substring(0, sp), a = sp < 0 ? "" : line.substring(sp + 1);
  c.toUpperCase(); a.trim();
  int v = a.toInt(); bool num = a.length() && isDigit(a[0]);

  if (c == "*IDN?") Serial.println("IV3HGA,StepAttenuator,V2,FW" FW_VERSION);
  else if (c == "ATT?") Serial.println(known ? String(curDb()) : String("ERR posizione sconosciuta"));
  else if (c == "ATT" && num) { String u = a; u.toUpperCase(); reply(setAtt(v, u.endsWith(" CONFIRM"))); }
  else if (c == "STAT?") Serial.println(fmtState());
  else if (c == "VIN?") Serial.println(vin, 2);
  else if (c == "RESYNC") reply(applyMask(curMask, true));
  else if (c == "TEST" && num && v >= 1 && v <= NSEC) {
    if (!known) { reply("posizione sconosciuta"); return; }
    uint8_t keep = curMask;
    String e = applyMask(keep ^ (1 << (v - 1)), false);
    if (!e.length()) { delay(600); e = applyMask(keep, false); }
    reply(e);
  }
  else if (c == "PULSE" && num) {
    if (v < 20 || v > 100) reply("impulso 20-100 ms"); else { pulseMs = cfg.pulse = v; saveCfg(); reply(""); }
  }
  else if (c == "INV" && num && v >= 1 && v <= NSEC && a.indexOf(' ') > 0) {
    int on = a.substring(a.indexOf(' ') + 1).toInt();
    if (on) invMask |= 1 << (v - 1); else invMask &= ~(1 << (v - 1));
    cfg.inv = invMask; saveCfg(); reply(applyMask(curMask, true));     // rimette le sezioni nella posizione dichiarata
  }
  else if (c == "VCAL" && num) {                            // VCAL 24.05 = tensione vera misurata col tester
    float k = a.toFloat() / (vin / cfg.vcal);
    if (vin < 5 || k < 0.8 || k > 1.25) reply("misura non plausibile"); else { cfg.vcal = k; saveCfg(); vin = readVin(); reply(""); }
  }
  else if (c == "WIFI?") Serial.println("rete=" + (wSsid.length() ? wSsid : String("-")) + " ap=" + apSsid + " chiave_ap=" + apPass +
                                        (rfOnly ? String(" radio=spenta") : " ip=" + (apMode ? WiFi.softAPIP() : WiFi.localIP()).toString()));
  else if (c == "WIFI") {                                   // WIFI nome rete;password   -  WIFI ; per cancellare
    int k = a.indexOf(';'); if (k < 0) { reply("uso: WIFI rete;password"); return; }
    String e = saveWifi(a.substring(0, k), a.substring(k + 1)); reply(e); wifiRestart = !e.length();
  }
  else if (c == "HELP") Serial.println("*IDN? | ATT? | ATT n | ATT 0 CONFIRM | STAT? | VIN? | TEST 1..8 | RESYNC | PULSE 20..100 | INV 1..8 0/1 | VCAL volt | WIFI? | WIFI rete;password");
  else reply("comando sconosciuto, scrivi HELP");
}

void pollSerial() {
  static String buf;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { String l = buf; buf = ""; command(l); }
    else if (buf.length() < 128) buf += ch;
  }
}

// ================== web ==================
String jesc(const String &s) {
  String o; for (unsigned k = 0; k < s.length(); k++) { char ch = s[k]; if (ch == '"' || ch == '\\') { o += '\\'; o += ch; } else if ((uint8_t)ch >= 32) o += ch; } return o;
}
void sendState() {
  String j = "{\"known\":"; j += known ? "true" : "false";
  j += ",\"att\":" + String(curDb()) + ",\"mask\":" + String(curMask) + ",\"vin\":" + String(vin, 1) + ",\"vok\":" + (vinOk() ? "true" : "false");
  j += ",\"pulse\":" + String(pulseMs) + ",\"inv\":" + String(invMask) + ",\"ssid\":\"" + jesc(wSsid) + "\"}";
  server.sendHeader("Cache-Control", "no-store"); server.send(200, "application/json", j);
}
void sendErr(const String &e) { server.send(409, "application/json", "{\"error\":\"" + jesc(e) + "\"}"); }
// L'intestazione dedicata impedisce ad altri siti aperti nel browser di comandare la scheda
bool guard() { if (server.header("X-StepAtt") == "1") return true; server.send(403, "application/json", "{\"error\":\"manca X-StepAtt\"}"); return false; }

void stopWifi() {
  if (webReady) { server.stop(); MDNS.end(); }
  apMode = false;
  WiFi.softAPdisconnect(true); WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF); WiFi.forceSleepBegin(); delay(1);     // modem spento
}

void startWifi() {
  WiFi.forceSleepWake(); delay(1);
  WiFi.persistent(false); WiFi.setAutoReconnect(true);
  if (wSsid.length()) {
    WiFi.mode(WIFI_STA); WiFi.hostname("stepatt"); WiFi.begin(wSsid.c_str(), wPass.c_str());
    notify("Connessione..."); draw();
    uint32_t t = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t < 12000) { delay(50); if (readRfSwitch()) return; }
  }
  if (WiFi.status() != WL_CONNECTED) {
    apMode = true; WiFi.mode(WIFI_AP);
    if (strlen(cfg.apkey) < 8) { snprintf(cfg.apkey, sizeof cfg.apkey, "%08u", 10000000u + ESP.random() % 90000000u); saveCfg(); }
    apPass = cfg.apkey;
    WiFi.softAP(apSsid.c_str(), apPass.c_str());
    notify("chiave " + apPass);
  } else notify(WiFi.localIP().toString());
  MDNS.begin("stepatt"); MDNS.addService("http", "tcp", 80);
  if (webReady) { server.begin(); return; }
  webReady = true;
  server.collectHeaders("X-StepAtt");
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/set", HTTP_POST, [] {
    if (!guard()) return;
    String a = server.arg("att");
    if (!a.length() || !isDigit(a[0])) { sendErr("manca att"); return; }
    String e = setAtt(a.toInt(), server.arg("confirm") == "1"); if (e.length()) sendErr(e); else sendState();
  });
  server.on("/api/config", HTTP_POST, [] {
    if (!guard()) return;
    int p = server.arg("pulse").toInt(), iv = server.arg("inv").toInt();
    if (p < 20 || p > 100 || iv < 0 || iv > 255) { sendErr("impulso 20-100 ms"); return; }
    pulseMs = cfg.pulse = p; saveCfg();
    if (iv != invMask) { invMask = cfg.inv = iv; saveCfg(); String e = applyMask(curMask, true); if (e.length()) { sendErr(e); return; } }
    sendState();
  });
  server.on("/api/wifi", HTTP_POST, [] {
    if (!guard()) return;
    String e = saveWifi(server.arg("ssid"), server.arg("pass")); if (e.length()) { sendErr(e); return; }
    sendState(); wifiRestart = true;
  });
  server.begin();
}

// ================== avvio ==================
void setup() {
  digitalWrite(PIN_OE, HIGH); pinMode(PIN_OE, OUTPUT); digitalWrite(PIN_OE, HIGH);   // per prima cosa: bobine spente
  WiFi.persistent(false); WiFi.mode(WIFI_OFF); WiFi.forceSleepBegin();                // il WiFi parte solo se richiesto
  digitalWrite(PIN_CLK, HIGH); pinMode(PIN_CLK, OUTPUT); pinMode(PIN_LATCH, OUTPUT); digitalWrite(PIN_LATCH, LOW);
  shiftWord(0);
  pinMode(PIN_ENC_A, INPUT); pinMode(PIN_ENC_B, INPUT); pinMode(PIN_ENC_SW, INPUT);   // pull-up sulla scheda
  Serial.begin(115200); Serial.println();

  EEPROM.begin(256); EEPROM.get(0, cfg);
  if (cfg.magic != CFG_MAGIC) { memset(&cfg, 0, sizeof cfg); cfg.magic = CFG_MAGIC; cfg.pulse = 40; cfg.vcal = 1; saveCfg(); }
  cfg.ssid[32] = cfg.pass[63] = cfg.apkey[11] = 0;
  if (!(cfg.vcal > 0.7f && cfg.vcal < 1.3f)) cfg.vcal = 1;
  pulseMs = constrain(cfg.pulse, 20, 100); invMask = cfg.inv; wSsid = cfg.ssid; wPass = cfg.pass; apPass = cfg.apkey;
  char id[24]; snprintf(id, sizeof id, "StepAtt-%04X", ESP.getChipId() & 0xFFFF); apSsid = id;

  timer1_isr_init(); timer1_attachInterrupt(tickIsr);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); timer1_write(2500);                   // 5 MHz / 2500 = 0,5 ms

  rfOnly = readRfSwitch();
  oled.setBusClock(400000); oled.begin();                                             // SDA = D2, SCL = D1
  oled.clearBuffer(); oled.setFont(u8g2_font_helvB12_tr); center("STEP ATT", 24);
  oled.setFont(u8g2_font_6x12_tr); center("IV3HGA  V" FW_VERSION, 42); center(rfOnly ? "Solo RF" : "WiFi", 58); oled.sendBuffer();

  delay(600); vin = readVin();
  if (vinOk()) applyMask(0xFF, true);                                                 // 121 dB subito, prima del WiFi
  activityT = millis();
  if (!rfOnly) startWifi();
}

void loop() {
  static uint32_t vT = 0, pressT = 0, swT = 0, okT = 0; static bool was = false, longDone = false;
  uint32_t now = millis();

  if (now - vT > 500) {
    vT = now; float v = readVin(); if (fabsf(v - vin) > 0.4f) redraw = true; vin = v;
    if (!vinOk()) okT = now;
    // Prima accensione: appena i 24 V sono stabili porta tutto a 121 dB per proteggere gli strumenti
    if (!known && now - okT > 900) { String e = applyMask(0xFF, true); if (e.length()) notify(e); }
  }

  int d = encDelta();
  if (d) {
    activityT = selT = now; msg = "";
    if (zeroAsk) { zeroAsk = false; sel = curDb(); }
    else sel = constrain(sel + d * stepDb, 0, ATT_MAX);
    redraw = true;
  }

  bool p = btnState;
  if (p && !was) { pressT = now; longDone = false; }
  if (p && !longDone && now - pressT > LONG_PRESS) { longDone = true; stepDb = stepDb == 1 ? 10 : 1; activityT = now; redraw = true; }
  if (!p && was && !longDone) {
    activityT = now; msg = "";
    if (zeroAsk) { String e = setAtt(0, true); zeroAsk = false; if (e.length()) notify("errore: 24 V"); }
    else if (!known || sel != curDb()) {
      if (sel == 0) { zeroAsk = true; zeroT = now; }
      else { String e = setAtt(sel, false); if (e.length()) notify("errore: 24 V"); }
    }
    redraw = true;
  }
  was = p;

  if (zeroAsk && now - zeroT > ZERO_TIMEOUT) { zeroAsk = false; sel = curDb(); redraw = true; }
  if (!zeroAsk && sel != curDb() && now - selT > SEL_TIMEOUT) { sel = curDb(); redraw = true; }   // scelta non confermata
  if (msg.length() && now - msgT > 15000) { msg = ""; redraw = true; }

  // Cambio del selettore: accende o spegne il WiFi senza toccare l'attenuazione
  if (readRfSwitch() != rfOnly) {
    if (now - swT > 150) { rfOnly = !rfOnly; msg = ""; redraw = true; if (rfOnly) stopWifi(); else startWifi(); swT = millis(); }
  } else swT = now;
  if (wifiRestart) { wifiRestart = false; if (!rfOnly) { delay(300); stopWifi(); startWifi(); } }

  pollSerial();
  if (!rfOnly && webReady) { server.handleClient(); MDNS.update(); }
  if (redraw) { redraw = false; draw(); }
  delay(2);
}
