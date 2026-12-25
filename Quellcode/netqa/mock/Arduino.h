#pragma once
#include <cassert>
#include <cstdint>
#include <string>
using String=std::string;
inline uint32_t clockMs=0;
inline uint32_t millis(){return clockMs;}
struct IPAddress {
  uint32_t addr=0;
  IPAddress()=default;
  IPAddress(uint32_t n):addr(n){}
  IPAddress(uint8_t a,uint8_t b,uint8_t c,uint8_t d):addr((a<<24)|(b<<16)|(c<<8)|d){}
  bool isSet()const{return addr!=0;}
  uint32_t v4()const{return addr;}
  bool operator==(IPAddress other)const{return addr==other.addr;}
  uint8_t operator[](int i)const{return addr>>(24-i*8);}
  String toString()const{return std::to_string((*this)[0])+"."+std::to_string((*this)[1])+"."+std::to_string((*this)[2])+"."+std::to_string((*this)[3]);}
};
