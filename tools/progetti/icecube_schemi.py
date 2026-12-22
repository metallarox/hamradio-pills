#!/usr/bin/env python3
"""Schemi della pagina IceCube: scrive img/*.svg (tema chiaro) e li inserisce in icecube.html
tra i marcatori <!--svg:nome--> e <!--/svg-->, con i colori che seguono il tema del sito.
I tempi del cronogramma vengono da icecube_trace.csv, prodotto da icecube_trace.cpp con gli header del firmware."""
import os, re, csv, math, sys
sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import icecube_calcoli as calc
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.dirname(os.path.dirname(HERE)); IMG=os.path.join(ROOT,"progetti/icecube/img")
LIGHT=dict(ink="#1b2430",mute="#5a6676",line="#b9c4d2",card="#ffffff",bg="#f7fbfe",blue="#1593d1",blueS="#dff2fc",amb="#b8720a",ambS="#fff1d9",red="#cf3a2a",redS="#fde6e2",wat="#58b9e6",grn="#23864f",grnS="#dff5e8",ice="#cdeefc")
DARK=dict(ink="#e6eef7",mute="#9fb0c5",line="#3c4f69",card="#17233a",bg="#101a2b",blue="#4cc3f5",blueS="#143651",amb="#f0b04e",ambS="#3a2c12",red="#ff7a66",redS="#43201d",wat="#2f8fbf",grn="#58cc88",grnS="#15382a",ice="#a9def5")
def css(sel,P): return sel+"{"+";".join(f"--s-{k}:{v}" for k,v in P.items())+"}"
CSS='''.sk text{font-family:system-ui,-apple-system,"Segoe UI",Roboto,"DejaVu Sans",sans-serif;fill:var(--s-ink);font-size:14px}
.sk .t{font-weight:700;font-size:15px}.sk .m{fill:var(--s-mute);font-size:12.5px}.sk .c{text-anchor:middle}.sk .e{text-anchor:end}.sk .mo{font-family:ui-monospace,Menlo,Consolas,"DejaVu Sans Mono",monospace;font-size:12.5px}
.sk .bx{fill:var(--s-card);stroke:var(--s-line);stroke-width:1.5}.sk .bb{fill:var(--s-blueS);stroke:var(--s-blue);stroke-width:1.5}.sk .ba{fill:var(--s-ambS);stroke:var(--s-amb);stroke-width:1.5}.sk .br{fill:var(--s-redS);stroke:var(--s-red);stroke-width:1.5}.sk .bg{fill:var(--s-grnS);stroke:var(--s-grn);stroke-width:1.5}
.sk .ln{fill:none;stroke:var(--s-ink);stroke-width:1.8}.sk .lb{fill:none;stroke:var(--s-blue);stroke-width:2}.sk .la{fill:none;stroke:var(--s-amb);stroke-width:2.2}.sk .lr{fill:none;stroke:var(--s-red);stroke-width:2.2}.sk .lm{fill:none;stroke:var(--s-line);stroke-width:1.2}.sk .da{stroke-dasharray:6 5}
.sk .fb{fill:var(--s-blue)}.sk .fr{fill:var(--s-red)}.sk .fa{fill:var(--s-amb)}.sk .fg{fill:var(--s-grn)}'''
MK='<defs>'+"".join(f'<marker id="{{id}}{k}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="var(--s-{c})"/></marker>' for k,c in [("n","ink"),("b","blue"),("a","amb"),("r","red")])+'</defs>'
class S:
    def __init__(s,name,w,h,title): s.n,s.w,s.h,s.title,s.o=name,w,h,title,[MK.replace("{id}",name)]
    def raw(s,x): s.o.append(x)
    def t(s,x,y,tx,c=""): s.o.append(f'<text x="{x:g}" y="{y:g}" class="{c}">{tx}</text>')
    def box(s,x,y,w,h,title,subs=(),c="bx",al="c"):
        s.o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="9" class="{c}"/>')
        n=len(subs); y0=y+h/2-(n*17)/2+5; X=x+w/2 if al=="c" else x+14
        s.t(X,y0,title,"t "+al)
        for i,q in enumerate(subs): s.t(X,y0+18+17*i,q,"m "+al)
    def p(s,d,c="ln",m="n",m0=""):
        s.o.append(f'<path d="{d}" class="{c}"'+(f' marker-end="url(#{s.n}{m})"' if m else "")+(f' marker-start="url(#{s.n}{m0})"' if m0 else "")+'/>')
    def body(s): return "".join(s.o)
    def inline(s): return f'<svg class="sk" viewBox="0 0 {s.w} {s.h}" role="img" aria-label="{s.title}">{s.body()}</svg>'
    def file(s): return f'<svg xmlns="http://www.w3.org/2000/svg" class="sk" viewBox="0 0 {s.w} {s.h}" width="{s.w}" height="{s.h}"><title>{s.title}</title><style>{css(":root",LIGHT)}{CSS}</style><rect width="{s.w}" height="{s.h}" fill="{LIGHT["bg"]}"/>{s.body()}</svg>'

# ---------------------------------------------------------------- 1 · principio di funzionamento (usato anche dall'animazione)
def macchina():
    s=S("macchina",960,560,"Schema di principio della macchina del ghiaccio")
    R=s.raw
    def badge(n,x,y): R(f'<g class="rl" data-r="{n}"><rect x="{x-17}" y="{y-12}" width="34" height="22" rx="6" class="bx"/><text x="{x}" y="{y+4}" class="c" style="font-size:12.5px;font-weight:700">R{n}</text></g>')
    # circuito frigorifero
    s.p("M105 402V350H105V306","la","")                                   # mandata
    s.p("M105 182V70H215q0-14 8-14t8 14t8 0t8-14t8 14t8 0t8-14t8 14H474V146","lb","") # liquido + capillare
    s.p("M526 146V32H26V440H72","lb","b")                                    # aspirazione
    R('<g class="hot"><path d="M105 350H205V256" class="la"/><path d="M205 224V101H472" class="la" marker-end="url(#macchinaa)"/></g>')
    s.t(300,48,"liquido, capillare","m c"); s.t(300,24,"ritorno al compressore","m c"); s.t(312,92,"gas caldo","m c")
    R('<rect x="62" y="182" width="90" height="124" rx="6" class="bx"/><path d="M105 306V294H140V278H74V262H140V246H74V230H140V214H74V198H105V182" class="ln" style="stroke-width:2"/>')
    s.t(112,172,"condensatore","m")
    R('<g class="fan" transform="translate(47 244)"><circle r="21" class="bx"/><g class="blade"><path d="M0 0C-4-8 4-17 0-18C-8-16-8-6 0 0C8-4 17 4 18 0C16-8 6-8 0 0C4 8-4 17 0 18C8 16 8 6 0 0C-8 4-17-4-18 0C-16 8-6 8 0 0" class="fb"/></g></g>'); badge(2,47,284)
    R('<g class="cmp"><rect x="72" y="402" width="76" height="82" rx="32" class="bx"/><path d="M96 443h28M110 429v28" class="ln" style="opacity:0"/><circle cx="110" cy="440" r="17" class="lm"/><path d="M103 430L122 440L103 450z" class="fa"/></g>')
    s.t(110,504,"compressore","m c"); badge(8,110,528)
    R('<g class="valve"><path d="M191 226L219 254H191L219 226z" class="bx" style="stroke:var(--s-amb)"/></g>'); badge(7,240,240); s.t(214,272,"valvola","m"); s.t(214,287,"termica","m")
    # evaporatore in sezione: due tubi, ognuno con la sua fila di dita. Perno in (500,165), scala 1,5 px/mm, fronte a destra
    for i,x in enumerate((474,526)):
        R(f'<ellipse class="icep" data-i="{i}" cx="{x}" cy="190" rx="10" ry="24" fill="var(--s-ice)" stroke="var(--s-blue)" stroke-width="1"/><rect x="{x-4}" y="160" width="8" height="46" rx="4" class="ln evap" style="fill:var(--s-line);stroke-width:1"/><circle cx="{x}" cy="155" r="9" class="bx evap" style="stroke:var(--s-ink)"/>')
    s.t(592,118,"evaporatore a dita","m")
    # vaschetta: arco di raggio 61 con l'asse 13 px sotto il perno; la pala e' incernierata al bordo anteriore
    R('<path class="trayw" d="M440.6 170A60 60 0 1 0 559.4 170z" fill="var(--s-wat)" opacity=".5"/><g class="tray"><path d="M440 165A61.5 61.5 0 1 0 560 165" class="ln" style="stroke-width:3.5"/></g><path class="pala" d="M560 165V231" class2="" style="fill:none;stroke:var(--s-amb);stroke-width:4;stroke-linecap:round"/><circle class="cern" cx="560" cy="165" r="4.5" class2="" fill="var(--s-amb)"/><circle cx="500" cy="165" r="5.5" class="fr"/>'.replace(' class2=""',''))
    s.t(424,190,"servo","m e"); R('<path d="M428 186L493 167" class="lm"/>'); s.t(572,190,"pala a pettine","m tl"); s.t(572,234,"vaschetta","m tl")
    # ripiano con lo scarico, deposito, vite
    R('<g class="fall"></g><path d="M396 268V292H536V432M554 432V292H566V372H680V395M712 395V372H716V326H664V262" class="ln" style="stroke-width:2.5"/><g class="bin"></g><path d="M537 292H554" class="ln" style="stroke-width:2.5;stroke-dasharray:3 3"/>')
    R('<g class="screw"><path d="M572 349H718" class="ln" style="stroke-width:3"/><path class="helix" d="'+" ".join(f"M{580+i*21} 366L{594+i*21} 332" for i in range(6))+'" class="ln" style="stroke:var(--s-ink);stroke-width:2.5;fill:none"/></g>')
    R('<rect x="718" y="328" width="50" height="42" rx="7" class="bx"/><text x="743" y="354" class="c" style="font-weight:700">M</text>'); badge(6,790,340); badge(5,790,366)
    s.t(812,344,"accende la vite","m"); s.t(812,370,"sceglie il verso","m"); s.t(676,290,"deposito e vite","m"); s.t(526,320,"scarico dell'acqua","m e")
    # serbatoio
    R('<rect x="332" y="432" width="306" height="66" class="tankw" fill="var(--s-wat)" opacity=".5"/><path d="M330 412V500H640V412" class="ln" style="stroke-width:3"/>'); s.t(485,472,"serbatoio dell'acqua","c")
    R('<path d="M332 478H266M266 446V132H454V146" class="lb pw1" style="stroke:var(--s-wat);stroke-width:3.5"/><circle cx="266" cy="462" r="17" class="bx"/><path d="M258 470L266 452L274 470z" class="fb"/>'); badge(1,228,462); s.t(258,506,"pompa vaschetta","m c")
    R('<path d="M638 488H656V530H822V478M822 444V404H728V414" class="lb pw4" style="stroke:var(--s-wat);stroke-width:3.5"/><circle cx="822" cy="462" r="17" class="bx"/><path d="M814 470L822 452L830 470z" class="fb"/>'); badge(4,862,462); s.t(846,494,"pompa","m"); s.t(846,509,"bicchiere","m")
    R('<path d="M680 432L688 512H730L738 432" class="ln" style="stroke-width:2.5"/><g class="glass"></g><rect class="glassw" x="688" y="510" width="42" height="0" fill="var(--s-wat)" opacity=".6"/><path class="jet" d="M728 416V505" style="stroke:var(--s-wat);stroke-width:4;opacity:0"/><path class="fill" d="M454 148V176" style="stroke:var(--s-wat);stroke-width:4;opacity:0"/><path class="pour" d="M560 226V288H545V440" style="stroke:var(--s-wat);stroke-width:6;fill:none;opacity:0"/>')
    # cervello
    R('<rect x="742" y="40" width="186" height="104" rx="10" class="bb"/>'); s.t(835,68,"ESP32 Relay X8","t c"); s.t(835,90,"8 relè, 1 servo","m c"); s.t(835,108,"pagina web, OTA","m c"); s.t(835,130,"icecube.local","mo c")
    R('<rect x="812" y="196" width="46" height="78" rx="8" class="bx"/><path d="M828 264h14" class="ln"/>'); s.p("M835 192V148","lb da","b","b"); s.t(870,226,"telefono","m"); s.t(870,176,"Wi-Fi","m")
    return s

# ---------------------------------------------------------------- 2 · blocchi
def blocchi():
    s=S("blocchi",1120,560,"Schema a blocchi di IceCube")
    s.box(30,60,190,92,"Telefono o PC",["browser, nessuna app","http://icecube.local"])
    s.box(30,230,190,92,"Alimentazione",["switching 12 V, 3 A","con banco di condensatori"],"ba")
    s.raw('<rect x="330" y="30" width="370" height="500" rx="14" class="bb"/>'); s.t(515,58,"ESP32 Relay X8","t c")
    s.box(352,76,326,58,"Server web, porta 80",["pagine, comandi, stato in JSON, /update"])
    s.box(352,150,326,74,"loop(): ciclo di produzione",["macchina a stati del ghiaccio","nessun delay tra una fase e l'altra"])
    s.box(352,240,326,74,"Task FreeRTOS, ogni 10 ms",["vite ed erogazione dell'acqua","spegne anche se il web è bloccato"])
    s.box(352,330,326,58,"Memoria NVS",["tempi, angoli e frequenze salvati"])
    s.box(352,404,155,106,"Servo e I²C",["GPIO23: servo","GPIO21/22: I²C"]); s.box(523,404,155,106,"8 relè",["GPIO 32 33 25 26","27 14 12 13"])
    s.p("M220 106H350","lb da","b","b"); s.t(285,96,"Wi-Fi","m c"); s.p("M220 276H328","la","a")
    s.p("M678 457H730V52","ln",""); 
    L=[("R8","Compressore","br","230 V"),("R7","Valvola termica","br","230 V"),("R6 + R5","Vite: marcia e verso","br","230 V"),("R2","Ventola","bb","12 V"),("R1","Pompa vaschetta","bb","12 V"),("R4","Pompa bicchiere","bb","12 V"),("R3","Libero (AUX)","bx","")]
    for i,(r,n,c,v) in enumerate(L):
        y=30+i*57; s.raw(f'<rect x="780" y="{y}" width="310" height="44" rx="9" class="{c}"/>'); s.t(796,y+27,r,"t"); s.t(870,y+27,n); s.t(1076,y+27,v,"m e"); s.p(f"M730 {y+22}H778","ln","n")
    s.raw('<path d="M730 394V457" class="ln"/>')
    s.box(780,440,310,44,"Servo della vaschetta",[],"bb"); s.box(780,494,310,44,"Display, encoder e tasti",[],"bx")
    s.p("M430 510V518H755V462H778","lb","b"); s.p("M430 518H755V516H778","lb","b")
    return s

# ---------------------------------------------------------------- 3 · collegamenti
def collegamenti():
    s=S("collegamenti",1180,760,"Schema di collegamento della scheda a 8 relè"); R=s.raw
    R('<rect x="40" y="210" width="1100" height="260" rx="12" class="bb"/>')
    R('<rect x="500" y="226" width="180" height="62" rx="6" class="bx"/>'); s.t(590,253,"ESP32-WROOM-32","t c"); s.t(590,272,"Wi-Fi 2,4 GHz","m c")
    # P1
    for i,n in enumerate(["7–30 V","GND","5 V"]):
        x=170+i*62; R(f'<rect x="{x-26}" y="222" width="52" height="24" rx="4" class="bg"/><circle cx="{x}" cy="234" r="6" class="bx"/>'); s.t(x,264,n,"m c")
    s.box(110,60,240,64,"Alimentatore switching 12 V, 3 A",["scheda, servo, pompe e ventola"],"ba"); s.p("M170 124V218","la","a"); s.p("M232 124V218","ln","n")
    s.t(160,172,"+","t e"); s.t(242,192,"massa","m"); R('<path d="M170 150H196M206 150H232M196 138v24M206 138v24" class="ln"/><circle cx="170" cy="150" r="4" class="fa"/><circle cx="232" cy="150" r="4" fill="var(--s-ink)"/>'); s.t(242,155,"banco di condensatori","m")
    # pin header
    for x,n in [(730,"23"),(792,"GND"),(890,"21"),(950,"22")]:
        R(f'<circle cx="{x}" cy="234" r="6" class="bx"/>'); s.t(x,258,n,"m c")
    s.t(990,239,"GPIO sui fori laterali","m")
    s.box(660,60,190,64,"Servo della vaschetta",["segnale, +, massa"],"bb"); s.p("M730 226V126","lb","b"); s.p("M792 226V126","ln","n"); s.t(722,186,"segnale","m e"); s.t(800,186,"massa","m")
    s.p("M294 222V198H620V92H658","la","a"); s.t(460,190,"5 V dal convertitore della scheda","m c")
    s.box(900,60,200,64,"Pannello frontale",["OLED ed encoder, I²C"]); s.p("M890 226V160H950V126","lb da","b"); s.p("M950 226V174H990V126","lb da","b"); s.t(1000,170,"SDA 21, SCL 22","m")
    G=[32,33,25,26,27,14,12,13]
    N=[("Pompa","vaschetta"),("Ventola",""),("Libero","AUX"),("Pompa","bicchiere"),None,None,("Valvola","termica"),("Compressore","")]
    for i in range(8):
        cx=108+i*138; R(f'<rect x="{cx-50}" y="318" width="100" height="72" rx="7" class="bx"/>'); s.t(cx,344,f"R{i+1}","t c"); s.t(cx,364,f"GPIO{G[i]}","mo c")
        for j,n in enumerate(["NO","COM","NC"]):
            x=cx-36+36*j; R(f'<rect x="{x-17}" y="420" width="34" height="26" rx="4" class="bg"/><circle cx="{x}" cy="433" r="6" class="bx"/>'); s.t(x,412,n,"m c")
        if i==2: s.box(cx-54,590,108,58,"Libero",["da verificare"]); continue
        if i==4: continue
        hv=i>4; l,mk=("lr","r") if hv else ("lb","b")
        s.p(f"M{cx} 540V448",l+" da",mk); s.t(cx+8,532,"fase L" if hv else "+12 V","m")
        if i==5: continue
        s.p(f"M{cx-36} 446V588",l,mk); s.box(cx-54,590,108,58,N[i][0],[N[i][1]] if N[i][1] else [],"br" if hv else "bb"); R(f'<path d="M{cx} 648V672" class="ln"/>')
    # vite: R6 dà la fase al COM di R5, R5 sceglie l'avvolgimento, il condensatore sta tra i due
    c5=108+4*138; c6=108+5*138
    s.p(f"M{c6-36} 446V496H{c5}V448","lr","r"); s.t(c6-44,488,"fase","m e")
    s.p(f"M{c5-36} 446V588","lr","r"); s.p(f"M{c5+36} 446V588","lr","r"); s.t(c5-44,510,"indietro","m e"); s.t(c5+50,580,"avanti","m")
    R(f'<path d="M{c5-36} 545H{c5-5}M{c5+5} 545H{c5+36}M{c5-5} 533v24M{c5+5} 533v24" class="ln"/><circle cx="{c5-36}" cy="545" r="3.5" class="fr"/><circle cx="{c5+36}" cy="545" r="3.5" class="fr"/>'); s.t(c5+44,549,"condensatore","m")
    s.box(c5-54,590,c6-c5+108,58,"Motore della vite",["due avvolgimenti, un condensatore"],"br"); R(f'<path d="M{c6} 648V672" class="ln"/>')
    R(f'<path d="M108 672H522" class="ln"/><path d="M{c6} 672H1074" class="ln"/>'); s.t(315,692,"ritorno: massa dei 12 V","m c"); s.t((c6+1074)/2,692,"ritorno: neutro N","m c")
    s.t(40,722,"Morsetti 1–4 a 12 V, morsetti 5–8 a 230 V: sulla scheda le due tensioni restano da parti opposte.","")
    s.t(40,744,"Relè a riposo: contatto NO aperto, carico spento. R5 non accende: a riposo sceglie «avanti», eccitato «indietro».","m")
    return s

# ---------------------------------------------------------------- 3b · motore della vite
def motore():
    s=S("motore",1120,400,"Inversione del motore della vite con il condensatore"); R=s.raw
    def pan(x,title,rev):
        act,oth=("B","A") if rev else ("A","B"); col=lambda w:"lr" if w==act else "lb"
        s.t(x+250,34,title,"t c"); s.t(x,109,"L","t"); s.t(x,356,"N","t")
        R(f'<path d="M{x+16} 104H{x+66}M{x+66} 104L{x+104} 104M{x+104} 104H{x+162}" class="lr"/><circle cx="{x+66}" cy="104" r="4" class="bx"/><circle cx="{x+104}" cy="104" r="4" class="bx"/>'); s.t(x+85,90,"R6 chiuso","m c")
        ya,yb=70,138
        R(f'<circle cx="{x+166}" cy="104" r="4" class="bx"/><path d="M{x+169} 104L{x+208} {yb if rev else ya}" class="lr"/><circle cx="{x+212}" cy="{ya}" r="4" class="bx"/><circle cx="{x+212}" cy="{yb}" r="4" class="bx"/>'); s.t(x+166,86,"R5","m c"); s.t(x+214,58,"NC","m c"); s.t(x+214,160,"NO","m c")
        # avvolgimenti
        for w,y,xx in (("A",ya,x+440),("B",yb,x+330)):
            R(f'<path d="M{x+216} {y}H{xx}V200" class="{col(w)}"/><path d="M{xx} 200q18 8 0 16t0 16t0 16t0 16t0 16" class="{col(w)}" style="stroke-width:3"/><path d="M{xx} 280V352" class="ln"/>'); s.t(xx+22,236,f"avvolgimento {w}" ,"m") if w=="A" else s.t(xx-12,236,f"avvolgimento {w}","m e")
        R(f'<path d="M{x+16} 352H{x+440}" class="ln"/><path d="M{x+330} 180H{x+380}M{x+390} 180H{x+440}M{x+380} 166v28M{x+390} 166v28" class="ln"/><circle cx="{x+330}" cy="180" r="4" fill="var(--s-ink)"/><circle cx="{x+440}" cy="180" r="4" fill="var(--s-ink)"/>'); s.t(x+385,158,"C","t c")
    pan(30,"Avanti: R5 a riposo",False); pan(550,"Indietro: R5 eccitato",True)
    s.t(560,388,"In rosso l'avvolgimento che prende la fase direttamente, in blu quello che la prende attraverso il condensatore, con la corrente sfasata.","c")
    return s

# ---------------------------------------------------------------- 4 · stati
def stati():
    s=S("stati",1120,470,"Macchina a stati del ciclo di produzione")
    s.box(30,40,170,70,"Fermo",["tutti i relè spenti"]); s.box(260,40,210,70,"Attesa compressore",["almeno 60 s da spento"],"ba")
    s.box(530,40,250,70,"Preparazione",["132° · 145° · 132°, 6,5 s"],"bb")
    s.p("M200 75H258"); s.p("M470 75H528")
    s.t(229,30,"avvio","m c")
    F=[("1 · Carico acqua","15 s","R1 pompa · 132°","bb"),("2 · Congelamento","60 / 180 / 300 s","solo freddo · 132°","bx"),("3 · Apertura","3 s","vaschetta a 0°","bx"),("4 · Sghiaccio","10 s","R7 valvola · vite","br"),("5 · Chiusura","3 + 0,5 + 3 s","132° · 145° · 132°","bb")]
    for i,(a,b,c,k) in enumerate(F):
        x=30+i*216; s.box(x,220,190,92,a,[b,c],k)
        if i<4: s.p(f"M{x+190} 266H{x+214}")
    s.p("M655 110V165H125V218"); s.p("M989 312V360H125V314"); s.t(557,352,"ciclo completato: si riparte dal carico","m c")
    s.raw('<rect x="30" y="386" width="1054" height="60" rx="10" class="ba"/>'); s.t(557,411,"Compressore (R8) e ventola (R2) restano accesi in tutte le fasi, sghiaccio compreso","t c"); s.t(557,432,"ARRESTO TUTTO, aggiornamento firmware o Wi-Fi perso in un ciclo avviato dal web: si torna subito a Fermo","m c")
    s.t(850,68,"L'overshoot si ripete a ogni","m"); s.t(850,85,"chiusura, prima di dare acqua.","m")
    return s

# ---------------------------------------------------------------- 5 · cronogramma
def rows():
    r=[[int(v) for v in l] for l in csv.reader(open(os.path.join(HERE,"icecube_trace.csv")))]
    return r  # t,phase,angle,pump,valve,comp,fan,r5,r6,cycles
def wave(s,segs,X,y,h,cls):
    for a,b in segs: s.raw(f'<rect x="{X(a):.1f}" y="{y}" width="{max(1.5,X(b)-X(a)):.1f}" height="{h}" rx="2" class="{cls}"/>')
def on(r,k,t0,t1):
    o=[];
    for i,q in enumerate(r):
        a=q[0]; b=r[i+1][0] if i+1<len(r) else 10**9
        a,b=max(a,t0),min(b,t1)
        if b>a and q[k]:
            if o and o[-1][1]==a: o[-1][1]=b
            else: o.append([a,b])
    return o
def cronogramma():
    s=S("cronogramma",1120,470,"Cronogramma di un ciclo con i tempi di default"); r=rows(); t0,t1=6500,101000
    X=lambda t:150+(t-t0)/(t1-t0)*940
    P=[("carico",6500,21500),("congelamento",21500,81500),("",81500,84500),("sghiaccio",84500,94500),("chiusura",94500,101000)]
    for i,(n,a,b) in enumerate(P):
        s.raw(f'<rect x="{X(a):.1f}" y="34" width="{X(b)-X(a):.1f}" height="372" fill="var(--s-{"blueS" if i%2==0 else "card"})" opacity=".6"/>'); s.t((X(a)+X(b))/2,26,n,"m c")
    s.t(X(83000),52,"apre","m c")
    s.t(138,86,"Servo","t e"); s.t(138,103,"0–145°","m e")
    Y=lambda a:150-a/150*78
    d=""; 
    for i,q in enumerate(r):
        a=q[0]; b=r[i+1][0] if i+1<len(r) else t1
        a,b=max(a,t0),min(b,t1)
        if b>a: d+=("M" if not d else "L")+f"{X(a):.1f} {Y(q[2]):.1f}L{X(b):.1f} {Y(q[2]):.1f}"
    s.raw(f'<path d="{d}" class="lb" style="stroke-width:2.6"/>'); s.t(X(50000),Y(132)-7,"132°","m c"); s.t(X(89500),Y(0)-7,"0°","m c"); s.t(X(97750),Y(145)-6,"145°","m c")
    L=[("R1","pompa",3,"fb"),("R8","compressore",5,"fa"),("R2","ventola",6,"fa"),("R7","valvola",4,"fr"),("R5","vite indietro",7,"fg"),("R6","vite in marcia",8,"fg")]
    for i,(a,b,k,c) in enumerate(L):
        y=176+i*37; s.raw(f'<path d="M150 {y+22}H1090" class="lm"/>'); wave(s,on(r,k,t0,t1),X,y,22,c); s.t(30,y+17,a,"t"); s.t(138,y+17,b,"m e")
    s.raw('<path d="M150 412H1090" class="ln"/>')
    for q in list(range(0,91,10)): x=X(t0+q*1000); s.raw(f'<path d="M{x:.1f} 412v6" class="ln"/>'); s.t(x,434,str(q),"m c")
    s.t(1090,452,"fine a 94,5 s","m e"); s.raw('<path d="M1090 412v26" class="ln"/>'); s.t(620,458,"secondi dall'inizio del carico","m c")
    return s

# ---------------------------------------------------------------- 6 · vite
def vite():
    s=S("vite",1120,300,"Tempi della vite: livellamento ed erogazione")
    def pan(x0,w,T,title,rev,mot,ann):
        X=lambda t:x0+t/T*w
        s.t(x0,28,title,"t")
        for y,n in [(60,"R5 verso"),(130,"R6 marcia")]: s.raw(f'<path d="M{x0} {y+34}H{x0+w}" class="lm"/>'); s.t(x0-10,y+22,n,"m e")
        for a,b in rev: s.raw(f'<rect x="{X(a):.1f}" y="60" width="{X(b)-X(a):.1f}" height="34" rx="3" class="fb"/>')
        for a,b in mot: s.raw(f'<rect x="{X(a):.1f}" y="130" width="{X(b)-X(a):.1f}" height="34" rx="3" class="fg"/>')
        for t in range(0,int(T/1000)+1): s.raw(f'<path d="M{X(t*1000):.1f} 190v6" class="ln"/>'); s.t(X(t*1000),212,str(t),"m c")
        s.raw(f'<path d="M{x0} 190H{x0+w}" class="ln"/>')
        for t,y,tx in ann: s.raw(f'<text x="{X(t):.1f}" y="{y}" class="c" style="fill:var(--s-card);font-weight:700;font-size:13px">{tx}</text>')
    # tempi da dispenser_engine.h: pausa 300 ms, assestamento 150 ms
    pan(100,430,6000,"Livellamento, durante lo sghiaccio",[(300,4750-0)],[(450,4450),(4900,5400)],[(2450,82,"indietro"),(2450,152,"4 s")])
    pan(660,430,9000,"Erogazione: tasto premuto per 3 s, poi rilascio",[(3300,8750)],[(450,3000),(3450,8450)],[(6000,82,"indietro"),(1725,152,"avanti"),(5950,152,"ritorno 5 s")])
    s.t(620,240,"secondi","m c"); s.t(100,270,"R5 cambia solo con R6 spento: 300 ms di pausa a motore fermo, commutazione del verso, altri 150 ms, poi marcia.",""); 
    s.t(100,290,"Avanti è R5 a riposo.","m")
    return s

# ---------------------------------------------------------------- 7 · comando mantenuto
def rete():
    s=S("rete",1120,420,"Comando mantenuto: cosa succede quando la rete cade")
    X=lambda t:190+t/3000*880
    s.t(170,72,"Dito sul tasto","t e"); s.t(170,152,"Messaggi","t e"); s.t(170,169,"dal telefono","m e"); s.t(170,262,"Pompa (R4)","t e"); s.t(170,332,"Conto alla rovescia","t e"); s.t(170,349,"nell'ESP32","m e")
    s.raw(f'<rect x="{X(0)}" y="52" width="{X(3000)-X(0)}" height="30" rx="3" fill="var(--s-line)"/>'); s.t(X(1500),72,"premuto per tutto il tempo","c")
    s.raw(f'<rect x="{X(1100)}" y="106" width="{X(3000)-X(1100)}" height="100" class="br" style="stroke-dasharray:6 5" rx="8"/>'); s.t(X(2050),126,"rete assente: i messaggi non arrivano","m c")
    for i in range(12):
        t=i*250; ok=t<1100; x=X(t)
        if ok: s.p(f"M{x} 138V234","lb","b")
        else: s.raw(f'<path d="M{x} 138V168M{x-6} 172l12 12M{x+6} 172l-12 12" class="lr"/>')
    s.t(X(0),128,"start","m c"); s.t(X(250)-14,128,"hold, ogni 250 ms","m")
    s.raw(f'<rect x="{X(0)}" y="242" width="{X(2200)-X(0)}" height="32" rx="3" class="fb"/>'); s.raw(f'<path d="M{X(2200)} 274H{X(3000)}" class="lm"/>'); s.t(X(2200)+10,264,"spenta","t")
    pts="".join(("M" if i==0 else "L")+f"{X(i*250):.1f} {354:.1f}L{X(i*250):.1f} 308" +f"L{X((i+1)*250 if i<4 else 2200):.1f} {308+46*((250 if i<4 else 1200)/1200):.1f}" for i in range(5))
    s.raw(f'<path d="{pts}" class="la"/>'); s.t(X(1650),318,"1200 ms senza notizie","m c")
    s.raw(f'<path d="M{X(2200)} 46V372" class="lr da"/>')
    s.raw(f'<path d="M{X(0)} 376H{X(3000)}" class="ln"/>')
    for q in range(0,3001,500): s.raw(f'<path d="M{X(q):.1f} 376v6" class="ln"/>'); s.t(X(q),398,f"{q/1000:.1f}".replace(".",",")+" s","m c")
    return s

# ---------------------------------------------------------------- 8 · pannello frontale: prima e dopo (proporzioni dalla foto, senza misure)
def pannello():
    # quote da progetti/icecube/pannello/pannello_klarstein.py (dizionari P e O), scala 3,7 px/mm
    s=S("pannello",1180,500,"Pannello frontale originale e nuovo, in scala con le quote"); R=s.raw; K=3.7
    W='style="fill:#eef4fa;font-weight:700;font-size:12px"'
    def pan(ox,title):
        X=lambda v:ox+v*K; Y=lambda v:252-v*K
        s.t(ox,30,title,"t c"); m=(56.5-43.2)/83.4; q=20*(math.hypot(1,m)+m)   # punti di tangenza del raccordo da 20
        n=math.hypot(1,m); yb=-39.2; bx=43.2; t=20*(n-m); px,py=bx-t,yb; ux,uy=bx+m*t/n,yb+t/n
        R(f'<path d="M{X(-56.5):.1f} {Y(44.2):.1f}V{Y(46.2):.1f}Q{ox} {Y(59.4):.1f} {X(56.5):.1f} {Y(46.2):.1f}V{Y(44.2):.1f}z" style="fill:#2a3442;stroke:var(--s-line)"/><path d="M{X(-56.5):.1f} {Y(44.2):.1f}H{X(56.5):.1f}L{X(ux):.1f} {Y(uy):.1f}A{20*K} {20*K} 0 0 1 {X(px):.1f} {Y(py):.1f}H{X(-px):.1f}A{20*K} {20*K} 0 0 1 {X(-ux):.1f} {Y(uy):.1f}z" style="fill:#141a22;stroke:var(--s-line);stroke-width:1.5"/>')
        return X,Y
    H='style="fill:var(--s-bg);stroke:#5b6b80;stroke-width:1.5"'
    def tx(x,y,t,st=W): R(f'<text x="{x:.1f}" y="{y:.1f}" class="c" {st}>{t}</text>')
    def dim(x0,y0,x1,y1,t,lx,ly,c="m c"): s.p(f"M{x0:.1f} {y0:.1f}L{x1:.1f} {y1:.1f}","lm","n","n"); s.t(lx,ly,t,c)
    X,Y=pan(300,"Originale")
    R(f'<rect x="{X(-31.75):.1f}" y="{Y(36.2):.1f}" width="{63.5*K:.1f}" height="{26.4*K:.1f}" rx="5" {H}/>'); s.t(300,Y(23)+5,"63,5 × 26,4","m c")
    for x,y,t in [(-33.8,-3.4,"TIMER"),(33.8,-3.4,"ICE"),(-27.9,-22.3,"SELECT"),(27.9,-22.3,"WATER")]: R(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="{5.4*K:.1f}" {H}/>'); tx(X(x),Y(y)+5.4*K+14,t)
    R(f'<rect x="{X(-10.1):.1f}" y="{Y(-18.9):.1f}" width="{20.2*K:.1f}" height="{11*K:.1f}" rx="{5.5*K}" {H}/>'); tx(X(0),Y(-24.4)+5.5*K+14,"ON/OFF"); s.t(X(-33.8),Y(-3.4)+4,"Ø 10,8","m c"); s.t(300,Y(-24.4)+4,"20,2 × 11","m c")
    dim(X(-56.5),424,X(56.5),424,"113 mm",300,444); R(f'<path d="M{X(-56.5)} {Y(44)}V430M{X(56.5)} {Y(44)}V430" class="lm da"/>')
    dim(66,Y(52.8),66,Y(-39.2),"92 mm",58,Y(4),"m e")
    X,Y=pan(800,"Nuovo")
    R(f'<rect x="{X(-28.25):.1f}" y="{Y(34.6):.1f}" width="{56.5*K:.1f}" height="{29*K:.1f}" rx="4" style="fill:#05090f;stroke:#5b6b80;stroke-width:1.5"/>')
    M=lambda sz:f'style="fill:#8fe3ff;font-family:ui-monospace,Menlo,Consolas,monospace;font-size:{sz}px;font-weight:700"'
    y0=Y(34.6); tx(800,y0+22,"CONGELAMENTO",M(14)); tx(800,y0+60,"0:41",M(34)); R(f'<rect x="710" y="{y0+72:.1f}" width="180" height="8" fill="none" stroke="#8fe3ff"/><rect x="710" y="{y0+72:.1f}" width="57" height="8" fill="#8fe3ff"/>'); tx(800,y0+99,"piccolo · ciclo 3",M(13))
    R(f'<circle cx="800" cy="{Y(-14):.1f}" r="{6.5*K:.1f}" style="fill:#2a3442;stroke:#8fa2b8;stroke-width:1.5"/><path d="M800 {Y(-14)-20:.1f}v9" style="stroke:#eef4fa;stroke-width:3"/>')
    for x,t,c in [(-20,"ON/OFF","#d9483a"),(0,"ACQUA","#2f9fd8"),(20,"GHIACCIO","#a9def5")]: R(f'<circle cx="{X(x):.1f}" cy="{Y(-27.5):.1f}" r="{3.6*K:.1f}" style="fill:{c};stroke:#eef4fa;stroke-width:1.5"/>'); tx(X(x),Y(-27.5)+3.6*K+15,t)
    s.t(1030,Y(24),"OLED 2,42 pollici","t"); s.t(1030,Y(24)+18,"finestra 56,5 × 29","m"); s.p(f"M1024 {Y(25):.1f}H{X(28.8):.1f}","lm","")
    s.t(1030,Y(-10),"Encoder","t"); s.t(1030,Y(-10)+18,"foro Ø 7,2","m"); s.p(f"M1024 {Y(-12):.1f}H{X(7):.1f}","lm","")
    s.t(1030,Y(-27),"Tre pulsanti","t"); s.t(1030,Y(-27)+18,"fori Ø 7,2, passo 20","m"); s.p(f"M1024 {Y(-27.5):.1f}H{X(24):.1f}","lm","")
    s.t(590,484,"Quote in millimetri. La sagoma, i ganci e tre colonnine sono quelli originali: il pannello nuovo entra nello stesso vano.","c")
    return s

# ---------------------------------------------------------------- 9 · cablaggio del pannello
def cablaggio():
    s=S("cablaggio",1180,560,"Cablaggio del nuovo pannello: ON/OFF sulla 230 V e comandi in bassa tensione"); R=s.raw
    s.raw('<rect x="24" y="24" width="640" height="512" rx="14" class="br" style="fill-opacity:.35"/><rect x="700" y="24" width="456" height="512" rx="14" class="bb" style="fill-opacity:.35"/>')
    s.t(44,52,"230 V","t"); s.t(720,52,"Bassa tensione","t")
    s.box(44,120,110,90,"Spina",["L, N, terra"]); s.box(200,120,100,46,"Fusibile",[],"ba")
    s.box(352,96,160,130,"",[],"ba"); s.t(432,120,"Contattore","t c"); s.t(438,246,"contattore bipolare","m c"); s.t(438,262,"dentro la macchina","m c")
    s.p("M154 143H200","lr",""); s.p("M300 143H384","lr",""); s.p("M154 196H384","ln","")
    for y,c in ((143,"lr"),(196,"ln")): R(f'<circle cx="388" cy="{y}" r="4" class="bx"/><circle cx="474" cy="{y}" r="4" class="bx"/><path d="M391 {y-2}L468 {y-22}" class="{c}"/>')
    R('<path d="M425 134V188" class="lm da"/>')
    s.p("M478 143H600V398","lr",""); s.p("M478 196H570V398","ln","")
    s.t(176,136,"L","m c"); s.t(176,190,"N","m c")
    s.box(370,400,274,60,"Relè 5–8: carichi a 230 V",["compressore, valvola, vite"],"ba"); s.box(370,300,150,60,"Alimentatore",["12 V, 3 A"],"ba")
    s.p("M600 330H522","lr","r"); s.p("M570 344H522","ln","n"); R('<circle cx="600" cy="330" r="4" class="fr"/><circle cx="570" cy="344" r="4" fill="var(--s-ink)"/>')
    R('<path d="M99 210V430H368" style="fill:none;stroke:var(--s-grn);stroke-width:2.4"/>'); s.t(112,420,"terra: mai interrotta","m")
    s.p("M312 143V276","lr","r"); s.p("M250 196V276","ln","n"); R('<circle cx="312" cy="143" r="4" class="fr"/><circle cx="250" cy="196" r="4" fill="var(--s-ink)"/>')
    s.box(180,278,164,84,"Comando ON/OFF",["tasto del pannello","in bassa tensione, bobina"],"bg"); s.p("M344 300H362V228","ln da","n")
    s.t(44,500,"Aperto il contattore, è scollegato tutto quello che sta a valle: scheda, servo e carichi.",""); s.t(44,520,"Resta alimentato solo il comando. I contatti si scelgono per lo spunto del compressore.","m")
    s.box(730,90,170,330,"ESP32",["bassa tensione","su cavo separato"],"bb")
    P=[("OLED 2,42 pollici",["SDA 21 · SCL 22 · 3,3 V"],112,2),("Encoder con pulsante",["A 18 · B 19 · tasto 16"],192,1),("Tasto GHIACCIO",["GPIO17 verso massa"],272,1),("Tasto ACQUA",["GPIO4 verso massa"],352,1)]
    for n,q,y,k in P: s.box(960,y-24,176,56,n,q); s.p(f"M902 {y+4}H958" if k==2 else f"M958 {y+4}H902","lb","b",)
    R('<path d="M520 330V384H682V376H815V422" style="display:none"/>'); s.p("M445 360V382H682V440H815V422","la","a"); s.t(738,458,"12 V: scheda, servo, pompe, ventola","m")
    s.t(720,500,"GPIO 4, 16, 17, 18 e 19:",""); s.t(720,520,"li usano encoder e tasti dalla V12.","m")
    return s

# ---------------------------------------------------------------- 10 · banco di condensatori
def banco():
    s=S("banco",1120,430,"Banco di condensatori sui 12 V e diodi sui motori"); R=s.raw
    s.box(30,95,150,230,"Alimentatore",["switching","12 V, 3 A"],"ba")
    R('<path d="M180 125H930" class="la"/><path d="M180 295H930" class="ln"/>'); s.t(196,115,"+12 V","m"); s.t(196,314,"massa","m")
    for i,(n,v,k) in enumerate([("C1","2200 µF","elettrolitico"),("C2","220 µF","elettrolitico"),("C3","10 µF","ceramico"),("C4","1 µF","ceramico"),("C5","100 nF","ceramico")]):
        x=270+i*106; R(f'<path d="M{x} 125V203M{x} 215V295" class="ln"/><path d="M{x-17} 203h34M{x-17} 215h34" class="ln" style="stroke-width:3"/><circle cx="{x}" cy="125" r="4" class="fa"/><circle cx="{x}" cy="295" r="4" fill="var(--s-ink)"/>')
        s.t(x+22,200,n,"t"); s.t(x+22,226,v,"m"); s.t(x,336,k,"m c")
        if i<2: s.t(x-24,199,"+","t e")
    R('<path d="M252 350v8H396v-8M464 350v8H712v-8" class="lm"/>'); s.t(324,378,"riserva e ripple","c"); s.t(588,378,"spike, vicino alla scheda","c")
    R('<path d="M812 125V152M812 172V200M812 172L826 154M812 240V295M812 186H872V210M872 230V256H812" class="ln"/><circle cx="812" cy="220" r="20" class="bb"/><circle cx="812" cy="125" r="4" class="fa"/><circle cx="812" cy="295" r="4" fill="var(--s-ink)"/><path d="M862 230H882L872 211z" class="fb"/><path d="M862 211H882" class="ln" style="stroke-width:3"/>')
    s.t(812,225,"M","t c"); s.t(800,160,"relè","m e"); s.t(812,275,"","m"); s.t(840,336,"motore con diodo, su ogni","m c"); s.t(840,353,"pompa e sulla ventola","m c")
    s.box(932,95,158,230,"Scheda ESP32",["morsetto 7–30 V","e GND"],"bb")
    s.t(560,416,"Il diodo dà una strada alla corrente del motore quando il relè si apre: in quel momento il banco, da solo, non può farci niente.","m c")
    return s

# ---------------------------------------------------------------- 11 · impedenza del banco
def impedenza():
    s=S("impedenza",1120,470,"Impedenza calcolata del banco di condensatori in funzione della frequenza"); R=s.raw
    X=lambda f:90+(math.log10(f)-2)/6*840; Y=lambda z:400-(math.log10(z)+2.3)/3.6*330
    for a,b,t in [(100,1e4,"spunti dei motori"),(5e4,5e5,"ripple dello switching"),(1e6,1e8,"spike e disturbi")]:
        R(f'<rect x="{X(a):.0f}" y="62" width="{X(b)-X(a):.0f}" height="338" fill="var(--s-blueS)" opacity=".55"/>'); s.t((X(a)+X(b))/2,54,t,"m c")
    for v,t in [(.01,"10 mΩ"),(.1,"100 mΩ"),(1,"1 Ω"),(10,"10 Ω")]: R(f'<path d="M90 {Y(v):.1f}H930" class="lm"/>'); s.t(82,Y(v)+4,t,"m e")
    for i,t in enumerate(["100 Hz","1 kHz","10 kHz","100 kHz","1 MHz","10 MHz","100 MHz"]): R(f'<path d="M{X(10**(i+2)):.0f} 400v6" class="ln"/>'); s.t(X(10**(i+2)),424,t,"m c")
    R('<path d="M90 400H930" class="ln"/>')
    for bk,c in ((calc.BANCO[:1],"la"),(calc.BANCO,"lb")):
        d="M"+"L".join(f"{X(10**(2+i/60)):.1f} {Y(calc.z(10**(2+i/60),bk)):.1f}" for i in range(361)); R(f'<path d="{d}" class="{c}"/>')
    s.t(940,Y(calc.z(1e8,calc.BANCO[:1]))+4,"solo C1, 2200 µF","t"); s.t(940,Y(calc.z(1e8))+4,"tutto il banco","t")
    s.t(510,456,"Più l'impedenza è bassa, meno la tensione si muove. Curve calcolate con ESR ed ESL tipici, non misurate.","m c")
    return s

# ---------------------------------------------------------------- 12 · forze sulla vaschetta
def leve():
    s=S("leve",1180,540,"Rotazione della vaschetta e coppia richiesta in funzione dell'angolo"); R=s.raw; K=2.5; r=calc.R*K; e=calc.ecc*K; b=calc.B/2*K; h=calc.H*K
    def vasca(x,y,rot,acqua):
        g=f'<g transform="translate({x} {y}) rotate({rot})">'
        if acqua: g+=f'<path d="M{-b} 0A{r:.1f} {r:.1f} 0 1 0 {b} 0z" fill="var(--s-wat)" opacity=".45"/>'
        g+=f'<path d="M{-b} 0A{r:.1f} {r:.1f} 0 1 0 {b} 0" class="ln" style="stroke-width:4"/></g>'
        R(g); an=math.radians(rot); hx,hy=x+b*math.cos(an),y+b*math.sin(an)   # cerniera della pala
        R(f'<path d="M{hx:.1f} {hy:.1f}V{hy+42*K:.1f}" class="la" style="stroke-width:4"/><circle cx="{hx:.1f}" cy="{hy:.1f}" r="5" class="fa"/>')
        for dx in (-17,17): R(f'<circle cx="{x+dx*K}" cy="{y-10}" r="11" class="bx" style="stroke-width:2"/><rect x="{x+dx*K-8}" y="{y}" width="16" height="72" rx="8" style="fill:var(--s-line);stroke:var(--s-ink)"/>')
        R(f'<circle cx="{x}" cy="{y}" r="6" class="fr"/>')
        return hx,hy
    s.t(160,34,"Congelamento, servo a 132°","t c"); s.t(470,34,"Sghiaccio, servo a 0°","t c")
    x,y=165,190; vasca(x,y,0,True)
    R(f'<path d="M{x-b} {y-30}V{y-56}M{x+b} {y-6}V{y-56}" class="lm"/>'); s.p(f"M{x-b} {y-50}H{x+b}","lm","n","n"); s.t(x,y-58,"80","m c"); s.p(f"M{x+b+30} {y}V{y+h}","lm","n","n"); s.t(x+b+38,y+h/2,"50","m"); s.t(x,y+h+26,"lunga 160 mm, circa 540 cm³ a filo","m c")
    s.p(f"M{x} {y+calc.ecc*K+0:.1f}V{y+h-16}","lr","r"); s.t(x+13,y+h-28,"peso","m")
    x2,y2=470,260; vasca(x2,y2,132,False)
    for dx in (-17,17): R(f'<ellipse cx="{x2+dx*K}" cy="{y2+118}" rx="15" ry="20" fill="var(--s-ice)" stroke="var(--s-blue)"/>'); s.p(f"M{x2+dx*K} {y2+146}v22","lb","b")
    s.t(x2,y2+190,"il ghiaccio cade libero","m c")
    s.t(20,404,"In arancio la pala a pettine, incernierata al bordo.","m"); s.t(20,422,"In rosso il perno. Il fronte della macchina è a destra.","m")
    # grafico
    X=lambda d:720+d/132*330; Y=lambda v:400-v/.3*300; s.t(700,34,"Coppia statica sul perno, kg·cm","t")
    for v in (0,.1,.2,.3): R(f'<path d="M720 {Y(v)}H1050" class="lm"/>'); s.t(712,Y(v)+4,f"{v:.1f}".replace(".",","),"m e")
    for d in (0,30,60,90,132): R(f'<path d="M{X(d):.0f} 400v6" class="ln"/>'); s.t(X(d),424,f"{d}°","m c")
    s.t(885,446,"rotazione della vaschetta","m c")
    P=[(d,)+calc.coppia(math.radians(d))[:2] for d in range(0,133,2)]
    for k,c in ((lambda q:q[1],"lb"),(lambda q:q[2],"la"),(lambda q:q[1]+q[2],"ln")): R('<path d="M'+"L".join(f"{X(q[0]):.1f} {Y(k(q)):.1f}" for q in P)+f'" class="{c}" style="stroke-width:2.4"/>')
    s.t(X(40),Y(.272)-12,"totale","t c"); s.t(X(100)+16,Y(.25)-6,"vaschetta vuota","t"); s.t(X(62),Y(.062),"acqua","t")
    s.t(590,500,"Il servo ne dichiara 13: su questa scala la sua linea starebbe 40 volte più in alto del bordo del grafico.".replace("40 volte più in alto del bordo del grafico","più di 40 volte sopra lo 0,3"),"c")
    s.t(590,522,"Pesi della vaschetta stimati, acqua alla capienza massima. Non comprende inerzia, attriti, pala e ghiaccio: sono nella tabella.","m c")
    return s

# ---------------------------------------------------------------- 13 · collegamento di display, encoder e tasti
def display():
    s=S("display",1120,520,"Collegamento di display OLED, encoder e pulsanti all'ESP32"); R=s.raw
    R('<rect x="430" y="40" width="190" height="440" rx="12" class="bb"/>'); s.t(525,70,"ESP32","t c"); s.t(525,90,"fori laterali della scheda","m c")
    def pin(x,y,n,al): R(f'<circle cx="{x}" cy="{y}" r="5" class="bx"/>'); s.t(x+(-14 if al=="e" else 14),y+4,n,"mo "+al)
    # OLED a sinistra
    R('<rect x="40" y="110" width="250" height="170" rx="10" class="bx"/><rect x="60" y="150" width="150" height="86" rx="4" style="fill:#05090f;stroke:var(--s-line)"/>'); s.t(135,190,"128 × 64","m c"); s.t(60,136,"OLED 2,42 pollici, SSD1309","t"); s.t(60,262,"indirizzo I²C 0x3C","m")
    for y,a,b,c in ((170,"VCC","3V3","la"),(195,"GND","GND","ln"),(220,"SCL","22","lb"),(245,"SDA","21","lb")):
        s.p(f"M290 {y}H425",c,""); R(f'<circle cx="290" cy="{y}" r="5" class="bx"/>'); s.t(278,y+4,a,"mo e"); pin(430,y,b,"")
    # destra: encoder e tasti
    s.box(860,60,220,170,"",[],"bx"); s.t(970,88,"Encoder con pulsante","t c"); R('<circle cx="985" cy="150" r="38" class="bb"/><circle cx="985" cy="150" r="25" class="bx"/><path d="M985 128v10" class="ln" style="stroke-width:3"/>')
    for y,a,b in ((115,"A","18"),(145,"B","19"),(175,"SW","16")): s.p(f"M620 {y}H860","lb",""); R(f'<circle cx="860" cy="{y}" r="5" class="bx"/>'); s.t(872,y+4,a,"mo"); pin(620,y,b,"e")
    R('<circle cx="860" cy="205" r="5" class="bx"/>'); s.t(872,209,"GND","mo")
    for y,n,b,c in ((290,"GHIACCIO","17","var(--s-ice)"),(370,"ACQUA","4","#2f9fd8")):
        s.p(f"M620 {y}H880M920 {y}H1000","lb",""); R(f'<circle cx="880" cy="{y}" r="4" class="bx"/><circle cx="920" cy="{y}" r="4" class="bx"/><path d="M874 {y-12}H926M900 {y-12}v-10" class="ln"/><circle cx="900" cy="{y-28}" r="7" style="fill:{c};stroke:var(--s-ink)"/>'); s.t(918,y-24,n,"t"); pin(620,y,b,"e")
    R('<path d="M860 205H820V440M1000 290V440M1000 370V440M620 440H1000" class="ln"/><circle cx="820" cy="440" r="4" fill="var(--s-ink)"/><circle cx="1000" cy="370" r="4" fill="var(--s-ink)"/>'); pin(620,440,"GND","e")
    R('<path d="M640 115v-28M640 145v-58" style="display:none"/>'); s.t(640,470,"massa comune a encoder e tasti","m")
    s.t(40,330,"I pull-up dei tasti sono quelli interni dell'ESP32:","m"); s.t(40,348,"a riposo il pin è alto, premuto va a massa.","m"); s.t(40,378,"Il display va a 3,3 V: così anche SDA e SCL","m"); s.t(40,396,"restano a 3,3 V, il massimo per l'ESP32.","m")
    s.t(40,426,"ON/OFF non è qui: agisce sulla 230 V.","m")
    return s

# ---------------------------------------------------------------- 14 · mappa delle schermate (immagini generate dal firmware)
def menu():
    import base64
    s=S("menu",1180,700,"Mappa delle schermate del display e dei comandi"); R=s.raw
    def scr(n,x,y,cap):
        d=base64.b64encode(open(os.path.join(IMG,"display",n+".png"),"rb").read()).decode()
        R(f'<rect x="{x-6}" y="{y-6}" width="204" height="108" rx="8" style="fill:#05090f;stroke:var(--s-line);stroke-width:1.5"/><image x="{x}" y="{y}" width="192" height="96" href="data:image/png;base64,{d}" style="image-rendering:pixelated"/>'); s.t(x+96,y+122,cap,"t c")
    scr("boot_ok",36,50,"Accensione"); scr("home",340,50,"Pronta"); scr("menu",644,50,"Menu"); scr("rete",948,50,"Rete")
    scr("run_congela",340,270,"Ciclo"); scr("conferma_si",644,270,"Conferma"); scr("arresto_sghiaccio",948,270,"Scarico e sghiaccio"); scr("spegni",948,510,"Si può spegnere")
    scr("ghiaccio",36,510,"Tasto GHIACCIO"); scr("acqua",340,510,"Tasto ACQUA")
    s.p("M236 98H330"); s.t(283,88,"3 s","m c"); s.p("M540 98H634","ln","n","n"); s.t(587,88,"gira","m c"); s.p("M844 98H938","ln","n","n"); s.t(891,88,"premi","m c")
    s.p("M390 178V262","lb","b"); s.t(382,224,"premi: medio, 3 min","m e"); s.p("M660 178V214H500V262","lb","b"); s.t(580,206,"premi: avvia il ciclo scelto","m c")
    s.p("M540 300H634","la","a"); s.t(587,290,"tieni 1,5 s","m c"); s.p("M634 344H542","ln","n"); s.t(587,362,"No, o 15 s","m c")
    s.p("M844 318H938","lr","r"); s.t(891,308,"Sì","m c"); s.p("M1044 398V502","lr","r"); s.t(1054,450,"13 s, poi spegne","m"); s.t(1054,467,"tutti i relè","m")
    s.t(36,470,"Le due erogazioni compaiono sopra qualunque schermata,","m"); s.t(36,488,"finché si tiene premuto il tasto.","m")
    s.t(640,560,"Dopo «Puoi spegnere la macchina»","m"); s.t(640,578,"un tocco riporta a «Pronta».","m")
    return s

ALL=[display(),menu(),banco(),impedenza(),leve(),pannello(),cablaggio(),macchina(),blocchi(),collegamenti(),motore(),stati(),cronogramma(),vite(),rete()]
if __name__=="__main__":
    f=os.path.join(HERE,"icecube.html"); h=open(f).read()
    for s in ALL:
        open(os.path.join(IMG,s.n+".svg"),"w").write(s.file())
        h,n=re.subn(rf"(<!--svg:{s.n}-->).*?(<!--/svg-->)",lambda m:m[1]+s.inline()+m[2],h,flags=re.S)
        assert n==1,(s.n,n)
    h,n=re.subn(r"(/\*sk\*/).*?(/\*fine sk\*/)",lambda m:m[1]+css(".sk",LIGHT)+css("html[data-theme=dark] .sk",DARK)+CSS+m[2],h,flags=re.S); assert n==1
    open(f,"w").write(h); print("schemi:",len(ALL))
