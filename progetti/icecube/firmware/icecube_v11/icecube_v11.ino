#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Update.h>
#include <Wire.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <esp_system.h>
#include "web_pages.h"
#include "auto_page.h"
#include "cycle_engine.h"
#include "dispenser_engine.h"
#include "water_engine.h"

// ======================================================
// WIFI
// ======================================================

const char* ssid     = "LA_TUA_RETE";
const char* password = "LA_TUA_PASSWORD";

WebServer server(80);

// ======================================================
// PINOUT ESP32 RELAY X8
// ======================================================
//
// R1 = GPIO32  -> POMPA ACQUA GHIACCIO
// R2 = GPIO33  -> VENTOLA
// R3 = GPIO25  -> AUX (NON VERIFICATO)
// R4 = GPIO26  -> POMPA ACQUA BICCHIERE
// R5 = GPIO27  -> DIREZIONE VITE SCARICO GHIACCIO
// R6 = GPIO14  -> ACCENSIONE VITE SCARICO GHIACCIO
// R7 = GPIO12  -> VALVOLA INVERSIONE TERMICA
// R8 = GPIO13  -> COMPRESSORE
//
// I2C:
// SDA = GPIO21
// SCL = GPIO22
//
// SERVO:
// GPIO23

#define RELAY_R1 32
#define RELAY_R2 33
#define RELAY_R3 25
#define RELAY_R4 26
#define RELAY_R5 27
#define RELAY_R6 14
#define RELAY_R7 12
#define RELAY_R8 13

#define I2C_SDA 21
#define I2C_SCL 22

#define SERVO_PIN 23

// ======================================================
// CONFIGURAZIONE RELÈ
// ======================================================
// Relè ACTIVE HIGH
#define RELAY_ON  HIGH
#define RELAY_OFF LOW

// ======================================================
// SERVO
// ======================================================

Servo vaschettaServo;

int servoPos = 0;
int servoPreset = 90;
bool vaschettaAperta = false;

// ======================================================
// STRUTTURA RELÈ
// ======================================================

struct RelayData {
  uint8_t pin;
  const char* nome;
  bool stato;
};

RelayData relays[8] = {
  {RELAY_R1, "R1 - POMPA ACQUA GHIACCIO", false},
  {RELAY_R2, "R2 - VENTOLA", false},
  {RELAY_R3, "R3 - AUX (NON VERIFICATO)", false},
  {RELAY_R4, "R4 - POMPA ACQUA BICCHIERE", false},
  {RELAY_R5, "R5 - DIREZIONE VITE SCARICO", false},
  {RELAY_R6, "R6 - VITE SCARICO GHIACCIO", false},
  {RELAY_R7, "R7 - VALVOLA INVERSIONE TERMICA", false},
  {RELAY_R8, "R8 - COMPRESSORE", false}
};

// ======================================================
// FUNZIONI BASE
// ======================================================

CycleEngine cycle;
DispenserEngine dispenser;
WaterEngine water;
uint32_t dispenseEpoch = 1;
SemaphoreHandle_t dispenseMutex = nullptr;
bool dispenseTaskReady = false;
// Pending e automatic sono protetti dallo stesso mutex dell'erogatore.
// deiceRequested appartiene soltanto al loop di produzione.
bool autoScrewPending = false;
bool deiceRequested = false;

// Il task dell'erogatore non dipende dalle richieste HTTP.
struct DispenseLock {
  DispenseLock() { if (dispenseMutex) xSemaphoreTake(dispenseMutex, portMAX_DELAY); }
  ~DispenseLock() { if (dispenseMutex) xSemaphoreGive(dispenseMutex); }
};
uint32_t compressorOffAt = 0;
bool otaOK = false, otaWriting = false;

void setRelay(int id, bool state) {
  if (id < 0 || id > 7) return;

  if (id == 7 && relays[id].stato && !state) compressorOffAt = millis();
  relays[id].stato = state;
  digitalWrite(relays[id].pin, state ? RELAY_ON : RELAY_OFF);
}

void spegniTutto() {
  // Spegne subito compressore, pompa e vite; commuta R5 solo dopo.
  for (int i = 0; i < 8; i++) if (i != 4) setRelay(i, false);
  delay(300);
  setRelay(4, false);
}

void setServo(int angle) {
  angle = constrain(angle, 0, SERVO_MAX_ANGLE);
  servoPos = angle;
  vaschettaServo.write(servoPos);
  vaschettaAperta = (servoPos != 0);
}

// ======================================================
// CONTROLLO AUTOMATICO
// ======================================================

uint32_t compressorWait() {
  uint32_t elapsed = millis() - compressorOffAt;
  uint32_t minimum = cycle.cfg.minOff * 1000UL;
  return elapsed >= minimum ? 0 : minimum - elapsed;
}

void applyCycle() {
  // Una sola richiesta della vite per ogni ingresso in DEICE.
  if (cycle.phase != DEICE) deiceRequested = false;
  else if (!deiceRequested) {
    DispenseLock lock;
    deiceRequested = true;
    autoScrewPending = shouldLevel(cycle.cfg.screw, cycle.cycles);
    // Priorità al ciclo di scarico: arresta una eventuale erogazione
    // a pressione mantenuta senza avviarle il ritorno di 5 secondi.
    if (autoScrewPending && dispenser.active()) {
      dispenser.abort(millis());
      setRelay(5, false);
    }
  }
  // Spegnere la pompa prima di muovere la vaschetta o cambiare valvola.
  if (!cycle.pump) setRelay(0, false);
  setRelay(7, cycle.compressor);
  setRelay(6, cycle.valve);
  setRelay(1, cycle.fan);
  static int previousPhase = STOPPED;
  if (servoPos != cycle.angle || (cycle.phase == OVERSHOOT && previousPhase != OVERSHOOT))
    setServo(cycle.angle);
  if (cycle.phase == OVERSHOOT && previousPhase != OVERSHOOT)
    Serial.printf("Overshoot #%lu: servo %d gradi\n", (unsigned long)cycle.overshootCount, cycle.angle);
  previousPhase = cycle.phase;
  if (cycle.pump) setRelay(0, true);
}

void stopCycle() {
  cycle.stop();
  DispenseLock lock;
  dispenseEpoch = dispenseEpoch % 99999999UL + 1; // invalida richieste precedenti
  autoScrewPending = false;
  deiceRequested = false;
  dispenser.reset();
  water.reset();
  spegniTutto();
} 

void applyDispenser() {
  // Mai cambiare R5 quando R6 è alimentato.
  if (!dispenser.motor) setRelay(5, false);
  if (!relays[5].stato && relays[4].stato != dispenser.reverse)
    setRelay(4, dispenser.reverse);
  if (dispenser.motor && relays[4].stato == dispenser.reverse)
    setRelay(5, true);
}

void serviceDispenserLocked() {
  bool connected = WiFi.status() == WL_CONNECTED;
  if (!connected) {
    autoScrewPending = false;
    dispenser.abort(millis());
  }
  if (dispenser.active()) {
    dispenser.tick(millis());
    // Applicare anche il reset finale mentre si passa a DISP_IDLE.
    applyDispenser();
  }
  if (connected && autoScrewPending && !dispenser.active()) {
    // Nessuna inversione a motore alimentato.
    if (!relays[5].stato && dispenser.startAutomatic(millis(), relays[4].stato)) {
      autoScrewPending = false;
      applyDispenser();
    }
  }
}

// Il task indipendente disattiva R4 anche se il server HTTP e' bloccato.
void serviceWaterLocked() {
  if (!water.active()) return; // non interferisce con R4 manuale
  if (WiFi.status() != WL_CONNECTED) {
    water.reset();
    setRelay(3, false);
  } else if (water.tick(millis())) {
    setRelay(3, false);
  }
}

bool autoDischargeComplete() {
  DispenseLock lock;
  return !autoScrewPending && !dispenser.automatic;
}

void dispenserTask(void*) {
  for (;;) {
    { DispenseLock lock; serviceWaterLocked(); serviceDispenserLocked(); }
    vTaskDelay(pdMS_TO_TICKS(10) ? pdMS_TO_TICKS(10) : 1);
  }
}

bool manualAllowed() {
  if (cycle.running() || otaWriting) {
    server.send(409, "text/plain", "Comandi manuali bloccati: arresta il ciclo automatico");
    return false;
  }
  return true;
}

bool parseNumber(const char* name, long minimum, long maximum, long &value) {
  if (!server.hasArg(name)) return false;
  String v = server.arg(name);
  if (!v.length() || v.length() > 8) return false;
  for (unsigned i = 0; i < v.length(); ++i)
    if (v[i] < '0' || v[i] > '9') return false;
  value = v.toInt();
  return value >= minimum && value <= maximum;
}

bool validConfig(const CycleConfig &c) {
  return validCycleConfig(c);
}

void loadConfig() {
  // Prima installazione V10: default esatti della schermata dell'utente.
  Preferences prefs;
  if (prefs.begin("icecycle", true)) {
    CycleConfig loaded;
    if (prefs.getBytesLength("config10") == sizeof(loaded) &&
        prefs.getBytes("config10", &loaded, sizeof(loaded)) == sizeof(loaded) &&
        validConfig(loaded)) cycle.cfg = loaded;
    prefs.end();
  }
  dispenser.configure(cycle.cfg.screw);
}

void handleAutoConfig() {
  if (!manualAllowed()) return;
  bool screwBusy;
  { DispenseLock lock; screwBusy = dispenser.active() || relays[5].stato || autoScrewPending; }
  if (screwBusy) { server.send(409, "text/plain", "Attendi la fine dell'erogazione"); return; }
  CycleConfig next;
  long v;
  for (int i = 0; i < PHASE_COUNT; ++i) {
    String key = "t" + String(i);
    if (!parseNumber(key.c_str(), 1, 86400, v)) {
      server.send(400, "text/plain", "Durate non valide"); return;
    }
    next.seconds[i] = v;
  }
  if (!parseNumber("minOff", 60, 3600, v)) { server.send(400, "text/plain", "Tempo minimo OFF non valido"); return; }
  next.minOff = v;
  if (!parseNumber("highAngle", 0, SERVO_MAX_ANGLE, v)) { server.send(400, "text/plain", "Angolo alto non valido"); return; }
  next.highAngle = v;
  if (!parseNumber("lowAngle", 0, SERVO_MAX_ANGLE, v)) { server.send(400, "text/plain", "Angolo basso non valido"); return; }
  next.lowAngle = v;
  if (!parseNumber("overshootAngle", 0, SERVO_MAX_ANGLE, v)) { server.send(400, "text/plain", "Angolo overshoot non valido"); return; }
  next.overshootAngle = v;
  if (!parseNumber("overshootMs", 0, 60000, v)) { server.send(400, "text/plain", "Tempo overshoot non valido"); return; }
  next.overshootMs = v;
  if (!parseNumber("fan", 0, 1, v)) { server.send(400, "text/plain", "Seleziona la ventola"); return; }
  next.fan = v;
  if (!parseNumber("levelReverseMs", 0, 60000, v)) { server.send(400, "text/plain", "Parametro levelReverseMs non valido"); return; }
  next.screw.levelReverseMs = v;
  if (!parseNumber("levelForwardMs", 0, 60000, v)) { server.send(400, "text/plain", "Parametro levelForwardMs non valido"); return; }
  next.screw.levelForwardMs = v;
  if (!parseNumber("levelEvery", 0, 1000, v)) { server.send(400, "text/plain", "Parametro levelEvery non valido"); return; }
  next.screw.levelEvery = v;
  if (!parseNumber("dispenseReverseMs", 0, 60000, v)) { server.send(400, "text/plain", "Parametro dispenseReverseMs non valido"); return; }
  next.screw.dispenseReverseMs = v;
  if (!parseNumber("dispenseForwardMs", 0, 60000, v)) { server.send(400, "text/plain", "Parametro dispenseForwardMs non valido"); return; }
  next.screw.dispenseForwardMs = v;
  if (!parseNumber("dispenseEvery", 0, 1000, v)) { server.send(400, "text/plain", "Parametro dispenseEvery non valido"); return; }
  next.screw.dispenseEvery = v;
  if (!validConfig(next)) { server.send(400, "text/plain", "Verifica durate e angoli: overshoot deve essere >= posizione congelamento, oppure 0 ms per disabilitarlo"); return; }
  Preferences prefs;
  if (!prefs.begin("icecycle", false)) { server.send(500, "text/plain", "Errore memoria"); return; }
  bool ok = prefs.putBytes("config10", &next, sizeof(next)) == sizeof(next);
  prefs.end();
  if (!ok) { server.send(500, "text/plain", "Salvataggio fallito"); return; }
  cycle.cfg = next;
  { DispenseLock lock; dispenser.configure(next.screw); }
  server.send(200, "text/plain", "Parametri salvati");
}

bool readyForProduction() {
  if (!manualAllowed()) return false;
  if (!dispenseTaskReady) {
    server.send(409, "text/plain", "Task vite non disponibile"); return false;
  }
  bool blocked = false;
  {
    DispenseLock lock;
    for (int i = 0; i < 8; ++i) {
      // R5/R6 già gestiti dall'erogatore possono restare attivi.
      if (dispenser.active() && (i == 4 || i == 5)) continue;
      if (i == 3 && water.active()) continue; // R4 indipendente dalla produzione
      if (relays[i].stato) blocked = true;
    }
  }
  if (blocked) server.send(409, "text/plain", "Arresta i rele manuali prima di avviare il ciclo");
  return !blocked;
}

void handleAutoStart() {
  long next;
  if (!parseNumber("phase", FILL, PHASE_COUNT - 1, next) || !validConfig(cycle.cfg)) {
    server.send(400, "text/plain", "Salva prima una configurazione valida"); return;
  }
  if (!readyForProduction()) return;
  cycle.start(next, millis(), compressorWait(), servoPos);
  applyCycle();
  server.send(200, "text/plain", "Ciclo avviato");
}

void handleQuickStart() {
  long seconds, epoch;
  if (!parseNumber("epoch", 1, 99999999, epoch) || uint32_t(epoch) != dispenseEpoch) {
    server.send(409, "text/plain", "Comando scaduto"); return;
  }
  if (!parseNumber("seconds", 60, 300, seconds) ||
      (seconds != 60 && seconds != 180 && seconds != 300)) {
    server.send(400, "text/plain", "Programma non valido"); return;
  }
  if (!readyForProduction()) return;
  // Modifica solo il congelamento in RAM, non la configurazione salvata.
  cycle.cfg.seconds[FREEZE] = seconds;
  cycle.start(FILL, millis(), compressorWait(), servoPos);
  applyCycle();
  server.send(200, "text/plain", "Ciclo avviato");
}

void handleDispense() {
  if (!dispenseTaskReady || otaWriting || WiFi.status() != WL_CONNECTED) {
    server.send(409, "text/plain", "Erogazione non disponibile"); return;
  }
  long token, epoch;
  if (!parseNumber("token", 1, 99999999, token) ||
      !parseNumber("epoch", 1, 99999999, epoch)) {
    server.send(400, "text/plain", "Comando non valido"); return;
  }
  String action = server.arg("action");
  bool ok = false;
  {
    DispenseLock lock;
    serviceDispenserLocked(); // verifica scadenza prima di accettare keepalive
    if (uint32_t(epoch) == dispenseEpoch && WiFi.status() == WL_CONNECTED) {
      if (action == "start") {
        if (!autoScrewPending && !relays[5].stato)
          ok = dispenser.start(token, millis(), relays[4].stato);
      } else if (action == "hold") {
        ok = dispenser.hold(token, millis());
      } else if (action == "release") {
        ok = dispenser.release(token, millis());
      } else if (action == "cancel") {
        if (dispenser.active() && dispenser.owner == uint32_t(token)) {
          dispenser.abort(millis()); ok = true;
        }
      }
      if (ok) applyDispenser();
    }
  }
  if (!ok) { server.send(409, "text/plain", "Erogazione occupata o comando scaduto"); return; }
  server.send(200, "text/plain", "OK");
}

void handleWater() {
  if (!dispenseTaskReady || otaWriting || WiFi.status() != WL_CONNECTED) {
    server.send(409, "text/plain", "Erogazione acqua non disponibile"); return;
  }
  long token, epoch;
  if (!parseNumber("token", 1, 99999999, token) ||
      !parseNumber("epoch", 1, 99999999, epoch)) {
    server.send(400, "text/plain", "Comando non valido"); return;
  }
  String action = server.arg("action");
  bool ok = false;
  {
    DispenseLock lock;
    serviceWaterLocked();
    if (uint32_t(epoch) == dispenseEpoch && WiFi.status() == WL_CONNECTED) {
      uint32_t now = millis();
      if (action == "start") {
        // Non acquisire una pompa accesa tramite il comando manuale R4.
        if (!relays[3].stato && water.start(token, now)) {
          setRelay(3, true); ok = true;
        }
      } else if (action == "hold") {
        bool wasActive = water.active();
        ok = water.hold(token, now);
        // Il timeout potrebbe essere scattato fra service e hold.
        if (wasActive && !water.active()) setRelay(3, false);
      } else if (action == "release" || action == "cancel") {
        if (water.release(token)) {
          setRelay(3, false); ok = true;
        }
      }
    }
  }
  if (!ok) { server.send(409, "text/plain", "Pompa occupata o comando scaduto"); return; }
  server.send(200, "text/plain", "OK");
}

void handleAutoStatus() {
  uint32_t dispenseCount;
  { DispenseLock lock; dispenseCount = dispenser.completedDispenses; }
  String json = "{";
  json += "\"running\":"; json += cycle.running() ? "true" : "false";
  json += ",\"phase\":" + String(cycle.phase);
  json += ",\"remaining\":" + String((cycle.remaining(millis()) + 999UL) / 1000UL);
  json += ",\"cycles\":" + String(cycle.cycles);
  json += ",\"compressor\":"; json += relays[7].stato ? "true" : "false";
  json += ",\"valveState\":"; json += relays[6].stato ? "true" : "false";
  json += ",\"pump\":"; json += relays[0].stato ? "true" : "false";
  json += ",\"fanState\":"; json += relays[1].stato ? "true" : "false";
  json += ",\"angle\":" + String(servoPos);
  json += ",\"minOff\":" + String(cycle.cfg.minOff);
  json += ",\"highAngle\":" + String(cycle.cfg.highAngle);
  json += ",\"lowAngle\":" + String(cycle.cfg.lowAngle);
  json += ",\"overshootAngle\":" + String(cycle.cfg.overshootAngle);
  json += ",\"overshootMs\":" + String(cycle.cfg.overshootMs);
  json += ",\"fan\":" + String(cycle.cfg.fan ? 1 : 0);
  json += ",\"levelReverseMs\":" + String(cycle.cfg.screw.levelReverseMs);
  json += ",\"levelForwardMs\":" + String(cycle.cfg.screw.levelForwardMs);
  json += ",\"levelEvery\":" + String(cycle.cfg.screw.levelEvery);
  json += ",\"dispenseReverseMs\":" + String(cycle.cfg.screw.dispenseReverseMs);
  json += ",\"dispenseForwardMs\":" + String(cycle.cfg.screw.dispenseForwardMs);
  json += ",\"dispenseEvery\":" + String(cycle.cfg.screw.dispenseEvery);
  json += ",\"overshootCount\":" + String(cycle.overshootCount);
  json += ",\"dispenseCount\":" + String(dispenseCount);
  json += ",\"remainingMs\":" + String(cycle.remaining(millis()));
  json += ",\"times\":[";
  for (int i=0; i<PHASE_COUNT; ++i) { if (i) json += ","; json += String(cycle.cfg.seconds[i]); }
  json += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// ======================================================
// HANDLER RELÈ
// ======================================================

void handleRelay() {
  if (!manualAllowed()) return;
  if (!server.hasArg("id") || !server.hasArg("state")) {
    server.send(400, "text/plain", "Parametri mancanti");
    return;
  }

  long id, state;
  if (!parseNumber("id", 0, 7, id) || !parseNumber("state", 0, 1, state)) {
    server.send(400, "text/plain", "Parametri non validi");
    return;
  }

  if (id == 3) {
    bool busy;
    {
      DispenseLock lock;
      serviceWaterLocked();
      busy = water.active();
      if (!busy) setRelay(3, state == 1);
    }
    if (busy) server.send(409, "text/plain", "Erogazione acqua in funzione");
    else server.send(200, "text/plain", state ? "1" : "0");
    return;
  }
  if (id == 4 || id == 5) {
    int error = 0;
    {
      DispenseLock lock;
      if (dispenser.active() || autoScrewPending) error = 1;
      else if (id == 4 && relays[5].stato && relays[4].stato != (state == 1)) error = 2;
      else setRelay(id, state == 1);
    }
    if (error) server.send(409, "text/plain", error == 1 ? "Erogatore automatico in funzione" : "Spegni prima la vite di scarico");
    else server.send(200, "text/plain", state ? "1" : "0");
    return;
  }
  if (id == 7 && state == 1 && !relays[7].stato && compressorWait()) {
    server.send(409, "text/plain", "Attendi " + String((compressorWait()+999UL)/1000UL) + " s prima di riaccendere il compressore"); return;
  }
  setRelay(id, state == 1);

  server.send(200, "text/plain", state ? "1" : "0");
}

// ======================================================
// ARRESTO TUTTO
// ======================================================

void handleStopAll() {
  stopCycle();
  server.send(200, "text/plain", "OK");
}

// ======================================================
// SERVO
// ======================================================

void handleServo() {
  if (!manualAllowed()) return;
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "Angolo mancante");
    return;
  }

  int angle = server.arg("angle").toInt();
  setServo(angle);

  server.send(200, "text/plain", String(servoPos));
}

// ======================================================
// PRESET SERVO
// ======================================================

void handlePreset() {
  if (!manualAllowed()) return;
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "Angolo mancante");
    return;
  }

  servoPreset = constrain(server.arg("angle").toInt(), 0, SERVO_MAX_ANGLE);

  server.send(200, "text/plain", String(servoPreset));
}

// ======================================================
// TOGGLE VASCHETTA
// ======================================================

void handleVaschetta() {
  if (!manualAllowed()) return;
  if (servoPos == 0) {
    setServo(servoPreset);
  } else {
    setServo(0);
  }

  server.send(200, "text/plain", String(servoPos));
}

// ======================================================
// STATUS JSON
// ======================================================

void handleStatus() {
  bool snapshot[8];
  int dispensePhase;
  bool waterActive;
  uint32_t epoch;
  {
    DispenseLock lock;
    for (int i=0; i<8; ++i) snapshot[i] = relays[i].stato;
    dispensePhase = autoScrewPending ? int(DISP_AUTO_WAIT) : int(dispenser.phase);
    epoch = dispenseEpoch;
    waterActive = water.active();
  }
  String json = "{";

  json += "\"relays\":[";

  for (int i = 0; i < 8; i++) {
    json += snapshot[i] ? "true" : "false";
    if (i < 7) json += ",";
  }

  json += "],";
  json += "\"servo\":" + String(servoPos) + ",";
  json += "\"preset\":" + String(servoPreset) + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"automatic\":"; json += cycle.running() ? "true" : "false";
  json += ",\"phase\":" + String(cycle.phase);
  json += ",\"remaining\":" + String((cycle.remaining(millis()) + 999UL) / 1000UL);
  json += ",\"freeze\":" + String(cycle.cfg.seconds[FREEZE]);
  json += ",\"dispense\":" + String(dispensePhase);
  json += ",\"dispenseEpoch\":" + String(epoch);
  json += ",\"waterActive\":"; json += waterActive ? "true" : "false";
  json += ",\"dispenseReady\":"; json += dispenseTaskReady ? "true" : "false";
  json += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// ======================================================
// OTA
// ======================================================

void handleUpdateUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    stopCycle();
    otaOK = false;
    otaWriting = Update.begin(UPDATE_SIZE_UNKNOWN);
    if (!otaWriting) Update.printError(Serial);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (otaWriting && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
      Update.abort();
      otaWriting = false;
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (otaWriting) otaOK = upload.totalSize > 0 && Update.end(true);
    if (!otaOK) { Update.printError(Serial); Update.abort(); }
    otaWriting = false;
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    otaOK = otaWriting = false;
  }
}

// ======================================================
// SETUP
// ======================================================

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("MACCHINA DEL GHIACCIO");
  Serial.println("==============================");

  // Relè
  for (int i = 0; i < 8; i++) {
    digitalWrite(relays[i].pin, RELAY_OFF);
    pinMode(relays[i].pin, OUTPUT);
    digitalWrite(relays[i].pin, RELAY_OFF);
    relays[i].stato = false;
  }

  compressorOffAt = millis();
  loadConfig();

  // I2C
  Wire.begin(I2C_SDA, I2C_SCL);

  Serial.print("SDA = GPIO");
  Serial.println(I2C_SDA);

  Serial.print("SCL = GPIO");
  Serial.println(I2C_SCL);

  // Servo
  ESP32PWM::allocateTimer(0);
  vaschettaServo.setPeriodHertz(50);
  vaschettaServo.attach(SERVO_PIN, 500, 2400);

  setServo(0);

  Serial.print("Servo = GPIO");
  Serial.println(SERVO_PIN);

  // Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("icecube");
  WiFi.begin(ssid, password);

  Serial.print("Connessione a ");
  Serial.println(ssid);

  int tentativi = 0;

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");

    tentativi++;

    if (tentativi >= 60) {
      Serial.println();
      Serial.println("WiFi non disponibile. Nuovo tentativo...");

      WiFi.disconnect();
      delay(1000);
      WiFi.begin(ssid, password);

      tentativi = 0;
    }
  }

  Serial.println();
  Serial.println("WiFi CONNESSO");

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  // Web server
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", index_html);
  });

  server.on("/auto", HTTP_GET, []() { server.send_P(200, "text/html", auto_html); });
  server.on("/auto/status", HTTP_GET, handleAutoStatus);
  server.on("/auto/config", HTTP_POST, handleAutoConfig);
  server.on("/auto/start", HTTP_POST, handleAutoStart);
  server.on("/auto/quick", HTTP_POST, handleQuickStart);
  server.on("/dispense", HTTP_POST, handleDispense);
  server.on("/water", HTTP_POST, handleWater);
  server.on("/auto/stop", HTTP_POST, handleStopAll);
  server.on("/relay", HTTP_GET, handleRelay);
  server.on("/stopall", HTTP_GET, handleStopAll);
  server.on("/servo", HTTP_GET, handleServo);
  server.on("/preset", HTTP_GET, handlePreset);
  server.on("/vaschetta", HTTP_GET, handleVaschetta);
  server.on("/status", HTTP_GET, handleStatus);

  server.on("/update", HTTP_GET, []() {
    server.send_P(200, "text/html", update_html);
  });

  server.on(
    "/update",
    HTTP_POST,
    []() {
      bool errore = !otaOK || Update.hasError();
      otaOK = false;

      server.sendHeader("Connection", "close");

      if (errore) {
        server.send(500, "text/plain", "ERRORE durante aggiornamento firmware");
      } else {
        server.send(200, "text/plain", "Aggiornamento completato! ESP32 in riavvio...");
        delay(1000);
        ESP.restart();
      }
    },
    handleUpdateUpload
  );

  server.onNotFound([]() {
    server.send(404, "text/plain", "Pagina non trovata");
  });

  dispenseEpoch = esp_random() % 99999999UL + 1;
  dispenseMutex = xSemaphoreCreateMutex();
  if (dispenseMutex) dispenseTaskReady = xTaskCreate(dispenserTask, "iceDispense", 4096, nullptr, 2, nullptr) == pdPASS;
  if (!dispenseTaskReady) Serial.println("Errore: erogatore non disponibile");
  server.begin();
  if (MDNS.begin("icecube")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("http://icecube.local");
  } else {
    Serial.println("Errore avvio mDNS");
  }

  Serial.println();
  Serial.println("Server WEB avviato");
  Serial.print("Apri: http://");
  Serial.println(WiFi.localIP());

  Serial.print("Firmware OTA: http://");
  Serial.print(WiFi.localIP());
  Serial.println("/update");

  Serial.println("==============================");
}

// ======================================================
// LOOP
// ======================================================

void loop() {
  if (cycle.running()) {
    if (WiFi.status() != WL_CONNECTED) stopCycle();
    else { cycle.tick(millis(), autoDischargeComplete()); applyCycle(); }
  }
  server.handleClient();

  static bool wasConnected = true;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    MDNS.end();
    if (MDNS.begin("icecube")) MDNS.addService("http", "tcp", 80);
  }
  wasConnected = connected;

  static unsigned long lastWifiCheck = 0;

  if (millis() - lastWifiCheck > 10000) {
    lastWifiCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi disconnesso - riconnessione...");
      WiFi.reconnect();
    }
  }
}
