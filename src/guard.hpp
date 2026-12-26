#pragma once
#include "weapons.hpp"
#include "skills.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace epic::guard {
// Default GuardSkill parameters for ordinary non-Epic melee sources.
using skills::Id;
constexpr bool parryWeapon(weapons::Family f){
 using enum weapons::Family;
 return f==SWORD||f==TACHI||f==LONGSWORD||f==UCHIGATANA;
}
constexpr bool superior(weapons::Family f){
 using enum weapons::Family;
 return f==GREATSWORD||f==SPEAR||f==LONGSWORD||f==TACHI;
}
enum class Source {melee,projectile,explosion,magic};
// LivingEntity.isDamageSourceBlocked uses head yaw only. A source on
// the side plane, directly above, or behind the defender is not covered.
inline bool shieldFaces(double yaw,double dx,double dz){
 auto angle=yaw*std::acos(-1.)/180.;
 auto distance=std::hypot(dx,dz);
 // Bedrock positions are floats. Discard one unit of roundoff on the plane.
 return distance>=1.e-4&&dz*std::cos(angle)-dx*std::sin(angle)>std::numeric_limits<float>::epsilon()*distance;
}
// Ravager.blockedByShield uses Entity.push on stun and strongKnockback
// otherwise. Both add to existing velocity without a resistance multiplier.
template<class Vector>
inline Vector ravagerImpulse(Vector toSource,bool stunned){
 auto x=toSource.x,z=toSource.z;
 if(!stunned){
  auto scale=4.f/std::max(.001f,x*x+z*z);
  return {-x*scale,.2f,-z*scale};
 }
 auto largest=std::max(std::abs(x),std::abs(z));
 if(largest<.01f)return {0,0,0};
 auto root=std::sqrt(largest);
 auto scale=.05f/root*std::min(1.f,1.f/root);
 return {-x*scale,0,-z*scale};
}
// LivingEntity.blockedByShield calls knockback on the shield bearer.
// This is distinct from the skill guard's enchantment-based recoil.
template<class Vector>
inline Vector shieldRecoil(Vector velocity,Vector toSource,float resistance,bool grounded){
 auto strength=.5f*(1.f-std::clamp(resistance,0.f,1.f));
 auto distance=std::hypot(toSource.x,toSource.z);
 if(!(strength>0.f&&distance>0.f))return velocity;
 velocity.x=velocity.x*.5f-toSource.x/distance*strength;
 velocity.z=velocity.z*.5f-toSource.z/distance*strength;
 if(grounded)velocity.y=std::min(.4f,velocity.y*.5f+strength);
 return velocity;
}
// GuardSkill and ParryingSkill replace the incoming push for a living
// offender with the enchantment delta. Java 1.21.1 adds one per level.
inline float push(bool living,int knockback,bool parried,float resistance){
 float strength=living?.1f*knockback:parried?.25f*.4f:.25f;
 return strength*(1.f-std::clamp(resistance,0.f,1.f));
}
template<class Vector>
inline Vector recoil(Vector velocity,Vector toOffender,float strength,bool grounded){
 auto distance=std::hypot(toOffender.x,toOffender.z);
 if(!(strength>0.f&&distance>0.f))return velocity;
 velocity.x=velocity.x*.5f-toOffender.x/distance*strength;
 velocity.z=velocity.z*.5f-toOffender.z/distance*strength;
 if(grounded)velocity.y=std::min(.4f,float(velocity.y)*.5f);
 return velocity;
}
struct State {
 double stamina=15.;
 double maximum=15.,regen=1.;
 unsigned stagger{},hits{},sinceHit=41,sinceSpend=30,broken{},reaction{};
 std::string_view stance{};
 Id skill=Id::guard;
 unsigned sincePress=17,parryTick=8,motionIndex{};
 double penalty{};
 bool parried{};
 // PlayerPatch.copyOldData transfers expanded data only on a non-death
 // clone. A new life gets STAMINA's zero default and a fresh 30-tick wait.
 void join(bool transfer){
  auto saved=stamina;
  *this={};
  stamina=transfer?saved:0.;
  sinceSpend=0;
 }
 // GuardSkill clears the accumulated penalty on DELIVER_DAMAGE_POST.
 void dealtDamage(){hits=0;penalty=0.;}
 // A successful attack callback alone is not proof of health damage.
 void dealtHealthDamage(bool accepted,double before,double after){
  if(accepted&&std::isfinite(before)&&std::isfinite(after)&&after<before)dealtDamage();
 }
 bool interrupted()const{return broken||stagger;}
 bool blocking()const{return !stance.empty()&&!interrupted();}
 void tick(std::string_view held,Id selected=Id::guard,bool inaction=false){
  // PlayerPatch.preTickServer pauses the wait, not regeneration already
  // earned. The elapsed clock here is 30 - staminaRegenAwaitTicks.
  inaction=inaction||interrupted();
  if(selected!=skill){
   skill=selected;stance={};reaction=hits=motionIndex=0;penalty=0.;parried=false;
   sincePress=17;parryTick=8;
  }
  if(sincePress<17)++sincePress;
  if(parryTick<8)++parryTick;
  if(held.empty())parryTick=8;
  if(!held.empty()&&stance.empty()&&skill==Id::parrying&&sincePress>16)sincePress=parryTick=0;
  bool recoveringBreak=broken>0;
  if(recoveringBreak)--broken;
  if(stagger){--stagger;held={};}
  if(reaction)--reaction;
  // holdTick refreshes the penalty timestamp and updateContainer
  // resets the action clock every held tick, including between hits.
  if(!held.empty()&&!recoveringBreak){
   sinceHit=sinceSpend=0;
  }else{
   if(sinceHit<41)++sinceHit;
   if(sinceHit>40)dealtDamage();
   if(!inaction&&sinceSpend<30)++sinceSpend;
  }
  stamina=std::min(maximum,stamina);
  auto divisor=int(30.f*float(regen));
  if(divisor>0&&int(sinceSpend)>=900/divisor&&stamina<maximum){
   float current=float(stamina),cap=float(maximum);
   float ratio=current/(cap-current*.5f);
   stamina=std::min(cap,current+cap*.01f*(1.f+ratio*ratio)*float(regen));
  }
  if(held!=stance&&!broken)reaction=0;
  if(!broken)stance=held;
 }
 bool intercept(double forwardDot,weapons::Family weapon=weapons::Family::SWORD,Source source=Source::melee,double impact=.5){
  if(!blocking()||!(forwardDot>0.)||!std::isfinite(impact)||impact<0.)return false;
  bool active=skill==Id::parrying&&parryWeapon(weapon);
  bool enhanced=skill==Id::impact_guard&&superior(weapon);
  if(source!=Source::melee&&!enhanced&&!(active&&source==Source::projectile))return false;
  sinceHit=sinceSpend=0;
  parried=active&&parryTick<8;
  if(parried){
   ++motionIndex;parryTick=8;sincePress=17;
  }else{
   ++hits;
   penalty+=enhanced?.2:.6;
  }
  auto cost=impact*(parried?.1:penalty);
  // PlayerPatch.consumeForSkill does not force payment. A failed
  // payment breaks a normal guard but never turns a parry into a break.
  // Both guard breaks use a .05 s LongHit link and a 2 s clip.
  if(stamina<cost&&!parried){broken=reaction=41;}
  else {if(stamina>=cost)stamina-=cost;reaction=parried?14:10;}
  return true;
 }
 std::string clip()const{
  if(broken)return stance=="biped/skill/guard_greatsword"?"biped/skill/guard_break2":"biped/skill/guard_break1";
  if(reaction&&parried){
   bool longBlade=stance=="biped/skill/guard_longsword";
   unsigned index=1+(motionIndex-1)%2+(stance=="biped/skill/guard_dualsword");
   return std::string(longBlade?"biped/skill/guard_longsword_hit_active":"biped/skill/guard_sword_hit_active")+std::to_string(index);
  }
  return std::string(stance)+(reaction?"_hit":"");
 }
};
inline std::string_view pose(weapons::Family main,weapons::Family off){
 if(off==weapons::Family::SHIELD)return {};
 auto m=weapons::motion(main,weapons::style(main,off),"BLOCK");
 return m&&m->count?m->variants[0]:std::string_view{};
}
}
