#define SHARE
#include "run.cpp"

static void check(const String& command){
  const String q=command+"&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());
  call(q.c_str(),0);
  assert(code()==200);
}

int main(){
 unsigned suites=0;
 for(unsigned driver:{0,1,2})for(unsigned limit:{1,8,31,64,120})for(unsigned mode:{0,1,2})for(unsigned ratio:{250,500,1000,3000,4000,16000,29999,30000})for(int dir:{-1,1}){
   if(mode==0 && ratio!=4000)continue;
   ESP=FakeEsp{}; ESP.install(driver);reboot(0);assert(!fault && store.cfg.configured);
   auto s=store.cfg;
   s.gear.limit=limit;
   s.gear.mode=mode;
   s.gear.ratio1000=ratio;
   if(mode==2){
    s.gear.motor10=200;
    s.gear.wheel10=ratio/5;
   }
   if(!PyramidSpeed::validGear(s.gear))continue;
   s.wheel100=s.plan.wheel100=PyramidSpeed::top(s.gear,driver==2);
   assert(store.save(s));reboot(0);
   auto target=s.wheel100;
   check("op=start&free=1&deg=0&wheel100="+std::to_string(target)+"&dir="+std::to_string(dir)+"&restart=1");
   assert(motor.active && store.cfg.armed && !fault);
   elapse(500); assert(motor.done>0);
   for(unsigned n=0;n<3;n++){
     auto writes=ESP.writes;reboot(0);assert(!fault&&waiting&&store.cfg.armed&&!motor.active);
     elapse(10000); assert(!waiting&&store.cfg.armed&&motor.active&&motor.dir==dir&&motor.speed==target&&!fault);
     elapse(500);assert(motor.done>0&&ESP.writes==writes);
   }
   check("op=stop");reboot(0);elapse(11000);assert(!motor.active&&!fault&&!waiting&&!store.cfg.armed);
   suites++;
 }
 assert(suites==474);
 printf("PASS %u scenarios: %u normal cold starts followed by %u cold starts after Stop\n",suites,suites*3,suites);
}
