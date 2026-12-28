#!/usr/bin/env python3
"""Step Attenuator Control - comanda da PC il Programmable Step Attenuator V2.1
Creato da Elia Parussini (IV3HGA)

Interfaccia:      python3 step_attenuator.py
Riga di comando:  python3 step_attenuator.py --port /dev/ttyUSB0 --set 37
                  python3 step_attenuator.py --host stepatt.local --sweep 100:20:10 --dwell 2
Serve Python 3.8+ con tkinter. Via USB serve anche pyserial; via WiFi non serve altro.
"""
import argparse, csv, json, queue, sys, threading, time, urllib.error, urllib.parse, urllib.request
from datetime import datetime

VERSION = "1.0.0"
ATT_MAX = 121
SECTIONS = [("1", 1), ("2", 2), ("4A", 4), ("4B", 4), ("10", 10), ("20", 20), ("40A", 40), ("40B", 40)]


class AttError(Exception):
    pass


def db_to_mask(db):
    """Stessa scomposizione del firmware (att_logic.h)."""
    tens = min(db // 10, 11)
    units, mask = db - tens * 10, 0
    for bit, weight in ((6, 4), (7, 4), (5, 2), (4, 1)):
        if tens >= weight:
            mask, tens = mask | 1 << bit, tens - weight
    for bit, weight in ((2, 4), (3, 4), (1, 2), (0, 1)):
        if units >= weight:
            mask, units = mask | 1 << bit, units - weight
    return mask


def sweep_values(start, stop, step):
    if not (0 <= start <= ATT_MAX and 0 <= stop <= ATT_MAX):
        raise AttError("i valori devono stare fra 0 e 121 dB")
    step = abs(int(step))
    if step < 1:
        raise AttError("il passo deve essere almeno 1 dB")
    out = list(range(start, stop + 1, step)) if stop >= start else list(range(start, stop - 1, -step))
    if out[-1] != stop:
        out.append(stop)
    return out


class SerialLink:
    """USB del Wemos, 115200 baud."""
    local = True

    def __init__(self, port):
        try:
            import serial
        except ImportError:
            raise AttError("manca pyserial: installalo con  pip install pyserial")
        self.name = port
        try:
            s = serial.Serial(baudrate=115200, timeout=0.2)
            s.port = port
            s.dtr = s.rts = False          # non resettare il Wemos aprendo la porta
            s.open()
        except (serial.SerialException, OSError) as e:
            raise AttError(f"non riesco ad aprire {port}: {e}")
        self.s, self.err = s, (serial.SerialException, OSError)
        try:
            import termios                 # su Linux, se si stacca il cavo
            self.err += (termios.error,)
        except ImportError:
            pass
        end = time.time() + 6              # se si è riavviato, gli lascio il tempo di partire
        while time.time() < end:
            try:
                if "StepAttenuator" in self.cmd("*IDN?", 0.7):
                    return
            except AttError:
                pass
        self.close()
        raise AttError(f"su {port} non risponde uno Step Attenuator")

    def cmd(self, text, timeout=3.0):
        try:
            self.s.reset_input_buffer()
            self.s.write((text + "\n").encode())
            end, buf = time.time() + timeout, b""
            while time.time() < end:
                buf += self.s.read(self.s.in_waiting or 1)
                while b"\n" in buf:
                    line, buf = buf.split(b"\n", 1)
                    line = line.decode("ascii", "ignore").strip()
                    if line:
                        return line
        except self.err as e:
            raise AttError(f"collegamento perso: {e}")
        raise AttError("nessuna risposta")

    def _ok(self, text):
        r = self.cmd(text)
        if r != "OK":
            raise AttError(r[4:] if r.startswith("ERR ") else r)

    def state(self):
        r = self.cmd("STAT?")
        try:
            d = dict(x.split("=", 1) for x in r.split())
            known = d["ATT"] != "?"
            att = int(d["ATT"]) if known else ATT_MAX
            vin = float(d["VIN"])
            return dict(known=known, att=att, mask=db_to_mask(att), vin=vin, vok=20 <= vin <= 30.5,
                        pulse=int(d["PULSE"]), inv=sum(1 << i for i, c in enumerate(d["INV"]) if c == "1"), mode=d["MODE"])
        except (KeyError, ValueError):
            raise AttError(f"risposta non valida: {r}")

    def set(self, db, confirm=False):
        self._ok(f"ATT {db} CONFIRM" if confirm else f"ATT {db}")

    def config(self, pulse, inv):
        now = self.state()
        if pulse != now["pulse"]:
            self._ok(f"PULSE {pulse}")
        for i in range(8):
            if (inv ^ now["inv"]) >> i & 1:
                self._ok(f"INV {i + 1} {inv >> i & 1}")

    def test(self, section):
        self._ok(f"TEST {section}")

    def close(self):
        self.s.close()


class HttpLink:
    """Pagina web della scheda, con il selettore su WiFi."""
    local = False

    def __init__(self, host):
        host = host.strip().rstrip("/")
        self.name, self.base = host, host if host.startswith("http") else "http://" + host
        self.state()

    def _req(self, path, data=None):
        body = urllib.parse.urlencode(data).encode() if data is not None else None
        rq = urllib.request.Request(self.base + path, body, {"X-StepAtt": "1"})
        try:
            with urllib.request.urlopen(rq, timeout=4) as r:
                return json.load(r)
        except urllib.error.HTTPError as e:
            try:
                raise AttError(json.load(e)["error"])
            except (ValueError, KeyError):
                raise AttError(f"errore HTTP {e.code}")
        except (OSError, ValueError) as e:
            raise AttError(f"{self.name} non risponde ({getattr(e, 'reason', e)})")

    def state(self):
        return dict(self._req("/api/state"), mode="WIFI")

    def set(self, db, confirm=False):
        self._req("/api/set", dict(att=db, confirm=int(confirm)))

    def config(self, pulse, inv):
        self._req("/api/config", dict(pulse=pulse, inv=inv))

    def test(self, section):
        raise AttError("la prova delle sezioni si fa via USB")

    def close(self):
        pass


class DemoLink:
    """Senza scheda: per provare il programma."""
    local = True
    name = "simulazione"

    def __init__(self):
        self.d = dict(known=True, att=ATT_MAX, mask=255, vin=24.1, vok=True, pulse=40, inv=0, mode="DEMO")

    def state(self):
        return dict(self.d)

    def set(self, db, confirm=False):
        if not 0 <= db <= ATT_MAX:
            raise AttError("valore fuori scala (0-121 dB)")
        if db == 0 and not confirm and self.d["att"]:
            raise AttError("0 dB richiede conferma")
        time.sleep(0.05 * bin(self.d["mask"] ^ db_to_mask(db)).count("1"))
        self.d.update(att=db, mask=db_to_mask(db))

    def config(self, pulse, inv):
        self.d.update(pulse=pulse, inv=inv)

    def test(self, section):
        time.sleep(0.7)

    def close(self):
        pass


def list_ports():
    try:
        from serial.tools import list_ports as lp
        return [p.device for p in lp.comports() if p.vid or "USB" in p.device or "ACM" in p.device]
    except ImportError:
        return []


# ---------------------------------------------------------------- interfaccia
def run_gui(demo=False):
    import tkinter as tk
    from tkinter import ttk, filedialog, messagebox

    BG, PANEL, INK, MUTE, LINE, ACC, WARN = "#101820", "#18232d", "#e9f1f6", "#8fa3b2", "#2b3a47", "#22b8f0", "#ff8a5c"

    class App(tk.Tk):
        def __init__(self):
            super().__init__()
            self.title("Step Attenuator · IV3HGA")
            self.configure(bg=BG)
            self.minsize(760, 560)
            self.link, self.cur, self.known, self.sel, self.busy = None, ATT_MAX, False, ATT_MAX, False
            self.jobs, self.out, self.log = queue.Queue(), queue.Queue(), []
            self.stop_sweep = threading.Event()
            self.sweeping = False
            self.style()
            self.build()
            threading.Thread(target=self.worker, daemon=True).start()
            self.after(40, self.pump)
            self.after(1000, self.poll)
            self.protocol("WM_DELETE_WINDOW", self.quit_app)
            self.refresh()
            if demo:
                self.where.set("simulazione")
                self.connect()

        def style(self):
            s = ttk.Style(self)
            s.theme_use("clam")
            f = ("DejaVu Sans", 10)
            s.configure(".", background=BG, foreground=INK, fieldbackground=PANEL, bordercolor=LINE, lightcolor=LINE, darkcolor=LINE, troughcolor=PANEL, font=f, insertcolor=INK)
            s.configure("TButton", background=PANEL, padding=(10, 7), borderwidth=1, focuscolor=ACC)
            s.map("TButton", background=[("disabled", BG), ("active", LINE)], foreground=[("disabled", "#5b6c79")])
            s.configure("Go.TButton", background=ACC, foreground="#06202c", font=("DejaVu Sans", 11, "bold"), padding=(14, 10))
            s.map("Go.TButton", background=[("disabled", PANEL), ("active", "#5fcdf6")], foreground=[("disabled", "#5b6c79")])
            s.configure("Mute.TLabel", foreground=MUTE)
            s.configure("Warn.TLabel", foreground=WARN)
            s.configure("TNotebook", background=BG, borderwidth=0)
            s.configure("TNotebook.Tab", background=BG, foreground=MUTE, padding=(14, 7))
            s.map("TNotebook.Tab", background=[("selected", PANEL)], foreground=[("selected", INK)])
            s.configure("P.TFrame", background=PANEL)
            s.configure("P.TCheckbutton", indicatorbackground=BG, indicatorforeground=ACC)
            s.map("P.TCheckbutton", indicatorbackground=[("selected", BG)], indicatorforeground=[("selected", ACC)])
            for w in ("TLabel", "TCheckbutton"):
                s.configure("P." + w, background=PANEL)
            s.map("P.TCheckbutton", background=[("active", PANEL)])
            s.configure("PM.TLabel", background=PANEL, foreground=MUTE)
            s.configure("TCombobox", arrowcolor=INK, background=PANEL)
            s.map("TCombobox", fieldbackground=[("readonly", PANEL)], foreground=[("readonly", INK)])
            s.configure("Horizontal.TScale", background=ACC)
            self.option_add("*TCombobox*Listbox.background", PANEL)
            self.option_add("*TCombobox*Listbox.foreground", INK)

        def build(self):
            top = ttk.Frame(self, padding=(16, 14, 16, 6))
            top.pack(fill="x")
            ttk.Label(top, text="Porta USB o indirizzo").pack(side="left")
            self.where = tk.StringVar()
            self.combo = ttk.Combobox(top, textvariable=self.where, width=26, postcommand=self.ports)
            self.combo.pack(side="left", padx=10)
            self.b_conn = ttk.Button(top, text="Collega", command=self.connect)
            self.b_conn.pack(side="left")
            self.info = ttk.Label(top, text="", style="Mute.TLabel")
            self.info.pack(side="right")
            self.ports()
            if self.combo["values"]:
                self.where.set(self.combo["values"][0])

            mid = ttk.Frame(self, padding=(16, 0))
            mid.pack(fill="x")
            self.big = ttk.Label(mid, text="---", font=("DejaVu Sans Mono", 68, "bold"), anchor="center")
            self.big.pack(fill="x")
            self.pend = ttk.Label(mid, text="", foreground=ACC, font=("DejaVu Sans", 12, "bold"), anchor="center")
            self.pend.pack(fill="x", pady=(0, 8))
            self.cv = tk.Canvas(mid, height=40, bg=BG, highlightthickness=0)
            self.cv.pack(fill="x", pady=(0, 6))
            self.cv.bind("<Configure>", lambda e: self.sections())
            self.scale = ttk.Scale(mid, from_=0, to=ATT_MAX, command=lambda v: self.pick(round(float(v))))
            self.scale.pack(fill="x", pady=4)
            row = ttk.Frame(mid)
            row.pack(fill="x", pady=4)
            self.ctl = []
            for t, d in (("-10", -10), ("-1", -1), ("+1", 1), ("+10", 10)):
                b = ttk.Button(row, text=t, width=5, command=lambda d=d: self.pick(self.sel + d))
                b.pack(side="left", padx=(0, 6))
                self.ctl.append(b)
            self.go = ttk.Button(row, text="Conferma", style="Go.TButton", command=self.confirm)
            self.go.pack(side="right")
            self.err = ttk.Label(self, text="", style="Warn.TLabel", padding=(16, 2))
            self.err.pack(fill="x")

            nb = ttk.Notebook(self)
            nb.pack(fill="both", expand=True, padx=16, pady=(4, 16))
            a = ttk.Frame(nb, style="P.TFrame", padding=14)
            nb.add(a, text="Sequenza")
            line = ttk.Frame(a, style="P.TFrame")
            line.pack(fill="x")
            self.sv = {}
            for k, t, v in (("start", "Da (dB)", "100"), ("stop", "A (dB)", "20"), ("step", "Passo", "10"), ("dwell", "Sosta (s)", "2")):
                ttk.Label(line, text=t, style="PM.TLabel").pack(side="left", padx=(0, 6))
                self.sv[k] = tk.StringVar(value=v)
                ttk.Entry(line, textvariable=self.sv[k], width=6).pack(side="left", padx=(0, 14))
            self.b_sw = ttk.Button(line, text="Avvia", command=self.sweep)
            self.b_sw.pack(side="left")
            ttk.Button(line, text="Salva CSV", command=self.save).pack(side="right")
            self.tree = ttk.Treeview(a, columns=("t", "db", "n"), show="headings", height=5)
            st = ttk.Style(self)
            st.configure("Treeview", background=BG, fieldbackground=BG, foreground=INK, borderwidth=0, rowheight=22)
            st.configure("Treeview.Heading", background=PANEL, foreground=MUTE, borderwidth=0, font=("DejaVu Sans", 10))
            st.map("Treeview.Heading", background=[("active", PANEL)])
            for c, t, w in (("t", "Ora", 200), ("db", "Attenuazione (dB)", 150), ("n", "Origine", 200)):
                self.tree.heading(c, text=t, anchor="w")
                self.tree.column(c, width=w, anchor="w")
            self.tree.pack(fill="both", expand=True, pady=(12, 0))

            c = ttk.Frame(nb, style="P.TFrame", padding=14)
            nb.add(c, text="Impostazioni")
            l1 = ttk.Frame(c, style="P.TFrame")
            l1.pack(fill="x")
            ttk.Label(l1, text="Durata impulso (ms, 20-100)", style="P.TLabel").pack(side="left")
            self.pulse = tk.StringVar(value="40")
            ttk.Entry(l1, textvariable=self.pulse, width=6).pack(side="left", padx=10)
            l2 = ttk.Frame(c, style="P.TFrame")
            l2.pack(fill="x", pady=12)
            ttk.Label(l2, text="Polarità invertita", style="P.TLabel").pack(side="left", padx=(0, 10))
            self.inv = []
            for n, _ in SECTIONS:
                v = tk.BooleanVar()
                ttk.Checkbutton(l2, text=n, variable=v, style="P.TCheckbutton").pack(side="left", padx=4)
                self.inv.append(v)
            self.b_cfg = ttk.Button(c, text="Salva sulla scheda", command=self.save_cfg)
            self.b_cfg.pack(anchor="w")
            l3 = ttk.Frame(c, style="P.TFrame")
            l3.pack(fill="x", pady=(18, 0))
            ttk.Label(l3, text="Prova una sezione", style="P.TLabel").pack(side="left", padx=(0, 10))
            self.b_test = []
            for i, (n, _) in enumerate(SECTIONS):
                b = ttk.Button(l3, text=n, width=4, command=lambda i=i: self.test(i))
                b.pack(side="left", padx=2)
                self.b_test.append(b)
            ttk.Label(c, text="La prova cambia l'attenuazione per circa 0,6 s: togli il segnale RF prima di usarla.", style="PM.TLabel").pack(anchor="w", pady=(8, 0))
            for w in (self, self.scale):
                w.bind("<Return>", lambda e: self.confirm())
            ttk.Label(self, text="Creato da Elia Parussini, IV3HGA · versione " + VERSION, style="Mute.TLabel", padding=(16, 0, 16, 10)).pack(side="bottom", anchor="w", before=nb)

        # ---- lavoro in un thread solo: uno alla volta sulla porta
        def worker(self):
            while True:
                fn, done = self.jobs.get()
                try:
                    r, e = fn(), None
                except AttError as x:
                    r, e = None, str(x)
                except Exception as x:                       # un errore imprevisto si vede, non blocca il programma
                    r, e = None, f"{type(x).__name__}: {x}"
                self.out.put((done, r, e))

        def pump(self):
            try:
                while True:
                    done, r, e = self.out.get_nowait()
                    done(r, e)
            except queue.Empty:
                pass
            self.after(40, self.pump)

        def do(self, fn, done=None):
            self.jobs.put((fn, done or self.shown))

        def poll(self):
            if self.link and not self.sweeping and self.jobs.empty():
                self.do(self.link.state)
            self.after(1500, self.poll)

        def shown(self, s, e):
            if e:
                self.err["text"] = e[0].upper() + e[1:]
                return
            if self.link is None or not s:
                return
            pending = self.sel != self.cur
            self.cur, self.known = s["att"], s["known"]
            if not pending or not self.known:
                self.sel = self.cur
            self.info["text"] = f"{self.link.name} · {s['mode']} · {s['vin']:.1f} V"
            self.err["text"] = "" if s["vok"] else "Alimentazione 24 V assente o fuori limite"
            self.refresh()

        # ---- comandi
        def ports(self):
            self.combo["values"] = list_ports() + ["stepatt.local", "192.168.4.1", "simulazione"]

        def connect(self):
            if self.link:
                self.stop_sweep.set()
                l, self.link, self.known = self.link, None, False
                self.do(l.close, lambda r, e: None)
                self.b_conn["text"], self.info["text"], self.err["text"] = "Collega", "", ""
                self.refresh()
                return
            w = self.where.get().strip()
            if not w:
                self.err["text"] = "Scegli una porta USB oppure scrivi l'indirizzo della scheda"
                return
            self.err["text"] = f"Mi collego a {w}..."
            self.b_conn.state(["disabled"])

            def job():
                l = DemoLink() if w == "simulazione" else SerialLink(w) if w.startswith("/dev/") or w.upper().startswith("COM") else HttpLink(w)
                return l, l.state()

            def done(r, e):
                self.b_conn.state(["!disabled"])
                if e:
                    self.err["text"] = e[0].upper() + e[1:]
                    return
                self.link, s = r
                self.b_conn["text"] = "Scollega"
                self.sel = self.cur = s["att"]
                self.pulse.set(str(s["pulse"]))
                for i, v in enumerate(self.inv):
                    v.set(bool(s["inv"] >> i & 1))
                self.shown(s, None)
            self.do(job, done)

        def pick(self, v):
            self.sel = max(0, min(ATT_MAX, int(v)))
            self.refresh()

        def confirm(self):
            if not self.link or self.sweeping or (self.known and self.sel == self.cur):
                return
            v, ok = self.sel, False
            if v == 0:
                if not messagebox.askokcancel("0 dB", "Portare l'attenuatore a 0 dB?\nIl segnale passa senza attenuazione.", icon="warning", default="cancel"):
                    self.pick(self.cur)
                    return
                ok = True
            l = self.link

            def job():
                l.set(v, ok)
                return l.state()

            def done(s, e):
                if not e:
                    self.sel = self.cur = s["att"]
                    self.add(v, "manuale")
                self.shown(s, e)
            self.do(job, done)

        def add(self, db, src):
            r = (datetime.now().isoformat(sep=" ", timespec="milliseconds"), db, src)
            self.log.append(r)
            self.tree.insert("", "end", values=r)
            self.tree.yview_moveto(1)

        def sweep(self):
            if self.sweeping:
                self.stop_sweep.set()
                return
            if not self.link:
                self.err["text"] = "Prima collega la scheda"
                return
            try:
                vals = sweep_values(int(self.sv["start"].get()), int(self.sv["stop"].get()), int(self.sv["step"].get()))
                dwell = float(self.sv["dwell"].get().replace(",", "."))
                if not 0.1 <= dwell <= 3600:
                    raise AttError("la sosta va da 0,1 a 3600 secondi")
            except (ValueError, AttError) as e:
                self.err["text"] = str(e)[0].upper() + str(e)[1:] if isinstance(e, AttError) else "Controlla i numeri della sequenza"
                return
            if 0 in vals and not messagebox.askokcancel("0 dB", "La sequenza passa per 0 dB, senza attenuazione.\nContinuare?", icon="warning", default="cancel"):
                return
            self.sweeping, l = True, self.link
            self.stop_sweep.clear()
            self.b_sw["text"] = "Ferma"
            self.refresh()

            def job():
                for v in vals:
                    if self.stop_sweep.is_set():
                        break
                    l.set(v, v == 0)
                    self.out.put((lambda s, e, v=v: (setattr(self, "sel", v), setattr(self, "cur", v), self.add(v, "sequenza"), self.refresh()), None, None))
                    self.stop_sweep.wait(dwell)
                return l.state()

            def done(s, e):
                self.sweeping = False
                self.b_sw["text"] = "Avvia"
                self.shown(s, e)
                self.refresh()
            self.do(job, done)

        def save(self):
            if not self.log:
                self.err["text"] = "Non c'è ancora niente da salvare"
                return
            f = filedialog.asksaveasfilename(defaultextension=".csv", initialfile="attenuatore.csv", filetypes=[("CSV", "*.csv")])
            if f:
                try:
                    write_csv(f, self.log)
                except OSError as e:
                    self.err["text"] = f"Salvataggio non riuscito: {e}"

        def save_cfg(self):
            if not self.link:
                return
            try:
                p = int(self.pulse.get())
                assert 20 <= p <= 100
            except (ValueError, AssertionError):
                self.err["text"] = "La durata dell'impulso va da 20 a 100 ms"
                return
            m, l = sum(1 << i for i, v in enumerate(self.inv) if v.get()), self.link

            def job():
                l.config(p, m)
                return l.state()
            self.do(job)

        def test(self, i):
            if not self.link:
                return
            if messagebox.askokcancel("Prova sezione", f"La sezione {SECTIONS[i][0]} dB cambia stato per circa 0,6 s.\nHai tolto il segnale RF?", default="cancel"):
                l = self.link

                def job():
                    l.test(i + 1)
                    return l.state()
                self.do(job)

        # ---- disegno
        def sections(self):
            c = self.cv
            c.delete("all")
            w = (c.winfo_width() - 7 * 6) / 8
            m = db_to_mask(self.cur) if self.known else 0
            for i, (n, _) in enumerate(SECTIONS):
                x, on = i * (w + 6), m >> i & 1
                c.create_rectangle(x + 1, 2, x + w - 1, 36, fill=ACC if on else BG, outline=ACC if on else LINE)
                c.create_text(x + w / 2, 19, text=n, fill="#06202c" if on else MUTE, font=("DejaVu Sans Mono", 11, "bold"))

        def refresh(self):
            on = bool(self.link) and not self.sweeping
            self.big["text"] = f"{self.cur} dB" if self.known else "---"
            p = on and (self.sel != self.cur or not self.known)
            self.pend["text"] = f"Nuovo valore: {self.sel} dB" if p else " "
            if round(float(self.scale.get())) != self.sel:
                self.scale.set(self.sel)
            for w in self.ctl + [self.scale, self.b_cfg]:
                w.state(["!disabled" if on else "disabled"])
            for w in self.b_test:
                w.state(["!disabled" if on and self.link.local else "disabled"])
            self.go.state(["!disabled" if p else "disabled"])
            self.sections()

        def quit_app(self):
            self.stop_sweep.set()
            self.destroy()

    app = App()
    return app


def write_csv(path, rows):
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, delimiter=";")
        w.writerow(["ora", "attenuazione_dB", "origine"])
        w.writerows(rows)


def main():
    p = argparse.ArgumentParser(description="Comanda il Programmable Step Attenuator V2.1. Senza opzioni apre l'interfaccia. Creato da Elia Parussini (IV3HGA).")
    g = p.add_mutually_exclusive_group()
    g.add_argument("--port", help="porta USB, per esempio /dev/ttyUSB0 o COM5")
    g.add_argument("--host", help="indirizzo WiFi, per esempio stepatt.local")
    g.add_argument("--demo", action="store_true", help="senza scheda")
    p.add_argument("--set", type=int, metavar="dB", help="imposta e stampa l'attenuazione")
    p.add_argument("--get", action="store_true", help="stampa l'attenuazione")
    p.add_argument("--sweep", metavar="DA:A:PASSO", help="sequenza, per esempio 100:20:10")
    p.add_argument("--dwell", type=float, default=1.0, metavar="s", help="sosta su ogni valore della sequenza (1 s)")
    p.add_argument("--csv", help="salva la sequenza in un file CSV")
    p.add_argument("--conferma-zero", action="store_true", help="permette di arrivare a 0 dB")
    a = p.parse_args()
    if a.set is None and not a.get and not a.sweep:
        if a.port or a.host:
            p.error("con --port o --host serve anche --set, --get o --sweep")
        try:
            run_gui(a.demo).mainloop()
        except ImportError:
            sys.exit("Manca tkinter: su Debian, Ubuntu e Mint installalo con  sudo apt install python3-tk")
        return
    try:
        l = DemoLink() if a.demo else SerialLink(a.port) if a.port else HttpLink(a.host) if a.host else p.error("indica --port, --host o --demo")
        try:
            if a.set is not None:
                l.set(a.set, a.conferma_zero)
            if a.sweep:
                try:
                    vals = sweep_values(*map(int, a.sweep.split(":")))
                except (TypeError, ValueError):
                    raise AttError("scrivi la sequenza come DA:A:PASSO, per esempio 100:20:10")
                if 0 in vals and not a.conferma_zero:
                    raise AttError("la sequenza passa per 0 dB: aggiungi --conferma-zero")
                rows = []
                for v in vals:
                    l.set(v, v == 0)
                    rows.append((datetime.now().isoformat(sep=" ", timespec="milliseconds"), v, "sequenza"))
                    print(rows[-1][0], v, flush=True)
                    time.sleep(a.dwell)
                if a.csv:
                    write_csv(a.csv, rows)
            else:
                print(l.state()["att"])
        finally:
            l.close()
    except AttError as e:
        sys.exit(f"Errore: {e}")
    except KeyboardInterrupt:
        sys.exit("Interrotto")


if __name__ == "__main__":
    main()
