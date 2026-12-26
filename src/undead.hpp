#pragma once
#include "targeted_sword.hpp"
#include "ranged_mob.hpp"
#include "arsenal.hpp"
#include <optional>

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
// Zombie.BABY_DIMENSIONS uses half of EntityType.ZOMBIE's 0.6 width.
// Bedrock reports 0.49. Use Java width for approach travel only.
inline double approachWidth(std::string_view name,bool baby,double nativeWidth){
 if(baby&&(name=="minecraft:zombie"||name=="minecraft:husk"||name=="minecraft:drowned"||
    name=="minecraft:zombie_villager"||name=="minecraft:zombie_villager_v2"||
    name=="minecraft:zombie_pigman"||name=="minecraft:zombified_piglin"))return .3;
 return nativeWidth;
}
// In 21.17.3.1 the grounded player moved 0.220–0.224 on the first
// tick of the iron sword combo (0.44 raw stun impulse). Convert once,
// after armour and resistance, without reducing the actual stun.
inline float defenderMotion(std::string_view clip,weapons::Family weapon,bool grounded,float impulse){
 if(grounded&&weapon==weapons::Family::SWORD&&(clip==oneHand[0].clip||clip==oneHand[1].clip))
  return impulse*.5f;
 return impulse;
}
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
inline constexpr std::array golemAttacks{
 reference::SwordPhase{"iron_golem/attack1",.2,.1,.2,.35,.9,1.,1.},
 reference::SwordPhase{"iron_golem/attack2",.34,.1,.4,.6,1.3,1.4,1.},
 reference::SwordPhase{"iron_golem/attack3",.16,.4,.4,.5,.9,.9333,1.},
 reference::SwordPhase{"iron_golem/attack4",.16,.4,.4,.5,.9,.9333,1.}
};
inline constexpr std::array hoglinAttacks{
 reference::SwordPhase{"hoglin/attack",.16,.25,.25,.45,1.,1.,1.}
};
enum class Body {standard,golem,hoglin,piglin,zombified,vindicator,pillager,evoker,witch,vex,enderman,spider,ravager,creeper};
inline Body body(std::string_view n){
 if(n=="minecraft:iron_golem")return Body::golem;
 if(n=="minecraft:hoglin"||n=="minecraft:zoglin")return Body::hoglin;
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
 if(n=="minecraft:creeper")return Body::creeper;
 return Body::standard;
}
// Mobs whose every motion comes from Epic Fight, whatever they hold.
inline bool known(std::string_view n){
 return body(n)!=Body::standard||n=="minecraft:zombie"||n=="minecraft:husk"||n=="minecraft:drowned"||
        n=="minecraft:zombie_villager"||n=="minecraft:zombie_villager_v2"||n=="minecraft:skeleton"||
        n=="minecraft:stray"||n=="minecraft:wither_skeleton";
}
// MobPatch.isTargetInvulnerable exempts an explicitly selected opponent
// from the same-faction filter. Unpatched animals have no mob faction.
enum class Faction {none,undead,wither,illager,piglin,zombified,ender,neutral,villager};
inline Faction faction(std::string_view name){
 if(name=="minecraft:wither_skeleton")return Faction::wither;
 if(name=="minecraft:iron_golem")return Faction::villager;
 // These patches use the single-argument MobPatch constructor.
 if(name=="minecraft:hoglin"||name=="minecraft:wither"||name=="minecraft:ender_dragon")return Faction::neutral;
 if(name=="minecraft:zoglin")return Faction::zombified;
 switch(body(name)){
 case Body::piglin:return Faction::piglin;
 case Body::zombified:return Faction::zombified;
 case Body::enderman:return Faction::ender;
 case Body::ravager:case Body::vex:case Body::vindicator:case Body::pillager:case Body::evoker:return Faction::illager;
 case Body::witch:case Body::creeper:case Body::spider:return Faction::neutral;
 default:return known(name)?Faction::undead:Faction::none;
 }
}
inline bool protectedAlly(std::string_view source,std::string_view victim,bool opponent){
 auto f=faction(source);
 return !opponent&&f!=Faction::none&&f==faction(victim);
}
inline unsigned strikeLimit(std::string_view mob,std::string_view main,std::string_view off){
 if(mob=="minecraft:ravager")return 8;
 if(mob=="minecraft:iron_golem"||mob=="minecraft:hoglin"||mob=="minecraft:zoglin")return 4;
 return arsenal::baseTargets(main,weapons::classify(off));
}
inline constexpr auto mountedAttack=[]{
 for(auto p:arsenal::phases)if(p.clip=="biped/combat/sword_mount_attack")return std::array{p};
 return std::array<reference::SwordPhase,1>{};
}();
static_assert(mountedAttack[0].preDelay==.2&&mountedAttack[0].contact==.25);
enum class Pattern{native,golem,hoglin,axeChain,spider,ravager,ender,vex,archer,fist,tool,bones,great,katana,longblade,tachi,spear,polearm,dagger,knives,paired,mounted};
inline constexpr std::string_view projected(std::string_view path){
 if(path==mountedAttack[0].clip)return "biped/combat/mob_sword_mount_attack";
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
 bool wither{},caveSpider{},glove{},baby{};
 // MoveCoordFunctions reads the capability of the attacking hand.
 // WeaponCapability.Builder defaults to .2, with two preset overrides.
 // An empty hand uses CapabilityItem.EMPTY, even on the fist moveset.
 double weaponReach()const{
  switch(weapon){
   case Family::SPEAR:case Family::GREATSWORD:return 1.;
   case Family::FIST:return glove?.2:0.;
   case Family::SWORD:case Family::AXE:case Family::HOE:case Family::SHOVEL:
   case Family::PICKAXE:case Family::UCHIGATANA:case Family::DAGGER:
   case Family::LONGSWORD:case Family::TACHI:case Family::TRIDENT:return .2;
   default:return 0.;
  }
 }
 double modelScale()const{return (baby?.5:1.)*(wither?1.2:caveSpider?.7:1.);}
 bool operator==(Style const&)const=default;
 std::span<reference::SwordPhase const> phases()const{
  switch(pattern){
   case Pattern::mounted:return mountedAttack;
   case Pattern::axeChain:return axes;
   case Pattern::spider:return arachnid;
   case Pattern::golem:return golemAttacks;
   case Pattern::hoglin:return hoglinAttacks;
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
   case Pattern::mounted:case Pattern::fist:return 1.8;
   default:return 2.;
  }}
};
inline Style select(std::string_view name,std::string_view item,std::string_view off={}){
 auto family=weapons::classify(item);
 auto type=body(name);
 if(name=="minecraft:drowned"&&family==Family::TRIDENT)return {Pattern::spear,family};
 switch(type){
 case Body::spider:return {Pattern::spider,Family::FIST,false,name=="minecraft:cave_spider"};
 case Body::enderman:return {Pattern::ender,Family::FIST};
 case Body::golem:return {Pattern::golem,Family::FIST};
 case Body::hoglin:return {Pattern::hoglin,Family::FIST};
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
  return {Pattern::native,family,name=="minecraft:wither_skeleton"};
 }
 if(type==Body::creeper||!known(name))return {};
 auto other=weapons::classify(off);
 if(family==Family::SWORD&&other==Family::SWORD)return {Pattern::paired,family};
 switch(family){
 case Family::UCHIGATANA:return {Pattern::katana,family};
 case Family::LONGSWORD:return {Pattern::longblade,family};
 case Family::TACHI:return {Pattern::tachi,family};
 case Family::DAGGER:return {other==Family::DAGGER?Pattern::knives:Pattern::dagger,family};
 case Family::SPEAR:return {other==Family::SHIELD?Pattern::spear:Pattern::polearm,family};
 case Family::GREATSWORD:return {Pattern::great,family};
 case Family::FIST:return {Pattern::fist,family,false,false,item=="epicfight:glove"};
 case Family::SWORD:case Family::AXE:case Family::PICKAXE:case Family::HOE:case Family::SHOVEL:
  return {Pattern::tool,family};
 default:return {Pattern::native,family};
 }
}
// HumanoidMobPatch.setAIAsMounted uses infantry goals on non-horse
// vehicles. Illagers and piglins override it with an empty method.
inline Style rider(std::string_view name,std::string_view item,std::string_view off,std::string_view vehicle){
 auto s=select(name,item,off);
 if(vehicle.empty())return s;
 auto species=body(name);
 if(species!=Body::standard&&species!=Body::zombified&&species!=Body::witch)return {};
 if(!weapons::jumpingMount(vehicle))return s;
 // isArmed checks SwordItem (including TieredWeaponItem), DiggerItem
 // and TridentItem. Uchigatana and glove extend WeaponItem instead.
 switch(s.weapon){
 case Family::AXE:case Family::HOE:case Family::PICKAXE:case Family::SHOVEL:
 case Family::SWORD:case Family::TRIDENT:case Family::GREATSWORD:case Family::LONGSWORD:
 case Family::SPEAR:case Family::TACHI:case Family::DAGGER:
  s.pattern=Pattern::mounted;return s;
 default:s.pattern=Pattern::native;return s;
 }
}
inline bool canStart(collision::Vec delta,double eyes,double reach=1.8){
 auto d=collision::dot(delta,delta);
 return d>0&&d<reach*reach&&std::abs(delta.y)<eyes;
}
enum class Motion{none,idle,walk,chase,fall,mount,attack};
struct Gait{std::string_view clip;float blend=.1f;};
inline Gait gait(Style s,Motion kind,bool aggressive=false){
 // ZombiePatch.entityPairing maps an armed Drowned to BIPED_IDLE and
 // BIPED_WALK, including pursuit. Only the throw raises the trident.
 if(s.weapon==Family::TRIDENT&&s.pattern==Pattern::spear)
  return kind==Motion::idle?Gait{"undead/idle"}:Gait{"undead/walk"};
 // Bedrock still raises and aims a ranged weapon. Leave it the arms.
 bool aims=s.pattern==Pattern::archer||s.weapon==Family::TRIDENT||s.weapon==Family::BOW||s.weapon==Family::CROSSBOW;
 if(aims&&aggressive){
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
 bool still=kind==Motion::fall||kind==Motion::mount;
 bool biped=species!=Body::golem&&species!=Body::hoglin&&species!=Body::vex&&species!=Body::enderman&&species!=Body::spider&&species!=Body::ravager&&species!=Body::creeper;
 if(still&&biped)return {kind==Motion::fall?"undead/fall":"undead/mount"};
 bool rest=still||kind==Motion::idle;
 switch(species){
 case Body::creeper:return rest?Gait{"creeper/idle"}:Gait{"creeper/walk"};
 case Body::piglin:
  if(s.baby&&!rest)return {"undead/baby_run"};
  if(s.pattern==Pattern::archer&&aggressive)break;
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
 case Body::golem:return rest?Gait{"iron_golem/idle"}:Gait{"iron_golem/walk"};
 case Body::hoglin:return rest?Gait{"hoglin/idle"}:Gait{"hoglin/walk"};
 case Body::ravager:return rest?Gait{"ravager/idle"}:Gait{"ravager/walk"};
 case Body::enderman:
  if(rage)return rest?Gait{"enderman/rage_idle"}:Gait{"enderman/rage_walk"};
  return rest?Gait{"enderman/idle"}:Gait{"enderman/walk"};
 default:break;
 }
 return gait(s,kind,aggressive);
}
// CombatBehaviors: a step is one Behavior, a chain is one BehaviorSeries.
struct Step{double low,high;float chance;std::string_view clip;};
// TargetInDistance uses strict comparisons at both ends. Teleport has
// its own goal, but the same distance and eye-height predicates.
inline constexpr bool inRange(double distance,double low,double high){
 return low<distance&&distance<high;
}
inline bool teleportTarget(collision::Vec delta,double eyes){
 return std::abs(delta.y)<eyes&&inRange(std::hypot(delta.x,delta.y,delta.z),8.,100.);
}
struct Chain{
 Pattern pattern;
 bool rage;
 unsigned weight,cooldown;
 bool interruptible,looping;
 unsigned first,count;
};
#include "mob_profiles.inc"
// TargetGoal.canContinueToUse runs on the two-tick goal clock. A zero
// budget leaves non-sight goals and brain-managed targets with their AI.
inline unsigned sightBudget(std::string_view mob,std::string_view target,bool retaliation){
 auto kind=body(mob);
 if(kind==Body::piglin||kind==Body::zombified||kind==Body::enderman||kind==Body::vex||
    kind==Body::witch||kind==Body::creeper)return 0;
 if(retaliation)return 300;
 if(target=="minecraft:player")return kind==Body::evoker?300:60;
 if(target=="minecraft:iron_golem"&&kind!=Body::evoker)return 60;
 if((kind==Body::vindicator||kind==Body::ravager)&&
    (target=="minecraft:villager"||target=="minecraft:villager_v2"||target=="minecraft:wandering_trader"))return 60;
 return 0;
}
struct SightMemory{
 std::uint64_t target{};
 unsigned unseen{},limit{};
 bool keep(std::uint64_t id,unsigned budget,bool clear){
  if(!id||!budget){*this={};return true;}
  if(id!=target){target=id;unseen=0;limit=budget;}
  limit=std::max(limit,budget);
  if(clear)unseen=0;
  else if(unseen<=limit)unseen+=2;
  return unseen<=limit;
 }
};
struct Series{
 rangedmob::Spells spells;
 rangedmob::Throw throwing;
 SightMemory sight{};
 std::uint64_t targetId{};
 // Bedrock reports the Ravager's shield stun on the following host tick.
 std::optional<std::array<float,2>> pendingShield{};
 unsigned teleportDelay{},teleportCooldown{},conversion{},gesture{};
 bool rage{},teleportReady{};
 std::string_view special{};

 Style style{Pattern::fist,Family::FIST};
 unsigned next{},index{},age{};
 // One slot for each chain of the current pattern.
 struct Slot{unsigned step{},cooldown{};bool finished{};};
 std::array<Slot,4> slots{};
 int current{-1};
 unsigned rest{};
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
 // TRACE_TARGET_DISTANCE reserves 0.7 times both widths plus weapon reach.
 // Recheck the remaining travel if the target moved during anticipation.
 double clearance(double radii)const{return 1.4*radii+style.weaponReach();}
 double lunge(double delta,double separation,double radii,double facing)const{
  if(delta<=0.||facing<=0.)return delta;
  return std::min(delta,std::max(0.,separation-clearance(radii)));
 }
 void tick(){if(rest)--rest;}
 std::span<Chain const> options()const{
  auto match=[&](Chain const& c){return c.pattern==style.pattern&&c.rage==(rage&&style.pattern==Pattern::ender);};
  auto from=std::find_if(std::begin(chains),std::end(chains),match);
  return {from,std::find_if_not(from,std::end(chains),match)};
 }
 // AnimatedAttackGoal.tick. Java's goal selector runs it on every second
 // tick, so the caller does too. Cooldowns count those runs, and only while
 // no action is playing. Returns true when next holds a new attack.
 template<class Random>
 bool think(double distance,bool level,bool busy,Random random,double angle=0.){
  // DROWNED_TRIDENT repeats the one-handed spear thrust, but only
  // within 1.8 blocks. The normal spear series has a longer reach.
  if(style.pattern==Pattern::mounted||(style.pattern==Pattern::spear&&style.weapon==Family::TRIDENT)){
   next=0;
   return !busy&&level&&inRange(distance,0.,1.8);
  }
  if(style.pattern==Pattern::vex){
   // VexPatch.ChargeAttackGoal holds its counter for 20 runs.
   if(busy||rest||random()>=.1f||distance>=7.)return false;
   next=0;rest=40;return true;
  }
  if(teleportReady)return !busy;
  auto list=options();
  if(!busy)for(auto& slot:slots)if(slot.cooldown)--slot.cooldown;
  auto step=[&](int i)->Step const&{return steps[list[i].first+slots[i].step];};
  auto allowed=[&](int i){
   auto const& s=step(i);
   // GOLEM_ATTACK4 has only the eye-height predicate. The boar brain
   // uses TargetInPovHorizontal with two strict angle boundaries.
   return (s.chance>=1.f||random()<s.chance)&&level&&(!s.high||inRange(distance,s.low,s.high))&&
          (style.pattern!=Pattern::hoglin||(angle>0.&&angle<20.));
  };
  auto choose=[&](int i){
   auto clip=step(i).clip;
   auto all=style.phases();
   next=unsigned(std::find_if(all.begin(),all.end(),[&](auto const& p){return p.clip==clip;})-all.begin());
   return next<all.size();
  };
  auto count=[&](int i){
   auto& slot=slots[i];
   slot.finished=++slot.step>=list[i].count;
   if(slot.finished)slot.step=0;
  };
  // The running chain cannot be drawn. A drawn chain starts its cooldown.
  auto draw=[&]{
   std::array<bool,4> open{};
   float total=0;
   for(int i=0;i<int(list.size());++i)
    if(i!=current&&!slots[i].cooldown&&allowed(i)){open[i]=true;total+=float(list[i].weight);}
   float roll=random(),sum=0;
   for(int i=0;i<int(list.size());++i){
    if(!open[i])continue;
    sum+=float(list[i].weight)/total;
    if(roll<sum){slots[i].cooldown=list[i].cooldown;return i;}
   }
   return -1;
  };
  auto release=[&]{slots[current].finished=false;current=-1;};
  if(current<0){
   if(busy)return false;
   int i=draw();
   if(i<0)return false;
   current=i;
   bool found=choose(i);
   count(i);
   if(slots[i].finished&&!list[i].looping)release();
   return found;
  }
  if(list[current].interruptible)
   if(int i=draw();i>=0){current=i;return choose(i);}
  if(slots[current].finished&&!list[current].looping){release();return false;}
  if(allowed(current)){
   bool found=choose(current);
   count(current);
   return found;
  }
  if(!list[current].looping)slots[current].step=0;
  current=-1;
  return false;
 }
 // The client runs one of our clips until told otherwise.
 bool owned{},trail{},locked{};
 collision::StrikeLedger victims{};
 bool active{};
 unsigned window{},ended{};
 std::string_view gaitClip{};
 worldsword::ActorPose prior{};
 collision::Vec start{};
 double scale{};
 unsigned seen{};
 // ClientAnimator.postInit starts the first living motion immediately.
 // Only transitions between established tracks use a link.
 // Acquiring a target during a fall or a ride does not change the clip.
 bool needsGait(Gait gait)const{return !owned||gaitClip!=gait.clip;}
 float gaitLink(Gait gait)const{return owned?gait.blend:0.f;}
 // Avoid replacing the held final frame with a one-tick gait before the
 // two-tick goal selector has had an opportunity to start the next chain.
 bool awaitSelection(bool pursuing){
  return active&&pursuing&&style.pattern!=Pattern::vex&&ended++<2;
 }
 void cancel(){active=tracked=walking=throwing.active=false;gaitClip={};next=ended=0;}
 void restart(){slots={};current=-1;}
 void equip(Style value){
  if(value==style)return;
  cancel();restart();throwing={};style=value;index=next=rest=0;
 }
 void begin(worldsword::ActorPose origin,double factor){
  auto size=style.phases().size();
  if(size==0)return;
  active=true;index=next;next=unsigned((next+1)%size);
  teleportReady=false;window=ended=0;
  start=origin.feet;prior=origin;scale=factor;age=0;victims.reset();gaitClip={};
 }
 auto const& phase()const{return style.phases()[index];}
 // AttackAnimation.getPlaySpeed. Mobs have no attack speed attribute, which
 // Java reads as 1. Clips without a basis speed then last about one second.
 double speed()const{
  auto const& p=phase();
  bool basis=p.clip==greatsword[0].clip||p.clip==greatsword[1].clip;
  return std::round((basis?1./p.basisAttackSpeed:p.duration)*1000.)/1000.;
 }
 double at(unsigned tick)const{return std::max(0.,tick*.05*speed()-phase().blend);}
 // Movement and combos open at recovery. New chains wait for the clip's end.
 bool attacking()const{return active&&at(age)+1.e-7<std::min(phase().recovery,phase().duration);}
 bool busy()const{return active&&at(age)+1.e-7<phase().duration;}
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
 bool advance(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,worldsword::ActorPose now,
             rig::Sample& scratch,sweep::Samples& boxes){
  if(!active)return false;
  auto before=prior;prior=now;
  auto t0=at(age),t1=at(age+1);++age;
  auto p=strike(t0);
  auto current=unsigned(std::lround(p.preDelay*1000));
  if(window!=current){window=current;victims.reset();}
  if(t1<=p.preDelay+1.e-7||t0>=p.contact-1.e-7)return false;
  auto world=[&](float,double fraction){
   auto frame=worldsword::interpolate(before,now,fraction);
   auto transform=frame?worldsword::modelToWorld(*frame):std::nullopt;
   // LivingEntityPatch applies age scale before species adjustments.
   // Leave world translation and the behavior's 2-block test unchanged.
   if(transform&&style.modelScale()!=1.)
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)
     transform->m[row*4+col]*=style.modelScale();
   return transform;
  };
  return sweep::collect(r,clip,tool,p,t0,t1,1.,0,world,scratch,boxes,style.weapon);
 }
 // Single stationary target used by the clip and armature checks.
 bool sample(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,worldsword::ActorPose now,
             collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
  if(!advance(r,clip,tool,now,scratch,boxes)||victims.hits||!targetedsword::overlaps(boxes,target))return false;
  ++victims.hits;
  return true;
 }
};
}
