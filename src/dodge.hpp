#pragma once
#include "guard.hpp"
#include <cmath>

namespace epic::dodge {
// Forge DodgeSkill chooses the backward clip only for negative vertical
// input. A positive horizontal component means left, as in Java's Input.
struct Direction {
 bool backward{};
 int offset{};
 int side{};
 std::string_view stepPath()const{
  if(side)return side>0?"biped/skill/step_left":"biped/skill/step_right";
  return backward?"biped/skill/step_backward":"biped/skill/step_forward";
 }
 std::string_view path()const{
  return backward?"biped/skill/roll_backward":"biped/skill/roll_forward";
 }
};
constexpr Direction direction(int forward,int left){
 forward=(forward>0)-(forward<0);
 left=(left>0)-(left<0);
 return {forward<0,-left*(forward?45*forward:90),forward?0:left};
}
// A completed roll may still have a matching actor identity. Each
// simulation side must yield to the next attack after its last tick.
constexpr bool moving(unsigned ticks,double duration){
 return ticks*.05+1e-8<duration;
}
constexpr double cost(double weight,double penalty=100.,bool quick=false){
 return (quick?3.:4.)*(1.+(weight/40.-1.)*std::clamp(penalty,0.,100.)/100.);
}
inline bool spend(guard::State& state,double weight,bool creative,bool quick=false){
 auto amount=cost(weight,100.,quick);
 if(!std::isfinite(amount)||amount<=0||state.broken||state.blocking()||
    (!creative&&state.stamina<amount))return false;
 if(!creative){
  state.stamina-=amount;
  state.sinceSpend=0;
 }
 return true;
}
// Consume only this frame's planned travel. Collision stops movement and
// cannot build up displacement to apply later on a clear path.
inline double step(double before,double after,double actual,bool backward,bool last,bool quick=false){
 if(last||!std::isfinite(before)||!std::isfinite(after)||!std::isfinite(actual))return 0.;
 double sign=backward?-1.:1.;
 auto allowance=std::clamp(sign*(after-before)+.14,0.,quick?1.:.75);
 return sign*std::clamp(sign*(after-actual),0.,allowance);
}
}
