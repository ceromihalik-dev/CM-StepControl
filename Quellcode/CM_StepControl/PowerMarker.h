#pragma once
// Nur nach ausdrücklicher Freigabe für diese Dauerfahrt. RTC-Wörter
// 96..103 liegen außerhalb des von eboot verwendeten Bereichs.
namespace PowerMarker {
enum Evidence : uint8_t {NONE, RETAINED, LOST, UNCERTAIN, ERROR_RTC};
inline Evidence inspect(){
  uint32_t first[8],second[8];
  if(!ESP.rtcUserMemoryRead(96,first,sizeof first) ||
     !ESP.rtcUserMemoryRead(96,second,sizeof second) ||
     memcmp(first,second,sizeof first))return ERROR_RTC;
  unsigned equal=0;
  for(unsigned i=0;i<8;i++)equal+=first[i]==(0xa734d8b1u ^ (i*0x9e3779b9u));
  return equal==8 ? RETAINED : equal ? UNCERTAIN : LOST;
}
inline bool install(){
  uint32_t words[8];
  for(unsigned i=0;i<8;i++)words[i]=0xa734d8b1u ^ (i*0x9e3779b9u);
  return ESP.rtcUserMemoryWrite(96,words,sizeof words) && inspect()==RETAINED;
}
}
