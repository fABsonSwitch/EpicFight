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
inline constexpr std::array oneHand{
 reference::SwordPhase{"biped/combat/mob_onehand1",.08,.45,.55,.66,.95,.95,1.},
 reference::SwordPhase{"biped/combat/mob_onehand2",.08,.45,.50,.61,.95,.95,1.}
};
inline constexpr std::array skeleton{
 reference::SwordPhase{"wither_skeleton/sword_attack1",.16,.20,.30,.41,.70,.75,1.},
 reference::SwordPhase{"wither_skeleton/sword_attack2",.16,.25,.25,.36,.70,.75,1.},
 reference::SwordPhase{"wither_skeleton/sword_attack3",.16,.25,.25,.36,.70,.75,1.}
};
enum class Pattern{native,fist,tool,bones};
using Family=weapons::Family;
struct Style{
 Pattern pattern{Pattern::native};
 Family weapon{Family::unknown};
 bool wither{};
 bool operator==(Style const&)const=default;
 std::span<reference::SwordPhase const> phases()const{
  switch(pattern){
   case Pattern::fist:return combo;
   case Pattern::tool:return oneHand;
   case Pattern::bones:return skeleton;
   default:return {};
  }
 }
 double range()const{return pattern==Pattern::fist?1.8:2.;}
};
inline Style select(std::string_view name,std::string_view item){
 auto family=weapons::classify(item);
 if(name=="minecraft:skeleton"||name=="minecraft:stray"||name=="minecraft:wither_skeleton"){
  if(family==Family::SWORD)return {Pattern::bones,family,name=="minecraft:wither_skeleton"};
  return {};
 }
 if(name!="minecraft:zombie"&&name!="minecraft:husk"&&name!="minecraft:drowned")return {};
 switch(family){
 case Family::FIST:return {Pattern::fist,family};
 case Family::SWORD:case Family::AXE:case Family::PICKAXE:case Family::HOE:case Family::SHOVEL:
  return {Pattern::tool,family};
 default:return {};
 }
}
inline bool canStart(collision::Vec delta,double eyes,double reach=1.8){
 auto d=collision::dot(delta,delta);
 return d>0&&d<reach*reach&&std::abs(delta.y)<eyes;
}
enum class Motion{none,idle,walk,chase,attack};
struct Gait{std::string_view clip;unsigned ticks;float blend=.1f;};
inline Gait gait(Style s,Motion kind){
 if(s.pattern==Pattern::fist){
  if(kind==Motion::idle)return {"zombie/idle",53};
  if(kind==Motion::chase)return {"zombie/chase",10};
  return {"zombie/walk",14};
 }
 if(s.pattern==Pattern::bones&&kind==Motion::chase)return {"wither_skeleton/chase",17,.36f};
 if(s.wither)return kind==Motion::idle?Gait{"wither_skeleton/idle",53}:Gait{"wither_skeleton/walk",17};
 return kind==Motion::idle?Gait{"undead/idle",53}:Gait{"undead/walk",16};
}
struct Series{
 Style style{Pattern::fist,Family::FIST};
 unsigned next{},index{},age{};
 bool hit{},active{};
 Motion pose{};
 worldsword::ActorPose prior{};
 collision::Vec start{};
 double scale{};
 unsigned seen{},refresh{};
 void cancel(){active=false;pose=Motion::none;refresh=0;}
 void equip(Style value){
  if(value==style)return;
  cancel();style=value;index=next=0;
 }
 void begin(worldsword::ActorPose origin,double factor){
  auto size=style.phases().size();
  if(size==0)return;
  active=true;index=next;next=unsigned((next+1)%size);
  start=origin.feet;prior=origin;scale=factor;age=0;hit=false;pose=Motion::attack;
 }
 auto const& phase()const{return style.phases()[index];}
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
   auto transform=frame?worldsword::modelToWorld(*frame):std::nullopt;
   // WitherSkeletonPatch.getModelMatrix scales all three basis vectors.
   // Leave world translation and the behavior's 2-block test unchanged.
   if(transform&&style.wither)
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)
     transform->m[row*4+col]*=1.2;
   return transform;
  };
  if(!sweep::collect(r,clip,tool,p,t0,t1,1.,0,world,scratch,boxes,style.weapon))return false;
  hit=targetedsword::overlaps(boxes,target);
  return hit;
 }
};
}
