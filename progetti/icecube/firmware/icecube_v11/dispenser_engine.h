#pragma once
#include <stdint.h>
#include "screw_config.h"

// R5 OFF = avanti, R5 ON = indietro. Stesso sequenziatore per i movimenti
// automatici e l'assestamento dopo un'erogazione a pressione mantenuta.
enum DispensePhase {
  DISP_IDLE, DISP_START_PAUSE, DISP_FWD_SETTLE, DISP_FORWARD,
  DISP_REVERSE_PAUSE, DISP_REV_SETTLE, DISP_REVERSE, DISP_END_PAUSE,
  DISP_AUTO_START_PAUSE, DISP_AUTO_REV_SETTLE, DISP_AUTO_REVERSE,
  DISP_AUTO_SWITCH_PAUSE, DISP_AUTO_FWD_SETTLE, DISP_AUTO_FORWARD,
  DISP_AUTO_WAIT,
  DISP_POST_SWITCH_PAUSE, DISP_POST_FWD_SETTLE, DISP_POST_FORWARD
};

struct DispenserEngine {
  enum : uint32_t { DEADMAN_MS = 1200, SWITCH_PAUSE_MS = 300, SETTLE_MS = 150 };
  DispensePhase phase = DISP_IDLE;
  uint32_t since = 0, lastHold = 0, owner = 0;
  uint32_t reverseMs = 0, forwardMs = 0;
  uint32_t completedDispenses = 0, dispenseSinceSettlement = 0;
  ScrewConfig cfg;
  bool motor = false, reverse = false, automatic = false;

  bool active() const { return phase != DISP_IDLE; }
  bool holding() const {
    return phase == DISP_START_PAUSE || phase == DISP_FWD_SETTLE || phase == DISP_FORWARD;
  }
  void configure(const ScrewConfig& next) {
    // Solo a motore fermo e sequenza inattiva.
    if (!active()) {cfg=next; dispenseSinceSettlement=0;}
  }
  void enter(DispensePhase next, uint32_t now) { phase=next; since=now; }
  bool start(uint32_t token, uint32_t now, bool currentDirection) {
    if (!token || active()) return false;
    owner=token; lastHold=now; motor=false; reverse=currentDirection; automatic=false;
    enter(DISP_START_PAUSE,now); return true;
  }
  bool startAutomatic(uint32_t now, bool currentDirection) {
    if (active() || (!cfg.levelReverseMs && !cfg.levelForwardMs)) return false;
    owner=0; motor=false; reverse=currentDirection; automatic=true;
    reverseMs=cfg.levelReverseMs; forwardMs=cfg.levelForwardMs;
    enter(DISP_AUTO_START_PAUSE,now); return true;
  }
  bool hold(uint32_t token,uint32_t now) {
    if (!holding() || owner!=token || now-lastHold>=DEADMAN_MS) return false;
    lastHold=now; return true;
  }
  bool release(uint32_t token,uint32_t now) {
    if (!holding() || owner!=token || now-lastHold>=DEADMAN_MS) return false;
    bool hadForward = phase==DISP_FORWARD;
    motor=false;
    if (hadForward) {
      ++completedDispenses;
      if (cfg.dispenseEvery && ++dispenseSinceSettlement >= cfg.dispenseEvery) {
        dispenseSinceSettlement=0;
        reverseMs=cfg.dispenseReverseMs; forwardMs=cfg.dispenseForwardMs;
        if (reverseMs) {enter(DISP_REVERSE_PAUSE,now);return true;}
        if (forwardMs) {enter(DISP_POST_SWITCH_PAUSE,now);return true;}
      }
    }
    enter(DISP_END_PAUSE,now);
    return true;
  }
  void abort(uint32_t now) {
    if (!active() || phase==DISP_END_PAUSE) return;
    motor=false; enter(DISP_END_PAUSE,now);
  }
  void reset() { phase=DISP_IDLE; owner=0; motor=reverse=automatic=false; }
  void tick(uint32_t now) {
    if (holding() && now-lastHold>=DEADMAN_MS) { abort(now); return; }
    uint32_t elapsed=now-since;
    switch(phase) {
      case DISP_START_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reverse=false;enter(DISP_FWD_SETTLE,now);} break;
      case DISP_FWD_SETTLE:
        if(elapsed>=SETTLE_MS){motor=true;enter(DISP_FORWARD,now);} break;
      case DISP_REVERSE_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reverse=true;enter(DISP_REV_SETTLE,now);} break;
      case DISP_REV_SETTLE:
        if(elapsed>=SETTLE_MS){motor=true;enter(DISP_REVERSE,now);} break;
      case DISP_REVERSE:
        if(elapsed>=reverseMs){motor=false;enter(forwardMs?DISP_POST_SWITCH_PAUSE:DISP_END_PAUSE,now);} break;
      case DISP_POST_SWITCH_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reverse=false;enter(DISP_POST_FWD_SETTLE,now);} break;
      case DISP_POST_FWD_SETTLE:
        if(elapsed>=SETTLE_MS){motor=true;enter(DISP_POST_FORWARD,now);} break;
      case DISP_POST_FORWARD:
        if(elapsed>=forwardMs){motor=false;enter(DISP_END_PAUSE,now);} break;
      case DISP_AUTO_START_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reverse=reverseMs!=0;enter(reverseMs?DISP_AUTO_REV_SETTLE:DISP_AUTO_FWD_SETTLE,now);} break;
      case DISP_AUTO_REV_SETTLE:
        if(elapsed>=SETTLE_MS){motor=true;enter(DISP_AUTO_REVERSE,now);} break;
      case DISP_AUTO_REVERSE:
        if(elapsed>=reverseMs){motor=false;enter(forwardMs?DISP_AUTO_SWITCH_PAUSE:DISP_END_PAUSE,now);} break;
      case DISP_AUTO_SWITCH_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reverse=false;enter(DISP_AUTO_FWD_SETTLE,now);} break;
      case DISP_AUTO_FWD_SETTLE:
        if(elapsed>=SETTLE_MS){motor=true;enter(DISP_AUTO_FORWARD,now);} break;
      case DISP_AUTO_FORWARD:
        if(elapsed>=forwardMs){motor=false;enter(DISP_END_PAUSE,now);} break;
      case DISP_END_PAUSE:
        if(elapsed>=SWITCH_PAUSE_MS){reset();} break;
      default: break;
    }
  }
};
