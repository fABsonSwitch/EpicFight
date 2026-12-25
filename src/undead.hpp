#pragma once
#include "targeted_sword.hpp"
#include "arsenal.hpp"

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
inline constexpr std::array greatsword{
 arsenal::phases[25],arsenal::phases[26],
 reference::SwordPhase{"biped/combat/mob_greatsword1",.15,.45,.85,.95,2.2,2.2,1.}
};
static_assert(greatsword[0].clip=="biped/combat/greatsword_auto1"&&greatsword[1].clip=="biped/combat/greatsword_auto2");
inline constexpr std::array katana{
 reference::SwordPhase{"biped/combat/mob_uchigatana1",0.05,0.3,0.2,0.3,0.7,0.7,1.},
 reference::SwordPhase{"biped/combat/mob_uchigatana2",0.15,0.01,0.01,0.1,0.55,0.5667,1.},
 reference::SwordPhase{"biped/combat/mob_uchigatana3",0.15,0.01,0.1,0.2,0.7,0.7,1.},
};
inline constexpr std::array longblade{
 reference::SwordPhase{"biped/combat/mob_longsword1",0.15,0.15,0.25,0.35,1.55,1.55,1.},
 reference::SwordPhase{"biped/combat/mob_longsword2",0.25,0.3,0.45,0.55,1,1,1.},
};
inline constexpr std::array tachi{
 longblade[0],longblade[1],
 reference::SwordPhase{"biped/combat/mob_tachi_special",0.15,0.15,0.25,0.35,1,1,1.},
};
inline constexpr std::array spear{
 reference::SwordPhase{"biped/combat/mob_spear_onehand",0.15,0.15,0.4,0.5,1.1,1.1,1.},
};
inline constexpr std::array polearm{
 reference::SwordPhase{"biped/combat/mob_spear_twohand1",0.15,0.15,0.4,0.5,1,1,1.},
 reference::SwordPhase{"biped/combat/mob_spear_twohand2",0.15,0.15,0.4,0.5,1,1,1.},
 reference::SwordPhase{"biped/combat/mob_spear_twohand3",0.15,0.15,0.4,0.5,1,1,1.},
};
inline constexpr std::array dagger{
 reference::SwordPhase{"biped/combat/mob_dagger_onehand1",0.1,0.05,0.15,0.25,0.4,0.4167,1.},
 reference::SwordPhase{"biped/combat/mob_dagger_onehand2",0.1,0.05,0.01,0.1,0.45,0.45,1.},
 reference::SwordPhase{"biped/combat/mob_dagger_onehand3",0.1,0.3,0.5,0.6,0.9,0.9167,1.},
};
inline constexpr std::array knives{
 reference::SwordPhase{"biped/combat/mob_dagger_twohand1",0.15,0,0.05,0.15,1,1,1.},
 reference::SwordPhase{"biped/combat/mob_dagger_twohand2",0.1,0.25,0.75,0.85,1,1.3333,1.},
};
inline constexpr std::array paired{
 reference::SwordPhase{"biped/combat/mob_sword_dual1",0.1,0.35,0.4,0.5,1.15,1.1667,1.},
 reference::SwordPhase{"biped/combat/mob_sword_dual2",0.1,0.3,0.3,0.45,1.15,1.1667,1.},
 reference::SwordPhase{"biped/combat/mob_sword_dual3",0.1,0.25,0.85,0.95,1.4,1.4,1.},
};
inline constexpr std::array axes{
 reference::SwordPhase{"illager/swing_axe1",.2,.2,.3,.4,.9,.95,1.},
 reference::SwordPhase{"illager/swing_axe2",.1,.2,.3,.4,.9,.95,1.},
 reference::SwordPhase{"illager/swing_axe3",.1,.15,.45,.55,1.05,1.0667,1.}
};
inline constexpr std::array arachnid{
 reference::SwordPhase{"spider/attack",.15,.31,.31,.36,.44,.5,1.},
 reference::SwordPhase{"spider/jump_attack",.15,.25,.5,.6,1.,.75,1.}
};
inline constexpr std::array beast{
 reference::SwordPhase{"ravager/attack1",.16,.2,.4,.5,.55,1.3333,1.},
 reference::SwordPhase{"ravager/attack2",.16,.2,.4,.5,1.3,1.3333,1.},
 reference::SwordPhase{"ravager/attack3",.16,0.,1.1,1.16,1.6,1.6667,1.}
};
inline constexpr std::array kicks{
 reference::SwordPhase{"enderman/knee",.16,.25,.25,.31,1.,1.,1.},
 reference::SwordPhase{"enderman/kick_twice",.1,.15,.15,.21,1.6,1.6667,1.},
 reference::SwordPhase{"enderman/rush_kick",.16,.66,.7,.81,1.6,1.6667,1.},
 reference::SwordPhase{"enderman/jump_kick",.16,.8,.8,.9,1.3,1.5,1.},
 reference::SwordPhase{"enderman/tp_kick1",.06,.15,.3,.4,1.,1.,1.},
 reference::SwordPhase{"enderman/tp_kick2",.16,.15,.25,.45,1.,1.0417,1.},
 reference::SwordPhase{"enderman/grasp",.06,.5,.45,1.,1.,.75,1.}
};
inline constexpr std::array charge{
 reference::SwordPhase{"vex/charge",.11,.3,.3,.5,1.5,1.2833,1.}
};
enum class Body {standard,piglin,zombified,vindicator,pillager,evoker,witch,vex,enderman,spider,ravager};
inline Body body(std::string_view n){
 if(n=="minecraft:piglin"||n=="minecraft:piglin_brute")return Body::piglin;
 if(n=="minecraft:zombie_pigman"||n=="minecraft:zombified_piglin")return Body::zombified;
 if(n=="minecraft:vindicator")return Body::vindicator;
 if(n=="minecraft:pillager")return Body::pillager;
 if(n=="minecraft:evocation_illager"||n=="minecraft:evoker")return Body::evoker;
 if(n=="minecraft:witch")return Body::witch;
 if(n=="minecraft:vex")return Body::vex;
 if(n=="minecraft:enderman")return Body::enderman;
 if(n=="minecraft:spider"||n=="minecraft:cave_spider")return Body::spider;
 if(n=="minecraft:ravager")return Body::ravager;
 return Body::standard;
}
enum class Pattern{native,axeChain,spider,ravager,ender,vex,archer,fist,tool,bones,great,katana,longblade,tachi,spear,polearm,dagger,knives,paired};
inline constexpr std::string_view projected(std::string_view path){
 if(path==greatsword[0].clip)return "biped/combat/mob_greatsword_auto1";
 if(path==greatsword[1].clip)return "biped/combat/mob_greatsword_auto2";
 return path;
}
// Reactions shared with players have a second export for jointed mobs.
inline constexpr std::string_view jointed(std::string_view path){
 if(path=="biped/combat/hit_short")return "mob/combat/hit_short";
 if(path=="biped/combat/hit_long")return "mob/combat/hit_long";
 if(path=="biped/combat/knockdown")return "mob/combat/knockdown";
 if(path=="biped/interact/neutralized")return "mob/interact/neutralized";
 if(path=="biped/interact/blade_rush_hit")return "mob/interact/blade_rush_hit";
 return path;
}
using Family=weapons::Family;
struct Style{
 Pattern pattern{Pattern::native};
 Family weapon{Family::unknown};
 bool wither{};
 bool operator==(Style const&)const=default;
 std::span<reference::SwordPhase const> phases()const{
  switch(pattern){
   case Pattern::axeChain:return axes;
   case Pattern::spider:return arachnid;
   case Pattern::ravager:return beast;
   case Pattern::ender:return kicks;
   case Pattern::vex:return charge;
   case Pattern::fist:return combo;
   case Pattern::tool:return oneHand;
   case Pattern::bones:return skeleton;
   case Pattern::great:return greatsword;
   case Pattern::katana:return katana;
   case Pattern::longblade:return longblade;
   case Pattern::tachi:return tachi;
   case Pattern::spear:return spear;
   case Pattern::polearm:return polearm;
   case Pattern::dagger:return dagger;
   case Pattern::knives:return knives;
   case Pattern::paired:return paired;

   default:return {};
  }
 }
 double range()const{switch(pattern){
   case Pattern::great:case Pattern::polearm:case Pattern::spear:return 3.;
   case Pattern::paired:case Pattern::katana:case Pattern::longblade:case Pattern::tachi:return 2.5;
   case Pattern::fist:return 1.8;
   default:return 2.;
  }}
};
inline Style select(std::string_view name,std::string_view item,std::string_view off={}){
 auto family=weapons::classify(item);
 auto type=body(name);
 switch(type){
 case Body::spider:return {Pattern::spider,Family::FIST};
 case Body::enderman:return {Pattern::ender,Family::FIST};
 case Body::ravager:return {Pattern::ravager,Family::FIST};
 case Body::vex:return {Pattern::vex,family};
 case Body::vindicator:if(family==Family::AXE||family==Family::SWORD)return {Pattern::axeChain,family};break;
 case Body::witch:case Body::evoker:return {Pattern::archer,family};
 case Body::piglin:case Body::pillager:
  if(family==Family::BOW||family==Family::CROSSBOW)return {Pattern::archer,family};
  break;
 default:break;
 }
 if(name=="minecraft:skeleton"||name=="minecraft:stray"||name=="minecraft:wither_skeleton"){
  if(family==Family::BOW&&name!="minecraft:wither_skeleton")return {Pattern::archer,family};
  if(family==Family::SWORD)return {Pattern::bones,family,name=="minecraft:wither_skeleton"};
  return {};
 }
 if(type==Body::standard&&name!="minecraft:zombie_villager"&&name!="minecraft:zombie_villager_v2"&&name!="minecraft:zombie"&&name!="minecraft:husk"&&name!="minecraft:drowned")return {};
 auto other=weapons::classify(off);
 if(family==Family::SWORD&&other==Family::SWORD)return {Pattern::paired,family};
 switch(family){
 case Family::UCHIGATANA:return {Pattern::katana,family};
 case Family::LONGSWORD:return {Pattern::longblade,family};
 case Family::TACHI:return {Pattern::tachi,family};
 case Family::DAGGER:return {other==Family::DAGGER?Pattern::knives:Pattern::dagger,family};
 case Family::SPEAR:return {other==Family::SHIELD?Pattern::spear:Pattern::polearm,family};
 case Family::GREATSWORD:return {Pattern::great,family};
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
struct Gait{std::string_view clip;float blend=.1f;};
inline Gait gait(Style s,Motion kind){
 if(s.pattern==Pattern::archer){
  if(kind==Motion::idle)return {"undead/archer_idle"};
  if(kind==Motion::chase)return {"undead/archer_chase"};
  return {"undead/archer_walk"};
 }
 if(s.pattern==Pattern::fist){
  if(kind==Motion::idle)return {"zombie/idle"};
  if(kind==Motion::chase)return {"zombie/chase"};
  return {"zombie/walk"};
 }
 if(s.pattern==Pattern::bones&&kind==Motion::chase)return {"wither_skeleton/chase",.36f};
 if(s.wither)return kind==Motion::idle?Gait{"wither_skeleton/idle"}:Gait{"wither_skeleton/walk"};
 return kind==Motion::idle?Gait{"undead/idle"}:Gait{"undead/walk"};
}
inline Gait living(Style s,Motion kind,Body species,bool rage,bool aggressive){
 bool rest=kind==Motion::idle;
 switch(species){
 case Body::piglin:
  if(s.pattern==Pattern::archer)break;
  return rest?Gait{"piglin/idle"}:Gait{"piglin/walk"};
 case Body::zombified:
  if(kind==Motion::chase)return {"piglin/zombified_chase"};
  return rest?Gait{"piglin/zombified_idle"}:Gait{"piglin/zombified_walk"};
 case Body::vindicator:
  if(aggressive)return rest?Gait{"illager/idle_aggressive"}:Gait{"illager/chase"};
  return rest?Gait{"illager/idle"}:Gait{"illager/walk"};
 case Body::evoker:case Body::witch:
  return rest?Gait{"illager/idle"}:Gait{"illager/walk"};
 case Body::vex:return {"vex/idle"};
 case Body::spider:return rest?Gait{"spider/idle"}:Gait{"spider/crawl"};
 case Body::ravager:return rest?Gait{"ravager/idle"}:Gait{"ravager/walk"};
 case Body::enderman:
  if(rage)return rest?Gait{"enderman/rage_idle"}:Gait{"enderman/rage_walk"};
  return rest?Gait{"enderman/idle"}:Gait{"enderman/walk"};
 default:break;
 }
 return gait(s,kind);
}
struct Branch{
 Pattern pattern;
 unsigned series,index,follow,weight,delay;
 double low,high;
 float chance;
 std::string_view clip;
};
#include "mob_profiles.inc"
struct Series{
 unsigned follow{},teleportDelay{},teleportCooldown{},conversion{},gesture{};
 bool rage{},teleportReady{},aggressive{};
 std::string_view special{};

 bool selected{};
 Style style{Pattern::fist,Family::FIST};
 unsigned next{},index{},age{},cooldown{},alternate{};
 // Navigation often pauses for a tick at a waypoint. Use actual travel,
 // not residual velocity, and require a sustained stop before idling.
 collision::Vec feet{};
 unsigned quiet{},moving{};
 bool tracked{},walking{};
 Motion locomotion(collision::Vec pos,bool pursuing){
  auto d=pos-feet;
  feet=pos;
  double speed=std::hypot(d.x,d.z);
  if(!tracked||speed>1.5){tracked=true;quiet=moving=0;walking=false;}
  else if(speed>.018){quiet=0;if(moving<2)++moving;if(moving==2)walking=true;}
  else if(speed<.006){moving=0;if(quiet<4)++quiet;if(quiet==4)walking=false;}
  return !walking?Motion::idle:pursuing?Motion::chase:Motion::walk;
 }
 // Cap only the authored forward lunge. Repeated contact should not
 // force overlapping hitboxes and trigger alternating separation pushes.
 double lunge(double delta,double separation,double radii,double facing)const{
  if(delta<=0.||facing<=0.)return delta;
  return std::min(delta,std::max(0.,separation-radii-.06));
 }
 void tickCooldowns(){if(cooldown)--cooldown;if(alternate)--alternate;}
 // Evaluate distance-gated alternatives before committing the next animation.
 bool pick(double distance,float chance,float weight){
  return pickWith(distance,[=]{return chance;},[=]{return weight;});
 }
 template<class Chance,class Weight>
 bool pickWith(double distance,Chance chance,Weight weight){
  selected=false;
  if(style.pattern==Pattern::axeChain){
   if(distance>=3.){next=0;return false;}
   return true;
  }
  if(style.pattern==Pattern::spider){
   if(distance>=2.5)return false;
   next=distance>=2.||weight()>=100.f/130.f;
   return true;
  }
  if(style.pattern==Pattern::ravager){
   if(next==1&&distance<2.25)return true;
   next=0;
   if(distance>=2.4)return false;
   if(chance()<.1f&&(distance>=2.25||weight()>=.5f))next=2;
   return next==2||distance<2.25;
  }
  if(style.pattern==Pattern::vex)return distance<7.&&chance()<.1f;
  if(style.pattern==Pattern::ender){
   if(rage){next=6;return distance<2.;}
   if(distance>=8.||teleportReady)return teleportReady;
   unsigned weights[4]={distance<1.6?40u:0u,distance<2.?40u:0u,
    !cooldown&&distance>=1.6&&distance<5.&&chance()<.16f?10u:0u,
    !alternate&&distance<4.&&chance()<.16f?10u:0u};
   unsigned total=weights[0]+weights[1]+weights[2]+weights[3];
   if(!total)return false;
   auto roll=std::min(total-1,unsigned(weight()*total));
   for(next=0;next<4;++next){
    if(roll<weights[next])break;
    roll-=weights[next];
   }
   if(next==2)cooldown=100;
   if(next==3)alternate=100;
   return true;
  }
  Branch const* pool[3]{};
  unsigned count=0,total=0;
  auto selectBranch=[&](Branch const& b){
   selected=true;next=b.index;follow=b.follow;
   if(b.delay)(b.series==1?alternate:cooldown)=b.delay;
   return true;
  };
  for(auto const& b:branches){
   if(b.pattern!=style.pattern||distance<b.low||distance>=b.high)continue;
   if(!b.series&&b.index&&b.index!=next)continue;
   if(b.delay&&(b.series==1?alternate:cooldown))continue;
   if(b.chance<1.f&&chance()>=b.chance)continue;
   if(!b.series&&b.index)return selectBranch(b);
   pool[count++]=&b;
   total+=b.weight;
  }
  if(!count){next=0;return false;}
  if(count==1)return selectBranch(*pool[0]);
  auto slot=std::min(unsigned(weight()*total),total-1);
  for(unsigned i=0;i<count;++i){
   if(slot<pool[i]->weight)return selectBranch(*pool[i]);
   slot-=pool[i]->weight;
  }
  return false;
 }
 bool hit{},active{};
 unsigned window{};
 Motion pose{};
 worldsword::ActorPose prior{};
 collision::Vec start{};
 double scale{};
 unsigned seen{},settle{};
 void cancel(){selected=active=tracked=walking=false;pose=Motion::none;next=0;}
 void equip(Style value){
  if(value==style)return;
  cancel();style=value;index=next=cooldown=alternate=0;
 }
 void begin(worldsword::ActorPose origin,double factor){
  auto size=style.phases().size();
  if(size==0)return;
  active=true;index=next;next=selected?follow:unsigned((next+1)%size);selected=false;
  if(style.pattern==Pattern::ender||style.pattern==Pattern::spider)next=0;
  teleportReady=false;window=0;
  start=origin.feet;prior=origin;scale=factor;age=0;hit=false;pose=Motion::attack;
 }
 auto const& phase()const{return style.phases()[index];}
 double at(unsigned tick)const{return std::max(0.,tick*.05-phase().blend);}
 bool attacking()const{return active&&at(age)+1.e-7<phase().recovery;}
 bool opening()const{return at(age)+1.e-7<phase().antic;}
 // Java multi-phase attacks have a separate victim ledger per hand swing.
 reference::SwordPhase strike(double time)const{
  auto p=phase();
  if(style.pattern==Pattern::ender&&index==1&&time>=.6-1e-7){p.preDelay=.75;p.contact=.81;}
  if(style.pattern==Pattern::longblade||style.pattern==Pattern::tachi){
   if(index==0&&time>=.65-1e-7){p.preDelay=1.;p.contact=1.1;}
  }else if(style.pattern==Pattern::paired&&index<2&&time>=.55-1e-7){
   p.preDelay=.65;p.contact=.75;
  }else if(style.pattern==Pattern::knives&&!index){
   if(time>=.5-1e-7){p.preDelay=.55;p.contact=.65;}
   else if(time>=.3-1e-7){p.preDelay=.3;p.contact=.4;}
  }
  return p;
 }
 bool swing()const{
  auto p=strike(at(age));
  return at(age)<=p.preDelay+1.e-7&&at(age+1)>p.preDelay+1.e-7;
 }
 bool sample(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,worldsword::ActorPose now,
             collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
  if(!active)return false;
  auto before=prior;prior=now;
  auto t0=at(age),t1=at(age+1);++age;
  auto p=strike(t0);
  auto current=unsigned(std::lround(p.preDelay*1000));
  if(window!=current){window=current;hit=false;}
  if(hit||t1<=p.preDelay+1.e-7||t0>=p.contact-1.e-7)return false;
  auto world=[&](float,double fraction){
   auto frame=worldsword::interpolate(before,now,fraction);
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
