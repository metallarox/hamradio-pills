#pragma once
typedef int*SemaphoreHandle_t;extern int SEM;inline SemaphoreHandle_t xSemaphoreCreateMutex(){return &SEM;}void xSemaphoreTake(SemaphoreHandle_t,int);inline void xSemaphoreGive(SemaphoreHandle_t s){*s=0;}
