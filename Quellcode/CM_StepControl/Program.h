#pragma once
#include <stdint.h>
#include "PyramidSpeed.h"

// Minuten ab Mitternacht. Bit 0 ist Montag, Bit 6 Sonntag.
// Bei einem Zeitfenster über Mitternacht zählt der Tag des Starts.
struct TimeWindow {
  uint16_t start,stop;
  uint8_t days;
  bool enabled;
};
struct Program {
  TimeWindow motor,light;
  uint16_t wheel100;
  int8_t dir;
  uint8_t color; // 255 behält die Farbe des IR-Controllers bei
};

inline Program defaultProgram(){
  const TimeWindow window{16*60,22*60,127,false};
  return Program{window,window,PyramidSpeed::initial,1,255};
}

inline bool validProgram(const Program& p){
  const auto validWindow=[](const TimeWindow& w){
    return w.start<1440 && w.stop<1440 && w.start!=w.stop &&
           w.days>=1 && w.days<=127;
  };
  return validWindow(p.motor) && validWindow(p.light) &&
         PyramidSpeed::valid(p.wheel100) && (p.dir==-1 || p.dir==1) &&
         (p.color==255 || (p.color>=4 && p.color<=23));
}

inline bool sameProgram(const Program& a,const Program& b){
  const auto equal=[](const TimeWindow& x,const TimeWindow& y){
    return x.start==y.start && x.stop==y.stop &&
           x.days==y.days && x.enabled==y.enabled;
  };
  return equal(a.motor,b.motor) && equal(a.light,b.light) &&
         a.wheel100==b.wheel100 && a.dir==b.dir && a.color==b.color;
}
