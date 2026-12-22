#pragma once
#include "Arduino.h"
#include <map>
enum{HTTP_GET,HTTP_POST}; enum{UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED};
struct HTTPUpload{int status;uint8_t buf[1];size_t currentSize,totalSize;};
struct WebServer{ std::map<std::string,std::function<void()>> h; std::map<std::string,std::string> a; int code=0; std::string body; HTTPUpload u;
 WebServer(int){} void on(const char*p,int m,std::function<void()>f){h[(m?"P":"G")+std::string(p)]=f;} void on(const char*p,int m,std::function<void()>f,std::function<void()>){h[(m?"P":"G")+std::string(p)]=f;}
 bool hasArg(const char*n){return a.count(n);} String arg(const char*n){return a.count(n)?a[n]:std::string();} void send(int c,const char*,const String&b){code=c;body=b.s;} void send_P(int c,const char*,const char*){code=c;} void sendHeader(const char*,const char*){}
 void onNotFound(std::function<void()>){} void begin(){} void handleClient(){} HTTPUpload&upload(){return u;}
 int call(const char*k,std::map<std::string,std::string>q={}){a=q;code=0;h.at(k)();return code;} };
