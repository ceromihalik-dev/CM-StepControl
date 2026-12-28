#pragma once
#include <Arduino.h>
#include <array>
struct MockWire {
  bool present=true;
  uint8_t which=0;uint8_t raw[256]={};
  unsigned at=0,xfer=0;
  void begin(int a,int b){assert(a==12&&b==13);}
  void setClock(int rate){assert(rate==100000);}
  void setClockStretchLimit(int amt){assert(amt<=1000);}
  void beginTransmission(uint8_t ad){assert(ad==64);at=0;}
  void write(uint8_t b){
    if(at++==0){which=b;return;}
    if(present)raw[which++]=b;
  }
  int endTransmission(bool stop=true){++xfer;return present?0:2;}
  int requestFrom(uint8_t ad,uint8_t count){assert(ad==64&&count==1);return present?1:0;}
  int read(){return raw[which];}
} Wire;
