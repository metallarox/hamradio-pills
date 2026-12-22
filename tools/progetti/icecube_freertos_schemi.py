#!/usr/bin/env python3
"""Schemi della pagina FreeRTOS di IceCube: scrive img/*.svg e li inserisce in icecube_freertos.html."""
import os, re, sys
sys.dont_write_bytecode=True; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
from icecube_schemi import S, css, LIGHT, DARK, CSS, ROOT
IMG=os.path.join(ROOT,"progetti/icecube/freertos/img")

def core():
    s=S("core",1120,470,"Chi gira sui due core dell'ESP32 in IceCube"); R=s.raw
    for x,n,d in ((30,"Core 0","la radio"),(400,"Core 1","il programma")):
        R(f'<rect x="{x}" y="50" width="330" height="330" rx="14" class="bb" style="fill-opacity:.45"/>'); s.t(x+165,80,n,"t c"); s.t(x+165,99,d,"m c")
    s.box(55,120,280,60,"Wi-Fi e TCP/IP",["priorità alta, gestiti dal sistema"]); s.box(55,300,280,54,"Idle",["gira quando nessuno ha da fare"])
    s.box(425,120,280,110,"loop()",["priorità 1","ciclo del ghiaccio, pagine web,","display ed encoder"],"bx"); s.box(425,300,280,54,"Idle",["gira quando nessuno ha da fare"])
    s.box(800,120,290,130,"Task «iceDispense»",["priorità 2, ogni 10 ms","tasti ghiaccio e acqua,","timeout, vite e pompa bicchiere"],"bg")
    s.p("M798 170H708","ln da","n"); s.t(945,276,"non è legato a un core:","m c"); s.t(945,293,"gira sul primo libero, e se serve","m c"); s.t(945,310,"interrompe loop()","m c")
    s.box(800,336,290,60,"Interrupt dell'encoder",["interrompe chiunque, per pochi µs"],"ba"); s.p("M798 366H735","la da","a")
    s.t(560,425,"A ogni millisecondo, e a ogni evento, FreeRTOS sceglie chi deve girare: vince il task pronto con la priorità più alta.","c")
    s.t(560,447,"Anche loop() è un task: in Arduino per ESP32 il sistema c'è già, anche se non lo si usa.","m c")
    return s

def prelazione():
    s=S("prelazione",1120,330,"Il task interrompe loop() mentre disegna il display"); R=s.raw; X=lambda t:190+t/60*880
    s.t(176,82,"Task, priorità 2","t e"); s.t(176,152,"loop(), priorità 1","t e"); s.t(176,226,"Tasto acqua","t e")
    R(f'<path d="M190 104H1070M190 174H1070M190 248H1070" class="lm"/>')
    R(f'<rect x="{X(8):.0f}" y="130" width="{X(33)-X(8):.0f}" height="44" rx="3" class="fb" opacity=".8"/>')
    R(f'<rect x="190" y="130" width="{X(8)-190:.0f}" height="44" class="fb" opacity=".2"/><rect x="{X(33):.0f}" y="130" width="{X(60)-X(33):.0f}" height="44" class="fb" opacity=".2"/>')
    for t in range(0,60,10): R(f'<rect x="{X(t):.0f}" y="60" width="9" height="44" rx="2" class="fg"/><path d="M{X(t)+4:.0f} 104V130" class="lm da"/>'+(f'<rect x="{X(t):.0f}" y="130" width="9" height="44" style="fill:var(--s-bg)"/>' if 8<t<33 else ""))
    [R(f'<text x="{X(t):.0f}" y="157" class="c" style="fill:var(--s-card);font-weight:700">{q}</text>') for t,q in ((15.3,"disegna il display"),(26,"25 ms"))]; s.t(X(45.3),157,"web, ciclo, encoder","m c")
    R(f'<rect x="190" y="204" width="{X(14)-190:.0f}" height="44" rx="3" style="fill:var(--s-mute)" opacity=".7"/>'); R(f'<text x="{X(7):.0f}" y="231" class="c" style="fill:var(--s-card);font-weight:700">premuto</text>')
    s.t(X(14)+10,231,"rilasciato","m"); s.p(f"M{X(20)+4:.0f} 268V110","la da","a"); s.t(X(20)+4,286,"il task se ne accorge","m c"); s.p(f"M{X(50)+4:.0f} 268V110","lr da","r"); s.t(X(50)+4,286,"antirimbalzo finito: pompa spenta","m c")
    for t in range(0,61,10): R(f'<path d="M{X(t):.0f} 298v6" class="ln"/>'); s.t(X(t),320,f"{t} ms","m c")
    R('<path d="M190 298H1070" class="ln"/>'); s.t(190,36,"Il display non viene ridisegnato da capo: loop() riprende dal punto in cui è stato interrotto.","m")
    return s

def corsa():
    s=S("corsa",1120,500,"Il verso della vite cambiato sotto tensione, senza e con il mutex"); R=s.raw
    def pan(x,tit,cl,righe,fine,fc):
        R(f'<rect x="{x}" y="20" width="520" height="460" rx="14" class="bx"/>'); s.t(x+260,50,tit,"t c"); s.t(x+130,80,"loop()","t c"); s.t(x+390,80,"task","t c"); R(f'<path d="M{x+260} 66V400" class="lm da"/>')
        y=96
        for lato,tx,c in righe:
            bx=x+16 if lato=="l" else x+276 if lato=="r" else x+16; wd=228 if lato in "lr" else 488
            R(f'<rect x="{bx}" y="{y}" width="{wd}" height="40" rx="8" class="{c}"/>'); s.t(bx+wd/2,y+25,tx,"c"); y+=50
        R(f'<rect x="{x+16}" y="420" width="488" height="44" rx="8" class="{fc}"/>'); s.t(x+260,447,fine,"t c")
    pan(24,"Senza mutex","",[("l","R6 è spento? Sì","bb"),("r","accende la vite: R6 ON","bg"),("l","allora cambio verso: R5","br")],"R5 commuta sotto carico a 230 V","br")
    pan(576,"Con il mutex","",[("l","prende il mutex","ba"),("l","R6 è spento? Sì","bb"),("r","vuole il mutex: aspetta","bx"),("l","cambio verso: R5","bb"),("l","lascia il mutex","ba"),("r","lo prende e lavora","bg")],"Il controllo e l'azione restano insieme","bg")
    return s

def stati():
    s=S("stati",1120,300,"I tre stati di un task"); 
    s.box(60,110,230,80,"Pronto",["aspetta il suo turno"],"bb"); s.box(445,110,230,80,"In esecuzione",["uno solo per core"],"bg"); s.box(830,110,230,80,"Bloccato",["non consuma CPU"],"bx")
    s.p("M290 136H443","ln"); s.t(366,126,"è il più importante","m c"); s.p("M445 168H292","ln"); s.t(366,186,"ne arriva uno","m c"); s.t(366,203,"più importante","m c")
    s.p("M675 150H828","la","a"); s.t(751,128,"vTaskDelay(10 ms)","mo c"); s.t(751,174,"o mutex occupato","m c")
    s.p("M945 190V250H175V192","ln"); s.t(560,242,"i 10 ms sono passati, oppure il mutex è libero","m c")
    s.t(560,60,"Il task di IceCube passa quasi tutto il tempo in «Bloccato»: si sveglia, lavora pochi microsecondi e torna a dormire.","c")
    return s

ALL=[core(),prelazione(),corsa(),stati()]
if __name__=="__main__":
    os.makedirs(IMG,exist_ok=True); f=os.path.join(HERE,"icecube_freertos.html"); h=open(f).read()
    for s in ALL:
        open(os.path.join(IMG,s.n+".svg"),"w").write(s.file()); h,n=re.subn(rf"(<!--svg:{s.n}-->).*?(<!--/svg-->)",lambda m:m[1]+s.inline()+m[2],h,flags=re.S); assert n==1,(s.n,n)
    h,n=re.subn(r"(/\*sk\*/).*?(/\*fine sk\*/)",lambda m:m[1]+css(".sk,.nl[data-w=rtos]",LIGHT)+css("html[data-theme=dark] .sk,html[data-theme=dark] .nl[data-w=rtos]",DARK)+CSS+m[2],h,flags=re.S); assert n==1
    open(f,"w").write(h); print("schemi:",len(ALL))
