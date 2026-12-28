#pragma once
#include <Arduino.h>
#include <sigma_delta.h>

// D4 ist aktiv LOW. Der Motor belegt Timer1 exklusiv. Der Sigma-Delta-
// Ausgang des ESP8266 dimmt die LED ohne zusätzlichen Timer und ohne ISR.
namespace StatusLed {
static_assert(D4==2 && D7==13 && D6==12,"Nur NodeMCU mit D4=GPIO2 und D7=GPIO13");
static uint8_t current=0;
enum Mode : uint8_t { Ready, Running, Joining, Error, Upload };
static Mode mode=Ready;
static uint32_t since=0;
inline void begin(){
  digitalWrite(D4,HIGH);
  pinMode(D4,OUTPUT);
  digitalWrite(D4,HIGH);
  sigmaDeltaDetachPin(D4);
  sigmaDeltaSetup(0,2000);
  current=0;
  mode=Ready; since=millis();
}
inline void brightness(uint8_t value){
  if(value==current)return;
  if(value>0 && value<100){
    // Bitdichte HIGH ist das Komplement zur Einschaltdauer der LED.
    sigmaDeltaWrite(0,uint8_t(256u-(256u*value+50u)/100u));
    if(!current || current==100)sigmaDeltaAttachPin(D4);
  }else{
    // Aus und volle Helligkeit sind konstante Pegel, keine Restimpulse.
    digitalWrite(D4,value?LOW:HIGH);
    sigmaDeltaDetachPin(D4);
  }
  current=value;
}
inline bool illuminated(Mode m,uint32_t t){
  switch(m){
    case Upload: return true;
    case Error: return t%3000<600 && t%200<90;
    case Joining: return t%250<125;
    case Running: return t%1200<600;
    default: return t%3000<95;
  }
}
inline void service(Mode next,bool enabled,uint8_t pct){
  const uint32_t now=millis();
  if(next!=mode){mode=next;since=now;}
  brightness(enabled && pct<=100 && illuminated(mode,now-since)?pct:0);
}
}
