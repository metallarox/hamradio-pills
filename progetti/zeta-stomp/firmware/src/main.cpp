/*
  Pedaliera custom per LilyGO T-Display S3
  16 footswitch (2x PCF8574) + 6 manopole + 2 pedali espressione (2x ADS1115)
  16 LED WS2812 (uno per footswitch) + memoria FRAM per banco/manopola
  MIDI USB nativo verso Raspberry Pi / Guitarix

  IMPORTANTE: richiede USB in modalita' OTG (vedi platformio.ini,
  ARDUINO_USB_MODE=0). Con la modalita' sbagliata questo file non fa nulla
  di utile (vedi il blocco #if qui sotto, che e' lo stesso schema
  dell'esempio ufficiale Espressif).
*/

#include <Arduino.h>

#if ARDUINO_USB_MODE
#warning "Questo firmware richiede ARDUINO_USB_MODE=0 (USB-OTG) in platformio.ini"
void setup() {}
void loop() {}
#else

#include <Wire.h>
#include <math.h>
#include <Adafruit_FRAM_I2C.h>
#include <FastLED.h>
#include "USB.h"
#include "USBMIDI.h"
#include <Adafruit_ADS1X15.h>
#include <Arduino_GFX_Library.h>
#include <BLEMidi.h>
#include <NimBLEDevice.h>
#include "config.h"

USBMIDI MIDI("Pedaliera Chitarra");
HardwareSerial MidiDin(1);   // UART dedicata all'uscita MIDI DIN 5 poli
Adafruit_FRAM_I2C fram;
bool framOk = false;
CRGB leds[NUM_LEDS];
bool programmingMode = false;  // agganciato gia' ai colori LED, la logica vera arriva con l'encoder
float analogSmooth[NUM_ANALOG];
uint8_t analogLastSentMidi[NUM_ANALOG];
bool analogPrimed = false;

// ======================================================================
// MONITOR DI MEMORIA (solo a display, nessun log su USB/seriale)
// ======================================================================
// Tiene traccia della RAM libera minima mai vista, cosi' l'indicatore in
// alto a destra su ogni schermata (drawRamCorner(), vicino a updateDisplay())
// puo' diventare rosso se in un qualunque momento del boot si e' scesi sotto
// la soglia di avviso (HEAP_WARNING_THRESHOLD in config.h).
uint32_t minFreeHeapEver = UINT32_MAX;
bool bootLowRamWarning = false;

void trackHeapStatus() {
  uint32_t freeHeap = ESP.getFreeHeap();
  if (freeHeap < minFreeHeapEver) minFreeHeapEver = freeHeap;
  if (freeHeap < HEAP_WARNING_THRESHOLD) bootLowRamWarning = true;
}

// ======================================================================
// DISPLAY (T-Display S3, bus parallelo 8080 a 8 bit)
// Pin presi dal pin_config.h ufficiale LilyGO per la T-Display S3 (non-touch).
// Se lo schermo resta nero, verifica questi valori contro:
// https://github.com/Xinyuan-LilyGO/T-Display-S3/blob/main/examples/factory/pin_config.h
// ======================================================================
#define PIN_LCD_BL            38
#define PIN_LCD_D0             39
#define PIN_LCD_D1             40
#define PIN_LCD_D2             41
#define PIN_LCD_D3             42
#define PIN_LCD_D4             45
#define PIN_LCD_D5             46
#define PIN_LCD_D6             47
#define PIN_LCD_D7             48
#define PIN_LCD_RES             5
#define PIN_LCD_CS              6
#define PIN_LCD_DC              7
#define PIN_LCD_WR              8
#define PIN_LCD_RD              9
#define PIN_PERIPHERAL_POWER   15   // deve andare HIGH prima di usare display/periferiche

Arduino_DataBus *bus = new Arduino_ESP32PAR8Q(
    PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_WR, PIN_LCD_RD,
    PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
    PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, PIN_LCD_RES, 1 /* rotazione: orizzontale */, true /* IPS */,
    170, 320, 35, 0, 35, 0);

// Dichiarata qui (definita piu' sotto, vicino a updateDisplay()) perche'
// viene richiamata da updateMenuDisplay() e updateDiagnosticDisplay(), che
// nel file compaiono prima della sua definizione.
void drawRamCorner();
void drawBatteryCorner();
void drawBleCorner();

// ======================================================================
// ADC ESTERNI (ADS1115 x2, 4 canali ciascuno = 8 totali)
// ======================================================================
Adafruit_ADS1115 ads1;
Adafruit_ADS1115 ads2;
Adafruit_ADS1115 ads3;
Adafruit_ADS1115 ads4;  // dedicato al voltmetro alimentazione (solo canale 0 usato)
bool ads1Ok = false;
bool ads2Ok = false;
bool ads3Ok = false;
bool ads4Ok = false;

// ======================================================================
// LOG DIAGNOSTICO DEGLI ULTIMI MESSAGGI MIDI (per la pagina 3 della diagnostica)
// ======================================================================
struct MidiLogEntry { char text[24] = ""; };
MidiLogEntry midiLog[MIDI_LOG_SIZE];
int midiLogHead = 0;

void logMidiEntry(const char* text) {
  strncpy(midiLog[midiLogHead].text, text, sizeof(midiLog[midiLogHead].text) - 1);
  midiLog[midiLogHead].text[sizeof(midiLog[midiLogHead].text) - 1] = '\0';
  midiLogHead = (midiLogHead + 1) % MIDI_LOG_SIZE;
}

// ======================================================================
// INVIO MIDI: ogni messaggio esce sia su USB sia sul DIN fisico
// ======================================================================
void sendCC(uint8_t cc, uint8_t value) {
  MIDI.controlChange(cc, value);
  MidiDin.write(0xB0);
  MidiDin.write(cc);
  MidiDin.write(value);
  if (BLEMidiServer.isConnected()) {
    BLEMidiServer.controlChange(0, cc, value);  // canale 0 (=canale 1), come USB e DIN
  }
  char buf[24];
  snprintf(buf, sizeof(buf), "CC%3d = %3d", cc, value);
  logMidiEntry(buf);
}

void sendPC(uint8_t program) {
  MIDI.programChange(program);
  MidiDin.write(0xC0);
  MidiDin.write(program);
  if (BLEMidiServer.isConnected()) {
    BLEMidiServer.programChange(0, program);
  }
  char buf[24];
  snprintf(buf, sizeof(buf), "PC = %d", program);
  logMidiEntry(buf);
}

// ======================================================================
// STATO SWITCH (con debounce)
// ======================================================================
struct SwitchState {
  bool stable;           // stato confermato (true = premuto)
  bool lastRaw;          // ultima lettura grezza
  uint32_t lastChangeMs; // timestamp dell'ultimo cambiamento grezzo
  bool toggleOn;         // stato corrente, solo per switch di tipo TOGGLE_CC
};
SwitchState switches[NUM_SWITCHES];

uint8_t readPCF8574(uint8_t addr) {
  Wire.requestFrom((int)addr, 1);
  if (Wire.available()) {
    return Wire.read();
  }
  return 0xFF;  // in caso di errore I2C, assume "nessuno premuto" (fail-safe)
}

// ======================================================================
// STATO PER IL DISPLAY
// ======================================================================
String currentBankLabel = "--";
String lastToggleLabel = "--";
bool lastToggleState = false;
String lastKnobLabel = "--";
int lastKnobValue = 0;
bool displayDirty = true;

bool bankDynamicMode[NUM_BANKS];            // true = manopole seguono l'effetto attivo
bool bankPriorityLastActivated[NUM_BANKS];  // true = "ultimo attivato", false = "scelta singola"

// ======================================================================
// BANCHI E PICKUP (manopole in modalita' FISSA: una memoria per banco)
// + MEMORIA PER-EFFETTO (manopole in modalita' DINAMICA: una memoria per
// banco E per effetto, cosi' Chorus e Distorsore possono avere impostazioni
// diverse anche se usano la stessa manopola fisica).
// Tutto salvato su FRAM: scrittura immediata ad ogni cambiamento, nessun
// limite pratico di cicli di scrittura (a differenza della flash NVS).
// ======================================================================
#define FRAM_ADDR_MAGIC         0
#define FRAM_ADDR_DATA          1                                       // NUM_BANKS*NUM_POTS byte
#define FRAM_ADDR_EFFECT_DATA   (FRAM_ADDR_DATA + NUM_BANKS * NUM_POTS) // NUM_BANKS*NUM_SWITCHES*NUM_POTS byte
#define FRAM_ADDR_SESSION_MAGIC (FRAM_ADDR_EFFECT_DATA + NUM_BANKS * NUM_SWITCHES * NUM_POTS)
#define FRAM_ADDR_SESSION_DATA  (FRAM_ADDR_SESSION_MAGIC + 1)
#define FRAM_SESSION_MAGIC_BYTE 0x5A
// Contenuto da FRAM_ADDR_SESSION_DATA:
//   [0 .. NUM_BANKS-1]                           bankDynamicMode
//   [NUM_BANKS .. 2*NUM_BANKS-1]                 bankPriorityLastActivated
//   [2*NUM_BANKS .. 2*NUM_BANKS+NUM_SWITCHES-1]  switches[].toggleOn
//   [2*NUM_BANKS+NUM_SWITCHES]                    currentBank
//   [2*NUM_BANKS+NUM_SWITCHES+1]                  focusedEffect (0xFF = nessuno)
#define FRAM_ADDR_TEXT_SCALE    (FRAM_ADDR_SESSION_DATA + 2 * NUM_BANKS + NUM_SWITCHES + 2)
#define FRAM_ADDR_GUITARIX_BANK (FRAM_ADDR_TEXT_SCALE + 1)
#define FRAM_ADDR_BANK_TOGGLES  (FRAM_ADDR_GUITARIX_BANK + 1)  // NUM_BANKS byte: 1 bitmask per banco
                                                                 // (bit i = stato dell'effetto TOGGLE_CC i-esimo)
#define FRAM_ADDR_LED_BRIGHTNESS (FRAM_ADDR_BANK_TOGGLES + NUM_BANKS)
#define FRAM_MAGIC_BYTE   0xA5

uint8_t bankValues[NUM_BANKS][NUM_POTS];                  // modalita' fissa: valore per banco+manopola
uint8_t effectValues[NUM_BANKS][NUM_SWITCHES][NUM_POTS];  // modalita' dinamica: valore per banco+effetto+manopola
uint8_t bankToggleMask[NUM_BANKS];  // bit i = stato acceso/spento dell'i-esimo effetto TOGGLE_CC, per banco
bool pickupEngaged[NUM_POTS];             // true = la manopola ha "agganciato" il valore, controlla dal vivo
int currentBank = 0;
int focusedEffect = -1;  // indice in SWITCH_MAP dell'effetto che possiede le manopole in modalita' dinamica, -1 = nessuno

// Rimanda a Guitarix (e aggiorna switches[].toggleOn/i LED) lo stato ON/OFF
// degli effetti salvato per QUESTO banco, cosi' il pedale forza sempre
// Guitarix nello stato che ci aspettiamo -- indipendentemente da cosa il
// preset stesso ricorda al suo interno (Guitarix non tiene sincronizzati i
// suoi preset con lo stato reale via MIDI in modo affidabile: la sua
// funzione di feedback MIDI ha un bug noto proprio nel cambio preset).
void applyBankToggleState(int bank) {
  uint8_t mask = bankToggleMask[bank];
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type != TOGGLE_CC) continue;
    bool on = (mask >> i) & 0x01;
    switches[i].toggleOn = on;
    sendCC(SWITCH_MAP[i].number, on ? SWITCH_MAP[i].value_on : SWITCH_MAP[i].value_off);
  }
}

// Ricostruisce la maschera dallo stato attuale di switches[] e la salva per
// il banco indicato. Va chiamata ogni volta che un effetto TOGGLE_CC cambia
// stato mentre si e' su quel banco, cosi' il pedale "impara" da solo cosa
// lasci acceso/spento, senza bisogno di una configurazione manuale iniziale.
void saveBankToggleState(int bank) {
  uint8_t mask = 0;
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type != TOGGLE_CC) continue;
    if (switches[i].toggleOn) mask |= (1 << i);
  }
  bankToggleMask[bank] = mask;
  if (framOk) fram.write(FRAM_ADDR_BANK_TOGGLES + bank, mask);
}

void loadBankValuesFromFram() {
  bool haveData = framOk && (fram.read(FRAM_ADDR_MAGIC) == FRAM_MAGIC_BYTE);

  if (haveData) {
    for (int b = 0; b < NUM_BANKS; b++)
      for (int p = 0; p < NUM_POTS; p++)
        bankValues[b][p] = fram.read(FRAM_ADDR_DATA + b * NUM_POTS + p);
    for (int b = 0; b < NUM_BANKS; b++)
      for (int s = 0; s < NUM_SWITCHES; s++)
        for (int p = 0; p < NUM_POTS; p++)
          effectValues[b][s][p] = fram.read(FRAM_ADDR_EFFECT_DATA + (b * NUM_SWITCHES + s) * NUM_POTS + p);
    for (int b = 0; b < NUM_BANKS; b++)
      bankToggleMask[b] = fram.read(FRAM_ADDR_BANK_TOGGLES + b);
  } else {
    // prima accensione, FRAM assente, o formato non riconosciuto: parti da meta' corsa
    for (int b = 0; b < NUM_BANKS; b++)
      for (int p = 0; p < NUM_POTS; p++)
        bankValues[b][p] = 64;
    for (int b = 0; b < NUM_BANKS; b++)
      for (int s = 0; s < NUM_SWITCHES; s++)
        for (int p = 0; p < NUM_POTS; p++)
          effectValues[b][s][p] = 64;
    for (int b = 0; b < NUM_BANKS; b++)
      bankToggleMask[b] = 0;  // tutti gli effetti spenti di default su un banco nuovo
    if (framOk) {
      fram.write(FRAM_ADDR_MAGIC, FRAM_MAGIC_BYTE);
      for (int b = 0; b < NUM_BANKS; b++)
        for (int p = 0; p < NUM_POTS; p++)
          fram.write(FRAM_ADDR_DATA + b * NUM_POTS + p, bankValues[b][p]);
      for (int b = 0; b < NUM_BANKS; b++)
        for (int s = 0; s < NUM_SWITCHES; s++)
          for (int p = 0; p < NUM_POTS; p++)
            fram.write(FRAM_ADDR_EFFECT_DATA + (b * NUM_SWITCHES + s) * NUM_POTS + p, effectValues[b][s][p]);
      for (int b = 0; b < NUM_BANKS; b++)
        fram.write(FRAM_ADDR_BANK_TOGGLES + b, 0);
    }
  }
}

// Scrive un solo valore, subito, non un intero blocco: con la FRAM non c'e'
// motivo di aspettare o raggruppare le scritture.
void saveKnobValue(int bank, int pot, uint8_t value) {
  bankValues[bank][pot] = value;
  if (framOk) {
    fram.write(FRAM_ADDR_DATA + bank * NUM_POTS + pot, value);
  }
}

void saveEffectKnobValue(int bank, int effect, int pot, uint8_t value) {
  effectValues[bank][effect][pot] = value;
  if (framOk) {
    fram.write(FRAM_ADDR_EFFECT_DATA + (bank * NUM_SWITCHES + effect) * NUM_POTS + pot, value);
  }
}

// Salva tutto lo stato "vivo" (non i valori manopola, gia' salvati a parte):
// modalita' e priorita' per banco, quali effetti sono accesi, banco e focus
// correnti. Chiamata automaticamente ad ogni azione rilevante.
void saveSessionState() {
  if (!framOk) return;
  int addr = FRAM_ADDR_SESSION_DATA;
  fram.write(FRAM_ADDR_SESSION_MAGIC, FRAM_SESSION_MAGIC_BYTE);
  for (int b = 0; b < NUM_BANKS; b++) fram.write(addr++, bankDynamicMode[b] ? 1 : 0);
  for (int b = 0; b < NUM_BANKS; b++) fram.write(addr++, bankPriorityLastActivated[b] ? 1 : 0);
  for (int i = 0; i < NUM_SWITCHES; i++) fram.write(addr++, switches[i].toggleOn ? 1 : 0);
  fram.write(addr++, (uint8_t)currentBank);
  fram.write(addr++, focusedEffect < 0 ? 0xFF : (uint8_t)focusedEffect);
}

// Ricarica lo stato salvato. Ritorna false se la FRAM e' assente o non
// contiene ancora dati di sessione validi (es. primo avvio dopo un aggiornamento
// del firmware da una versione precedente alla Fase 3).
bool loadSessionState() {
  if (!framOk) return false;
  if (fram.read(FRAM_ADDR_SESSION_MAGIC) != FRAM_SESSION_MAGIC_BYTE) return false;

  int addr = FRAM_ADDR_SESSION_DATA;
  for (int b = 0; b < NUM_BANKS; b++) bankDynamicMode[b] = fram.read(addr++) != 0;
  for (int b = 0; b < NUM_BANKS; b++) bankPriorityLastActivated[b] = fram.read(addr++) != 0;
  for (int i = 0; i < NUM_SWITCHES; i++) switches[i].toggleOn = fram.read(addr++) != 0;
  currentBank = fram.read(addr++);
  uint8_t focusRaw = fram.read(addr++);
  focusedEffect = (focusRaw == 0xFF) ? -1 : (int)focusRaw;
  return true;
}

// Dimensione del testo a schermo (1 o 2). Preferenza di visualizzazione
// indipendente dalla sessione: non viene toccata da "Ripristina sessione
// precedente" ne' dal Reset totale.
uint8_t textScale = 1;

void loadTextScale() {
  if (!framOk) return;
  uint8_t v = fram.read(FRAM_ADDR_TEXT_SCALE);
  if (v == 1 || v == 2) textScale = v;
}

void saveTextScale() {
  if (framOk) fram.write(FRAM_ADDR_TEXT_SCALE, textScale);
}

// Numero di banco Guitarix (vedi spiegazione in config.h): regolabile dal
// menu, salvato in FRAM. Preferenza indipendente dalla sessione, come
// textScale -- non viene toccata da "Ripristina sessione" ne' dal Reset totale.
uint8_t guitarixBankIndex = GUITARIX_BANK_INDEX_DEFAULT;

void loadGuitarixBank() {
  if (!framOk) return;
  uint8_t v = fram.read(FRAM_ADDR_GUITARIX_BANK);
  if (v <= GUITARIX_BANK_MAX) guitarixBankIndex = v;
}

void saveGuitarixBank() {
  if (framOk) fram.write(FRAM_ADDR_GUITARIX_BANK, guitarixBankIndex);
}

// Nome descrittivo del banco Guitarix attuale (vedi tabella GUITARIX_BANK_NAMES
// in config.h), mostrato a display cosi' riconosci subito quale banco stai
// usando senza bisogno di VNC/desktop remoto.
const char* guitarixBankName() {
  if (guitarixBankIndex <= GUITARIX_BANK_MAX) return GUITARIX_BANK_NAMES[guitarixBankIndex];
  return "?";
}

// Nome del preset attualmente selezionato, personalizzato per il banco
// Guitarix attuale (vedi PRESET_NAMES in config.h). Se quella cella non e'
// stata personalizzata (vuota, nullptr, o "-"), torna al nome generico
// (Clean/Crunch/...) preso da SWITCH_MAP, cosi' funziona da subito anche
// per i banchi non ancora personalizzati.
const char* currentPresetName() {
  if (guitarixBankIndex <= GUITARIX_BANK_MAX && currentBank >= 0 && currentBank < NUM_BANKS) {
    const char* custom = PRESET_NAMES[guitarixBankIndex][currentBank];
    if (custom != nullptr && custom[0] != '\0' && strcmp(custom, "-") != 0) {
      return custom;
    }
  }
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type == PROGRAM_CHANGE && SWITCH_MAP[i].number == currentBank) {
      return SWITCH_MAP[i].label;
    }
  }
  return "?";
}

// Luminosita' LED: regolabile dal menu, salvata in FRAM. Preferenza
// indipendente dalla sessione, come textScale e guitarixBankIndex.
uint8_t ledBrightness = LED_BRIGHTNESS_DEFAULT;

void loadLedBrightness() {
  if (!framOk) return;
  uint8_t v = fram.read(FRAM_ADDR_LED_BRIGHTNESS);
  if (v <= LED_BRIGHTNESS_MAX) ledBrightness = v;
}

void saveLedBrightness() {
  if (framOk) fram.write(FRAM_ADDR_LED_BRIGHTNESS, ledBrightness);
  FastLED.setBrightness(ledBrightness);
}

// Istantanea presa una sola volta all'avvio (dopo aver caricato la sessione
// salvata), usata da "Ripristina sessione precedente" nel menu per tornare a
// come si trovava il dispositivo all'ultima accensione, annullando eventuali
// esperimenti fatti durante la sessione corrente.
bool bootDynamicMode[NUM_BANKS];
bool bootPriorityLastActivated[NUM_BANKS];
bool bootToggleOn[NUM_SWITCHES];
int bootBank = 0;

void captureBootSnapshot() {
  for (int b = 0; b < NUM_BANKS; b++) {
    bootDynamicMode[b] = bankDynamicMode[b];
    bootPriorityLastActivated[b] = bankPriorityLastActivated[b];
  }
  for (int i = 0; i < NUM_SWITCHES; i++) bootToggleOn[i] = switches[i].toggleOn;
  bootBank = currentBank;
}

// Da' il focus a un effetto: le manopole si "sganciano" (devono riagganciare
// il valore salvato per quell'effetto in questo banco) e Guitarix riceve
// subito i valori corretti, cosi' il suono resta coerente.
void enterFocus(int effectIndex) {
  focusedEffect = effectIndex;
  for (int p = 0; p < NUM_POTS; p++) {
    pickupEngaged[p] = false;
  }
  if (effectIndex >= 0) {
    for (int p = 0; p < NUM_POTS; p++) {
      sendCC(EFFECT_POT_MAP[effectIndex][p].cc, effectValues[currentBank][effectIndex][p]);
    }
  }
  displayDirty = true;
}

// Cerca un effetto TOGGLE_CC gia' attivo (usato per assegnare il focus dopo
// un cambio banco, o quando l'effetto che aveva il focus si spegne).
int findActiveToggleEffect(int excluding = -1) {
  for (int j = 0; j < NUM_SWITCHES; j++) {
    if (j == excluding) continue;
    if (SWITCH_MAP[j].type == TOGGLE_CC && switches[j].toggleOn) return j;
  }
  return -1;
}

void enterBank(int bank) {
  currentBank = bank;
  for (int p = 0; p < NUM_POTS; p++) {
    pickupEngaged[p] = false;  // ogni manopola deve "agganciare" di nuovo il valore salvato
  }
  // Rimanda subito lo stato ON/OFF degli effetti salvato per QUESTO banco:
  // forza Guitarix (e i nostri LED) nello stato giusto ad ogni cambio banco,
  // invece di lasciare "appesi" accesi gli effetti del banco precedente.
  applyBankToggleState(bank);
  // Manda subito ai plugin Guitarix i valori salvati per questo banco (modalita'
  // fissa), cosi' il suono e' coerente anche se il preset in Guitarix non li ha memorizzati.
  for (int p = 0; p < NUM_POTS; p++) {
    sendCC(ANALOG_MAP[p].cc, bankValues[currentBank][p]);
  }
  // In modalita' dinamica, ridai il focus a un effetto gia' attivo in questo
  // banco, se c'e'; altrimenti nessun focus finche' non ne attivi uno.
  if (bankDynamicMode[currentBank]) {
    int active = findActiveToggleEffect();
    enterFocus(active);
  } else {
    focusedEffect = -1;
  }
}

void onSwitchPressed(int i) {
  const SwitchMapping &m = SWITCH_MAP[i];
  if (m.type == PROGRAM_CHANGE) {
    // Bank Select (CC 0) PRIMA del Program Change: senza, Guitarix userebbe
    // qualunque banco fosse gia' attivo nella sua interfaccia grafica invece
    // del banco dedicato alla pedaliera (regolabile dal menu "Banco Guitarix").
    sendCC(0, guitarixBankIndex);
    sendPC(m.number);
    currentBankLabel = m.label;
    enterBank(m.number);
  } else {  // TOGGLE_CC
    switches[i].toggleOn = !switches[i].toggleOn;
    lastToggleLabel = m.label;
    lastToggleState = switches[i].toggleOn;

    if (bankDynamicMode[currentBank]) {
      if (switches[i].toggleOn) {
        if (!bankPriorityLastActivated[currentBank]) {
          // "Scelta singola": spegni prima tutti gli altri effetti attivi,
          // cosi' ne resta acceso solo uno alla volta.
          for (int j = 0; j < NUM_SWITCHES; j++) {
            if (j != i && SWITCH_MAP[j].type == TOGGLE_CC && switches[j].toggleOn) {
              switches[j].toggleOn = false;
              sendCC(SWITCH_MAP[j].number, SWITCH_MAP[j].value_off);
            }
          }
        }
        enterFocus(i);  // "ultimo attivato" possiede sempre le manopole
      } else if (focusedEffect == i) {
        // Si e' spento l'effetto che aveva il focus: passalo a un altro
        // effetto ancora attivo, se c'e', altrimenti nessun focus.
        enterFocus(findActiveToggleEffect(i));
      }
    }

    // Il CC del pulsante va per ULTIMO, dopo l'eventuale raffica di manopole
    // qui sopra: cosi' resta sempre l'ultimo messaggio MIDI visto da Guitarix,
    // quello che un MIDI Learn in corso cattura correttamente.
    uint8_t val = switches[i].toggleOn ? m.value_on : m.value_off;
    sendCC(m.number, val);
    saveBankToggleState(currentBank);  // il pedale "impara" cosa lasci acceso/spento su questo banco
  }
  displayDirty = true;
  saveSessionState();
}

void updateSwitches() {
  uint8_t byteA = readPCF8574(ADDR_PCF8574_A);
  uint8_t byteB = readPCF8574(ADDR_PCF8574_B);
  uint32_t now = millis();

  for (int i = 0; i < NUM_SWITCHES; i++) {
    bool raw = (i < 8) ? !((byteA >> i) & 0x01) : !((byteB >> (i - 8)) & 0x01);
    SwitchState &s = switches[i];

    if (raw != s.lastRaw) {
      s.lastRaw = raw;
      s.lastChangeMs = now;
    }

    if ((now - s.lastChangeMs) >= DEBOUNCE_MS && s.stable != s.lastRaw) {
      s.stable = s.lastRaw;
      if (s.stable) {  // fronte di pressione confermato (non al rilascio)
        onSwitchPressed(i);
      }
    }
  }
}

// ======================================================================
// FOOTSWITCH TUNER/MUTE (GPIO nativo, debounce dedicato)
// ======================================================================
bool tunerOn = false;
SwitchState tunerSwitch = {false, false, 0, false};

void updateTunerSwitch() {
  bool raw = (digitalRead(PIN_SWITCH_TUNER) == LOW);  // pull-up interno, premuto = LOW
  uint32_t now = millis();

  if (raw != tunerSwitch.lastRaw) {
    tunerSwitch.lastRaw = raw;
    tunerSwitch.lastChangeMs = now;
  }

  if ((now - tunerSwitch.lastChangeMs) >= DEBOUNCE_MS && tunerSwitch.stable != tunerSwitch.lastRaw) {
    tunerSwitch.stable = tunerSwitch.lastRaw;
    if (tunerSwitch.stable) {
      tunerOn = !tunerOn;
      sendCC(CC_TUNER_MUTE, tunerOn ? 127 : 0);
      lastToggleLabel = "Tuner/Mute";
      lastToggleState = tunerOn;
      displayDirty = true;
    }
  }
}

// ======================================================================
// ENCODER ROTATIVO + MENU (Fase 1: navigazione e azioni base)
// ======================================================================

// Lettura quadratura encoder via INTERRUPT (non più a polling): ogni singola
// transizione viene catturata nell'istante esatto in cui avviene, anche se il
// resto del programma in quel momento e' impegnato (es. lettura I2C). Risolve
// gli "scatti persi" tipici della lettura a polling su encoder veloci.
volatile int8_t encPrevState = 0;
volatile int encAccum = 0;
volatile int32_t encStepAccumulator = 0;  // passi netti accumulati dall'ISR, consumati dal loop principale

void IRAM_ATTR encoderISR() {
  static const int8_t table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };
  bool a = digitalRead(PIN_ENCODER_A);
  bool b = digitalRead(PIN_ENCODER_B);
  uint8_t state = (a << 1) | b;
  uint8_t idx = ((encPrevState & 0x03) << 2) | state;
  int8_t dir = table[idx & 0x0F];
  encPrevState = state;
  encAccum += dir;

  if (encAccum >= 4) { encStepAccumulator += 1; encAccum = 0; }
  else if (encAccum <= -4) { encStepAccumulator -= 1; encAccum = 0; }
}

SwitchState encoderButton = {false, false, 0, false};
uint32_t encoderPressStartMs = 0;
bool encoderLongPressHandled = false;

enum MenuState { MENU_CLOSED, MENU_ITEM_SELECT, MENU_CONFIRM_RESET, MENU_EDIT_BANK, MENU_EDIT_LED, MENU_CONFIRM_SHUTDOWN_PI };
MenuState menuState = MENU_CLOSED;
int menuItemIndex = 0;
uint32_t menuLastActivityMs = 0;

const char* MENU_ITEM_LABELS[MENU_NUM_ITEMS] = {
  "Modo manopole",
  "Priorita",
  "Ripristina sessione",
  "Cancella preset",
  "Reset totale",
  "Dim. testo",
  "Banco Guitarix",
  "Luminosita LED",
  "Spegni Raspberry",
};

// Preleva i passi accumulati dall'interrupt dall'ultima chiamata (puo' essere
// piu' di 1 se l'encoder e' stato girato velocemente tra una chiamata e l'altra).
int readEncoderStep() {
  noInterrupts();
  int32_t steps = encStepAccumulator;
  encStepAccumulator = 0;
  interrupts();
  return (int) steps;
}

void clearCurrentBank() {
  for (int p = 0; p < NUM_POTS; p++) {
    bankValues[currentBank][p] = 64;
    if (framOk) fram.write(FRAM_ADDR_DATA + currentBank * NUM_POTS + p, 64);
    pickupEngaged[p] = false;
  }
}

void resetAllData() {
  for (int b = 0; b < NUM_BANKS; b++) {
    for (int p = 0; p < NUM_POTS; p++) bankValues[b][p] = 64;
    for (int s = 0; s < NUM_SWITCHES; s++)
      for (int p = 0; p < NUM_POTS; p++)
        effectValues[b][s][p] = 64;
    bankDynamicMode[b] = true;
    bankPriorityLastActivated[b] = true;
  }
  for (int p = 0; p < NUM_POTS; p++) pickupEngaged[p] = false;
  for (int i = 0; i < NUM_SWITCHES; i++) switches[i].toggleOn = false;
  focusedEffect = -1;
  currentBank = 0;
  if (framOk) {
    fram.write(FRAM_ADDR_MAGIC, 0x00);          // invalida il magic byte: al prossimo boot riparte da zero
    fram.write(FRAM_ADDR_SESSION_MAGIC, 0x00);  // invalida anche il blocco sessione
  }
}

// Torna a come si trovava il dispositivo all'ultima accensione (istantanea
// presa in setup()), annullando qualunque esperimento fatto durante la
// sessione corrente. Non tocca i valori manopola gia' salvati per banco.
void restoreSession() {
  for (int b = 0; b < NUM_BANKS; b++) {
    bankDynamicMode[b] = bootDynamicMode[b];
    bankPriorityLastActivated[b] = bootPriorityLastActivated[b];
  }
  for (int i = 0; i < NUM_SWITCHES; i++) switches[i].toggleOn = bootToggleOn[i];
  currentBank = bootBank;

  enterBank(currentBank);
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type == TOGGLE_CC) {
      sendCC(SWITCH_MAP[i].number, switches[i].toggleOn ? SWITCH_MAP[i].value_on : SWITCH_MAP[i].value_off);
    } else if (SWITCH_MAP[i].type == PROGRAM_CHANGE && SWITCH_MAP[i].number == currentBank) {
      currentBankLabel = SWITCH_MAP[i].label;
    }
  }
  saveSessionState();
  displayDirty = true;
}

void updateEncoderAndMenu() {
  uint32_t now = millis();

  // --- pulsante encoder: debounce + rilevazione pressione lunga ---
  bool rawBtn = (digitalRead(PIN_ENCODER_BUTTON) == LOW);
  if (rawBtn != encoderButton.lastRaw) {
    encoderButton.lastRaw = rawBtn;
    encoderButton.lastChangeMs = now;
  }
  bool shortClick = false;
  bool longPress = false;
  if ((now - encoderButton.lastChangeMs) >= DEBOUNCE_MS && encoderButton.stable != encoderButton.lastRaw) {
    encoderButton.stable = encoderButton.lastRaw;
    if (encoderButton.stable) {
      encoderPressStartMs = now;
      encoderLongPressHandled = false;
    } else if (!encoderLongPressHandled) {
      shortClick = true;
    }
  }
  if (encoderButton.stable && !encoderLongPressHandled && (now - encoderPressStartMs) >= ENCODER_LONGPRESS_MS) {
    longPress = true;
    encoderLongPressHandled = true;
  }

  int step = readEncoderStep();

  if (menuState == MENU_CLOSED) {
    if (shortClick) {
      menuState = MENU_ITEM_SELECT;
      menuItemIndex = 0;
      menuLastActivityMs = now;
      displayDirty = true;
    }
    return;
  }

  // Dentro il menu: la pressione lunga chiude sempre, da qualunque sotto-stato.
  if (longPress) {
    menuState = MENU_CLOSED;
    displayDirty = true;
    return;
  }

  if (step != 0 || shortClick) menuLastActivityMs = now;
  if ((now - menuLastActivityMs) > MENU_TIMEOUT_MS) {
    menuState = MENU_CLOSED;
    displayDirty = true;
    return;
  }

  if (menuState == MENU_ITEM_SELECT) {
    if (step != 0) {
      menuItemIndex = (menuItemIndex + step + MENU_NUM_ITEMS) % MENU_NUM_ITEMS;
      displayDirty = true;
    }
    if (shortClick) {
      switch (menuItemIndex) {
        case 0:  // Modalita manopole (fissa/dinamica) per il banco corrente
          bankDynamicMode[currentBank] = !bankDynamicMode[currentBank];
          saveSessionState();
          break;
        case 1:  // Priorita multi-effetto per il banco corrente
          bankPriorityLastActivated[currentBank] = !bankPriorityLastActivated[currentBank];
          saveSessionState();
          break;
        case 2:  // Ripristina sessione
          restoreSession();
          break;
        case 3:  // Cancella banco corrente
          clearCurrentBank();
          break;
        case 4:  // Reset totale -> chiede conferma prima di eseguire
          menuState = MENU_CONFIRM_RESET;
          break;
        case 5:  // Dimensione testo: alterna 1x / 2x
          textScale = (textScale == 1) ? 2 : 1;
          saveTextScale();
          break;
        case 6:  // Banco Guitarix: apre la modalita' di modifica col valore attuale
          menuState = MENU_EDIT_BANK;
          break;
        case 7:  // Luminosita' LED: apre la modalita' di modifica col valore attuale
          menuState = MENU_EDIT_LED;
          break;
        case 8:  // Spegni Raspberry: chiede conferma prima di inviare il comando
          menuState = MENU_CONFIRM_SHUTDOWN_PI;
          break;
      }
      displayDirty = true;
    }
  } else if (menuState == MENU_EDIT_BANK) {
    // Ruotare cambia subito il valore (e lo salva subito in FRAM, non c'e'
    // motivo di aspettare: come per textScale). Un click conferma e torna
    // all'elenco voci; la pressione lunga chiude tutto il menu (gestita piu'
    // sopra, in modo uniforme per ogni sotto-stato).
    if (step != 0) {
      int newVal = (int)guitarixBankIndex + step;
      if (newVal < 0) newVal = 0;
      if (newVal > GUITARIX_BANK_MAX) newVal = GUITARIX_BANK_MAX;
      guitarixBankIndex = (uint8_t)newVal;
      saveGuitarixBank();
      displayDirty = true;
    }
    if (shortClick) {
      menuState = MENU_ITEM_SELECT;
      displayDirty = true;
    }
  } else if (menuState == MENU_EDIT_LED) {
    // Stesso schema di MENU_EDIT_BANK: ruotare cambia e salva subito
    // (applicando anche live la nuova luminosita', cosi' si vede l'effetto
    // in tempo reale mentre si gira), un click conferma e torna all'elenco.
    if (step != 0) {
      int newVal = (int)ledBrightness + step;
      if (newVal < 0) newVal = 0;
      if (newVal > LED_BRIGHTNESS_MAX) newVal = LED_BRIGHTNESS_MAX;
      ledBrightness = (uint8_t)newVal;
      saveLedBrightness();  // applica anche FastLED.setBrightness() live
      displayDirty = true;
    }
    if (shortClick) {
      menuState = MENU_ITEM_SELECT;
      displayDirty = true;
    }
  } else if (menuState == MENU_CONFIRM_RESET) {
    if (shortClick) {
      resetAllData();
      menuState = MENU_ITEM_SELECT;
      displayDirty = true;
    }
    // La rotazione durante la conferma non fa nulla di proposito: serve un
    // click deciso per confermare, o la pressione lunga per annullare.
  } else if (menuState == MENU_CONFIRM_SHUTDOWN_PI) {
    if (shortClick) {
      sendCC(CC_SHUTDOWN_PI, CC_SHUTDOWN_PI_VALUE);
      menuState = MENU_ITEM_SELECT;
      displayDirty = true;
    }
    // Stesso principio del reset: solo un click deciso invia il comando,
    // la pressione lunga annulla senza fare nulla.
  }
}

void updateMenuDisplay() {
  if (!displayDirty) return;
  displayDirty = false;

  int headerSize = textScale + 1;
  int bodySize = textScale;
  int lineH = 8 * bodySize + 4;

  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextSize(headerSize);
  gfx->setTextColor(RGB565_YELLOW);
  gfx->setCursor(4, 4);
  gfx->println("MENU");

  gfx->setTextSize(bodySize);
  int y = 8 * headerSize + 8;

  if (menuState == MENU_EDIT_BANK) {
    gfx->setTextColor(RGB565_GREEN);
    gfx->setCursor(4, y);
    gfx->print("Banco Guitarix: ");
    gfx->println(guitarixBankIndex);
    y += lineH;
    gfx->setTextColor(RGB565_CYAN);
    gfx->setCursor(4, y);
    gfx->println("Ruota = cambia");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Click = conferma");
    drawRamCorner();
    drawBatteryCorner();
    drawBleCorner();
    return;
  }

  if (menuState == MENU_EDIT_LED) {
    gfx->setTextColor(RGB565_GREEN);
    gfx->setCursor(4, y);
    gfx->print("Luminosita LED: ");
    gfx->println(ledBrightness);
    y += lineH;
    gfx->setTextColor(RGB565_CYAN);
    gfx->setCursor(4, y);
    gfx->println("Ruota = cambia");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Click = conferma");
    drawRamCorner();
    drawBatteryCorner();
    drawBleCorner();
    return;
  }

  if (menuState == MENU_CONFIRM_RESET) {
    gfx->setTextColor(RGB565_RED);
    gfx->setCursor(4, y);
    gfx->println("Confermi RESET TOTALE?");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Click = conferma");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Pressione lunga = annulla");
    drawRamCorner();
    drawBatteryCorner();
    drawBleCorner();
    return;
  }

  if (menuState == MENU_CONFIRM_SHUTDOWN_PI) {
    gfx->setTextColor(RGB565_RED);
    gfx->setCursor(4, y);
    gfx->println("Spegnere la Raspberry Pi?");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Click = conferma");
    y += lineH;
    gfx->setCursor(4, y);
    gfx->println("Pressione lunga = annulla");
    drawRamCorner();
    drawBatteryCorner();
    drawBleCorner();
    return;
  }

  // Scorrimento: a dimensioni di testo grandi, non tutte le MENU_NUM_ITEMS
  // voci ci stanno sullo schermo in una volta. Mostriamo solo una finestra di
  // voci, centrata il piu' possibile sulla selezione attuale, cosi' scorre
  // automaticamente seguendo l'encoder invece di "sparire" fuori schermo.
  int maxVisible = (170 - y) / lineH;
  if (maxVisible < 1) maxVisible = 1;
  if (maxVisible > MENU_NUM_ITEMS) maxVisible = MENU_NUM_ITEMS;

  int scrollOffset = 0;
  if (MENU_NUM_ITEMS > maxVisible) {
    scrollOffset = menuItemIndex - maxVisible / 2;
    if (scrollOffset < 0) scrollOffset = 0;
    if (scrollOffset > MENU_NUM_ITEMS - maxVisible) scrollOffset = MENU_NUM_ITEMS - maxVisible;
  }

  for (int i = scrollOffset; i < scrollOffset + maxVisible; i++) {
    gfx->setTextColor(i == menuItemIndex ? RGB565_GREEN : RGB565_WHITE);
    gfx->setCursor(4, y);
    gfx->print(i == menuItemIndex ? "> " : "  ");
    gfx->print(MENU_ITEM_LABELS[i]);
    if (i == 0) gfx->print(bankDynamicMode[currentBank] ? "  [DIN]" : "  [FIS]");
    if (i == 1) gfx->print(bankPriorityLastActivated[currentBank] ? "  [ULT]" : "  [SNG]");
    if (i == 5) { char buf[8]; snprintf(buf, sizeof(buf), "  [%dx]", textScale); gfx->print(buf); }
    if (i == 6) { char buf[8]; snprintf(buf, sizeof(buf), "  [%d]", guitarixBankIndex); gfx->print(buf); }
    if (i == 7) { char buf[8]; snprintf(buf, sizeof(buf), "  [%d]", ledBrightness); gfx->print(buf); }
    gfx->println();
    y += lineH;
  }

  // Contatore pagina, sulla stessa riga del titolo "MENU" (a destra), solo se
  // non ci sta tutto il menu in una volta (altrimenti e' inutile).
  if (MENU_NUM_ITEMS > maxVisible) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d/%d", menuItemIndex + 1, MENU_NUM_ITEMS);
    gfx->setTextSize(1);
    gfx->setTextColor(RGB565_YELLOW);
    gfx->setCursor(200, 4);
    gfx->print(buf);
  }
  // Il testo di aiuto in basso ci sta solo con la dimensione testo piu' piccola,
  // altrimenti a 2x le 6 voci del menu occupano gia' quasi tutto lo schermo.
  if (textScale == 1) {
    gfx->setTextColor(RGB565_CYAN);
    gfx->setCursor(4, 148);
    gfx->println("Ruota=scorri Click=scegli");
    gfx->setCursor(4, 158);
    gfx->println("Pressione lunga=esci");
  }

  drawRamCorner();
  drawBatteryCorner();
  drawBleCorner();
}

// ======================================================================
// DIAGNOSTICA A DISPLAY (pulsanti BOOT e IO14 gia' presenti sulla board)
// ======================================================================
bool diagMode = false;
int diagPage = 0;  // 0 = bus I2C, 1 = stato ingressi, 2 = log MIDI, 3 = sistema/memoria

uint8_t i2cFound[16];
int i2cFoundCount = 0;

void scanI2C() {
  i2cFoundCount = 0;
  for (uint8_t addr = 1; addr < 127 && i2cFoundCount < 16; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      i2cFound[i2cFoundCount++] = addr;
    }
  }
}

SwitchState diagToggleBtn = {false, false, 0, false};
SwitchState diagNextBtn = {false, false, 0, false};

void updateDiagButtons() {
  uint32_t now = millis();

  bool rawToggle = (digitalRead(PIN_BUTTON_DIAG_TOGGLE) == LOW);
  if (rawToggle != diagToggleBtn.lastRaw) {
    diagToggleBtn.lastRaw = rawToggle;
    diagToggleBtn.lastChangeMs = now;
  }
  if ((now - diagToggleBtn.lastChangeMs) >= DEBOUNCE_MS && diagToggleBtn.stable != diagToggleBtn.lastRaw) {
    diagToggleBtn.stable = diagToggleBtn.lastRaw;
    if (diagToggleBtn.stable) {
      diagMode = !diagMode;
      diagPage = 0;
      if (diagMode) scanI2C();
      displayDirty = true;
    }
  }

  bool rawNext = (digitalRead(PIN_BUTTON_DIAG_NEXT) == LOW);
  if (rawNext != diagNextBtn.lastRaw) {
    diagNextBtn.lastRaw = rawNext;
    diagNextBtn.lastChangeMs = now;
  }
  if ((now - diagNextBtn.lastChangeMs) >= DEBOUNCE_MS && diagNextBtn.stable != diagNextBtn.lastRaw) {
    diagNextBtn.stable = diagNextBtn.lastRaw;
    if (diagNextBtn.stable && diagMode) {
      diagPage = (diagPage + 1) % 4;
      if (diagPage == 0) scanI2C();  // rifa' la scansione ogni volta che si torna su quella pagina
      displayDirty = true;
    }
  }
}

char lineBuf[48];

void updateDiagnosticDisplay() {
  if (!displayDirty) return;
  displayDirty = false;

  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextSize(2);
  gfx->setTextColor(RGB565_YELLOW);
  gfx->setCursor(4, 4);
  gfx->println("DIAGNOSTICA");

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_WHITE);
  gfx->setCursor(4, 26);

  if (diagPage == 0) {
    gfx->println("Pagina 1/4: Bus I2C");
    if (i2cFoundCount == 0) {
      gfx->println("Nessun dispositivo trovato!");
    } else {
      for (int i = 0; i < i2cFoundCount; i++) {
        snprintf(lineBuf, sizeof(lineBuf), "  0x%02X", i2cFound[i]);
        gfx->println(lineBuf);
      }
    }
  } else if (diagPage == 1) {
    gfx->println("Pagina 2/4: Ingressi");
    for (int i = 0; i < NUM_SWITCHES; i++) {
      snprintf(lineBuf, sizeof(lineBuf), "SW%-2d:%s ", i + 1, switches[i].toggleOn ? "ON " : "off");
      gfx->print(lineBuf);
      if ((i + 1) % 4 == 0) gfx->println();
    }
    gfx->println();
    snprintf(lineBuf, sizeof(lineBuf), "Tuner:%s", tunerOn ? "ON" : "off");
    gfx->println(lineBuf);
    for (int i = 0; i < NUM_ANALOG; i++) {
      snprintf(lineBuf, sizeof(lineBuf), "A%d:%3d ", i, analogLastSentMidi[i]);
      gfx->print(lineBuf);
      if ((i + 1) % 4 == 0) gfx->println();
    }
  } else if (diagPage == 2) {
    gfx->println("Pagina 3/4: Ultimi MIDI");
    for (int i = 0; i < MIDI_LOG_SIZE; i++) {
      int idx = (midiLogHead - 1 - i + MIDI_LOG_SIZE * 2) % MIDI_LOG_SIZE;
      if (midiLog[idx].text[0] != '\0') {
        gfx->println(midiLog[idx].text);
      }
    }
  } else {
    gfx->println("Pagina 4/4: Sistema");

    gfx->setTextColor(BLEMidiServer.isConnected() ? RGB565_GREEN : RGB565_WHITE);
    snprintf(lineBuf, sizeof(lineBuf), "BLE: %s", BLEMidiServer.isConnected() ? "connesso" : "in attesa...");
    gfx->println(lineBuf);

    gfx->setTextColor(RGB565_WHITE);
    snprintf(lineBuf, sizeof(lineBuf), "RAM libera: %u B", (unsigned)ESP.getFreeHeap());
    gfx->println(lineBuf);

    snprintf(lineBuf, sizeof(lineBuf), "RAM minima: %u B", (unsigned)minFreeHeapEver);
    gfx->println(lineBuf);

    gfx->setTextColor(bootLowRamWarning ? RGB565_RED : RGB565_GREEN);
    gfx->println(bootLowRamWarning ? "Attenzione: RAM scarsa" : "RAM ok al boot");

    gfx->setTextColor(RGB565_WHITE);
    snprintf(lineBuf, sizeof(lineBuf), "Uptime: %lu s", (unsigned long)(millis() / 1000));
    gfx->println(lineBuf);
  }

  gfx->setTextColor(RGB565_CYAN);
  gfx->setCursor(4, 148);
  gfx->println("BOOT=esci diagnostica");
  gfx->println("IO14=pagina successiva");

  drawRamCorner();
  drawBatteryCorner();
  drawBleCorner();
}

// ======================================================================
// LETTURA MANOPOLE / ESPRESSIONE (ADS1115)
// ======================================================================


// Range grezzo atteso con guadagno GAIN_ONE (+-4.096V) e potenziometro 0-3.3V.
// Se le manopole non raggiungono mai 0 o 127 puliti, calibra questi due valori.
#define ADS_RAW_MIN 0
#define ADS_RAW_MAX 26400

void updateAnalog() {
  static uint32_t lastPoll = 0;
  uint32_t now = millis();
  if (now - lastPoll < ANALOG_POLL_MS) return;
  lastPoll = now;

  bool dynamic = bankDynamicMode[currentBank];

  int16_t raw[NUM_ANALOG];
  for (int ch = 0; ch < 4; ch++) raw[ch] = ads1Ok ? ads1.readADC_SingleEnded(ch) : 0;
  for (int ch = 0; ch < 4; ch++) raw[4 + ch] = ads2Ok ? ads2.readADC_SingleEnded(ch) : 0;
  for (int ch = 0; ch < 4; ch++) raw[8 + ch] = ads3Ok ? ads3.readADC_SingleEnded(ch) : 0;

  for (int i = 0; i < NUM_ANALOG; i++) {
    float v = raw[i];
    bool isKnob = (i < NUM_POTS);  // indici 0..NUM_POTS-1 = manopole, il resto = espressione diretta (sempre fissa)
    float alpha = isKnob ? ANALOG_SMOOTH_ALPHA : ANALOG_SMOOTH_ALPHA_EXPRESSION;
    if (!analogPrimed) {
      analogSmooth[i] = v;
    } else {
      analogSmooth[i] += alpha * (v - analogSmooth[i]);
    }

    int midiVal = constrain((long)map((long)analogSmooth[i], ADS_RAW_MIN, ADS_RAW_MAX, 0, 127), 0, 127);

    if (isKnob && dynamic) {
      // --- Modalita' dinamica: la manopola segue l'effetto col focus ---
      if (focusedEffect < 0) continue;  // nessun effetto attivo: manopole "orfane", non fanno nulla

      if (!pickupEngaged[i]) {
        if (abs(midiVal - (int)effectValues[currentBank][focusedEffect][i]) <= PICKUP_TOLERANCE) {
          pickupEngaged[i] = true;
        } else {
          continue;
        }
      }

      if (abs(midiVal - (int)analogLastSentMidi[i]) >= ANALOG_DEADBAND) {
        analogLastSentMidi[i] = midiVal;
        sendCC(EFFECT_POT_MAP[focusedEffect][i].cc, midiVal);
        lastKnobLabel = EFFECT_POT_MAP[focusedEffect][i].label;
        lastKnobValue = midiVal;
        displayDirty = true;
        saveEffectKnobValue(currentBank, focusedEffect, i, midiVal);
      }
      continue;
    }

    if (isKnob && !pickupEngaged[i]) {
      // Modalita' fissa: in attesa che la manopola raggiunga il valore
      // salvato per questo banco, altrimenti il suono salterebbe di colpo.
      if (abs(midiVal - (int)bankValues[currentBank][i]) <= PICKUP_TOLERANCE) {
        pickupEngaged[i] = true;
      } else {
        continue;
      }
    }

    if (abs(midiVal - (int)analogLastSentMidi[i]) >= ANALOG_DEADBAND) {
      analogLastSentMidi[i] = midiVal;
      sendCC(ANALOG_MAP[i].cc, midiVal);
      lastKnobLabel = ANALOG_MAP[i].label;
      lastKnobValue = midiVal;
      displayDirty = true;

      if (isKnob) {
        saveKnobValue(currentBank, i, midiVal);  // scrittura immediata su FRAM
      }
    }
  }
  analogPrimed = true;
}

// ======================================================================
// DISPLAY
// ======================================================================
// ======================================================================
// VOLTMETRO ALIMENTAZIONE (quarto ADS1115 dedicato, canale 0)
// ======================================================================
float batteryVoltage = 0.0f;
bool batteryPrimed = false;

void updateBattery() {
  if (!ads4Ok) return;
  float raw = ads4.computeVolts(ads4.readADC_SingleEnded(0)) * BATTERY_DIVIDER_RATIO;
  if (!batteryPrimed) {
    batteryVoltage = raw;
    batteryPrimed = true;
  } else {
    batteryVoltage += BATTERY_SMOOTH_ALPHA * (raw - batteryVoltage);
  }
}

// ======================================================================
// INDICATORE DI RAM (angolo in alto a destra, su ogni schermata)
// ======================================================================
// Dimensione fissa (1x), SEMPRE, indipendente da "textScale": a 2x, se
// crescesse anche lui, finiva per sovrapporsi al testo principale quando
// i nomi (preset/banco personalizzati) sono lunghi. Meglio piccolo e fuori
// dai piedi in ogni condizione. Diventa rosso se in un qualunque momento
// del boot la RAM libera e' scesa sotto la soglia di avviso (vedi
// HEAP_WARNING_THRESHOLD in config.h).
void drawRamCorner() {
  char buf[8];
  uint32_t freeHeap = ESP.getFreeHeap();
  snprintf(buf, sizeof(buf), "%uk", (unsigned)(freeHeap / 1024));
  gfx->setTextSize(1);
  gfx->setTextColor(bootLowRamWarning ? RGB565_RED : RGB565_WHITE);
  int textWidth = (int)strlen(buf) * 6;  // font di default: ~6px per carattere a textSize(1)
  gfx->setCursor(316 - textWidth, 2);
  gfx->print(buf);
}

// ======================================================================
// INDICATORE ALIMENTAZIONE (angolo in alto a destra, sotto la RAM)
// ======================================================================
// Stesso stile e allineamento (a destra) dell'indicatore RAM, subito sotto,
// sempre a dimensione fissa per lo stesso motivo. Diventa rosso sotto
// BATTERY_WARN_VOLTAGE.
void drawBatteryCorner() {
  char buf[8];
  snprintf(buf, sizeof(buf), "%.2fV", batteryVoltage);
  gfx->setTextSize(1);
  gfx->setTextColor(batteryVoltage < BATTERY_WARN_VOLTAGE ? RGB565_RED : RGB565_WHITE);
  int textWidth = (int)strlen(buf) * 6;
  gfx->setCursor(316 - textWidth, 14);  // 12px sotto la RAM: riga fissa a textSize(1)
  gfx->print(buf);
}

// ======================================================================
// INDICATORE BLE (angolo in alto a destra, sotto la batteria)
// ======================================================================
// Terzo indicatore impilato sulla destra (RAM, poi batteria, poi BLE),
// sempre a dimensione fissa. Verde quando connesso.
void drawBleCorner() {
  bool connected = BLEMidiServer.isConnected();
  const char* buf = connected ? "BLE ON" : "BLE --";
  gfx->setTextSize(1);
  gfx->setTextColor(connected ? RGB565_GREEN : RGB565_WHITE);
  int textWidth = (int)strlen(buf) * 6;
  gfx->setCursor(316 - textWidth, 26);  // altre 12px sotto la batteria
  gfx->print(buf);
}

// Stampa "label" + "value", troncando "value" con "..." se non ci sta nello
// spazio disponibile sullo schermo alla dimensione di testo corrente -- cosi'
// un nome personalizzato lungo (preset/banco) non sconfina mai fuori schermo
// ne' sopra agli indicatori d'angolo a destra.
void printTruncated(const char* label, const char* value, int textSize) {
  int charW = 6 * textSize;
  int labelLen = (int)strlen(label);
  int maxChars = (300 / charW) - labelLen;  // 300 invece di 320: margine di sicurezza
  if (maxChars < 3) maxChars = 3;
  gfx->print(label);
  int valueLen = (int)strlen(value);
  if (valueLen <= maxChars) {
    gfx->println(value);
    return;
  }
  char buf[40];
  int keep = maxChars - 3;  // spazio per "..."
  if (keep < 1) keep = 1;
  if (keep > (int)sizeof(buf) - 4) keep = (int)sizeof(buf) - 4;
  strncpy(buf, value, keep);
  buf[keep] = '\0';
  strcat(buf, "...");
  gfx->println(buf);
}

void updateDisplay() {
  if (!displayDirty) return;
  displayDirty = false;

  int headerSize = textScale + 1;
  int bodySize = textScale;
  int lineH = 8 * bodySize + 4;

  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextSize(headerSize);

  gfx->setTextColor(RGB565_WHITE);
  gfx->setCursor(4, 4);
  printTruncated("Preset: ", currentPresetName(), headerSize);

  int y = 8 * headerSize + 8;
  gfx->setTextSize(bodySize);
  gfx->setTextColor(RGB565_WHITE);
  gfx->setCursor(4, y);
  printTruncated("Banco: ", guitarixBankName(), bodySize);
  y += lineH;

  gfx->setTextColor(RGB565_WHITE);
  gfx->setCursor(4, y);
  gfx->println("Effetti attivi:");
  y += lineH;

  bool anyActive = false;
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type == TOGGLE_CC && switches[i].toggleOn) {
      gfx->setTextColor(RGB565_WHITE);
      gfx->setCursor(4, y);
      gfx->println(SWITCH_MAP[i].label);
      y += lineH;
      anyActive = true;
    }
  }
  if (!anyActive) {
    gfx->setTextColor(RGB565_RED);
    gfx->setCursor(4, y);
    gfx->println("(nessuno)");
    y += lineH;
  }

  y += 4;
  gfx->setTextColor(tunerOn ? RGB565_BLUE : RGB565_WHITE);
  gfx->setCursor(4, y);
  gfx->print("Tuner: ");
  gfx->println(tunerOn ? "ON" : "OFF");
  y += lineH;

  gfx->setTextColor(RGB565_CYAN);
  gfx->setCursor(4, y);
  gfx->print(lastKnobLabel);
  gfx->print(": ");
  gfx->println(lastKnobValue);

  drawRamCorner();
  drawBatteryCorner();
  drawBleCorner();
}

// ======================================================================
// LED WS2812 (uno per footswitch)
// ======================================================================
void updateLeds() {
  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (programmingMode) {
      // Placeholder: quando costruiremo il menu con l'encoder, qui potremo
      // distinguere lo switch/parametro attualmente selezionato dagli altri.
      leds[i] = CRGB(255, 140, 0);  // arancio
      continue;
    }

    const SwitchMapping &m = SWITCH_MAP[i];
    bool isActive;
    if (m.type == PROGRAM_CHANGE) {
      isActive = (m.number == currentBank);  // il banco attualmente selezionato
    } else {
      isActive = switches[i].toggleOn;
    }
    leds[i] = isActive ? CRGB::Green : CRGB::Red;
  }

  // LED dedicato al Tuner/Mute: blu quando attivo, spento a riposo
  // (colore diverso dagli altri per riconoscerlo subito al buio del palco)
  leds[NUM_SWITCHES] = tunerOn ? CRGB::Blue : CRGB::Black;

  FastLED.show();
}

// ======================================================================
// SETUP / LOOP
// ======================================================================
void setup() {
  trackHeapStatus();

  pinMode(PIN_PERIPHERAL_POWER, OUTPUT);
  digitalWrite(PIN_PERIPHERAL_POWER, HIGH);  // alimenta display e periferiche di bordo

  pinMode(PIN_SWITCH_TUNER, INPUT_PULLUP);
  pinMode(PIN_BUTTON_DIAG_TOGGLE, INPUT_PULLUP);
  pinMode(PIN_BUTTON_DIAG_NEXT, INPUT_PULLUP);
  pinMode(PIN_ENCODER_A, INPUT_PULLUP);
  pinMode(PIN_ENCODER_B, INPUT_PULLUP);
  pinMode(PIN_ENCODER_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_B), encoderISR, CHANGE);
  MidiDin.begin(31250, SERIAL_8N1, -1 /* RX non usata */, PIN_MIDI_DIN_TX);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);

  // PCF8574 dedicati SOLO agli switch (nessun output condiviso): scrivo 0xFF
  // una volta sola per mettere tutti i pin in modalita' lettura. Da qui in poi
  // non scrivo mai piu' su questi due chip.
  Wire.beginTransmission(ADDR_PCF8574_A); Wire.write(0xFF); Wire.endTransmission();
  Wire.beginTransmission(ADDR_PCF8574_B); Wire.write(0xFF); Wire.endTransmission();

  ads1Ok = ads1.begin(ADDR_ADS1115_A);
  ads2Ok = ads2.begin(ADDR_ADS1115_B);
  ads3Ok = ads3.begin(ADDR_ADS1115_C);
  ads4Ok = ads4.begin(ADDR_ADS1115_D);
  ads1.setGain(GAIN_ONE);   // +-4.096V, adatto a potenziometri alimentati a 3.3V
  ads2.setGain(GAIN_ONE);
  ads3.setGain(GAIN_ONE);
  ads4.setGain(GAIN_ONE);
  trackHeapStatus();

  gfx->begin();
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  gfx->fillScreen(RGB565_BLACK);
  trackHeapStatus();

  FastLED.addLeds<WS2812B, PIN_LED_DATA, GRB>(leds, NUM_LEDS);

  for (int i = 0; i < NUM_SWITCHES; i++) {
    switches[i] = {false, false, 0, false};
  }

  for (int b = 0; b < NUM_BANKS; b++) {
    bankDynamicMode[b] = true;             // default richiesto: modalita' Dinamica
    bankPriorityLastActivated[b] = true;   // default: "ultimo attivato" possiede le manopole
  }

  framOk = fram.begin(ADDR_FRAM);
  if (!framOk) {
    // Non blocca il funzionamento: le manopole restano usabili nella sessione
    // corrente, ma nulla verra' ricordato al riavvio finche' non risolvi il collegamento.
    lastKnobLabel = "FRAM non trovata!";
    displayDirty = true;
  }
  trackHeapStatus();

  // BLE rimesso ESATTAMENTE nella posizione originale (con MIDI/USB), come
  // ultimo test per isolare la causa del display nero: se con questo il
  // display si accende, la conferma e' che BLEMidiServer.begin() chiamato
  // prima del display (in qualunque punto) e' il vero problema.
  MIDI.begin();
  USB.begin();
  BLEMidiServer.begin("Pedale");

  // Le versioni recenti di NimBLE-Arduino (la libreria BLE usata sotto al
  // cofano da ESP32-BLE-MIDI) non includono piu' automaticamente il nome nel
  // pacchetto di annuncio Bluetooth -- va richiesto esplicitamente. La
  // libreria ESP32-BLE-MIDI e' precedente a questo cambiamento e non lo fa,
  // quindi il nome (impostato correttamente a livello di sistema, visibile
  // infatti DOPO la connessione) non compariva durante la scansione.
  //
  // Il pacchetto principale (quello con le "flags" e l'UUID del servizio
  // MIDI) e' costruito dalla libreria e non lo tocchiamo. Costruiamo invece
  // un pacchetto di "scan response" separato, dedicato solo al nome: ha un
  // budget di 31 byte tutto suo, indipendente da quello gia' occupato
  // dall'UUID nel pacchetto principale.
  NimBLEAdvertising *bleAdv = NimBLEDevice::getAdvertising();
  bleAdv->stop();
  NimBLEAdvertisementData scanResponseData;
  scanResponseData.setName("Pedale");
  bleAdv->setScanResponseData(scanResponseData);
  bleAdv->enableScanResponse(true);
  bleAdv->start();

  trackHeapStatus();

  loadTextScale();  // BUG corretto: la preferenza 1x/2x veniva salvata ma mai ricaricata all'avvio
  loadGuitarixBank();
  loadLedBrightness();
  FastLED.setBrightness(ledBrightness);
  loadBankValuesFromFram();

  bool sessionRestored = loadSessionState();  // aggiorna banco, effetti attivi, modalita', priorita', focus se disponibili

  enterBank(currentBank);  // currentBank e' 0 di default, o quello ripristinato dalla sessione

  for (int i = 0; i < NUM_SWITCHES; i++) {
    if (SWITCH_MAP[i].type == PROGRAM_CHANGE && SWITCH_MAP[i].number == currentBank) {
      currentBankLabel = SWITCH_MAP[i].label;
      break;
    }
  }

  if (sessionRestored) {
    // enterBank() rimanda gia' i valori delle manopole: qui rimandiamo anche
    // quali effetti erano attivi, che altrimenti Guitarix non saprebbe.
    for (int i = 0; i < NUM_SWITCHES; i++) {
      if (SWITCH_MAP[i].type == TOGGLE_CC && switches[i].toggleOn) {
        sendCC(SWITCH_MAP[i].number, SWITCH_MAP[i].value_on);
      }
    }
  }

  captureBootSnapshot();  // usata da "Ripristina sessione precedente" nel menu

  trackHeapStatus();
  updateBattery();

  displayDirty = true;
  updateDisplay();
  updateLeds();
}

void loop() {
  updateDiagButtons();
  updateEncoderAndMenu();
  updateSwitches();
  updateTunerSwitch();
  updateAnalog();

  // Aggiornamento periodico della RAM libera e della tensione batteria:
  // utile per scoprire se la memoria cala lentamente durante l'uso (es. per
  // via delle String) invece che solo al boot, e per tenere d'occhio la
  // carica residua. Forza anche un ridisegno, cosi' i numeri mostrati negli
  // angoli dello schermo si aggiornano da soli anche se non tocchi nulla.
  static uint32_t lastHeapCheck = 0;
  uint32_t nowHeap = millis();
  if (nowHeap - lastHeapCheck >= HEAP_DEBUG_INTERVAL_MS) {
    lastHeapCheck = nowHeap;
    trackHeapStatus();
    updateBattery();
    displayDirty = true;
  }

  if (menuState != MENU_CLOSED) {
    updateMenuDisplay();
  } else if (diagMode) {
    updateDiagnosticDisplay();
  } else {
    updateDisplay();
  }

  updateLeds();
}

#endif /* ARDUINO_USB_MODE */
