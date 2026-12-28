#define SHARE
#include "run.cpp"
#include <iostream>

static String nowKey(){return "&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());}
static void check(String q,int expect=200){
  call((q+nowKey()).c_str(),0);
  if(code()!=expect){std::cerr<<q<<" -> "<<code()<<", expected "<<expect<<"\n";assert(false);}
}
static const String choose="op=hardware&driver=1&ledOn=1&ledPct=25";
static const String run="op=start&wheel100=100&dir=1&free=1&deg=0&restart=0";
static void powerCycle(){reboot(0);elapse(100);}
static void clean(){ESP=FakeEsp{};Wire=MockWire{};powerCycle();}
int main(){
  static_assert(D4==2&&D7==13&&D6==12&&D8==15);
  clean();
  assert(!store.cfg.configured&&!motor.active&&WiFi.key=="12345678"&&!strcmp(BENUTZER,"admin"));
  assert(store.cfg.ledOn&&store.cfg.ledPct==25&&!isr);
  check(run,409);
  for(auto wrong:{"driver=3&ledOn=1&ledPct=50","driver=255&ledOn=1&ledPct=50",
    "driver=256&ledOn=1&ledPct=50","driver=1&ledOn=2&ledPct=50","driver=1&ledOn=0&ledPct=0",
    "driver=1&ledOn=1&ledPct=101","driver=1&ledOn=1&ledPct=30.5","driver=1&ledOn=1","ledOn=1&ledPct=50"})
    check(String("op=hardware&")+wrong,400);
  assert(!store.cfg.configured);
  server.xstep="";check(choose,403);server.xstep="1";
  GPI=0;check(choose,409);GPI=1;
  check(choose);
  assert(store.cfg.configured&&store.cfg.driver==1&&!store.cfg.armed);
  int written=ESP.writes;check(choose);assert(written==ESP.writes);
  powerCycle();
  assert(store.cfg.configured&&store.cfg.driver==1);
  check(run);assert(motor.active);check(choose,409);
  elapse(500);assert(motor.active&&StatusLed::mode==StatusLed::Running&&attachedD4&&dutyD4==192);
  const uint32_t first=motor.done;
  elapse(600);assert(!attachedD4&&d4Level==HIGH&&motor.done>first);
  check("op=stop");
  check("op=hardware&driver=0&ledOn=0&ledPct=67");
  powerCycle();statusDisplay(true);assert(!attachedD4&&d4Level==HIGH);
  assert(store.cfg.driver==0&&!store.cfg.ledOn&&store.cfg.ledPct==67);
  check("op=wifi&apname=Offen&open=1&public=1&sta=0");elapse(1600);
  check(choose,403);assert(store.cfg.driver==0);
  pressFlash(12500);
  assert(!store.cfg.configured&&store.cfg.ledOn&&store.cfg.ledPct==25&&WiFi.key=="12345678");
  check(run,409);
  puts("PASS mandatory profile, input limits, guest lockout, motor interlock, persistence, LED off during upload, factory reset");
  for(int id:{0,1}){
    ESP=FakeEsp{};ESP.install(id);powerCycle();
    assert(store.cfg.configured&&store.cfg.driver==id&&!fault&&ESP.marker[0]==0);
    check("op=hardware&driver="+std::to_string(1-id)+"&ledOn=1&ledPct=91");
    powerCycle();assert(store.cfg.driver==1-id&&store.cfg.ledPct==91);
    check("op=wifi&apname=Test&apkey=neues-Passwort&open=0&public=0&sta=0");elapse(1600);
    check("op=start&wheel100=125&dir=-1&free=1&deg=0&restart=1");
    ESP.install(id);powerCycle();
    assert(!fault&&store.cfg.driver==id&&store.cfg.ledPct==91&&WiFi.key=="neues-Passwort");
    assert(!waiting&&!motor.active&&!store.cfg.armed&&!store.cfg.restart);
  }
  for(int i=0;i<16;++i){
    ESP=FakeEsp{};ESP.install(1);ESP.marker[i]^=1;powerCycle();
    assert(!store.cfg.configured&&!motor.active);check(run,409);
  }
  for(int n=1;n<16;n++){
    ESP=FakeEsp{};ESP.install(0);powerCycle();
    check("op=start&wheel100=125&dir=-1&free=1&deg=0&restart=1");
    ESP.install(2);memset(ESP.marker.data()+n,255,16-n);
    powerCycle();assert(!store.cfg.configured&&!motor.active&&!waiting&&!outputsReady);
    check(run,409);
  }
  ESP=FakeEsp{};ESP.install(1);ESP.failMarkerWrite=true;powerCycle();assert(fault&&!motor.active);
  check(run,409);ESP.failMarkerWrite=false;powerCycle();assert(!fault&&store.cfg.driver==1);
  ESP.failMarkerRead=true;powerCycle();assert(fault&&!motor.active);
  puts("PASS both TMC USB profile markers, no reapplication, corrupt or unconfirmed marker, preserved password, no restart");
  clean();
  Settings s=store.cfg;
  strcpy(s.apkey,"alter-Schluessel");s.wheel100=135;s.sceneI=40;s.sceneC=90;
  s.irCodes[3]=0x1234ca35;s.restart=s.armed=s.freeRun=s.plan.motor.enabled=true;
  s.configured=true;assert(store.save(s));
  // V5 von 1.7.0: 432 Byte, keine Hardwaredaten in den zwei Reservebytes.
  memmove(&ESP.bytes[420],&ESP.bytes[432],12); memset(&ESP.bytes[432],0xff,12);
  ESP.bytes[174]=5; ESP.bytes[418]=ESP.bytes[419]=0;
  auto sum=crc32(ESP.bytes.data(),420);memcpy(&ESP.bytes[420],&sum,sizeof(sum));
  powerCycle();assert(!fault&&!motor.active&&!waiting&&!store.cfg.configured&&!store.cfg.plan.motor.enabled);
  assert(!store.cfg.armed&&WiFi.key=="alter-Schluessel"&&store.cfg.sceneI==40&&store.cfg.sceneC==90);
  assert(store.cfg.wheel100==135&&store.cfg.irCodes[3]==0x1234ca35);
  check(run,409);check(choose);powerCycle();
  assert(!fault&&store.cfg.configured&&store.cfg.driver==1&&WiFi.key=="alter-Schluessel"&&store.cfg.wheel100==135);
  puts("PASS 1.7.0 V5 to V7, retained Wi-Fi, manual speed, light presets and IR, no old autonomous start");
  for(int pc=1;pc<=100;++pc){
    check("op=hardware&driver=1&ledOn=1&ledPct="+std::to_string(pc));
    statusDisplay(true);
    if(pc==100){assert(!attachedD4&&d4Level==LOW);}
    else assert(attachedD4&&dutyD4==(256-(pc*256+50)/100));
    StatusLed::service(StatusLed::Upload,false,pc);
    assert(!attachedD4&&d4Level==HIGH);
  }
  using namespace StatusLed;
  for(uint32_t t=0;t<6000;t++){
    assert(illuminated(Ready,t)==(t%3000<95));
    assert(illuminated(Running,t)==(t%1200<600));
    assert(illuminated(Joining,t)==(t%250<125));
    assert(illuminated(Upload,t));
    const uint32_t r=t%3000;
    assert(illuminated(Error,t)==(r<90||(r>=200&&r<290)||(r>=400&&r<490)));
  }
  clockUs=uint64_t(0xffffffff-50)*1000;service(Ready,true,50);
  assert(attachedD4);elapse(110);assert(!attachedD4);
  check("op=dim&inside=36&candles=77");check(run);
  auto writes=ESP.writes;
  for(int i=0;i<2000;++i){elapse(10);assert(motor.active&&ledBoard.inside==36&&ledBoard.candles==77);}
  assert(ESP.writes==writes&&motor.done>4000);
  check("op=stop");Wire.present=false;elapse(2300);assert(mode==Error&&oeLevel==HIGH);
  puts("PASS 100 active-low dim levels, all five states, millis wrap, motor plus light, no periodic writes, PCA failure");
}
