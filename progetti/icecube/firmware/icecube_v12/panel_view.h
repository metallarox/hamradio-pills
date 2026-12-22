#pragma once
#include <stdint.h>
#include <stdio.h>
#include "cycle_engine.h"
#include "ui_engine.h"

// Disegno delle schermate 128x64. G e' il display U8g2 (o la sua copia sul PC).
struct PanelStatus {
  UiScreen screen = UI_BOOT;
  int selected = MENU_MEDIUM;
  bool yes = false;
  bool connected = false;
  const char* ssid = "";
  const char* ip = "";
  int rssi = 0;
  int phase = STOPPED, afterOvershoot = PREPARE;
  uint32_t remainingMs = 0, durationMs = 0, finishMs = 0, finishTotalMs = 1, cycles = 0, freeze = 0;
  bool ice = false, iceReturn = false, water = false;
  const char* note = nullptr;
  uint32_t now = 0;
};

inline const char* phaseName(int phase, int after) {
  switch (phase) {
    case WAIT_COMP: return "PAUSA COMPRESS.";
    case FILL: return "CARICO ACQUA";
    case FREEZE: return "CONGELAMENTO";
    case OPEN_TRAY: return "APERTURA";
    case DEICE: return "SGHIACCIO";
    case CLOSE_TRAY: return "CHIUSURA";
    default: return after == CLOSE_TRAY ? "CHIUSURA" : "PREPARAZIONE";
  }
}
inline const char* freezeName(uint32_t s) { return s == 60 ? "piccolo" : s == 180 ? "medio" : s == 300 ? "grande" : "ciclo"; }

template <class G> struct PanelView {
  G& g;
  explicit PanelView(G& d) : g(d) {}
  void small() { g.setFont(u8g2_font_helvR08_tf); }
  void bold() { g.setFont(u8g2_font_helvB08_tf); }
  void large() { g.setFont(u8g2_font_helvB12_tf); }
  void huge() { g.setFont(u8g2_font_helvB18_tf); }
  void center(int y, const char* s) { int w = g.getUTF8Width(s); g.drawUTF8(w < 128 ? (128 - w) / 2 : 0, y, s); }
  void right(int y, const char* s) { g.drawUTF8(125 - g.getUTF8Width(s), y, s); }
  void wifi(bool ok) {
    for (int i = 0; i < 4; ++i) if (ok) g.drawBox(114 + i * 3, 9 - i * 2, 2, 2 + i * 2); else g.drawBox(114 + i * 3, 9, 2, 2);
    if (!ok) { g.drawLine(116, 2, 121, 7); g.drawLine(121, 2, 116, 7); }
  }
  void title(const char* s, bool net) {                    // barra in negativo con lo stato della rete
    g.setDrawColor(1); g.drawBox(0, 0, 128, 13); g.setDrawColor(0); bold(); g.drawUTF8(3, 10, s); wifi(net); g.setDrawColor(1);
  }
  void bar(int y, uint32_t left, uint32_t total) {
    g.drawFrame(4, y, 120, 6);
    uint32_t done = total && left < total ? total - left : 0;
    int w = total ? int(uint64_t(done) * 116 / total) : 0;
    if (w) g.drawBox(6, y + 2, w, 2);
  }
  void clock(int y, uint32_t ms) { char b[16]; uint32_t s = (ms + 999) / 1000; snprintf(b, sizeof b, "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60)); huge(); center(y, b); }

  void boot(const PanelStatus& p) {
    large(); center(16, "IceCube"); g.drawHLine(24, 21, 80); small();
    if (p.connected) { center(34, "Connesso a"); bold(); center(45, p.ssid); }
    else { center(34, "Connessione a"); bold(); center(45, p.ssid);
      int n = (p.now / 400) % 4; for (int i = 0; i < n; ++i) g.drawBox(57 + i * 6, 49, 2, 2); }
    small(); center(62, p.connected ? p.ip : "premi per avviare");
  }
  void home(const PanelStatus& p) {
    title("PRONTA", p.connected); small();
    if (p.connected) { center(25, "Connessa alla rete"); bold(); center(37, p.ssid); }
    else { center(25, "Rete assente:"); center(37, "si usa dal pannello"); }
    g.drawHLine(0, 42, 128); small(); g.drawUTF8(3, 52, "premi"); g.drawUTF8(3, 62, "gira"); bold(); right(52, "avvia medio, 3 min"); right(62, "menu");
  }
  void menu(const PanelStatus& p) {
    static const char* const L[MENU_COUNT] = {"Piccolo", "Medio", "Grande", "Rete", "Indietro"};
    static const char* const R[MENU_COUNT] = {"1 min", "3 min", "5 min", "", ""};
    title("SCEGLI IL CICLO", p.connected);
    int first = p.selected > 3 ? p.selected - 3 : 0;
    for (int i = 0; i < 4; ++i) {
      int k = first + i, y = 14 + i * 12; bool on = k == p.selected;
      if (on) { g.drawBox(0, y, 124, 12); g.setDrawColor(0); }
      if (on) bold(); else small();
      g.drawUTF8(5, y + 10, L[k]); g.drawUTF8(119 - g.getUTF8Width(R[k]), y + 10, R[k]); g.setDrawColor(1);
    }
    g.drawBox(126, 15 + first * 9, 2, 38);
  }
  void network(const PanelStatus& p) {
    title("RETE", p.connected); small();
    if (!p.connected) { center(32, "Non connessa a"); bold(); center(45, p.ssid); small(); center(62, "riprovo da sola"); return; }
    char b[24]; snprintf(b, sizeof b, "%d dBm", p.rssi);
    bold(); g.drawUTF8(3, 26, p.ssid); small(); g.drawUTF8(3, 38, p.ip); right(38, b); g.drawUTF8(3, 50, "http://icecube.local"); center(62, "premi per tornare");
  }
  void run(const PanelStatus& p) {
    title(phaseName(p.phase, p.afterOvershoot), p.connected); clock(37, p.remainingMs); bar(42, p.remainingMs, p.durationMs);
    char b[32]; snprintf(b, sizeof b, "%s, ciclo %lu", freezeName(p.freeze), (unsigned long)(p.cycles + 1));
    small(); g.drawUTF8(3, 61, b); right(61, "tieni: stop");
  }
  void confirm(const PanelStatus& p) {
    title("ARRESTARE?", p.connected); small(); center(25, "Scarico l'acqua e faccio"); center(36, "lo sghiaccio, poi mi fermo");
    bold();
    for (int i = 0; i < 2; ++i) { int x = i ? 68 : 8; bool on = p.yes == (i == 1);
      if (on) { g.drawBox(x, 45, 52, 16); g.setDrawColor(0); } else g.drawFrame(x, 45, 52, 16);
      const char* t = i ? "Sì" : "No"; g.drawUTF8(x + 26 - g.getUTF8Width(t) / 2, 57, t); g.setDrawColor(1); }
  }
  void finish(const PanelStatus& p) {
    title("ARRESTO IN CORSO", p.connected); clock(37, p.finishMs); bar(42, p.finishMs, p.finishTotalMs); small();
    g.drawUTF8(3, 61, p.phase == DEICE ? "sghiaccio" : "scarico"); bold(); right(61, "non spegnere");
  }
  void safe() {
    g.drawFrame(0, 0, 128, 64); g.drawFrame(2, 2, 124, 60); small(); center(17, "Arresto completato"); large(); center(34, "Puoi spegnere"); center(52, "la macchina");
  }
  void dispense(const PanelStatus& p) {
    title("EROGAZIONE", p.connected); large();
    if (p.ice && p.water) { center(28, "GHIACCIO"); center(44, "e ACQUA"); }
    else { huge(); center(40, p.ice ? "GHIACCIO" : "ACQUA"); }
    int n = (p.now / 200) % 6; for (int i = 0; i < 6; ++i) if (i == n) g.drawBox(38 + i * 9, 49, 7, 3); else g.drawFrame(38 + i * 9, 49, 7, 3);
    small(); center(62, "rilascia per fermare");
  }
  void returning(const PanelStatus& p) { title("EROGAZIONE", p.connected); large(); center(35, "Attendi"); small(); center(52, "la vite torna indietro"); }

  void draw(const PanelStatus& p) {
    g.clearBuffer(); g.setDrawColor(1);
    if (p.ice || p.water) dispense(p);
    else if (p.iceReturn) returning(p);
    else switch (p.screen) {
      case UI_BOOT: boot(p); break;
      case UI_HOME: home(p); break;
      case UI_MENU: menu(p); break;
      case UI_NET: network(p); break;
      case UI_RUN: run(p); break;
      case UI_CONFIRM: confirm(p); break;
      case UI_FINISH: finish(p); break;
      case UI_SAFE: safe(); break;
    }
    if (p.note) { g.setDrawColor(0); g.drawBox(0, 14, 128, 50); g.setDrawColor(1); g.drawFrame(3, 19, 122, 26); bold(); center(35, p.note); }
    g.sendBuffer();
  }
  void update() { g.clearBuffer(); g.setDrawColor(1); large(); center(26, "Aggiornamento"); small(); center(42, "firmware in corso"); center(56, "non spegnere"); g.sendBuffer(); }
};
