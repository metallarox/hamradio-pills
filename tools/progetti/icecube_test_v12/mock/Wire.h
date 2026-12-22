#pragma once
struct TW{bool oled=true;void begin(int,int){}void setTimeOut(int){}void beginTransmission(int){}int endTransmission(){return oled?0:2;}};extern TW Wire;
