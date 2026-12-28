#define SHARE
#include "run.cpp"
#include <iostream>

static void check(String q,int expected=200){
  String k="&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());
  call((q+k).c_str(),0);
  if(code()!=expected){std::cerr<<q<<" -> "<<code()<<" expected "<<expected<<"\n";assert(false);}
}
const String choose="op=hardware&ledOn=1&ledPct=16&driver=";
const String run="op=start&free=1&deg=0&restart=0&wheel100=200&dir=1";
static void checkULN(){
  assert(motor.uln&&outputsReady&&!rebootNeeded&&store.cfg.configured&&store.cfg.driver==2);
  assert(!motor.active&&!fault&&!waiting&&signals==0&&pinModes[D7]==INPUT);
  for(auto p:{D1,D2,D5,D6})assert(pinModes[p]==OUTPUT);
  assert(!ledBoard.connected&&!ledBoard.seen&&oeLevel==HIGH);
}
int main(){
  ESP.install(2);reboot(0);checkULN();
  assert(Wire.xfer==0&&ESP.marker[0]==0);
  elapse(1);assert(StatusLed::mode==StatusLed::Ready&&attachedD4);
  check("op=lightProbe",409);check("op=dim&inside=10&candles=77",409);
  check("op=lightSave&inside=10&candles=77",409);
  assert(!isr&&Wire.xfer==0);
  check("ir=1&op=send&id=4");assert(lightMarks>0&&signals==0);
  // Unabhängige Sollfolge für die konkrete D1/D2/D5/D6-Zuordnung.
  const unsigned pattern[]={32,48,16,16400,16384,20480,4096,4128};
  for(int dir:{1,-1}){
    check(String("op=start&free=1&restart=0&wheel100=200&deg=360&dir=")+std::to_string(dir));
    unsigned phase=0;
    assert(motor.total==4096&&signals==pattern[phase]);
    for(int s=0;s<4096;s++){
      assert(nextDue>clockUs);increment(nextDue-clockUs);
      phase=(phase+8+dir)%8;
      assert(signals==pattern[phase]&&motor.done==unsigned(s+1));
    }
    increment(nextDue-clockUs);
    assert(!motor.active&&signals==0&&motor.why==Step::COMPLETE);
  }
  puts("PASS ULN2003 IN1..4 on D1/D2/D5/D6, 4096 half steps each way, no I2C, D8 IR, full release");
  for(int n=25;n<=200;n+=5){
    check(String("op=start&free=1&restart=0&deg=0&dir=1&wheel100=")+std::to_string(n));
    elapse(4000);
    uint32_t us=uint32_t(0.5+60000000.0/(4096*(n/25.0)));
    assert(motor.actualUs==us&&motor.setUs==us);
    uint32_t first=motor.done;auto writes=ESP.writes;
    elapse(60000);
    assert(std::abs(double(motor.done-first)-60000000.0/us)<1.001&&ESP.writes==writes);
    check("op=stop");assert(!signals);
  }
  for(int n=25;n<=200;n+=5){
    for(int dir:{-1,1}){
      check(String("op=start&free=1&restart=0&deg=90&dir=")+std::to_string(dir)+"&wheel100="+std::to_string(n));
      elapse(18000);
      assert(motor.done==1024&&motor.total==1024&&!motor.active&&signals==0&&motor.why==Step::COMPLETE);
    }
  }
  puts("PASS 72 ULN positioning runs of 90 degrees at all 36 speeds in both directions");
  check(run);check(choose+"1",409);
  for(int n=0;n<40;n++){elapse(150);check("ir=1&op=send&id="+std::to_string(n));}
  assert(motor.active&&Wire.xfer==0);
  pressFlash(100);assert(!signals&&!motor.active);
  check("op=start&free=0&restart=0&deg=0&dir=-1&wheel100=100");
  elapse(1700);assert(!signals&&!motor.active&&motor.why==Step::LOST);
  puts("PASS 36 ULN speeds 1.00..8.00 rpm, IR commands during run, physical stop, heartbeat loss");
  check(choose+"1");assert(rebootNeeded&&!outputsReady&&Wire.xfer==0);
  for(auto p:{D1,D2,D5,D6,D7})assert(pinModes[p]==INPUT);
  check(run,409);check(choose+"2",409);check("op=lightProbe",409);check("op=stop");check(run,409);
  assert(!Wire.xfer&&!outputsReady);
  Wire.present=false;reboot(0);elapse(1);assert(outputsReady&&!rebootNeeded&&!motor.uln&&signals==Step::disableMask);
  assert(!ledBoard.connected&&Wire.xfer>0&&StatusLed::mode==StatusLed::Ready);
  check(run);elapse(2200);assert(motor.active&&StatusLed::mode==StatusLed::Running);
  check("op=stop");check(choose+"2");check(run,409);assert(!outputsReady&&rebootNeeded);auto count=Wire.xfer;
  reboot(0);checkULN();elapse(3000);assert(Wire.xfer==count);
  assert(store.cfg.ledPct==16&&store.cfg.ledOn);
  puts("PASS high-impedance transition in both directions, no movement before restart, optional PCA absent is normal");
  ESP=FakeEsp{};Wire=MockWire{};reboot(0);
  assert(!outputsReady&&!Wire.xfer&&!store.cfg.configured);
  check(choose+"2");check(run,409);assert(rebootNeeded);
  reboot(0);checkULN();
  pressFlash(12500);assert(!outputsReady&&!store.cfg.configured);
  check(run,409);assert(!Wire.xfer);
  puts("PASS first ULN selection via Web, power cycle, factory reset leaves all four outputs idle");
}
