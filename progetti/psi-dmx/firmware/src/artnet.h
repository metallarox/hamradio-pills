// PSI DMX - protocollo Art-Net, senza dipendenze da Arduino (si prova anche su PC, vedi test/)
// creato da Elia Parussini, IV3HGA
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace artnet {
constexpr uint16_t PORT = 6454;
constexpr uint16_t OP_POLL = 0x2000, OP_REPLY = 0x2100, OP_DMX = 0x5000;
constexpr size_t REPLY_LEN = 239;

struct Dmx { uint16_t universe; uint8_t seq; uint16_t len; const uint8_t *data; };

// codice operativo, 0 se il pacchetto non e' Art-Net
inline uint16_t opcode(const uint8_t *p, size_t n) {
  if (n < 10 || memcmp(p, "Art-Net\0", 8)) return 0;
  return p[8] | (p[9] << 8);
}

inline bool parseDmx(const uint8_t *p, size_t n, Dmx &d) {
  if (opcode(p, n) != OP_DMX || n < 20) return false;
  if (((p[10] << 8) | p[11]) < 14) return false;             // versione del protocollo
  d.seq = p[12];
  d.universe = (uint16_t)((p[15] & 0x7F) << 8 | p[14]);      // Net + SubUni, 15 bit
  d.len = (uint16_t)(p[16] << 8 | p[17]);
  d.data = p + 18;
  return d.len >= 1 && d.len <= 512 && n >= 18u + d.len;     // alcuni programmi mandano lunghezze dispari
}

// true se il pacchetto e' arrivato in ritardo rispetto all'ultimo (0 = sequenza non usata)
inline bool stale(uint8_t seq, uint8_t last) {
  if (!seq || !last) return false;
  int8_t d = (int8_t)(seq - last);
  return d <= 0 && d > -20;
}

struct Info {
  uint8_t ip[4], mac[6];
  const char *shortName, *longName, *report;
  uint16_t universe, version;
  uint8_t bind;                 // 1 = universo A, 2 = universo B
  bool active, dhcp;
};

inline void copyStr(uint8_t *d, const char *s, size_t n) { size_t i = 0; for (; i + 1 < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; }

inline size_t reply(uint8_t *b, const Info &i) {
  memset(b, 0, REPLY_LEN);
  memcpy(b, "Art-Net\0", 8);
  b[8] = OP_REPLY & 0xFF; b[9] = OP_REPLY >> 8;
  memcpy(b + 10, i.ip, 4);
  b[14] = PORT & 0xFF; b[15] = PORT >> 8;
  b[16] = i.version >> 8; b[17] = i.version & 0xFF;
  b[18] = (i.universe >> 8) & 0x7F;                          // Net
  b[19] = (i.universe >> 4) & 0x0F;                          // Sub-Net
  b[20] = 0x00; b[21] = 0xFF;                                // OEM: sconosciuto
  b[23] = 0xE0;                                              // indicatori normali, indirizzo impostato via web
  b[24] = 0xF0; b[25] = 0x7F;                                // ESTA 0x7FF0: prototipi
  copyStr(b + 26, i.shortName, 18);
  copyStr(b + 44, i.longName, 64);
  copyStr(b + 108, i.report, 64);
  b[173] = 1;                                                // una porta per risposta
  b[174] = 0x80;                                             // uscita DMX512
  b[182] = i.active ? 0x80 : 0x00;                           // sta trasmettendo
  b[190] = i.universe & 0x0F;
  b[200] = 0x00;                                             // StNode
  memcpy(b + 201, i.mac, 6);
  memcpy(b + 207, i.ip, 4);
  b[211] = i.bind;
  b[212] = 0x01 | (i.dhcp ? 0x02 : 0) | 0x04 | 0x08;         // pagina web, DHCP, indirizzi a 15 bit
  return REPLY_LEN;
}
}  // namespace artnet
