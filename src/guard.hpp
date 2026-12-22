#pragma once
#include "weapons.hpp"
#include <algorithm>

namespace epic::guard {
// Default GuardSkill parameters for ordinary non-Epic melee sources.
struct State {
 double stamina=15.;
 unsigned hits{},sinceHit=41,sinceSpend=30,broken{},reaction{};
 std::string_view stance{};
 bool blocking()const{return !stance.empty()&&!broken;}
 void tick(std::string_view held){
  if(broken)--broken;
  if(reaction)--reaction;
  if(sinceHit<41)++sinceHit;
  if(sinceHit>40)hits=0;
  if(sinceSpend<30)++sinceSpend;
  if(sinceSpend>=30&&stamina<15.){
   auto ratio=stamina/(15.-stamina*.5);
   stamina=std::min(15.,stamina+.15*(1.+ratio*ratio));
  }
  if(held!=stance&&!broken)reaction=0;
  if(!broken)stance=held;
 }
 bool intercept(double forwardDot){
  if(!blocking()||!(forwardDot>0.))return false;
  sinceHit=sinceSpend=0;
  double cost=.6*++hits*.5;
  if(stamina<cost){broken=40;reaction=40;stamina=0.;}
  else {stamina-=cost;reaction=10;}
  return true;
 }
 std::string clip()const{
  if(broken)return stance=="biped/skill/guard_greatsword"?"biped/skill/guard_break2":"biped/skill/guard_break1";
  return std::string(stance)+(reaction?"_hit":"");
 }
};
inline std::string_view pose(weapons::Family main,weapons::Family off){
 if(off==weapons::Family::SHIELD)return {};
 auto m=weapons::motion(main,weapons::style(main,off),"BLOCK");
 return m&&m->count?m->variants[0]:std::string_view{};
}
}
