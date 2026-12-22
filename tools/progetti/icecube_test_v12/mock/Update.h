#pragma once
#define UPDATE_SIZE_UNKNOWN 0
struct Upd{bool begin(int){return true;}size_t write(uint8_t*,size_t n){return n;}bool end(bool){return true;}void abort(){}bool hasError(){return false;}template<class S>void printError(S&){}};extern Upd Update;
