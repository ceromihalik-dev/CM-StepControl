#pragma once
#include "../CM_StepControl/Settings.h"
#include <cassert>
#include <cstring>
#include <cstdio>

namespace migration {
// Bytegenaues Flashlayout von CM StepControl 1.1.0, ohne Abhängigkeit
// von der internen Struktur der neueren Firmware.
inline void oldSlot(int slot,uint32_t seq,bool retired,bool arm) {
  uint8_t* d=ESP.bytes.data()+4096*slot;
  memset(d,0,188);
  auto put32=[&](size_t k,uint32_t u){
    for(unsigned i=0;i<4;i++)d[k+i]=u>>(8*i);
  };
  put32(0,0x434d5331u); put32(4,seq);
  memcpy(d+8,"legacy-password",15);
  memcpy(d+72,"legacy-network",14);
  memcpy(d+105,"legacy-wifi-key",15);
  d[169]=arm?15:7;
  d[170]=0; d[171]=retired?3:6;
  d[172]=0x4d; d[173]=0x01; // 333 Grad
  d[174]=1;
  put32(176,crc32(d,176)); put32(180,0x5ca0c33cu);
  put32(184,retired?0:0xffffffffu);
}
inline void assertMigrated(const Settings& s) {
  assert(!s.armed && !s.restart && !s.freeRun && s.sta);
  assert(!strcmp(s.apkey,"legacy-password") && !strcmp(s.ssid,"legacy-network") && !strcmp(s.psk,"legacy-wifi-key"));
  assert(s.wheel100==150 && s.dir==-1 && s.deg==333);
  assert(!s.openAP && !s.openControls && !strcmp(s.apname,NETZ));
  assert(s.irProfile==0);
  for(auto code:s.irCodes)assert(!code);
  assert(sameProgram(s.plan,defaultProgram()));
}

// 1.2.0 bis 1.3.1. Die alte CRC liegt dort, wo V3 das Programm ablegt.
inline void v2slot(int slot,uint32_t seq,bool retired,bool arm){
  oldSlot(slot,seq,retired,arm);
  uint8_t* d=ESP.bytes.data()+4096*slot;
  auto put32=[&](size_t k,uint32_t u){
    for(unsigned i=0;i<4;i++)d[k+i]=u>>(8*i);
  };
  d[174]=2;
  d[169]|=48;
  memset(d+176,0,228);
  strcpy(reinterpret_cast<char*>(d+176),"Weihnachtspyramide");
  d[209]=2;
  for(int i=0;i<48;i++)put32(212+4*i,0xF0001111u+i);
  put32(404,crc32(d,404));put32(408,0x5ca0c33cu);
  put32(412,retired?0:0xffffffffu);
}
inline void assertV2(const Settings& s,bool /*controls*/=false) {
  assert(!s.armed && !s.restart && !s.freeRun && s.sta);
  assert(!strcmp(s.apkey,"legacy-password") && !strcmp(s.ssid,"legacy-network") && !strcmp(s.psk,"legacy-wifi-key"));
  assert(s.wheel100==150 && s.dir==-1 && s.deg==333);
  assert(s.openAP==false && s.openControls==false && !strcmp(s.apname,"Weihnachtspyramide"));
  assert(s.irProfile==2);
  for(int i=0;i<48;i++)assert(s.irCodes[i]==0xF0001111u+i);
  assert(!s.plan.light.enabled && !s.plan.motor.enabled);
}
inline void migrateV2(){
  for(int arm=0;arm<2;arm++)for(uint32_t seq:{1u,2u,3u,0xffffffffu,0u}) {
    ESP=FakeEsp{};SettingsStore x;
    int slot=(seq-1u)&1u;
    if(seq!=1)v2slot(1-slot,seq-1,true,false);
    v2slot(slot,seq,false,arm);
    auto old=ESP.bytes;
    assert(x.load());assertV2(x.cfg);
    assert(sameProgram(x.cfg.plan,defaultProgram()));
    assert(x.load());assertV2(x.cfg);
    assert(!ESP.mutations && old==ESP.bytes);
    // Erste Speicherung, auch ohne geänderte Nutzdaten, hebt den alten Auftrag auf.
    Settings copy=x.cfg;
    assert(x.save(copy));assert(ESP.mutations==4);
    assert(ESP.bytes[(1-slot)*4096+174]==7 && !ESP.bytes[slot*4096+412]);
    SettingsStore y;
    assert(y.load());assertV2(y.cfg);assert(ESP.mutations==4);
    assert(y.save(copy));assert(ESP.mutations==4);
    copy.plan.motor=TimeWindow{1361,42,79,true};
    copy.plan.light=TimeWindow{0,1439,6,true};
    copy.plan.wheel100=200;copy.plan.dir=-1;copy.plan.color=19;
    assert(y.save(copy)&&y.load()&&sameProgram(copy.plan,y.cfg.plan));
    assert(!memcmp(copy.irCodes,y.cfg.irCodes,sizeof(copy.irCodes)));
    assert(ESP.mutations==8);
  }
  ESP=FakeEsp{};oldSlot(0,1,true,true);v2slot(1,2,false,true);
  SettingsStore mixed;
  assert(mixed.load());assertV2(mixed.cfg);assert(!ESP.mutations);
  printf("PASS V2 read-only migration, mixed V1/V2, 48 code slots, network credentials, no legacy restart, sequence wrap\n");

  ESP=FakeEsp{};v2slot(0,1,true,true);v2slot(1,2,false,true);
  const FakeEsp old=ESP;
  int tested=0;
  for(int op=1;op<=4;op++){
    for(int bytes=0;bytes<=(op==2?4096:op==3?436:4);bytes++){
      ESP=old; ESP.failOp=op; ESP.partial=bytes;
      SettingsStore first;
      assert(first.load());assertV2(first.cfg);
      Settings request=first.cfg;
      request.plan.motor.enabled=request.plan.light.enabled=true;
      assert(!first.save(request));
      SettingsStore reboot;
      bool ok=reboot.load();assertV2(reboot.cfg,ok);
      if(!ok){assert(reboot.save(reboot.cfg));assert(reboot.load());assertV2(reboot.cfg,false);}
      ++tested;
    }
  }
  printf("PASS %d V2 migration interruptions with no accidental start or enabled timer\n",tested);
}
// V3..V6 enden vor den neuen Übersetzungsdaten. Marker und Prüfsumme
// stehen dort direkt hinter den ersten 420 Byte.
inline void sealLegacy(unsigned slot=0,bool retired=false){
  auto* p=ESP.bytes.data()+4096*slot;
  const uint32_t tail[3]={crc32(p,420),0x5ca0c33cu,retired?0u:0xffffffffu};
  memcpy(p+420,tail,sizeof(tail));
  memset(p+432,255,12);
}
inline void speedSlot(unsigned version,unsigned profile,unsigned manual,unsigned timed){
  v2slot(0,1,false,true);
  auto* d=ESP.bytes.data();
  d[171]=manual;d[174]=version;
  d[210]=54;d[211]=68;
  const uint16_t times[4]={480,600,700,780};
  memcpy(d+404,times,sizeof(times));
  d[412]=79;d[413]=65;d[414]=3;d[415]=timed;d[416]=1;d[417]=19;
  d[418]=version==6?profile|8:0;d[419]=version==6?37:0;
  sealLegacy();
}
inline void migrateSpeeds(){
  int count=0;
  for(unsigned v:{5u,6u})for(unsigned id=0;id<(v==5?1u:3u);id++)
    for(unsigned m=25;m<=200;m+=5)for(unsigned t=25;t<=200;t+=5) {
      ESP=FakeEsp{};speedSlot(v,id,m,t);
      auto original=ESP.bytes;
      SettingsStore first;
      assert(first.load()&&ESP.bytes==original&&!ESP.mutations);
      const auto s=first.cfg;
      assert(s.wheel100==m&&s.plan.wheel100==t&&s.armed&&s.restart&&s.freeRun);
      assert(s.plan.motor.enabled&&s.plan.light.enabled&&s.plan.motor.start==480&&s.plan.light.stop==780);
      assert(s.sta&&!strcmp(s.apkey,"legacy-password")&&!strcmp(s.psk,"legacy-wifi-key"));
      assert(s.irCodes[47]==(0xF0001111u+47)&&s.sceneI==53&&s.sceneC==67);
      assert(PyramidSpeed::sameGear(s.gear,PyramidSpeed::Gear{}));
      assert(s.driver==id && s.configured==(v==6));
      if(v==6)assert(!s.ledOn&&s.ledPct==37);
      assert(first.save(s)&&ESP.bytes[4096+174]==7&&!ESP.bytes[428]&&ESP.mutations==4);
      SettingsStore again;
      assert(again.load()&&again.cfg.wheel100==m&&sameProgram(again.cfg.plan,s.plan));
      assert(again.cfg.armed&&again.cfg.driver==id&&again.cfg.ledPct==s.ledPct);
      assert(PyramidSpeed::sameGear(again.cfg.gear,s.gear));
      assert(again.save(s)&&ESP.mutations==4);
      ++count;
    }
  for(unsigned v:{5u,6u})for(unsigned pos:{171u,415u})for(unsigned value:{0u,26u,205u,255u}){
    ESP=FakeEsp{};speedSlot(v,0,100,100);
    ESP.bytes[pos]=value;sealLegacy();
    SettingsStore fail;
    assert(!fail.load()&&!fail.cfg.armed&&!fail.cfg.plan.motor.enabled&&!ESP.mutations);
  }
  printf("PASS %d V5/V6 to V7 manual and timed speed combinations, all profiles, credentials and flags, legacy range rejection\n",count);
}
inline void run() {
  for(int arm=0;arm<2;arm++)for(uint32_t seq:{1u,2u,3u,0xffffffffu,0u}) {
    ESP=FakeEsp{};SettingsStore x;
    int slot=(seq-1u)&1u;
    if(seq!=1)oldSlot(1-slot,seq-1,true,false);
    oldSlot(slot,seq,false,arm);
    assert(x.load());assertMigrated(x.cfg);
    assert(ESP.mutations==4 && ESP.bytes[(1-slot)*4096+174]==7 && !ESP.bytes[slot*4096+184]);
    SettingsStore y;
    assert(y.load());assertMigrated(y.cfg);assert(ESP.mutations==4);
    Settings command=y.cfg;command.freeRun=command.restart=command.armed=true;
    command.openAP=true; command.openControls=true;
    command.irCodes[0]=0x1;command.irCodes[47]=0xffffffffu; command.irProfile=2;
    strcpy(command.apname,"Küche Süd ☀");
    assert(y.save(command));
    assert(y.load()&&y.cfg.armed&&y.cfg.openAP&&y.cfg.openControls&&!strcmp(y.cfg.apname,command.apname));
    assert(y.cfg.irCodes[0]==0x1 && y.cfg.irCodes[47]==0xffffffffu && y.cfg.irProfile==2);
  }
  printf("PASS V1 migration for armed/disarmed, 1 or 2 slots, both orders, sequence wrap, one-time disarm\n");
  ESP=FakeEsp{};
  oldSlot(0,1,true,true);oldSlot(1,2,false,true);
  const FakeEsp old=ESP;
  int tested=0;
  for(int op=1;op<=4;op++){
    for(int bytes=0;bytes<=(op==2?4096:op==3?436:4);bytes++){
      ESP=old; ESP.failOp=op; ESP.partial=bytes;
      SettingsStore first;
      assert(!first.load());assertMigrated(first.cfg);
      SettingsStore reboot;
      bool ok=reboot.load();assertMigrated(reboot.cfg);
      if(!ok){assert(reboot.save(reboot.cfg));assert(reboot.load());}
      assertMigrated(reboot.cfg);
      ++tested;
    }
  }
  printf("PASS %d V1 migration interruption scenarios with no stale motor restart\n",tested);
  ESP=old;ESP.bytes[4096+120]^=1;
  SettingsStore corrupt;
  assert(!corrupt.load() && !corrupt.cfg.armed && !corrupt.cfg.openAP && !ESP.mutations);
  migrateV2();
  migrateSpeeds();
}
} // namespace migration
