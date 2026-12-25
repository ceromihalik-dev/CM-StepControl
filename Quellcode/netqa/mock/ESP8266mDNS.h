#pragma once
#include "Arduino.h"
struct MockMdns {
  int starts=0,services=0,updates=0;
  bool fail=false;
  bool begin(const char* x){assert(String(x)=="cm-stepcontrol");++starts;return !fail;}
  void addService(const char* s,const char*p,int port){assert(String(s)=="http"&&String(p)=="tcp"&&port==80);++services;}
  void update(){++updates;}
};
inline MockMdns MDNS;
