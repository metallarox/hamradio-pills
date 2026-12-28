#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <cstdint>
#include <pty.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
extern "C" { void sim_init(int,int); void sim_run(uint32_t); void sim_serial(int); int sim_mask(); char*sim_inbuf(); int sim_http(); const char*sim_body(); static int fd; void hostFrame(uint32_t,const uint8_t*){} void hostCoil(uint32_t,int,int,int){} void hostSerial(int c){char x=c;if(write(fd,&x,1)<0){}} }
static uint32_t ms(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000u+t.tv_nsec/1000000;}
int main(int c,char**v){int s;char n[100];openpty(&fd,&s,n,0,0);termios t;tcgetattr(s,&t);cfmakeraw(&t);tcsetattr(s,TCSANOW,&t);fcntl(fd,F_SETFL,O_NONBLOCK);
 int ls=socket(AF_INET,SOCK_STREAM,0),o=1;setsockopt(ls,SOL_SOCKET,SO_REUSEADDR,&o,sizeof o);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(8055);a.sin_addr.s_addr=inet_addr("127.0.0.1");bind(ls,(sockaddr*)&a,sizeof a);listen(ls,5);fcntl(ls,F_SETFL,O_NONBLOCK);
 FILE*f=fopen(v[1],"w");fputs(n,f);fclose(f);uint32_t t0=ms();sim_init(atoi(v[2]),0);
 for(;;){char b[64];int k=read(fd,b,64);for(int i=0;i<k;i++)sim_serial(b[i]);sim_run(ms()-t0);
  int q=accept(ls,0,0);if(q>=0){fcntl(q,F_SETFL,0);std::string r;char z[2048];while(r.find("\r\n\r\n")==std::string::npos){int m=read(q,z,2048);if(m<=0)break;r.append(z,m);}size_t h=r.find("\r\n\r\n");size_t cl=0;auto p=r.find("Content-length: ");if(p==std::string::npos)p=r.find("Content-Length: ");if(p!=std::string::npos)cl=atoi(r.c_str()+p+16);while(h!=std::string::npos&&r.size()<h+4+cl){int m=read(q,z,2048);if(m<=0)break;r.append(z,m);}
   std::string body=r.substr(h+4),m=r.substr(0,r.find(' ')),u=r.substr(m.size()+1);u=u.substr(0,u.find(' '));for(auto&ch:body)if(ch=='&')ch='\n';std::string in=m+"\n"+u+"\n"+(r.find("tepatt: 1")!=std::string::npos||r.find("X-StepAtt: 1")!=std::string::npos||r.find("X-stepatt: 1")!=std::string::npos?"1":"")+"\n"+body+"\n";strcpy(sim_inbuf(),in.c_str());int code=sim_http();std::string bo=sim_body();std::string out="HTTP/1.1 "+std::to_string(code)+" X\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "+std::to_string(bo.size())+"\r\n\r\n"+bo;if(code)if(write(q,out.data(),out.size())<0){}close(q);}
  usleep(1000);}}
