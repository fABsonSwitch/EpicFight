#pragma once
#include "preview.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <type_traits>
namespace epic::movement {
// One tick of strafe can already be integrated when a strike starts.
// Ease only small opening offsets into the strike line. Do not chase
// knockback, steer around obstacles or pull back during recovery.
inline double openingStrafe(double lateral,unsigned tick,bool grounded,bool last){
 if(!grounded||last||tick==0||tick>6||!std::isfinite(lateral)||
    std::abs(lateral)>.20||std::abs(lateral)<.003)return 0.;
 return std::clamp(-lateral,-.035,.035);
}
// A held key may produce only one down edge. Suppress movement during
// native travel, then restore just the directional fields on live components.
// Other changes (jump, sneak, sprint) belong to the engine.
template<class GetInput,class GetPhysical,class Simulate>
void maskedTravel(GetInput getInput,GetPhysical getPhysical,Simulate simulate){
 auto input=getInput();
 if(!input){simulate();return;}
 using Input=std::remove_reference_t<decltype(*input)>;
 using State=std::remove_reference_t<decltype(*input->mInputState)>;
 using Vector=std::remove_reference_t<decltype(*input->mMove)>;
 constexpr auto lockBit=unsigned(Input::Flag::MoveInputStateLocked);
 bool locked=input->mFlagValues->test(lockBit);
 auto move=*input->mMove;
 auto processed=*input->mInputState,raw=*input->mRawInputState;
 auto directions=[](State& dest,State const* source){
  *dest.mAnalogMoveVector=source?*source->mAnalogMoveVector:Vector{0.f,0.f};
  for(unsigned i=unsigned(State::Flag::UpLeft);i<=unsigned(State::Flag::Right);++i)
   dest.mFlagValues->set(i,source&&source->mFlagValues->test(i));
 };
 auto physical=getPhysical();
 std::optional<std::remove_reference_t<decltype(*physical)>> savedRaw;
 if(physical)savedRaw.emplace(*physical);
 auto restore=[&]{
  if(savedRaw&&getPhysical()==physical){
   *physical->mRawMove=*savedRaw->mRawMove;
   directions(*physical->mRawInput,&*savedRaw->mRawInput);
  }
  if(getInput()==input){
   *input->mMove=move;
   input->mFlagValues->set(lockBit,locked);
   directions(*input->mInputState,&processed);
   directions(*input->mRawInputState,&raw);
  }
 };
 struct Guard{decltype(restore)& finish;~Guard(){finish();}} guard{restore};
 input->mFlagValues->set(lockBit,true);
 *input->mMove=Vector{0.f,0.f};
 directions(*input->mInputState,nullptr);
 directions(*input->mRawInputState,nullptr);
 if(physical){
  *physical->mRawMove=Vector{0.f,0.f};
  directions(*physical->mRawInput,nullptr);
 }
 simulate();
}
// Tsunami raises AIRBORNE on its server timeline. A grounded cast
// must never turn the player's next ordinary jump into a hard landing.
struct TidalLanding {
 bool armed{}, departed{};
 void advance(double from,double to,bool grounded){
  if(from<.35-1e-8&&to>=.35-1e-8){armed=true;departed=!grounded;}
 }
 bool tick(bool eligible,bool grounded,bool casting){
  if(!eligible){*this={};return false;}
  if(!armed)return false;
  if(!grounded){departed=true;return false;}
  bool landed=departed;
  if(landed||!casting)*this={};
  return landed;
 }
 static constexpr unsigned recoveryTicks=17; // 0.8333 seconds at 20 Hz
};
// Full-body reactions occupy the same track as the pose they interrupt.
// Their visual length is independent of short-hit stamina stagger.
struct BodyRecovery {
 unsigned remaining{};
 bool seated{}, recoil{}, longHit{}, down{};
 constexpr std::string_view next(bool enabled,bool riding,bool landed,unsigned hitTicks,bool heavy=false,bool knocked=false){
  if(!enabled||riding!=seated)*this={};
  if(!enabled)return {};
  if(landed||hitTicks){
   seated=riding;
   recoil=!riding&&!landed;
   down=recoil&&knocked;
   longHit=recoil&&heavy;
   remaining=riding?12u:recoil?hitTicks:TidalLanding::recoveryTicks;
  }
  if(!remaining)return {};
  --remaining;
  if(down)return "biped/combat/player_knockdown";
  if(longHit)return "biped/combat/player_hit_long";
  if(recoil)return "biped/combat/player_hit";
  return seated?"biped/combat/hit_on_mount":"biped/living/landing";
 }
};
// Bedrock facing_direction points away from the supporting block.
// The climbing torso looks into the support. Leave non-wall poses alone.
constexpr std::optional<float> ladderYaw(int facing){
 switch(facing){
 case 2:return 0.f;
 case 3:return 180.f;
 case 4:return -90.f;
 case 5:return 90.f;
 default:return std::nullopt;
 }
}
// Both Java references use the change in Y since the last player tick.
// The entry link plays forward even if the player is holding the ladder.
struct Climb {
 double y{};
 bool initialized{};
 float tick(double height,bool linking){
  if(!std::isfinite(height)){*this={};return 0.f;}
  double dy=initialized?height-y:0.;
  y=height;initialized=true;
  if(linking)return 1.f;
  if(std::abs(dy)<.04)return 0.f;
  return dy<0.?-1.f:1.f;
 }
};
// LivingEntity.updateWalkAnimation and WalkAnimationState.update use the
// horizontal distance per game tick. MovementAnimation advances at unit
// speed during a link, while the underlying walk state keeps updating.
struct Stride {
 double x{},z{};
 float speed{};
 bool initialized{};
 float tick(double px,double pz,bool linking){
  if(!std::isfinite(px)||!std::isfinite(pz)){*this={};return 1.f;}
  double dx=px-x,dz=pz-z;
  x=px;z=pz;
  if(!initialized||dx*dx+dz*dz>4.){
   initialized=true;speed=0.f;return 1.f;
  }
  float target=std::min(1.f,4.f*float(std::hypot(dx,dz)));
  speed+=(target-speed)*.4f;
  return linking?1.f:speed*1.16f;
 }
};
// ActionAnimation rounds the link to a whole number of updates.
inline float attackTransition(double link,double rate){
 if(!std::isfinite(rate)||rate<=0.||!std::isfinite(link)||link<=0.)return 0.f;
 return float(std::ceil(link*20./rate-1.e-7)/20.);
}
// StaticAnimation and MovementAnimation default to .15 s in Forge 20.15.2.
// Use the explicit constructor values where a particular clip overrides it.
constexpr float transitionSeconds(std::string_view path){
 if(path=="biped/combat/player_hit")return .05f;
 if(path=="biped/combat/player_knockdown"||path=="biped/combat/player_hit_long"||path=="biped/combat/hit_on_mount")return .08f;
 if(path=="biped/living/landing")return .03f;
 if(path.starts_with("biped/skill/phantom_ascent_")||path.ends_with("demolition_leap"))return .05f;
 if(path.starts_with("biped/combat/bow_shot_"))return .05f;
 if(path.starts_with("biped/combat/javelin_throw_"))return .08f;
 if(path.ends_with("/jump")||path.ends_with(".jump"))return .083f;
 if(path.ends_with("/climb"))return .16f;
 if(path.ends_with("/eat_mainhand")||path.ends_with("/drink_mainhand"))return .35f;
 if(path.find("shield_")!=path.npos)return .25f;
 if(path.find("guard_break")!=path.npos||path.ends_with("_hit")||path.find("_hit_active")!=path.npos)return .05f;
 if(path.find("guard_greatsword")!=path.npos||path.find("guard_longsword")!=path.npos||
    path.find("guard_uchigatana")!=path.npos)return .25f;
 if(path.starts_with("biped/skill/knockdown_wakeup_"))return .1f;
 if(path.find("step_")!=path.npos||path.find("roll_")!=path.npos||path.ends_with("liechtenauer_ready")||
    path.find("dig.")!=path.npos||path.ends_with("dig_mainhand"))return .1f;
 return .15f;
}
// These finite body poses have explicit host transitions. A render frame
// can cross the last source key before the next 20 Hz update arrives.
constexpr bool hostEndpoint(std::string_view path){
 if(path=="biped/combat/player_knockdown"||path=="biped/combat/player_hit_long"||path=="biped/combat/player_hit"||path=="biped/combat/hit_on_mount"||path=="biped/living/landing")return true;
 return path.starts_with("biped/skill/knockdown_wakeup_")||path.starts_with("biped/skill/roll_")||path.starts_with("biped/skill/step_")||
        path.starts_with("biped/combat/bow_shot_")||path.starts_with("biped/combat/crossbow_shot_")||
        path.starts_with("biped/combat/javelin_throw_")||path=="biped/combat/crossbow_reload";
}
// Bedrock stores the fade length on the state being left. All dynamic
// combat states use the same curve, sampled at the incoming clip's rate.
// This remaps only the blend weight. Clip time and server time are untouched.
inline constexpr float curveDuration=.40f;
inline float curveTime(float elapsed,float link){
 if(!std::isfinite(elapsed)||elapsed<0||!std::isfinite(link)||link<=0.f)return elapsed;
 return std::min(1.f,elapsed/link)*curveDuration;
}
constexpr float elapsedAfterSample(float elapsed,float sample,float after){
 // A completed curve resets the state timer to zero.
 return after>=sample?elapsed+(after-sample):after;
}
// The animated hand rig must be active before the first jab. Switching
// cameras on contact also snaps the arm back during the recovery link.
constexpr bool fistView(bool jointed,bool movingPose,std::string_view offhand,bool playing){
 if(offhand=="epicfight:glove"||playing)return true;
 return jointed&&movingPose&&(offhand.empty()||offhand=="minecraft:air");
}
enum class Clip:unsigned {idle=0,walk=1,run=2,release=3};
struct PoseStart {
 preview::Identity owner{};
 bool refresh(preview::Identity id,bool ready){
  if(!ready||!id.actor||owner==id)return false;
  owner=id;
  return true;
 }
};
class Locomotion {
 preview::Identity owner{};
 double lastX{},lastZ{};
 unsigned remaining{},still{},dodgeTail{};
 bool recoilMotion{};
 Clip current{};
public:
 bool moving()const{return current==Clip::walk||current==Clip::run;}
 Clip tick(preview::Identity id,double x,double z,bool eligible,bool sprint,bool attack,bool locked=false,
           bool followThrough=false,bool walkRequested=false,bool crouching=false,bool dodging=false,bool hitReaction=false){
  if(owner!=id){*this={};owner=id;lastX=x;lastZ=z;}
  auto dx=x-lastX,dz=z-lastZ;
  lastX=x;lastZ=z;
  if(attack){remaining=12;current=Clip::idle;return Clip::idle;}
  if(remaining)--remaining;
  auto distance=dx*dx+dz*dz;
  auto threshold=crouching?.000004:.0004;
  // A hit moves the feet while the reaction owns the pose. Do not carry
  // that motion into the walking hysteresis when the reaction releases.
  if(hitReaction)recoilMotion=true;
  else if(!eligible||walkRequested||distance<=threshold)recoilMotion=false;
  if(recoilMotion)locked=true;
  // The last predicted dodge displacement and host correction can arrive
  // after the action ends. Held movement resumes on the first free tick.
  if(dodging)dodgeTail=3;
  else if(dodgeTail){
   if(walkRequested)dodgeTail=0;
   else {--dodgeTail;locked=true;}
  }
  if(!eligible||locked||(followThrough&&!walkRequested)||remaining||!std::isfinite(distance)||distance>4)still=3;
  else if(distance>threshold)still=0;
  else if(still<3)++still;
  auto next=still>=3?Clip::idle:(sprint?Clip::run:Clip::walk);
  if(current==Clip::idle&&distance<=threshold)next=Clip::idle;
  if(next==current)return Clip::idle;
  current=next;
  return next==Clip::idle?Clip::release:next;
 }
};
}
