#pragma once
#include <stdint.h>
#include <math.h>
#include "PyramidSpeed.h"

// TMC2209 im Standalone-Betrieb, 1,8°-Motor und extern gewählte 1/16-Schritte.
// ULN2003: 28BYJ-48 an IN1..4. Wie in 1.4.0 mit 4096 nominellen Halbschritten.
// Kein UART, keine Rückmeldung über Läuferposition oder Riemenschlupf.
namespace Step {
constexpr uint32_t stepMask=1U<<5, dirMask=1U<<4, disableMask=1U<<14;
constexpr uint32_t stepsPerTurn=200U*16;
constexpr uint32_t A=stepMask,B=dirMask,C=disableMask,D=1U<<12;
constexpr uint32_t all=A|B|C|D, halfSteps=4096;
inline uint32_t ulnPeriod(uint32_t speed){
  // speed/25 ist die Drehzahl an der Getriebewelle des 28BYJ-48.
  const uint32_t denominator=halfSteps*speed;
  return denominator ? (1500000000U+denominator/2)/denominator : 0;
}
constexpr uint32_t timeoutUs=1600000, loadUs=45000;
constexpr uint16_t rampLength=384;  // Auch 4096 Halbschritte bei 8 U/min erreichen.
constexpr uint32_t rampAccel=400;  // STEP-Impulse/s²
enum Reason : uint8_t { READY, MOTION, COMPLETE, MANUAL, LOST, COUNTDOWN, BUTTON };
inline uint32_t period(uint8_t wheel100) {
  // 60 s × 1e6 × 100 × 296 / (3200 × 1183 × wheel100).
  // Der konstante Zähler passt nach Kürzen in 32 Bit. Kein Float in der ISR.
  constexpr uint32_t numerator=60000000ULL*100*PyramidSpeed::drive/stepsPerTurn;
  static_assert(uint64_t(numerator)*stepsPerTurn==60000000ULL*100*PyramidSpeed::drive,"STEP scaling");
  const uint32_t denominator=PyramidSpeed::driven*wheel100;
  return denominator ? (numerator+denominator/2)/denominator : 0;
}
inline uint32_t toSteps(uint16_t deg) {
  return (stepsPerTurn*deg+180U)/360U;
}
struct Motor {
  volatile uint32_t key=1, lastUs=0, total=0, done=0, setUs=0, actualUs=0;
  volatile uint8_t speed=PyramidSpeed::initial, why=READY;
  volatile int8_t dir=0;
  volatile bool active=false, freeRun=false;
  volatile uint16_t level=0, ramp[rampLength+1]{};

  volatile bool uln=false;
  volatile uint8_t phase=0;
  volatile uint32_t masks[8]={A,A|B,B,B|C,C,C|D,D,D|A};
  uint32_t intervalFor(uint8_t speedValue) const {
    return uln ? ulnPeriod(speedValue) : period(speedValue);
  }
  void prepare(bool fourWire=false) {
    uln=fourWire;
    phase=0;
    // v² = v0² + 2as. Einmal im Hauptprogramm rechnen. Die ISR liest nur RAM.
    const float v0=1000000.0f/intervalFor(PyramidSpeed::minimum);
    for(uint16_t n=0;n<=rampLength;n++)
      ramp[n]=uint16_t(0.5f+1000000.0f/sqrtf(v0*v0+2.0f*rampAccel*n));
  }
  void IRAM_ATTR halt(uint8_t reason) {
    ++key;
    if (!key) ++key;
    active=false;
    why=reason;
  }
  bool start(uint32_t token, int direction, int wheel100, int angle, uint32_t now, bool autonomous) {
    if (active || token!=key || (direction!=1 && direction!=-1)
      || !PyramidSpeed::valid(wheel100) || angle<0 || angle>3600 || !ramp[0]) return false;
    ++key;
    if (!key) ++key;
    freeRun=autonomous;
    total=uln?(halfSteps*angle+180u)/360u:toSteps(angle);
    done=0;
    dir=direction;
    speed=wheel100;
    setUs=intervalFor(wheel100);
    level=0;
    actualUs=ramp[0];
    lastUs=now;
    why=MOTION;
    active=true;
    return true;
  }
  bool keep(uint32_t token, int wheel100, uint32_t now, bool autonomous) {
    if (!active || token!=key || !PyramidSpeed::valid(wheel100) || freeRun!=autonomous || (!freeRun && uint32_t(now-lastUs)>=timeoutUs)) return false;
    speed=wheel100;
    setUs=intervalFor(wheel100);
    lastUs=now;
    return true;
  }
  // Genau ein STEP oder Halbschritt pro Rückgabe >0. Abbruch und Verbindungsverlust haben
  // Vorrang vor den Rampen. Der letzte Schritt erhält eine volle Haltezeit.
  uint32_t IRAM_ATTR tick(uint32_t now) {
    if (!active) return 0;
    if (!freeRun && uint32_t(now-lastUs)>=timeoutUs) {halt(LOST);return 0;}
    if (total && done>=total) {halt(COMPLETE);return 0;}
    if(uln)phase=(phase+dir+8)&7;
    ++done;
    uint16_t n=level;
    uint32_t t=actualUs, target=setUs;
    if(t>target && n<rampLength) {
      t=ramp[++n];
      if(t<target)t=target;
    } else if(t<target && n) {
      t=ramp[--n];
      if(t>target)t=target;
    }
    // Bei Zielfahrt nur so weit beschleunigen, wie das Reststück erlaubt.
    if(total && total-done<n) {
      n=uint16_t(total-done);
      if(t<ramp[n])t=ramp[n];
    }
    level=n;
    actualUs=t;
    return t;
  }
};
}
