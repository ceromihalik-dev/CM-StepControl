#pragma once
#include <stdint.h>

// Beide TMC2209-Module besitzen denselben STEP/DIR-Eingang. Leitungen und
// Mikroschritte werden extern festgelegt, ohne UART oder Treibererkennung.
namespace DriverProfile {
enum Id : uint8_t { WatterottV2=0, BigTreeTechV13=1, ULN2003=2 };
struct Specification {
  uint16_t fullSteps;
  uint8_t microsteps;
  bool enableLow;
  uint32_t steps() const { return uint32_t(fullSteps)*microsteps; }
};
constexpr Specification watterott={200,16,true};
constexpr Specification bigTreeTech={200,16,true};
inline bool valid(uint32_t id){return id==WatterottV2 || id==BigTreeTechV13 || id==ULN2003;}
inline bool compatible(uint32_t id,uint32_t stepsPerTurn) {
  if(!valid(id))return false;
  if(id==ULN2003)return true; // separater Vierphasenbetrieb, keine STEP/DIR-Leitungen
  const auto& spec=id==BigTreeTechV13 ? bigTreeTech : watterott;
  return spec.enableLow && spec.steps()==stepsPerTurn;
}
}
