#pragma once
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
struct FakeEsp {
  static uint32_t getCycleCount(){static uint32_t c=0;return c+=40;}
  static constexpr uint32_t base=0x3f8000;
  std::array<uint8_t,8192> bytes;
  struct ResetInfo { uint32_t reason=0; } reset;
  ResetInfo* getResetInfoPtr(){return &reset;}
  uint32_t capacity=0x400000;
  int reads=0, writes=0, erases=0;
  int failOp=-1, partial=0, mutations=0, failRead=-1;
  FakeEsp(){bytes.fill(0xff);}
  uint32_t getFlashChipRealSize()const{return capacity;}
  uint32_t getFlashChipSize()const{return capacity;}
  bool flashRead(uint32_t pos,uint32_t *p,size_t n){
    assert(pos>=base&&pos+n<=base+bytes.size()&&!(pos%4)&&!(n%4));
    if(++reads==failRead) return false;
    memcpy(p,bytes.data()+pos-base,n);return true;
  }
  bool flashWrite(uint32_t pos, const uint32_t *p, size_t n){
    assert(pos>=base&&pos+n<=base+bytes.size()&&!(pos%4)&&!(n%4));
    ++writes;
    bool complete=++mutations!=failOp;
    size_t len=complete ? n : (size_t(partial)<n?size_t(partial):n);
    for(size_t i=0;i<len;i++) bytes[pos-base+i]&=reinterpret_cast<const uint8_t*>(p)[i];
    return complete;
  }
  bool flashEraseSector(uint32_t index){
    assert(index==1016||index==1017);
    ++erases;
    bool complete=++mutations!=failOp;
    memset(bytes.data()+(index-1016)*4096,0xff,complete?4096:(partial>4096?4096:partial));
    return complete;
  }
};
inline FakeEsp ESP;
