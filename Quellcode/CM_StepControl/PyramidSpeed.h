#pragma once
#include <stdint.h>

// Sollwert in Hundertstel U/min an der Pyramide, in Schritten zu 0,05.
// Beim ULN2003 bleibt die bisherige Skala (Motor-U/min mal 25) erhalten.
namespace PyramidSpeed {
constexpr uint32_t drive=296, driven=1183, minimum=25, maximum=200, increment=5;
constexpr uint8_t initial=100;
constexpr uint8_t maxMotor=120;
struct Gear {
  uint16_t motor10=drive, wheel10=driven, ratio1000=4000;
  uint8_t mode=0, limit=8;
};
// Motorumdrehungen je Pyramidenumdrehung, immer als exakter Bruch.
// 0 = bisherige Scheiben, 1 = Verhältnis, 2 = Wirkdurchmesser in Zehntel mm.
inline uint32_t num(const Gear& g){return g.mode==1?g.ratio1000:g.mode==2?g.wheel10:driven;}
inline uint32_t den(const Gear& g){return g.mode==1?1000:g.mode==2?g.motor10:drive;}
inline bool sameGear(const Gear& a,const Gear& b){
  return a.mode==b.mode && a.limit==b.limit && a.motor10==b.motor10 &&
         a.wheel10==b.wheel10 && a.ratio1000==b.ratio1000;
}
inline bool validGear(const Gear& g){
  return g.mode<=2 && g.limit>=1 && g.limit<=maxMotor &&
         g.motor10>=10 && g.motor10<=10000 && g.wheel10>=10 && g.wheel10<=10000 &&
         g.ratio1000>=250 && g.ratio1000<=30000 &&
         num(g)*4>=den(g) && num(g)<=30*den(g) && uint32_t(g.limit)*100*den(g)>=minimum*num(g);
}
inline uint16_t top(const Gear& g,bool uln){
  if(uln)return maximum;
  if(!validGear(g))return 0;
  const uint32_t n=uint32_t(g.limit)*100*den(g)/num(g);
  return uint16_t(n/increment*increment);
}
constexpr bool valid(uint32_t x){return x>=minimum && x<=maxMotor*400U && x%increment==0;}
constexpr bool validLegacy(uint32_t x){return valid(x) && x<=maximum;}
inline bool valid(uint32_t x,const Gear& g,bool uln){return valid(x) && x<=top(g,uln);}
constexpr uint8_t fromMotor(uint32_t n){return n>=1 && n<=8 ? n*25 : 0;}
constexpr uint8_t legacyLevel(uint32_t x){return x>=200?8:(x+12)/25;}
}
