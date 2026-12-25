// CM StepControl 1.4.0, NodeMCU 1.0 (ESP-12E), Arduino Core 3.1.2, 4 MB / 2 MB FS.
// Kein Dateisystem mounten. Zwei Sektoren im freien FS-Bereich sind reserviert.
// D1, D2, D5, D6 auf IN1..IN4. GND gemeinsam. Motorversorgung 5 V am Treiber.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <interrupts.h>
#include "Motion.h"
#include "Config.h"
#include "Page.h"
#include "Settings.h"
#include "Network.h"
#include "Infrared.h"
#include "TimeControl.h"
#ifdef ESP8266
#include "LocalUpdate.h"
#include "ChristmasIcon.h"
LocalUpdate otaUpload;
#endif
DeviceClock deviceClock;
TimerPlan schedule;
bool autoRun=false, updateWindow=false;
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
uint8_t learnId=255;
static char replyBuffer[1220]; // nur aus den synchronen HTTP-Handlern verwenden
ESP8266WebServer server(80);
constexpr uint32_t countdownMs=10000;
bool waiting=false, reconfig=false, fault=false, needFinish=false;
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
    // knapp 15 ms. Bei 25 ms sind mindestens drei LOW-Abfragen erforderlich.
    if(!sensing || uint32_t(now-last)>20000U){
      since=now;
      sensing=true;
    }
    last=now;
    if(uint32_t(now-since)>=25000U)down=true;
    return down;
  }
} flashInput;

// Die Timer-ISR prüft den FLASH-Taster auch dann, wenn der Webserver wartet.
void IRAM_ATTR timerStep() {
  const uint32_t now=micros();
  if(flashInput.sample(now,!(GPI&1U)) && motor.active)motor.halt(Step::BUTTON);
  const uint32_t interval=motor.tick(now);
  if(!interval){GPOC=Step::all;return;}
  const uint32_t mask=motor.masks[motor.phase];
  GPOC=Step::all & ~mask;
  GPOS=mask;
  timer1_write(interval*5);
}

bool saveSettings(const Settings& candidate) {
  fault=!store.save(candidate);
  return !fault;
}
void finishRun(){
  if(!needFinish || motor.active || waiting)return;
  needFinish=false;
  // Eine Zeitfahrt ändert weder die manuellen Werte noch den Wiederanlauf.
  if(autoRun){
    autoRun=false;
    motor.speed=store.cfg.rpm;
    motor.dir=store.cfg.dir;
    return;
  }
  Settings s=store.cfg;
  s.armed=false;
  s.rpm=motor.speed;
  saveSettings(s);
}
void stopMotor(uint8_t why){
  waiting=false;
  {
    esp8266::InterruptLock lock;
    timer1_disable();
    motor.halt(why);
    GPOC=Step::all;
  }
  digitalWrite(LED_BUILTIN,HIGH);
  needFinish=true;
  finishRun();
}
bool runMotor(bool timed){
  ir.cancel(); learnId=255;
  const Settings& s=store.cfg;
  bool started=false;
  {
    esp8266::InterruptLock lock;
    if(!fault && !pressed && !flashInput.down && (GPI&1U)){
      started=timed ? motor.start(motor.key,s.plan.dir,s.plan.rpm,0,micros(),true)
                    : motor.start(motor.key,s.dir,s.rpm,s.deg,micros(),s.freeRun);
      if(started){
        needFinish=true;
        autoRun=timed;
        if(timed)planStarted=millis();
        GPOS=motor.masks[motor.phase];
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
  ir.cancel(); learnId=255;
  net.begin(s.apkey,s.sta,s.ssid,s.psk,window,s.apname,s.openAP);
}
void serviceButton(){
  uint32_t now=millis();
  bool confirmed;
  {
    esp8266::InterruptLock lock;
    confirmed=flashInput.sample(micros(),!(GPI&1U));
  }
  if(!confirmed){pressed=false;return;}
  if(!pressed){
    pressed=true;pressedAt=now;apOpened=false;restored=false;
    // Der Timer hat ggf. bereits gestoppt und die Ausgänge freigegeben.
    if(motor.active || waiting || motor.why!=Step::BUTTON)stopMotor(Step::BUTTON);
    else finishRun();
  }
  if(!apOpened && uint32_t(now-pressedAt)>=3000){
    apOpened=true;ir.cancel();learnId=255;net.secureSetup();
    updateWindow=true;updateAt=now;
  }
  if(!restored && uint32_t(now-pressedAt)>=12000){
    restored=true;reconfig=false;
    updateWindow=false;lightState=-1;lightTarget=-1;pendingColor=255;
    const Settings clean=defaultSettings();
    if(saveSettings(clean)){
      motor.speed=clean.rpm; motor.dir=clean.dir;
      motor.done=0;motor.total=0;
      applyNetwork(true);
    }
  }
}
void serviceMotor(){
  serviceButton();
  if(waiting){
    uint32_t elapsed=millis()-waitStart;
    digitalWrite(LED_BUILTIN,(elapsed/250)&1);
    if(elapsed>=countdownMs){
      waiting=false;
      digitalWrite(LED_BUILTIN,HIGH);
      if(store.cfg.armed && store.cfg.restart && store.cfg.freeRun && !fault)runMotor(false);
      else stopMotor(Step::MANUAL);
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
    if(h.length()<7||strncmp(h.c_str(),"Digest ",7)!=0||!server.authenticate("cm",store.cfg.apkey)){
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
  if(!updateSeconds() || !secureSetup() || motor.active || autoRun || waiting || pressed ||
    fault || flashInput.down || !(GPI&1U) || store.cfg.armed || ir.listening() ||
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
    "{\"k\":%lu,\"time\":%lu,\"reason\":%d,\"dir\":%d,\"rpm\":%d,\"done\":%lu,\"total\":%lu,"
    "\"free\":%d,\"restart\":%d,\"armed\":%d,\"wait\":%u,\"deg\":%u,\"fault\":%d,"
    "\"lan\":\"%s\",\"sta\":%d,\"ap\":%d,\"direct\":%d,\"ssid\":\"%s\",\"net\":%d,"
    "\"apname\":\"%s\",\"apcurrent\":\"%s\",\"open\":%d,\"public\":%d,\"setup\":%d,\"maintain\":%d,"
    "\"glitches\":%lu,\"flash\":%d,\"utc\":%lu,\"clock\":%d,\"light\":%d,\"autoRun\":%d,\"ota\":%lu,"
    "\"me\":%d,\"ms\":%u,\"mt\":%u,\"md\":%u,\"pr\":%u,\"pd\":%d,"
    "\"le\":%d,\"ls\":%u,\"lt\":%u,\"ld\":%u,\"pc\":%u}",
    (unsigned long)k,(unsigned long)stamp,why,dir,speed,(unsigned long)steps,(unsigned long)total,
    int(autoRun||s.freeRun),int(!autoRun&&s.restart),int(s.armed),left,unsigned(autoRun?0:s.deg),int(fault),
    net.lan().c_str(),int(s.sta),int(net.ap()),int(directConnection()),ssid,reconfig?5:net.status(),
    apname,current,int(s.openAP),int(s.openControls),int(secureSetup()),int(net.maintenance()),
    (unsigned long)glitches,flashDown,(unsigned long)deviceClock.utc(),deviceClock.source(),int(lightState),
    int(autoRun),(unsigned long)(secureSetup()?updateSeconds():0),
    int(p.motor.enabled),unsigned(p.motor.start),unsigned(p.motor.stop),unsigned(p.motor.days),unsigned(p.rpm),int(p.dir),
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
  ir.cancel();learnId=255;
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
    uint32_t rpm,color;
    if(!timeWindow(p.motor,"me","ms","mt","md") || !timeWindow(p.light,"le","ls","lt","ld")
       || !number("pr",rpm)||rpm<1||rpm>8||!number("pc",color)||color>255
       || (server.arg("pd")!="1" && server.arg("pd")!="-1")){state(400);return;}
    p.rpm=rpm;p.dir=server.arg("pd")=="1"?1:-1;p.color=color;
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
void command(){
  if(!allowed())return;
  if(server.header("X-Step")!="1"){server.send(403,"text/plain","Ungültige Anfrage");return;}
  serviceButton();
  finishRun();
  const String& op=server.arg("op");
  if(op=="stop"){stopMotor(Step::MANUAL);state(200);return;}
  uint32_t k,at,rpm;
  if(!number("k",k)||!number("at",at)){state(400);return;}
  if(k!=motor.key || uint32_t(millis()-at)>2500 || reconfig||pressed||waiting){state(409);return;}
  if(op=="wifi"){changeWifi();return;}
  if(op=="clock"||op=="lamp"||op=="program"){programRequest(op);return;}
  if(autoRun){state(409);return;}
  if(!number("rpm",rpm)||rpm<1||rpm>8){state(400);return;}
  if(op=="start"){
    if(motor.active||fault||!(GPI&1U)){state(409);return;}
    uint32_t deg;
    Settings s=store.cfg;
    if(!number("deg",deg)||deg>3600 || (server.arg("dir")!="1"&&server.arg("dir")!="-1")
        || !flagArg("free",s.freeRun) || !flagArg("restart",s.restart) || (s.restart&&!s.freeRun)){
      state(400);return;
    }
    if(s.restart&&guestControl()){state(403);return;}
    s.armed=s.restart; s.deg=deg; s.rpm=rpm;s.dir=server.arg("dir")=="1"?1:-1;
    if(!saveSettings(s)){state(409);return;}
    bool ok=runMotor(false);
    state(ok?200:409);return;
  }
  if(op=="keep" || op=="speed"){
    bool freeUpdate=op=="speed",ok=false;
    {
      esp8266::InterruptLock lock;
      ok=motor.keep(k,rpm,micros(),freeUpdate);
    }
    if(ok&&freeUpdate&&rpm!=store.cfg.rpm){
      Settings s=store.cfg;s.rpm=rpm;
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
  const bool activeLearn=secureSetup()&&learnId==id&&id<44;
  char rx[10]={};
  if(activeLearn&&ir.received())snprintf(rx,sizeof(rx),"%08lX",(unsigned long)ir.received());
  snprintf(replyBuffer,sizeof(replyBuffer),
    "{\"ok\":%d,\"id\":%u,\"code\":\"%08lX\",\"custom\":%d,\"listen\":%d,\"rx\":\"%s\",\"profile\":%u}",
    int(status==200),unsigned(id),(unsigned long)code,int(id<44&&store.cfg.irCodes[id]!=0),
    int(activeLearn&&ir.listening()),rx,unsigned(store.cfg.irProfile));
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
  ir.loop();
  const String& op=server.arg("op");
  uint32_t id=255;
  bool has=number("id",id)&&id<44;
  if(post&&op=="cancel"){
    if(!secureSetup()){irReply(403,255);return;}
    ir.cancel();learnId=255;irReply(200,has?id:255);return;
  }
  if(!has){irReply(400,255);return;}
  if(!post){irReply(200,id);return;}
  serviceButton();
  if(reconfig||pressed||waiting){irReply(409,id);return;}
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
    learnId=id;ir.listen();irReply(200,id);return;
  }
  if(op=="save"){
    uint32_t value=0;
    if(!hexCode(server.arg("code"),value)){irReply(400,id);return;}
    ir.cancel();learnId=255;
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
  if(fault || reconfig || pressed || !(GPI&1U))return;
  if(e.startMotor && !motor.active && !waiting && !ir.listening())runMotor(true);
  if((e.startLight || e.stopLight) && lightState>=0){
    ir.cancel();learnId=255;
    lightTarget=e.startLight?1:0;pendingColor=e.startLight?p.color:255;
    lightRequested=millis();
  }
}
void setup(){
  autoRun=updateWindow=false;pendingColor=255;lightState=lightTarget=-1;
  lastPlanPoll=millis()-100;
  deviceClock.begin();schedule=TimerPlan{};
  for(uint8_t p:{D1,D2,D5,D6}){digitalWrite(p,LOW);pinMode(p,OUTPUT);}
  GPOC=Step::all;
  pinMode(0,INPUT_PULLUP);
  digitalWrite(LED_BUILTIN,HIGH);pinMode(LED_BUILTIN,OUTPUT);
  Serial.begin(115200);
  ir.begin();
  timer1_isr_init();timer1_attachInterrupt(timerStep);
  fault=!store.load();
  const Settings& s=store.cfg;
  motor.speed=s.rpm;motor.dir=s.dir;
  if(s.armed){
    if(!fault && s.freeRun && s.restart && ESP.getResetInfoPtr()->reason==REASON_DEFAULT_RST && (GPI&1U)){
      waiting=true;
      motor.why=Step::COUNTDOWN;
    }else stopMotor(Step::MANUAL);
  }
  applyNetwork(false);
  motor.key=os_random()|1U;
  server.collectHeaders("X-Step");
  server.on("/",HTTP_GET,[](){
    if(!allowed())return;
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("X-Frame-Options","DENY");
    server.sendHeader("Content-Security-Policy","default-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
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
      updateWindow=false;
      server.client().flush(1000);
      delay(650);
      ESP.restart();
    }
  },[](){
    otaUpload.receive(server.upload(),allowUpdate());
  });
#endif
  server.onNotFound([](){server.send(404,"text/plain","CM StepControl");});
  server.begin();
  waitStart=millis();
  Serial.println(F("CM StepControl 1.4.0"));
}
void loop(){
  serviceMotor();
  ir.loop();
  if(reconfig && uint32_t(millis()-applyStart)>=1500){
    reconfig=false;applyNetwork(true);
  }
  net.loop();
  serviceProgram();
  serviceLighting();
  server.handleClient();
#ifdef ESP8266
  otaUpload.reset();
#endif
  yield();
}
