#!/usr/bin/env python3
"""Estrae il testo delle slide PDF di ogni modulo e lo salva come HTML in tools/slides/.

build_site.py inserisce questi file nelle pagine dei moduli («Le slide in testo»), così il
contenuto delle presentazioni è leggibile anche dai motori di ricerca e da chi non apre il PDF.
I file generati si possono ritoccare a mano: lo script li riscrive solo con --force.
Uso: python3 tools/slides_text.py [--force] [dir-modulo ...]   (serve: pip install pymupdf)
"""
import os, re, sys, html
import pymupdf

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "tools", "slides")

def spans_html(spans, base):
    out = []
    for s in spans:
        t = html.escape(s["text"], quote=False)
        if not t: continue
        if s["flags"] & 1: t = f"<sup>{t}</sup>"
        elif s["size"] < base - 1.5 and t.strip(): t = f"<sub>{t}</sub>"
        if s["flags"] & 16 and not (s["flags"] & 1) and t.strip(): t = f"<b>{t}</b>"
        out.append(t)
    return re.sub(r"</b>(\s*)<b>", r"\1", "".join(out))

def page_lines(pg):
    D = pg.get_text("dict"); H = pg.rect.height
    out = []
    for b in D["blocks"]:
        if b["type"] != 0: continue
        for l in b["lines"]:
            sp = [x for x in l["spans"] if x["text"].strip()]
            if not sp: continue
            base = max(set(round(x["size"]) for x in sp), key=lambda v: sum(len(x["text"]) for x in sp if round(x["size"]) == v))
            x0, y0, x1, y1 = l["bbox"]
            if y0 > H - 40 and base <= 10.5: continue  # piè di pagina
            plain = re.sub(r"\s+", " ", "".join(x["text"] for x in l["spans"])).strip()
            out.append(dict(x=x0, x1=x1, y=y0, y1=y1, c=(y0 + y1) / 2, size=base,
                            bold=all(x["flags"] & 16 for x in sp if round(x["size"]) == base),
                            h=re.sub(r"\s+", " ", spans_html(l["spans"], base)).strip(), t=plain))
    return out

def inside(it, r, pad=2):
    return it["x"] >= r[0] - pad and it["x1"] <= r[2] + pad and it["y"] >= r[1] - pad and it["y1"] <= r[3] + pad

def ruled_tables(pg, L):
    """Tabelle disegnate con linee orizzontali tra le righe: restituisce [(x, y, html)] e le righe usate."""
    W = pg.rect.width
    seg = [d["rect"] for d in pg.get_drawings() if d["rect"].height <= 2.5 and d["rect"].width > 25]
    ys = {}
    for r in seg:
        k = next((y for y in ys if abs(y - r.y0) < 1.6), r.y0); ys.setdefault(k, []).append((r.x0, r.x1))
    lines = sorted((y, sorted(v)) for y, v in ys.items())
    groups = []
    for y, v in lines:
        x0, x1 = v[0][0], v[-1][1]
        g = next((g for g in groups if abs(g["x0"] - x0) < 4 and abs(g["x1"] - x1) < 4 and y - g["ys"][-1] < 80), None)
        if g: g["ys"].append(y); g["cols"] = max(g["cols"], v, key=len)
        else: groups.append(dict(x0=x0, x1=x1, ys=[y], cols=v))
    out, used = [], set()
    for g in groups:
        if len(g["ys"]) < 2: continue
        bounds = [c[0] for c in g["cols"]] + [g["x1"]]
        gap = (g["ys"][-1] - g["ys"][0]) / (len(g["ys"]) - 1)
        bands = [(g["ys"][0] - gap * 1.15, g["ys"][0])] + list(zip(g["ys"], g["ys"][1:])) + [(g["ys"][-1], g["ys"][-1] + gap * 0.9)]
        rows = []
        for a, b in bands:
            cells = [[] for _ in range(len(bounds) - 1)]
            for it in L:
                if id(it) in used or not (a - 1 <= it["c"] <= b + 1) or it["x"] < g["x0"] - 6 or it["x1"] > g["x1"] + 6: continue
                k = max(0, min(len(cells) - 1, next((j for j in range(len(cells)) if it["x"] < bounds[j + 1] - 2), len(cells) - 1)))
                cells[k].append(it)
            if sum(1 for c in cells if c) >= (2 if (a, b) == bands[-1] and len(cells) > 1 else 1):
                rows.append(cells); used.update(id(i) for c in cells for i in c)
        if len(rows) < 2: continue
        body = "".join("<tr>" + "".join("<td>" + " ".join(i["h"] for i in sorted(c, key=lambda i: (i["y"], i["x"]))) + "</td>" for c in r) + "</tr>" for r in rows)
        out.append((g["x0"], g["ys"][0] - gap, f'<table class="sl-tab">{body}</table>'))
    return out, used

def short(it): return len(it["t"].split()) <= 5 and len(it["t"]) <= 32

def slide_html(pg, n):
    L = page_lines(pg)
    if not L: return ""
    W = pg.rect.width
    tl = max(L, key=lambda i: (i["size"], -i["y"]))
    title = ""
    if tl["size"] >= 20:
        tls = [i for i in L if i["size"] == tl["size"] and abs(i["y"] - tl["y"]) < 3 * tl["size"]]
        title = " ".join(i["h"] for i in tls); L = [i for i in L if i not in tls]
    L = [i for i in L if not re.fullmatch(r"\d+\s*/\s*\d+", i["t"])]
    # etichette degli schemi a blocchi: testo dentro riquadri piccoli (se ce ne sono almeno tre)
    boxes = [d["rect"] for d in pg.get_drawings() if d.get("fill") is not None and 20 < d["rect"].width < 210 and 20 < d["rect"].height < 95]
    if len(boxes) >= 3: L = [i for i in L if not any(inside(i, b) for b in boxes)]
    rt, rused = ruled_tables(pg, L)
    L = [i for i in L if id(i) not in rused]
    # righe di tabella: due o più celle brevi alla stessa altezza
    col = lambda x: 0 if x < W * 0.43 else 1
    isHead = lambda i: i["bold"] and i["size"] >= 14.5 and len(i["t"]) < 70 and len(i["t"].split()) > 1
    cand = sorted([i for i in L if short(i) and not (i["bold"] and i["size"] >= 15.5)], key=lambda i: (i["c"], i["x"]))
    rows = []
    for it in cand:
        if rows and abs(rows[-1][0]["c"] - it["c"]) < 3.5: rows[-1].append(it)
        else: rows.append([it])
    trows = [r for r in rows if len(r) >= 2]
    tables, used, grp = [], set(), []
    def flush():
        if len(grp) >= 3:
            tables.append(list(grp)); used.update(id(i) for r in grp for i in r)
    for r in trows:
        x0 = min(i["x"] for i in r)
        if grp and (r[0]["c"] - grp[-1][0]["c"] > 3.2 * r[0]["size"] or abs(x0 - min(i["x"] for i in grp[0])) > W * 0.2):
            flush(); grp = []
        grp.append(r)
    flush()
    rest = [i for i in L if id(i) not in used]
    cards = sorted({(round(r.x0), round(r.y0), round(r.x1), round(r.y1)) for r in (d["rect"] for d in pg.get_drawings() if d.get("fill") is not None)
                    if ((200 <= r.width and r.height >= 40) or (r.width >= 110 and r.height >= 100)) and r.width <= 0.9 * W and r.height <= 0.8 * pg.rect.height}, key=lambda r: (r[1], r[0]))
    rowcards = {r for r in cards if sum(1 for q in cards if abs(q[1] - r[1]) < 4) >= 3}
    def where(x, y, x1=None, y1=None):
        """(chiave d'ordine, contenitore): i riquadri affiancati si leggono uno alla volta."""
        x1 = x if x1 is None else x1; y1 = y if y1 is None else y1
        for k, r in enumerate(cards):
            if x >= r[0] - 3 and x1 <= r[2] + 3 and y >= r[1] - 3 and y1 <= r[3] + 3: return (0 if r in rowcards else col(r[0]), r[1], r[0], y), ("card", k)
        return (col(x), y, 0, y), ("col", col(x))
    blocks = [(where(x, y)[0], h) for x, y, h in rt]
    for t in tables:
        body = "".join("<tr>" + "".join(f"<td>{i['h']}</td>" for i in sorted(r, key=lambda i: i["x"])) + "</tr>" for r in t)
        blocks.append((where(min(i["x"] for i in t[0]), t[0][0]["y"])[0], f'<table class="sl-tab">{body}</table>'))
    # paragrafi: righe consecutive della stessa colonna, stessa dimensione, stesso rientro
    for i in rest: i["k"], i["box"] = where(i["x"], i["y"], i["x1"], i["y1"])
    rest.sort(key=lambda i: (i["k"], i["x"]))
    para = None
    def close():
        if not para: return
        h = re.sub(r"</b> <b>", " ", " ".join(x["h"] for x in para["l"])); t = " ".join(x["t"] for x in para["l"])
        if para["head"]: blocks.append((para["k"], f"<h4>{re.sub(r'</?b>', '', h)}</h4>"))
        elif re.search(r"[=≈]", t) and len(t) < 90 and para["size"] >= 14.5: blocks.append((para["k"], f'<p class="sl-eq">{h}</p>'))
        elif len(para["l"]) == 1 and para["col"][0] == "col" and len(t.split()) <= 3 and not re.search(r"[.=:]$|=", t): pass  # etichetta di uno schema
        else: blocks.append((para["k"], f"<p>{h}</p>"))
    for it in rest:
        head = it["bold"] and it["size"] >= 14.5 and len(it["t"]) < 70
        c = it["box"]
        same = (para is not None and para["col"] == c and not head and not para["head"] and abs(it["size"] - para["size"]) < 1.5
                and it["y"] - para["l"][-1]["y1"] < 0.8 * it["size"] and abs(it["x"] - para["l"][0]["x"]) < 24
                and not re.match(r"^(\d+\.|•|–|-)\s", it["t"])
                and not (re.search(r"[.!?:)]$", para["l"][-1]["t"]) and re.match(r"[A-ZÀ-Ý0-9«\"]", it["t"])))
        if same: para["l"].append(it)
        else:
            close(); para = dict(col=c, k=it["k"], size=it["size"], head=head, l=[it])
    close()
    blocks.sort(key=lambda b: b[0])
    body = "".join(b[1] for b in blocks)
    body = re.sub(r"<h4>(\d+)</h4><h4>", r"<h4>\1 · ", body)
    if not title and not body: return ""
    return f'<div class="sl"><h3><span>Slide {n}</span> {re.sub(r"</?b>", "", title)}</h3>{body}</div>\n'

def module_text(pdf):
    d = pymupdf.open(pdf)
    return "".join(slide_html(d[i], i + 1) for i in range(1, len(d)))  # la 1 è la copertina

def mods():
    src = open(os.path.join(ROOT, "tools", "build_site.py")).read()
    ns = {"__file__": os.path.join(ROOT, "tools", "build_site.py")}
    exec(src[:src.index("\nSECTIONS")], ns)
    for c in ns["CHAPTERS"]:
        for m in c["mods"]: yield m

if __name__ == "__main__":
    force = "--force" in sys.argv; only = [a for a in sys.argv[1:] if not a.startswith("--")]
    os.makedirs(OUT, exist_ok=True)
    for m in mods():
        if only and m["dir"] not in only: continue
        f = os.path.join(OUT, m["dir"].replace("/", "__") + ".html")
        if os.path.exists(f) and not force: continue
        open(f, "w").write(module_text(os.path.join(ROOT, m["dir"], m["pdf"])))
        print("scritto", os.path.relpath(f, ROOT))
