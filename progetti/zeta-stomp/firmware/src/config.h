#pragma once
#include <Arduino.h>

// ======================================================================
// PIN DI SISTEMA (T-Display S3)
// ======================================================================
// ATTENZIONE: sulla T-Display S3 i pin GPIO10/11/12/13 sono riservati
// alla memoria flash interna e NON vanno mai usati per altro, anche se
// fisicamente presenti sul connettore. GPIO43/44 sono liberi perché il
// monitor seriale passa dalla USB nativa (CDC), non da quella UART.
#define PIN_I2C_SDA   17
#define PIN_I2C_SCL   18

// ======================================================================
// INDIRIZZI I2C
// ======================================================================
#define ADDR_PCF8574_A   0x20   // switch 1-8
#define ADDR_PCF8574_B   0x21   // switch 9-16
#define ADDR_ADS1115_A   0x48   // manopole 1-4 (pin ADDR a GND)
#define ADDR_ADS1115_B   0x49   // manopole 5-8 (pin ADDR a VDD)
#define ADDR_ADS1115_C   0x4A   // manopole 9-10 + espressione 1-2 (pin ADDR a SDA)
#define ADDR_ADS1115_D   0x4B   // voltmetro alimentazione, canale 0 (pin ADDR a SCL);
                                // gli altri 3 canali restano liberi per usi futuri.
                                // Necessario perche' sulla T-Display S3 tutti i pin ADC
                                // diretti (GPIO1-20) sono gia' occupati da display,
                                // encoder, pulsanti, I2C, LED e USB nativo.
#define ADDR_FRAM        0x50   // MB85RC256V, salvataggio valori manopole per banco

// ======================================================================
// CONTEGGI
// ======================================================================
#define NUM_SWITCHES     16
#define NUM_POTS         10
#define NUM_EXPRESSION   2
#define NUM_ANALOG       (NUM_POTS + NUM_EXPRESSION)   // 12, letti da 3 ADS1115

// ======================================================================
// COMPORTAMENTO
// ======================================================================
#define DEBOUNCE_MS          15     // tempo di stabilità richiesto per confermare un cambio switch
#define ANALOG_SMOOTH_ALPHA  0.30f  // filtro esponenziale sulle manopole normali (0=nessun filtro, 1=nessun cambiamento).
                                    // Alzato da 0.15: con fili corti, poco rumore elettrico e
                                    // contenitore metallico (schermatura), serve meno filtro.
                                    // Se noti "scattini"/rumore sulle manopole, riabbassalo.
#define ANALOG_SMOOTH_ALPHA_EXPRESSION  0.6f  // idem, ma per i pedali di espressione (Wah/Volume): li
                                               // usi in movimento continuo, quindi serve una risposta
                                               // molto piu' pronta; un filtro pesante come quello delle
                                               // manopole normali si sente come un ritardo "di gomma".

// Voltmetro alimentazione: la board e' alimentata a 5V tramite un convertitore
// che stabilizza la tensione della batteria -- quindi questa lettura mostra
// la tensione dello stadio di alimentazione (5V), non lo stato di carica
// della batteria in modo diretto/lineare (un convertitore stabilizzato tiene
// l'uscita costante finche' non e' vicino al suo limite). Va comunque bene
// come indicazione di massima e per accorgersi se il convertitore sta per
// non riuscire piu' a reggere i 5V. Il partitore esterno riporta il fondo
// scala (5V reali) a un massimo di 3.3V sull'ingresso dell'ADS1115 dedicato.
// BATTERY_DIVIDER_RATIO e' il fattore per tornare alla tensione reale:
// tensione_reale = tensione_letta_sull_ADS1115 * BATTERY_DIVIDER_RATIO.
// Se cambi i valori delle resistenze del partitore, ricalcola questo rapporto
// come (fondo_scala_reale_voluto / 3.3).
#define BATTERY_DIVIDER_RATIO   (5.0f / 3.3f)
#define BATTERY_SMOOTH_ALPHA    0.05f  // molto lento: non serve reattivita', evita che "traballi"
#define BATTERY_WARN_VOLTAGE    3.5f   // sotto questa soglia l'indicatore diventa rosso: il
                                       // convertitore sta uscendo dalla regolazione (batteria
                                       // quasi scarica). Aggiustalo osservando il comportamento
                                       // reale del tuo convertitore quando la batteria cala.
#define ANALOG_DEADBAND      2      // variazione minima (in unità MIDI 0-127) per inviare un nuovo CC
#define ANALOG_POLL_MS       10     // ogni quanto leggere gli ADS1115

// ======================================================================
// BANCHI E PICKUP (richiamo manopole per banco, con salvataggio automatico)
// ======================================================================
#define NUM_BANKS            8      // deve corrispondere al numero di switch PROGRAM_CHANGE in SWITCH_MAP
#define PICKUP_TOLERANCE     3      // quanto vicino deve arrivare la manopola al valore salvato per "agganciare"

// Numero del banco Guitarix (posizione nella lista Banchi della sua interfaccia,
// si conta da 0 = il banco in cima alla lista) dove hai salvato gli 8 preset
// richiamati da questi footswitch. Senza questo, Guitarix userebbe qualunque
// banco fosse gia' attivo al momento (es. quello lasciato aperto dall'ultima
// volta che hai usato l'interfaccia grafica) invece del banco giusto.
// Ora regolabile a runtime dal menu (voce "Banco Guitarix") e salvato in FRAM;
// questo e' solo il valore di partenza usato la primissima volta, prima che
// tu lo imposti dal menu.
#define GUITARIX_BANK_INDEX_DEFAULT  1
#define GUITARIX_BANK_MAX            31   // limite massimo regolabile dal menu (margine ampio)

// Nome descrittivo di ogni banco Guitarix (es. "Metallica", "Mesa Boogie"),
// mostrato a display cosi' riconosci subito quale banco stai usando senza
// bisogno di VNC/desktop remoto. Indice = numero di banco (0..GUITARIX_BANK_MAX).
// MODIFICA QUESTA TABELLA con i nomi reali dei tuoi banchi Guitarix, nello
// stesso ordine/posizione in cui li hai messi tu nella lista Banchi.
// ============================================================
// Generato automaticamente da generate_preset_tables.py
// NON scrivere a mano dentro queste due tabelle: rilanciare lo
// script ogni volta che si aggiungono/rinominano banchi o preset
// in Guitarix, e incollare di nuovo qui il risultato.
// ============================================================
static const char* GUITARIX_BANK_NAMES[GUITARIX_BANK_MAX + 1] = {
  "CUSTOM",  // 0
  "Boogie",  // 1
  "Metallica",  // 2
  "Scratchpad-1",  // 3
  "Default",  // 4
  "scratchpad1",  // 5
  "musiclab-DavidGilmour",  // 6
  "musiclab-Santana",  // 7
  "random_sounds",  // 8
  "musiclab-MarkKnopfler",  // 9
  "ACDC",  // 10
  "warrior",  // 11
  "metalpack-v1",  // 12
  "Scratchpad",  // 13
  "Musiclab",  // 14
  "-",  // 15
  "-",  // 16
  "-",  // 17
  "-",  // 18
  "-",  // 19
  "-",  // 20
  "-",  // 21
  "-",  // 22
  "-",  // 23
  "-",  // 24
  "-",  // 25
  "-",  // 26
  "-",  // 27
  "-",  // 28
  "-",  // 29
  "-",  // 30
  "-",  // 31
};

// Nome REALE di ciascuno degli 8 preset dentro ogni banco (es. nel banco
// "Metallica" magari il primo preset in Guitarix si chiama "Master of
// Puppets", non "Clean"). Indice riga = numero di banco (0..GUITARIX_BANK_MAX),
// indice colonna = posizione del preset (0-7, stesso ordine degli 8 switch
// banco: Clean, Crunch, Lead, Rhythm, Solo, Ambient, Metal, Custom).
// MODIFICA QUESTA TABELLA riga per riga, solo per i banchi che usi davvero:
// non serve compilare tutte le righe. Lascia "-" (o l'intera riga vuota "{}")
// per un preset di cui preferisci vedere ancora il nome generico -- il
// firmware usa automaticamente Clean/Crunch/ecc. per qualunque cella lasciata
// vuota o a "-", quindi puoi personalizzare un banco/preset alla volta con
// calma, senza dover riempire tutto subito.
//
// IMPORTANTE: ogni stringa tra virgolette DEVE essere seguita da una virgola,
// anche l'ultima di ogni riga prima della parentesi. Due stringhe scritte una
// di seguito all'altra SENZA virgola tra loro vengono fuse automaticamente
// dal compilatore C++ in un'unica stringa sbagliata (e' quello che era
// successo con "Scratchpad" e "Metallica" nella tabella qui sopra).
static const char* PRESET_NAMES[GUITARIX_BANK_MAX + 1][NUM_BANKS] = {
  { "cleran", "crunch", "LEAD", "RHYTHM", "SOLO", "AMBIENT", "METAL", "CUSTOM" },  // 0: CUSTOM
  { "Heavy 1", "Heavy 2", "hammett wah", "-", "-", "-", "-", "-" },  // 1: Boogie
  { "P_AJFA", "-", "-", "-", "-", "-", "-", "-" },  // 2: Metallica
  { "cleran", "crunch", "LEAD", "RHYTHM", "SOLO", "AMBIENT", "METAL", "CUSTOM" },  // 3: Scratchpad-1
  { "cleran", "crunch", "LEAD", "RHYTHM", "SOLO", "AMBIENT", "METAL", "CUSTOM" },  // 4: Default
  { "livebuffer1", "-", "-", "-", "-", "-", "-", "-" },  // 5: scratchpad1
  { "DG_AnotherBrickInTheWall", "DG_ComfortableNumb(Acustic)", "DG_ComfortableNumb", "DG_Money(Rhythm)", "DG_Money(Lead)", "-", "-", "-" },  // 6: musiclab-DavidGilmour
  { "BlackMagicWoman", "CorazonEspinado", "Smooth", "-", "-", "-", "-", "-" },  // 7: musiclab-Santana
  { "throaty sounds", "classic metal", "shred", "basic distortion", "delay", "clean", "-", "-" },  // 8: random_sounds
  { "SultansOfSwing(Rhythm)", "SultansOfSwing(Lead)", "ThisIsUs(Rhytm)", "ThisIsUs(Rhythm2)", "ThisIsUs(Lead)", "WhenItComesToYou(Rhythm)", "WhenItComesToYou(Lead)", "-" },  // 9: musiclab-MarkKnopfler
  { "MALCOLM", "-", "-", "-", "-", "-", "-", "-" },  // 10: ACDC
  { "warrior", "-", "-", "-", "-", "-", "-", "-" },  // 11: warrior
  { "sweden", "sweden2", "overdub", "-", "-", "-", "-", "-" },  // 12: metalpack-v1
  { "livebuffer1", "-", "-", "-", "-", "-", "-", "-" },  // 13: Scratchpad
  { "Acoustic - Angie", "Acoustic - Shape Of My Heart", "Acoustic - Stairway To Heaven", "Bass - Come Together", "Bass - Slap Now", "Bass - Unchain My Heart", "Clean - House of the Rising Sun", "Clean - Simplicity" },  // 14: Musiclab
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
  {},
};

// ======================================================================
// LED WS2812 (uno per footswitch: verde=attivo, rosso=inattivo, arancio=programmazione)
// + 1 LED extra dedicato al footswitch Tuner/Mute (indice NUM_SWITCHES)
// ======================================================================
#define PIN_LED_DATA     1           // GPIO1, dati WS2812 (catena singola)
#define NUM_LEDS         (NUM_SWITCHES + 1)
#define LED_BRIGHTNESS_DEFAULT   60   // valore di partenza la primissima volta, prima di regolarlo dal menu
#define LED_BRIGHTNESS_MAX       120  // limite massimo regolabile dal menu: con 17 LED WS2812 in catena,
                                       // andare oltre inizia a pesare sull'assorbimento di corrente
                                       // dell'alimentazione (oltre che accecare, come hai gia' visto a 60).

// ======================================================================
// MIDI DIN OUT (5 poli, oltre allo USB) - riusa i pin UART0 liberi
// ======================================================================
#define PIN_MIDI_DIN_TX   43   // GPIO43, verso pin 5 del DIN tramite resistenza 220ohm
// GPIO44 resta libero: riservabile in futuro per un ingresso MIDI IN
// (richiede un opto-isolatore tipo 6N138, non collegabile direttamente)

// ======================================================================
// FOOTSWITCH TUNER/MUTE (dedicato, su GPIO nativo, non sul PCF8574)
// ======================================================================
#define PIN_SWITCH_TUNER  21    // GPIO21, pull-up interno, pulsante verso GND
#define CC_TUNER_MUTE     100   // numero di CC: assegnalo via MIDI Learn al plugin tuner in Guitarix

// ======================================================================
// SPEGNIMENTO RASPBERRY PI (via comando MIDI dedicato, dal menu con conferma)
// ======================================================================
// CC13 non e' usato da nient'altro nella mappatura (manopole=1-12, switch
// on/off=20-27, manopole per-effetto=40-119): sicuro da riservare a questo.
// Sulla Raspberry Pi serve uno script che ascolta la porta MIDI della
// pedaliera e, alla ricezione di questo CC con questo valore esatto, esegue
// "sudo shutdown -h now" (vedi le istruzioni fornite a parte).
#define CC_SHUTDOWN_PI        13
#define CC_SHUTDOWN_PI_VALUE  127

// ======================================================================
// DIAGNOSTICA A DISPLAY (usa i 2 pulsanti gia' presenti sulla board, zero cablaggio extra)
// ======================================================================
#define PIN_BUTTON_DIAG_TOGGLE   0    // pulsante BOOT: attiva/disattiva la diagnostica
#define PIN_BUTTON_DIAG_NEXT     14   // pulsante IO14: pagina successiva
// GPIO2 e GPIO3 tornano liberi per l'encoder, come da piano originale.
#define MIDI_LOG_SIZE            6    // quante righe di log MIDI mostrare in pagina 3

// ======================================================================
// ENCODER ROTATIVO + MENU (Fase 1: navigazione e azioni base)
// ======================================================================
#define PIN_ENCODER_A         2
#define PIN_ENCODER_B         3
#define PIN_ENCODER_BUTTON    16
#define ENCODER_LONGPRESS_MS  800     // pressione lunga = esci dal menu
#define MENU_TIMEOUT_MS       15000   // esce da solo dal menu dopo inattivita'
#define MENU_NUM_ITEMS        9

// ======================================================================
// MONITOR DI MEMORIA (DEBUG)
// ======================================================================
// Serve a capire perche' il BLE a volte non si avvia: se la RAM libera
// scende sotto una certa soglia nel momento in cui la libreria BLE prova
// ad allocare i suoi buffer, l'inizializzazione puo' fallire in silenzio.
#define HEAP_DEBUG_INTERVAL_MS   5000    // ogni quanto stampare lo stato della RAM nel loop()
#define HEAP_WARNING_THRESHOLD   40000   // sotto questa soglia (byte) mostriamo un avviso a display

// ======================================================================
// MAPPATURA SWITCH -> MESSAGGIO MIDI
// ======================================================================
// Due tipi di comportamento per ogni footswitch:
//   TOGGLE_CC        : ad ogni pressione alterna value_off <-> value_on su un CC
//                       (tipico per bypass/on-off di un singolo effetto in Guitarix)
//   PROGRAM_CHANGE    : ad ogni pressione invia sempre lo stesso Program Change
//                       (tipico per richiamare un banco/preset)
enum SwitchType { TOGGLE_CC, PROGRAM_CHANGE };

struct SwitchMapping {
  SwitchType type;
  uint8_t channel;     // canale MIDI 1-16
  uint8_t number;      // numero di CC oppure di Program Change
  uint8_t value_off;   // solo per TOGGLE_CC
  uint8_t value_on;    // solo per TOGGLE_CC
  const char* label;   // mostrato a display
};

// Esempio di partenza: primi 8 switch come toggle effetti, altri 8 come banchi.
// MODIFICA QUESTA TABELLA in base a cosa vuoi controllare in Guitarix.
static const SwitchMapping SWITCH_MAP[NUM_SWITCHES] = {
  { TOGGLE_CC,      1, 20, 0, 127, "Overdrive"   },
  { TOGGLE_CC,      1, 21, 0, 127, "Distortion"  },
  { TOGGLE_CC,      1, 22, 0, 127, "Chorus"      },
  { TOGGLE_CC,      1, 23, 0, 127, "Reverb"      },
  { TOGGLE_CC,      1, 24, 0, 127, "Delay"       },
  { TOGGLE_CC,      1, 25, 0, 127, "Wah on/off"  },
  { TOGGLE_CC,      1, 26, 0, 127, "Noise Gate"  },
  { TOGGLE_CC,      1, 27, 0, 127, "EQ"          },
  { PROGRAM_CHANGE, 1,  0, 0, 0,   "Clean" },
  { PROGRAM_CHANGE, 1,  1, 0, 0,   "Crunch"},
  { PROGRAM_CHANGE, 1,  2, 0, 0,   "Lead"  },
  { PROGRAM_CHANGE, 1,  3, 0, 0,   "Rhythm"},
  { PROGRAM_CHANGE, 1,  4, 0, 0,   "Solo"  },
  { PROGRAM_CHANGE, 1,  5, 0, 0,   "Ambient"},
  { PROGRAM_CHANGE, 1,  6, 0, 0,   "Metal" },
  { PROGRAM_CHANGE, 1,  7, 0, 0,   "Custom"},
};

// ======================================================================
// MAPPATURA MANOPOLE / ESPRESSIONE -> CC MIDI
// ======================================================================
struct AnalogMapping {
  uint8_t channel;
  uint8_t cc;
  const char* label;
};

// Indici 0-9: manopole fisse. Indici 10-11: pedali espressione.
// CC rinumerati 1-12 apposta: quelli 40+ sono gia' impegnati dalla mappatura
// dinamica per-effetto qui sotto, e i due gruppi non devono mai sovrapporsi
// (altrimenti in Guitarix una manopola "fissa" finirebbe per pilotare anche
// il parametro di un effetto che usa lo stesso numero di CC).
static const AnalogMapping ANALOG_MAP[NUM_ANALOG] = {
  { 1,  1, "Gain"     },  // manopola 1 (piu' a sinistra): stadio d'ingresso/pre
  { 1,  2, "Tone"     },  // manopola 2
  { 1,  3, "Wet/Dry"  },  // manopola 3
  { 1,  4, "Level"    },  // manopola 4
  { 1,  5, "Bass"     },  // manopola 5
  { 1,  6, "Mid"      },  // manopola 6
  { 1,  7, "Treble"   },  // manopola 7
  { 1,  8, "Rate"     },  // manopola 8
  { 1,  9, "Depth"    },  // manopola 9
  { 1, 10, "Feedback" },  // manopola 10 (piu' a destra)
  { 1, 11, "Volume"   },  // pedale espressione 1
  { 1, 12, "Wah"      },  // pedale espressione 2
};

// ======================================================================
// MAPPATURA MANOPOLE IN MODALITA' DINAMICA (una riga per ciascuno degli 8
// effetti TOGGLE_CC di SWITCH_MAP, stesso ordine/indice). Quando un effetto
// ha il "focus", le 6 manopole controllano questi parametri invece di quelli
// fissi di ANALOG_MAP. MODIFICA QUESTA TABELLA in base ai parametri reali
// del plugin Guitarix corrispondente (poi rifai il MIDI Learn su ciascuno).
// Lascia "-" per una manopola che non vuoi usare per quell'effetto.
// ======================================================================
struct EffectPotMapping {
  uint8_t cc;
  const char* label;
};

static const EffectPotMapping EFFECT_POT_MAP[NUM_SWITCHES][NUM_POTS] = {
  // 0: Overdrive
  { {40, "Drive"}, {41, "Tone"}, {42, "Level"}, {43, "-"}, {44, "-"}, {45, "-"}, {46, "-"}, {47, "-"}, {48, "-"}, {49, "-"} },
  // 1: Distortion
  { {50, "Drive"}, {51, "Tone"}, {52, "Level"}, {53, "-"}, {54, "-"}, {55, "-"}, {56, "-"}, {57, "-"}, {58, "-"}, {59, "-"} },
  // 2: Chorus
  { {60, "Rate"}, {61, "Depth"}, {62, "Mix"}, {63, "-"}, {64, "-"}, {65, "-"}, {66, "-"}, {67, "-"}, {68, "-"}, {69, "-"} },
  // 3: Reverb
  { {70, "Size"}, {71, "Decay"}, {72, "Mix"}, {73, "-"}, {74, "-"}, {75, "-"}, {76, "-"}, {77, "-"}, {78, "-"}, {79, "-"} },
  // 4: Delay
  { {80, "Time"}, {81, "Feedback"}, {82, "Mix"}, {83, "-"}, {84, "-"}, {85, "-"}, {86, "-"}, {87, "-"}, {88, "-"}, {89, "-"} },
  // 5: Wah on/off
  { {90, "Range"}, {91, "Q"}, {92, "-"}, {93, "-"}, {94, "-"}, {95, "-"}, {96, "-"}, {97, "-"}, {98, "-"}, {99, "-"} },
  // 6: Noise Gate
  { {100, "Threshold"}, {101, "Release"}, {102, "-"}, {103, "-"}, {104, "-"}, {105, "-"}, {106, "-"}, {107, "-"}, {108, "-"}, {109, "-"} },
  // 7: EQ
  { {110, "Low"}, {111, "Mid"}, {112, "High"}, {113, "-"}, {114, "-"}, {115, "-"}, {116, "-"}, {117, "-"}, {118, "-"}, {119, "-"} },
  // 8-15: switch banco (PROGRAM_CHANGE), mai usati come focus: righe vuote/non lette
  {}, {}, {}, {}, {}, {}, {}, {},
};
