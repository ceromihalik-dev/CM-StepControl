// Build only with the original 1.4.0 Settings.h, supplied separately.
#include "Settings.h"
#include <cassert>
#include <cstdio>

int main(int argc, char **argv){
  assert(argc==2);
  SettingsStore old;
  assert(old.load());
  auto cfg=old.cfg;
  std::strcpy(cfg.apkey,"private-setting");
  std::strcpy(cfg.apname,"Pyramide-alt");
  cfg.rpm=4;
  cfg.plan.rpm=3;
  cfg.plan.motor.enabled=cfg.plan.light.enabled=true;
  cfg.freeRun=cfg.restart=cfg.armed=true;
  cfg.irCodes[17]=0x11223344;
  assert(old.save(cfg));
  cfg.deg=180;
  assert(old.save(cfg));
  assert(ESP.bytes[4096+174]==3);
  auto* file=std::fopen(argv[1],"r+b");
  assert(file);
  assert(std::fseek(file,ESP.base,SEEK_SET)==0);
  assert(std::fwrite(ESP.bytes.data(),1,ESP.bytes.size(),file)==ESP.bytes.size());
  assert(std::fclose(file)==0);
}
