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
constexpr uint32_t rampAccel=400;  // STEP-Impulse/s²
// Feine Anfahrrampe bei niedrigen Drehzahlen. Ab 384 Schritten acht,
// ab 3200 Schritten 32 Schritte je Tabelleneintrag. Ab ca. 30 U/min
// steigt die Beschleunigung auf 1600 STEP/s². Die ISR liest nur RAM.
constexpr uint16_t rampBase=384, rampMid=3200, rampLength=15200;
constexpr uint16_t midIndex=rampBase+(rampMid-rampBase)/8;
constexpr uint16_t rampEntries=midIndex+1+(rampLength-rampMid)/32;
constexpr uint32_t equivalent(uint32_t n){return n<=rampMid?n:rampMid+(n-rampMid)*4;}
static_assert(equivalent(rampLength)*2ULL*rampAccel*3600ULL>=uint64_t(PyramidSpeed::maxMotor)*PyramidSpeed::maxMotor*stepsPerTurn*stepsPerTurn,
              "Anfahrrampe fuer Motorgrenze zu kurz");
enum Reason : uint8_t { READY, MOTION, COMPLETE, MANUAL, LOST, COUNTDOWN, BUTTON };
inline uint32_t period(uint16_t wheel100,const PyramidSpeed::Gear& g=PyramidSpeed::Gear{}) {
  // 60 s × 1e6 × 100 / 3200 = 1875000. Erst zum Schluss auf µs runden.
  const uint32_t divisor=PyramidSpeed::num(g)*wheel100;
  if(!divisor || !g.limit)return 0;
  const uint32_t us=uint32_t((1875000ULL*PyramidSpeed::den(g)+divisor/2)/divisor);
  const uint32_t floorUs=(18750U+g.limit-1)/g.limit;
  return us<floorUs?floorUs:us;
}
inline uint32_t toSteps(uint16_t deg) {
  return (stepsPerTurn*deg+180U)/360U;
}
struct Motor {
  volatile uint32_t key=1, lastUs=0, total=0, done=0, setUs=0, actualUs=0;
  volatile uint16_t speed=PyramidSpeed::initial;
  volatile uint8_t why=READY;
  volatile uint32_t delayLeft=0;
  PyramidSpeed::Gear gear{};
  volatile int8_t dir=0;
  volatile bool active=false, freeRun=false;
  volatile uint16_t level=0, ramp[rampEntries]{};

  volatile bool uln=false;
  volatile uint8_t phase=0;
  volatile uint32_t masks[8]={A,A|B,B,B|C,C,C|D,D,D|A};
  uint32_t intervalFor(uint16_t speedValue) const {
    return uln ? ulnPeriod(speedValue) : period(speedValue,gear);
  }
  uint32_t IRAM_ATTR rampUs(uint16_t n) const {
    const uint16_t idx=n<=rampBase?n:n<=rampMid?rampBase+((n-rampBase)>>3):midIndex+((n-rampMid)>>5);
    return ramp[idx];
  }
  void prepare(bool fourWire=false,const PyramidSpeed::Gear& g=PyramidSpeed::Gear{}) {
    gear=g;
    uln=fourWire;
    phase=0;
    // v² = v0² + 2as. Einmal im Hauptprogramm rechnen. Die ISR liest nur RAM.
    const float v0=1000000.0f/(uln?ulnPeriod(PyramidSpeed::minimum):period(PyramidSpeed::minimum));
    for(uint16_t i=0;i<rampEntries;i++){
      const uint32_t n=equivalent(i<=rampBase?i:i<=midIndex?rampBase+8*(i-rampBase):rampMid+32*(i-midIndex));
      ramp[i]=uint16_t(0.5f+1000000.0f/sqrtf(v0*v0+2.0f*rampAccel*n));
    }
  }
  void IRAM_ATTR halt(uint8_t reason) {
    ++key;
    if (!key) ++key;
    active=false;
    why=reason;
  }
  bool start(uint32_t token, int direction, int wheel100, int angle, uint32_t now, bool autonomous) {
    if (active || token!=key || (direction!=1 && direction!=-1)
      || !PyramidSpeed::valid(wheel100,gear,uln) || angle<0 || angle>3600 || !ramp[0]) return false;
    ++key;
    if (!key) ++key;
    freeRun=autonomous;
    total=uln?(halfSteps*angle+180u)/360u:toSteps(angle);
    done=0;
    dir=direction;
    speed=wheel100;
    setUs=intervalFor(wheel100);
    level=0;
    delayLeft=0;
    actualUs=setUs>ramp[0]?setUs:ramp[0];
    lastUs=now;
    why=MOTION;
    active=true;
    return true;
  }
  bool keep(uint32_t token, int wheel100, uint32_t now, bool autonomous) {
    if (!active || token!=key || !PyramidSpeed::valid(wheel100,gear,uln) || freeRun!=autonomous || (!freeRun && uint32_t(now-lastUs)>=timeoutUs)) return false;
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
      t=t>ramp[0]?ramp[0]:rampUs(++n);
      if(t<target)t=target;
    } else if(t<target) {
      t=n?rampUs(--n):target;
      if(t>target)t=target;
    }
    // Bei Zielfahrt nur so weit beschleunigen, wie das Reststück erlaubt.
    if(total && total-done<n) {
      n=uint16_t(total-done);
      if(t<rampUs(n))t=rampUs(n);
    }
    level=n;
    actualUs=t;
    return t;
  }
};
}
