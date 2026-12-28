// Logica pura dell'attenuatore (nessuna dipendenza da Arduino: si può testare su PC)
#pragma once
#include <stdint.h>

static const int NSEC = 8;
static const int ATT_MAX = 121;
static const uint8_t SEC_DB[NSEC] = {1, 2, 4, 4, 10, 20, 40, 40};
static const char *const SEC_NAME[NSEC] = {"1", "2", "4A", "4B", "10", "20", "40A", "40B"};

// maschera: bit i = 1 -> sezione i inserita
inline int maskToDb(uint8_t m) {
  int s = 0;
  for (int i = 0; i < NSEC; i++) if (m & (1 << i)) s += SEC_DB[i];
  return s;
}

inline uint8_t dbToMask(int db) {
  if (db < 0) db = 0;
  if (db > ATT_MAX) db = ATT_MAX;
  int tens = db / 10 > 11 ? 11 : db / 10;
  int units = db - tens * 10;             // 0..9, oppure fino a 11 sopra i 110 dB
  uint8_t m = 0;
  if (tens >= 4) { m |= 1 << 6; tens -= 4; }
  if (tens >= 4) { m |= 1 << 7; tens -= 4; }
  if (tens >= 2) { m |= 1 << 5; tens -= 2; }
  if (tens >= 1) { m |= 1 << 4; }
  if (units >= 4) { m |= 1 << 2; units -= 4; }
  if (units >= 4) { m |= 1 << 3; units -= 4; }
  if (units >= 2) { m |= 1 << 1; units -= 2; }
  if (units >= 1) { m |= 1 << 0; }
  return m;
}

struct Step { uint8_t sec; bool insert; };

// Prima INSERISCE le sezioni nuove (dalla più grande), poi toglie le vecchie:
// durante il passaggio l'attenuazione non scende mai sotto il minimo fra partenza e arrivo.
inline int planSteps(uint8_t from, uint8_t to, bool force, Step *out) {
  int n = 0;
  for (int i = NSEC - 1; i >= 0; i--)
    if ((to & (1 << i)) && (force || !(from & (1 << i)))) out[n++] = {(uint8_t)i, true};
  for (int i = 0; i < NSEC; i++)
    if (!(to & (1 << i)) && (force || (from & (1 << i)))) out[n++] = {(uint8_t)i, false};
  return n;
}

// Parola per i due 74HC595: bit 2i = IN1, bit 2i+1 = IN2 della sezione i
inline uint16_t driveWord(int sec, bool insert, bool inverted) {
  return (uint16_t)((insert != inverted ? 1u : 2u) << (2 * sec));
}
