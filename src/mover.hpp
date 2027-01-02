#pragma once
#include "dodge.hpp"
#include "innate.hpp"
#include <numbers>
#include <type_traits>

namespace epic::mover {
using skills::Id;
struct Impulse{
 float x{},y{},z{};
 bool addHorizontal{};
};
inline Impulse vector(double yaw,double forward,double up,bool additive){
 auto angle=yaw*(std::numbers::pi/180.);
 return {float(-std::sin(angle)*forward),float(up),float(std::cos(angle)*forward),additive};
}
inline Impulse leap(unsigned amount,double pitch,double yaw){
 auto angle=std::clamp(70.+pitch,0.,70.);
 auto power=.05*(std::floor(7.466800212860107*std::log2(1.+std::min(amount,40u)))+angle/70.);
 auto radians=angle*(std::numbers::pi/180.);
 return vector(yaw,power*std::sin(radians),power*std::cos(radians),false);
}
struct Input{
 bool press{},held{},shared{},jump{};
 int forward{},left{};
};
struct Event{
 std::string_view clip;
 Impulse velocity;
 bool launch{},jump{};
 unsigned amount{};
};
struct State{
 Id equipped{},protection{};
 innate::Gesture key{};
 unsigned charge{},amount{},lock{},animation{},cooldown{};
 bool holding{},released{},spent{},wasJumping{},airborne{},trick{};
 // Epic ParCool uses the 0.7 s Phantom Ascent clip with 0.5 s inaction
 // but without the skill's impulse, spending, cooldown or fall protection.
 void startTrick(){animation=14;lock=10;trick=true;}
 bool inaction()const{return holding||(trick?lock:animation);}
 bool busy()const{return holding||lock;}
 // Bedrock can evaluate the same landing twice. Keep protection until
 // the grounded tick and scale the rounded loss, not the fall distance.
 float protectedDamage(float damage)const{
  auto skill=protection;
  if(skill==Id::phantom_ascent&&damage<2.5f)return 0;
  return skill==Id::demolition_leap?damage*.5f:damage;
 }
 template<class Pay=std::nullptr_t> Event tick(Id skill,Input in,bool ground,bool allowed,double pitch,double yaw,double boost,
            guard::State& stamina,bool creative,skills::Bonuses traits={},double hp=0.,Pay pay=nullptr,double weight=40.){
  if(skill!=equipped){*this={};equipped=skill;}
  if(lock)--lock;
  if(animation && --animation==0)trick=false;
  if(cooldown)--cooldown;
  if(ground){
   spent=false;
   if(airborne)protection=Id::none;
   airborne=false;
  }else airborne=true;
  bool jump=in.jump&&!wasJumping;
  wasJumping=in.jump;
  if(!allowed||lock){
   holding=false;key={};
   return {};
  }
  if(skill==Id::phantom_ascent){
   if(!ground&&jump&&!spent&&!cooldown){
    auto d=dodge::direction(in.forward,in.left);
    auto push=(in.forward||in.left)?(d.backward?-.15:.15):0.;
    spent=true;cooldown=4;lock=10;animation=14;trick=false;protection=skill;
    return {d.backward?"biped/skill/phantom_ascent_backward":"biped/skill/phantom_ascent_forward",
            vector(yaw+d.offset,push,.6+boost,true),true};
   }
   return {};
  }
  if(skill!=Id::demolition_leap||!ground){key={};holding=false;return {};}
  auto chargeCost=[&](double amountDue,bool drain=false){
   auto bill=skills::price(amountDue,stamina.stamina,hp,creative?skills::Bonuses{}:traits);
   if(!bill.allowed){
    if(!drain)return false;
    bill={stamina.stamina,0,true};
   }
   if constexpr(std::is_same_v<Pay,std::nullptr_t>){
    stamina.stamina-=bill.stamina;
    stamina.sinceSpend=0;
   }else if(!pay(bill))return false;
   hp-=bill.health;
   return true;
  };
  if(!holding){
   auto action=in.shared?key.update(in.press,in.held):in.press?innate::Action::skill:innate::Action::none;
   if(action==innate::Action::attack)return {{},{},false,true};
   if(action!=innate::Action::skill)return {};
   // SkillContainer.requestHold consumes during canUse in Survival,
   // then runs the resource consumer in both modes. Only startup scales.
   auto startup=.6*weight/40.;
   if(!creative&&!chargeCost(startup))return {};
   if(!chargeCost(startup,true))return {};
   charge=amount=0;holding=true;released=!in.held;
   return {"biped/skill/demolition_leap_charge",{}};
  }
  // PlayerPatch caps the integer tick count at 40. The expiry check
  // in Skill.updateContainer uses the uncapped floating-point clock.
  if(++charge>80){holding=false;return {};}
  if(std::min(40u,charge)%5==0&&amount<40&&chargeCost(.6))amount+=5;
  if(!in.held)released=true;
  if(!released||charge<=12)return {};
  holding=false;lock=8;animation=20;trick=false;protection=skill;
  return {"biped/skill/demolition_leap",leap(amount,pitch,yaw),true,false,amount};
 }
};
}
