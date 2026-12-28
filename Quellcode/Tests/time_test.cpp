#define SHARE
#include "run.cpp"
#include <iostream>
using std::string;
static uint32_t utc(int y,int m,int d,int h,int mi,int s=0){
  tm t{};t.tm_year=y-1900;t.tm_mon=m-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=mi;t.tm_sec=s;
  return timegm(&t);
}
static void req(string op,int expect=200){
 string suffix="&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());
 call((op+suffix).c_str(),0);
 if(code()!=expect){std::cerr<<op<<" returned "<<code()<<" expected "<<expect<<std::endl; assert(false);}
}
static const string monday="op=program&me=1&ms=960&mt=962&md=1&pr=5&pd=-1&le=1&ls=960&lt=961&ld=1&pc=4";
static void clockTo(uint32_t t){req("op=clock&utc="+std::to_string(t));}
int main(){
 initDevice();assert(!autoRun&&!deviceClock.utc());assert(!store.cfg.plan.motor.enabled);
 assert(!allowUpdate());pressFlash(3300);assert(allowUpdate());
 server.xstep="";assert(!allowUpdate());server.xstep="1";
 server.host="remotehost";assert(!allowUpdate());server.host="192.168.4.1";
 server.home=true;assert(!allowUpdate());server.home=false;assert(allowUpdate());
 GPI=0;assert(!allowUpdate());GPI=1;
 req("op=start&free=1&restart=0&deg=0&dir=1&rpm=2");assert(!allowUpdate());
 req(monday,409);req("op=lamp&light=1",409);
 req("op=stop");assert(allowUpdate());
 req(monday);assert(!allowUpdate());
 req(monday+"&me=0&le=0");assert(allowUpdate());
 elapse(301000);assert(!allowUpdate());assert(!updateSeconds());
 puts("PASS update locked outside physical window, during motion, at untrusted address, without X-Step, after five minutes and with active schedules");
 for(auto bad:{"&ms=1440","&mt=960","&ls=99999","&lt=960","&md=0","&ld=128","&pr=0","&pr=9","&pd=0","&pc=3","&pc=24","&pc=260","&me=2","&ld=257"})req(monday+bad,400);
 req("op=clock&utc=12",400);req("op=lamp&light=2",400);
 req(monday);assert(!deviceClock.utc());elapse(150000);assert(!motor.active && !lightMarks);
 reboot(0);assert(store.cfg.plan.motor.enabled && store.cfg.plan.light.enabled && !deviceClock.utc() && lightState==-1);
 req("op=lamp&light=0");assert(!lightMarks);
 clockTo(utc(2026,12,28,14,59,58)); // Montag, UTC+1
 int writes=ESP.writes;elapse(1999);assert(!motor.active&&!lightMarks);
 elapse(200);assert(motor.active&&motor.dir==-1&&motor.speed==125&&motor.freeRun&&!motor.total&&autoRun);
 assert(lightMarks>0&&lightState==1);uint32_t toggled=lightMarks;elapse(500);assert(lightMarks>toggled&&pendingColor==255);
 uint32_t colored=lightMarks;elapse(30000);assert(colored==lightMarks&&motor.active);
 req("op=speed&rpm=6",409);
 elapse(30000);assert(lightState==0&&lightMarks>colored&&motor.active);
 elapse(60000);assert(!motor.active&&!autoRun&&ESP.writes==writes&&signals==Step::disableMask);
 assert(store.cfg.wheel100==50&&store.cfg.dir==1&&motor.speed==50);
 puts("PASS Monday autonomous motor and light, delayed color after IR toggle, independent stop times, manual settings preserved, no periodic writes");
 reboot(0);assert(lightState==-1);
 uint32_t before=lightMarks;
 clockTo(utc(2026,12,29,14,59,58));elapse(3000);assert(!motor.active&&before==lightMarks);
 clockTo(utc(2026,12,28,14,59,58));elapse(3000);assert(motor.active&&lightState==-1&&before==lightMarks);
 pressFlash(100);assert(!motor.active&&motor.why==Step::BUTTON);elapse(40000);assert(!motor.active);
 clockTo(utc(2026,12,28,14,59,58));elapse(4000);assert(!motor.active);
 reboot(0);clockTo(utc(2026,12,28,15,0,15));elapse(4000);assert(!motor.active);
 req("op=lamp&light=1"); req("ir=1&op=send&id=3");assert(lightState==0);
 req("op=start&free=1&restart=0&deg=0&dir=1&rpm=5");elapse(45000);elapse(60000);assert(motor.active&&!autoRun);
 req("op=stop");
 puts("PASS weekday filter, unknown IR state after reboot, manual IR toggle, physical stop, no missed starts, manual operation independent");
 req(monday+"&ms=1439&mt=1&ls=1439&lt=1&pc=255");
 clockTo(utc(2026,12,28,22,58,50));elapse(10000);assert(motor.active&&lightState==1);
 elapse(60000);assert(motor.active);elapse(60000);assert(!motor.active&&lightState==0);
 req("op=wifi&apname=Offen&open=1&public=1&sta=0");elapse(1750);assert(guestControl());
 req(monday,403);req("op=clock&utc=1800000000",403);req("op=lamp&light=1",403);
 pressFlash(3300);req(monday);assert(!allowUpdate());pressFlash(12100);
 assert(!store.cfg.plan.motor.enabled&&!store.cfg.plan.light.enabled&&lightState==-1&&!allowUpdate());
 puts("PASS overnight from day of start, guest restrictions and reset");
 Program p=defaultProgram();p.motor={119,150,64,true};TimerPlan test;
 test.prime(utc(2027,3,28,0,58));assert(test.poll(p,utc(2027,3,28,0,59)).startMotor);
 assert(test.poll(p,utc(2027,3,28,1,0)).stopMotor);
 p.motor={120,121,64,true};test=TimerPlan{};
 test.prime(utc(2027,10,30,23,59));int starts=0,ends=0;
 for(unsigned i=0;i<122;++i){auto ev=test.poll(p,utc(2027,10,31,0,0)+60*i);starts+=ev.startMotor;ends+=ev.stopMotor;}
 assert(starts==1&&ends==1);
 puts("PASS Europe/Berlin spring gap ends timed run, repeated autumn hour triggers exactly once");
}
