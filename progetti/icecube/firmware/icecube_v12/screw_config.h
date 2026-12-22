#pragma once
#include <stdint.h>
struct ScrewConfig {
  uint32_t levelReverseMs = 4000;
  uint32_t levelForwardMs = 500;
  uint32_t levelEvery = 1;    // 0 = disabilitato
  uint32_t dispenseReverseMs = 5000;
  uint32_t dispenseForwardMs = 0;
  uint32_t dispenseEvery = 1; // 0 = disabilitato
};
inline bool validScrewConfig(const ScrewConfig& c) {
  return c.levelReverseMs <= 60000 && c.levelForwardMs <= 60000 &&
    c.dispenseReverseMs <= 60000 && c.dispenseForwardMs <= 60000 &&
    c.levelEvery <= 1000 && c.dispenseEvery <= 1000;
}
inline bool shouldLevel(const ScrewConfig& c, uint32_t completedCycles) {
  return c.levelEvery && (c.levelReverseMs || c.levelForwardMs) &&
         ((completedCycles % c.levelEvery)+1 == c.levelEvery);
}
