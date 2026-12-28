#include "../CM_StepControl/CM_StepControl.ino"
void increment(uint64_t delta){
 uint64_t end=clockUs+delta;
 while(nextDue&&nextDue<=end){
   clockUs=nextDue;nextDue=0;timerStep();
   if(motor.uln)assert(signals==(motor.active?motor.masks[motor.phase]:0));
   else if(motor.active)assert(signals==(motor.dir>0?Step::dirMask:0));
   else assert(signals==Step::disableMask);
 }
 clockUs=end;loop();
}
extern "C" const char* call(const char *args, int ms){
 increment(ms*1000ull);server.vals.clear();
 String input(args);
 while(!input.empty()) {
  auto end=input.find('&');String pair=input.substr(0,end);
  auto sep=pair.find('=');
  server.vals[pair.substr(0,sep)]=pair.substr(sep+1);
  if(end==String::npos)break;
  input=input.substr(end+1);
 }
 if(server.vals.count("ir"))irRequest(server.vals["ir"]=="1");
 else if(!*args) state(200);else command();
 return server.response.c_str();
}
extern "C" int code(){return server.status;}
extern "C" int initDevice(){
 ESP.install(0);setup();
 assert(pinModes[D1]==OUTPUT&&pinModes[D2]==OUTPUT&&pinModes[D5]==OUTPUT&&pinModes[D0]==OUTPUT&&oeLevel==HIGH);
 return signals!=Step::disableMask;
}
extern "C" void reboot(int reason){
 clockUs=nextDue=0;signals=0;GPI=1;
 ESP.reset.reason=reason;
 ir=StepIR{};motor=Step::Motor{};store=SettingsStore{};net=StepNetwork{};WiFi=MockNetwork{};
 waiting=reconfig=fault=needFinish=pressed=apOpened=restored=false;
 flashInput=FlashInput{};
 server=ESP8266WebServer(80);setup();
}
extern "C" void elapse(int ms){increment(ms*1000ull);}
extern "C" void connectLAN(){WiFi.join();increment(250000);}
extern "C" void pressFlash(int ms){
 GPI=0;loop();
 for(int i=0;i<ms;++i)elapse(1);
 GPI=1;loop();elapse(10);
}
extern "C" void irInput(uint32_t value){
 if(!isr)return;
 isr(isrObj);clockUs+=13500;isr(isrObj);
 for(uint32_t bit=0x80000000u;bit;bit>>=1){
  clockUs+=(bit&value)?2250:1125;isr(isrObj);
 }
 loop();
}
#ifndef SHARE
int main(){
 assert(!initDevice());assert(!motor.active&&!fault&&!waiting&&net.ap());
 auto req=[](String s,int expected){call(s.c_str(),0);if(server.status!=expected)fprintf(stderr,"Got %d instead of %d in %s\n",server.status,expected,s.c_str());assert(server.status==expected);};
 auto now=[](){return "&k="+std::to_string(motor.key)+"&at="+std::to_string(millis());};
 auto st=[&](int angle,int rpm,int dir,int f=0,int r=0){return "op=start&deg="+std::to_string(angle)+"&rpm="+std::to_string(rpm)+"&dir="+std::to_string(dir)+"&free="+std::to_string(f)+"&restart="+std::to_string(r)+now();};
 server.host="remotehost";req(st(90,3,1),403);server.host="192.168.4.1";
 server.xstep="";req(st(90,3,1),403);server.xstep="1";
 for(auto s:{st(3601,3,1),st(120,9,1),st(120,0,1),st(120,3,0),st(120,3,-2),st(-1,3,-1),st(1,-1,1),st(0,3,1,0,1),st(1,1,1)+"&k=4294967296"})req(s,400);
 req(st(90,3,1)+"&k=0",409);
 String old=st(90,3,1);increment(3000000);req(old,409);
 assert(signals==Step::disableMask);puts("PASS boot, stale/invalid requests, host and control header");
 assert(Step::toSteps(360)==3200 && Step::period(25)==18766 && Step::period(200)==2346);
 for(int dir:{1,-1}){
   uint32_t before=edges;
   String start=st(90,3,dir);req(start,200);req(start,409);
   assert(signals==(dir>0?Step::dirMask:0));
   increment(Step::loadUs-1);assert(edges==before);
   for(int i=1;i<=800;i++){
     if(!(i%80)) req("op=keep&rpm=3"+now(),200);
     increment(nextDue-clockUs);
     assert(signals==(dir>0?Step::dirMask:0)&&edges==before+uint32_t(i));
   }
   assert(motor.actualUs==Step::period(25));
   increment(20000);assert(signals==Step::disableMask);assert(!motor.active);
   assert(motor.why==Step::COMPLETE && motor.done==800 && edges==before+800);
 }
 puts("PASS TMC2209 ENN, 45 ms preload, 800 STEP edges for 90 deg in both directions, release, no double start");
 req(st(0,8,1,1),200);
 uint32_t prevUs=motor.actualUs;
 for(int i=1;i<=280;i++){
   increment(nextDue-clockUs);
   assert(prevUs>=motor.actualUs&&motor.actualUs>=Step::period(200));
   prevUs=motor.actualUs;
 }
 assert(prevUs==Step::period(200));
 req("op=speed&rpm=1"+now(),200);
 for(int i=1;i<=280;i++){
   increment(nextDue-clockUs);
   assert(prevUs<=motor.actualUs&&motor.actualUs<=Step::period(25));
   prevUs=motor.actualUs;
 }
 assert(prevUs==Step::period(25));
 req("op=stop",200);
 puts("PASS monotonic 0.25..2.00..0.25 pyramid rpm ramps with changing speed requests");
 for(int v=1;v<=8;v++)for(int a:{1,45,180,360,3600}){
  req(st(a,v,1),200);
  for(int n=0;motor.active&&n<2100;n++){
   req("op=keep&rpm="+std::to_string(v)+now(),200);increment(320000);
  }
  assert(motor.why==Step::COMPLETE&&motor.done==Step::toSteps(a)&&signals==Step::disableMask);
 }
 puts("PASS 40 angle/speed combinations");
 for(int v=1;v<=8;v++)for(int dir:{-1,1}){
   req(st(0,v,dir,1,1),200);
   uint32_t glitches=flashInput.glitches;
   int saved=ESP.writes;
   for(int ms:{1,3,7,10,19,24}){
     elapse(520);
     pressFlash(ms);
     assert(motor.active&&motor.total==0&&flashInput.glitches==++glitches);
   }
   elapse(600000);
   assert(motor.active&&motor.done>=3200U*10*v&&motor.why==Step::MOTION&&!(signals&Step::disableMask)&&ESP.writes==saved);
   // During a blocking web request only timerStep() can see this press.
   GPI=0;
   const auto lowAt=clockUs;
   for(int n=0;n<40 && motor.active;++n) {
     assert(nextDue);clockUs=nextDue;nextDue=0;timerStep();
   }
   assert(!motor.active&&signals==Step::disableMask&&motor.why==Step::BUTTON);
   assert(clockUs-lowAt>=25000&&clockUs-lowAt<=65000);
   uint32_t stopKey=motor.key;
   loop();assert(pressed&&!store.cfg.armed&&motor.key==stopKey);
   GPI=1;loop();assert(!pressed);
 }
 puts("PASS 0.25..2.00 pyramid rpm in both directions, 10 minutes each, 96 short pulses rejected, 16 physical stops via ISR during blocked loop");
 // A single short LOW read by timer only, while free run is active.
 req(st(0,5,1,1,1),200);elapse(3450);
 assert(motor.done>800 && motor.done<920);
 GPI=0;clockUs=nextDue;nextDue=0;timerStep();GPI=1;
 assert(motor.active);elapse(15000);assert(motor.active&&motor.done>3200);
 req("op=stop",200);
 GPI=0;req(st(0,5,1,1,1),409);GPI=1;loop();assert(signals==Step::disableMask&&!store.cfg.armed);
 req(st(0,5,1,1,1),200);reboot(0);elapse(1000);pressFlash(60);elapse(11000);
 assert(!waiting&&!motor.active&&signals==Step::disableMask&&!store.cfg.armed&&motor.why==Step::BUTTON);
 // Candidate timeout, HIGH must reset the filter even at micros rollover.
 FlashInput test;
 assert(!test.sample(0xffffff00U,true));assert(!test.sample(1,true));
 assert(!test.sample(10000,false));assert(test.glitches==1);
 assert(!test.sample(10001,true));assert(!test.sample(50001,true));
 assert(!test.sample(65001,true));assert(test.sample(75001,true));
 assert(!test.sample(75002,false));
 assert(!test.sample(0xffffd8f0U,true));assert(!test.sample(0,true));assert(test.sample(15000,true));
 puts("PASS 1.25 pyramid rpm after 3450 ms, single timer sample ignored, raw start lockout, countdown stop, micros rollover and interrupted sampling");
 req(st(0,1,-1),200);increment(280000);req("op=keep&rpm=8"+now(),200);increment(1300000);assert(motor.actualUs==Step::period(200));req("op=stop",200);assert(signals==Step::disableMask);
 clockUs=(1ull<<32)-30000;
 req(st(0,8,1),200);String k=now();increment(1599999);assert(motor.active);increment(20000);assert(!motor.active&&motor.why==Step::LOST&&signals==Step::disableMask);
 req("op=keep&rpm=8"+k,409);assert(signals==Step::disableMask);
 clockUs=(1ull<<32)*1000-1000;old=st(60,4,1);increment(50000);req(old,200);
 reboot(0);assert(!waiting&&!motor.active);
 puts("PASS supervised run, manual stop, heartbeat loss, timer wraparound and power on");
 req(st(0,6,-1,1,0),200);int before=ESP.writes;elapse(3600000);
 assert(motor.active&&motor.done>=uint32_t(3600000000U/Step::period(150))-300&&ESP.writes==before);reboot(0);
 elapse(15000);assert(!motor.active&&!waiting&&store.cfg.wheel100==150&&store.cfg.freeRun&&store.cfg.dir==-1);
 req(st(0,3,-1,1,1),200);
 req("op=keep&rpm=8"+now(),409);req("op=speed&rpm=7"+now(),200);elapse(60000);
 assert(motor.active&&motor.speed==175&&store.cfg.armed);
 reboot(0);assert(waiting&&motor.why==5&&signals==Step::disableMask);elapse(9999);assert(signals==Step::disableMask);
 elapse(1);assert(!waiting&&motor.active&&motor.speed==175&&motor.dir==-1&&motor.total==0);
 elapse(50000);assert(motor.active);
 req("op=stop",200);assert(!store.cfg.armed&&!motor.active&&signals==Step::disableMask);
 reboot(0);elapse(11000);assert(!motor.active&&signals==Step::disableMask);
 puts("PASS independent continuous operation, no periodic writes, speed restore, countdown, disarming");
 req(st(90,3,1,1,1),200);elapse(1000);assert(motor.done>0&&motor.done<800);
 reboot(0);elapse(10001);elapse(6000);assert(motor.done==800&&!store.cfg.armed&&!motor.active);
 reboot(0);elapse(11000);assert(signals==Step::disableMask);
 req(st(0,3,1,1,1),200);reboot(0);req("op=stop",200);elapse(12000);
 assert(!motor.active&&!store.cfg.armed);
 for(int r:{1,2,3,4,5,6}){req(st(0,4,1,1,1),200);reboot(r);elapse(10500);assert(!waiting&&signals==Step::disableMask&&!store.cfg.armed);}
 puts("PASS interrupted relative angle, completed angle, countdown cancelled, reset causes");
 String wifi="op=wifi&apname=CM-StepControl&open=0&public=0&sta=1&ssid=TestWifi&psk=abcdefgh&apkey=Direct9876";
 req(st(0,8,1,1,1),200);req(wifi+now(),409);pressFlash(80);assert(signals==Step::disableMask&&!store.cfg.armed&&motor.why==6);
 req("op=wifi&apname=CM-StepControl&open=0&public=0&sta=0&apkey=short"+now(),400);
 req("op=wifi&apname=CM-StepControl&open=0&public=0&sta=1&ssid=TestWifi&psk="+now(),400);
 req(wifi+now(),200);assert(server.response.find("Direct9876")==String::npos&&server.response.find("abcdefgh")==String::npos);
 assert(reconfig);elapse(1510);assert(net.ap()&&net.status()==1&&WiFi.key=="Direct9876");
 elapse(21000);assert(net.status()==3&&net.ap());elapse(40000);
 connectLAN();assert(net.status()==2&&net.lan()=="192.168.178.42");
 WiFi.clients=1;elapse(65000);assert(net.ap());WiFi.clients=0;elapse(61000);assert(!net.ap());
 server.home=true;server.host="cm-stepcontrol.local";req(st(0,4,1,1,1),401);
 server.auth=true;req(wifi+now(),403);req(st(0,4,1,1,1),200);assert(motor.active);
 WiFi.connected=false;elapse(300);elapse(21000);assert(motor.active&&net.ap()&&net.status()==3);
 reboot(0);assert(!net.ap()&&net.status()==1);elapse(10500);assert(motor.active);elapse(10500);assert(net.ap()&&net.status()==3&&motor.active);
 req("op=stop",200);reboot(0);connectLAN();assert(!motor.active&&!net.ap());
 GPI=0;for(int n=0;n<50;++n)elapse(1);elapse(3100);assert(net.ap());elapse(9000);assert(!store.cfg.sta&&!store.cfg.armed&&WiFi.key==KENNWORT);
 GPI=1;elapse(100);assert(net.ap()&&net.status()==0);
 puts("PASS STA, fallback, idle AP close, LAN login gate, cold boot offline, physical stop and reset");
 assert(!store.cfg.configured);req(st(0,5,1,1,1),409);
 req("op=hardware&driver=1&ledOn=1&ledPct=25"+now(),200);
 req(st(0,5,1,1,1),200);ESP.bytes[0]^=1;ESP.bytes[4096]^=1;reboot(0);assert(fault&&!outputsReady&&pinModes[D5]==INPUT&&!waiting);req(st(0,3,1,1,1),409);req("op=stop",200);assert(!fault);
 reboot(0);assert(!outputsReady&&pinModes[D5]==INPUT&&!waiting&&!fault);
 puts("PASS corrupted flash blocks restart, deliberate recovery through Stop");

 req("op=hardware&driver=0&ledOn=1&ledPct=25"+now(),200);
 String shared="op=wifi&apname=Mein Licht&sta=0&open=1&public=";
 req("op=wifi&apname=&sta=0&open=1&public=0"+now(),400);
 req("op=wifi&apname=Test&sta=0&open=0&public=1"+now(),400);
 req(shared+"0"+now(),200);elapse(1650);
 assert(net.isOpen() && !secureSetup() && WiFi.key.empty()&&WiFi.apname=="Mein Licht");
 assert(!strcmp(store.cfg.apkey,KENNWORT));
 req(st(0,4,1),401);server.auth=true;req(st(0,4,1),200);
 req("op=stop",200);req(shared+"1"+now(),403);
 assert(server.response.find(KENNWORT)==String::npos);
 pressFlash(3150);server.auth=false;
 assert(net.maintenance()&&secureSetup()&&WiFi.apname=="Mein Licht-Setup"&&WiFi.key==KENNWORT);
 req(shared+"1"+now(),200);elapse(1600);reboot(0);
 assert(net.ap()&&guestControl()&&WiFi.key.empty());
 req(st(0,3,-1,1,1),403);
 req(st(0,3,-1,1,0),200);elapse(8000);assert(motor.active);
 req("ir=1&op=send&id=4",200);assert(motor.active);req("op=stop",200);
 req(shared+"0"+now(),403);req("ir=1&op=learn&id=1",403);
 req("ir=1&op=save&id=2&code=00FF1AE5",403);
 pressFlash(3050);assert(secureSetup()&&net.maintenance());
 req("op=wifi&apname=Licht Österreich&sta=0&open=0&public=0&apkey=SafeTest123"+now(),200);
 elapse(1800);reboot(0);assert(WiFi.apname=="Licht Österreich"&&WiFi.key=="SafeTest123");
 puts("PASS open with/without web login, protected setup, no guest reconfiguration, saved Unicode SSID");
 req("ir=1&op=send&id=44",400);
 req("ir=1&op=save&id=4&code=abcdef00",400);
 req("ir=1&op=save&id=4&code=badinput",400);
 req("ir=1&op=learn&id=4",410);assert(!isr);
 req("ir=1&op=save&id=4&code=10EF27D8",200);
 reboot(0);assert(effectiveCode(4)==0x10EF27D8);
 req("ir=1&op=save&id=4&code=00000000",200);
 assert(effectiveCode(4)==0x00FF1AE5);
 req("ir=1&op=learn&id=3",410);assert(!isr);
 req(st(0,4,1,1,0),200);
 req("ir=1&op=learn&id=4",409);
 int wc=ESP.writes;
 for(int i=0;i<44;++i){
  elapse(150);req("ir=1&op=send&id="+std::to_string(i),200);
  assert(motor.active&&!(signals&(1u<<15)));
 }
 assert(ESP.writes==wc);req("op=stop",200);
 puts("PASS all 44 keys while running, D7 reserved, manual code, reset single key and validation");
}
#endif

#ifdef SHARE
extern "C" void clearRtcForTest(){memset(ESP.rtc,0,sizeof ESP.rtc);}
#endif
