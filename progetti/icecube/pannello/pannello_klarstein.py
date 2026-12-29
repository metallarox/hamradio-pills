"""Pannello frontale Klarstein - modello parametrico (CadQuery).
Creato per Elia Parussini. Quote in mm ricavate da fotogrammetria su foglio a quadretti.

Uso:  pip install cadquery
      python pannello_klarstein.py                          -> replica originale
      python pannello_klarstein.py --finestra 70x28         -> nuova finestra
      python pannello_klarstein.py --finestra 70x28 --centro 0,22 --nome nuovo

      python pannello_klarstein.py --oled                   -> OLED 2.42", encoder, 3 pulsanti
      python pannello_klarstein.py --oled13                 -> OLED 1.3" con staffa, encoder, 3 pulsanti

Assi: X destra (visto dal fronte), Y verso l'alto, Z verso il retro.
Z=0 e' il punto piu' sporgente della faccia lucida; origine XY sul marchio."""
import argparse, math
import cadquery as cq

P = dict(
    # --- schermo -------------------------------------------------------
    fin_w=63.5, fin_h=26.4, fin_r=1.5,      # apertura passante
    fin_x=0.0, fin_y=23.0,                  # centro apertura
    svaso_x=6.7, svaso_su=3.3, svaso_giu=5.0,  # svaso frontale, oltre l'apertura
    svaso_z=3.7,                            # profondita' a cui finisce lo svaso
    cornice_z=5.5, cornice_bordo=2.0,       # battuta posteriore del display
    perni=True, perno_dx=3.0, perno_y=23.7, perno_d=2.0, perno_z=9.0,
    # --- contorno ------------------------------------------------------
    largh_alto=113.0, largh_basso=86.4,     # basso = prolungando i lati
    y_alto=44.2, y_basso=-39.2, r_basso=20.0, r_alto=2.5,
    spess=2.5, bombatura=450.0,
    raggio_fronte=0.8, raggio_alto=2.0,     # spigoli della faccia lucida (alto = raccordo faccia/aletta)
    raggio_int=1.5,                         # raccordo interno faccia/aletta
    bordo=6.3, bordo_scalino=0.5,           # fascia perimetrale piu' sottile
    # --- aletta superiore ad arco --------------------------------------
    al_z=19.6, al_sporge=8.6, al_spess=2.0, al_z_lati=4.5,
    al_ext=0.0,                             # allungamento verso la macchina, per chiudere la fessura
    # --- pulsanti ------------------------------------------------------
    puls=[(33.8, -3.4), (-33.8, -3.4), (27.9, -22.3), (-27.9, -22.3)],
    puls_d=10.8, puls_de=12.6,
    asola=(0.0, -24.4), asola_w=20.2, asola_h=11.0, puls_bordo=0.9,
    puls_z=5.0,
    # --- colonnine: (x, y, quota di testa) -----------------------------
    col=[(39.7, 38.3, 12.4), (-39.7, 38.3, 12.4), (24.9, -12.1, 12.4), (-24.9, -12.1, 12.4),
         (49.9, 28.9, 10.5), (-49.9, 28.9, 10.5), (0, -35.1, 10.5)],
    col_d=5.2, col_foro=2.2, col_fondo=2.5,
)

def esporta_stl(c, nome):
    """mesh fine (le curve ampie vengono male con tolleranza angolare larga), poi alleggerita entro 0.002 mm"""
    cq.exporters.export(c, nome, tolerance=.005, angularTolerance=.02)
    try:
        import manifold3d as mf, numpy as np, trimesh
        t = trimesh.load(nome); m = mf.Manifold(mf.Mesh(np.asarray(t.vertices, np.float32), np.asarray(t.faces, np.uint32))).simplify(.002).to_mesh()
        trimesh.Trimesh(m.vert_properties[:, :3], m.tri_verts, process=False).export(nome)
    except ImportError: print("nota: senza manifold3d e trimesh lo STL resta pesante")

def rrect(w, h, r, x, y, z):
    return cq.Workplane("XY", origin=(x, y, z)).sketch().rect(w, h).vertices().fillet(r).finalize()

def svaso(w0, h, su, giu, r0, z0, w1, h1, r1, z1, x, y):
    """tronco di piramide: base (z0) piu' alta di su/giu rispetto ad h, sommita' w1 x h1 a z1"""
    dy = (su - giu)/2; hh = h + su + giu
    # facce piane esatte: poliedro a 4 lati + raccordo degli spigoli
    A = [cq.Vector(x + i*w0/2, y + dy + j*hh/2, z0) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    B = [cq.Vector(x + i*w1/2, y + j*h1/2, z1) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    F = lambda *v: cq.Face.makeFromWires(cq.Wire.makePolygon([*v, v[0]]))
    facce = [F(*A), F(*B)] + [F(A[i], A[(i + 1) % 4], B[(i + 1) % 4], B[i]) for i in range(4)]
    sol = cq.Solid.makeSolid(cq.Shell.makeShell(facce))
    sol = cq.Workplane(obj=sol.fix())
    return sol.edges("not #Z").fillet(r1)

def contorno(p, d=0.0, zmax=40):
    """prisma del contorno, rientrato di d (bordo alto escluso dal rientro)"""
    a, b, yt, yb = p["largh_alto"]/2, p["largh_basso"]/2, p["y_alto"], p["y_basso"]
    m = (a - b)/(yt - yb); k = math.hypot(1, m)*d
    top = yt + (5 if d else 0); y0 = yb + d
    xa = b + m*(top - yb) - k; xb = b + m*(y0 - yb) - k
    w = cq.Workplane("XY").polyline([(-xa, top), (xa, top), (xb, y0), (-xb, y0)]).close().extrude(zmax)
    w = w.edges("|Z and <Y").fillet(p["r_basso"] - d)
    return w

def dietro(p, off):
    """semispazio dietro la superficie bombata traslata di off"""
    R = p["bombatura"]
    return (cq.Workplane("XZ", origin=(0, 100, 0)).moveTo(-90, off + R - math.sqrt(R*R - 8100))
            .threePointArc((0, off), (90, off + R - math.sqrt(R*R - 8100)))
            .lineTo(90, 60).lineTo(-90, 60).close().extrude(200))

def controlla(p):
    w, h, x, y = p["fin_w"], p["fin_h"], p["fin_x"], p["fin_y"]
    err, avv = [], []
    L, B = w/2 + p["cornice_bordo"] + abs(x), y - h/2 - p["cornice_bordo"]
    T = y + h/2 + p["cornice_bordo"]
    r = p["col_d"]/2
    def urta(cx, cy, rr, bx, by):
        dx = max(abs(cx - x) - bx, 0); dy = max(abs(cy - y) - by, 0)
        return math.hypot(dx, dy) < rr
    for n, (cx, cy, _) in enumerate(p["col"]):
        if urta(cx, cy, r, w/2, h/2): err.append(f"l'apertura taglia la colonnina {n+1} a ({cx}, {cy})")
        elif urta(cx, cy, r, w/2 + p["cornice_bordo"], h/2 + p["cornice_bordo"]): avv.append(f"cornice a contatto con la colonnina {n+1} a ({cx}, {cy})")
    for cx, cy in p["puls"]:
        if urta(cx, cy, p["puls_de"]/2, w/2 + p["cornice_bordo"], h/2 + p["cornice_bordo"]): err.append(f"la cornice tocca il pulsante a ({cx}, {cy})")
        elif urta(cx, cy, p["puls_d"]/2, w/2 + p["svaso_x"], h/2 + max(p["svaso_su"], p["svaso_giu"])): avv.append(f"lo svaso frontale raggiunge il pulsante a ({cx}, {cy}): riduci lo svaso con --svaso")
    if T > p["y_alto"] - 2.5: err.append("la cornice arriva all'aletta superiore")
    m = (p["largh_alto"] - p["largh_basso"])/2/(p["y_alto"] - p["y_basso"])
    if L > p["largh_basso"]/2 + m*(B - p["y_basso"]) - 2: err.append("la cornice esce dai lati")
    return err, avv

def costruisci(p):
    fuori = dietro(p, 0); a, yb = p["largh_alto"]/2, p["y_basso"]; b = p["largh_basso"]/2
    yt, zt, s, t = p["y_alto"], p["al_z"], p["al_sporge"], p["al_spess"]; R = p["bombatura"]; ext = p["al_ext"]
    # Faccia, raccordo e aletta sono UN SOLO profilo, ruotato attorno all'asse della bombatura:
    # la superficie esterna e' continua, senza spigoli ne' gradini.
    ang = math.degrees(math.asin(75/R)); n = math.hypot(s, zt); u = (s/n, zt/n); zf = 40.0
    def solido(yc, z0, r):                     # riempie tutto cio' che sta dietro faccia (z0) e aletta (per yc, 0)
        cy = yc + s*z0/zt; q = r/math.tan(math.acos(-u[0])/2)
        p1, p2 = (cy - q, z0), (cy + q*u[0], z0 + q*u[1]); c = (cy - q, z0 + r); d = math.hypot(cy - c[0], z0 - c[1])
        mid = (c[0] + r*(cy - c[0])/d, c[1] + r*(z0 - c[1])/d)
        return (cq.Workplane("YZ").moveTo(-60, z0).lineTo(*p1).threePointArc(mid, p2).lineTo(yc + s*zf/zt, zf).lineTo(-60, zf).close()
                .revolve(2*ang, (0, R), (1, R)).rotate((0, 0, R), (0, 1, R), -ang))
    # contorno in pianta: fianchi (prolungati oltre l'aletta) e angoli bassi
    m = (a - b)/(yt - yb); yp = yt + 16
    pianta = cq.Workplane("XY", origin=(0, 0, -5)).polyline([(-b, yb), (b, yb), (b + m*(yp - yb), yp), (-b - m*(yp - yb), yp)]).close().extrude(80)
    pianta = pianta.edges("|Z and <Y").fillet(p["r_basso"])
    pieno = solido(yt, 0, p["raggio_alto"]).intersect(pianta)
    if p["raggio_fronte"]:                     # spigolo lucido lungo fianchi e fondo
        zp = lambda v: R - math.hypot(v.x, R - v.z)
        su = [e for e in pieno.edges().vals() if all(abs(zp(e.positionAt(w))) < .05 for w in (0, .5, 1))
              and min(e.positionAt(w).y for w in (0, .5, 1)) < 30]     # esclusa la linea tangente al raccordo
        pieno = pieno.newObject(su).fillet(p["raggio_fronte"])
    if p["r_alto"]:                            # angoli alti arrotondati in pianta
        q = p["r_alto"]; cy = yt + 1.0 + .8*ext - q; k = q*math.sqrt(.5)
        for i in (-1, 1):
            cx = i*(a - q)
            pieno = pieno.cut(cq.Workplane("XY", origin=(0, 0, -6)).moveTo(cx, cy + q).threePointArc((cx + i*k, cy + k), (cx + i*q, cy))
                              .lineTo(cx + i*(q + 5), cy).lineTo(cx + i*(q + 5), yt + 17).lineTo(cx - i*14, yt + 17).close().extrude(90))
    # guscio: fascia perimetrale piu' sottile + zona interna piena
    sott, dentro = solido(yt - t, p["spess"] - p["bordo_scalino"], p["raggio_int"]), solido(yt - t, p["spess"], p["raggio_int"])
    corpo = pieno.cut(sott).union(pieno.intersect(contorno(p, p["bordo"])).cut(dentro))
    # bordo posteriore dell'aletta: arco, allungato di al_ext
    z1, z2 = p["al_z_lati"] + ext, zt + ext; yi = yt - t - .4
    corpo = corpo.cut(cq.Workplane("XZ", origin=(0, 90, 0)).moveTo(-a - 3, 60).lineTo(-a - 3, z1).lineTo(-a, z1).threePointArc((0, z2), (a, z1))
                      .lineTo(a + 3, z1).lineTo(a + 3, 60).close().extrude(90 - yi))
    # gancio centrale e due dentini
    fy = lambda z: yt - t + s*z/zt            # faccia interna dell'aletta
    g = (cq.Workplane("YZ", origin=(-1.5, 0, 0)).polyline([(fy(13) + .5, 13), (43.9, 20.9), (45.0, 23.2), (48.2, 24.8), (49.6, 23.0), (fy(18) + .8, 18)])
         .close().extrude(3))
    corpo = corpo.union(g)
    zl = lambda x: p["al_z_lati"] + (zt - p["al_z_lati"])*(1 - (x/a)**2)
    for x in (-25, 25):
        z = zl(25)
        d = (cq.Workplane("YZ", origin=(x - 2, 0, 0)).polyline([(fy(z - 3) + .5, z - 3), (fy(z - 3) - .8, z - 2), (fy(z) - .8, z + 1.8), (fy(z) + .5, z + 1.8)]).close().extrude(4))
        corpo = corpo.union(d)

    if p["fin_w"]:
        # cornice schermo
        w, h, x, y = p["fin_w"], p["fin_h"], p["fin_x"], p["fin_y"]
        R = p["bombatura"]; sx, sz = p["svaso_x"], p["svaso_z"]; su, giu = p["svaso_su"], p["svaso_giu"]
        sag = (w/2 + sx)**2/2/R                    # la faccia ai lati e' piu' arretrata
        kx = sx*sz/max(sz - sag, .5)
        esterno = svaso(w + 2*(sx + 1.7), h, su - .2, giu + .1, 4, 2.0, w + 2*p["cornice_bordo"], h + 2*p["cornice_bordo"], 3, p["cornice_z"], x, y)
        dentro_cont = contorno(p, 1.0)
        corpo = corpo.union(esterno.intersect(fuori).intersect(dentro_cont))
    # pulsanti
    for cx, cy in p["puls"]:
        corpo = corpo.union(cq.Workplane("XY", origin=(cx, cy, 2)).circle(p["puls_de"]/2).extrude(p["puls_z"] - 2).intersect(fuori))
    b = p["puls_bordo"]
    if p["asola"]:
        ax, ay = p["asola"]
        corpo = corpo.union(cq.Workplane("XY", origin=(ax, ay, 1)).slot2D(p["asola_w"] + 2*b, p["asola_h"] + 2*b).extrude(p["puls_z"] - 1))
    # colonnine
    for cx, cy, z in p["col"]:
        corpo = corpo.union(cq.Workplane("XY", origin=(cx, cy, 1.0)).circle(p["col_d"]/2 + .25).workplane(offset=z - 1.0).circle(p["col_d"]/2).loft().intersect(dietro(p, 1.0)))
    # perni ai lati del display
    if p["perni"] and p["fin_w"]:
        for q in (-1, 1):
            corpo = corpo.union(cq.Workplane("XY", origin=(x + q*(w/2 + p["perno_dx"]), p["perno_y"], 3.0)).circle(p["perno_d"]/2).extrude(p["perno_z"] - 3.0))
    # --- tagli ---
    if p["fin_w"]:
        corpo = corpo.cut(svaso(w + 2*kx, h, su, giu, 3.5, 0, w, h, p["fin_r"], sz, x, y))
        corpo = corpo.cut(rrect(w, h, p["fin_r"], x, y, sz - .01).extrude(20))
    for cx, cy in p["puls"]:
        corpo = corpo.cut(cq.Workplane("XY", origin=(cx, cy, -1)).circle(p["puls_d"]/2).extrude(p["puls_z"] + 2))
    if p["asola"]: corpo = corpo.cut(cq.Workplane("XY", origin=(ax, ay, -1)).slot2D(p["asola_w"], p["asola_h"]).extrude(p["puls_z"] + 2))
    for cx, cy, z in p["col"]:
        zf = p["col_fondo"] + cx*cx/2/R
        corpo = corpo.cut(cq.Workplane("XY", origin=(cx, cy, zf)).circle(p["col_foro"]/2).extrude(z))
    return corpo

# ---------------------------------------------------------------- versione OLED
O = dict(
    # modulo 2.42" I2C "2.42OLED-IIC VER:1.1" (SSD1309)
    pcb=(70.1, 48.1), pcb_c=(0.0, 17.2), pcb_sp=1.6,   # posizione del modulo sul pannello
    telaio_w=62.3, telaio_su=20.05, telaio_giu=-19.7,  # cornice metallica, rispetto al centro PCB
    gobba_w=39.5, gobba_giu=-20.6, telaio_h=4.3,       # sporgenza cornice dal PCB: DA MISURARE
    gioco=0.4,
    vista=(56.5, 29.0), vista_dy=2.9, smusso=1.6,      # finestra e suo centro rispetto al PCB
    fondo_z=2.3,                                       # piano d'appoggio della cornice
    fori=(65.6, 43.8), fori_asola=0.8, dist_d=4.8, dist_foro=2.1,  # distanziali per viti 2.5 autofilettanti
    # colonnine originali da tenere: laterali e bassa (le 4 della vecchia scheda sono tolte)
    col=[(49.9, 28.9, 10.5), (-49.9, 28.9, 10.5), (0, -35.1, 10.5)],
    # comandi
    enc=(0.0, -14.0), enc_d=7.2,
    puls=[(-20.0, -27.5), (0.0, -27.5), (20.0, -27.5)], puls_d=7.2, lamatura_d=9.8, puls_sp=2.1,
)

def costruisci_oled(p, o):
    q = dict(p, fin_w=0, puls=[], asola=None, col=o["col"], **MONTATO)
    c = costruisci(q); R = p["bombatura"]; x, y = o["pcb_c"]; g = o["gioco"]; z0 = o["fondo_z"]
    zt = z0 + o["telaio_h"] + .1
    # distanziali
    for i in (-1, 1):
        for j in (-1, 1):
            hx, hy = x + i*o["fori"][0]/2, y + j*o["fori"][1]/2
            c = c.union(cq.Workplane("XY", origin=(hx, hy, 2)).slot2D(o["dist_d"] + o["fori_asola"], o["dist_d"]).extrude(zt - 2))
    # scanso della cornice metallica
    def cavita(w, su, giu):
        return cq.Workplane("XY", origin=(x, y + (su + giu)/2, z0)).rect(w + 2*g, su - giu + 2*g).extrude(zt + 5 - z0)
    c = c.cut(cavita(o["telaio_w"], o["telaio_su"], o["telaio_giu"])).cut(cavita(o["gobba_w"], 0, o["gobba_giu"]))
    for i in (-1, 1):
        for j in (-1, 1):
            hx, hy = x + i*o["fori"][0]/2, y + j*o["fori"][1]/2
            c = c.cut(cq.Workplane("XY", origin=(hx, hy, 2.4)).slot2D(o["dist_foro"] + o["fori_asola"], o["dist_foro"]).extrude(20))
    # finestra smussata
    w, h = o["vista"]; k = o["smusso"]; vy = y + o["vista_dy"]
    c = c.cut(svaso(w + 2*k*1.6, h, k, k, 1.5, 0, w, h, 1.0, 1.5, x, vy)).cut(rrect(w, h, 1.0, x, vy, 1.49).extrude(10))
    # encoder e pulsanti
    ex, ey = o["enc"]
    c = c.cut(cq.Workplane("XY", origin=(ex, ey, -1)).circle(o["enc_d"]/2).extrude(10))
    for bx, by in o["puls"]:
        c = c.cut(cq.Workplane("XY", origin=(bx, by, -1)).circle(o["puls_d"]/2).extrude(10))
        c = c.cut(cq.Workplane("XY", origin=(bx, by, bx*bx/2/R + o["puls_sp"])).circle(o["lamatura_d"]/2).extrude(4))
    return c

# ---------------------------------------------------------------- versione OLED 1.3"
O13 = dict(
    # modulo 1.3" I2C 4 pin (SH1106), 35.4 x 33.5 mm; quote rispetto al centro del PCB
    pcb=(35.4, 33.5), pcb_c=(0.0, 22.0), pcb_sp=1.2,
    vetro=(35.6, 24.0), vetro_h=1.7, fondo_z=1.8,      # vetro: ingombro, sporgenza dal PCB, piano d'appoggio
    vista=(31.0, 16.2), vista_dy=2.05, smusso=1.2,
    fori=(30.7, 28.6), app_d=5.0, perno_d=2.3, perno_h=1.0,   # appoggi con perno di centraggio (fori PCB da 3)
    pin_y=15.2, pin=(13.5, 4.2), pin_z=1.3,            # scarico per le saldature dei 4 pin
    flat_y=-14.6, flat=(17.0, 6.4),                    # scarico per il cavo piatto
    gioco=0.3,
    # staffa posteriore: due colonnine e viti 2.5 autofilettanti
    st_x=24.0, st_y=0.0, st_d=6.4, st_foro=2.1, st_z=9.5, st_larg=9.0, st_sp=3.0, st_aria=0.4,
    col=[(49.9, 28.9, 10.5), (-49.9, 28.9, 10.5), (0, -35.1, 10.5)],
    enc=(0.0, -7.0), enc_d=7.2,
    puls=[(-24.0, -26.9), (0.0, -26.9), (24.0, -26.9)], puls_d=7.2, lamatura_d=9.8, puls_sp=2.1,
)

def costruisci_oled13(p, o):
    c = costruisci(dict(p, fin_w=0, puls=[], asola=None, col=o["col"], **MONTATO)); R = p["bombatura"]
    x, y = o["pcb_c"]; g = o["gioco"]; z0 = o["fondo_z"]; zp = z0 + o["vetro_h"]      # zp = faccia anteriore del PCB
    ang = [(x + i*o["fori"][0]/2, y + j*o["fori"][1]/2) for i in (-1, 1) for j in (-1, 1)]
    cil = lambda cx, cy, d, za, zb: cq.Workplane("XY", origin=(cx, cy, za)).circle(d/2).extrude(zb - za)
    box = lambda cx, cy, w, h, za, zb: cq.Workplane("XY", origin=(cx, cy, za)).rect(w, h).extrude(zb - za)
    for hx, hy in ang: c = c.union(cil(hx, hy, o["app_d"], 1.5, zp))
    for i in (-1, 1): c = c.union(cil(x + i*o["st_x"], y + o["st_y"], o["st_d"], 1.5, o["st_z"]))
    c = c.cut(box(x, y, o["vetro"][0] + 2*g, o["vetro"][1] + 2*g, z0, zp + 6))
    c = c.cut(box(x, y + o["pin_y"], *o["pin"], o["pin_z"], zp + 6)).cut(box(x, y + o["flat_y"], *o["flat"], z0, zp + 6))
    for hx, hy in ang:                                  # perni con punta smussata
        c = c.union(cil(hx, hy, o["perno_d"], zp - .6, zp + o["perno_h"]).faces(">Z").chamfer(.3))
    for i in (-1, 1): c = c.cut(cil(x + i*o["st_x"], y + o["st_y"], o["st_foro"], 2.6, 20))
    w, h = o["vista"]; k = o["smusso"]; vy = y + o["vista_dy"]
    c = c.cut(svaso(w + 2*k*1.3, h, k, k, 1.5, 0, w, h, 1.0, 1.1, x, vy)).cut(rrect(w, h, 1.0, x, vy, 1.09).extrude(10))
    c = c.cut(cil(*o["enc"], o["enc_d"], -1, 10))
    for bx, by in o["puls"]:
        c = c.cut(cil(bx, by, o["puls_d"], -1, 10)).cut(cil(bx, by, o["lamatura_d"], bx*bx/2/R + o["puls_sp"], 8))
    return c

def staffa_oled13(o):
    """barra posteriore: i due piedini premono i bordi del PCB; stampata con il dorso sul piatto (Z=0)"""
    zpcb = o["fondo_z"] + o["vetro_h"] + o["pcb_sp"]; L = 2*o["st_x"] + 9
    piede = o["st_z"] + o["st_aria"] - zpcb             # con le viti strette preme prima il piedino
    s = cq.Workplane("XY").rect(L, o["st_larg"]).extrude(o["st_sp"]).edges("|Z").fillet(3)
    for i in (-1, 1):
        s = s.union(cq.Workplane("XY", origin=(i*16.3, 0, o["st_sp"] - .5)).rect(2.6, o["st_larg"] - 1).extrude(piede + .5))
        s = s.cut(cq.Workplane("XY", origin=(i*o["st_x"], 0, -1)).circle(1.5).extrude(9))
    return s

def posa_staffa(s, o):
    """staffa nella posizione di montaggio"""
    return s.rotate((0, 0, 0), (0, 1, 0), 180).translate((o["pcb_c"][0], o["pcb_c"][1] + o["st_y"], o["st_z"] + o["st_aria"] + o["st_sp"]))

# pomello per encoder EC11 con albero a D da 6 mm, lungo 20 mm dal corpo
POM = dict(d=16.0, h=18.0, foro=6.15, piatto=4.65, d_lungo=9.0, foro_h=16.5, dado_d=12.4, dado_h=3.5, tacche=20, aria=1.0)

def pomello(k):
    """faccia superiore a Z=0 (sul piatto di stampa), apertura verso l'alto"""
    R, H = k["d"]/2, k["h"]; c = cq.Workplane("XY").circle(R).extrude(H).faces("<Z").chamfer(1.2)
    for i in range(k["tacche"]):                        # zigrinatura
        a = 2*math.pi*i/k["tacche"]
        c = c.cut(cq.Workplane("XY", origin=((R + .35)*math.cos(a), (R + .35)*math.sin(a), 2.2)).circle(.9).extrude(H))
    z = H - k["foro_h"]; t = z + k["d_lungo"]           # in fondo a D, poi tondo, poi sede per il dado
    D = cq.Workplane("XY", origin=(0, 0, z)).circle(k["foro"]/2).extrude(k["d_lungo"] + .01)
    D = D.intersect(cq.Workplane("XY", origin=(0, k["piatto"] - k["foro"]/2 - 10, z)).rect(20, 20).extrude(20))
    c = c.cut(D).cut(cq.Workplane("XY", origin=(0, 0, t)).circle(k["foro"]/2 + .1).extrude(H))
    return c.cut(cq.Workplane("XY", origin=(0, 0, H - k["dado_h"])).circle(k["dado_d"]/2).extrude(H))

# correzioni dopo la prima prova montata: aletta piu' lunga di 1 mm; raccordo da 2 mm, in linea con lo spigolo della macchina
MONTATO = dict(raggio_alto=2.0, raggio_int=1.5, al_ext=1.0)

def controlla13(p, o):
    """distanze dietro il pannello, in mm"""
    x, y = o["pcb_c"]; b = y - o["pcb"][1]/2; ex, ey = o["enc"]; out = {}
    out["PCB display - aletta"] = p["y_alto"] - p["al_spess"] - (y + o["pcb"][1]/2)
    out["PCB display - asse encoder"] = b - ey
    out["asse encoder - pulsante centrale"] = ey - o["puls"][1][1]
    out["bordo pomello - bordo pulsante"] = ey - o["puls"][1][1] - POM["d"]/2 - o["puls_d"]/2
    out["bordo pomello - finestra display"] = y + o["vista_dy"] - o["vista"][1]/2 - o["smusso"] - ey - POM["d"]/2
    out["colonnina staffa - PCB"] = o["st_x"] - o["st_d"]/2 - o["pcb"][0]/2
    out["colonnina staffa - colonnina laterale"] = math.hypot(49.9 - o["st_x"], 28.9 - y - o["st_y"]) - o["st_d"]/2 - p["col_d"]/2
    out["lamatura pulsante - colonnina bassa"] = abs(-35.1 - o["puls"][1][1]) - o["lamatura_d"]/2 - p["col_d"]/2
    return out

# ---------------------------------------------------------------- adattatore: OLED 1.3" nel pannello da 2.42"
AD = dict(
    luce=0.3,                  # gioco per lato nella finestra e nello scanso
    z_fronte=1.5,              # faccia a vista, in fondo allo smusso della finestra
    pelle=1.2, passo_z=2.4,    # spessore davanti al vetro; da qui in poi il corpo si allarga nello scanso
    tasca=(36.8, 34.8),        # vano del PCB (35.4..36 x 33.5..34)
    smusso=0.8, ore_d=7.0, ore_foro=2.9,
)

def adattatore(o, d, k):
    """coordinate del pannello (Z=0 faccia, Z+ verso il retro); usa le stesse 4 viti del display da 2.42"""
    box = lambda cx, cy, w, h, za, zb: cq.Workplane("XY", origin=(cx, cy, za)).rect(w, h).extrude(zb - za)
    cil = lambda cx, cy, q, za, zb: cq.Workplane("XY", origin=(cx, cy, za)).circle(q/2).extrude(zb - za)
    x, y = o["pcb_c"]; g = o["gioco"]; L = k["luce"]; z0 = k["z_fronte"]
    vy = y + o["vista_dy"]; cy = vy - d["vista_dy"]                    # centro PCB 1.3: schermo al centro della finestra
    zo = o["fondo_z"] + o["telaio_h"] + .1                            # cima dei distanziali del pannello
    zg = z0 + k["pelle"]; zp = zg + d["vetro_h"]
    zb = zp + d["pcb_sp"] + (d["st_z"] + d["st_aria"] - d["fondo_z"] - d["vetro_h"] - d["pcb_sp"]) - d["st_aria"]   # stessa staffa
    su, giu = y + o["telaio_su"] + g - L, y + o["telaio_giu"] - g + L
    c = rrect(o["vista"][0] - 2*L, o["vista"][1] - 2*L, 1.0, x, vy, z0).extrude(k["passo_z"] - z0 + .5)
    c = c.union(box(x, (su + giu)/2, o["telaio_w"] + 2*g - 2*L, su - giu, k["passo_z"], zb))
    viti = [(x + i*o["fori"][0]/2, y + j*o["fori"][1]/2, i, j) for i in (-1, 1) for j in (-1, 1)]
    for hx, hy, i, j in viti:                                          # orecchie sui distanziali
        ze = zb + .5                                                  # cosi' le viti da 8 mm non toccano il fondo
        c = c.union(cil(hx, hy, k["ore_d"], zo, ze)).union(box(hx - i*2.5, hy - j*2.5, k["ore_d"] - 1, k["ore_d"] - 1, zo, ze))
    ang = [(x + i*d["fori"][0]/2, cy + j*d["fori"][1]/2) for i in (-1, 1) for j in (-1, 1)]
    c = c.cut(box(x, cy, *k["tasca"], zp, zb + 1)).cut(box(x, cy, d["vetro"][0] + 2*d["gioco"], d["vetro"][1] + 2*d["gioco"], zg, zb + 1))
    c = c.cut(box(x, cy + d["pin_y"], *d["pin"], zg - .2, zb)).cut(box(x, cy + d["flat_y"], *d["flat"], zg, zb))
    for hx, hy in ang: c = c.union(cil(hx, hy, d["perno_d"], zp - .6, zp + d["perno_h"]).faces(">Z").chamfer(.3))
    w, h = d["vista"]; s = k["smusso"]
    c = c.cut(rrect(w, h, 1.0, x, vy, z0 - 1).extrude(6))
    c = c.cut(cq.Workplane("XY", origin=(x, vy, z0)).rect(w + 2*s, h + 2*s).workplane(offset=s).rect(w, h).loft(combine=True))
    for hx, hy, i, j in viti: c = c.cut(cq.Workplane("XY", origin=(hx, hy, zo - 1)).slot2D(k["ore_foro"] + .8, k["ore_foro"]).extrude(20))
    for i in (-1, 1): c = c.cut(cil(x + i*d["st_x"], cy + d["st_y"], d["st_foro"], zb - 6.5, zb + 1))
    return c, cy, zp, zb

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--finestra", help="LxH in mm, es. 70x28"); ap.add_argument("--centro", help="x,y")
    ap.add_argument("--svaso", help="lati,su,giu dello svaso frontale"); ap.add_argument("--nome")
    ap.add_argument("--oled", action="store_true", help="versione con OLED 2.42, encoder e 3 pulsanti")
    ap.add_argument("--oled13", action="store_true", help="versione con OLED 1.3, staffa, encoder e 3 pulsanti")
    ap.add_argument("--adattatore", action="store_true", help="adattatore per montare l'OLED 1.3 nel pannello da 2.42")
    a = ap.parse_args()
    if a.adattatore:
        c, cy, zp, zb = adattatore(O, O13, AD); n = a.nome or "adattatore_oled13"; s = c.val(); bb = s.BoundingBox()
        print(f"{n}: valido={s.isValid()} solidi={len(c.solids().vals())} volume={s.Volume()/1000:.2f} cm3 ingombro={bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} centro PCB y={cy:.2f} zp={zp:.2f} retro={zb:.2f}")
        cq.exporters.export(c, n + ".step"); esporta_stl(c, n + ".stl")
        raise SystemExit
    if a.oled13:
        for k, v in controlla13(P, O13).items(): print(f"{k}: {v:.1f} mm")
        pn, st, pm = costruisci_oled13(P, O13), staffa_oled13(O13), pomello(POM)
        for n, c in ((a.nome or "pannello_oled13", pn), ("staffa_oled13", st), ("pomello_16", pm)):
            s = c.val(); bb = s.BoundingBox(); print(f"{n}: valido={s.isValid()} solidi={len(c.solids().vals())} volume={s.Volume()/1000:.2f} cm3 ingombro={bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f}")
            cq.exporters.export(c, n + ".step"); esporta_stl(c, n + ".stl")
        raise SystemExit
    if a.finestra: P["fin_w"], P["fin_h"] = map(float, a.finestra.lower().split("x"))
    if a.centro: P["fin_x"], P["fin_y"] = map(float, a.centro.split(","))
    if a.svaso: P["svaso_x"], P["svaso_su"], P["svaso_giu"] = map(float, a.svaso.split(","))
    a.nome = a.nome or ("pannello_oled" if a.oled else "pannello_originale")
    err, avv = ([], []) if a.oled else controlla(P)
    for m in avv: print("ATTENZIONE:", m)
    for m in err: print("ERRORE:", m)
    if err: raise SystemExit("Geometria non valida: nessun file scritto.")
    c = costruisci_oled(P, O) if a.oled else costruisci(P); s = c.val(); bb = s.BoundingBox()
    print(f"valido={s.isValid()} solidi={len(c.solids().vals())} volume={s.Volume()/1000:.1f} cm3 ingombro={bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f}")
    cq.exporters.export(c, a.nome + ".step"); esporta_stl(c, a.nome + ".stl")
    q = cq.importers.importStep(a.nome + ".step").val()
    if q.isValid(): print("STEP riletto: ok")
    else: print("ATTENZIONE: STEP con una faccia difettosa. Usa l'STL, oppure ritocca di qualche decimo --svaso o --centro e rigenera.")
