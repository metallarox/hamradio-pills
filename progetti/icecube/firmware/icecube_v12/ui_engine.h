#pragma once
#include <stdint.h>

// Logica del pannello: riceve encoder e stato della macchina, restituisce
// un'azione. Non tocca relè né display, quindi si prova anche sul PC.
enum UiScreen : uint8_t { UI_BOOT, UI_HOME, UI_MENU, UI_NET, UI_RUN, UI_CONFIRM, UI_FINISH, UI_SAFE };
enum UiActionType : uint8_t { ACT_NONE, ACT_START, ACT_FINISH };
struct UiAction { UiActionType type; uint32_t freeze; };

struct UiInput {
  bool connected = false, running = false, finishing = false, finished = false;
  int steps = 0;
  bool click = false, longPress = false;
};

enum { MENU_SMALL, MENU_MEDIUM, MENU_LARGE, MENU_NETWORK, MENU_BACK, MENU_COUNT };
constexpr uint32_t MENU_FREEZE[3] = {60, 180, 300};

struct UiEngine {
  enum : uint32_t { BOOT_OK_MS = 3000, BOOT_MAX_MS = 20000, MENU_MS = 20000, CONFIRM_MS = 15000 };
  UiScreen screen = UI_BOOT;
  int selected = MENU_MEDIUM;
  bool yes = false;
  uint32_t since = 0, connectedAt = 0;
  bool wasConnected = false;

  void go(UiScreen next, uint32_t now) { screen = next; since = now; }
  bool expired(uint32_t now, uint32_t ms) const { return uint32_t(now - since) >= ms; }

  UiAction tick(const UiInput& in, uint32_t now) {
    if (in.connected && !wasConnected) connectedAt = now;
    wasConnected = in.connected;
    bool touched = in.steps || in.click || in.longPress;

    // Prima lo stato vero della macchina: il ciclo si puo' avviare o fermare anche dal web.
    if (in.running) {
      if (in.finishing) { if (screen != UI_FINISH) go(UI_FINISH, now); return {ACT_NONE, 0}; }
      if (screen != UI_RUN && screen != UI_CONFIRM) { go(UI_RUN, now); return {ACT_NONE, 0}; }
    } else if (screen == UI_RUN || screen == UI_CONFIRM || screen == UI_FINISH) {
      go(in.finished ? UI_SAFE : UI_HOME, now);
      return {ACT_NONE, 0};
    }

    switch (screen) {
      case UI_BOOT:
        if (!touched) {
          if ((in.connected && uint32_t(now - connectedAt) >= BOOT_OK_MS) || expired(now, BOOT_MAX_MS)) go(UI_HOME, now);
          break;
        }
        go(UI_HOME, now);
        // fallthrough: i comandi valgono anche durante la connessione
      case UI_HOME:
        if (in.click) return {ACT_START, MENU_FREEZE[MENU_MEDIUM]};
        if (in.steps) { selected = MENU_MEDIUM; go(UI_MENU, now); }
        break;
      case UI_MENU:
        if (in.steps) {
          selected += in.steps;
          if (selected < 0) selected = 0;
          if (selected >= MENU_COUNT) selected = MENU_COUNT - 1;
          since = now;
        }
        if (in.click) {
          if (selected <= MENU_LARGE) { uint32_t f = MENU_FREEZE[selected]; go(UI_HOME, now); return {ACT_START, f}; }
          go(selected == MENU_NETWORK ? UI_NET : UI_HOME, now);
        } else if (in.longPress || expired(now, MENU_MS)) go(UI_HOME, now);
        break;
      case UI_NET:
        if (touched) go(UI_MENU, now);
        else if (expired(now, MENU_MS)) go(UI_HOME, now);
        break;
      case UI_RUN:
        if (in.longPress) { yes = false; go(UI_CONFIRM, now); }
        break;
      case UI_CONFIRM:
        if (in.steps) { yes = in.steps > 0; since = now; }
        if (in.click) { bool stop = yes; go(UI_RUN, now); if (stop) return {ACT_FINISH, 0}; }
        else if (expired(now, CONFIRM_MS)) go(UI_RUN, now);
        break;
      case UI_SAFE:
        if (touched) go(UI_HOME, now);
        break;
      default: break;
    }
    return {ACT_NONE, 0};
  }
};
