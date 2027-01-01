# Zeta Stomp, pedaliera MIDI per chitarra (ESP32-S3 + Raspberry Pi + Guitarix)

Un progetto di IW3SMV.

Pedaliera custom per chitarra: 16 footswitch, 10 manopole + 2 pedali di
espressione, display con diagnostica, LED di stato, uscita MIDI simultanea su
USB, DIN 5 poli e Bluetooth LE. Pilota [Guitarix](http://guitarix.org/) in
esecuzione su una Raspberry Pi, completamente **headless** (senza monitor né
tastiera): si accende e basta.

## Hardware

- **Scheda principale**: LilyGO T-Display S3 (ESP32-S3, 8MB PSRAM Octal)
- **16 footswitch**: 2× PCF8574 (espansori I2C, indirizzi `0x20`/`0x21`)
- **10 manopole + 2 pedali di espressione**: 3× ADS1115 (ADC I2C a 16 bit,
  indirizzi `0x48`/`0x49`/`0x4A`)
- **Voltmetro alimentazione**: 4° ADS1115 dedicato (`0x4B`), 1 solo canale
  usato, con partitore resistivo (trimmer multigiri, calibrato con un
  multimetro)
- **Memoria non volatile**: FRAM MB85RC256V (I2C, `0x50`) — salva valori
  manopole, stato effetti, preferenze, senza i limiti di scrittura di una
  EEPROM
- **17 LED WS2812** (uno per footswitch + uno per il footswitch Tuner/Mute)
- **Encoder rotativo** con pulsante, per il menu a schermo
- **Raspberry Pi 4** (o superiore) con Raspberry Pi OS, scheda audio USB
  (in questo progetto una Focusrite Scarlett 2i2)

Tutti gli indirizzi I2C, i pin GPIO usati e il motivo di ogni scelta sono
documentati nei commenti di `config.h` e nel foglio di calcolo allegato
(`pedaliera_impostazioni.xlsx`).

## Le tre misure (schede nuove, passo 53 mm)

Piccola (scheda madre), media (madre + 1 scheda comandi), grande (madre + 2
schede comandi uguali, la seconda con il ponte A0 chiuso). Per ognuna, in
`download/`, c'è il contenitore stampato in 3D e quello in compensato con
incastri a dita su tutti gli spigoli. `ZetaStomp_studio_strutturale.zip`
raccoglie le simulazioni (VTK, per ParaView). Sono bozze mai costruite.

**Batteria:** usare solo una 18650 con circuito di protezione, con fusibile da 2 A e
interruttore nel filo positivo, e controllare la polarità con il tester. Leggere il
`LEGGIMI.txt` del contenitore prima di collegarla.

## Struttura del repository

```
firmware/
  src/main.cpp          — logica principale del firmware (switch, manopole,
                           display, menu, MIDI, FRAM)
  src/config.h          — TUTTO quello che si personalizza: pin, indirizzi,
                           mappatura MIDI, nomi banchi/preset, soglie
  platformio.ini         — ambiente PlatformIO (board, librerie, versioni)
  fix_ble_midi_lib.py    — script di build: ripulisce un file di esempio
                           difettoso dentro la libreria ESP32-BLE-MIDI

raspberry/
  avvia_guitarix.sh          — avvia JACK + a2jmidid + Guitarix/Rakarrack
  midi_shutdown_listener.sh  — ascolta il comando MIDI di spegnimento dal menu
                                della pedaliera e fa lo shutdown pulito
  shutdown-pedaliera         — regola sudoers per lo shutdown senza password
  midi_preset_bridge.py      — traduce i cambi banco/preset della pedaliera in
                                comandi RPC verso Guitarix (per NOME, non per
                                posizione — vedi sezione dedicata sotto)
  generate_preset_tables.py  — interroga Guitarix e genera il codice C++ di
                                GUITARIX_BANK_NAMES/PRESET_NAMES da incollare
                                in config.h
  dump_guitarix_banks.py     — stampa l'elenco grezzo di banchi/preset (utile
                                per debug)
  pedal_banks.txt            — elenco nomi banco usato da midi_preset_bridge.py
                                (uno per riga, stesso ordine della pedaliera)

pedaliera_impostazioni.xlsx — riepilogo di tutte le impostazioni, divise per
                               area, con indicazione di dove si modificano
```

## 1. Firmware (ESP32-S3)

### Librerie e build

Il progetto usa [PlatformIO](https://platformio.org/). Apri la cartella
`firmware/` in VS Code con l'estensione PlatformIO installata, oppure da
riga di comando:

```
pio run --target upload
```

**Note importanti sulla piattaforma/librerie** (lezioni imparate a caro
prezzo durante lo sviluppo):

- Usa il fork **pioarduino** della piattaforma `espressif32`, non quella
  ufficiale (`platform = espressif32`) — quella ufficiale ha avuto a lungo
  problemi di manutenzione/installazione. Vedi la riga `platform =` in
  `platformio.ini`.
- La libreria `max22/ESP32-BLE-MIDI` **non supporta SysEx** (né invio né
  ricezione) — qualunque funzione che pensi di costruirci sopra, scartala
  in partenza.
- Versioni *recenti* di `NimBLE-Arduino` hanno smesso di includere il nome
  del dispositivo nell'annuncio Bluetooth per default: va aggiunto a mano
  (vedi il blocco `NimBLEAdvertisementData` in `main.cpp`, dentro `setup()`).
- `extra_scripts` in `platformio.ini` **deve** avere il prefisso `pre:`
  (`extra_scripts = pre:fix_ble_midi_lib.py`), altrimenti PlatformIO lo
  esegue come script POST (dopo la build, troppo tardi).

### Personalizzazione (`config.h`)

Tutto quello che cambia da installazione a installazione vive in
`config.h`, con commenti estesi su ogni blocco:

- Mappatura footswitch → CC/Program Change MIDI (`SWITCH_MAP`)
- Mappatura manopole → CC MIDI, sia fissa (`ANALOG_MAP`) sia per-effetto
  in modalità dinamica (`EFFECT_POT_MAP`)
- **`GUITARIX_BANK_NAMES`** e **`PRESET_NAMES`**: nomi reali dei banchi e
  preset di Guitarix, mostrati a display. **Non scriverli a mano**: usa
  `generate_preset_tables.py` sulla Raspberry Pi (vedi sotto) per generarli
  senza rischio di errori di sintassi (una virgola dimenticata tra due
  stringhe C++ le fonde in una sola, senza un errore chiaro in compilazione
  — è il bug più insidioso incontrato in tutto il progetto).
- Soglie di avviso (RAM, batteria), smoothing dei potenziometri, luminosità
  LED di default — tutte ulteriormente regolabili **dal menu della
  pedaliera** (encoder) una volta flashato il firmware, senza dover
  ricompilare: vedi `pedaliera_impostazioni.xlsx` per sapere quali.

## 2. Raspberry Pi

### Sistema operativo

Raspberry Pi OS (Bookworm), con **login automatico al Desktop** attivo
(`raspi-config` → System Options → Boot / Auto Login → Desktop Autologin):
serve un vero avvio del desktop in locale, senza che nessuno debba
collegarsi da remoto, perché JACK/Guitarix hanno bisogno di una sessione
grafica attiva.

Verifica che `/etc/lightdm/lightdm.conf` abbia:
```
autologin-session=rpd-labwc
```
(non `rpd-x`, che è la vecchia sessione X11 — su Bookworm il desktop di
default è Wayland/labwc).

### Avvio automatico di JACK + Guitarix

Copia `avvia_guitarix.sh` sulla Raspberry Pi, modifica `AUDIO_DEVICE` in
cima al file con il nome della tua scheda audio (`cat /proc/asound/cards`),
rendilo eseguibile (`chmod +x`), poi aggiungilo a
**`~/.config/labwc/autostart`** (il file di autostart del compositor
Wayland usato da Raspberry Pi OS — attenzione, **non** è lo stesso
meccanismo usato da X11/LXDE):

```
/home/<utente>/avvia_guitarix.sh > /home/<utente>/avvia_guitarix_log.txt 2>&1 &
```

Allo stesso file si aggiungono gli altri due script, che aspettano da soli
la pedaliera e Guitarix:

```
python3 -u /home/<utente>/midi_preset_bridge.py > /home/<utente>/bridge_log.txt 2>&1 &
/home/<utente>/midi_shutdown_listener.sh &
```

Reindirizzare l'output su un file di log è prezioso per il debug: gli
errori di autostart sono altrimenti silenziosi.

### Bluetooth

Se la pedaliera non si connette in modo stabile (cicli di
connetti/disconnetti), aggiorna BlueZ all'ultima versione:
```
sudo apt update && sudo apt install --only-upgrade bluez
```

Se la pedaliera si scollega e poi torna, via Bluetooth o via USB, gli
script la ritrovano da soli in pochi secondi.

### Spegnimento pulito senza monitor né tastiera

`dtoverlay=gpio-shutdown` (la soluzione "ufficiale" di Raspberry Pi OS) è
**rotto su Bookworm**. La soluzione usata qui: un comando MIDI dedicato
(CC 13, valore 127) inviato dal menu della pedaliera ("Spegni Raspberry",
con conferma), ascoltato da `midi_shutdown_listener.sh` sulla Pi, che
richiama `sudo shutdown -h now`. Richiede una regola sudoers dedicata
(`shutdown-pedaliera`, da mettere in `/etc/sudoers.d/` dopo aver sostituito
`UTENTE` con il proprio nome utente) per permettere lo
shutdown senza password.

In alternativa/aggiunta, per proteggersi dalla corruzione del filesystem in
caso di distacco improvviso dell'alimentazione: **Overlay Filesystem**
(`raspi-config` → Performance Options) rende la scheda SD di fatto di sola
lettura durante il funzionamento normale — si può staccare la corrente in
qualunque momento senza rischi.

### Banchi e preset per nome, non per posizione

Guitarix identifica normalmente banco e preset per **posizione** nella sua
lista interna — fragile: riordinare, scaricare o cancellare un banco
disallinea silenziosamente tutto. La soluzione qui: Guitarix viene avviato
con `-p 7000` (porta di controllo remoto RPC); `midi_preset_bridge.py`
intercetta i cambi banco/preset della pedaliera e li traduce in comandi RPC
che caricano il preset **per nome**, leggendo ogni volta l'elenco reale e
aggiornato di Guitarix — immune a riordini. L'unica cosa da tenere
aggiornata a mano è `pedal_banks.txt` (un nome di banco per riga, stesso
ordine dei numeri banco della pedaliera).

Dopo aver riorganizzato i banchi in Guitarix, rigenera le tabelle con:
```
python3 generate_preset_tables.py > tabelle_generate.txt
```
e incolla il risultato in `config.h` (sostituendo `GUITARIX_BANK_NAMES` e
`PRESET_NAMES`), poi ricompila e ricarica il firmware.

### Preset scaricati da internet: errori del modulo Convolver

I preset scaricati online spesso usano il modulo **Convolver** (simulazione
cassa via file di risposta all'impulso) puntando a un percorso file che
esisteva solo sul computer di chi li ha creati. Soluzione più robusta per
un uso live: sostituire il Convolver con il modulo **Cabinet** integrato di
Guitarix (nessun file esterno, molto più leggero per la CPU della Pi) —
perdi una piccola sfumatura di fedeltà timbrica, guadagni affidabilità e
margine di CPU.

## Impostazioni dell'audio

Scheda avviata via ALSA/JACK diretto (non PulseAudio/PipeWire), 48kHz,
buffer 256 campioni × 2 periodi (alzato da 128 per eliminare xrun/crepitii
sotto carico sulla Raspberry Pi — se la tua Pi è più potente o il tuo
progetto più leggero, puoi provare ad abbassarlo per meno latenza).

## Licenza

Progetto open source:

- **Software** (firmware e script): MIT, vedi `LICENSE-software-MIT.txt`.
- **Hardware e documentazione** (schede, contenitori, guida): CERN-OHL-S-2.0,
  vedi `LICENSE-hardware-CERN-OHL-S-2.0.txt`.

Librerie e programmi usati dal progetto restano con le loro licenze.
