#pragma once
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <Updater.h>
#include <flash_hal.h>
#include <bearssl/bearssl_hash.h>

// Paket von make_update.py: 8 B Zielkennung, 4 B Länge, 4 B Position des
// Projektmerkmals (little endian), 32 B SHA-256, dann die unveränderte BIN.
// Die Prüfsumme schützt vor Übertragungsfehlern. Sie ist keine Signatur.
// Nur mit physischer Freigabe am Gerät und im geschützten Motor-WLAN verwenden.
static const char cmUpdateMarker[] PROGMEM = "CM-StepControl:NodeMCU:4M:OTA1:TMC2209\0D7-PROFILES";

class LocalUpdate {
  static constexpr size_t headerSize=48, holdBack=16;
  static constexpr uint32_t maxImage=1024u*1024u;
  static constexpr size_t markerBytes=sizeof(cmUpdateMarker)-1;
  enum Phase : uint8_t { Idle, Receiving, Ready, Failed, Done };
  Phase phase=Idle;
  const char* error=nullptr;
  uint8_t header[headerSize]{}, last[holdBack]{};
  size_t headerUsed=0, size=0, received=0, marker=0, postSize=0;
  bool owns=false;
  br_sha256_context sha{};

  static uint32_t le(const uint8_t* p) {
    return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
  }
  void discard() {
    // Core 3.1.2 hat kein Update.abort(). end(false) verwirft ein unvoll-
    // ständiges Bild. Die letzten 16 B bleiben deshalb bis zum finalen POST
    // im RAM, auch nach UPLOAD_FILE_END oder vor einem zweiten Formularteil.
    if(owns && Update.isRunning()) Update.end(false);
    owns=false;
  }
  void reject(const char* msg) {
    if(!error)error=msg;
    phase=Failed;
    discard();
  }
  void startBody() {
    size=le(header+8);
    marker=le(header+12);
    if(memcmp(header,"CM4OTA1",8)!=0 || size<8192 || size>maxImage || (size&15) ||
       marker<0x1018 || marker>size-markerBytes || postSize<size+headerSize ||
       postSize>size+headerSize+8192){
      reject("Falsches Dateiformat oder falsche Größe. Wähle die passende CMU-Datei.");
      return;
    }
    if(FS_start!=0x40400000UL || ESP.getFlashChipRealSize()!=0x400000UL ||
       ESP.getFlashChipSize()!=0x400000UL || !ESP.getSketchSize() ||
       ((size+4095u)&~4095u)>ESP.getFreeSketchSpace()){
      reject("Flash-Aufteilung oder freier Speicher passt nicht zum Update.");
      return;
    }
    if(!Update.begin(size,U_FLASH)){
      reject("Update nicht bereit. Nur den getrennten NodeMCU neu starten und erneut freigeben.");
      return;
    }
    owns=true;
    br_sha256_init(&sha);
  }
  // HTTP-Blöcke dürfen an beliebiger Stelle enden, auch mitten im Merkmal.
  bool match(const uint8_t* p,size_t n,size_t pos,const uint8_t* target,size_t len)const{
    const size_t a=received>pos?received:pos;
    const size_t b=received+n<pos+len?received+n:pos+len;
    return a>=b || memcmp(p+(a-received),target+(a-pos),b-a)==0;
  }
  bool layout(const uint8_t* p,size_t n)const{
    const uint8_t eboot[]={0xe9,2,2,0x40};
    const uint8_t sketch[]={0xe9,5,2,0x40};
    const uint8_t length[]={uint8_t(size),uint8_t(size>>8),uint8_t(size>>16),uint8_t(size>>24)};
    if(!match(p,n,0,eboot,sizeof(eboot)) || !match(p,n,4096,sketch,sizeof(sketch)) ||
       !match(p,n,0x1010,length,sizeof(length)))return false;
    const size_t first=received>marker?received:marker;
    for(size_t i=first;i<received+n && i<marker+markerBytes;++i)
      if(p[i-received]!=pgm_read_byte(cmUpdateMarker+(i-marker)))return false;
    return true;
  }
  void writePart(uint8_t* p,size_t n) {
    if(headerUsed<headerSize) {
      size_t count=headerSize-headerUsed;
      if(count>n)count=n;
      memcpy(header+headerUsed,p,count);
      headerUsed+=count; p+=count; n-=count;
      if(headerUsed==headerSize)startBody();
    }
    if(!n || phase!=Receiving)return;
    if(!owns || n>size-received || !layout(p,n)){
      reject("Die Datei passt nicht zu CM StepControl auf dem NodeMCU mit 4 MB.");
      return;
    }
    br_sha256_update(&sha,p,n);
    const size_t limit=size-holdBack;
    size_t send=received<limit ? limit-received : 0;
    if(send>n)send=n;
    if(send && Update.write(p,send)!=send){
      reject("Fehler beim Schreiben in den freien Flash-Bereich.");
      return;
    }
    if(send<n)memcpy(last+(received+send-limit),p+send,n-send);
    received+=n;
  }
 public:
  // ESP8266WebServer verarbeitet eine Anfrage in einem handleClient()-Aufruf.
  // Direkt danach auch unvollständig abgebrochene Uploads zurücksetzen.
  void reset(){
    discard();
    phase=Idle;error=nullptr;
    headerUsed=size=received=marker=postSize=0;
  }
  void receive(HTTPUpload& u,bool allowed){
    if(phase==Failed || phase==Done)return;
    if(!allowed){reject("Update gesperrt. Bitte erneut am NodeMCU freigeben.");return;}
    if(u.status==UPLOAD_FILE_ABORTED){reject("Übertragung abgebrochen.");return;}
    if(u.status==UPLOAD_FILE_START){
      if(phase!=Idle || u.name!="firmware" || !u.filename.endsWith(".cmu") ||
         u.contentLength>maxImage+headerSize+8192 || u.contentLength<headerSize+8192){
        reject("Wähle genau eine passende CMU-Datei.");return;
      }
      postSize=u.contentLength;
      phase=Receiving;
      return;
    }
    if(phase!=Receiving || u.totalSize!=headerUsed+received){
      reject("Unvollständige Übertragung.");return;
    }
    if(u.status==UPLOAD_FILE_WRITE && u.currentSize<=sizeof(u.buf)){
      writePart(u.buf,u.currentSize);return;
    }
    if(u.status!=UPLOAD_FILE_END || headerUsed!=headerSize || !owns || received!=size){
      reject("Unvollständige Update-Datei.");return;
    }
    uint8_t digest[32];
    br_sha256_out(&sha,digest);
    if(memcmp(digest,header+16,sizeof(digest))!=0){
      reject("Prüfsumme falsch. Bitte die CMU-Datei erneut herunterladen.");return;
    }
    phase=Ready;
  }
  bool finish(bool allowed) {
    if(phase==Done)return false;
    if(!allowed){reject("Update nicht freigegeben.");return false;}
    if(phase!=Ready || !owns){reject("Keine vollständige CMU-Datei empfangen.");return false;}
    if(Update.write(last,holdBack)!=holdBack || !Update.end(false)){
      reject("Flash-Prüfung fehlgeschlagen. Die bisherige Firmware bleibt aktiv.");
      return false;
    }
    owns=false;
    phase=Done;
    return true;
  }
  const char* message()const{
    if(phase==Done)return "Update geprüft. Der NodeMCU startet neu. Stromversorgung eingeschaltet lassen.";
    return error?error:"Update nicht abgeschlossen.";
  }
};
