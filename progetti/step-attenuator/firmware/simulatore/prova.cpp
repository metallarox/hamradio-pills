#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>
#include <cstdlib>
extern "C" { void sim_init(int,int); void sim_run(uint32_t); uint32_t sim_now(); void sim_knob(int); void sim_button(int); void sim_rf(int); void sim_volts(float); int sim_mask(); int sim_faults(); int sim_radio(); void sim_serial(int); char*sim_inbuf(); int sim_http(); const char*sim_body();
struct C{uint32_t t;int m,s,i;}; static std::vector<C> coils; static std::string ser; static uint8_t fb[1024]; static int frames;
void hostFrame(uint32_t,const uint8_t*p){memcpy(fb,p,1024);frames++;} void hostCoil(uint32_t t,int m,int s,int i){coils.push_back({t,m,s,i});} void hostSerial(int c){ser+=(char)c;} }
static const int DB[8]={1,2,4,4,10,20,40,40}; int db(int m){int s=0;for(int i=0;i<8;i++)if(m>>i&1)s+=DB[i];return s;}
void run(int ms){sim_run(sim_now()+ms);} std::string cmd(const char*c){ser="";for(;*c;c++)sim_serial(*c);sim_serial('\n');run(20);while(ser.size()&&(ser.back()=='\n'||ser.back()=='\r'))ser.pop_back();return ser;}
void turn(int n){for(int i=0;i<abs(n);i++)sim_knob(n>0?1:-1);run(abs(n)*8+60);} void press(int ms=80){sim_button(1);run(ms);sim_button(0);run(60);}
int http(const char*m,const char*u,const char*h,const char*b){sprintf(sim_inbuf(),"%s\n%s\n%s\n%s",m,u,h,b);return sim_http();}
void show(const char*f){FILE*o=fopen(f,"wb");fprintf(o,"P5\n128 64\n255\n");for(int y=0;y<64;y++)for(int x=0;x<128;x++)fputc(fb[(y/8)*128+x]>>(y%8)&1?255:0,o);fclose(o);}
#define OK(c) do{if(!(c)){printf("ERRORE riga %d: %s  (att=%d ser=%s)\n",__LINE__,#c,db(sim_mask()),ser.c_str());bad++;}else good++;}while(0)
int main(){int bad=0,good=0; sim_init(1,0x00); OK(db(sim_mask())==121); OK(sim_radio()==0); run(500); show("/tmp/o_121.pgm");
 OK(cmd("*IDN?").find("IV3HGA")==0); OK(cmd("ATT?")=="121");
 coils.clear(); turn(-3); OK(db(sim_mask())==121); show("/tmp/o_sel.pgm"); press(); OK(db(sim_mask())==118); OK(cmd("ATT?")=="118");
 press(900); turn(-5); show("/tmp/o_step10.pgm"); press(); OK(db(sim_mask())==68); press(900);
 turn(4); run(21000); OK(cmd("ATT?")=="68"); press(); OK(db(sim_mask())==68);
 press(900); turn(-9); press(); OK(db(sim_mask())==68); show("/tmp/o_zero.pgm"); turn(1); press(); OK(db(sim_mask())==68);
 turn(-9); press(); run(9000); OK(db(sim_mask())==68); press(); OK(db(sim_mask())==68);
 turn(-9); press(); press(); OK(db(sim_mask())==0); show("/tmp/o_0.pgm"); press(900);
 OK(cmd("ATT 37")=="OK"); OK(db(sim_mask())==37); OK(cmd("ATT 0").find("ERR")==0); OK(db(sim_mask())==37); OK(cmd("ATT 0 CONFIRM")=="OK"); OK(db(sim_mask())==0); OK(cmd("ATT 122").find("ERR")==0);
 int prev=0;for(int k=0;k<3000;k++){int v=rand()%121+1;char b[32];sprintf(b,"ATT %d",v);coils.clear();OK(cmd(b)=="OK");OK(db(sim_mask())==v);int lo=prev<v?prev:v;for(auto&c:coils)OK(db(c.m)>=lo);prev=v;}
 OK(cmd("TEST 3")=="OK"||(run(1000),ser.find("OK")!=std::string::npos)); OK(db(sim_mask())==prev);
 OK(cmd("PULSE 20")=="OK"); OK(cmd("ATT 50")=="OK"); OK(db(sim_mask())==50); OK(cmd("PULSE 5").find("ERR")==0); cmd("PULSE 40");
 sim_volts(3); run(1200); show("/tmp/o_no24.pgm"); OK(cmd("ATT 10").find("ERR")==0); OK(db(sim_mask())==50); sim_volts(24.1); run(1200); OK(cmd("ATT 10")=="OK"); OK(db(sim_mask())==10);
 OK(http("GET","/api/state","","")==0); sim_rf(0); run(600); OK(sim_radio()==1); OK(db(sim_mask())==10); show("/tmp/o_ap.pgm");
 OK(http("GET","/api/state","","")==200); OK(strstr(sim_body(),"\"att\":10")); OK(http("GET","/","","")==200); OK(http("POST","/api/set","","att=20\n")==403); OK(http("POST","/api/set","1","att=20\nconfirm=0\n")==200); OK(db(sim_mask())==20);
 OK(http("POST","/api/set","1","att=0\nconfirm=0\n")==409); OK(db(sim_mask())==20); OK(http("POST","/api/set","1","att=0\nconfirm=1\n")==200); OK(db(sim_mask())==0);
 OK(http("POST","/api/wifi","1","ssid=laboratorio\npass=12345678\n")==200); run(3000); show("/tmp/o_wifi.pgm"); OK(cmd("WIFI?").find("192.168.1.57")!=std::string::npos);
 cmd("ATT 25"); sim_rf(1); run(600); OK(sim_radio()==0); OK(db(sim_mask())==25); OK(http("GET","/api/state","","")==0); sim_rf(0); run(4000); OK(http("GET","/api/state","","")==200);
 OK(cmd("INV 5 1")=="OK"); OK((sim_mask()>>4&1)!=(25>=10&&1)|| db(sim_mask())!=25); cmd("INV 5 0"); OK(db(sim_mask())==25);
 OK(sim_faults()==0); printf("%d prove superate, %d errori, impulsi anomali %d, schermate %d\n",good,bad,sim_faults(),frames); return bad;}
