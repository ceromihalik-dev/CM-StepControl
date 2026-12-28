#define SHARE
#include "run.cpp"
#include <algorithm>
#include <cmath>

using std::to_string;
static String hardware(int id){
  return "op=hardware&ledOn=1&ledPct=25&driver="+to_string(id);
}
static String gear(int mode,int limit,int ratio=4000,int motor10=200,int wheel10=1000){
  return "&gearMode="+to_string(mode)+"&motor10="+to_string(motor10)+"&wheel10="+to_string(wheel10)+
         "&ratio1000="+to_string(ratio)+"&motorLimit="+to_string(limit);
}
static String start(int speed,int dir=1,int angle=0,bool supervised=false){
  return "op=start&free="+to_string(!supervised)+"&restart=0&wheel100="+to_string(speed)+
         "&dir="+to_string(dir)+"&deg="+to_string(angle);
}
static String program(int speed){
  return "op=program&me=1&ms=960&mt=962&md=1&pd=-1&le=0&ls=720&lt=840&ld=64&pc=255&plan100="+to_string(speed);
}
static void request(const String& command,int expected=200){
  const String q=command+"&k="+to_string(motor.key)+"&at="+to_string(millis());
  call(q.c_str(),0);
  if(code()!=expected)fprintf(stderr,"%s returned %d (expected %d)\n",q.c_str(),code(),expected);
  assert(code()==expected);
}
static void field(const String& name,int value){
  assert(server.response.find("\""+name+"\":"+to_string(value)+",")!=String::npos);
}
static void stop(){
  request("op=stop");
  const auto here=edges;
  elapse(1000);
  assert(!motor.active && edges==here && signals==Step::disableMask && !nextDue && !fault);
}
// Unabhängige Messung an den simulierten STEP-Flanken, mit voller Minute
// nach abgeschlossener Rampe. Zwischentakte zählen ausdrücklich nicht.
static void measure(int speed,double ratio,int direction,int cap){
  const int writes=ESP.writes;
  elapse(21000);
  assert(motor.active&&motor.speed==speed&&motor.dir==direction&&motor.actualUs==motor.setUs);
  const uint32_t first=edges,previous=motor.done;
  elapse(60000);
  assert(motor.active&&motor.done-previous==edges-first&&ESP.writes==writes);
  const double observed=(edges-first)/3200.0,expected=speed*ratio/100.0;
  if(fabs(observed-expected)>std::max(.01,expected*.01))
    fprintf(stderr,"%.5f motor rpm vs %.5f, ratio %.6f\n",observed,expected,ratio);
  assert(fabs(observed-expected)<=std::max(.01,expected*.01));
  assert(observed<=cap+1.0/3200.0);
}
static void malformed(){
  const auto image=ESP.bytes;
  const auto initial=motor.key;
  const auto requestBase=hardware(0);
  for(auto bad:{gear(3,20),gear(257,20),gear(2,20,4000,0),gear(2,20,4000,200,0),
      gear(2,20,4000,10001),gear(2,20,4000,10,301),gear(2,20,4000,250,10),
      gear(1,20,249),gear(1,20,30001),gear(1,20,69536),gear(1,0),
      gear(1,PyramidSpeed::maxMotor+1),gear(1,276),gear(1,1,30000)})
    request(requestBase+bad,400);
  request(requestBase+"&gearMode=",400);
  request(requestBase+"&motor10=&wheel10=&gearMode=&ratio1000=&motorLimit=",400);
  const String parts[]={"&gearMode=2","&motor10=200","&wheel10=1000","&ratio1000=4000","&motorLimit=20"};
  for(int n=0;n<5;++n){
    String partial=requestBase;
    for(int k=0;k<5;++k)if(k!=n)partial+=parts[k];
    request(partial,400);
    for(auto invalid:{"","-1","1.5","2x","4294967296","00000000001"})
      request(partial+parts[n].substr(0,parts[n].find('=')+1)+invalid,400);
  }
  request(hardware(2)+gear(1,20),400);
  assert(motor.key==initial && ESP.bytes==image && !fault && !motor.active);
  puts("PASS gear fields missing, malformed, out of range, overflow and impossible combinations rejected before flash write");
}
static void everyLimit(){
  // Für jedes Motorlimit eine vollständig erreichbare 4:1-Stufe.
  for(int n=1;n<=PyramidSpeed::maxMotor;++n){
    const int top=n*25;
    request(hardware(0)+gear(1,n));
    field("max100",top);field("motorLimit",n);
    request(start(top+5),400);
    request(start(top));
    measure(top,4,1,n);
    stop();
    if(n<=7)request(hardware(0)+gear(1,n,n*4000+1),400);
  }
  printf("PASS every integer motor limit from 1 to %d rpm, pulse count after ramp, upper bound and minimum feasible 0.25 pyramid rpm\n",PyramidSpeed::maxMotor);
  // 0,25:1 erlaubt den höchsten API-Wert. Er überschreitet INT16_MAX.
  const int largest=PyramidSpeed::maxMotor*400;
  request(hardware(1)+gear(1,PyramidSpeed::maxMotor,250));
  field("max100",largest);
  request(start(largest+5),400);request(program(largest+5),400);
  request(start(largest));field("wheel100",largest);
  measure(largest,.25,1,PyramidSpeed::maxMotor);stop();
  request(program(largest));field("plan100",largest);
  reboot(0);
  assert(!fault&&store.cfg.wheel100==largest&&store.cfg.plan.wheel100==largest);
  request(hardware(1)+gear(1,1,4000));
  field("max100",25);field("plan100",25);field("wheel100",25);
  assert(!store.cfg.plan.motor.enabled);
  request("op=start&free=1&restart=0&deg=0&dir=1&rpm=2",400);
  request(start(25));measure(25,4,1,1);stop();
  puts("PASS largest unsigned setpoint, independent flash reload, range reduced to one setpoint and rejected legacy request");
}
static void drives(){
  const int limit=PyramidSpeed::maxMotor;
  for(int id:{0,1})for(int mode:{1,2}){
    const int ratio=mode==1?4:5;
    const int top=limit*100/ratio;
    const auto setup=hardware(id)+gear(mode,limit);
    request(setup);
    field("max100",top);field("gearMode",mode);field("motorLimit",limit);
    field("motor10",200);field("wheel10",1000);field("ratio1000",4000);
    reboot(0);
    assert(!fault&&outputsReady&&store.cfg.driver==id&&store.cfg.gear.mode==mode);
    request(start(top+5),400);request(program(top+5),400);
    request(start(258),400);request(program(258),400);
    for(int dir:{-1,1}){
      request(start(top,dir));field("wheel100",top);
      request(setup,409);request(program(top),409);
      request("op=speed&wheel100="+to_string(top+5),400);
      measure(top,ratio,dir,limit);
      for(int n:{315,25,top}){
        request("op=speed&wheel100="+to_string(n));field("wheel100",n);
        assert(store.cfg.wheel100==n);
        measure(n,ratio,dir,limit);
      }
      stop();
      reboot(0);
      assert(!fault&&!motor.active&&motor.speed==top&&store.cfg.wheel100==top);
      // Ein Motorwinkel bleibt unabhängig von der Übersetzung.
      for(int deg:{90,3600}){
        const uint32_t before=edges;
        request(start(top,dir,deg));elapse(60000);
        const uint32_t count=3200U*deg/360;
        assert(edges-before==count&&motor.done==count&&motor.why==Step::COMPLETE);
        assert(signals==Step::disableMask&&!motor.active&&!nextDue);
      }
    }
  }
  printf("PASS both TMC profiles, direct 4:1 and 20/100 mm, up to %d motor rpm, both directions, 32 one-minute edge counts, live changes and 16 motor angles\n",limit);
}
static void timerAndClamps(){
  request(hardware(0)+gear(1,20));
  request(start(405));stop();
  request(program(500));field("plan100",500);
  reboot(0);
  assert(!motor.active&&store.cfg.plan.motor.enabled&&store.cfg.plan.wheel100==500&&store.cfg.wheel100==405);
  request("op=clock&utc=1798469998"); // 28.12.2026 15:59:58 MEZ
  elapse(2100);
  assert(autoRun&&motor.active&&motor.speed==500&&motor.dir==-1);
  request("op=speed&wheel100=400",409);
  measure(500,4,-1,20);
  elapse(39000);
  assert(!autoRun&&!motor.active&&motor.speed==405&&store.cfg.wheel100==405&&store.cfg.plan.wheel100==500);
  request(hardware(0)+gear(2,16));
  field("max100",320);field("plan100",320);field("wheel100",320);
  assert(!store.cfg.plan.motor.enabled&&!store.cfg.armed&&!store.cfg.restart);
  reboot(0);
  assert(store.cfg.plan.wheel100==320&&store.cfg.wheel100==320&&!store.cfg.plan.motor.enabled);
  request(hardware(0)); // Bisheriger Client ohne Angaben zum Antrieb.
  field("gearMode",2);field("motorLimit",16);
  ESP.install(2);reboot(0);
  assert(!fault&&motor.uln&&store.cfg.wheel100==200&&store.cfg.plan.wheel100==200);
  request(start(205),400);request(program(205),400);
  ESP.install(0);reboot(0);
  assert(!fault&&!motor.uln&&!motor.active&&store.cfg.gear.limit==16);
  puts("PASS scheduled 500/100 vs manual 405/100, timing and stop, clamping after ratio change and USB switch to ULN2003");
}
static void slow(){
  request(hardware(0)+gear(1,8,250));
  for(int dir:{-1,1}){
    request(start(25,dir));
    measure(25,.25,dir,8);
    pressFlash(10);assert(motor.active);
    // Auf eine frische Flanke warten und Taster ohne loop() auswerten.
    const auto before=edges;
    while(edges==before){assert(motor.active&&nextDue>clockUs);increment(nextDue-clockUs);}
    GPI=0;
    const auto down=clockUs;
    while(motor.active){
      assert(nextDue>clockUs&&nextDue-clockUs<=20000&&nextDue-down<=65000);
      clockUs=nextDue;nextDue=0;timerStep();
    }
    assert(clockUs-down>=25000&&motor.why==Step::BUTTON&&edges==before+1&&signals==Step::disableMask);
    loop();GPI=1;loop();
    request(start(25,dir,0,true));
    elapse(1599);assert(motor.active);
    elapse(22);assert(!motor.active&&motor.why==Step::LOST&&signals==Step::disableMask);
    const auto first=edges;
    request(start(25,dir,90));elapse(241000);
    assert(edges-first==800&&motor.why==Step::COMPLETE&&!motor.active&&signals==Step::disableMask);
  }
  puts("PASS 0.0625 motor rpm, 300 ms between steps, short key glitch, ISR-only physical stop, lost heartbeat and 90 degree positioning in both directions");
}
int main(){
  assert(!initDevice());
  malformed();everyLimit();drives();timerAndClamps();slow();
}
