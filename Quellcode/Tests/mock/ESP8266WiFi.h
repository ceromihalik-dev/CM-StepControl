#pragma once
#include "Arduino.h"
constexpr int WIFI_AP=2,WIFI_STA=1,WIFI_AP_STA=3,WL_CONNECTED=3;
struct MockNetwork {
  IPAddress station,mask,soft;
  int mode=0,clients=0,staTries=0,apTries=0;
  bool apFails=false,connected=false,save=true,reconnect=true;
  String key,ssid,psk,apname;
  void persistent(bool x){save=x;}
  int getMode(){return mode;}
  void setAutoReconnect(bool x){reconnect=x;}
  bool enableSTA(bool x){if(x)mode|=WIFI_STA;else{mode&=~WIFI_STA;connected=false;}return true;}
  bool enableAP(bool x){if(x)mode|=WIFI_AP;else{mode&=~WIFI_AP;clients=0;}return true;}
  void disconnect(bool off,bool erase){assert(!save);if(erase){ssid.clear();psk.clear();}connected=false;if(off)enableSTA(false);}
  void hostname(const char* h){assert((mode&WIFI_STA)&&String(h)=="cm-stepcontrol");}
  void begin(const char* s,const char* pw){
    assert(!save&&!reconnect&&(mode&WIFI_STA));ssid=s;psk=pw;
    assert(ssid.size()&&ssid.size()<=32&&psk.size()>=8&&psk.size()<=63);
    ++staTries;
  }
  bool softAP(const char*n,const char*k,int ch,bool hidden,int count){
    apname=n;assert(!save&&!apname.empty()&&apname.size()<=32&&!hidden&&count==1);
    assert(ch==(connected?11:6));
    ++apTries;enableAP(true);key=k;assert(key.empty()||(key.size()>=8&&key.size()<=63));return !apFails;
  }
  bool softAPConfig(IPAddress i,IPAddress g,IPAddress m){
    assert(i==g&&i==IPAddress(192,168,4,1)&&m==IPAddress(255,255,255,0));soft=i;return true;
  }
  int softAPgetStationNum(){return clients;}
  IPAddress softAPIP(){return soft;}
  int status(){return connected?WL_CONNECTED:0;}
  int channel(){return 11;}
  IPAddress localIP(){return station;}
  IPAddress subnetMask(){return mask;}
  void join(IPAddress a=IPAddress(192,168,178,42),IPAddress m=IPAddress(255,255,255,0)){
    connected=true;station=a;mask=m;
  }
};
inline MockNetwork WiFi;
