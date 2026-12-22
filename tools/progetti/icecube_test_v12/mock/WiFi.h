#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
struct IP{String toString()const{return "192.168.1.50";}}; 
struct WiFiC{ bool up=false; int status(){return up?3:6;} IP localIP(){return{};} int RSSI(){return -58;} void mode(int){} void setHostname(const char*){} void begin(const char*,const char*){} void reconnect(){} void disconnect(){} }; extern WiFiC WiFi;
