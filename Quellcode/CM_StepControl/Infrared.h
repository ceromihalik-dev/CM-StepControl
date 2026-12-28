#pragma once
#include <Arduino.h>
#include <Esp.h>
#include <stdint.h>

// 44-Tasten-RGB-Box, NEC32. Hexdarstellung in der Reihenfolge auf der Leitung
// (erstes Bit ganz links, wie bei älteren IR-Fernbedienungstabellen).
// TX D8/GPIO15 aktiv HIGH über Transistor und IR-Diode, Bootpegel LOW.
// D7 wird für SCL verwendet. Nur Senden und manuelle Codes.
// Keine Leitungsverbindung zur 12-V-Box. Keine Nutzung der Motor-Timer.
// Referenz zur Reihenfolge https://github.com/oculus42/rgb-strip-remote
// Zeitbasis Microchip AN2933, Abschnitt 3, NEC-Protokoll.
class StepIR {
  static constexpr uint8_t tx=15;
  static constexpr uint32_t mask=1UL<<tx;
  static constexpr uint32_t period=(F_CPU+19000UL)/38000UL;
  static constexpr uint32_t highCycles=period/3;
  static constexpr uint32_t unit=(F_CPU/2000000UL)*1125UL;
  static_assert(F_CPU==80000000UL||F_CPU==160000000UL,"ESP8266 mit 80/160 MHz waehlen");
  bool sent_=false;
  uint32_t lastSent_=0;

  static inline __attribute__((always_inline)) void untilCycle(uint32_t target){
    while(int32_t(ESP.getCycleCount()-target)<0){}
  }
  // 38 kHz, ca. 1/3 Tastgrad. Bei Unterbrechungen entfallene Trägerimpulse
  // nicht nachholen. Die absoluten Flankenzeiten laufen mit dem CPU-Zähler.
  static uint32_t IRAM_ATTR mark(uint32_t ticks){
    uint32_t start=ESP.getCycleCount();
    uint32_t limit=start+ticks;
    for(uint32_t t=start;int32_t(limit-t)>=int32_t(highCycles);t+=period){
      untilCycle(t);
      if(int32_t(ESP.getCycleCount()-(t+highCycles))<0){
        GPOS=mask;
        untilCycle(t+highCycles);
        GPOC=mask;
      }
    }
    untilCycle(limit);
    return start;
  }
public:
  void begin(){
    GPOC=mask;
    pinMode(tx,OUTPUT);
    GPOC=mask;
  }
  static bool valid(uint32_t raw){
    return ((raw^(raw>>8))&255U)==255U;
  }
  // Profil 0 = RGB 44, Zeilen von links oben nach rechts unten, ID 0 bis 43.
  // Weitere Profile haben keine Standardwerte. 0 bedeutet nicht belegt.
  static uint32_t code(uint8_t profile,uint8_t id){
    static constexpr uint8_t commands[44]={
      0x3A,0xBA,0x82,0x02, 0x1A,0x9A,0xA2,0x22, 0x2A,0xAA,0x92,0x12,
      0x0A,0x8A,0xB2,0x32, 0x38,0xB8,0x78,0xF8, 0x18,0x98,0x58,0xD8,
      0x28,0xA8,0x68,0xE8, 0x08,0x88,0x48,0xC8, 0x30,0xB0,0x70,0xF0,
      0x10,0x90,0x50,0xD0, 0x20,0xA0,0x60,0xE0
    };
    if(profile!=0 || id>=44)return 0;
    uint32_t cmd=commands[id];
    return 0x00FF0000UL|(cmd<<8)|(cmd^255U);
  }
  bool send(uint32_t raw){
    if(!valid(raw))return false;
    uint32_t now=micros();
    if(sent_ && uint32_t(now-lastSent_)<110000UL)return false;
    yield();
    sent_=true;lastSent_=micros();
    // Ein vollständiger Rahmen, keine automatische Wiederholung der Powertaste.
    untilCycle(mark(16*unit)+24*unit);
    for(uint32_t bit=0x80000000UL;bit;bit>>=1){
      untilCycle(mark(unit)+((raw&bit)?4:2)*unit);
    }
    mark(unit);
    GPOC=mask;
    yield();
    return true;
  }
};
