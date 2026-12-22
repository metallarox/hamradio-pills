"""Parti 3D del pannello di IceCube per il visualizzatore del sito (serve cadquery).
Il pannello viene da progetti/icecube/pannello/pannello_klarstein.py; display, encoder e pulsanti sono sagome indicative.
Tutto e' ruotato di 180 gradi attorno a Y, cosi' il fronte guarda verso +Z."""
import os, sys, cadquery as cq
H=os.path.dirname(os.path.abspath(__file__)); R=os.path.join(H,"../../progetti/icecube"); sys.dont_write_bytecode=True; sys.path.insert(0,os.path.join(R,"pannello"))
import pannello_klarstein as k
P,O=k.P,k.O; W=lambda z:cq.Workplane("XY",origin=(0,0,z))
x,y=O["pcb_c"]; zp=O["fondo_z"]+O["telaio_h"]
new,old=k.costruisci_oled(P,O),k.costruisci(P)
pcb=W(zp+.1).center(x,y).rect(*O["pcb"]).extrude(O["pcb_sp"]).cut(W(zp-1).center(x,y).rect(*O["fori"],forConstruction=True).vertices().circle(1.4).extrude(5))
su,giu=O["telaio_su"],O["telaio_giu"]
telaio=W(O["fondo_z"]+.05).center(x,y+(su+giu)/2).rect(O["telaio_w"],su-giu).extrude(O["telaio_h"]-.05)
ex,ey=O["enc"]
enc=W(2.6).center(ex,ey).rect(12,13).extrude(7).union(W(-9).center(ex,ey).circle(3).extrude(11.7)).union(W(-1.9).center(ex,ey).polygon(6,11).circle(3.5).extrude(1.8))
mano=W(-14).center(ex,ey).circle(6.5).extrude(12).edges("<Z").fillet(1).cut(W(-15).center(ex,ey+4).rect(1,4).extrude(1.6))
def puls(i):
    bx,by=O["puls"][i]; z=bx*bx/2/P["bombatura"]
    return W(z+O["puls_sp"]+.05).center(bx,by).circle(4.8).extrude(14).union(W(z-4).center(bx,by).circle(3.4).extrude(6.2)).union(W(z-1.9).center(bx,by).polygon(6,10.5).extrude(1.8)), W(z-6.5).center(bx,by).circle(2.4).extrude(3)
B=[puls(i) for i in range(3)]
parts=dict(pannello=new,originale=old,pcb=pcb,telaio=telaio,encoder=enc,manopola=mano,corpi=B[0][0].union(B[1][0]).union(B[2][0]),onoff=B[2][1],acqua=B[1][1],ghiaccio=B[0][1])
def urto(a,b):
    try: return sum(s.Volume() for s in a.intersect(b).solids().vals())
    except Exception: return 0
for a,b in [("pannello","telaio"),("pannello","pcb"),("pannello","encoder"),("pannello","corpi"),("pcb","encoder"),("telaio","encoder"),("encoder","corpi"),("manopola","corpi"),("manopola","acqua")]: print(f"{a}/{b}: {urto(parts[a],parts[b]):.2f} mm3")
for n in ("pannello","originale"): s=parts[n].val(); b=s.BoundingBox(); print(n,"valido",s.isValid(),f"{s.Volume()/1000:.1f} cm3 {b.xlen:.1f} x {b.ylen:.1f} x {b.zlen:.1f}")
for n,c in parts.items(): cq.exporters.export(c.rotate((0,0,0),(0,1,0),180),os.path.join(R,"3d",n+".stl"),tolerance=.06,angularTolerance=.25)
