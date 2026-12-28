#pragma once
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
struct FakeEsp {
  uint32_t rtc[8]={};
  bool failRtcRead=false,failRtcWrite=false;
  bool rtcUserMemoryRead(uint32_t off,uint32_t* p,size_t n){
    assert(off==96 && n==sizeof rtc);if(failRtcRead)return false;
    memcpy(p,rtc,n);return true;
  }
  bool rtcUserMemoryWrite(uint32_t off,uint32_t* p,size_t n){
    assert(off==96 && n==sizeof rtc);if(failRtcWrite)return false;
    memcpy(rtc,p,n);return true;
  }
  static uint32_t getCycleCount(){static uint32_t c=0;return c+=40;}
  static constexpr uint32_t base=0x3f8000;
  std::array<uint8_t,8192> bytes;
  std::array<uint8_t,4096> marker;
  bool failMarkerRead=false,failMarkerWrite=false;
  void install(uint8_t id){
    marker.fill(0xff);
    memcpy(marker.data(),"CMSTEP180USB",12);
    marker[12]=id;marker[13]=255-id;marker[14]=165;marker[15]=90;
  }
  struct ResetInfo { uint32_t reason=0; } reset;
  ResetInfo* getResetInfoPtr(){return &reset;}
  uint32_t capacity=0x400000;
  int reads=0, writes=0, erases=0;
  int failOp=-1, partial=0, mutations=0, failRead=-1;
  FakeEsp(){bytes.fill(0xff);marker.fill(0xff);}
  uint32_t getFlashChipRealSize()const{return capacity;}
  uint32_t getFlashChipSize()const{return capacity;}
  bool flashRead(uint32_t pos,uint32_t *p,size_t n){
    assert(pos>=base-4096&&pos+n<=base+bytes.size()&&!(pos%4)&&!(n%4));
    if(++reads==failRead) return false;
    if(pos<base){
      assert(pos+n<=base);
      if(failMarkerRead)return false;
      memcpy(p,marker.data()+(pos-(base-4096)),n);return true;
    }
    memcpy(p,bytes.data()+(pos-base),n);return true;
  }
  bool flashWrite(uint32_t pos, const uint32_t *p, size_t n){
    assert(pos>=base-4096&&pos+n<=base+bytes.size()&&!(pos%4)&&!(n%4));
    if(pos<base){
      assert((pos==0x3f7000 && n==4 && !*p) || (pos==0x3f7010 && n==8));
      if(failMarkerWrite)return false;
    }
    ++writes;
    bool complete=++mutations!=failOp;
    size_t len=complete ? n : (size_t(partial)<n?size_t(partial):n);
    auto dest=pos<base ? marker.data()+(pos-(base-4096)) : bytes.data()+(pos-base);
    for(size_t i=0;i<len;i++) dest[i]&=reinterpret_cast<const uint8_t*>(p)[i];
    return complete;
  }
  bool flashEraseSector(uint32_t index){
    assert(index==1015||index==1016||index==1017);
    ++erases;
    bool complete=++mutations!=failOp;
    auto dest=index==1015 ? marker.data() : bytes.data()+(index-1016)*4096;
    memset(dest,0xff,complete?4096:(partial>4096?4096:partial));
    return complete;
  }
};
inline FakeEsp ESP;
