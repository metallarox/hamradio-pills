#!/usr/bin/env python3
# ============================================================
# Traduce i comandi di cambio banco/preset della pedaliera (MIDI Bank
# Select + Program Change) in comandi RPC verso Guitarix, che carica il
# banco e il preset indicandoli per NOME invece che per posizione nella
# lista. Cosi' riordinare o scaricare nuovi banchi in Guitarix non
# disallinea piu' la pedaliera.
#
# Richiede Guitarix avviato con l'opzione "-p 7000" (porta di controllo
# remoto), gia' aggiunta allo script di avvio avvia_guitarix.sh.
#
# L'UNICA cosa da tenere aggiornata a mano e' il file pedal_banks.txt
# (un nome di banco per riga, nello stesso ordine dei numeri banco della
# pedaliera) -- stesso ordine/nomi di GUITARIX_BANK_NAMES nel firmware.
# ============================================================
import socket
import json
import subprocess
import re
import time
import os

RPC_PORT = 7000
BANK_NAMES_FILE = os.path.expanduser("~/pedal_banks.txt")


def load_bank_names():
    """Legge pedal_banks.txt: una riga = un nome di banco, nell'ordine
    usato dalla pedaliera (riga 1 = banco 0, riga 2 = banco 1, ecc.)."""
    with open(BANK_NAMES_FILE) as f:
        return [line.strip() for line in f if line.strip()]


def connect_rpc():
    """Si collega alla porta RPC di Guitarix, riprovando finche' non e'
    pronta (utile se questo script parte prima di Guitarix)."""
    while True:
        try:
            s = socket.socket()
            s.connect(("localhost", RPC_PORT))
            return s
        except OSError:
            print("Guitarix RPC non disponibile, riprovo tra 5s...")
            time.sleep(5)


def rpc_call(sock, method, params):
    """Chiamata RPC che aspetta una risposta (es. "banks")."""
    msg = json.dumps({"jsonrpc": "2.0", "method": method, "params": params, "id": "1"}) + "\n"
    sock.sendall(msg.encode())
    buf = b""
    while not buf.endswith(b"\n"):
        chunk = sock.recv(4096)
        if not chunk:
            raise ConnectionError("Guitarix ha chiuso la connessione RPC")
        buf += chunk
    return json.loads(buf.decode())


def rpc_notify(sock, method, params):
    """Comando RPC "spara e dimentica", senza aspettare risposta (usato
    per "setpreset": e' cosi' che lo fa anche lo sviluppatore di Guitarix
    nei suoi stessi script di esempio)."""
    msg = json.dumps({"jsonrpc": "2.0", "method": method, "params": params}) + "\n"
    sock.sendall(msg.encode())


def get_pedale_port():
    """Trova il nome della porta ALSA della pedaliera (creata da a2jmidid
    quando la pedaliera e' connessa via Bluetooth/USB)."""
    try:
        out = subprocess.check_output(["aconnect", "-i"]).decode()
    except subprocess.CalledProcessError:
        return None
    for line in out.splitlines():
        if "Pedale" in line:
            return line.split()[1].rstrip(":")
    return None


def main():
    bank_names = load_bank_names()
    print(f"Caricati {len(bank_names)} nomi di banco da {BANK_NAMES_FILE}")

    sock = connect_rpc()
    print("Connesso alla porta RPC di Guitarix.")

    port = None
    while port is None:
        port = get_pedale_port()
        if port is None:
            print("Porta MIDI della pedaliera non trovata, riprovo tra 5s...")
            time.sleep(5)
    print(f"Porta MIDI della pedaliera trovata: {port}")

    pending_bank_select = None  # ultimo valore di Bank Select (CC0) ricevuto

    proc = subprocess.Popen(["aseqdump", "-p", port], stdout=subprocess.PIPE, text=True)
    for line in proc.stdout:
        m_cc = re.search(r"Control change.*controller (\d+), value (\d+)", line)
        m_pc = re.search(r"Program change.*program (\d+)", line)

        if m_cc:
            cc_num, cc_val = int(m_cc.group(1)), int(m_cc.group(2))
            if cc_num == 0:  # Bank Select
                pending_bank_select = cc_val

        if m_pc:
            program = int(m_pc.group(1))
            if pending_bank_select is None:
                pending_bank_select = None
                continue
            bank_index = pending_bank_select
            pending_bank_select = None

            if bank_index >= len(bank_names):
                print(f"Banco numero {bank_index} non presente in {BANK_NAMES_FILE}, ignorato.")
                continue
            bank_name = bank_names[bank_index]

            try:
                banks = rpc_call(sock, "banks", [])["result"]
            except (ConnectionError, OSError, KeyError):
                print("Connessione RPC persa, mi ricollego...")
                sock = connect_rpc()
                continue

            bank_entry = next((b for b in banks if b.get("name") == bank_name), None)
            if bank_entry is None:
                print(f"Banco '{bank_name}' non trovato in Guitarix in questo momento.")
                continue
            presets = bank_entry.get("presets", [])
            if program >= len(presets):
                print(f"Banco '{bank_name}': preset numero {program} non esiste (ne ha solo {len(presets)}).")
                continue

            preset_name = presets[program]
            rpc_notify(sock, "setpreset", [bank_name, preset_name])
            print(f"Caricato: {bank_name} / {preset_name}")


if __name__ == "__main__":
    main()
