#pragma once
#include <stdint.h>

// 28BYJ-48, Aufdruck DC 5 V, ULN2003AN. Nur für Motoren ohne gefährliche Last.
// Die ISR verwendet ausschließlich RAM und direkt ausführbaren Code.
namespace Step {
constexpr uint32_t A = 1U << 5, B = 1U << 4, C = 1U << 14, D = 1U << 12;
constexpr uint32_t all = A | B | C | D;
constexpr uint32_t stepsPerTurn = 4096;
constexpr uint32_t timeoutUs = 1600000;
constexpr uint32_t loadUs = 45000;
constexpr uint32_t startUs = 4900;
enum Reason : uint8_t { READY, MOTION, COMPLETE, MANUAL, LOST, COUNTDOWN, BUTTON };
inline uint32_t period(uint8_t rpm) {
  return 60000000UL / (stepsPerTurn * rpm);
}
inline uint32_t toSteps(uint16_t deg) {
  return (stepsPerTurn * deg + 180U) / 360U;
}
struct Motor {
  volatile uint32_t key=1, lastUs=0, total=0, done=0, setUs=0, actualUs=0;
  volatile uint8_t phase=0, speed=3, why=READY;
  volatile int8_t dir=0;
  volatile bool active=false, freeRun=false;
  // Bitmasken müssen für den Interrupt im RAM bleiben.
  volatile uint32_t masks[8]={A,A|B,B,B|C,C,C|D,D,D|A};

  void IRAM_ATTR halt(uint8_t reason) {
    ++key;
    if (!key) ++key;
    active=false;
    why=reason;
  }
  bool start(uint32_t token, int direction, int rpm, int angle, uint32_t now, bool autonomous) {
    if (active || token!=key || (direction!=1 && direction!=-1)
      || rpm<1 || rpm>8 || angle<0 || angle>3600) return false;
    ++key;
    if (!key) ++key;
    freeRun=autonomous;
    total=toSteps(angle);
    done=0;
    dir=direction;
    speed=rpm;
    setUs=period(rpm);
    actualUs=setUs>startUs ? setUs : startUs;
    lastUs=now;
    why=MOTION;
    active=true;
    return true;
  }
  bool keep(uint32_t token, int rpm, uint32_t now, bool autonomous) {
    if (!active || token!=key || rpm<1 || rpm>8 || freeRun!=autonomous || (!freeRun && uint32_t(now-lastUs)>=timeoutUs)) return false;
    speed=rpm;
    setUs=period(rpm);
    lastUs=now;
    return true;
  }
  // Ein Aufruf pro Halbschritt. Nach dem letzten folgt die Freigabe.
  uint32_t IRAM_ATTR tick(uint32_t now) {
    if (!active) return 0;
    if (!freeRun && uint32_t(now-lastUs) >= timeoutUs) {halt(LOST);return 0;}
    if (total && done>=total) {halt(COMPLETE);return 0;}
    phase=(phase+dir+8)&7;
    ++done;
    uint32_t t=actualUs, target=setUs;
    const uint32_t acceleration=t>5000 ? 320 : 52;
    if(t>target) t-=(t-target>acceleration ? acceleration : t-target);
    if(t<target) t+=(target-t>80 ? 80 : target-t);
    actualUs=t;
    return t;
  }
};
}
