# genera src/font.h dai BDF di dominio pubblico "misc-fixed" (6x10 e 8x13B): colonne, bit 0 in alto
import sys,re
o='// generato da tools/font.py, caratteri "misc-fixed" di dominio pubblico\n#pragma once\n#include <stdint.h>\n'
for f,n,w,h in((sys.argv[1],'F6',6,10),(sys.argv[2],'F8',8,13)):
    t=open(f,encoding='latin1').read(); asc=int(re.search(r'FONT_ASCENT (\d+)',t)[1]); g={}
    for m in re.finditer(r'ENCODING (\d+).*?BBX (-?\d+) (-?\d+) (-?\d+) (-?\d+)\nBITMAP\n(.*?)ENDCHAR',t,re.S):
        c=int(m[1]); bw,bh,bx,by=map(int,m.groups()[1:5])
        if 32<=c<127:
            col=[0]*w
            for r,l in enumerate(m[6].split()):
                v=int(l,16); nb=len(l)*4
                for x in range(bw):
                    if v>>(nb-1-x)&1: col[x+bx]|=1<<(asc-by-bh+r)
            g[c]=col
    o+=f'static const uint16_t {n}[95][{w}] = {{\n'+''.join('  {'+','.join(map(str,g.get(c,[0]*w)))+'},\n' for c in range(32,127))+'};\n'
open(sys.argv[3],'w').write(o)
