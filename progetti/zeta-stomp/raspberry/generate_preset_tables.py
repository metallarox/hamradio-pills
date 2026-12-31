#!/usr/bin/env python3
# ============================================================
# Interroga Guitarix via RPC per l'elenco REALE e aggiornato di banchi e
# preset, e genera direttamente il codice C++ di GUITARIX_BANK_NAMES e
# PRESET_NAMES pronto da incollare in config.h -- zero scrittura a mano,
# zero rischio di virgole dimenticate o nomi sbagliati.
#
# USO:
#   python3 generate_preset_tables.py > tabelle_generate.txt
#
# Poi apri tabelle_generate.txt, copia tutto il contenuto, e incollalo in
# config.h al posto delle vecchie definizioni di GUITARIX_BANK_NAMES e
# PRESET_NAMES (sostituendo dalla riga "static const char* GUITARIX_BANK_NAMES"
# fino alla riga "};" che chiude PRESET_NAMES, comprese).
#
# Aggiorna anche automaticamente pedal_banks.txt (usato dal bridge MIDI),
# cosi' resta sempre coerente con quello che genera qui.
#
# Richiede Guitarix avviato con "-p 7000" (gia' impostato in avvia_guitarix.sh).
# ============================================================
import socket
import json
import os

RPC_PORT = 7000
BANK_NAMES_FILE = os.path.expanduser("~/pedal_banks.txt")


def rpc_banks():
    s = socket.socket()
    s.connect(("localhost", RPC_PORT))
    s.sendall((json.dumps({"jsonrpc": "2.0", "method": "banks", "params": [], "id": "1"}) + "\n").encode())
    buf = b""
    while not buf.endswith(b"\n"):
        buf += s.recv(4096)
    return json.loads(buf.decode())["result"]


def cpp_escape(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')


def main():
    banks = rpc_banks()

    max_index = max(31, len(banks) - 1)  # stesso GUITARIX_BANK_MAX del firmware, o piu' se servisse

    print("// ============================================================")
    print("// Generato automaticamente da generate_preset_tables.py")
    print("// NON scrivere a mano dentro queste due tabelle: rilanciare lo")
    print("// script ogni volta che si aggiungono/rinominano banchi o preset")
    print("// in Guitarix, e incollare di nuovo qui il risultato.")
    print("// ============================================================")
    print(f"static const char* GUITARIX_BANK_NAMES[GUITARIX_BANK_MAX + 1] = {{")
    for i in range(max_index + 1):
        name = banks[i]["name"] if i < len(banks) else "-"
        print(f'  "{cpp_escape(name)}",  // {i}')
    print("};")
    print()
    print(f"static const char* PRESET_NAMES[GUITARIX_BANK_MAX + 1][NUM_BANKS] = {{")
    for i in range(max_index + 1):
        if i < len(banks):
            presets = banks[i].get("presets", [])
            cells = []
            for j in range(8):
                cells.append(f'"{cpp_escape(presets[j])}"' if j < len(presets) else '"-"')
            print(f'  {{ {", ".join(cells)} }},  // {i}: {banks[i]["name"]}')
        else:
            print("  {},")
    print("};")

    # Aggiorna anche pedal_banks.txt in automatico
    with open(BANK_NAMES_FILE, "w") as f:
        for b in banks:
            f.write(b["name"] + "\n")
    import sys
    print(f"\n// (pedal_banks.txt aggiornato automaticamente con {len(banks)} banchi)", file=sys.stderr)


if __name__ == "__main__":
    main()
