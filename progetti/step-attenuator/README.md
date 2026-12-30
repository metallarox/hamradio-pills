# Programmable Step Attenuator V2.2

Creato da Elia Parussini (IV3HGA), con IW3SMV. Wemos D1 mini Pro (ESP8266), 8 ponti H, 0-121 dB a passi di 1 dB.

## Contenuto
- `kicad/` progetto KiCad 10, libreria del Wemos, distinta base e Gerber (2 strati, 123,17 x 91,11 mm)
- `firmware/` sorgente Arduino, `step_attenuator_v2.bin` e il simulatore
- `software/` programma per PC
- `contenitore/` scatola da stampare in 3D, versione 1.0, vedi [LEGGIMI](contenitore/LEGGIMI.md)

## Prima accensione, in quest'ordine
1. **Senza Wemos** e senza attenuatore, alimenta a 24 V con limite di corrente a 0,2 A. Controlla 5 V su C4 e circa 4,7 V sul pin 5V dello zoccolo.
   Il 7805 (U1) va avvitato coricato sulla scheda con una vite M3 e pad termico o pasta, prima di saldare i pin (aletta = massa); R23 va tenuta sollevata di circa 5 mm.
2. Carica il firmware nel Wemos (sotto), spegni, inseriscilo con la USB verso il bordo e riaccendi. Il display deve mostrare la tensione letta e poi 121 dB.
3. Metti un LED con 2,2 kohm in serie su un'uscita e manda `TEST 1`: deve lampeggiare.
4. Misura le bobine con il tester (circa 262 ohm per l'HP 33304 a 24 V), poi collega l'attenuatore **senza segnale RF** e prova da `TEST 1` a `TEST 8`: ogni sezione deve scattare due volte.
5. Misura le singole sezioni con VNA o generatore + analizzatore. Se una lavora al contrario: `INV n 1`.

**Attenzione:** `TEST` cambia l'attenuazione per circa 0,6 s. Non usarlo con segnale applicato.

## Caricare il firmware
    pip install esptool
    esptool --chip esp8266 --baud 460800 write-flash 0x0 step_attenuator_v2.bin
Da Arduino IDE: core esp8266 3.x, libreria U8g2, scheda "LOLIN(WEMOS) D1 R2 & mini" (va bene anche per il Pro).

Puoi programmarlo anche montato. Non tenere premuto l'encoder all'accensione: D3 basso manda l'ESP8266 in modalità programmazione.

## Connettori Dupont
| | Pin 1 (quadrato) | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| J10 encoder | CLK (A) | DT (B) | SW | +3V3 | GND |
| J12 OLED | GND | VCC 3,3 V | SCL | SDA | |

Encoder: modulo KY-040, oppure encoder nudo (A, B, pulsante verso GND; il +3V3 non serve).
OLED: SSD1306 0,96" I2C. **Alcuni moduli hanno GND e VCC scambiati**: controlla la serigrafia del modulo.
Se il valore cala girando in senso orario, scambia CLK e DT. Se servono due scatti per 1 dB, metti `ENC_STEPS = 2`.

## Uso
| Azione | Effetto |
|---|---|
| Gira | Sceglie il nuovo valore, l'attenuatore non si muove |
| Premi | Conferma e commuta |
| Premi su 0 dB | Chiede una seconda conferma; girando si annulla |
| Pressione lunga | Passo 1 dB / 10 dB |

Un valore non confermato si annulla dopo 20 secondi. All'accensione va sempre a 121 dB.

## RF / WiFi
Selettore SW1 (o un interruttore su J11): chiuso a GND = solo RF, WiFi spento. Se usi J11, lascia SW1 su WiFi.
Puoi spostarlo a scheda accesa: l'attenuazione non cambia.

Limite dell'ESP8266: all'accensione e dopo un reset il chip può eseguire una breve calibrazione radio prima che
parta il firmware. Per misure molto sensibili accendi la scheda prima di iniziare.

In WiFi, al primo avvio crea la rete `StepAtt-XXXX`; la chiave appare sul display per 15 secondi
(oppure con `WIFI?` via USB). Apri http://192.168.4.1 e, se vuoi, imposta la rete di casa:
poi la pagina sarà su http://stepatt.local

## Comandi USB (USB del Wemos, 115200 baud, fine riga = invio)
| Comando | |
|---|---|
| `ATT 37` / `ATT?` | imposta / legge |
| `ATT 0 CONFIRM` | 0 dB |
| `STAT?` `VIN?` `*IDN?` | stato, tensione, identificazione |
| `TEST n` | muove la sezione n (1-8) e la rimette a posto |
| `RESYNC` | ripete l'impulso su tutte le sezioni |
| `PULSE ms` | durata impulso, 20-100 (default 40) |
| `INV n 0/1` | inverte la polarità della sezione n |
| `VCAL 24.05` | corregge la lettura dei 24 V con il valore misurato col tester |
| `WIFI rete;password` | salva la rete e si ricollega |

Oppure si usa il programma per PC: `python3 software/step_attenuator.py` (serve tkinter; via USB anche `pip install pyserial`).

**Attenzione:** alcuni programmi, aprendo la porta seriale, resettano il Wemos e l'attenuatore torna a 121 dB.
In Python:

    import serial
    s = serial.Serial(baudrate=115200, timeout=2)
    s.port = "/dev/ttyUSB0"; s.dtr = False; s.rts = False
    s.open()
    s.write(b"ATT 37\n"); print(s.readline())

## Alimentazione
24 V DC -> fusibile -> diodo -> R23 (68 ohm 3 W, ignifuga) e C2 (470 uF) -> 7805 -> diodo -> 5 V del Wemos.
Calore stimato: 0,2 W su R23 e 0,7 W sul 7805 in modalita' RF; 0,8 W e 1,2 W con il WiFi acceso.
Se R23 scotta appena accesa la scheda, spegni: c'e' un corto sui 5 V.

## Attenuatori e uscite
Attenuatori: HP 33304 (0-11 dB) su J1-J4 e HP 33305 (0-110 dB) su J5-J8, bobine a 24 V (targhetta 24-30 V DC).
Pin A al terminale con il + dal lato del valore in dB, pin B all'altro (con INV = 0).
Prima di collegare misurare le bobine: circa 262 ohm per il 33304 a 24 V. Potenza RF massima 2 W continui (etichetta del 33304).

Ordine: 1, 2, 4A, 4B, 10, 20, 40A, 40B dB. Pin 1 = A. Inserita = A positivo, B negativo (se INV = 0).
