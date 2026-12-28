#include "../CM_StepControl/Infrared.h"
#include <cstdio>
#include <set>
StepIR ir;
void elapse(uint32_t us){timeCycles+=uint64_t(us)*perUs;}
void wave(uint32_t code,bool jitter=false){
 trace.clear();if(jitter)nextInterrupt=timeCycles+500*perUs;
 assert(ir.send(code));assert(!high);assert(!ir.send(code));nextInterrupt=0;
 std::vector<uint64_t> marks;
 for(size_t i=0;i<trace.size();i++){
  if(i==0||trace[i].t-trace[i-1].t>300*perUs)marks.push_back(trace[i].t);
  else if(!jitter) {
   uint64_t delta=trace[i].t-trace[i-1].t;
   assert(delta>=26*perUs && delta<=27*perUs);
   assert(trace[i].on>=8*perUs && trace[i].on<=9*perUs);
  }
 }
 assert(marks.size()==34);
 assert(marks[1]-marks[0]>=13400*perUs && marks[1]-marks[0]<=13600*perUs);
 uint32_t decoded=0;
 for(unsigned i=2;i<34;i++){
  uint32_t us=(marks[i]-marks[i-1])/perUs;
  assert((us>=1000&&us<=1250)||(us>=2110&&us<=2380));
  decoded=(decoded<<1)|(us>1650);
 }
 assert(decoded==code);
 elapse(120000); // Nächster Rahmen erst nach der Sendesperre.
}
int main(){
 ir.begin();assert(txOut&&!rxIn&&!handler&&!high);
 assert(!ir.send(0)&&!ir.send(0x00ff3ac4)&&!ir.send(0xffffffff));
 assert(!StepIR::code(0,44)&&!StepIR::code(2,0)&&!StepIR::code(1,0));
 assert(StepIR::code(0,0)==0x00ff3ac5&&StepIR::code(0,3)==0x00ff02fd);
 assert(StepIR::code(0,4)==0x00ff1ae5&&StepIR::code(0,43)==0x00ffe01f);
 std::set<uint32_t> seen;
 timeCycles=0xffffffffULL-50000;
 for(int i=0;i<44;++i){
  auto code=ir.code(0,i);assert(code&&ir.valid(code)&&seen.insert(code).second);
  wave(code);wave(code,true);
 }
 assert(interrupts>1000);
 assert(!rxIn&&!handler);
 puts("PASS 44 keys, unique codes, carrier timing, decoded frames, simulated interrupts and D7 untouched");
}
