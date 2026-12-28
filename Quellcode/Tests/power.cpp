#define SHARE
#include "run.cpp"
static int send(String op){
 call((op+"&k="+std::to_string(motor.key)+"&at="+std::to_string(millis())).c_str(),0);
 return code();
}
int main(){
 const String start="op=start&free=1&restart=1&dir=1&wheel100=100&extraResume=1";
 auto arm=[&](){
   ESP=FakeEsp{}; ESP.install(0);reboot(0);
   assert(send(start+"&deg=0")==400);
   assert(send(start+"&deg=90&confirmPower=yes")==400);
   assert(!motor.active&&!store.cfg.armed);
   assert(send(start+"&deg=0&confirmPower=yes")==200);
   assert(motor.active&&store.cfg.extraResume&&PowerMarker::inspect()==PowerMarker::RETAINED);
   elapse(500);
 };
 auto lost=[](){memset(ESP.rtc,0,sizeof ESP.rtc);};
 auto blocked=[](){
   elapse(12000);
   assert(!waiting&&!motor.active&&!store.cfg.armed&&!motor.done);
 };
 arm();reboot(6);assert(evidence==PowerMarker::RETAINED);blocked();
 arm();ESP.rtc[1]^=1;reboot(6);assert(evidence==PowerMarker::UNCERTAIN);blocked();
 arm();ESP.failRtcRead=true;reboot(6);assert(evidence==PowerMarker::ERROR_RTC);blocked();
 arm();lost();ESP.failRtcWrite=true;reboot(6);blocked();
 arm();lost();reboot(6);assert(waiting&&evidence==PowerMarker::LOST);pressFlash(70);blocked();
 arm();lost();reboot(6);assert(waiting);assert(send("op=stop")==200);blocked();
 for(int reason:{1,2,3,4,5,7,255}){arm();lost();reboot(reason);blocked();}
 arm();assert(send("op=stop")==200);lost();reboot(6);blocked();
 arm();for(int reason:{0,6,6}){
   lost();reboot(reason);assert(waiting);elapse(9999);assert(!motor.active&&!motor.done);
   elapse(1);elapse(500);assert(motor.active&&motor.done&&store.cfg.extraResume&&store.cfg.armed);
   assert(PowerMarker::inspect()==PowerMarker::RETAINED);
 }
 reboot(6);blocked();
 ESP=FakeEsp{};ESP.install(0);reboot(0);ESP.failRtcWrite=true;
 assert(send(start+"&deg=0&confirmPower=yes")==409&&!motor.active&&!store.cfg.armed);
 puts("PASS opt-in, confirmation, angle restriction, retained/partial/lost RTC marker, read/write failures, reset reasons, 10s countdown, repeat, FLASH and Stop");
}
