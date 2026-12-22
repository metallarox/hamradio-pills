#pragma once
#include <stdint.h>
#include "screw_config.h"

// Durate delle cinque fasi in secondi, overshoot in millisecondi.
enum CyclePhase {
  OVERSHOOT_MOVE = -5, OVERSHOOT = -4, STOPPED = -3, WAIT_COMP = -2, PREPARE = -1,
  FILL = 0, FREEZE = 1, OPEN_TRAY = 2, DEICE = 3, CLOSE_TRAY = 4,
  PHASE_COUNT = 5
};

constexpr int SERVO_MAX_ANGLE = 150;

struct CycleConfig {
  uint32_t seconds[PHASE_COUNT] = {15, 60, 3, 10, 3};
  uint32_t minOff = 60;
  int highAngle = 132;
  int lowAngle = 0;
  bool fan = true;
  int overshootAngle = 145;
  uint32_t overshootMs = 500;
  ScrewConfig screw;
};

inline bool validCycleConfig(const CycleConfig &c) {
  for (int i=0; i<PHASE_COUNT; ++i) {
    if (c.seconds[i] == 0 || c.seconds[i] > 86400) return false;
  }
  return validScrewConfig(c.screw) && c.minOff >= 60 && c.minOff <= 3600 &&
         c.highAngle >= 0 && c.highAngle <= SERVO_MAX_ANGLE &&
         c.lowAngle >= 0 && c.lowAngle <= SERVO_MAX_ANGLE &&
         c.overshootAngle >= 0 && c.overshootAngle <= SERVO_MAX_ANGLE &&
         c.overshootMs <= 60000 &&
         (c.overshootMs == 0 || c.overshootAngle >= c.highAngle);
}

struct CycleEngine {
  CycleConfig cfg;
  int phase = STOPPED;
  int startPhase = FILL;
  int afterOvershoot = PREPARE;
  uint32_t started = 0, duration = 0, cycles = 0, overshootCount = 0;
  bool compressor = false, valve = false, pump = false, fan = false;
  int angle = 0;
  // Arresto con scarico: finishing mentre svuota, finished quando si puo' spegnere.
  bool finishing = false, finished = false, finishDry = false;

  bool running() const { return phase != STOPPED; }
  uint32_t remaining(uint32_t now) const {
    uint32_t elapsed = now - started;
    return elapsed >= duration ? 0 : duration - elapsed;
  }
  void stop() {
    phase = STOPPED;
    compressor = valve = pump = fan = false;
    duration = 0;
    finishing = finished = finishDry = false;
  }
  // Vaschetta a 0 gradi per scaricare l'acqua, sghiaccio come nel ciclo, poi tutto spento.
  void requestFinish(uint32_t now) {
    if (!running() || finishing) return;
    finishing = true;
    // Gia' in apertura o sghiaccio: basta non richiudere.
    if (phase == OPEN_TRAY || phase == DEICE) return;
    // Compressore ancora in pausa: niente gas caldo, si scarica soltanto l'acqua.
    if (!compressor) {
      finishDry = true;
      phase = OPEN_TRAY; started = now; duration = cfg.seconds[OPEN_TRAY] * 1000UL;
      angle = cfg.lowAngle; valve = pump = fan = false;
      return;
    }
    enterOrdinary(OPEN_TRAY, now);
  }
  uint32_t finishTotal() const { return (cfg.seconds[OPEN_TRAY] + (finishDry ? 0 : cfg.seconds[DEICE])) * 1000UL; }
  uint32_t finishRemaining(uint32_t now) const {
    return remaining(now) + (phase == OPEN_TRAY && !finishDry ? cfg.seconds[DEICE] * 1000UL : 0);
  }
  // Fase ordinaria senza innescare un secondo overshoot.
  void enterOrdinary(int next, uint32_t now) {
    phase = next;
    started = now;
    duration = cfg.seconds[next] * 1000UL;
    compressor = true;
    fan = cfg.fan;
    pump = next == FILL;
    valve = next == DEICE;
    angle = (next == OPEN_TRAY || next == DEICE) ? cfg.lowAngle : cfg.highAngle;
  }
  void enterPrepare(uint32_t now, bool open) {
    phase = PREPARE;
    started = now;
    compressor = true;
    fan = cfg.fan;
    pump = valve = false;
    angle = open ? cfg.lowAngle : cfg.highAngle;
    duration = cfg.seconds[open ? OPEN_TRAY : CLOSE_TRAY] * 1000UL;
  }
  void finishOvershoot(uint32_t now) {
    if (afterOvershoot == PREPARE) enterPrepare(now, false);
    else enterOrdinary(CLOSE_TRAY, now);
  }
  void beginOvershoot(int next, uint32_t now) {
    afterOvershoot = next;
    if (!cfg.overshootMs) { finishOvershoot(now); return; }
    phase = OVERSHOOT_MOVE;
    started = now;
    // Avvicinamento alla posizione normale: il breve impulso di overshoot
    // parte da 132°, non da 0°, evitando di tenerlo a 145° per 3 secondi.
    duration = cfg.seconds[CLOSE_TRAY] * 1000UL;
    compressor = true;
    fan = cfg.fan;
    pump = valve = false;
    angle = cfg.highAngle;
  }
  void enter(int next, uint32_t now) {
    if (next == CLOSE_TRAY) beginOvershoot(CLOSE_TRAY, now);
    else enterOrdinary(next, now);
  }
  void prepare(uint32_t now) {
    // All'inizio e ad ogni nuova chiusura: overshoot e ritorno alla
    // posizione di congelamento, sempre prima di avviare la pompa.
    if (startPhase == FILL || startPhase == FREEZE)
      beginOvershoot(PREPARE, now);
    else if (startPhase == DEICE) enterPrepare(now, true);
    else enter(startPhase, now);
  }
  void start(int next, uint32_t now, uint32_t waitMs, int currentAngle) {
    if (next < FILL || next >= PHASE_COUNT) return;
    cycles = 0;
    overshootCount = 0;
    finishing = finished = finishDry = false;
    startPhase = next;
    angle = currentAngle;
    compressor = valve = pump = fan = false;
    if (waitMs) {
      phase = WAIT_COMP;
      started = now;
      duration = waitMs;
    } else prepare(now);
  }
  void tick(uint32_t now, bool dischargeComplete = true) {
    if (!running() || remaining(now)) return;
    if (phase == WAIT_COMP) { prepare(now); return; }
    if (phase == OVERSHOOT_MOVE) { phase=OVERSHOOT; angle=cfg.overshootAngle; ++overshootCount; started=now; duration=cfg.overshootMs; return; }
    if (phase == OVERSHOOT) { finishOvershoot(now); return; }
    if (phase == PREPARE) { enter(startPhase, now); return; }
    // Lo sghiaccio termico non viene prolungato se la vite non ha finito.
    if (phase == DEICE && !dischargeComplete) { valve=false; return; }
    if (finishing && (phase == DEICE || finishDry)) { stop(); finished = true; return; }
    if (phase == CLOSE_TRAY) { ++cycles; enter(FILL, now); }
    else enter(phase + 1, now);
  }
};
