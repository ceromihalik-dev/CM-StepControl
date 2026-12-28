#pragma once
#include <Arduino.h>
#include <Wire.h>

// VCC = 3,3 V. 2,2 kOhm von /OE nach 3,3 V, zusätzlich Gate-Pulldowns.
// D7/GPIO13 ist für SCL reserviert, D4/GPIO2 für die interne LED.
// Der Motor behält Timer1. Der PCA erzeugt beide PWM-Signale selbst.
class PyramidLight {
  static constexpr uint8_t address=0x40, prescale=5, mode1=0x20, mode2=0x04;
  uint32_t lastCheck=0;
  bool reg(uint8_t r,uint8_t v){
    Wire.beginTransmission(address);
    Wire.write(r); Wire.write(v);
    return Wire.endTransmission()==0;
  }
  bool match(uint8_t r,uint8_t v,uint8_t mask=255){
    Wire.beginTransmission(address);
    Wire.write(r);
    if(Wire.endTransmission(false)!=0 || Wire.requestFrom(address,uint8_t(1))!=1) return false;
    return (uint8_t(Wire.read())&mask)==v;
  }
  bool verified(){
    // RESTART in MODE1 kann sich selbst löschen.
    return match(0,mode1,0x7f) && match(1,mode2) && match(0xfe,prescale);
  }
  void channel(uint8_t percent){
    uint16_t off=(uint32_t(percent)*4096u+50u)/100u;
    Wire.write(uint8_t(0));
    Wire.write(uint8_t(percent==100?0x10:0));   // FULL ON
    Wire.write(uint8_t(off&255));
    Wire.write(uint8_t(percent==0?0x10:percent==100?0:(off>>8)));
  }
  bool writeBoth(uint8_t a,uint8_t b){
    // MODE2.OCH=0 übernimmt beide Kanäle gemeinsam beim STOP.
    Wire.beginTransmission(address);
    Wire.write(uint8_t(0x06)); channel(a); channel(b);
    return Wire.endTransmission()==0;
  }
  bool disable(){
    digitalWrite(D0,HIGH); connected=false;
    inside=candles=0;
    return false;
  }
public:
  bool connected=false, seen=false;
  uint8_t inside=0,candles=0;
  void inhibit(){
    digitalWrite(D0,HIGH);pinMode(D0,OUTPUT);disable();
  }
  bool begin(){
    inhibit();
    Wire.begin(D6,D7);
    Wire.setClock(100000);
    Wire.setClockStretchLimit(500);
    // Nur der eigens für die Beleuchtung reservierte PCA9685 ist zulässig.
    if(!reg(0,0x30)||!reg(0xfe,prescale)||!reg(1,mode2)||!reg(0,mode1))return false;
    delay(1); // mindestens 500 µs nach dem Aufwecken
    if(!verified()||!reg(0xfd,0x10)||!writeBoth(0,0))return false;
    connected=seen=true;
    lastCheck=millis();
    return true; // /OE bleibt HIGH bis zum ersten Lichtbefehl
  }
  bool set(uint8_t a,uint8_t b){
    if(a>100||b>100)return false;
    if(!a&&!b)digitalWrite(D0,HIGH);
    if(!connected || !verified() || !writeBoth(a,b))return disable();
    inside=a; candles=b; lastCheck=millis();
    digitalWrite(D0,(a||b)?LOW:HIGH);
    return true;
  }
  void service(){
    if(!connected || uint32_t(millis()-lastCheck)<2000)return;
    lastCheck=millis();
    if(!verified())disable();
  }
};
