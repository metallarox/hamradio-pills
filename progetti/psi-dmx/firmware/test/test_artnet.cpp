// g++ -std=c++11 -fsanitize=address,undefined -I../src test_artnet.cpp && ./a.out
#include "artnet.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
static int n = 0; 
#define OK(c) do { n++; if (!(c)) { printf("NON VA riga %d: %s\n", __LINE__, #c); return 1; } } while (0)
static std::vector<uint8_t> dmx(uint16_t uni, uint8_t seq, uint16_t len, uint16_t reali) {
  std::vector<uint8_t> p = {'A','r','t','-','N','e','t',0, 0x00,0x50, 0,14, seq, 0, (uint8_t)uni, (uint8_t)(uni >> 8), (uint8_t)(len >> 8), (uint8_t)len};
  for (int i = 0; i < reali; i++) p.push_back(i * 7); return p;
}
int main() {
  using namespace artnet; Dmx d;
  auto p = dmx(0x1234, 9, 512, 512);
  OK(parseDmx(p.data(), p.size(), d) && d.universe == 0x1234 && d.len == 512 && d.seq == 9 && d.data[3] == 21);
  p = dmx(1, 0, 24, 24); OK(parseDmx(p.data(), p.size(), d) && d.len == 24);
  p = dmx(1, 0, 512, 100); OK(!parseDmx(p.data(), p.size(), d));
  p = dmx(1, 0, 513, 513); OK(!parseDmx(p.data(), p.size(), d));
  p = dmx(1, 0, 0, 10); OK(!parseDmx(p.data(), p.size(), d));
  p = dmx(1, 0, 24, 24); p[7] = 'x'; OK(!parseDmx(p.data(), p.size(), d));
  p = dmx(1, 0, 24, 24); p[11] = 13; OK(!parseDmx(p.data(), p.size(), d));
  OK(!stale(0, 200)); OK(!stale(5, 4)); OK(stale(4, 5)); OK(stale(5, 5)); OK(!stale(1, 255)); OK(stale(255, 1)); OK(!stale(10, 100));
  Info i = {}; i.shortName = "Un nome troppo lungo per stare qui"; i.longName = "x"; i.report = "r"; i.universe = 0x7ABC; i.bind = 2; i.active = true; i.dhcp = true; i.version = 0x100; i.ip[0] = 2; i.mac[5] = 7;
  uint8_t b[REPLY_LEN]; OK(reply(b, i) == 239 && opcode(b, 239) == OP_REPLY);
  OK(b[14] == 0x36 && b[15] == 0x19 && b[18] == 0x7A && b[19] == 0xB && b[190] == 0xC && b[43] == 0 && b[211] == 2 && b[206] == 7 && b[173] == 1);
  srand(1); for (int k = 0; k < 300000; k++) { std::vector<uint8_t> z = dmx(rand(), rand(), rand() % 600, rand() % 530); for (int j = 0; j < 3; j++) z[8 + rand() % 10] = rand(); z.resize(rand() % (z.size() + 1)); z.shrink_to_fit(); if (parseDmx(z.data(), z.size(), d)) { volatile uint8_t q = d.data[d.len - 1]; (void)q; } n++; }
  printf("%d prove superate\n", n); return 0;
}
