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
#
# Se la pedaliera si scollega (Bluetooth caduto, cavo staccato, spenta), lo
# script la cerca di nuovo e riprende da solo. Lo stesso vale per Guitarix.
# ============================================================
import socket
import json
import select
import subprocess
import re
import time
import os

RPC_PORT = 7000
BANK_NAMES_FILE = os.path.expanduser("~/pedal_banks.txt")
PEDALE_NAMES = ("Pedale", "Pedaliera")   # nome via Bluetooth e nome via USB
RETRY_S = 2   # ogni quanti secondi cercare la pedaliera, e controllare che ci sia ancora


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
    """Numero del client ALSA della pedaliera, oppure None se non c'e'."""
    try:
        out = subprocess.check_output(["aconnect", "-i"], text=True, errors="replace")
    except (subprocess.CalledProcessError, OSError):
        return None
    for name in PEDALE_NAMES:
        m = re.search(rf"^client (\d+): '.*{name}", out, re.M)
        if m:
            return m.group(1)
    return None


def wait_pedale():
    """Aspetta che la pedaliera sia collegata e restituisce il suo client."""
    port = get_pedale_port()
    if port is None:
        print("Pedaliera non collegata, la cerco...")
    while port is None:
        time.sleep(RETRY_S)
        port = get_pedale_port()
    print(f"Pedaliera trovata: client {port}")
    return port


def midi_lines(port):
    """Righe di aseqdump, finche' la pedaliera resta collegata.

    Oltre alla pedaliera si ascolta la porta 0:1, su cui ALSA annuncia i
    dispositivi che se ne vanno: serve perche' una pedaliera che torna subito
    puo' riavere lo stesso numero, e un controllo periodico non lo vedrebbe."""
    gone = re.compile(rf"(Client exit\s+client {port}\b|Port exit\s+{port}:)")
    proc = subprocess.Popen(["aseqdump", "-p", f"0:1,{port}"], stdout=subprocess.PIPE)
    fd = proc.stdout.fileno()
    buf = b""
    try:
        while True:
            if not select.select([fd], [], [], RETRY_S)[0]:
                if get_pedale_port() != port:
                    return
                continue
            chunk = os.read(fd, 4096)
            if not chunk:            # aseqdump e' terminato
                return
            buf += chunk
            *lines, buf = buf.split(b"\n")
            for raw in lines:
                line = raw.decode(errors="replace")
                if gone.search(line):
                    return
                yield line
    finally:
        proc.kill()
        proc.wait()


def load_preset(sock, bank_name, program):
    """Carica il preset numero "program" del banco "bank_name"."""
    banks = rpc_call(sock, "banks", [])["result"]
    bank_entry = next((b for b in banks if b.get("name") == bank_name), None)
    if bank_entry is None:
        print(f"Banco '{bank_name}' non trovato in Guitarix in questo momento.")
        return
    presets = bank_entry.get("presets", [])
    if program >= len(presets):
        print(f"Banco '{bank_name}': preset numero {program} non esiste (ne ha solo {len(presets)}).")
        return
    rpc_notify(sock, "setpreset", [bank_name, presets[program]])
    print(f"Caricato: {bank_name} / {presets[program]}")


def main():
    bank_names = load_bank_names()
    print(f"Caricati {len(bank_names)} nomi di banco da {BANK_NAMES_FILE}")

    sock = connect_rpc()
    print("Connesso alla porta RPC di Guitarix.")

    while True:
        bank = None  # ultimo valore di Bank Select (CC0) ricevuto
        for line in midi_lines(wait_pedale()):
            m_cc = re.search(r"Control change.*controller (\d+), value (\d+)", line)
            if m_cc and int(m_cc.group(1)) == 0:
                bank = int(m_cc.group(2))
            m_pc = re.search(r"Program change.*program (\d+)", line)
            if not m_pc or bank is None:
                continue
            index, bank = bank, None
            if index >= len(bank_names):
                print(f"Banco numero {index} non presente in {BANK_NAMES_FILE}, ignorato.")
                continue
            for _ in range(2):       # se Guitarix e' stato riavviato, ricollega e riprova
                try:
                    load_preset(sock, bank_names[index], int(m_pc.group(1)))
                    break
                except (OSError, KeyError, ValueError):
                    print("Connessione RPC persa, mi ricollego...")
                    sock.close()
                    sock = connect_rpc()
        print("Pedaliera scollegata.")
        time.sleep(1)


if __name__ == "__main__":
    main()
