#!/bin/bash
# Compila il firmware vero per il PC (prova automatica, porta seriale virtuale) e per il browser (WebAssembly).
# Creato da Elia Parussini, IV3HGA. Servono: pip install ziglang, e la libreria U8g2 (cartella src/clib).
#   ./build.sh ~/Arduino/libraries/U8g2/src/clib
set -e; cd "$(dirname "$0")"; U="${1:?indica la cartella src/clib di U8g2}"; Z="python3 -m ziglang"
mkdir -p build/pc build/wasm
python3 - "$U" <<'P'
import re,sys
s=open(sys.argv[1]+'/u8g2_fonts.c',encoding='latin1').read();o='#include "u8g2.h"\n'
for f in ['u8g2_font_helvB14_tr','u8g2_font_helvB12_tr','u8g2_font_6x12_tr','u8g2_font_logisoso32_tn']:
    o+=re.search(r'const uint8_t '+f+r'\[\d+\][^=]*=.*?;\n',s,re.S)[0]
open('build/fonts.c','w').write(o)
s=open(sys.argv[1]+'/u8g2_d_setup.c').read()
open('build/setup.c','w').write('#include "u8g2.h"\n'+re.search(r'void u8g2_Setup_ssd1306_i2c_128x64_noname_f\(.*?\n\}',s,re.S)[0]+'\n')
P
FL="-I mock -I ../step_attenuator_v2 -I $U -ffunction-sections -fdata-sections -Wno-everything"
C="$(ls "$U"/u8g2_*.c "$U"/u8x8_*.c | grep -vE 'u8g2_fonts|u8x8_fonts|u8x8_d_|u8g2_d_setup') $U/u8x8_d_ssd1306_128x64_noname.c build/fonts.c build/setup.c"
for k in pc wasm; do
  [ $k = wasm ] && T="-target wasm32-wasi -Os" || T="-O1"
  for f in $C; do $Z cc $T $FL -c "$f" -o build/$k/$(basename "$f" .c).o; done
  for f in fw host; do $Z c++ $T $FL -std=c++17 -fno-exceptions -c $f.cpp -o build/$k/$f.o; done
done
$Z c++ -O1 -std=c++17 prova.cpp build/pc/*.o -o build/prova && ./build/prova
[ "$(uname)" = Linux ] && $Z c++ -O1 -std=c++17 seriale_virtuale.cpp build/pc/*.o -lutil -o build/seriale_virtuale
$Z c++ -target wasm32-wasi -Os -mexec-model=reactor -Wl,--gc-sections -Wl,--import-symbols -Wl,--export-dynamic -Wl,-s build/wasm/*.o -o ../../demo/firmware.wasm
python3 - <<'P'
import re
h=re.search(r'R"HTML\((.*)\)HTML"',open('../step_attenuator_v2/web_page.h').read(),re.S)[1]
open('../../demo/scheda.html','w').write(h.replace('<style>','<script>window.fetch=function(u,o){return parent.schedaFetch(u,o)}</script><style>',1))
P
ls -la ../../demo
