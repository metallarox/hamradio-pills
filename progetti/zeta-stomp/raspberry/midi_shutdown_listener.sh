#!/bin/bash
# Ascolta i messaggi MIDI dalla pedaliera e spegne la Raspberry Pi in modo
# pulito quando riceve il comando dedicato (CC 13, valore 127 sul canale 1),
# inviato dalla voce di menu "Spegni Raspberry" della pedaliera.

# Aspetta che la porta MIDI della pedaliera (creata da a2jmidid quando si
# connette via Bluetooth) sia disponibile, riprovando ogni 5 secondi.
while true; do
  PORT=$(aconnect -i | grep -i "Pedale" | head -n1 | awk '{print $2}' | tr -d ':')
  if [ -n "$PORT" ]; then
    break
  fi
  sleep 5
done

# Da qui in poi resta in ascolto per sempre, riga per riga, dei messaggi MIDI
# in arrivo su quella porta.
aseqdump -p "$PORT" | while read -r line; do
  if echo "$line" | grep -q "Control change.*controller 13, value 127"; then
    logger "Comando di spegnimento ricevuto dalla pedaliera"
    sudo shutdown -h now
  fi
done
