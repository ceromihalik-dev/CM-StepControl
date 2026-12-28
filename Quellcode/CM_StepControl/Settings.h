#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <Esp.h>
#include <coredecls.h>
#include <flash_hal.h>
#include "Config.h"
#include "Program.h"
#include "DriverProfile.h"

struct Settings {
  char apkey[64], ssid[33], psk[64];
  bool sta, freeRun, restart, armed;
  bool extraResume=false;
  int8_t dir;
  uint16_t wheel100;
  uint16_t deg;
  char apname[33];
  bool openAP, openControls;
  uint8_t irProfile;
  uint32_t irCodes[48];
  Program plan=defaultProgram();
  PyramidSpeed::Gear gear{};
  uint8_t sceneI=65,sceneC=80;
  uint8_t driver=DriverProfile::WatterottV2,ledPct=25;
  bool ledOn=true,configured=false;
};

inline Settings defaultSettings() {
  static_assert(sizeof(KENNWORT)>=9 && sizeof(KENNWORT)<=64, "WLAN-Kennwort prüfen");
  static_assert(sizeof(NETZ)>=2 && sizeof(NETZ)<=33, "WLAN-Namen prüfen");
  Settings s{};
  memcpy(s.apkey, KENNWORT, sizeof(KENNWORT));
  memcpy(s.apname, NETZ, sizeof(NETZ));
  s.dir=1; s.wheel100=PyramidSpeed::initial; s.deg=90;
  return s;
}

// ESP8266 Arduino 3.1.2, eagle.flash.4m2m.ld. Die letzten 12 KiB des
// unbenutzten FS-Bereichs sind exklusiv für CM StepControl reserviert.
// Installationsprofil 0x3F7000..0x3F7FFF, danach
// Slot A 0x3F8000..0x3F8FFF, Slot B 0x3F9000..0x3F9FFF (1016 und 1017).
// Kein SPIFFS/LittleFS mounten oder hochladen. EEPROM, RF und SDK bleiben
// unangetastet. Die CRC prüft zufällige Bitfehler. Kennwörter stehen im Flash.
class SettingsStore {
  static constexpr uint32_t base=0x3F8000u, sector=4096u;
  static constexpr uint32_t magic=0x434d5331u, sealed=0x5ca0c33cu;
  // Die ersten 176 Byte liegen auch in Version 1.1.0 genau so im Flash.
  // Ab Version 5 enthalten die beiden ehemaligen Motorstufen die Hauptwellen-
  // Drehzahl in Hundertstel U/min. Die Positionen im Record bleiben erhalten.
  struct Prefix {
    uint32_t id, seq;
    char apkey[64], ssid[33], psk[64];
    uint8_t flags, right, wheel100;
    uint16_t deg, version;
  };
  struct Tail { uint32_t check, commit, retired; };
  // Ab Version 3. Keine compilerabhängige bool-Darstellung im Flash.
  struct SavedPlan {
    uint16_t motorStart,motorStop,lightStart,lightStop;
    uint8_t motorDays,lightDays,enabled,wheel100,right,color,reserved[2];
  };
  // V7 belässt die niederwertigen Bytes der beiden Sollwerte an ihren
  // bisherigen Positionen. Keine compilerabhängigen Gear-Felder im Flash.
  struct SavedGear {
    uint16_t motor10, wheel10, ratio1000;
    uint8_t mode, limit, wheelHigh, planHigh;
    uint16_t reserved;
  };
  struct Record {
    Prefix p;
    char apname[33];
    uint8_t irProfile, reserved[2];
    uint32_t irCodes[48];
    SavedPlan plan;
    SavedGear gear;
    Tail end;
  };
  static_assert(sizeof(Prefix)==176 && offsetof(Prefix,version)==174 &&
                sizeof(Tail)==12 && sizeof(SavedPlan)==16 &&
                offsetof(Record,plan)==404 && offsetof(Record,gear)==420 &&
                sizeof(SavedGear)==12 && offsetof(Record,end)==432 &&
                sizeof(Record)==444, "Datensatzformat");
  static constexpr uint32_t openMark=0xffffffffu;
  enum State : uint8_t { Blank, Broken, Old, Active };
  int8_t current=-1;
  uint32_t sequence=0;
  static constexpr uint16_t currentVersion=7;
  uint16_t version=currentVersion;
  bool writable=false, healthy=false, cleanSecond=false;
  // Lesepuffer auch zum Schreiben und Vergleichen verwenden. Dadurch wächst
  // der kleine ESP8266-Stack beim Aufruf aus dem HTTP-Handler nicht um 888 B.
  Record buf[2]{};

public:
  static bool layoutOK() {
    return FS_start==0x40400000u && FS_end==0x405FA000u &&
           EEPROM_start==0x405FB000u && ESP.getFlashChipSize()==0x400000u &&
           ESP.getFlashChipRealSize()==0x400000u;
  }
private:
  static uint32_t address(unsigned slot) { return base+slot*sector; }
  static bool read(unsigned slot, Record& r) {
    return ESP.flashRead(address(slot),reinterpret_cast<uint32_t*>(&r),sizeof(r));
  }
  static size_t tailAt(uint16_t ver) {
    if(ver==1) return sizeof(Prefix);
    if(ver==2) return offsetof(Record,plan);
    return ver<7 ? offsetof(Record,gear) : offsetof(Record,end);
  }
  static Tail tail(const Record& r) {
    Tail value;
    memcpy(&value,reinterpret_cast<const uint8_t*>(&r)+tailAt(r.p.version),sizeof(value));
    return value;
  }
  // 1 bis 32 Byte UTF-8. Keine Steuerzeichen, überlangen Darstellungen,
  // Surrogate, abgeschnittenen Zeichen oder Werte oberhalb U+10FFFF.
  static bool validName(const char* name) {
    const size_t n=strnlen(name,33);
    if(!n || n>32) return false;
    const auto* u=reinterpret_cast<const uint8_t*>(name);
    for(size_t i=0;i<n;) {
      const uint8_t c=u[i++];
      if(c<=0x7f) {if(c<0x20 || c==0x7f) return false; continue;}
      if(c<0xc2 || c>0xf4) return false;
      const unsigned more=c<0xe0?1u:(c<0xf0?2u:3u);
      if(i+more>n) return false;
      const uint8_t d=u[i];
      if((c==0xc2 && d<0xa0) || (c==0xe0 && d<0xa0) ||
         (c==0xed && d>=0xa0) || (c==0xf0 && d<0x90) ||
         (c==0xf4 && d>=0x90)) return false;
      for(unsigned j=0;j<more;j++) if((u[i++]&0xc0)!=0x80) return false;
    }
    return true;
  }
  static bool valid(const Settings& s) {
    size_t a=strnlen(s.apkey,sizeof(s.apkey));
    size_t n=strnlen(s.ssid,sizeof(s.ssid)), p=strnlen(s.psk,sizeof(s.psk));
    if(!DriverProfile::valid(s.driver) || !s.ledPct || s.ledPct>100)return false;
    if(s.sceneI>100 || s.sceneC>100)return false;
    if(a<8 || a>63 || n>32 || p>63 || (s.sta && (!n || p<8))) return false;
    if(!validName(s.apname) || (s.openControls && !s.openAP) || s.irProfile>2) return false;
    for(size_t i=0;i<a;++i) {
      uint8_t ch=s.apkey[i];
      if(ch<32 || ch>126) return false;
    }
    const bool uln=s.driver==DriverProfile::ULN2003;
    return (s.dir==1 || s.dir==-1) && s.deg<=3600 && PyramidSpeed::validGear(s.gear) &&
      PyramidSpeed::valid(s.wheel100,s.gear,uln) && PyramidSpeed::valid(s.plan.wheel100,s.gear,uln) &&
      (!s.armed || s.restart) && (!s.restart || s.freeRun) && validProgram(s.plan);
  }
  static void unpack(const Record& r,Settings& s) {
    const Prefix& p=r.p;
    s=defaultSettings();
    memcpy(s.apkey,p.apkey,sizeof(s.apkey));
    memcpy(s.ssid,p.ssid,sizeof(s.ssid));
    memcpy(s.psk,p.psk,sizeof(s.psk));
    s.sta=p.flags&1; s.freeRun=p.flags&2;
    s.restart=p.flags&4; s.armed=p.flags&8;
    s.dir=p.right ? 1 : -1; s.wheel100=p.version<5 ? PyramidSpeed::fromMotor(p.wheel100) : p.wheel100; s.deg=p.deg;
    if(p.version>=2) {
      s.openAP=p.flags&16; s.openControls=p.flags&32;
      memcpy(s.apname,r.apname,sizeof(s.apname));
      s.irProfile=r.irProfile;
      memcpy(s.irCodes,r.irCodes,sizeof(s.irCodes));
    }
    // Reservierte Bytes vor irCodes sind in älteren Versionen null.
    // 1..101 entspricht 0..100 %. Das Datensatzformat bleibt unverändert.
    if(p.version>=4 && r.reserved[0] && r.reserved[1]) {
      s.sceneI=r.reserved[0]-1; s.sceneC=r.reserved[1]-1;
    }
    // Format 6 nutzt genau die zwei bisher ungenutzten Planbytes.
    if(p.version>=6){
      s.driver=r.plan.reserved[0]&3;
      s.ledOn=r.plan.reserved[0]&4;
      s.configured=r.plan.reserved[0]&8;
      s.ledPct=r.plan.reserved[1];
    }
    if(p.version>=3) {
      const auto& t=r.plan;
      s.plan.motor=TimeWindow{t.motorStart,t.motorStop,t.motorDays,bool(t.enabled&1)};
      s.plan.light=TimeWindow{t.lightStart,t.lightStop,t.lightDays,bool(t.enabled&2)};
      s.plan.wheel100=p.version<5 ? PyramidSpeed::fromMotor(t.wheel100) : t.wheel100; s.plan.dir=t.right ? 1 : -1; s.plan.color=t.color;
    }
    if(p.version>=7){
      const auto& g=r.gear;
      s.extraResume=g.reserved==0x5ca7;
      s.gear.motor10=g.motor10; s.gear.wheel10=g.wheel10;
      s.gear.ratio1000=g.ratio1000; s.gear.mode=g.mode; s.gear.limit=g.limit;
      s.wheel100|=uint16_t(g.wheelHigh)<<8;
      s.plan.wheel100|=uint16_t(g.planHigh)<<8;
    }
  }
  static State classify(const Record& r) {
    const Prefix& p=r.p;
    if(p.id!=magic) {
      const auto* bytes=reinterpret_cast<const uint8_t*>(&r);
      for(size_t i=0;i<sizeof(r);++i) if(bytes[i]!=0xff) return Broken;
      return Blank;
    }
    if(p.version<1 || p.version>currentVersion) return Broken;
    const bool old=p.version==1;
    const Tail end=tail(r);
    if(end.commit!=sealed || p.right>1 || (p.flags&(old?0xf0:0xc0)) ||
       end.check!=crc32(&r,tailAt(p.version))) return Broken;
    if(p.version>=3 && (r.plan.enabled>3 || r.plan.right>1 ||
        (p.version<6 ? (r.plan.reserved[0] || r.plan.reserved[1]) : (r.plan.reserved[0]&0xf0)))) return Broken;
    Settings s{};
    unpack(r,s);
    if(p.version<7){
      if(!PyramidSpeed::validLegacy(s.wheel100) || !PyramidSpeed::validLegacy(s.plan.wheel100)) return Broken;
    }else if(r.gear.reserved && (!s.extraResume || !s.armed || s.deg)) return Broken;
    if(!valid(s)) return Broken;
    return end.retired==openMark ? Active : Old;
  }
  static bool same(const Settings& a,const Settings& b) {
    return a.driver==b.driver && a.ledOn==b.ledOn && a.ledPct==b.ledPct && a.configured==b.configured &&
      a.sta==b.sta && a.freeRun==b.freeRun && a.restart==b.restart &&
      a.armed==b.armed && a.extraResume==b.extraResume && a.dir==b.dir && a.wheel100==b.wheel100 && a.deg==b.deg &&
      a.openAP==b.openAP && a.openControls==b.openControls && a.irProfile==b.irProfile &&
      a.sceneI==b.sceneI && a.sceneC==b.sceneC && sameProgram(a.plan,b.plan) &&
      PyramidSpeed::sameGear(a.gear,b.gear) &&
      !memcmp(a.irCodes,b.irCodes,sizeof(a.irCodes)) && !strcmp(a.apname,b.apname) &&
      !strcmp(a.apkey,b.apkey) && !strcmp(a.ssid,b.ssid) && !strcmp(a.psk,b.psk);
  }
  static bool retire(unsigned slot,uint16_t ver) {
    const uint32_t zero=0;
    const uint32_t at=address(slot)+tailAt(ver)+offsetof(Tail,retired);
    uint32_t test=openMark;
    return ESP.flashWrite(at,&zero,4) && ESP.flashRead(at,&test,4) && test==0;
  }

public:
  static bool acceptableName(const char* name){return validName(name);}
  Settings cfg=defaultSettings();

  // Nur die erste Übernahme eines intakten 1.1.0-Datensatzes schreibt beim
  // Laden. Version 1.2.0 bis 1.10.1 wird erst beim Speichern umgestellt. Die
  // bisherige Übersetzung bleibt über die Standardwerte von Gear erhalten.
  bool load() {
    cfg=defaultSettings(); current=-1; sequence=0;
    writable=false; healthy=false; cleanSecond=false; version=currentVersion;
    if(!layoutOK() || !read(0,buf[0]) || !read(1,buf[1])) return false;
    writable=true;
    const State st[2]={classify(buf[0]),classify(buf[1])};
    if(st[0]<Old && st[1]<Old) {
      cleanSecond=st[1]!=Blank;
      healthy=st[0]==Blank && st[1]==Blank;
      return healthy;
    }
    if(st[0]<Old) current=1;
    else if(st[1]<Old) current=0;
    else current=(buf[1].p.seq-buf[0].p.seq < 0x80000000u) ? 1 : 0;
    const unsigned peer=1-current;
    const Record& latest=buf[current];
    sequence=latest.p.seq; version=latest.p.version;
    unpack(latest,cfg);
    healthy=st[current]==Active &&
      ((st[peer]==Blank && sequence==1) ||
       (st[peer]==Old && tail(buf[peer]).retired==0 && buf[peer].p.seq+1u==sequence));
    // Bis 1.4.0 waren die Ausgänge für einen anderen Treiber belegt.
    // Zeiten und Zugangsdaten übernehmen, Betriebsfreigaben neu einholen.
    if(version<4) {
      cfg.armed=cfg.restart=cfg.freeRun=false;
      cfg.plan.motor.enabled=cfg.plan.light.enabled=false;
      cfg.openAP=cfg.openControls=false;
    }
    if(!healthy) {
      cfg.armed=false;
      cfg.openAP=cfg.openControls=false;
      cfg.plan.motor.enabled=cfg.plan.light.enabled=false;
      return false;
    }
    if(version==1)return save(cfg);
    return true;
  }

  // Mit einer Kopie von cfg aufrufen, niemals aus dem Timerinterrupt.
  // Nur bei Bedienereignissen oder am Fahrtende schreiben, nicht pro Schritt.
  bool save(const Settings& s) {
    if(!writable || !valid(s)) return false;
    if(healthy && version==currentVersion && same(s,cfg)) return true;
    healthy=false;
    Record& r=buf[0]; Record& check=buf[1];
    memset(&r,0,sizeof(r));
    Prefix& p=r.p;
    p.id=magic; p.seq=sequence+1;
    strcpy(p.apkey,s.apkey); strcpy(p.ssid,s.ssid); strcpy(p.psk,s.psk);
    p.flags=(s.sta?1:0)|(s.freeRun?2:0)|(s.restart?4:0)|(s.armed?8:0)|
            (s.openAP?16:0)|(s.openControls?32:0);
    p.right=s.dir>0; p.wheel100=uint8_t(s.wheel100); p.deg=s.deg; p.version=currentVersion;
    strcpy(r.apname,s.apname); r.irProfile=s.irProfile;
    r.reserved[0]=s.sceneI+1; r.reserved[1]=s.sceneC+1;
    memcpy(r.irCodes,s.irCodes,sizeof(r.irCodes));
    const Program& t=s.plan;
    r.plan=SavedPlan{t.motor.start,t.motor.stop,t.light.start,t.light.stop,
      t.motor.days,t.light.days,uint8_t((t.motor.enabled?1:0)|(t.light.enabled?2:0)),
      uint8_t(t.wheel100),uint8_t(t.dir>0),t.color,{uint8_t(s.driver|(s.ledOn?4:0)|(s.configured?8:0)),s.ledPct}};
    r.gear=SavedGear{s.gear.motor10,s.gear.wheel10,s.gear.ratio1000,s.gear.mode,s.gear.limit,
      uint8_t(s.wheel100>>8),uint8_t(t.wheel100>>8),uint16_t(s.extraResume && s.armed && !s.deg ? 0x5ca7 : 0)};
    r.end.check=crc32(&r,offsetof(Record,end));
    r.end.commit=sealed; r.end.retired=openMark;
    if(current>=0 && !retire(current,version)) return false;
    if(cleanSecond && !ESP.flashEraseSector(address(1)/sector)) return false;
    cleanSecond=false;
    const unsigned target=(current==0)?1:0;
    const uint32_t at=address(target);
    constexpr size_t pre=offsetof(Record,end)+offsetof(Tail,commit);
    if(!ESP.flashEraseSector(at/sector) ||
       !ESP.flashWrite(at,reinterpret_cast<const uint32_t*>(&r),pre) ||
       !read(target,check) || memcmp(&check,&r,pre)!=0 ||
       check.end.commit!=openMark || check.end.retired!=openMark) return false;
    if(!ESP.flashWrite(at+pre,&r.end.commit,4) || !read(target,check) ||
       memcmp(&check,&r,sizeof(r))!=0) {
      retire(target,currentVersion);
      return false;
    }
    unpack(r,cfg);
    sequence=p.seq; current=target; healthy=true; version=currentVersion;
    return true;
  }
};
