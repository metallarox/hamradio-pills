// PSI DMX - schermate dell'OLED 128x64, solo disegno: nessuna dipendenza da Arduino
// creato da Elia Parussini, IV3HGA
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "font.h"

namespace schermo {
constexpr int L = 128, H = 64, PAGINE = 4;

struct Uscita { bool attiva, segnale, visto, prova; uint16_t universo; char da[16]; const uint8_t *canali; };
struct Dati {
  char nome[18], ip[16], mask[16], host[32], mac[18], versione[8];
  bool link, haIP, dhcp, riserva;
  uint32_t acceso;
  Uscita u[2];
};

struct Tela {
  uint8_t b[L * H / 8];
  void pulisci() { memset(b, 0, sizeof b); }
  void punto(int x, int y, bool on = true) {
    if (x < 0 || y < 0 || x >= L || y >= H) return;
    if (on) b[x + (y >> 3) * L] |= 1 << (y & 7); else b[x + (y >> 3) * L] &= ~(1 << (y & 7));
  }
  void pieno(int x, int y, int w, int h, bool on = true) { for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) punto(x + i, y + j, on); }
  void testo(int x, int y, const char *s, bool on = true) { for (; *s; s++, x += 6) car(F6[idx(*s)], 6, 10, x, y, on); }
  void grande(int x, int y, const char *s, bool on = true) { for (; *s; s++, x += 8) car(F8[idx(*s)], 8, 13, x, y, on); }
  static int idx(char c) { return c >= 32 && c < 127 ? c - 32 : '?' - 32; }
  void car(const uint16_t *g, int w, int h, int x, int y, bool on) { for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) if (g[i] >> j & 1) punto(x + i, y + j, on); }
  void centro(int y, const char *s) { int n = (int)strlen(s); if (n > 21) n = 21; testo((L - n * 6) / 2, y, s); }
  void centroGrande(int y, const char *s) { grande((L - (int)strlen(s) * 8) / 2, y, s); }
  void barra(const char *s, int pagina) {                    // riga in alto, nella fascia gialla dei moduli a due colori
    pieno(0, 0, L, 12); testo(1, 1, s, false);
    if (pagina >= 0) for (int i = 0; i < PAGINE; i++) { pieno(104 + i * 6, 4, 4, 4, false); if (i != pagina) punto(105 + i * 6, 5), punto(106 + i * 6, 5), punto(105 + i * 6, 6), punto(106 + i * 6, 6); }
  }
};

inline const char *stato(const Uscita &u) { return !u.attiva ? "spenta" : u.prova ? "PROVA" : u.segnale ? "riceve" : u.visto ? "PERSO" : "in attesa"; }

inline void disegna(Tela &t, int pagina, const Dati &d, bool lampo) {
  char s[40];
  t.pulisci();
  if (pagina == 0) {
    t.barra(d.nome, 0);
    if (!d.link) t.centroGrande(17, "CAVO STACCATO");
    else if (!d.haIP) t.centroGrande(17, "ATTENDO IP");
    else t.centroGrande(17, d.ip);
    for (int i = 0; i < 2; i++) {
      const Uscita &u = d.u[i]; int y = 33 + i * 10;
      bool perso = u.attiva && !u.prova && u.visto && !u.segnale;
      if (perso && lampo) t.pieno(0, y, L, 10);
      snprintf(s, sizeof s, "%c u%-5u", 'A' + i, u.universo); t.testo(2, y, s, !(perso && lampo));
      const char *q = stato(u); t.testo(L - 2 - 6 * (int)strlen(q), y, q, !(perso && lampo));
    }
    if (d.riserva) t.centro(54, "indirizzo di riserva");
    else { snprintf(s, sizeof s, "%.15s.local", d.host); t.centro(54, s); }
  } else if (pagina < 3) {
    const Uscita &u = d.u[pagina - 1];
    snprintf(s, sizeof s, "Uscita %c, u%u", 'A' + pagina - 1, u.universo); t.barra(s, pagina);
    if (u.segnale || u.prova) snprintf(s, sizeof s, "%s", u.prova ? "prova da pagina web" : u.da); else snprintf(s, sizeof s, "%s", stato(u));
    t.testo(2, 14, s);
    for (int x = 0; x < L; x++) {                            // una colonna ogni 4 canali: vale il piu' alto
      uint8_t m = 0; for (int k = 0; k < 4; k++) if (u.canali[x * 4 + k] > m) m = u.canali[x * 4 + k];
      int h = (m * 34 + 254) / 255; t.pieno(x, 62 - h, 1, h); t.punto(x, 63);
    }
  } else {
    t.barra("Rete e nodo", 3);
    t.testo(2, 14, d.riserva ? "IP di riserva" : d.dhcp ? "IP automatico (DHCP)" : "IP fisso");
    snprintf(s, sizeof s, "mask %s", d.mask); t.testo(2, 24, s);
    t.testo(2, 34, d.mac);
    if (d.acceso < 3600) snprintf(s, sizeof s, "acceso da %u min", (unsigned)(d.acceso / 60)); else snprintf(s, sizeof s, "acceso da %u h %u min", (unsigned)(d.acceso / 3600), (unsigned)(d.acceso % 3600 / 60));
    t.testo(2, 44, s);
    snprintf(s, sizeof s, "firmware %s", d.versione); t.testo(2, 54, s);
  }
}
inline void avviso(Tela &t, const char *a, const char *b) { t.pulisci(); t.barra("PSI DMX", -1); t.centroGrande(20, a); t.centro(42, b); }
}  // namespace schermo
