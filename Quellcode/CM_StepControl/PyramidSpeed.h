#pragma once
#include <stdint.h>

// Sollwert der Hauptwelle in Hundertstel U/min, 25...200 in 5er-Schritten.
// Wirkdurchmesser der Scheiben in Zehntel mm (Außen-Ø 31,3 und 120 mm).
namespace PyramidSpeed {
constexpr uint32_t drive=296, driven=1183, minimum=25, maximum=200, increment=5;
constexpr uint8_t initial=100;
constexpr bool valid(uint32_t x){return x>=minimum && x<=maximum && x%increment==0;}
// V1..V4 hatten ganzzahlige Motorstufen. Nennuntersetzung 4:1.
// So bleiben beim Umbau die bisherigen Motorstufen bis auf 0,085 % erhalten.
constexpr uint8_t fromMotor(uint32_t n){return n>=1 && n<=8 ? n*25 : 0;}
constexpr uint8_t legacyLevel(uint32_t x){return (x+12)/25;}
}
