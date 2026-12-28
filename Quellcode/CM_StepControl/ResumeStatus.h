#pragma once
#include <stdint.h>

// Diagnose nur im RAM. Nach einem LOW muss FLASH vor dem automatischen
// Start zusammenhängend freigegeben sein. Die reguläre Tastenerkennung
// bleibt während des gesamten Countdowns aktiv.
struct ResumeStatus {
  enum Result : uint8_t {NONE, PENDING, STARTED, RESET_BLOCK, STOPPED, FLASH_STOP, UNSTABLE, STORAGE, BLOCKED};
  uint32_t reason=0, highSince=0, last=0;
  bool requested=false, seenLow=false, checking=false, high=false;
  Result result=NONE;
  void sample(uint32_t now,bool low){
    if(low){
      seenLow=checking=true;
      high=false;
    }else if(checking){
      if(!high || uint32_t(now-last)>23500U){
        high=true;
        highSince=now;
      }else if(uint32_t(now-highSince)>=30000U)checking=false;
    }
    last=now;
  }
};
