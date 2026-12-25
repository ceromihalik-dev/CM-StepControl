#include "../CM_StepControl/Infrared.h"
#include <cstdio>
#include <set>
StepIR ir;
void elapse(uint32_t us){timeCycles+=uint64_t(us)*perUs;}
void edge(uint32_t us){elapse(us);assert(handler);handler(target);}
void sample(uint32_t code,int bitCount=32) {
 edge(30000);edge(13500);
 for(int i=0;i<bitCount;i++)edge(((code>>(31-i))&1U)?2150:1160);
}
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
 ir.listen();edge(60000);
 for(unsigned i=1;i<34;i++)edge((marks[i]-marks[i-1])/perUs);
 ir.loop();
 assert(!handler&&!ir.listening()&&ir.received()==code);
}
int main(){
 ir.begin();assert(txOut&&rxIn&&!handler&&!high);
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
 puts("PASS all 44 keys, unique command pairs, carrier timing, loopback and simulated interrupts");
 ir.listen();assert(!ir.received()&&!ir.send(ir.code(0,4)));
 edge(10);edge(11250);edge(19000);sample(0x00ff02fc);ir.loop();
 assert(!ir.received()&&ir.listening());
 sample(0x00ff02fd,31);edge(4600);ir.loop();assert(ir.listening());
 sample(0x1234ca35);ir.loop();assert(ir.received()==0x1234ca35&&!handler);
 ir.cancel();assert(!ir.received());
 timeCycles=(uint64_t(0xffffffff)-1000)*perUs;
 ir.listen();sample(0x00ff02fd);ir.loop();assert(ir.received()==0x00ff02fd&&!handler);
 ir.listen();elapse(15000000UL);sample(0x00ff02fd);ir.loop();
 assert(!ir.received()&&!handler&&!ir.listening());
 ir.listen();ir.cancel();assert(!handler&&!ir.listening());
 puts("PASS invalid, incomplete and repeat frames, extended NEC, timeout, cancel and rollover");
}
