#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <functional>
#include <cassert>
#include <cstdio>
#define PROGMEM
#define IRAM_ATTR
#define PSTR(x) x
#define F(x) x
using String=std::string;
constexpr int D0=16,D4=2,D1=5, D2=4,D5=14,D6=12,INPUT=0,LOW=0,OUTPUT=1,TIM_DIV16=16,TIM_EDGE=1,TIM_SINGLE=0,DIGEST_AUTH=1,INPUT_PULLUP=2,HIGH=1,LED_BUILTIN=2,REASON_DEFAULT_RST=0,HTTP_GET=1,HTTP_POST=2;
bool fourWireMock=false;
uint32_t signals=0,lightMarks=0, edges=0;
int pinModes[17]{};int oeLevel=-1, d4Level=-1;
struct Port{
 bool set;
 void operator=(uint32_t mask){
   if(set&&(mask&(1u<<15))) ++lightMarks;
   if(!fourWireMock && set && (mask&(1u<<D1))){
     assert(!(signals&((1u<<D1)|(1u<<D5))));
     ++edges;
   }
   if(set) signals|=mask;else signals&=~mask;
 }
}GPOS{true},GPOC{false};
uint64_t clockUs=0,nextDue=0;
uint32_t micros(){return clockUs;}
uint32_t millis(){return clockUs/1000;}
void increment(uint64_t delta);
void timer1_disable(){nextDue=0;}
void timer1_write(uint32_t t){nextDue=clockUs+t/5;}
void timer1_isr_init(){}
void timer1_attachInterrupt(void (*)()){}
void timer1_enable(int,int,int){}
void delay(int){}
void yield(){}
void digitalWrite(int p,int value){
 if(p==D0)oeLevel=value;
 if(p==D4)d4Level=value;
 if(p==D5 || p==D1 || p==D2 || p==D6){
    if(value)GPOS=1u<<p;else GPOC=1u<<p;
 }
}
void pinMode(int p,int mode){if(p==D5 && mode==OUTPUT)fourWireMock=!(signals&(1U<<D5));
 if(p==D5 && mode==INPUT)fourWireMock=false;
 pinModes[p]=mode;}
uint32_t os_random(){return 31337;}
namespace esp8266{struct InterruptLock{InterruptLock(){};};}
struct {void begin(int){} void println(const char*){}} Serial;

struct IPAddress {
  uint32_t addr=0;
  IPAddress()=default;
  IPAddress(uint32_t n):addr(n){}
  IPAddress(uint8_t a,uint8_t b,uint8_t c,uint8_t d):addr((a<<24)|(b<<16)|(c<<8)|d){}
  bool isSet()const{return addr!=0;}
  uint32_t v4()const{return addr;}
  bool operator==(IPAddress other)const{return addr==other.addr;}
  uint8_t operator[](int i)const{return addr>>(24-i*8);}
  String toString()const{return std::to_string((*this)[0])+"."+std::to_string((*this)[1])+"."+std::to_string((*this)[2])+"."+std::to_string((*this)[3]);}
};
uint32_t GPI=1;
struct ESP8266WebServer{
 bool home=false,auth=false;
 ESP8266WebServer& client(){return *this;}
 IPAddress localIP(){return home?IPAddress(192,168,178,42):IPAddress(192,168,4,1);}
 IPAddress remoteIP(){return home?IPAddress(192,168,178,71):IPAddress(192,168,4,2);}
 bool authenticate(const char* u,const char*){return auth&&String(u)=="admin";}
 void requestAuthentication(int,const char*,const char*){status=401;}

 ESP8266WebServer(int){}
 std::map<std::string,std::string> vals; int status=0;
 String response="",host="192.168.4.1",xstep="1";
 bool hasArg(const String& key) const {return vals.count(key)!=0;}
 const String& arg(const String& key){return vals[key];}
 String hostHeader(){return host;}
 String header(const char* n){return String(n)=="Authorization"?String("Digest mock"):xstep;}
 void sendHeader(const char*,const char*){}
 void send(int n,const char*,const String& s){status=n;response=s;}
 void send_P(int n,const char*,const String& s){status=n;response=s;}
 void collectHeaders(const char*){}
 void on(const char*,int,std::function<void()>){} void onNotFound(std::function<void()>){}
 void begin(){} void handleClient(){}
};

#define F_CPU 80000000UL
constexpr int D7=13,D8=15,FALLING=2;
inline void(*isr)(void*)=nullptr;
inline void* isrObj=nullptr;
inline void attachInterruptArg(uint8_t,void(*fn)(void*),void*ptr,int){isr=fn;isrObj=ptr;}
inline void detachInterrupt(uint8_t){isr=nullptr;}
