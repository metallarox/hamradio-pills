#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <functional>
#include <algorithm>
#include <ucontext.h>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 3
#define IRAM_ATTR
#define PROGMEM
#define constrain(a,l,h) ((a)<(l)?(l):(a)>(h)?(h):(a))
extern uint32_t T; extern int PIN[40]; extern void (*ISR[40])(); extern int MODE[40];
inline uint32_t millis(){return T;}
void delay(uint32_t); 
extern std::function<void(int,int)> onWrite;
inline int digitalRead(int p){return PIN[p];}
inline void digitalWrite(int p,int v){ if(PIN[p]!=v||1){PIN[p]=v; if(onWrite)onWrite(p,v);} }
inline void pinMode(int p,int m){MODE[p]=m;}
inline int digitalPinToInterrupt(int p){return p;}
inline void attachInterrupt(int p,void(*f)(),int){ISR[p]=f;}
struct String{ std::string s; String(const char*c=""):s(c){} String(const std::string&c):s(c){}
 String(int v):s(std::to_string(v)){} String(unsigned v):s(std::to_string(v)){} String(long v):s(std::to_string(v)){} String(unsigned long v):s(std::to_string(v)){}
 unsigned length()const{return s.size();} char operator[](unsigned i)const{return s[i];} long toInt()const{return atol(s.c_str());} const char*c_str()const{return s.c_str();}
 String&operator+=(const String&o){s+=o.s;return*this;} bool operator==(const char*o)const{return s==o;} };
inline String operator+(const String&a,const String&b){return String(a.s+b.s);}
struct Ser{ void begin(int){} void println(){} template<class A>void println(const A&){} template<class A>void print(const A&){} template<class...A>void printf(const char*,A...){} }; extern Ser Serial;
struct ESPc{void restart(){}}; extern ESPc ESP;
