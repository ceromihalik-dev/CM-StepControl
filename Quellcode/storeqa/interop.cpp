// Aus denselben Eingabedaten zwei echte Datensätze mit dem bisherigen
// Settings.h erzeugen und ihre Übernahme mit der neuen Firmware prüfen.
#include "Settings.h"
#include <cassert>
#include <cstdio>

int main() {
  unsigned count=0;
  for(int id=0;id<3;++id)for(int enabled=0;enabled<2;++enabled)for(int rpm=25;rpm<=200;rpm+=5){
    ESP=FakeEsp{}; SettingsStore db;
    auto s=defaultSettings();
    s.wheel100=rpm; s.plan.wheel100=225-rpm;
    s.plan.motor.enabled=enabled; s.configured=true; s.driver=id; s.ledPct=66; s.ledOn=false;
    s.plan.light.enabled=!enabled; s.restart=s.armed=s.freeRun=enabled;
    strcpy(s.apkey,"private test"); strcpy(s.ssid,"network");strcpy(s.psk,"other key");s.sta=true;
    s.irCodes[17]=0x1234ABCD;s.sceneC=37;
#ifdef WRITER_1101
    auto pre=s;pre.ledPct=9;pre.restart=pre.armed=pre.freeRun=!enabled;
    assert(db.load()&&db.save(pre)&&db.save(s));
    assert(ESP.bytes[174]==6&&ESP.bytes[4096+174]==6);
    assert(fwrite(ESP.bytes.data(),8192,1,stdout)==1);
#else
    assert(fread(ESP.bytes.data(),8192,1,stdin)==1);
    const auto original=ESP.bytes;
    assert(db.load()&&ESP.bytes==original&&!ESP.mutations);
    auto test=[&](){
      const auto& c=db.cfg;
      assert(c.wheel100==s.wheel100&&sameProgram(c.plan,s.plan)&&c.driver==s.driver&&c.configured&&c.armed==s.armed);
      assert(c.freeRun==s.freeRun&&c.restart==s.restart&&!c.ledOn&&c.ledPct==66&&c.sceneC==37);
      assert(c.sta&&!strcmp(c.apkey,s.apkey)&&!strcmp(c.ssid,s.ssid)&&!strcmp(c.psk,s.psk));
      assert(PyramidSpeed::sameGear(c.gear,PyramidSpeed::Gear{}));
    };
    test();assert(db.save(s)&&db.load());test();
    assert(ESP.bytes[174]==7&&ESP.bytes[4096+174]==6);
#endif
    ++count;
  }
#ifndef WRITER_1101
  assert(count==216&&fgetc(stdin)==EOF&&!ferror(stdin));
  printf("PASS %u two-slot images written by CM StepControl 1.10.1 and reloaded after V6 to V7 migration\n",count);
#endif
}
