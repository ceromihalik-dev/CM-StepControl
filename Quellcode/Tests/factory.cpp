#define SHARE
#include "run.cpp"

// Ausgangszustand mit belegten A/B-Sektoren, WLAN-Zugang, Gastfreigabe,
// Wiederanlauf, Zeitplänen, benutzerdefinierten IR-Codes und Lichtwerten.
static void prepare(uint8_t id){
  ESP=FakeEsp{};Wire=MockWire{};
  ESP.install(id);reboot(0);
  assert(!fault && store.cfg.configured && store.cfg.driver==id);
  Settings s=store.cfg;
  strcpy(s.apname,"Vorher");strcpy(s.apkey,"alter-Schluessel");
  strcpy(s.ssid,"Heimnetz");strcpy(s.psk,"simuliertes-Passwort");
  s.sta=s.openAP=s.openControls=true;
  s.ledPct=84;s.ledOn=false;s.sceneI=21;s.sceneC=37;
  s.irProfile=2;s.irCodes[3]=0x1234ca35;
  s.plan.motor={63,68,31,true};s.plan.light={34,79,63,true};
  s.plan.wheel100=130;s.plan.dir=-1;s.plan.color=4;
  s.wheel100=160;s.dir=-1;s.deg=0;
  s.freeRun=s.armed=s.restart=true;
  assert(store.save(s));
  assert(ESP.bytes[0]!=0xff && ESP.bytes[4096]!=0xff);
}

static void checkFactory(){
  const Settings& s=store.cfg;
  assert(!fault && !resetFault && !s.configured && !s.armed && !s.restart && !s.freeRun);
  assert(!s.sta && !s.ssid[0] && !s.psk[0] && !s.openAP && !s.openControls);
  assert(!strcmp(s.apname,"CM-StepControl") && !strcmp(s.apkey,"12345678"));
  assert(!strcmp(BENUTZER,"admin") && net.ap() && net.status()==0 && secureSetup());
  assert(WiFi.apname==s.apname && WiFi.key==s.apkey && !WiFi.connected);
  assert(WiFi.ssid.empty() && WiFi.psk.empty() && !(WiFi.getMode()&WIFI_STA));
  assert(!net.isOpen() && !guestControl() && !net.maintenance() && !updateSeconds());
  assert(s.ledOn && s.ledPct==25 && s.sceneI==65 && s.sceneC==80);
  assert(s.irProfile==0 && lightState==-1 && lightTarget==-1 && pendingColor==255);
  for(auto code:s.irCodes)assert(!code);
  assert(s.wheel100==PyramidSpeed::initial && s.dir==1 && s.deg==90);
  assert(!s.plan.motor.enabled && !s.plan.light.enabled && sameProgram(s.plan,defaultProgram()));
  assert(!motor.active && !waiting && !autoRun && !outputsReady && !rebootNeeded);
  assert(!motor.done && !motor.total && !nextDue && !ledBoard.connected && oeLevel==HIGH);
  for(auto pin:{D1,D2,D5,D6,D7})assert(pinModes[pin]==INPUT);
  const String req="op=start&free=1&restart=0&wheel100=100&deg=0&dir=1&k="+
    std::to_string(motor.key)+"&at="+std::to_string(millis());
  call(req.c_str(),0);
  assert(code()==409 && !motor.active);
}

static void checkReboot(){
  auto steps=edges, marks=lightMarks, transfers=Wire.xfer;
  int writes=ESP.writes;
  reboot(0);elapse(countdownMs+1000);
  checkFactory();
  assert(edges==steps && lightMarks==marks && Wire.xfer==transfers && ESP.writes==writes);
}

// Genau der Bereich, den das Einzelsetup löscht.
static void simulateUsbErase(){
  static_assert(InstallProfile::address==0x3F7000 && FakeEsp::base==0x3F8000);
  static_assert(FakeEsp::base+sizeof(ESP.bytes)==0x3FA000);
  for(unsigned p=0x3F7000;p<0x3FA000;p+=4096)assert(ESP.flashEraseSector(p/4096));
}
static void checkErased(){
  for(auto byte:ESP.bytes)assert(byte==0xff);
  for(auto byte:ESP.marker)assert(byte==0xff);
}
static void interrupted(const FakeEsp& image,int operation,int partial,int readFault=0){
  ESP=image;
  reboot(0);assert(waiting);
  GPI=0;loop();elapse(10);elapse(10);elapse(5);elapse(11999);
  assert(pressed && !restored && !waiting && !motor.active && !store.cfg.armed);
  if(operation)ESP.failOp=ESP.mutations+operation;
  ESP.partial=partial;
  if(readFault)ESP.failRead=ESP.reads+readFault;
  elapse(1);GPI=1;loop();
  assert(fault && resetFault && !outputsReady && !motor.active && !store.cfg.configured);
  call("op=stop",0);
  assert(fault && resetFault && !outputsReady);
  assert(server.response.find("\"resetFault\":1")!=String::npos);
  ESP.failRead=ESP.failOp=-1;
  reboot(0);elapse(countdownMs+1000);
  assert(!motor.active && !waiting && !outputsReady && !store.cfg.configured);
  if(resetFault){
    // Ein unvollständiger Auftrag darf keine selbsttätige Löschung
    // auslösen. Er lässt sich durch erneutes langes Drücken bestätigen.
    assert(fault);
    pressFlash(13000);
  }
  checkFactory();
  if(operation>=2)checkErased();
}

int main(){
  for(uint8_t id:{0,1,2}){
    prepare(id);
    // Ein noch nicht quittierter USB-Auftrag darf kein Profil reaktivieren.
    ESP.install((id+1)%3);
    if(id==2){ESP.bytes[0]^=1;ESP.bytes[4096]^=1;}
    simulateUsbErase();
    checkReboot();checkReboot();
    checkErased();
  }
  puts("PASS USB reset image, both settings slots, pending profile and corrupted records, two cold boots without restart");
  for(uint8_t id:{0,1,2}){
    prepare(id);reboot(0);
    assert(waiting && !motor.active && store.cfg.configured);
    connectLAN();
    elapse(countdownMs);
    assert(motor.active && store.cfg.armed && net.status()==2);
    if(!motor.uln)assert(ledBoard.set(20,50));
    GPI=0;loop();
    for(int ms=0;ms<100 && !pressed;++ms)elapse(1);
    assert(pressed && !motor.active && !waiting && !store.cfg.armed);
    elapse(3000);
    assert(updateWindow && net.maintenance() && store.cfg.configured);
    elapse(8999);
    assert(!restored && store.cfg.configured && !strcmp(store.cfg.ssid,"Heimnetz"));
    elapse(1);
    assert(restored && !store.cfg.configured);
    auto writes=ESP.writes;
    elapse(2500);GPI=1;loop();
    assert(ESP.writes==writes);
    checkFactory();checkReboot();checkErased();
  }
  puts("PASS FLASH on all profiles, immediate stop, 3 s maintenance, 12 s after debounce, no repeated reset, defaults survive reboot");
  prepare(2);ESP.install(1);ESP.failMarkerWrite=true;
  reboot(0);
  assert(fault && !outputsReady && !store.cfg.configured && ESP.marker[0]);
  ESP.failMarkerWrite=false;pressFlash(13000);
  checkFactory();checkErased();checkReboot();
  puts("PASS FLASH clears stale credentials and a previously unacknowledged USB profile");
  prepare(2);
  const FakeEsp before=ESP;
  // Auftragskennung, Profilquittung, beide Datenblöcke, Profilsektor.
  for(int op=1;op<=5;++op){
    int bytes=op==1?8:op==2?4:4096;
    for(int n=0;n<=bytes;++n)interrupted(before,op,n);
  }
  // Prüfung von Kennung und Quittung, je 32 Rücklesevorgänge pro Sektor,
  // danach beide Slots beim erneuten Laden.
  for(int n=1;n<=100;++n)interrupted(before,0,0,n);
  puts("PASS 12305 interrupted reset writes/erasures and 100 read failures without automatic start, safe retry");
  prepare(1);ESP.capacity=0x200000;
  int mutations=ESP.mutations;
  reboot(0);pressFlash(13000);
  assert(fault && !outputsReady && ESP.mutations==mutations);
  puts("PASS invalid layout refuses reset without modifying flash");
}
