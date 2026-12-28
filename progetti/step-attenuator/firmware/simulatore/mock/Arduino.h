// Arduino ridotto all'osso: fa girare il firmware vero in un browser o su un PC, con tempo virtuale.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include <string>
#define IRAM_ATTR
#define PROGMEM
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
enum { D0 = 16, D1 = 5, D2 = 4, D3 = 0, D4 = 2, D5 = 14, D6 = 12, D7 = 13, D8 = 15, A0 = 17 };
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
class String {
  std::string s;
public:
  String() {} String(const char *c) : s(c ? c : "") {} String(const std::string &c) : s(c) {}
  explicit String(char c) : s(1, c) {}
  explicit String(int v) : s(std::to_string(v)) {} explicit String(unsigned v) : s(std::to_string(v)) {}
  explicit String(unsigned char v) : s(std::to_string((int)v)) {} explicit String(long v) : s(std::to_string(v)) {}
  explicit String(unsigned short v) : s(std::to_string((int)v)) {}
  explicit String(double v, int d = 2) { char b[32]; snprintf(b, sizeof b, "%.*f", d, v); s = b; }
  unsigned length() const { return s.size(); } const char *c_str() const { return s.c_str(); }
  char operator[](unsigned i) const { return i < s.size() ? s[i] : 0; }
  String &operator+=(const String &o) { s += o.s; return *this; } String &operator+=(const char *o) { s += o; return *this; }
  String &operator+=(char c) { s += c; return *this; } String &operator+=(int v) { s += std::to_string(v); return *this; }
  bool operator==(const char *o) const { return s == o; } bool operator==(const String &o) const { return s == o.s; }
  int indexOf(char c) const { auto p = s.find(c); return p == std::string::npos ? -1 : (int)p; }
  String substring(unsigned a) const { return a > s.size() ? String() : String(s.substr(a)); }
  String substring(unsigned a, unsigned b) const { return a > s.size() ? String() : String(s.substr(a, b - a)); }
  void trim() { while (s.size() && isspace((unsigned char)s.back())) s.pop_back(); size_t i = 0; while (i < s.size() && isspace((unsigned char)s[i])) i++; s.erase(0, i); }
  void toUpperCase() { for (auto &c : s) c = toupper((unsigned char)c); }
  bool endsWith(const char *e) const { size_t n = strlen(e); return s.size() >= n && s.compare(s.size() - n, n, e) == 0; }
  long toInt() const { return atol(s.c_str()); } float toFloat() const { return atof(s.c_str()); }
};
inline String operator+(const String &a, const String &b) { String r = a; r += b; return r; }
inline String operator+(const String &a, const char *b) { String r = a; r += b; return r; }
inline String operator+(const char *a, const String &b) { String r(a); r += b; return r; }
uint32_t millis(); void delay(uint32_t); inline void delayMicroseconds(int) {}
void digitalWrite(int, int); int digitalRead(int); void pinMode(int, int); int analogRead(int);
inline bool isDigit(int c) { return isdigit(c); }
#ifndef __APPLE__
inline size_t strlcpy_(char *d, const char *s, size_t n) { size_t l = strlen(s); if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; } return l; }
#define strlcpy strlcpy_
#endif
uint32_t readGPI();
#define GPI readGPI()
struct Gp16 { void operator|=(int v) { if (v & 1) digitalWrite(16, 1); } }; extern Gp16 GP16O;
#define TIM_DIV16 1
#define TIM_EDGE 0
#define TIM_LOOP 1
void timer1_attachInterrupt(void (*)()); inline void timer1_isr_init() {} inline void timer1_enable(int, int, int) {} inline void timer1_write(int) {}
struct SerialT { void begin(int) {} int available(); int read(); void print(const String &); void println(const String &s) { print(s); print("\r\n"); } void println(const char *s = "") { println(String(s)); } void println(double v, int d) { println(String(v, d)); } };
extern SerialT Serial;
struct EspT { uint32_t getChipId() { return 0x3A7F; } uint32_t random(); }; extern EspT ESP;
