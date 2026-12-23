#pragma once
#include "targeted_sword.hpp"

namespace epic::undead {
// MobCombatBehaviors.HUMANOID_FIST. Java loops the series, allowing
// another action to interrupt it. Each strike has one victim ledger.
inline constexpr std::array combo{
 reference::SwordPhase{"zombie/attack1",.1,.3,.4,.6,.85,.8833,1.},
 reference::SwordPhase{"zombie/attack2",.1,.3,.4,.6,.85,1.,1.},
 reference::SwordPhase{"zombie/attack3",.1,.5,.5,.6,1.15,1.05,1.}
};
inline bool canStart(collision::Vec delta,double eyes){
 auto d=collision::dot(delta,delta);
 return d>0&&d<1.8*1.8&&std::abs(delta.y)<eyes;
}
enum class Motion{none,idle,walk,chase,attack};
struct Series{
 unsigned next{},index{},age{};
 bool hit{},active{};
 Motion pose{};
 worldsword::ActorPose prior{};
 collision::Vec start{};
 double scale{};
 unsigned seen{},refresh{};
 void cancel(){active=false;pose=Motion::none;refresh=0;}
 void begin(worldsword::ActorPose origin,double factor){
  active=true;index=next;next=(next+1)%3;
  start=origin.feet;prior=origin;scale=factor;age=0;hit=false;pose=Motion::attack;
 }
 auto const& phase()const{return combo[index];}
 double at(unsigned tick)const{return std::max(0.,tick*.05-phase().blend);}
 bool attacking()const{return active&&at(age)+1.e-7<phase().recovery;}
 bool opening()const{return at(age)+1.e-7<phase().antic;}
 bool swing()const{return at(age)+1.e-7<phase().preDelay&&at(age+1)+1.e-7>=phase().preDelay;}
 bool sample(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,worldsword::ActorPose now,
             collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
  if(!active)return false;
  auto before=prior;prior=now;
  auto t0=at(age),t1=at(age+1);++age;
  auto const& p=phase();
  if(hit||t1<=p.preDelay+1.e-7||t0>=p.contact-1.e-7)return false;
  auto world=[&](float time){
   auto frame=worldsword::interpolate(before,now,std::clamp((time-t0)/(t1-t0),0.,1.));
   return frame?worldsword::modelToWorld(*frame):std::nullopt;
  };
  if(!sweep::collect(r,clip,tool,p,t0,t1,1.,0,world,scratch,boxes,weapons::Family::FIST))return false;
  hit=targetedsword::overlaps(boxes,target);
  return hit;
 }
};
}
