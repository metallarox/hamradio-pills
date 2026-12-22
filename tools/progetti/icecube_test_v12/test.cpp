// Prova dell'intero sketch V12 sul PC: tempo virtuale, pin, rete e display simulati.
// Serve la cartella clib di U8g2 (U8G2=percorso/src/clib). Da questa cartella:
//   mkdir -p shots cl && for f in $U8G2/*.c; do gcc -O1 -w -c $f -o cl/$(basename $f).o; done
//   S=../../../progetti/icecube/firmware/icecube_v12
//   g++ -w -std=c++17 -Imock -I$U8G2 -I$S -DSKETCH="\"$S/icecube_v12.ino\"" test.cpp cl/*.o -o prova && ./prova
#include "Arduino.h"
#include "WiFi.h"
#include "ESPmDNS.h"
#include "Update.h"
#include "Wire.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
uint32_t T=0; int PIN[40]; int MODE[40]; void(*ISR[40])(); std::function<void(int,int)> onWrite; Ser Serial; ESPc ESP; WiFiC WiFi; MD MDNS; Upd Update; TW Wire; int SEM=0;
static ucontext_t cm,ct; static char stk[1<<18]; static void(*tf)(void*); static uint32_t tn=0; static bool inTask=false;
void vTaskDelay(int n){tn=T+n; inTask=false; swapcontext(&ct,&cm); inTask=true;}
static void tramp(){tf(nullptr);}
int xTaskCreate(void(*f)(void*),const char*,int,void*,int,void*){tf=f;getcontext(&ct);ct.uc_stack.ss_sp=stk;ct.uc_stack.ss_size=sizeof stk;ct.uc_link=&cm;makecontext(&ct,tramp,0);tn=T;return 1;}
static void pump(){ if(tf&&!inTask&&!SEM&&int32_t(T-tn)>=0){inTask=true;swapcontext(&cm,&ct);inTask=false;} }
void xSemaphoreTake(SemaphoreHandle_t s,int){ if(*s){printf("DEADLOCK\n");exit(1);} *s=1; }
void delay(uint32_t n){ for(uint32_t i=0;i<n;i++){T++; pump();} }
#include SKETCH
#include <vector>
#include <string>
static int fails=0; static uint32_t t5=0,t6=0;
#define OK(c,...) do{ bool _r=(c); printf("%s ",_r?"  ok  ":"FALLITO"); printf(__VA_ARGS__); printf("  [t=%.1f s]\n",T/1000.); if(!_r)fails++; }while(0)
static void run(uint32_t ms){ uint32_t e=T+ms; while(int32_t(e-T)>0){ T++; pump(); if(T%5==0) loop(); } }
static void shot(const char*n){ drawPanel(T); { static FILE*j=fopen("shots/stati.jsonl","w"); DispenseLock l; bool c=WiFi.up;
 fprintf(j,"{\"n\":\"%s\",\"screen\":%d,\"selected\":%d,\"yes\":%d,\"connected\":%d,\"phase\":%d,\"after\":%d,\"remainingMs\":%u,\"durationMs\":%u,\"finishMs\":%u,\"finishTotalMs\":%u,\"cycles\":%u,\"freeze\":%u,\"ice\":%d,\"iceReturn\":%d,\"water\":%d,\"note\":\"%s\",\"now\":%u}\n",n,ui.screen,ui.selected,ui.yes,c,cycle.phase,cycle.afterOvershoot,cycle.remaining(T),cycle.duration,cycle.finishRemaining(T),cycle.finishTotal(),cycle.cycles,cycle.cfg.seconds[FREEZE],dispenser.holding(),dispenser.active()&&!dispenser.holding()&&!dispenser.automatic,water.active(),panelNote?panelNote:"",T); fflush(j);} std::string f=std::string("shots/")+n+".pbm"; FILE*o=fopen(f.c_str(),"w"); fprintf(o,"P1\n128 64\n"); const uint8_t*b=oled.buf(); for(int y=0;y<64;y++){for(int x=0;x<128;x++)fputc((b[x+(y/8)*128]>>(y&7))&1?'0':'1',o);fputc('\n',o);} fclose(o);}
static void press(int p,uint32_t ms){PIN[p]=0;run(ms);PIN[p]=1;run(60);}
static void turn(int n){ static const int S[4][2]={{0,1},{0,0},{1,0},{1,1}}; for(int k=0;k<abs(n);k++){ for(int i=0;i<4;i++){int j=n>0?i:(i==3?3:2-i); PIN[ENC_A]=S[j][0];ISR[ENC_A]();PIN[ENC_B]=S[j][1];ISR[ENC_B]();run(5);} run(20);} }
static bool rel(int r){return relays[r-1].stato;}
int main(){
  for(int&p:PIN)p=1; for(int i:{32,33,25,26,27,14,12,13})PIN[i]=0;
  onWrite=[](int p,int v){ if(p==27&&PIN[14]&&v!=0&&0)puts("?"); static int d=0; if(p==27&&v!=d){d=v; if(PIN[14]){puts("R5 COMMUTATO CON R6 ACCESO");fails++;}} };
  T=100; setup(); uint32_t s0=T;
  OK(T<1500,"setup non blocca senza rete"); run(500); OK(ui.screen==UI_BOOT,"accensione: schermata di connessione"); run(700); shot("boot_attesa");
  WiFi.up=true; run(1000); shot("boot_ok"); OK(ui.screen==UI_BOOT,"connesso: resta visibile"); run(2500); OK(ui.screen==UI_HOME,"poi schermata pronta"); shot("home");
  WiFi.up=false; run(100); shot("home_norete");
  puts("-- avvio con un click, senza rete");
  press(ENC_SW,120); OK(cycle.running()&&cycle.cfg.seconds[FREEZE]==180,"click = ciclo medio da 180 s"); OK(cycle.phase==WAIT_COMP,"attesa compressore dopo l'accensione"); run(300); OK(ui.screen==UI_RUN,"schermata ciclo"); shot("run_attesa");
  while(cycle.phase==WAIT_COMP&&T<200000)run(100); OK(T-s0>58000&&T-s0<62000,"compressore dopo 60 s"); run(200); OK(rel(8)&&rel(2),"R8 e R2 accesi"); shot("run_prepara");
  while(cycle.phase!=FILL)run(10); run(5000); OK(rel(1)&&!rel(7),"carico: R1 acceso"); shot("run_carico");
  while(cycle.phase!=FREEZE)run(10); run(70000); shot("run_congela"); OK(cycle.running(),"senza rete il ciclo del pannello prosegue");
  puts("-- erogazioni");
  PIN[BTN_WATER]=0; run(500); OK(rel(4),"acqua: R4 acceso senza rete"); shot("acqua"); run(4000); OK(rel(4),"acqua: resta accesa oltre i 1200 ms"); PIN[BTN_WATER]=1; run(60); OK(!rel(4),"acqua: spenta al rilascio");
  PIN[BTN_ICE]=0; run(800); OK(rel(6)&&!rel(5),"ghiaccio: vite avanti"); shot("ghiaccio"); PIN[BTN_WATER]=0; run(300); OK(!rel(4)&&rel(6)&&panelNote,"acqua durante il ghiaccio: rifiutata, il ghiaccio continua"); shot("una_per_volta"); run(300); PIN[BTN_ICE]=1; run(6500); OK(!rel(4),"l'acqua non parte da sola al rilascio del ghiaccio"); PIN[BTN_WATER]=1; run(100); PIN[BTN_WATER]=0; run(200); OK(rel(4),"ripremuta: acqua"); PIN[BTN_ICE]=0; run(900); OK(!rel(6)&&rel(4),"ghiaccio durante l'acqua: rifiutato"); PIN[BTN_ICE]=1;
  { std::string e=std::to_string(dispenseEpoch); bool w=WiFi.up; WiFi.up=true; OK(server.call("P/dispense",{{"action","start"},{"token","55"},{"epoch",e}})==409,"ghiaccio dal web durante l'acqua: rifiutato"); PIN[BTN_WATER]=1; run(200); PIN[BTN_ICE]=0; run(800); OK(server.call("P/water",{{"action","start"},{"token","56"},{"epoch",e}})==409&&!rel(4),"acqua dal web durante il ghiaccio: rifiutata"); OK(server.call("G/relay",{{"id","3"},{"state","1"}})==409&&!rel(4),"R4 manuale durante il ghiaccio: rifiutato"); WiFi.up=w; }
  PIN[BTN_ICE]=1; run(700); OK(rel(6)&&rel(5),"ghiaccio: ritorno indietro"); shot("ritorno"); run(5200); OK(!rel(6)&&!rel(5),"ghiaccio: vite ferma dopo il ritorno"); OK(cycle.phase==FREEZE,"il ciclo non si e' interrotto");
  puts("-- arresto con conferma");
  press(ENC_SW,120); OK(ui.screen==UI_RUN,"click breve nel ciclo: nessun effetto");
  press(ENC_SW,1700); OK(ui.screen==UI_CONFIRM&&!ui.yes,"tenuto premuto: chiede conferma, parte da No"); shot("conferma_no");
  press(ENC_SW,120); OK(ui.screen==UI_RUN&&!cycle.finishing,"No: si torna al ciclo");
  press(ENC_SW,1700); run(15100); OK(ui.screen==UI_RUN,"senza risposta dopo 15 s si torna al ciclo");
  press(ENC_SW,1700); turn(1); OK(ui.yes,"un giro: Si'"); shot("conferma_si"); PIN[ENC_SW]=0; run(100); PIN[ENC_SW]=1; run(30);
  uint32_t a=T; OK(cycle.finishing&&cycle.phase==OPEN_TRAY&&servoPos==0,"Si': vaschetta a 0 gradi"); OK(!rel(1)&&rel(8),"pompa spenta, compressore acceso"); run(500); OK(ui.screen==UI_FINISH,"schermata arresto"); shot("arresto_acqua");
  while(cycle.phase!=DEICE&&cycle.running())run(10); OK(T-a>2900&&T-a<3200,"scarico acqua 3 s"); run(1000); OK(rel(7)&&rel(8),"sghiaccio: R7 e R8 accesi"); OK(rel(6)&&rel(5),"livellamento della vite come nel ciclo"); shot("arresto_sghiaccio");
  while(cycle.running())run(10); OK(T-a>12900&&T-a<13400,"arresto completo in 13 s"); bool any=false; for(auto&r:relays)any|=r.stato; OK(!any,"tutti i rele' spenti"); OK(servoPos==0,"vaschetta aperta"); run(100); OK(ui.screen==UI_SAFE,"puoi spegnere la macchina"); shot("spegni"); run(60000); OK(ui.screen==UI_SAFE,"il messaggio resta");
  puts("-- menu"); WiFi.up=true; run(100); press(ENC_SW,100); OK(ui.screen==UI_HOME&&!cycle.running(),"un tocco: torna alla schermata pronta, senza avviare");
  turn(1); OK(ui.screen==UI_MENU&&ui.selected==MENU_MEDIUM,"giro: menu su Medio"); shot("menu"); turn(1); OK(ui.selected==MENU_LARGE,"scatto avanti: Grande"); turn(-2); OK(ui.selected==MENU_SMALL,"due indietro: Piccolo"); turn(-3); OK(ui.selected==0,"non esce dalla lista"); turn(3); OK(ui.selected==MENU_NETWORK,"tre avanti: Rete"); press(ENC_SW,100); OK(ui.screen==UI_NET,"pagina rete"); shot("rete"); press(ENC_SW,100); turn(1); OK(ui.selected==MENU_BACK,"Indietro"); shot("menu_fondo"); press(ENC_SW,100); OK(ui.screen==UI_HOME,"torna");
  turn(1); run(20500); OK(ui.screen==UI_HOME,"il menu si chiude dopo 20 s"); turn(1); turn(-1); press(ENC_SW,100); OK(cycle.running()&&cycle.cfg.seconds[FREEZE]==60,"Piccolo avvia 60 s");
  puts("-- arresto richiesto in ogni fase");
  for(int ph:{OVERSHOOT_MOVE,OVERSHOOT,PREPARE,FILL,FREEZE,OPEN_TRAY,DEICE,CLOSE_TRAY}){ if(cycle.running()){handleStopAll();} run(61000); cycleFromPanel=true; cycle.start(FILL,T,compressorWait(),servoPos); applyCycle(); uint32_t lim=T+200000; while(cycle.phase!=ph&&T<lim)run(5); run(40); uint32_t b=T; cycle.requestFinish(T); applyCycle(); bool deice=false; while(cycle.running()&&T<lim){run(5);deice|=rel(7);} any=false; for(auto&r:relays)any|=r.stato; OK(cycle.finished&&deice&&!any&&servoPos==0,"fase %d: scaricato e spento in %.1f s",ph,(T-b)/1000.); }
  puts("-- attesa compressore: solo scarico"); run(500); cycleFromPanel=true; cycle.start(FILL,T,compressorWait(),servoPos); applyCycle(); run(1000); OK(cycle.phase==WAIT_COMP,"in attesa"); cycle.requestFinish(T); applyCycle(); bool c8=false; uint32_t b=T; while(cycle.running()){run(5);c8|=rel(8);} OK(cycle.finished&&!c8&&T-b<3100,"compressore mai acceso, fine in 3 s");
  puts("-- web e rete"); run(61000); OK(server.call("P/auto/quick",{{"seconds","60"},{"epoch",std::to_string(dispenseEpoch)}})==200,"avvio dal web"); run(8000); OK(ui.screen==UI_RUN,"il display segue il ciclo web"); WiFi.up=false; run(50); OK(!cycle.running(),"ciclo web: si ferma se cade la rete"); OK(ui.screen==UI_HOME,"display: pronta"); WiFi.up=true; run(61000);
  std::string ep=std::to_string(dispenseEpoch); OK(server.call("P/water",{{"action","start"},{"token","77"},{"epoch",ep}})==200&&rel(4),"acqua dal web"); run(200); PIN[BTN_WATER]=0; run(300); shot("occupata"); OK(panelNote!=nullptr,"tasto acqua mentre e' in uso: avviso"); PIN[BTN_WATER]=1; run(1200); OK(!rel(4),"timeout web di 1200 ms ancora valido");
  server.call("G/relay",{{"id","1"},{"state","1"}}); press(ENC_SW,100); OK(!cycle.running()&&panelNote,"rele' manuale acceso: avvio rifiutato con avviso"); shot("avviso"); server.call("G/stopall"); run(3000);
  PIN[BTN_WATER]=0; run(300); OK(server.call("G/relay",{{"id","5"},{"state","1"}})==409&&!rel(6),"vite manuale durante l'acqua: rifiutata"); PIN[BTN_WATER]=1; run(200); OK(server.call("G/relay",{{"id","5"},{"state","1"}})==200&&rel(6),"vite manuale da sola"); PIN[BTN_WATER]=0; run(300); OK(!rel(4),"acqua durante la vite manuale: rifiutata"); PIN[BTN_WATER]=1; server.call("G/stopall"); run(3000);
  puts("-- guasti"); PIN[BTN_WATER]=0; run(59000); OK(rel(4),"acqua ancora attiva a 59 s"); run(1500); OK(!rel(4),"tasto incollato: pompa spenta dopo 60 s"); PIN[BTN_WATER]=1; run(100);
  Wire.oled=false; run(500); press(ENC_SW,100); OK(cycle.running()&&!oledOK,"display scollegato: la macchina parte lo stesso"); Wire.oled=true; run(500); OK(oledOK,"display ricollegato: riparte da solo"); server.call("G/stopall"); run(300); OK(!cycle.running()&&ui.screen==UI_HOME,"arresto web immediato");
  // loop() completamente fermo: gira soltanto il task
  puts("-- loop() bloccato"); PIN[BTN_WATER]=0; run(500); OK(rel(4),"acqua accesa"); { auto soloTask=[](uint32_t ms){uint32_t e=T+ms;while(T<e){T++;pump();}}; soloTask(1000); PIN[BTN_WATER]=1; uint32_t r=T, worst=0; while(rel(4)&&T-r<5000)soloTask(1); OK(T-r<=40,"rilascio con loop() fermo: pompa spenta in %u ms",T-r);
    for(int k=0;k<200;k++){ PIN[BTN_WATER]=0; soloTask(100); PIN[BTN_WATER]=1; soloTask(k%10); r=T-(k%10); while(rel(4)&&T-r<5000)soloTask(1); if(T-r>worst)worst=T-r; soloTask(40+k%7);} OK(worst<=40,"caso peggiore su 200 prove: %u ms",worst);
    std::string e=std::to_string(dispenseEpoch); server.call("P/water",{{"action","start"},{"token","91"},{"epoch",e}}); r=T; while(rel(4)&&T-r<5000)soloTask(1); OK(T-r<=1212,"comando web interrotto, loop() fermo: spenta in %u ms",T-r); }
  // vicino all'azzeramento di millis()
  puts("-- azzeramento di millis()"); T=0xFFFFFFFFu-90000; tn=T; compressorOffAt=T-70000; ui.since=T; run(300); press(ENC_SW,100); OK(cycle.running(),"avvio"); run(120000); OK(cycle.phase==FREEZE,"attraversato lo zero, congelamento"); press(ENC_SW,1700); turn(1); press(ENC_SW,100); run(14000); OK(ui.screen==UI_SAFE,"arresto completato");
  printf("\n%s: %d errori\n",fails?"NON SUPERATO":"TUTTO SUPERATO",fails); return fails!=0;
}
