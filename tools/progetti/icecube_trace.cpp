#include <cstdlib>
#include <cstdio>
#include "cycle_engine.h"
#include "dispenser_engine.h"
// Riproduce loop() + dispenserTask con passo 10 ms, senza hardware
int main(int c,char**v){
  CycleEngine cy; DispenserEngine d; d.configure(cy.cfg.screw);
  if(c>1) cy.cfg.seconds[FREEZE]=atoi(v[1]);
  bool pend=false,req=false,r5=false,r6=false; long last=-1;
  cy.start(FILL,0,0,0);
  for(uint32_t t=0;t<800000;t+=10){
    cy.tick(t,!pend&&!d.automatic);
    if(cy.phase!=DEICE)req=false; else if(!req){req=true;pend=shouldLevel(cy.cfg.screw,cy.cycles);}
    if(d.active()){d.tick(t);}
    if(!d.motor)r6=false; if(!r6)r5=d.reverse; if(d.motor&&r5==d.reverse)r6=true;
    if(pend&&!d.active()&&!r6&&d.startAutomatic(t,r5))pend=false;
    long k=(cy.phase+9)*1000000L+cy.angle*1000+cy.pump*64+cy.valve*32+cy.compressor*16+cy.fan*8+r5*4+r6*2;
    if(k!=last){printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%u\n",t,cy.phase,cy.angle,cy.pump,cy.valve,cy.compressor,cy.fan,r5,r6,cy.cycles);last=k;}
    if(cy.cycles>=2)break;
  }
}
