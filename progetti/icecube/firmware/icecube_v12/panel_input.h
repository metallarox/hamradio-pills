#pragma once
#include <stdint.h>

// Encoder in quadratura: somma le transizioni valide e scarta i rimbalzi.
struct QuadDecoder {
  uint8_t last = 3;
  int32_t count = 0;
  void begin(bool a, bool b) { last = (a << 1) | b; count = 0; }
  void update(bool a, bool b) {
    static const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
    uint8_t now = (a << 1) | b;
    count += table[(last << 2) | now];
    last = now;
  }
  // Scatti interi; il resto rimane per la lettura successiva.
  int take(int perStep) { int s = count / perStep; count -= s * perStep; return s; }
};

enum ButtonEvent : uint8_t { BTN_PRESS = 1, BTN_RELEASE = 2, BTN_CLICK = 4, BTN_LONG = 8 };

// Pulsante con antirimbalzo. Una pressione lunga non genera anche un click.
struct Button {
  enum : uint32_t { DEBOUNCE_MS = 25, LONG_MS = 1500 };
  bool raw = false, down = false, used = true;
  uint32_t changed = 0, downAt = 0;
  // Se e' gia' premuto all'accensione viene ignorato fino al rilascio.
  void begin(bool pressed, uint32_t now) { raw = down = pressed; used = true; changed = now; }
  uint8_t update(bool pressed, uint32_t now) {
    uint8_t ev = 0;
    if (pressed != raw) { raw = pressed; changed = now; }
    if (raw != down && uint32_t(now - changed) >= DEBOUNCE_MS) {
      down = raw;
      if (down) { downAt = now; used = false; ev |= BTN_PRESS; }
      else { ev |= BTN_RELEASE; if (!used) ev |= BTN_CLICK; used = true; }
    }
    if (down && !used && uint32_t(now - downAt) >= LONG_MS) { used = true; ev |= BTN_LONG; }
    return ev;
  }
};
