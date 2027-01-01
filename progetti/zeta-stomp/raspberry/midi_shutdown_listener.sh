#!/bin/bash
# Ascolta i messaggi MIDI dalla pedaliera e spegne la Raspberry Pi in modo
# pulito quando riceve il comando dedicato (CC 13, valore 127 sul canale 1),
# inviato dalla voce di menu "Spegni Raspberry" della pedaliera.
#
# Se la pedaliera si scollega (Bluetooth caduto, cavo staccato, spenta), lo
# script la cerca di nuovo e riprende da solo.

pedale() {   # numero del client ALSA della pedaliera, vuoto se non c'e'
  local nome n
  for nome in Pedale Pedaliera; do   # nome via Bluetooth, poi nome via USB
    n=$(aconnect -i 2>/dev/null | sed -n "s/^client \([0-9]*\): '.*$nome.*/\1/p" | head -n1)
    [ -n "$n" ] && echo "$n" && return
  done
}

DUMP=""
trap '[ -n "$DUMP" ] && kill "$DUMP" 2>/dev/null' EXIT

while true; do
  PORT=$(pedale)
  if [ -z "$PORT" ]; then
    sleep 2
    continue
  fi

  # 0:1 e' la porta su cui ALSA annuncia i dispositivi che se ne vanno.
  exec 3< <(exec aseqdump -p "0:1,$PORT")
  DUMP=$!
  while true; do
    if read -r -t 2 line <&3; then
      if [[ "$line" =~ Control\ change.*controller\ 13,\ value\ 127 ]]; then
        logger "Comando di spegnimento ricevuto dalla pedaliera"
        sudo shutdown -h now
      elif [[ "$line" =~ (Client\ exit\ +client\ $PORT$|Port\ exit\ +$PORT:) ]]; then
        break
      fi
    else
      # Codice oltre 128: nessun messaggio in 2 secondi. Altrimenti aseqdump e' finito.
      [ $? -gt 128 ] && [ "$(pedale)" = "$PORT" ] || break
    fi
  done
  kill "$DUMP" 2>/dev/null
  wait "$DUMP" 2>/dev/null
  DUMP=""
  exec 3<&-
  sleep 1
done
