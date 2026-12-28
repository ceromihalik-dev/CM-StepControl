#define SHARE
#include "run.cpp"
#include <cstdio>
#include <cstring>

// GPIO0 is active LOW. A simulated reset starts a new clock, but the
// application flash survives. No test below changes the driver wiring.
namespace RestartQA {
static constexpr uint32_t countdown=10000, highMs=30, extraMs=500;
static uint32_t before;
static void check(const String& command){
  const String q=command+"&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());
  call(q.c_str(),0);
  assert(code()==200);
}
static void run(bool resume=true){
  check(String("op=start&free=1&deg=0&wheel100=195&dir=1&restart=")+(resume?"1":"0"));
  elapse(500);
  assert(motor.active && store.cfg.armed==resume && motor.done>0 && !fault);
  before=edges;
}
static void idle(){
  assert(edges==before && !motor.active && !nextDue && signals==Step::disableMask);
}
static void idleFor(uint32_t ms){
  idle();
  for(uint32_t n=0;n<ms;n++){ elapse(1); idle(); }
}
static void idleUntil(uint32_t ms){
  assert(millis()<=ms);
  idleFor(ms-millis());
}
static void resumed(){
  assert(motor.active && !waiting && store.cfg.armed && !fault && nextDue);
  assert(motor.speed==195 && motor.dir==1 && !motor.total && motor.freeRun);
  elapse(100);
  assert(motor.active && edges>before && motor.done>0);
}
static void cancelled(){
  idle();assert(!waiting && !store.cfg.armed);
  GPI=1;loop();idleFor(1000);
  reboot(0);idleUntil(countdown+extraMs+1);
  assert(!waiting && !store.cfg.armed);
}
static void normal(){
  run();
  for(int n=0;n<3;n++){
    const auto writes=ESP.writes;
    before=edges;
    reboot(0);
    assert(waiting && store.cfg.armed);
    idleUntil(countdown-1);
    elapse(1);
    resumed();assert(ESP.writes==writes);
  }
  check("op=stop");
  before=edges;cancelled();
}
static void reasons(){
  run(false);reboot(0);idleUntil(countdown+extraMs+1);cancelled();
  for(int reason : {1,2,3,4,5,6,7,255}){
    run();reboot(reason);idleUntil(countdown+extraMs+1);cancelled();
  }
}
// run.cpp's reboot() raises GPIO0 before setup(). For a transient at
// power-up we need a LOW *during* setup, then HIGH immediately afterwards.
static void bootLow(){
  clockUs=nextDue=0;signals=0;GPI=0;
  ESP.reset.reason=REASON_DEFAULT_RST;
  ir=StepIR{};motor=Step::Motor{};store=SettingsStore{};net=StepNetwork{};WiFi=MockNetwork{};
  waiting=reconfig=fault=needFinish=pressed=apOpened=restored=false;
  flashInput=FlashInput{};
  server=ESP8266WebServer(80);
  setup();
  loop();
}
static void transientBoot(){
  run();const auto writes=ESP.writes;
  bootLow();idleFor(1);GPI=1;loop();
  assert(waiting && store.cfg.armed);
  idleUntil(countdown-1);elapse(1);resumed();
  assert(ESP.writes==writes);
}
static void heldBoot(){
  run();bootLow();idleFor(100);
  GPI=1;loop();idleUntil(countdown+extraMs+1);cancelled();
}
static void lowAt(uint32_t ms){
  idleUntil(ms-1);
  GPI=0;elapse(1);idle();
}
static void releaseAfter(uint32_t ms){
  assert(ms && !(GPI&1));
  idleFor(ms-1);
  GPI=1;elapse(1);idle();
}
static void stableHigh(){
  idleFor(highMs-1);
  // One more sample completes the stable window. A small scheduling
  // tolerance is allowed, but never start before the full 30 ms.
  for(unsigned i=0;i<5 && !motor.active;i++)elapse(1);
  resumed();
}
static void transientDeadline(){
  run();const auto writes=ESP.writes;
  reboot(0);lowAt(countdown);
  assert(store.cfg.armed && waiting);
  releaseAfter(1);stableHigh();assert(ESP.writes==writes);
}
static void shortPress(){
  run();reboot(0);lowAt(countdown-15);
  releaseAfter(24);stableHigh();
}
static void endJustBefore(){
  run();reboot(0);lowAt(countdown-2);releaseAfter(1);
  stableHigh();
}
static void confirmed(){
  run();reboot(0);lowAt(countdown-15);idleFor(24);
  assert(waiting && store.cfg.armed);
  idleFor(1);cancelled();
}
static void flash(){
  run();reboot(0);idleUntil(750);
  pressFlash(60);cancelled();
}
static void manual(){
  run();reboot(0);idleUntil(500);
  check("op=stop");cancelled();
  run();reboot(0);lowAt(countdown);releaseAfter(1);
  idleFor(10);assert(waiting && store.cfg.armed);check("op=stop");cancelled();
}
static void interruptedLow(){
  run();reboot(0);lowAt(countdown-20);idleFor(5);
  // Two LOW samples on opposite sides of a loop stall neither establish
  // an uninterrupted press nor prove the input has safely been released.
  elapse(26);idle();
  releaseAfter(1);idleFor(highMs-1);
  if(waiting){elapse(5);resumed();}else cancelled();
}
static void interruptedHigh(){
  run();reboot(0);lowAt(countdown-20);releaseAfter(1);
  idleFor(5);
  elapse(26);idle();
  idleFor(highMs-1);
  if(waiting){elapse(5);resumed();}else cancelled();
}
static void lateRecovery(){
  run();reboot(0);idleUntil(countdown-1);
  // Repeated brief LOWs end in time for a full 30 ms of uninterrupted HIGH.
  for(unsigned n=0;n<450;n++){
    GPI=(n/5)%2;elapse(1);idle();
  }
  GPI=0;elapse(1);idle();
  releaseAfter(1);stableHigh();
}
static void chatter(){
  run();reboot(0);idleUntil(countdown-1);
  for(unsigned n=0;n<=extraMs;n++){
    GPI=(n/5)%2;elapse(1);idle();
  }
  cancelled();
}
static void stale(){
  run();reboot(0);lowAt(countdown);releaseAfter(1);
  assert(waiting && store.cfg.armed);
  // No valid samples during the entire rest of the grace period.
  elapse(extraMs);idle();cancelled();
}
static void lastSampleBeforeCutoff(){
  run();reboot(0);idleUntil(countdown-1);
  for(unsigned n=0;n<475;n++){
    GPI=(n/5)%2;elapse(1);idle();
  }
  releaseAfter(1);idleFor(20);
  assert(waiting && store.cfg.armed && millis()==countdown+extraMs-5);
}
static void recoveryTooLate(){
  lastSampleBeforeCutoff();
  // The next sample is only 10 ms later, but confirms the 30 ms HIGH
  // at 10505 ms. Missing the cutoff must never permit a late restart.
  elapse(10);idle();cancelled();
}
static void lateHttp(){
  lastSampleBeforeCutoff();
  // A POST can sample GPIO0 outside serviceMotor(), for example when
  // reception takes another 10 ms. Do not clear the guard from there.
  server.vals={{"op","clock"},{"k",std::to_string(motor.key)},{"at",std::to_string(millis())}};
  clockUs+=10000;
  command();assert(code()==409);
  loop();idle();cancelled();
}
static void latePress(){
  run();reboot(0);lowAt(countdown);releaseAfter(1);idleFor(23);
  assert(waiting && store.cfg.armed);GPI=0;elapse(1);idleFor(25);cancelled();
}
struct Case {const char* name;void (*fn)();};
const Case cases[] = {
  {"normal",normal},{"reset_causes",reasons},{"boot_1ms",transientBoot},
  {"held_boot",heldBoot},{"deadline_1ms",transientDeadline},
  {"deadline_24ms",shortPress},{"before_deadline",endJustBefore},
  {"confirmed_25ms",confirmed},{"flash",flash},{"stop",manual},
  {"gap_low",interruptedLow},{"gap_high",interruptedHigh},
  {"late_recovery",lateRecovery},{"chatter",chatter},{"gap_timeout",stale},
  {"recovery_too_late",recoveryTooLate},{"late_post",lateHttp},{"press_after_glitch",latePress}
};
}
int main(int argc,char** argv){
  bool ran=false;
  for(const auto& item: RestartQA::cases){
    if(argc>1 && std::strcmp(argv[1],item.name))continue;
    ran=true;ESP=FakeEsp{};ESP.install(0);reboot(0);
    assert(!fault && !waiting && !motor.active && store.cfg.configured);
    item.fn();std::printf("PASS restart guard %s\n",item.name);std::fflush(stdout);
  }
  return ran?0:1;
}
