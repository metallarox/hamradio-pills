#pragma once
struct ESP32PWM{static void allocateTimer(int){}};struct Servo{int v=-1;void setPeriodHertz(int){}void attach(int,int,int){}void write(int a){v=a;}};
