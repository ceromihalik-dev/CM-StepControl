#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <cstring>
#include "Config.h"

// Keine Warteschleifen für WLAN oder DHCP. Die Motorsteuerung bleibt unabhängig.
class StepNetwork {
  enum State : uint8_t { DIRECT=0, CONNECTING=1, ONLINE=2, FALLBACK=3, COLLISION=4 };
  static constexpr uint32_t joinMs=20000, retryMs=60000, idleMs=60000;
  State state_=DIRECT;
  bool ap_=false, needAP_=false, trying_=false, mdns_=false;
  uint32_t polled_=0, attempt_=0, lastClient_=0, lastAP_=0, lastMdns_=0;
  char key_[64]{}, ssid_[33]{}, psk_[64]{}, apname_[33]{};
  bool open_=false, maintenance_=false;
  static IPAddress apIP() { return IPAddress(192,168,4,1); }
  static const char* name() { return "cm-stepcontrol"; }

  // Bei Überlappung auch breiterer DHCP-Netze kann die Route zum Direktzugang
  // mehrdeutig werden. Das bekannte Wartungsnetz hat immer Vorrang.
  static bool overlap(IPAddress ip, IPAddress mask) {
    const uint32_t common=mask.v4() & IPAddress(255,255,255,0).v4();
    return ((ip.v4() ^ apIP().v4()) & common)==0;
  }
  static bool stationReady() {
    return (WiFi.getMode() & WIFI_STA) && WiFi.status()==WL_CONNECTED &&
           WiFi.localIP().isSet() && WiFi.subnetMask().isSet();
  }
  void closeAP() {
    needAP_=false;
    if (WiFi.enableAP(false)) ap_=false;
  }
  void bringUpAP() {
    lastAP_=millis();
    if(ap()) return;
    ap_=false;
    const uint8_t channel=stationReady() ? WiFi.channel() : 6;
    if (strlen(key_)>=8 && WiFi.softAP(apname_,open_?"":key_,channel,false,1)
        && WiFi.softAPConfig(apIP(),apIP(),IPAddress(255,255,255,0))
        && WiFi.softAPIP()==apIP()) {
      ap_=true;
      lastClient_=millis();
    } else {
      WiFi.enableAP(false); // keine unvollständige Einrichtung aktiv lassen
    }
  }
  void tryStation() {
    attempt_=millis();
    trying_=true;
    if(!WiFi.enableSTA(true)) return;
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false,true); // nur flüchtige SDK-Konfiguration löschen
    WiFi.hostname(name());
    WiFi.begin(ssid_,psk_);
  }
  void fallBack(bool conflict) {
    trying_=false;
    state_=conflict ? COLLISION : FALLBACK;
    // Bei Kollision das STA-Interface ganz abschalten. Sonst für den
    // nächsten Versuch eingeschaltet, aber getrennt lassen.
    WiFi.disconnect(conflict,true);
    openAP();
  }

public:
  void begin(const char* apkey,bool useLan,const char* ssid,const char* psk,
             bool setupWindow=false,const char* apname=NETZ,bool openRequested=false) {
    WiFi.persistent(false);
    if(WiFi.getMode() & WIFI_STA) {
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(!useLan,true);
    }
    const size_t keyLen=apkey ? strlen(apkey) : 0;
    const size_t ssidLen=ssid ? strlen(ssid) : 0;
    const size_t pskLen=psk ? strlen(psk) : 0;
    const char* newKey=(keyLen>=8 && keyLen<=63) ? apkey : KENNWORT;
    useLan=useLan && ssidLen && ssidLen<=32 && pskLen>=8 && pskLen<=63;
    size_t nameLen=apname?strlen(apname):0;
    const bool validName=nameLen>=1 && nameLen<=32;
    const char* newName=validName?apname:NETZ;
    const bool newOpen=openRequested && validName && keyLen>=8 && keyLen<=63;
    // Bei Kennwortwechsel auch bestehende Anmeldungen beenden.
    if(!ap_ || strcmp(key_,newKey)!=0 || strcmp(apname_,newName)!=0 || open_!=newOpen || (useLan&&!setupWindow)) {
      closeAP();
      ap_=false;  // Alte Direktanmeldung auch bei fehlgeschlagenem Moduswechsel sperren.
    }
    maintenance_=false;open_=newOpen;
    memset(apname_,0,sizeof(apname_));strcpy(apname_,newName);
    memset(key_,0,sizeof(key_)); strcpy(key_,newKey);
    memset(ssid_,0,sizeof(ssid_)); memset(psk_,0,sizeof(psk_));
    state_=useLan ? CONNECTING : DIRECT;
    trying_=false;
    if(!useLan || setupWindow) openAP();
    if(useLan){
      strcpy(ssid_,ssid); strcpy(psk_,psk);
      tryStation();
    } else if(WiFi.getMode() & WIFI_STA) {
      WiFi.enableSTA(false);
    }
    polled_=millis();
  }
  void openAP() {
    needAP_=true;
    lastClient_=millis();
    bringUpAP();
  }
  void secureSetup() {
    if(open_){
      // Offene Clients trennen. Getrennter Name vermeidet alte Telefon-Profile.
      closeAP(); ap_=false;
      size_t n=strlen(apname_);
      if(n>26){
        n=26;
        while(n && (uint8_t(apname_[n])&0xc0)==0x80) --n;
      }
      strcpy(apname_+n,"-Setup");
      open_=false;maintenance_=true;
    }
    openAP();
  }
  bool isOpen() const {return open_;}
  bool maintenance() const {return maintenance_;}
  const char* currentName() const {return apname_;}
  bool ap() const { return ap_ && (WiFi.getMode() & WIFI_AP); }
  bool direct(IPAddress local) const {
    return ap() && local==apIP() &&
           !(stationReady() && overlap(WiFi.localIP(),WiFi.subnetMask()));
  }
  bool direct(IPAddress local,IPAddress peer) const {
    return direct(local) && peer[0]==192 && peer[1]==168 && peer[2]==4
           && peer[3]>=2 && peer[3]<255;
  }
  String lan() const {
    return state_==ONLINE && stationReady() ? WiFi.localIP().toString() : String();
  }
  int status() const { return state_; }

  void loop() {
    const uint32_t now=millis();
    if(mdns_) MDNS.update(); // Core 3.1.2 verfolgt weitere Adresswechsel selbst.
    if(uint32_t(now-polled_)<100) return;
    polled_=now;
    if(needAP_ && !ap() && uint32_t(now-lastAP_)>=5000) bringUpAP();
    if(state_==DIRECT || state_==COLLISION) return;
    if(stationReady()) {
      if(overlap(WiFi.localIP(),WiFi.subnetMask())) {fallBack(true);return;}
      if(state_!=ONLINE) {
        state_=ONLINE;
        trying_=false;
        lastClient_=now;
        lastMdns_=now-10000;
      }
      if(!mdns_ && uint32_t(now-lastMdns_)>=10000) {
        lastMdns_=now;
        if((mdns_=MDNS.begin(name()))) MDNS.addService("http","tcp",80);
      }
      if(ap()) {
        if(WiFi.softAPgetStationNum()) lastClient_=now;
        else if(!maintenance_ && uint32_t(now-lastClient_)>=idleMs) closeAP();
      }
      return;
    }
    if(state_==ONLINE) {
      state_=CONNECTING;
      tryStation();
    } else if(trying_ && uint32_t(now-attempt_)>=joinMs) {
      fallBack(false);
    } else if(!trying_ && uint32_t(now-attempt_)>=retryMs) {
      tryStation();
    }
  }
};
