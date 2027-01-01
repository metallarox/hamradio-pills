#!/usr/bin/env python3
# Stampa l'elenco REALE di tutti i banchi e preset cosi' come sono adesso
# in Guitarix, interrogandolo via RPC (richiede Guitarix avviato con "-p 7000",
# gia' impostato in avvia_guitarix.sh). Usalo solo per leggere l'elenco e
# copiarlo: non modifica nulla.
import socket
import json

s = socket.socket()
s.connect(("localhost", 7000))
s.sendall((json.dumps({"jsonrpc": "2.0", "method": "banks", "params": [], "id": "1"}) + "\n").encode())
buf = b""
while not buf.endswith(b"\n"):
    buf += s.recv(4096)
banks = json.loads(buf.decode())["result"]

for i, b in enumerate(banks):
    print(f"--- Banco {i}: {b.get('name')} ---")
    for j, p in enumerate(b.get("presets", [])):
        print(f"  preset {j}: {p}")
