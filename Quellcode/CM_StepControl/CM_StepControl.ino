// CM StepControl 1.10.4, NodeMCU 1.0 (ESP-12E), Arduino Core 3.1.2, 4 MB / 2 MB FS.
// Kein Dateisystem mounten. Drei Sektoren im freien FS-Bereich sind reserviert.
// NEMA 17 mit TMC2209. D1 STEP, D2 DIR, D5 ENN (extern 4,7 kΩ an 3,3 V).
// ULN2003 statt TMC: D1/D2/D5/D6 an IN1..IN4. Keine I²C-Initialisierung.
// Nur TMC mit optionalem Licht: D6 SDA, D7 SCL, D4 Status-LED, D0 /OE. GND gemeinsam. Nur für unbelastet auslaufende Deko.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <interrupts.h>
#include "Motion.h"
#include "PyramidLight.h"
#include "Config.h"
#include "Page.h"
#include "Settings.h"
#include "InstallProfile.h"
#include "StatusLed.h"
#include "Network.h"
#include "Infrared.h"
#include "TimeControl.h"
#ifdef ESP8266
#include "LocalUpdate.h"
#include "ChristmasIcon.h"
LocalUpdate otaUpload;
#endif
PyramidLight ledBoard;
DeviceClock deviceClock;
TimerPlan schedule;
bool autoRun=false, updateWindow=false, rebootNeeded=false;
volatile bool outputsReady=false;
uint32_t updateAt=0, planStarted=0;
int8_t lightState=-1, lightTarget=-1;
uint8_t pendingColor=255;
uint32_t lightRequested=0;
uint32_t lastPlanPoll=0;

static_assert(D1==5 && D2==4 && D5==14 && D6==12, "NodeMCU erforderlich");
static_assert(sizeof(KENNWORT)>=9 && sizeof(KENNWORT)<=64, "WLAN-Kennwort 8 bis 63 Zeichen");
Step::Motor motor;
SettingsStore store;
StepNetwork net;
StepIR ir;
static char replyBuffer[1700]; // nur aus den synchronen HTTP-Handlern verwenden
ESP8266WebServer server(80);
constexpr uint32_t countdownMs=10000, flashDeadlineMs=countdownMs+500U;
bool waiting=false, reconfig=false, fault=false, resetFault=false, needFinish=false;
bool pressed=false, apOpened=false, restored=false;
uint32_t waitStart=0, applyStart=0, pressedAt=0;

// D3 / GPIO0 ist der aktive LOW-Eingang des FLASH-Tasters. Ein einziges
// LOW in der Hauptschleife oder im Timer darf den Motor nicht stoppen.
// Gemeinsamer Zustand, Zugriff im Hauptprogramm nur unter InterruptLock.
struct FlashInput {
  volatile uint32_t glitches=0, since=0, last=0;
  volatile bool sensing=false, down=false;
  bool IRAM_ATTR sample(uint32_t now, bool low){
    if(!low){
      if(sensing && !down && glitches!=UINT32_MAX)++glitches;
      sensing=false;
      down=false;
      return false;
    }
    if(down)return true;
    // Nach einer Abtastpause neu prüfen. Der langsamste Schritt braucht
    // knapp 19 ms. Bei 25 ms sind mindestens drei LOW-Abfragen erforderlich.
    if(!sensing || uint32_t(now-last)>23500U){
      since=now;
      sensing=true;
    }
    last=now;
    if(uint32_t(now-since)>=25000U)down=true;
    return down;
  }
} flashInput;

#include "ResumeStatus.h"
#include "PowerMarker.h"
PowerMarker::Evidence evidence=PowerMarker::NONE;
ResumeStatus bootStatus;

void IRAM_ATTR releaseDriver() {
  if(!outputsReady)return;
  if(motor.uln){GPOC=Step::all;return;}
  GPOS=Step::disableMask;
  GPOC=Step::stepMask|Step::dirMask;
}

// Keine Signalausgabe vor einer gültigen Profilwahl. Für den TMC ist der
// externe EN-Pull-up auch bei Reset und während der Profilumschaltung nötig.
void idlePins(){
  outputsReady=false;
  ledBoard.inhibit();ledBoard.seen=false;
  for(uint8_t p:{D1,D2,D5,D6,D7})pinMode(p,INPUT);
}
void activatePins(){
  const Settings& s=store.cfg;
  if(fault || !s.configured || rebootNeeded)return;
  motor.prepare(s.driver==DriverProfile::ULN2003,s.gear);
  if(motor.uln){
    for(uint8_t p:{D1,D2,D5,D6}){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  }else{
    digitalWrite(D5,HIGH);pinMode(D5,OUTPUT);digitalWrite(D5,HIGH);
    for(uint8_t p:{D1,D2}){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
    ledBoard.begin();
  }
  outputsReady=true;
  releaseDriver();
}
// Die Timer-ISR prüft den FLASH-Taster auch dann, wenn der Webserver wartet.
void IRAM_ATTR timerStep() {
  const uint32_t now=micros();
  if(flashInput.sample(now,!(GPI&1U)) && motor.active)motor.halt(Step::BUTTON);
  // Auch bei langsamer Direktübersetzung FLASH und Zeitüberschreitung
  // mindestens alle 20 ms prüfen. Zwischentakte erzeugen keinen STEP.
  if(motor.active && motor.delayLeft){
    if(!motor.freeRun && uint32_t(now-motor.lastUs)>=Step::timeoutUs)motor.halt(Step::LOST);
    else {
      const uint32_t wait=motor.delayLeft>20000U ? 20000U : motor.delayLeft;
      motor.delayLeft-=wait;
      timer1_write(wait*5);
      return;
    }
  }
  uint32_t interval=motor.tick(now);
  if(!interval){releaseDriver();return;}
  if(motor.uln){
    const uint32_t mask=motor.masks[motor.phase];
    GPOC=Step::all & ~mask;
    GPOS=mask;
  }else{
    // Aktive Flanke. Keine Heap-, Flash- oder Scheduler-Zugriffe während HIGH.
    GPOS=Step::stepMask;
    const uint32_t edge=ESP.getCycleCount();
    while(uint32_t(ESP.getCycleCount()-edge)<4U*(F_CPU/1000000U)){}
    GPOC=Step::stepMask;
  }
  // TIM_DIV16 zählt mit 5 MHz. ISR-Laufzeit abziehen, ohne nach einem
  // überlangen Interrupt ganze Schritte im Schnelldurchlauf nachzuholen.
  if(interval>20000U){
    motor.delayLeft=interval-20000U;
    interval=20000U;
  }
  const uint32_t elapsed=micros()-now;
  timer1_write((elapsed<interval/2 ? interval-elapsed : interval)*5);
}

bool saveSettings(const Settings& candidate) {
  fault=resetFault || !store.save(candidate);
  return !fault;
}
void finishRun(){
  if(!needFinish || motor.active || waiting)return;
  needFinish=false;
  // Eine Zeitfahrt ändert weder die manuellen Werte noch den Wiederanlauf.
  if(autoRun){
    autoRun=false;
    motor.speed=store.cfg.wheel100;
    motor.dir=store.cfg.dir;
    return;
  }
  Settings s=store.cfg;
  s.armed=false;
  s.wheel100=motor.speed;
  saveSettings(s);
}
void stopMotor(uint8_t why){
  if(waiting && bootStatus.result==ResumeStatus::PENDING)
    bootStatus.result=why==Step::BUTTON ? ResumeStatus::FLASH_STOP : ResumeStatus::STOPPED;
  waiting=false;
  {
    esp8266::InterruptLock lock;
    timer1_disable();
    motor.halt(why);
    releaseDriver();
  }
  needFinish=true;
  finishRun();
}
bool runMotor(bool timed){
  const Settings& s=store.cfg;
  if(!outputsReady || rebootNeeded || !s.configured || !DriverProfile::compatible(s.driver,Step::stepsPerTurn))return false;
  bool started=false;
  {
    esp8266::InterruptLock lock;
    const bool low=!(GPI&1U);
    // Ein Impuls zwischen serviceButton() und der letzten Prüfung unter
    // InterruptLock darf weder starten noch den Auftrag sofort löschen.
    if(waiting && low && !fault && !pressed && !flashInput.down){
      const uint32_t now=micros();
      bootStatus.sample(now,true);
      if(!flashInput.sample(now,true))return false;
    }
    if(!fault && !pressed && !flashInput.down && !low){
      started=timed ? motor.start(motor.key,s.plan.dir,s.plan.wheel100,0,micros(),true)
                    : motor.start(motor.key,s.dir,s.wheel100,s.deg,micros(),s.freeRun);
      if(started){
        needFinish=true;
        autoRun=timed;
        if(timed)planStarted=millis();
        if(motor.uln){
          GPOS=motor.masks[motor.phase];
        }else{
          GPOC=Step::stepMask;
          if(motor.dir>0)GPOS=Step::dirMask;
          else GPOC=Step::dirMask;
          GPOC=Step::disableMask;
        }
        timer1_enable(TIM_DIV16,TIM_EDGE,TIM_SINGLE);
        timer1_write(Step::loadUs*5);
      }
    }
  }
  if(!started)stopMotor(Step::BUTTON);
  return started;
}
void applyNetwork(bool window){
  updateWindow=false;
  const Settings& s=store.cfg;
  net.begin(s.apkey,s.sta,s.ssid,s.psk,window,s.apname,s.openAP);
}
void serviceButton(){
  uint32_t now=millis();
  bool confirmed;
  {
    esp8266::InterruptLock lock;
    const uint32_t sampleTime=micros();
    const bool low=!(GPI&1U);
    confirmed=flashInput.sample(sampleTime,low);
    // Auch ein POST kann serviceButton() aufrufen. Nach Ablauf des
    // Zeitfensters darf kein Aufrufer die Freigabe nachträglich erteilen.
    if(waiting && (low || uint32_t(millis()-waitStart)<=flashDeadlineMs))
      bootStatus.sample(sampleTime,low);
  }
  if(!confirmed){pressed=false;return;}
  if(!pressed){
    pressed=true;pressedAt=now;apOpened=false;restored=false;
    // Der Timer hat ggf. bereits gestoppt und die Ausgänge freigegeben.
    if(motor.active || waiting || motor.why!=Step::BUTTON)stopMotor(Step::BUTTON);
    else finishRun();
  }
  if(!apOpened && uint32_t(now-pressedAt)>=3000){
    apOpened=true;net.secureSetup();
    updateWindow=true;updateAt=now;
  }
  if(!restored && uint32_t(now-pressedAt)>=12000){
    restored=true;reconfig=false;
    updateWindow=false;lightState=-1;lightTarget=-1;pendingColor=255;
    idlePins();rebootNeeded=false;
    resetFault=!InstallProfile::factoryReset(store);
    fault=resetFault;
    if(resetFault)store.cfg=defaultSettings();
    motor.speed=store.cfg.wheel100; motor.dir=store.cfg.dir;
    motor.done=0;motor.total=0;
    schedule=TimerPlan{};
    applyNetwork(true);
  }
}
void serviceMotor(){
  serviceButton();
  if(waiting){
    uint32_t elapsed=millis()-waitStart;
    if(elapsed>=countdownMs){
      if(!store.cfg.armed || !store.cfg.restart || !store.cfg.freeRun || fault){
        bootStatus.result=fault ? ResumeStatus::STORAGE : ResumeStatus::BLOCKED;
        stopMotor(Step::MANUAL);
      }else if(!bootStatus.checking){
        if(runMotor(false)){
          bootStatus.result=ResumeStatus::STARTED;
          waiting=false;
        }else if(waiting && !bootStatus.checking){
          bootStatus.result=ResumeStatus::BLOCKED;
          stopMotor(Step::MANUAL);
        }
      }
      if(waiting && elapsed>=flashDeadlineMs){
        bootStatus.result=ResumeStatus::UNSTABLE;
        stopMotor(Step::BUTTON);
      }
    }
  }
  finishRun();
}

bool number(const char* param,uint32_t& result){
  const String& s=server.arg(param);
  if(!s.length()||s.length()>10)return false;
  uint32_t val=0;
  for(size_t i=0;i<s.length();i++){
    if(s[i]<'0'||s[i]>'9')return false;
    uint32_t d=s[i]-'0';
    if(val>(UINT32_MAX-d)/10)return false;
    val=val*10+d;
  }
  result=val;
  return true;
}
// Einheiten nie vermischen. Die alten Namen akzeptieren nur Stufen 1 bis 8.
bool speedArg(const char* direct,const char* legacy,uint32_t& result){
  const auto& s=store.cfg;
  const bool uln=s.driver==DriverProfile::ULN2003;
  if(server.arg(direct).length()){
    return !server.arg(legacy).length() && number(direct,result) && PyramidSpeed::valid(result,s.gear,uln);
  }
  uint32_t value=0;
  if(!number(legacy,value))return false;
  result=PyramidSpeed::fromMotor(value);
  return PyramidSpeed::valid(result,s.gear,uln);
}
bool flagArg(const char* name,bool& value){
  const String& s=server.arg(name);
  if(s!="0" && s!="1")return false;
  value=s=="1";return true;
}
bool copyField(char* out,size_t cap,const String& v,size_t minLen,bool ascii){
  if(v.length()<minLen || v.length()>=cap)return false;
  for(size_t i=0;i<v.length();i++){
    uint8_t c=uint8_t(v[i]);
    if(c<32 || c==127 || (ascii && c>126))return false;
  }
  memset(out,0,cap);
  memcpy(out,v.c_str(),v.length());
  return true;
}
bool directConnection(){
  return net.direct(server.client().localIP(),server.client().remoteIP());
}
bool secureSetup(){
  return directConnection() && !net.isOpen() && !reconfig;
}
bool guestControl(){
  return directConnection() && net.isOpen() && store.cfg.openControls && !reconfig;
}
bool allowed(){
  String host=server.hostHeader();
  for(size_t i=0;i<host.length();i++)if(host[i]>='A'&&host[i]<='Z')host[i]+=32;
  bool direct=directConnection();
  String addr=direct ? String("192.168.4.1") : net.lan();
  bool named=(host=="cm-stepcontrol.local"||host=="cm-stepcontrol.local:80"||host=="cm-stepcontrol"||host=="cm-stepcontrol:80");
  if(!addr.length() || (host!=addr && host!=addr+":80" && !named)){
    server.send(403,"text/plain","Adresse nicht aktiv");return false;
  }
  if(!direct || (net.isOpen()&&!guestControl())){
    const String& h=server.header("Authorization");
    if(h.length()<7||strncmp(h.c_str(),"Digest ",7)!=0||!server.authenticate(BENUTZER,store.cfg.apkey)){
      server.requestAuthentication(DIGEST_AUTH,"CM StepControl","Anmeldung erforderlich");
      return false;
    }
  }
  return true;
}
void encodeName(const char* name,char* dest){
  size_t n=0;
  for(size_t i=0;i<32&&name[i];++i){
    char c=name[i];
    if(c=='"'||c=='\\')dest[n++]='\\';
    dest[n++]=uint8_t(c)<32?' ':c;
  }
  dest[n]=0;
}
uint32_t updateSeconds(){
  if(!updateWindow)return 0;
  const uint32_t elapsed=millis()-updateAt;
  if(elapsed>=300000u){updateWindow=false;return 0;}
  return (300000u-elapsed+999)/1000;
}
bool allowUpdate(){
  if(rebootNeeded || !updateSeconds() || !secureSetup() || motor.active || autoRun || waiting || pressed ||
    fault || flashInput.down || !(GPI&1U) || store.cfg.armed ||
    store.cfg.plan.motor.enabled || store.cfg.plan.light.enabled ||
    server.header("X-Step")!="1")return false;
  const String& host=server.hostHeader();
  return host=="192.168.4.1" || host=="192.168.4.1:80";
}
void state(int code){
  finishRun();
  const Settings& s=store.cfg;
  char ssid[67],apname[67],current[67];
  encodeName(guestControl()?"":s.ssid,ssid);
  encodeName(s.apname,apname);
  encodeName(net.currentName(),current);
  uint32_t k,steps,total,stamp,glitches;
  int dir, speed, why,flashDown;
  {
    esp8266::InterruptLock lock;
    k=motor.key;steps=motor.done;total=motor.total;why=motor.why;
    dir=motor.dir;speed=motor.speed;stamp=millis();
    glitches=flashInput.glitches;flashDown=flashInput.down;
  }
  uint32_t elapsed=stamp-waitStart;
  const Program& p=s.plan;
  unsigned left=(waiting&&elapsed<countdownMs)?(countdownMs-elapsed+999)/1000:0;
  snprintf(replyBuffer,sizeof(replyBuffer),
    "{\"fw\":\"1.10.4\",\"k\":%lu,\"time\":%lu,\"reason\":%d,\"dir\":%d,\"rpm\":%d,\"wheel100\":%d,\"done\":%lu,\"total\":%lu,"
    "\"free\":%d,\"restart\":%d,\"armed\":%d,\"wait\":%u,\"deg\":%u,\"fault\":%d,\"resetFault\":%d,"
    "\"bootReason\":%lu,\"bootArmed\":%d,\"resumeResult\":%d,\"bootLow\":%d,\"extraResume\":%d,\"evidence\":%d,"
    "\"lan\":\"%s\",\"sta\":%d,\"ap\":%d,\"direct\":%d,\"ssid\":\"%s\",\"net\":%d,"
    "\"apname\":\"%s\",\"apcurrent\":\"%s\",\"open\":%d,\"public\":%d,\"setup\":%d,\"maintain\":%d,"
    "\"glitches\":%lu,\"flash\":%d,\"utc\":%lu,\"clock\":%d,\"light\":%d,\"autoRun\":%d,\"ota\":%lu,"
    "\"me\":%d,\"ms\":%u,\"mt\":%u,\"md\":%u,\"pr\":%u,\"plan100\":%u,\"pd\":%d,"
    "\"pca\":%d,\"inside\":%u,\"candles\":%u,\"sceneI\":%u,\"sceneC\":%u,"
    "\"driver\":%u,\"ledOn\":%d,\"ledPct\":%u,\"configured\":%d,\"rebootNeeded\":%d,"
    "\"gearMode\":%u,\"motor10\":%u,\"wheel10\":%u,\"ratio1000\":%u,\"motorLimit\":%u,\"max100\":%u,"
    "\"le\":%d,\"ls\":%u,\"lt\":%u,\"ld\":%u,\"pc\":%u}",
    (unsigned long)k,(unsigned long)stamp,why,dir,int(PyramidSpeed::legacyLevel(speed)),speed,(unsigned long)steps,(unsigned long)total,
    int(autoRun||s.freeRun),int(!autoRun&&s.restart),int(s.armed),left,unsigned(autoRun?0:s.deg),int(fault),int(resetFault),
    (unsigned long)bootStatus.reason,int(bootStatus.requested),int(bootStatus.result),int(bootStatus.seenLow),int(s.armed&&s.extraResume),int(evidence),
    net.lan().c_str(),int(s.sta),int(net.ap()),int(directConnection()),ssid,reconfig?5:net.status(),
    apname,current,int(s.openAP),int(s.openControls),int(secureSetup()),int(net.maintenance()),
    (unsigned long)glitches,flashDown,(unsigned long)deviceClock.utc(),deviceClock.source(),int(lightState),
    int(autoRun),(unsigned long)(secureSetup()?updateSeconds():0),
    int(p.motor.enabled),unsigned(p.motor.start),unsigned(p.motor.stop),unsigned(p.motor.days),unsigned(PyramidSpeed::legacyLevel(p.wheel100)),unsigned(p.wheel100),int(p.dir),
    int(ledBoard.connected),unsigned(ledBoard.inside),unsigned(ledBoard.candles),unsigned(s.sceneI),unsigned(s.sceneC),
    unsigned(s.driver),int(s.ledOn),unsigned(s.ledPct),int(s.configured),int(rebootNeeded),
    unsigned(s.gear.mode),unsigned(s.gear.motor10),unsigned(s.gear.wheel10),unsigned(s.gear.ratio1000),
    unsigned(s.gear.limit),unsigned(PyramidSpeed::top(s.gear,s.driver==DriverProfile::ULN2003)),
    int(p.light.enabled),unsigned(p.light.start),unsigned(p.light.stop),unsigned(p.light.days),unsigned(p.color));
  server.sendHeader("Cache-Control","no-store");
  server.send(code,"application/json",String(replyBuffer));
}
void changeWifi(){
  if(!secureSetup()){state(403);return;}
  if(motor.active||waiting||reconfig){state(409);return;}
  Settings s=store.cfg;
  if(!flagArg("sta",s.sta)||!flagArg("open",s.openAP)||!flagArg("public",s.openControls)
     || (s.openControls && !s.openAP)
     || !copyField(s.apname,sizeof(s.apname),server.arg("apname"),1,false) || !SettingsStore::acceptableName(s.apname)){
    state(400);return;
  }
  const String& ap=server.arg("apkey");
  if(ap.length()&&!copyField(s.apkey,sizeof(s.apkey),ap,8,true)){state(400);return;}
  if(s.sta){
    const String& name=server.arg("ssid");
    const String& psk=server.arg("psk");
    bool same=store.cfg.sta && name==store.cfg.ssid;
    if(!copyField(s.ssid,sizeof(s.ssid),name,1,false) ||
       ((!same||psk.length())&&!copyField(s.psk,sizeof(s.psk),psk,8,false))){state(400);return;}
  }else{
    memset(s.ssid,0,sizeof(s.ssid));memset(s.psk,0,sizeof(s.psk));
  }
  s.armed=false;
  if(!saveSettings(s)){state(409);return;}
  motor.halt(Step::READY); reconfig=true; applyStart=millis();
  state(200);
}
bool timeWindow(TimeWindow& w, const char* en,const char* start,const char* stop,const char* days){
  uint32_t a,b,mask;
  if(!flagArg(en,w.enabled) || !number(start,a) || !number(stop,b) || !number(days,mask)
      || a>=1440 || b>=1440 || a==b || mask<1 || mask>127)return false;
  w.start=a;w.stop=b;w.days=mask;
  return true;
}
void programRequest(const String& op){
  if(directConnection()&&!secureSetup()){state(403);return;}
  if(motor.active || waiting || fault || !(GPI&1U) || flashInput.down){state(409);return;}
  if(op=="clock"){
    uint32_t utc;
    if(!number("utc",utc)||!deviceClock.phone(utc)){state(400);return;}
    schedule.prime(utc);
  }else if(op=="lamp"){
    bool on;
    if(!flagArg("light",on)){state(400);return;}
    lightTarget=-1;pendingColor=255;lightState=on;
  }else{
    Settings s=store.cfg;
    Program& p=s.plan;
    uint32_t wheel100,color;
    if(!timeWindow(p.motor,"me","ms","mt","md") || !timeWindow(p.light,"le","ls","lt","ld")
       || !speedArg("plan100","pr",wheel100)||!number("pc",color)||color>255
       || (server.arg("pd")!="1" && server.arg("pd")!="-1")){state(400);return;}
    p.wheel100=wheel100;p.dir=server.arg("pd")=="1"?1:-1;p.color=color;
    if(!validProgram(p)){state(400);return;}
    s.armed=false;
    if(!saveSettings(s)){state(409);return;}
    schedule.prime(deviceClock.utc());
    pendingColor=255;lightTarget=-1;
    motor.halt(Step::READY);
    motor.done=0;motor.total=0;
  }
  state(200);
}
void dimmerRequest(const String& op){
  // Keine Gastbedienung der fest verdrahteten Leuchten im offenen Funknetz.
  if(guestControl()){state(403);return;}
  if(!outputsReady || rebootNeeded || motor.uln){state(409);return;}
  if(op=="lightProbe"){
    if(motor.active||waiting||ledBoard.connected){state(409);return;}
    state(ledBoard.begin()?200:503);
    return;
  }
  uint32_t a,b;
  if(!number("inside",a)||!number("candles",b)||a>100||b>100){state(400);return;}
  if(op=="lightSave"){
    if(!ledBoard.connected||motor.active||waiting||fault||!(GPI&1U)||flashInput.down){state(409);return;}
    Settings s=store.cfg;
    s.sceneI=a; s.sceneC=b;
    state(saveSettings(s)?200:409);
    return;
  }
  state(ledBoard.set(a,b)?200:503);
}
void statusDisplay(bool upload){
  const Settings& s=store.cfg;
  const auto pattern=upload ? StatusLed::Upload :
      (fault || (ledBoard.seen && !ledBoard.connected) || net.status()==4) ? StatusLed::Error :
      motor.active ? StatusLed::Running :
      (net.status()==1 || reconfig) ? StatusLed::Joining : StatusLed::Ready;
  StatusLed::service(pattern,s.ledOn,s.ledPct);
}
void hardwareRequest(){
  if(directConnection() && !secureSetup()){state(403);return;}
  if(rebootNeeded || motor.active || waiting || autoRun || fault || flashInput.down || !(GPI&1U)){state(409);return;}
  uint32_t id,pct;
  Settings s=store.cfg;
  if(!number("driver",id) || !DriverProfile::compatible(id,Step::stepsPerTurn) ||
     !flagArg("ledOn",s.ledOn) || !number("ledPct",pct) || !pct || pct>100){state(400);return;}
  // Ältere Clients dürfen LED oder Profil ohne neue Felder ändern.
  // Angegebene Antriebsdaten nur vollständig und ohne Abschneiden annehmen.
  bool gearChanged=false;
  if(server.hasArg("gearMode") || server.hasArg("motor10") ||
     server.hasArg("wheel10") || server.hasArg("ratio1000") || server.hasArg("motorLimit")){
    uint32_t mode,a,b,r,limit;
    if(!number("gearMode",mode)||mode>2||!number("motor10",a)||a>10000||
       !number("wheel10",b)||b>10000||!number("ratio1000",r)||r>30000||
       !number("motorLimit",limit)||limit>PyramidSpeed::maxMotor){state(400);return;}
    s.gear={uint16_t(a),uint16_t(b),uint16_t(r),uint8_t(mode),uint8_t(limit)};
    if(!PyramidSpeed::validGear(s.gear)){state(400);return;}
    gearChanged=!PyramidSpeed::sameGear(store.cfg.gear,s.gear);
    if(gearChanged && id==DriverProfile::ULN2003){state(400);return;}
  }
  const bool change=!s.configured || s.driver!=id || gearChanged;
  const bool pinChange=(motor.uln!=(id==DriverProfile::ULN2003));
  if(change)InstallProfile::disarm(s);
  s.driver=id; s.configured=true; s.ledPct=pct;
  InstallProfile::limitSpeeds(s);
  if(!saveSettings(s)){state(409);return;}
  if(change){
    schedule.prime(deviceClock.utc());motor.done=motor.total=0;
    motor.speed=s.wheel100;
    if(pinChange){
      // Kein Umschalten zwischen Motorphasen und I²C im laufenden Aufbau.
      idlePins();
      lightTarget=-1;pendingColor=255;
      rebootNeeded=true;
    }else if(!outputsReady)activatePins();
    else if(gearChanged)motor.gear=s.gear;
  }
  motor.halt(Step::READY);
  statusDisplay(false);
  state(200);
}
void command(){
  if(!allowed())return;
  if(server.header("X-Step")!="1"){server.send(403,"text/plain","Ungültige Anfrage");return;}
  serviceButton();
  finishRun();
  const String& op=server.arg("op");
  if(op=="stop"){
    stopMotor(Step::MANUAL);
    if(!fault && !outputsReady && !rebootNeeded && store.cfg.configured)activatePins();
    state(200);return;
  }
  if(rebootNeeded){state(409);return;}
  uint32_t k,at,wheel100;
  if(!number("k",k)||!number("at",at)){state(400);return;}
  if(k!=motor.key || uint32_t(millis()-at)>2500 || reconfig||pressed||waiting){state(409);return;}
  if(op=="dim"||op=="lightSave"||op=="lightProbe"){dimmerRequest(op);return;}
  if(op=="hardware"){hardwareRequest();return;}
  if(op=="wifi"){changeWifi();return;}
  if(op=="clock"||op=="lamp"||op=="program"){programRequest(op);return;}
  if(autoRun){state(409);return;}
  if(!speedArg("wheel100","rpm",wheel100)){state(400);return;}
  if(op=="start"){
    if(!outputsReady || rebootNeeded || !store.cfg.configured || motor.active||fault||!(GPI&1U)){state(409);return;}
    uint32_t deg;
    Settings s=store.cfg;
    if(!number("deg",deg)||deg>3600 || (server.arg("dir")!="1"&&server.arg("dir")!="-1")
        || !flagArg("free",s.freeRun) || !flagArg("restart",s.restart) || (s.restart&&!s.freeRun)){
      state(400);return;
    }
    if(s.restart&&guestControl()){state(403);return;}
    s.extraResume=false;
    if(server.hasArg("extraResume") && !flagArg("extraResume",s.extraResume)){state(400);return;}
    if(s.extraResume){
      if(!s.restart || deg!=0 || server.arg("confirmPower")!="yes"){state(400);return;}
      if(!PowerMarker::install()){state(409);return;}
    }
    s.armed=s.restart; s.deg=deg; s.wheel100=wheel100;s.dir=server.arg("dir")=="1"?1:-1;
    if(!saveSettings(s)){state(409);return;}
    bool ok=runMotor(false);
    state(ok?200:409);return;
  }
  if(op=="keep" || op=="speed"){
    bool freeUpdate=op=="speed",ok=false;
    {
      esp8266::InterruptLock lock;
      ok=motor.keep(k,wheel100,micros(),freeUpdate);
    }
    if(ok&&freeUpdate&&wheel100!=store.cfg.wheel100){
      Settings s=store.cfg;s.wheel100=wheel100;
      if(!saveSettings(s)){stopMotor(Step::MANUAL);ok=false;}
    }
    state(ok?200:409);return;
  }
  state(400);
}

uint32_t effectiveCode(uint8_t id){
  if(id>=44)return 0;
  const Settings& s=store.cfg;
  return s.irCodes[id]?s.irCodes[id]:StepIR::code(s.irProfile,id);
}
void irReply(int status,uint8_t id){
  const uint32_t code=effectiveCode(id);
  snprintf(replyBuffer,sizeof(replyBuffer),
    "{\"ok\":%d,\"id\":%u,\"code\":\"%08lX\",\"custom\":%d,\"listen\":%d,\"rx\":\"%s\",\"profile\":%u}",
    int(status==200),unsigned(id),(unsigned long)code,int(id<44&&store.cfg.irCodes[id]!=0),
    0,"",unsigned(store.cfg.irProfile));
  server.sendHeader("Cache-Control","no-store");
  server.send(status,"application/json",String(replyBuffer));
}
bool hexCode(const String& text,uint32_t& result){
  if(text.length()!=8)return false;
  result=0;
  for(int i=0;i<8;i++){
    uint8_t c=text[i];
    if(c>='0'&&c<='9')c-='0';
    else if(c>='a'&&c<='f')c=c-'a'+10;
    else if(c>='A'&&c<='F')c=c-'A'+10;
    else return false;
    result=(result<<4)|c;
  }
  return !result||StepIR::valid(result);
}
void irRequest(bool post){
  if(!allowed())return;
  if(post&&server.header("X-Step")!="1"){irReply(403,255);return;}
  const String& op=server.arg("op");
  uint32_t id=255;
  bool has=number("id",id)&&id<44;
  if(post&&op=="cancel"){
    if(!secureSetup()){irReply(403,255);return;}
    irReply(200,has?id:255);return;
  }
  if(!has){irReply(400,255);return;}
  if(!post){irReply(200,id);return;}
  serviceButton();
  if(reconfig||pressed||waiting||rebootNeeded){irReply(409,id);return;}
  if(op=="send"){
    bool sent=ir.send(effectiveCode(id));
    if(sent){
      pendingColor=255;
      if(id==3){
        lightTarget=-1;
        if(lightState>=0)lightState=1-lightState;
      }
    }
    irReply(sent?200:409,id);return;
  }
  if(!secureSetup()){irReply(403,id);return;}
  if(motor.active||fault){irReply(409,id);return;}
  finishRun();
  if(op=="learn"){
    irReply(410,id);return; // D7 ist jetzt SCL. Keine Interrupts auf der Taktleitung.
  }
  if(op=="save"){
    uint32_t value=0;
    if(!hexCode(server.arg("code"),value)){irReply(400,id);return;}
    Settings s=store.cfg;s.irCodes[id]=value;s.armed=false;
    const bool ok=saveSettings(s);
    irReply(ok?200:409,id);return;
  }
  irReply(400,id);
}

// IR-Box mit nur einer Umschalttaste: nie ohne bekannten Ausgangszustand
// schalten. Wird ein Signal gesendet, ist der neue Zustand nur geschätzt.
void serviceLighting(){
  if(lightTarget<0 && pendingColor==255)return;
  const uint32_t elapsed=millis()-lightRequested;
  if(elapsed>5000 || fault || lightState<0){lightTarget=-1;pendingColor=255;return;}
  if(pressed||reconfig)return;
  if(lightTarget>=0){
    if(lightTarget!=lightState){
      if(!ir.send(effectiveCode(3)))return;
      lightState=lightTarget;
      lightRequested=millis();
    }
    lightTarget=-1;
    return;
  }
  if(pendingColor!=255 && lightState==1 && elapsed>=400 && ir.send(effectiveCode(pendingColor)))pendingColor=255;
}
void serviceProgram(){
  const uint32_t now=millis();
  if(uint32_t(now-lastPlanPoll)<100)return;
  lastPlanPoll=now;
  updateSeconds();
  deviceClock.network(net.status()==2);
  const uint32_t utc=deviceClock.utc();
  const Program& p=store.cfg.plan;
  const ScheduleEvents e=schedule.poll(p,utc);
  if(autoRun && (!utc || fault || e.stopMotor || !p.motor.enabled || uint32_t(now-planStarted)>=90000000UL))
    stopMotor(Step::MANUAL);
  if(fault || reconfig || rebootNeeded || pressed || !(GPI&1U))return;
  if(e.startMotor && outputsReady && !rebootNeeded && !motor.active && !waiting && store.cfg.configured)runMotor(true);
  if((e.startLight || e.stopLight) && lightState>=0){
    lightTarget=e.startLight?1:0;pendingColor=e.startLight?p.color:255;
    lightRequested=millis();
  }
}
void setup(){
  rebootNeeded=false;
  idlePins();
  StatusLed::begin();
  autoRun=updateWindow=false;pendingColor=255;lightState=lightTarget=-1;
  lastPlanPoll=millis()-100;
  deviceClock.begin();schedule=TimerPlan{};
  pinMode(0,INPUT_PULLUP);
  Serial.begin(115200);
  ir.begin();
  timer1_isr_init();timer1_attachInterrupt(timerStep);
  waiting=false;
  bootStatus=ResumeStatus{};
  evidence=PowerMarker::NONE;
  bootStatus.reason=ESP.getResetInfoPtr()->reason;
  fault=!InstallProfile::boot(store,resetFault);
  bootStatus.requested=store.cfg.armed;
  if(fault)bootStatus.result=ResumeStatus::STORAGE;
  else if(!store.cfg.configured && bootStatus.requested)bootStatus.result=ResumeStatus::BLOCKED;
  if(fault || !store.cfg.configured){
    InstallProfile::disarm(store.cfg);
    store.cfg.configured=false;
  }else activatePins();
  const Settings& s=store.cfg;
  motor.speed=s.wheel100;motor.dir=s.dir;
  if(s.armed){
    bool eligible=bootStatus.reason==REASON_DEFAULT_RST;
    if(s.extraResume && s.freeRun && s.restart && !s.deg){
      // Ein externer Reset reicht allein nie als Freigabe.
      if(bootStatus.reason==6){
        evidence=PowerMarker::inspect();
        eligible=evidence==PowerMarker::LOST;
      }
      if(eligible && !PowerMarker::install()){
        evidence=PowerMarker::ERROR_RTC;
        eligible=false;
      }
    }
    if(!fault && outputsReady && s.freeRun && s.restart && eligible){
      waiting=true;
      bootStatus.result=ResumeStatus::PENDING;
      bootStatus.sample(micros(),!(GPI&1U));
      motor.why=Step::COUNTDOWN;
    }else{
      bootStatus.result=bootStatus.reason!=REASON_DEFAULT_RST ? ResumeStatus::RESET_BLOCK : ResumeStatus::BLOCKED;
      stopMotor(Step::MANUAL);
    }
  }
  applyNetwork(false);
  motor.key=os_random()|1U;
  server.collectHeaders("X-Step");
  server.on("/",HTTP_GET,[](){
    if(!allowed())return;
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("X-Frame-Options","DENY");
    server.sendHeader("Referrer-Policy","no-referrer");
    server.sendHeader("Content-Security-Policy","default-src 'self'; connect-src 'self' https://raw.githubusercontent.com/ceromihalik-dev/CM-StepControl/main/; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
    server.send_P(200,PSTR("text/html; charset=utf-8"),PAGE);
  });
  server.on("/api",HTTP_GET,[](){if(allowed())state(200);});
  server.on("/api",HTTP_POST,command);
  server.on("/ir",HTTP_GET,[](){irRequest(false);});
  server.on("/ir",HTTP_POST,[](){irRequest(true);});
#ifdef ESP8266
  installIcons(server);
  server.on("/update",HTTP_POST,[](){
    bool access=allowUpdate();
    const bool ok=otaUpload.finish(access && server.args()==0);
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("Connection","close");
    server.send(ok?200:access?400:403,"text/plain; charset=utf-8",otaUpload.message());
    if(ok){
      ledBoard.inhibit();
      updateWindow=false;
      server.client().flush(1000);
      delay(650);
      ESP.restart();
    }
  },[](){
    const bool permit=allowUpdate();
    if(permit && server.upload().status==UPLOAD_FILE_START)statusDisplay(true);
    otaUpload.receive(server.upload(),permit);
  });
#endif
  server.onNotFound([](){server.send(404,"text/plain","CM StepControl");});
  server.begin();
  waitStart=millis();
  if(!s.configured)Serial.println(F("CM StepControl 1.10.4 Profil auswaehlen"));
  else if(motor.uln)Serial.println(F("CM StepControl 1.10.4 28BYJ-48 ULN2003"));
  else Serial.println(F("CM StepControl 1.10.4 NEMA 17 TMC2209"));
}
void loop(){
  serviceMotor();
  if(reconfig && uint32_t(millis()-applyStart)>=1500){
    reconfig=false;applyNetwork(true);
  }
  net.loop();
  serviceProgram();
  serviceLighting();
  ledBoard.service();
  statusDisplay(false);
  server.handleClient();
#ifdef ESP8266
  otaUpload.reset();
#endif
  yield();
}
