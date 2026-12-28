#pragma once
#include "Settings.h"

// USB-Setup übergibt den gewählten Treiber im Sektor vor den beiden
// Einstellungsblöcken. Erst nach geprüfter Übernahme quittieren. Eine
// unterbrochene Installation darf keine automatische Bewegung auslösen.
namespace InstallProfile {
constexpr uint32_t address=0x3f7000;
inline void disarm(Settings& s){
  s.armed=s.restart=false;
  s.plan.motor.enabled=false;
}
inline bool apply(SettingsStore& store){
  alignas(4) uint8_t bytes[16];
  if(!ESP.flashRead(address,reinterpret_cast<uint32_t*>(bytes),sizeof(bytes)))return false;
  bool empty=true;
  for(auto b:bytes)if(b!=0xff)empty=false;
  if(empty || !(bytes[0]|bytes[1]|bytes[2]|bytes[3]))return true;
  // Ein nur teilweise geschriebener Auftrag darf das alte Profil nicht starten.
  const bool header=memcmp(bytes,"CMSTEP180USB",12)==0;
  const uint8_t id=bytes[12];
  Settings s=store.cfg;
  disarm(s);
  s.configured=header && DriverProfile::valid(id) && uint8_t(255-id)==bytes[13] &&
               bytes[14]==0xa5 && bytes[15]==0x5a;
  if(s.configured)s.driver=id;
  if(!store.save(s))return false;
  // Nur Bits löschen. Das Setup löscht den Sektor vor der nächsten Installation.
  const uint32_t zero=0;
  uint32_t check=~0u;
  return ESP.flashWrite(address,&zero,4) && ESP.flashRead(address,&check,4) && check==0;
}
}
