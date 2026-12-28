#include "../CM_StepControl/Settings.h"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <array>
#include "migration.h"

Settings full() {
  Settings s=defaultSettings();
  s.sta=true;s.freeRun=true;s.restart=true;s.armed=true;s.dir=-1;s.wheel100=200;s.deg=0;
  strcpy(s.apkey,"private-ap");
  strcpy(s.ssid,"Local WiFi");
  strcpy(s.psk,"my test phrase");
  s.openAP=true;s.openControls=true;s.irProfile=2;
  strcpy(s.apname,"Licht und Motor");
  for(int i=0;i<48;i++)s.irCodes[i]=0x01230000u+i;
  s.plan.motor=TimeWindow{3,1439,1,true};
  s.plan.light=TimeWindow{1234,60,101,true};
  s.plan.color=4;s.plan.dir=-1;s.plan.wheel100=25;
  return s;
}
void testPlan(){
  ESP=FakeEsp{}; SettingsStore db;assert(db.load());
  const Program p=db.cfg.plan;
  for(auto w:{p.motor,p.light}){
    assert(!w.enabled && w.days==127 && w.start==960 && w.stop==1320);
  }
  assert(p.wheel100==100&&p.dir==1&&p.color==255);
  auto s=full();assert(db.save(s));assert(db.load()&&sameProgram(db.cfg.plan,s.plan));
  for(int i=0;i<2;++i){
    for(int field=0;field<5;++field){
      s=full();
      TimeWindow& w=i==0?s.plan.motor:s.plan.light;
      switch(field){
        case 0:w.start=1440;break;
        case 1:w.stop=1440;break;
        case 2:w.stop=w.start;break;
        case 3:w.days=0;break;
        case 4:w.days=128;break;
      }
      assert(!db.save(s));w.enabled=false;assert(!db.save(s));
    }
  }
  s=full();
  for(int i=0;i<=255;++i){
    s.plan.color=i;
    assert(db.save(s)==((i>=4&&i<=23)||i==255));
    if(validProgram(s.plan))assert(db.load()&&db.cfg.plan.color==i);
  }
  s=full();s.plan.wheel100=0;assert(!db.save(s));s.plan.wheel100=201;assert(!db.save(s));
  s=full();s.plan.dir=0;assert(!db.save(s));s.plan.dir=-2;assert(!db.save(s));
  s=full();s.plan.motor.enabled=false;assert(db.save(s));assert(db.load()&&sameProgram(s.plan,db.cfg.plan));
  s.plan.light.enabled=false;assert(db.save(s));assert(db.load()&&sameProgram(s.plan,db.cfg.plan));
  printf("PASS V7 schedule defaults, enabled flags, overnight periods, weekdays, speed, direction and all 256 color values\n");
}
void testGear(){
  ESP=FakeEsp{}; SettingsStore db;assert(db.load());
  auto a=full();
  a.configured=true;
  a.gear.mode=1; a.gear.limit=20; a.gear.ratio1000=4000;
  a.gear.motor10=213; a.gear.wheel10=815;
  a.wheel100=500; a.plan.wheel100=385;
  assert(db.save(a)&&ESP.mutations==3);
  assert(ESP.bytes[174]==7&&ESP.bytes[171]==244&&ESP.bytes[415]==129);
  assert(ESP.bytes[428]==1&&ESP.bytes[429]==1);
  assert(db.load()&&db.cfg.wheel100==500&&db.cfg.plan.wheel100==385);
  assert(PyramidSpeed::sameGear(db.cfg.gear,a.gear));
  assert(db.save(a)&&ESP.mutations==3);
  // Übersetzungsänderungen ohne Geschwindigkeitsänderung müssen schreiben.
  a.gear.mode=2;
  assert(db.save(a)&&ESP.mutations==7&&db.load());
  assert(PyramidSpeed::sameGear(db.cfg.gear,a.gear));
  a.gear.motor10=225;
  assert(db.save(a)&&ESP.mutations==11&&db.load()&&db.cfg.gear.motor10==225);
  a.gear.mode=1; a.gear.ratio1000=1000;
  a.wheel100=1500; a.plan.wheel100=795;
  assert(db.save(a)&&db.load()&&db.cfg.wheel100==1500&&db.cfg.plan.wheel100==795);
  assert(ESP.bytes[4096+428]==5&&ESP.bytes[4096+429]==3);
  const auto ok=ESP;
  for(unsigned i=0;i<8;i++){
    auto bad=a;
    switch(i){
      case 0: bad.gear.mode=3;break;
      case 1: bad.gear.motor10=0;break;
      case 2: bad.gear.wheel10=0;break;
      case 3: bad.gear.ratio1000=0;break;
      case 4: bad.gear.limit=0;break;
      case 5: bad.wheel100=2005;break;
      case 6: bad.plan.wheel100=2005;break;
      case 7: bad.driver=DriverProfile::ULN2003;break;
    }
    assert(!db.save(bad)&&ESP.bytes==ok.bytes&&ESP.mutations==ok.mutations);
  }
  // Mit formal passender CRC müssen ungültige Daten ebenfalls scheitern.
  for(unsigned pos:{426u,427u,428u,429u,430u,431u}){
    ESP=ok;
    uint8_t* d=ESP.bytes.data()+4096;
    d[pos]=255;
    const auto sum=crc32(d,432);memcpy(d+432,&sum,sizeof(sum));
    SettingsStore first;
    assert(!first.load()&&!first.cfg.armed&&!first.cfg.plan.motor.enabled);
  }
  puts("PASS V7 independent 16-bit setpoints, direct ratio and effective diameters, limit validation, invalid data with correct CRC");
}
void writableAfterFailure(){
  SettingsStore fresh;
  fresh.load();
  assert(!fresh.cfg.armed);
  Settings clear=defaultSettings();
  assert(fresh.save(clear));
  assert(fresh.load());
  assert(!fresh.cfg.armed&&!fresh.cfg.sta);
}
int main(){
  migration::run();
  testPlan();
  testGear();
  // Originale V4-Felder einschließlich der 1.6.0-Lichtszene.
  for(int m=1;m<=8;m++)for(int p=1;p<=8;p++){
    ESP=FakeEsp{};SettingsStore first;auto a=full();
    a.sceneI=39; a.sceneC=99;
    assert(first.load()&&first.save(a));
    ESP.bytes[418]=ESP.bytes[419]=0;ESP.bytes[174]=4;ESP.bytes[171]=m;ESP.bytes[415]=p;
    migration::sealLegacy();
    const auto oldFlash=ESP.bytes;
    SettingsStore next;assert(next.load()&&ESP.bytes==oldFlash);
    const auto b=next.cfg;
    assert(b.wheel100==m*25&&b.plan.wheel100==p*25&&b.sceneI==39&&b.sceneC==99);
    assert(b.plan.motor.enabled&&b.plan.light.enabled&&b.armed&&b.freeRun&&b.restart);
    assert(!strcmp(b.ssid,a.ssid)&&!strcmp(b.apname,a.apname)&&b.irCodes[46]==a.irCodes[46]);
    assert(next.save(b)&&ESP.bytes[4096+174]==7);
    SettingsStore reloaded;assert(reloaded.load()&&reloaded.cfg.wheel100==b.wheel100&&sameProgram(b.plan,reloaded.cfg.plan));
  }
  puts("PASS 64 V4 to V7 speed pairs, light scene, settings and timer migration");
  // Version 1.4.0, beide Zeitpläne und Wiederanlauf scharfgeschaltet.
  ESP=FakeEsp{}; SettingsStore old;
  auto legacy=full(); assert(old.load()&&old.save(legacy));
  ESP.bytes[418]=ESP.bytes[419]=0;ESP.bytes[174]=3; ESP.bytes[171]=8; ESP.bytes[415]=1;
  migration::sealLegacy();
  SettingsStore migrated;
  assert(migrated.load()&&migrated.load());
  const Settings safe=migrated.cfg;
  assert(!safe.armed&&!safe.restart&&!safe.freeRun&&!safe.plan.motor.enabled&&!safe.plan.light.enabled);
  assert(!safe.openAP&&!safe.openControls&&safe.sta&&!strcmp(safe.ssid,legacy.ssid));
  assert(safe.plan.motor.start==3&&safe.plan.light.stop==60&&safe.irCodes[47]==legacy.irCodes[47]);
  assert(migrated.save(safe)&&migrated.load()&&!migrated.cfg.armed);
  assert(ESP.bytes[4096+174]==7);
  puts("PASS V3 to V7 migration of 1.4.0, all automatic permissions disabled, WLAN and IR retained");
  ESP=FakeEsp{};
  FakeEsp erased;
  SettingsStore db;
  auto s=full(); 
  assert(!db.save(s));
  assert(db.load()&&!db.cfg.sta&&!db.cfg.freeRun&&!db.cfg.armed&&!db.cfg.restart);
  assert(db.cfg.deg==90&&db.cfg.dir==1&&db.cfg.wheel100==100);
  assert(!strcmp(db.cfg.apname,NETZ)&&!db.cfg.openAP&&!db.cfg.openControls&&!db.cfg.irProfile);
  for(uint32_t v:db.cfg.irCodes)assert(!v);
  assert(db.save(defaultSettings()) && ESP.mutations==0);
  assert(db.save(s));assert(ESP.erases==1&&ESP.writes==2);
  assert(db.load()&&db.cfg.armed&&!strcmp(db.cfg.ssid,s.ssid));
  assert(db.save(s)&&ESP.mutations==3);
  assert(db.cfg.openAP&&db.cfg.openControls&&db.cfg.irProfile==2);
  assert(!strcmp(db.cfg.apname,s.apname)&&!memcmp(db.cfg.irCodes,s.irCodes,sizeof(s.irCodes)));
  s.ssid[29]='?';assert(db.save(s)&&ESP.mutations==3);
  s.wheel100=175;s.deg=3600;assert(db.save(s));
  assert(db.load()&&db.cfg.wheel100==175&&db.cfg.armed&&db.cfg.deg==3600);
  assert(db.cfg.ssid[29]==0);
  FakeEsp healthy=ESP;
  s.armed=false;
  assert(db.save(s));assert(db.load()&&!db.cfg.armed);
  s=full();
  s.wheel100=201;assert(!db.save(s));s.wheel100=25;s.deg=3601;assert(!db.save(s));
  s.deg=160;s.dir=0;assert(!db.save(s));
  s=full();s.freeRun=false;assert(!db.save(s));s=full();s.restart=false;assert(!db.save(s));
  s=full();memset(s.apkey,90,sizeof(s.apkey));assert(!db.save(s));
  s=full();s.apkey[7]=0;assert(!db.save(s));
  s=full();s.apkey[3]='\r';assert(!db.save(s));
  s=full();s.ssid[0]=0;assert(!db.save(s));
  s=full();s.psk[5]=0;assert(!db.save(s));
  s=full();memset(s.psk,'P',64);assert(!db.save(s));
  s=full();memset(s.ssid,'s',33);assert(!db.save(s));
  s=full();memset(s.psk,'p',63);s.psk[63]=0;memset(s.apkey,'a',63);s.apkey[63]=0;
  memset(s.ssid,'n',32);s.ssid[32]=0;assert(db.save(s));
  assert(db.load()&&db.cfg.armed&&!strcmp(db.cfg.ssid,s.ssid)&&!strcmp(db.cfg.psk,s.psk)&&!strcmp(db.cfg.apkey,s.apkey));
  s=full();s.openAP=false;assert(!db.save(s));
  s=full();s.irProfile=3;assert(!db.save(s));s.irProfile=1;assert(db.save(s));assert(db.load()&&db.cfg.irProfile==1);
  s=full();memset(s.apname,'x',sizeof(s.apname));assert(!db.save(s));
  for(const char* bad:{"","\n","\x01","\x7f","\x80","a\xc2","\xc2\x85","\xc0\x80","\xe0\x80\x80","\xed\xa0\x80","\xf0\x8f\x8f\x8f","\xf4\x90\x80\x80","\xf5\x80\x80\x80"}) {
    strcpy(s.apname,bad);assert(!db.save(s));
  }
  for(const char* good:{"1","🎄🌲🌳🍀☀😀🌞✈","👋👋👋👋👋👋👋👋","Ä Ö Ü, Straße #1","12345678901234567890123456789012"}) {
    strcpy(s.apname,good);assert(db.save(s)&&db.load()&&!strcmp(db.cfg.apname,good));
  }
  s=full();s.openControls=false;s.irProfile=0;
  assert(db.save(s));assert(db.load()&&db.cfg.openAP&&!db.cfg.openControls&&db.cfg.irProfile==0);
  const int initial=ESP.mutations;
  for(int i=0;i<48;i++){
    s.irCodes[i]=0xffffffffu-i;assert(db.save(s)&&db.load()&&db.cfg.irCodes[i]==s.irCodes[i]);
    assert(db.save(s)&&ESP.mutations==initial+(i+1)*4);
  }
  assert(!memcmp(s.irCodes,db.cfg.irCodes,sizeof(s.irCodes)));
  memset(s.irCodes,0,sizeof(s.irCodes));assert(db.save(s)&&db.load()&&!memcmp(s.irCodes,db.cfg.irCodes,sizeof(s.irCodes)));
  puts("PASS open access policy, UTF-8 byte limit and malformed names, 48 independent NEC code updates");
  puts("PASS defaults, no-op, alternating copies, validation, maximum string lengths");
  // Jede einzelne Änderung in Nutzdaten, Prüfsummen und Markern muss beim
  // Neustart die automatische Freigabe verhindern, auch im älteren Datensatz.
  int bits=0;
  for(unsigned slot=0;slot<2;++slot)for(unsigned i=0;i<444;++i)for(int bit=0;bit<8;++bit){
    ESP=healthy; ESP.bytes[slot*4096+i]^=1u<<bit;
    assert(!db.load()); assert(!db.cfg.armed&&!db.cfg.openAP&&!db.cfg.openControls);
    assert(!db.cfg.plan.motor.enabled && !db.cfg.plan.light.enabled);
    writableAfterFailure(); ++bits;
  }
  printf("PASS %d single-bit faults and recovery\n",bits);
  int cuts=0;
  for(int op=1;op<=4;++op) {
    for(int written=0;written<(op==2?4097:op==3?437:5);++written){
      ESP=healthy;assert(db.load());
      ESP.failOp=ESP.mutations+op;ESP.partial=written;
      s=db.cfg;s.armed=false;
      assert(!db.save(s));assert(db.cfg.armed&&db.cfg.wheel100==175);
      if(op==1 && !written) {assert(db.load()&&db.cfg.armed);continue;}
      assert(!db.load());assert(!db.cfg.armed);
      assert(!db.cfg.plan.motor.enabled && !db.cfg.plan.light.enabled);
      assert(db.cfg.sta);
      writableAfterFailure();
      ++cuts;
    }
  }
  printf("PASS %d interrupted writes and recovery\n",cuts);
  ESP=healthy;ESP.failRead=ESP.reads+1;
  assert(!db.load()&&!db.cfg.armed&&!db.save(full()));
  assert(db.load()&&db.cfg.armed);
  ESP.capacity=0x200000;
  assert(!db.load()&&!db.cfg.armed&&!db.save(full()));
  ESP=erased;
  ESP.bytes.fill(0x33); assert(!db.load()&&!db.cfg.armed&&ESP.mutations==0); writableAfterFailure();
  ESP=healthy;
  for(unsigned n=0;n<200;n++) {
    assert(db.load());
    s=db.cfg;s.wheel100=25+n%36*5;s.armed=(n%2)==0;
    assert(db.save(s));assert(db.load()&&db.cfg.armed==s.armed&&db.cfg.wheel100==s.wheel100);
  }
  puts("PASS read failure, wrong chip, dirty FS, 200 simulated power cycles");
}
