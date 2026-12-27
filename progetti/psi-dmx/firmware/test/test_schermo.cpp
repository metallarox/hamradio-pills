// disegna le schermate su PC: g++ -std=c++11 -fsanitize=address,undefined -I../src test_schermo.cpp && ./a.out > schermate.pbm
#include "schermo.h"
#include <math.h>
int main() {
  using namespace schermo; static Tela t; static uint8_t a[512], b[512]; Dati d = {};
  for (int i = 0; i < 512; i++) { a[i] = i < 300 ? 127 + 127 * sin(i * .07) : 0; b[i] = i & 255; }
  strcpy(d.nome, "PSI DMX"); strcpy(d.ip, "192.168.100.100"); strcpy(d.mask, "255.255.255.0"); strcpy(d.host, "psidmx"); strcpy(d.mac, "A8:03:2A:12:34:56"); strcpy(d.versione, "1.1.0");
  d.link = d.haIP = d.dhcp = true; d.acceso = 86399 * 3;
  d.u[0] = {true, true, true, false, 0, "192.168.100.200", a}; d.u[1] = {true, false, true, false, 32767, "192.168.100.200", b};
  puts("P1\n128 448");
  for (int k = 0; k < 7; k++) {
    if (k < 4) disegna(t, k, d, true); else if (k == 4) { d.riserva = true; strcpy(d.nome, "Nome da 17 caratt"); d.u[1].attiva = false; d.u[0].prova = true; disegna(t, 0, d, false); } else if (k == 5) { d.link = false; disegna(t, 0, d, false); } else avviso(t, "AZZERO TRA 3", "lascia per annullare");
    for (int y = 0; y < H; y++) for (int x = 0; x < L; x++) printf("%d%c", t.b[x + (y >> 3) * L] >> (y & 7) & 1, x == L - 1 ? '\n' : ' ');
  }
}
