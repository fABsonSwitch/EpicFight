#pragma once
#include "collision.hpp"
#include "weapons.hpp"
#include <array>
#include <cstdint>
#include <numbers>
#include <utility>

namespace epic::impact {
enum class Kind{blade,blunt,eviscerate};
// WeaponCapability.Builder defaults to a blunt sound and a blade particle.
// Attack and skill phase properties override those fields independently.
struct Presentation {
 Kind particle;
 bool bluntSound;
 unsigned criticals{};
};
constexpr Presentation select(std::string_view item,std::string_view clip){
 if(clip=="biped/skill/eviscerate_second")return {Kind::eviscerate,false};
 if(clip=="biped/skill/revelation_normal"||clip=="biped/skill/revelation_twohand")return {Kind::blunt,true};
 bool sound=weapons::bluntHit(item);
 bool blunt=clip=="biped/skill/sharp_stab"||clip=="biped/skill/relentless_combo"||
  clip.starts_with("biped/combat/fist_auto")||clip=="biped/combat/fist_dash"||
  (sound&&item!="epicfight:glove"&&weapons::classify(item)!=weapons::Family::SHOVEL);
 // AirSlashAnimation.spawnHitParticle adds 15 CRIT particles after the normal hit.
 return {blunt?Kind::blunt:Kind::blade,sound,clip.ends_with("_airslash")?15u:0u};
}
// AttackAnimation resolves a mob's attacking hand just as it does for a
// player. Non-weapons use CapabilityItem's default blunt impact.
constexpr Presentation mobHit(std::string_view item,std::string_view clip){
 using F=weapons::Family;
 auto family=weapons::classify(item);
 if(family==F::unknown||family==F::SHIELD||family==F::BOW||family==F::CROSSBOW)return {Kind::blunt,true};
 return select(item,clip);
}
constexpr bool damagingContact(bool processed,bool shield,bool guarded){
 return processed&&!shield&&!guarded;
}
struct Cue {
 Kind kind;
 collision::Box body;
 double yaw;
 std::uint64_t actor;
 int dimension;
 unsigned generation;
 std::int64_t time;
 bool bluntSound{};
 unsigned criticals{};
 bool centered{};
 bool current(std::uint64_t owner,int dim,unsigned gen,std::int64_t now)const{
  return actor==owner&&dimension==dim&&gen==generation&&now>=time&&now-time<=250;
 }
 collision::Vec feet()const{return {body.center.x,body.center.y-body.half.y,body.center.z};}
 // HitParticleType.RANDOM_WITHIN_BOUNDING_BOX adds half a random
 // block to the centre height. HitCutParticle adds a second draw.
 template<class Random> collision::Vec origin(Random&& unit)const{
  if(kind==Kind::eviscerate)return body.center;
  auto point=body.center;
  // ThrownTridentPatch sends the target centre directly to HitCutParticle.
  if(!centered){
   point.x+=(2*unit()-1)*body.half.x;
   point.y+=unit()*.5;
   point.z+=(2*unit()-1)*body.half.x;
  }
  if(kind==Kind::blade)point.y+=unit()*.5;
  return point;
 }
 // EviscerateParticle receives 180 - attacker yaw, then multiplies
 // each horizontal component by an independent negative half-speed.
 collision::Vec burst()const{
  auto rad=yaw*std::numbers::pi/180.;
  return {10.*std::sin(rad),0.,10.*std::cos(rad)};
 }
};
// One entry per validated contact, including multiple targets of one swing.
// Actor references never cross from attack replay into the client tick.
struct Batch {
 std::array<Cue,collision::StrikeLedger::capacity> cues{};
 std::size_t count{};
 bool push(Cue const& cue){
  if(!cue.actor||!collision::finite(cue.body.center)||!collision::validHalf(cue.body.half)||!std::isfinite(cue.yaw))return false;
  if(count==cues.size())return false;
  cues[count++]=cue;
  return true;
 }
 void take(Batch& dest){
  if(&dest==this)return;
  dest.count=std::exchange(count,0u);
  std::copy_n(cues.begin(),dest.count,dest.cues.begin());
 }
};
}
