#pragma once
#include <Arduino.h>
static bool attachedD4=false;
static uint8_t dutyD4=255;
static unsigned changesD4=0;
inline uint32_t sigmaDeltaSetup(int c,uint32_t rate){assert(c==0&&rate==2000);return rate;}
inline void sigmaDeltaAttachPin(int pin){assert(pin==2);attachedD4=true;}
inline void sigmaDeltaDetachPin(int pin){assert(pin==2);attachedD4=false;}
inline void sigmaDeltaWrite(int c,uint8_t d){assert(c==0);dutyD4=d;changesD4++;}
