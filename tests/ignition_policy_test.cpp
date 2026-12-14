#include "firmware/components/mini_auto/ignition_policy.h"
#include <cassert>
#include <iostream>

int main() {
  using mini_auto_core::IgnitionPolicy;
  using State=IgnitionPolicy::State;
  IgnitionPolicy p;
  p.update(std::nullopt,0); assert(p.stable()==State::UNKNOWN && !p.ap_requested());
  p.update(false,0); p.update(false,50); assert(p.stable()==State::OFF && !p.ap_requested());
  p.update(true,100); p.update(false,120); p.update(true,130);
  p.update(true,179); assert(p.stable()==State::OFF);
  p.update(true,180); assert(p.stable()==State::ON && p.ap_requested());
  p.update(false,200); p.update(false,250); assert(p.stable()==State::OFF && p.ap_requested());
  p.update(false,30249); assert(p.ap_requested());
  p.update(false,30250); assert(!p.ap_requested());
  p.update(std::nullopt,30300,true); assert(p.ap_requested() && p.stable()==State::UNKNOWN);
  p.update(std::nullopt,30301,false); assert(!p.ap_requested());
  p.update(true,30302); p.update(true,30352); assert(p.ap_requested());
  p.update(true,10); assert(p.stable()==State::UNKNOWN && !p.ap_requested());
  IgnitionPolicy inverted(50,30000,true);
  inverted.update(false,0); inverted.update(false,50); assert(inverted.stable()==State::ON);
  IgnitionPolicy reboot;
  assert(reboot.stable()==State::UNKNOWN && !reboot.ap_requested());
  std::cout << "ACC-Policy: Entprellung, Nachlauf, unbekannter Eingang, Invertierung und Neustart geprüft\n";
}
