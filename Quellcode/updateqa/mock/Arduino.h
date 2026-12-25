#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#define PROGMEM
#define pgm_read_byte(p) (*reinterpret_cast<const uint8_t*>(p))
struct EspMock{
 uint32_t chip=0x400000,space=1000000,sketch=410000;
 uint32_t getFlashChipRealSize()const{return chip;}
 uint32_t getFlashChipSize()const{return 0x400000;}
 uint32_t getSketchSize()const{return sketch;}
 uint32_t getFreeSketchSpace()const{return space;}
};
inline EspMock ESP;
