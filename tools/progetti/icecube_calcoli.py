#!/usr/bin/env python3
"""Calcoli della pagina IceCube: coppia sulla vaschetta e impedenza del banco di condensatori a 12 V."""
import math, cmath
g=9.81; KGCM=g*0.01
# ---- vaschetta: 160 x 80 x 50 mm, sezione ad arco di cerchio, perno al centro
L,B,H=160.,80.,50.
R=((B/2)**2+H**2)/(2*H); ecc=H-R; phi0=math.pi-math.asin(B/2/R)      # raggio, asse sotto il bordo, semiapertura
seg=lambda p:R*R*(p-math.sin(p)*math.cos(p)) if p>0 else 0.
A=seg(phi0); V=A*L/1000                                              # cm3
SP,RHO,EXTRA=2.,1.05,16.                                             # IPOTESI: ABS da 2 mm, 16 g di flangia e nervature
m_v=((2*phi0*R*L+2*A)*SP/1000*RHO+EXTRA)/1000; b_v=R*math.sin(phi0)/phi0+ecc
def coppia(th):
    """coppia statica [kg cm] col perno al centro del bordo; l'acqua spinge sempre verso l'asse del cilindro"""
    m=seg(phi0-th)*L/1e6; return m*ecc/10*math.sin(th), m_v*b_v/10*math.sin(th), m
# ---- banco: nome, C [F], ESR [ohm], ESL [H] (valori tipici, ESL con piste corte; X7R gia' ridotti dalla tensione)
BANCO=[("C1",2200e-6,.025,18e-9),("C2",220e-6,.060,10e-9),("C3",8e-6,.005,2.0e-9),("C4",.9e-6,.010,1.6e-9),("C5",100e-9,.025,1.4e-9)]
def z(f,banco=BANCO): w=2*math.pi*f; return abs(1/sum(1/complex(r,w*l-1/(w*c)) for _,c,r,l in banco))
if __name__=="__main__":
    print(f"R {R:.1f} mm, asse {ecc:.1f} mm sotto il bordo, area {A:.0f} mm2, volume {V:.0f} cm3, vaschetta {m_v*1000:.0f} g, baricentro {b_v:.1f} mm")
    T=[(sum(coppia(math.radians(d))[:2]),d) for d in range(0,133)]; W=max((coppia(math.radians(d))[0],d) for d in range(133)); print("max statica",max(T),"solo acqua",W, "solo vaschetta",m_v*b_v/10)
    rig=V/1000*(ecc+2*R*math.sin(phi0)**3/(3*(phi0-math.sin(phi0)*math.cos(phi0))))/10; print("acqua come blocco rigido a 90 gradi, kg cm",rig)
    Iz=(V/1000*(R/1000)**2/2+V/1000*(ecc/1000)**2+m_v*(b_v/1000)**2+m_v*.0004); om=math.radians(60)/.17; al=om/.05; print("I",Iz,"omega",om,"alfa",al,"coppia inerzia kg cm",Iz*al/KGCM); print("attrito",(V/1000+m_v)*.3*.5)
    print("ghiaccio 1 cm2 a 86 kPa",86e3*1e-4,"N, coppia a",R,"mm:",86e3*1e-4*R/1000/KGCM,"kg cm; servo al bordo N",13*KGCM/(R/1000))
    for f in (100,1e3,1e4,65e3,1e5,1e6,3e6,1e7,3e7,1e8): print(f"{f:9.0f} Hz  banco {z(f)*1000:7.1f} mohm   solo C1 {z(f,BANCO[:1])*1000:7.1f}")
    fs=[10**(4+i/400) for i in range(1600)]; zz=[z(f) for f in fs]; print("massimi locali",[(round(fs[i]/1e6,2),round(zz[i]*1000)) for i in range(1,len(fs)-1) if zz[i]>zz[i-1] and zz[i]>zz[i+1]])
    C=sum(c for _,c,_,_ in BANCO); print("C tot",C,"dV 1A 1ms",1e-3/C,"carica a 3A ms",C*12/3*1e3)
    ze=2*math.pi*1e5*.5e-6; print("ripple 100k: filo 0,5uH",ze,"attenuazione dB",20*math.log10(z(1e5)/abs(complex(.05,ze)+z(1e5))))
