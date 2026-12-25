#pragma once
#include "Arduino.h"
uint64_t nextInterrupt=0;
unsigned interrupts=0;
struct TestESP{
 static uint32_t getCycleCount(){
  timeCycles+=10;
  if(nextInterrupt && timeCycles>=nextInterrupt){
   ++interrupts;
   nextInterrupt+=1831UL*perUs;
   timeCycles+=((interrupts%9==0)?44:4)*perUs;
  }
  return timeCycles;
 }
}ESP;
