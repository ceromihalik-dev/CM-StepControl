#pragma once
#include "Program.h"
#include <time.h>
#ifdef ESP8266
#include <TZ.h>
#include <sys/time.h>
#endif

// Die Firmware hat keine batteriegepufferte Uhr. Eine Startzeit wird erst
// nach einer gültigen Zeitübernahme und beim nächsten Schaltpunkt ausgeführt.
class DeviceClock {
  uint8_t from_=0;
  bool connected_=false;
#ifndef ESP8266
  uint32_t base_=0;
  uint64_t setUs_=0;
#endif
public:
  static bool plausible(uint32_t t){return t>=1704067200UL && t<4102444800UL;}
  void begin(){
    from_=0; connected_=false;
#ifdef ESP8266
    setTZ(TZ_Europe_Berlin);
    settimeofday_cb([this](bool network){from_=network?2:1;});
#else
    setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
#endif
  }
  void network(bool connected){
#ifdef ESP8266
    if(connected&&!connected_)
      configTime(TZ_Europe_Berlin,"0.de.pool.ntp.org","1.de.pool.ntp.org","time.cloudflare.com");
#endif
    connected_=connected;
  }
  uint32_t utc()const{
    if(!from_)return 0;
#ifdef ESP8266
    const time_t t=time(nullptr);
    if(t<0 || uint64_t(t)>UINT32_MAX)return 0;
#else
    const uint32_t t=base_+uint32_t((clockUs-setUs_)/1000000ULL);
#endif
    return plausible(uint32_t(t))?uint32_t(t):0;
  }
  int source()const{return utc()?from_:0;}
  bool phone(uint32_t t){
    if(!plausible(t))return false;
#ifdef ESP8266
    timeval tv{}; tv.tv_sec=static_cast<time_t>(t);
    if(tv.tv_sec<0 || settimeofday(&tv,nullptr))return false;
#else
    setUs_=clockUs; base_=t;
#endif
    from_=1;return true;
  }
};

struct ScheduleEvents {
  bool startMotor=false, stopMotor=false, startLight=false, stopLight=false;
};
class TimerPlan {
  uint32_t previous=0, high=0, lastMotor=0, lastLight=0;
  static uint32_t localMinute(uint32_t timestamp,int &weekday){
    const time_t t=timestamp;
    struct tm tm{};
    if(!localtime_r(&t,&tm))return 0;
    weekday=(tm.tm_wday+6)%7;
    const uint32_t y=tm.tm_year+1899;
    const uint32_t day=365*y+y/4-y/100+y/400+tm.tm_yday;
    return day*1440UL+60*tm.tm_hour+tm.tm_min;
  }
  static bool start(const TimeWindow& w, uint32_t at,int wd, uint32_t &last){
    if(!w.enabled || !(w.days & (1<<wd)) || at%1440!=w.start || at==last)return false;
    last=at;
    return true;
  }
  static bool stop(const TimeWindow& w,uint32_t prev,uint32_t at,int wd){
    if(!w.enabled)return false;
    // Bei einer Zeitumstellung übersprungene Endzeiten ebenfalls ausführen.
    const int offset=w.start>w.stop?1:0;
    const uint32_t today=at-(at%1440);
    for(int d=0;d<2;++d){
      const uint32_t when=today-1440*d+w.stop;
      if(when>prev && when<=at && (w.days&(1<<((wd+7-offset-d)%7))))return true;
    }
    return false;
  }
public:
  void prime(uint32_t utc){
    int wd=0;
    previous=utc;
    high=utc?localMinute(utc,wd):0;
  }
  ScheduleEvents poll(const Program& p,uint32_t utc){
    ScheduleEvents e;
    if(!utc || !previous){prime(utc);return e;}
    if(utc/60==previous/60)return e;
    int wd=0;
    const uint32_t at=localMinute(utc,wd);
    const uint32_t prior=previous;
    previous=utc;
    if(!at){high=0;return e;}
    if(!high || utc<prior || utc-prior>3600){
      // Zeitsprung: keine Fahrt nachholen. Einen zeitgesteuerten Motor anhalten.
      high=at;e.stopMotor=true;
      return e;
    }
    if(at<=high)return e; // zurückgestellte Stunde nicht zweimal schalten
    e.stopMotor=stop(p.motor,high,at,wd);
    e.stopLight=stop(p.light,high,at,wd);
    if(utc/60==prior/60+1){
      e.startMotor=start(p.motor,at,wd,lastMotor);
      e.startLight=start(p.light,at,wd,lastLight);
    }
    high=at;
    return e;
  }
};
