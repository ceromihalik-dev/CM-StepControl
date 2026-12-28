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
inline void limitSpeeds(Settings& s){
  const uint16_t top=PyramidSpeed::top(s.gear,s.driver==DriverProfile::ULN2003);
  if(s.wheel100>top)s.wheel100=top;
  if(s.plan.wheel100>top)s.plan.wheel100=top;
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
  if(s.configured){s.driver=id;limitSpeeds(s);}
  if(!store.save(s))return false;
  // Nur Bits löschen. Das Setup löscht den Sektor vor der nächsten Installation.
  const uint32_t zero=0;
  uint32_t check=~0u;
  return ESP.flashWrite(address,&zero,4) && ESP.flashRead(address,&check,4) && check==0;
}

// Hinter dem 16-Byte-USB-Profil bleibt der Auftrag für den FLASH-Taster
// bis zur letzten Löschung erhalten. Nur die vollständige Kennung darf
// den Vorgang nach einem Stromausfall selbsttätig fortsetzen.
constexpr uint32_t resetAt=address+16;
constexpr uint32_t resetTag[2]={0x45524d43u,0x31544553u}; // "CMRESET1"
inline bool eraseChecked(uint32_t at){
  if(at!=address && at!=0x3f8000 && at!=0x3f9000)return false;
  if(!ESP.flashEraseSector(at/4096))return false;
  uint32_t part[32];
  for(uint32_t off=0;off<4096;off+=sizeof(part)){
    if(!ESP.flashRead(at+off,part,sizeof(part)))return false;
    for(auto word:part)if(word!=0xffffffffu)return false;
  }
  return true;
}
inline bool finishReset(SettingsStore& store){
  // Auch eine nie quittierte Treiberwahl verwerfen. Ein Teilabbruch
  // beim letzten Löschen darf keinen alten Profilauftrag hinterlassen.
  const uint32_t zero=0;
  uint32_t check=~0u;
  if(!ESP.flashWrite(address,&zero,4) || !ESP.flashRead(address,&check,4) || check)return false;
  return eraseChecked(0x3f8000) && eraseChecked(0x3f9000) &&
         eraseChecked(address) && store.load();
}
inline bool factoryReset(SettingsStore& store){
  if(!SettingsStore::layoutOK())return false;
  uint32_t tag[2];
  if(!ESP.flashWrite(resetAt,resetTag,sizeof(resetTag)) ||
     !ESP.flashRead(resetAt,tag,sizeof(tag)) || memcmp(tag,resetTag,sizeof(tag))){
    // Falls der Auftrag gar nicht geschrieben wurde, wenigstens im
    // bisherigen Format alle Zeitpläne und Startfreigaben entziehen.
    store.save(defaultSettings());
    return false;
  }
  return finishReset(store);
}
inline bool boot(SettingsStore& store,bool& resetFault){
  uint32_t tag[2];
  resetFault=true;
  if(!SettingsStore::layoutOK() || !ESP.flashRead(resetAt,tag,sizeof(tag)))return false;
  if(tag[0]==0xffffffffu && tag[1]==0xffffffffu){
    resetFault=false;
    return store.load() && apply(store);
  }
  if(memcmp(tag,resetTag,sizeof(tag)) || !finishReset(store))return false;
  resetFault=false;
  return true;
}
}
