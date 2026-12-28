#pragma once
#include "Arduino.h"
struct EEPROMT { uint8_t d[512]; EEPROMT() { memset(d, 255, sizeof d); } void begin(int) {} void commit() {}
  template <class T> void put(int a, const T &v) { memcpy(d + a, &v, sizeof v); } template <class T> void get(int a, T &v) { memcpy((void *)&v, d + a, sizeof v); } };
extern EEPROMT EEPROM;
