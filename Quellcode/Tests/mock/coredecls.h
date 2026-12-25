#pragma once
#include <stdint.h>
#include <stddef.h>
// Dieselbe CRC32 wie im ESP8266 Arduino Core 3.1.2.
inline uint32_t crc32(const void* ptr,size_t n,uint32_t crc=0xffffffffu) {
  const uint8_t* src=static_cast<const uint8_t*>(ptr);
  while (n--) {
    crc ^= uint32_t(*src++) << 24;
    for (unsigned i=0;i<8;i++) crc=crc&0x80000000u ? (crc<<1)^0x04c11db7u : crc<<1;
  }
  return crc;
}
