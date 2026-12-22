#pragma once
#include <stdint.h>

// Comando a pressione mantenuta, indipendente dal ciclo e dalla vite.
struct WaterEngine {
  static constexpr uint32_t timeoutMs = 1200;
  uint32_t owner = 0, lastHold = 0;
  bool active() const { return owner != 0; }
  void reset() { owner = 0; lastHold = 0; }
  bool start(uint32_t token, uint32_t now) {
    if (!token || active()) return false;
    owner = token; lastHold = now; return true;
  }
  bool tick(uint32_t now) {
    if (active() && uint32_t(now - lastHold) >= timeoutMs) {
      reset(); return true;
    }
    return false;
  }
  bool hold(uint32_t token, uint32_t now) {
    tick(now);
    if (!active() || token != owner) return false;
    lastHold = now; return true;
  }
  bool release(uint32_t token) {
    if (!active() || token != owner) return false;
    reset(); return true;
  }
};
