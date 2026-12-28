#include "InstallProfile.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv){
  assert(argc==4);
  const int id=std::atoi(argv[2]);
  const bool first=std::atoi(argv[3])==0;
  const bool legacy=std::atoi(argv[3])==-1;
  auto* file=std::fopen(argv[1],"r+b");
  assert(file);
  auto transfer=[&](long offset,auto& block,bool save){
    assert(std::fseek(file,offset,SEEK_SET)==0);
    const auto n=save?std::fwrite(block.data(),1,block.size(),file):std::fread(block.data(),1,block.size(),file);
    assert(n==block.size());
  };
  transfer(InstallProfile::address,ESP.marker,false);
  transfer(ESP.base,ESP.bytes,false);
  SettingsStore before;
  assert(before.load());
  if(!first){
    assert(std::strcmp(before.cfg.apkey,"private-setting")==0);
    if(legacy) {
      assert(!before.cfg.armed && !before.cfg.restart && !before.cfg.plan.motor.enabled);
    }else{
      assert(before.cfg.armed && before.cfg.restart && before.cfg.plan.motor.enabled);
    }
  }
  assert(InstallProfile::apply(before));
  SettingsStore installed;
  assert(installed.load());
  const auto& s=installed.cfg;
  assert(s.configured && s.driver==id && !s.armed && !s.restart && !s.plan.motor.enabled);
  assert(std::strcmp(s.apkey,first?"12345678":"private-setting")==0);
  assert(std::strcmp(BENUTZER,"admin")==0);
  if(legacy){
    assert(std::strcmp(s.apname,"Pyramide-alt")==0 && s.deg==180 && s.irCodes[17]==0x11223344);
    assert(!s.plan.light.enabled && !s.freeRun);
  }
  assert(std::memcmp(ESP.marker.data(),"\x00\x00\x00\x00",4)==0);

  // Simulate a later profile change, and check that another boot does not
  // replay the USB marker or discard settings changed in the meantime.
  auto modified=s;
  modified.driver=id==0 ? 1 : 0;
  modified.freeRun=modified.restart=modified.armed=modified.plan.motor.enabled=true;
  std::strcpy(modified.apkey,"private-setting");
  assert(installed.save(modified));
  SettingsStore reboot;
  assert(reboot.load() && InstallProfile::apply(reboot));
  assert(reboot.cfg.driver==modified.driver && reboot.cfg.armed && reboot.cfg.plan.motor.enabled);
  transfer(InstallProfile::address,ESP.marker,true);
  transfer(ESP.base,ESP.bytes,true);
  assert(std::fclose(file)==0);
}
