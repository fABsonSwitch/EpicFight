#pragma once
#include "guard.hpp"
#include "collision.hpp"
#include <cmath>

namespace epic::dodge {
// DodgeAnimation.begin spawns a DodgeLocationIndicator at the original
// feet. AABB.expandTowards(1,0,1) changes only the positive limits.
// Its one successful hit is independent of the moving player's immunity.
struct Indicator {
 collision::Vec feet{};
 collision::Box box{};
 bool available{};
 void begin(collision::Vec start,collision::Box body){
  feet=start;
  constexpr collision::Vec shift{.5,0,.5};
  box={body.center+shift,body.half+shift};
  available=true;
 }
 bool live(unsigned age)const{return available&&age<=5;}
 bool consume(unsigned age){
  if(!live(age))return false;
  available=false;
  return true;
 }
};
inline constexpr double link=.10;
constexpr double sampleTime(unsigned tick,double duration){
 return std::clamp(tick*.05-link,0.,duration-link);
}
constexpr bool evades(unsigned tick,double duration){
 // ServerAnimator publishes the destination's attack result immediately
 // through LinkAnimation. Exclude the endpoint even for float clip times.
 return tick*.05+1.e-6<duration;
}
// DodgeAnimation's tick event runs on both sides after the link.
struct Dimensions { float width{},height{}; };
constexpr Dimensions bounds(unsigned tick,double duration,bool quick,bool lateral){
 if(tick*.05<link||!evades(tick,duration))return {};
 if(quick)return {.6f,1.65f};
 return lateral?Dimensions{.8f,.6f}:Dimensions{.6f,.8f};
}
// Keep the current feet and horizontal centre after native collision.
template<class Box> void resize(Box& box,Dimensions size){
 auto x=(box.min.x+box.max.x)*.5f,z=(box.min.z+box.max.z)*.5f;
 auto half=size.width*.5f;
 box.min.x=x-half;box.max.x=x+half;
 box.min.z=z-half;box.max.z=z+half;
 box.max.y=box.min.y+size.height;
}
// Forge DodgeAnimation.DODGEABLE_SOURCE_VALIDATOR requires a causing
// entity and rejects explosion, magic and bypass damage. A named cause
// alone (for example a command with no attacker) is insufficient.
template<class Cause>
constexpr bool accepts(Cause cause,bool hasAttacker){
 if(!hasAttacker)return false;
 switch(cause){
 case Cause::EntityAttack:case Cause::Projectile:case Cause::RamAttack:
 case Cause::Charging:case Cause::MaceSmash:case Cause::Thorns:
  return true;
 default:return false;
 }
}
// Seek the first entry into another target during the skipped tick.
// Contacts already containing the origin are not new entries.
inline double entry(collision::Vec start,collision::Vec velocity,collision::Box box){
 double enter=0.,leave=1.;
 auto slab=[&](double p,double d,double half){
  if(std::abs(d)<1.e-10)return std::abs(p)<=half;
  auto a=(-half-p)/d,b=(half-p)/d;
  enter=std::max(enter,std::min(a,b));
  leave=std::min(leave,std::max(a,b));
  return leave>=enter;
 };
 auto p=start-box.center;
 if(slab(p.x,velocity.x,box.half.x)&&slab(p.y,velocity.y,box.half.y)&&
    slab(p.z,velocity.z,box.half.z)&&enter>0.)return enter;
 return 1.;
}
// Forge DodgeSkill chooses the backward clip only for negative vertical
// input. A positive horizontal component means left, as in Java's Input.
// Blend the model over the roll link while keeping travel and camera yaw independent.
inline float facing(float start,float end,unsigned age){
 auto delta=std::remainder(end-start,360.f);
 return start+delta*std::min(1.f,float(age)*.05f/float(link));
}
struct Direction {
 bool backward{};
 int offset{};
 int side{};
 // A lateral Step or wake-up already turns the Coord track sideways.
 // Only forward/backward clips need the travel offset on the model.
 constexpr int modelOffset(bool lateralClip)const{
  return lateralClip?0:offset;
 }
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
// Keyboard taps can begin and end between two engine input samples.
// Native movement takes priority on each axis, including controller input.
constexpr unsigned tap(std::string_view action){
 return action=="key.forward"?1u:action=="key.back"?2u:action=="key.left"?4u:action=="key.right"?8u:0u;
}
constexpr Direction sampledDirection(int forward,int left,unsigned taps){
 if(!forward)forward=int(bool(taps&1))-int(bool(taps&2));
 if(!left)left=int(bool(taps&4))-int(bool(taps&8));
 return direction(forward,left);
}
// A completed roll may still have a matching actor identity. Each
// simulation side must yield to the next attack after its last tick.
constexpr bool moving(unsigned ticks,double duration){
 return evades(ticks,duration);
}
// Step replaces CAN_BASIC_ATTACK and CAN_SKILL_EXECUTION with a
// [0, .2) body interval. At tick 2 the link ends and putOnPlayer
// advances the new clip once. Tick 5 publishes .2 for the first time.
constexpr bool locksActions(unsigned tick,double duration,bool quick){
 return moving(tick,duration)&&(!quick||tick<5);
}
// KnockdownWakeupSkill reads the body animation clock after the
// 80 ms link. The first permitted 20 Hz sample is tick 16.
constexpr bool canWake(unsigned remaining){
 return remaining>0&&remaining<=33;
}
constexpr Direction wakeDirection(Direction input){
 return direction(0,input.side<0||input.offset*(input.backward?-1:1)>0?-1:1);
}
constexpr std::string_view wakePath(Direction dir){
 return dir.side<0?"biped/skill/knockdown_wakeup_right":"biped/skill/knockdown_wakeup_left";
}
constexpr double cost(double weight,double penalty=100.,bool quick=false){
 return (quick?3.:4.)*(1.+(weight/40.-1.)*std::clamp(penalty,0.,100.)/100.);
}
// TechnicianSkill.onDodge reads the equipped DODGE slot at contact.
constexpr double refund(skills::Id equipped,double weight,double penalty=100.){
 if(equipped!=skills::Id::roll&&equipped!=skills::Id::step)return 0.;
 return cost(weight,penalty,equipped==skills::Id::step);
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
// A wake-up can start flush against a wall. Widening into the wall
// would leave the native solver with an already intersecting box.
template<class Box,class Blocked>
Dimensions fit(Dimensions from,Dimensions requested,Box box,Blocked blocked){
 if(requested.width>from.width){
  resize(box,requested);
  box.min.y+=.001f;
  box.max.y-=.001f;
  if(blocked(box))requested.width=from.width;
 }
 return requested;
}
// On a double integration the client has already travelled the preceding
// sample plus one ground-drag remainder. Only reconcile this specific
// signature on the final moving frame. Leave collisions and pushes alone.
inline double settle(double previous,double before,double after,double actual,double lateral){
 constexpr double drag=.91*.6;
 auto excess=actual-after;
 if(!std::isfinite(excess)||std::abs(excess)>.02||std::abs(lateral)>.0001||
    excess*(after-before)<=0.||previous*(after-before)<=0.)return 0.;
 return std::abs(actual-before-previous*drag)<.0001?-excess:0.;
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
