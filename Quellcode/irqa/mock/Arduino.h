#pragma once
#include <cstdint>
#include <cassert>
#include <vector>
#define IRAM_ATTR
constexpr int OUTPUT=1,INPUT_PULLUP=2,FALLING=3;
constexpr uint32_t perUs=F_CPU/1000000;
uint64_t timeCycles=0;
uint32_t micros(){return timeCycles/perUs;}
void yield(){}
bool txOut=false,rxIn=false,high=false;
void pinMode(uint8_t pin,int mode){
 if(pin==15&&mode==OUTPUT)txOut=true;
 else if(pin==13&&mode==INPUT_PULLUP)rxIn=true;
 else assert(false);
}
struct Pulse {uint64_t t,on;};
std::vector<Pulse> trace;
struct Output {
 bool set;
 void operator=(uint32_t mask){
  assert(mask==(1U<<15));
  if(set){assert(!high&&txOut);trace.push_back({timeCycles,0});}
  else if(high)trace.back().on=timeCycles-trace.back().t;
  high=set;
 }
}GPOS{true},GPOC{false};
using Handler=void(*)(void*);
Handler handler=nullptr;void* target=nullptr;
void attachInterruptArg(uint8_t pin,Handler f,void* arg,int mode){
 assert(pin==13&&rxIn&&mode==FALLING&&handler==nullptr);
 handler=f;target=arg;
}
void detachInterrupt(uint8_t pin){assert(pin==13);handler=nullptr;}
