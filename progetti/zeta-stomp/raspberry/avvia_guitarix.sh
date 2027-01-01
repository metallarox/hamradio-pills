#!/bin/bash
#
# avvia_guitarix.sh — Avvia JACK + a2jmidid (bridge MIDI) + Guitarix o Rakarrack
#
# USO:
#   ./avvia_guitarix.sh              (parte Guitarix, l'impostazione di default)
#   ./avvia_guitarix.sh guitarix
#   ./avvia_guitarix.sh rakarrack
#
# PRIMA DI USARLO devi trovare il nome esatto della tua scheda audio (es. la
# Scarlett 2i2) e scriverlo qui sotto in AUDIO_DEVICE. Per trovarlo:
#
#   cat /proc/asound/cards
#
# Vedrai qualcosa tipo:
#   0 [Scarlett2i2USB]: USB-Audio - Scarlett 2i2 USB
#
# In quel caso AUDIO_DEVICE diventa "hw:Scarlett2i2USB" (il nome tra
# quadre, senza spazi). Se hai dubbi, lancia anche `aplay -l` per un elenco
# più leggibile con la descrizione completa di ogni scheda.

# ============================================================
# CONFIGURAZIONE — MODIFICA QUESTI VALORI PER IL TUO SISTEMA
# ============================================================
AUDIO_DEVICE="hw:USB"   # <-- cambia con il nome trovato sopra
SAMPLE_RATE=48000
BUFFER_SIZE=256         # alzato da 128: elimina i crepitii sotto carico sulla Raspberry Pi
PERIODS=2
# ============================================================

set -u

APP="${1:-guitarix}"

if [ "$APP" != "guitarix" ] && [ "$APP" != "rakarrack" ]; then
  echo "Uso: $0 [guitarix|rakarrack]"
  exit 1
fi

# Rakarrack si chiama in modo diverso a seconda della distro/pacchetto installato
if [ "$APP" = "rakarrack" ]; then
  if command -v rakarrack-plus &> /dev/null; then
    APP_CMD="rakarrack-plus"
  elif command -v rakarrack &> /dev/null; then
    APP_CMD="rakarrack"
  else
    echo "Rakarrack non risulta installato."
    echo "Installalo con: sudo apt install rakarrack-plus   (oppure: sudo apt install rakarrack)"
    exit 1
  fi
else
  if ! command -v guitarix &> /dev/null; then
    echo "Guitarix non risulta installato. Installalo con: sudo apt install guitarix"
    exit 1
  fi
  APP_CMD="guitarix"
fi

JACK_PID=""
A2J_PID=""
STARTED_JACK=0

cleanup() {
  echo ""
  echo "Chiusura in corso..."
  if [ -n "$A2J_PID" ]; then
    kill "$A2J_PID" 2>/dev/null
  fi
  if [ "$STARTED_JACK" = "1" ] && [ -n "$JACK_PID" ]; then
    kill "$JACK_PID" 2>/dev/null
  fi
  echo "Fatto."
}
trap cleanup EXIT INT TERM

# --- JACK: lo avvio solo se non è già in esecuzione (evita conflitti) ---
if pgrep -x jackd > /dev/null; then
  echo "JACK è già in esecuzione, lo riuso così com'è."
else
  echo "Avvio JACK (dispositivo: $AUDIO_DEVICE, ${SAMPLE_RATE}Hz, buffer ${BUFFER_SIZE}x${PERIODS})..."
  jackd -d alsa -d "$AUDIO_DEVICE" -r "$SAMPLE_RATE" -p "$BUFFER_SIZE" -n "$PERIODS" &
  JACK_PID=$!
  STARTED_JACK=1
  sleep 3

  if ! pgrep -x jackd > /dev/null; then
    echo ""
    echo "ERRORE: JACK non è partito."
    echo "Controlla il valore di AUDIO_DEVICE in cima a questo script:"
    echo "  attuale: $AUDIO_DEVICE"
    echo "Esegui 'cat /proc/asound/cards' per vedere il nome corretto della tua scheda."
    exit 1
  fi
fi

# --- a2jmidid: bridge ALSA-MIDI -> JACK, senza la pedaliera non compare in Guitarix ---
echo "Avvio bridge MIDI (a2jmidid)..."
a2jmidid -e &
A2J_PID=$!
sleep 1

# --- Applicazione ---
echo "Avvio $APP_CMD..."
echo "(Chiudi $APP_CMD normalmente per terminare tutto in modo pulito, JACK e a2jmidid compresi)"
if [ "$APP_CMD" = "guitarix" ]; then
  # -p 7000 apre la porta di controllo remoto (RPC), usata dagli script
  # midi_preset_bridge.py / generate_preset_tables.py per caricare/leggere
  # banchi e preset per NOME invece che per posizione nella lista.
  "$APP_CMD" -p 7000 &
else
  "$APP_CMD" &
fi
APP_PID=$!

# Collegamento automatico delle porte audio/MIDI alla scheda: le connessioni
# JACK non sono MAI permanenti da sole, si azzerano ogni volta che il server
# JACK riparte da zero (come fa questo script ad ogni avvio) -- quindi vanno
# rifatte qui, una volta per tutte, invece che a mano ogni volta.
if [ "$APP" = "guitarix" ]; then
  (
    for i in $(seq 1 15); do
      if jack_lsp 2>/dev/null | grep -q "gx_head_amp:in_0"; then
        break
      fi
      sleep 1
    done
    jack_connect system:capture_1 gx_head_amp:in_0 2>/dev/null
    jack_connect gx_head_fx:out_0 system:playback_1 2>/dev/null
    jack_connect gx_head_fx:out_1 system:playback_2 2>/dev/null

    # Il numero tra parentesi quadre nel nome della porta MIDI Bluetooth
    # (es. "Pedale [128]") e' un ID assegnato da ALSA che puo' cambiare da un
    # collegamento all'altro. Per questo la porta si cerca di continuo: cosi'
    # la pedaliera torna a funzionare anche se si accende dopo, o se cade il
    # Bluetooth e poi ritorna.
    while kill -0 "$APP_PID" 2>/dev/null; do
      # "Pedale" e' il nome via Bluetooth, "Pedaliera Chitarra" quello via USB.
      PEDALE_PORT=$(jack_lsp 2>/dev/null | grep "a2j:Pedale.*capture" | head -n1)
      [ -z "$PEDALE_PORT" ] && PEDALE_PORT=$(jack_lsp 2>/dev/null | grep "a2j:Pedaliera.*capture" | head -n1)
      if [ -n "$PEDALE_PORT" ] && ! jack_lsp -c "$PEDALE_PORT" 2>/dev/null | grep -q "gx_head_amp:midi_in_1"; then
        jack_connect "$PEDALE_PORT" gx_head_amp:midi_in_1 2>/dev/null && echo "Pedaliera collegata: $PEDALE_PORT"
      fi
      sleep 2
    done
  ) &
fi

wait "$APP_PID"
# Alla chiusura di guitarix/rakarrack, il 'trap cleanup' sopra pulisce automaticamente
