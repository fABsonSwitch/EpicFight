#pragma once
#include "collision.hpp"
#include <algorithm>
#include <atomic>
#include <array>
#include <istream>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace epic::targeting {
using Id = std::uint64_t;
// Config versions 3–8 placed the retired fade value immediately
// before the targeting options. Consume it only for those versions.
inline bool readEveryday(std::istream& in,int version,bool& everyday){
 if(version<3)return true;
 int retired;
 return (in>>everyday)&&(version>=9||(in>>retired));
}
struct Aim {
 double pitch{}, yaw{};
};

inline double delta(double degrees) { return std::remainder(degrees, 360.); }

inline Aim angles(double x, double y, double z) {
 constexpr auto deg = 180./std::numbers::pi;
 return {-std::atan2(y, std::hypot(x,z))*deg, std::atan2(-x,z)*deg};
}

// EpicFightCameraAPI.postClientTick, default camera mode ON_AIMING.
// The rear camera sees the target above the player's head. In first
// person the crosshair follows the eyes directly.
inline Aim frame(Aim eyes,bool rear,bool aiming) {
 if(rear){
  eyes.pitch=std::clamp(eyes.pitch,-30.,30.);
  if(!aiming)eyes.pitch=30.+1.5*eyes.pitch;
 }
 return eyes;
}

inline Aim turn(Aim current, Aim goal) {
 auto step = [](double diff) {
  return std::clamp(delta(diff)*.4,-30.,30.);
 };
 return {std::clamp(current.pitch+step(goal.pitch-current.pitch),-89.9,89.9),
         current.yaw+step(goal.yaw-current.yaw)};
}

// LocalPlayer::localPlayerTurn applies vertical input with the opposite
// sign to ActorRotationComponent pitch on the following frame.
inline Aim turnInput(Aim current, Aim goal) {
 auto next=turn(current,goal);
 return {current.pitch-next.pitch,delta(next.yaw-current.yaw)};
}

// Nearest hit on the camera ray. The caller clips its length at the
// first block outline. Combat contact always uses the separate sweep.
struct FocusRay {
 collision::Vec start,direction;
 double limit;
 Id id{};
 void offer(Id candidate,collision::Box box){
  if(!candidate||!collision::finite(start)||!collision::finite(direction)||
     !collision::finite(box.center)||!collision::finite(box.half)||
     !std::isfinite(limit)||limit<=0||collision::dot(direction,direction)<1e-10)return;
  double entryDistance=0.,exitDistance=limit;
  auto axis=[&](double offset,double half,double velocity){
   if(half<0)return false;
   if(std::abs(velocity)<1e-9)return std::abs(offset)<=half;
   double a=(offset-half)/velocity,b=(offset+half)/velocity;
   entryDistance=std::max(entryDistance,std::min(a,b));
   exitDistance=std::min(exitDistance,std::max(a,b));
   return entryDistance<=exitDistance;
  };
  auto delta=box.center-start;
  if(axis(delta.x,box.half.x,direction.x)&&axis(delta.y,box.half.y,direction.y)&&
     axis(delta.z,box.half.z,direction.z)&&entryDistance<limit){
   limit=entryDistance;id=candidate;
  }
 }
};

inline double focusThreshold(double distanceSquared) {
 return .8 + .16*std::clamp((distanceSquared-9.)/55.,0.,1.);
}

// EpicFightCameraAPI compares horizontal distance from screen center.
// The caller filters dead, invisible, occluded and non-attackable entities.
struct Pick {
 int side{};
 Id exclude{}, id{};
 double best{2.};
 void offer(Id candidate, double x, double y, double distanceSquared, double range) {
  if(!candidate || candidate==exclude || !(distanceSquared>=0 && distanceSquared<range*range)
     || !(std::abs(x)<=1.) || !(std::abs(y)<=1.) || (side && side*x<=0))return;
  if(std::abs(x)<best){id=candidate;best=std::abs(x);}
 }
};

// Use relative mouse counts only. Changes in player yaw include our own
// camera correction and can make two valid targets switch indefinitely.
struct Snap {
 double sum{};
 unsigned delay{};
 int update(int mouseX) {
  if(delay)--delay;
  else sum+=mouseX*.15;
  if(std::abs(sum)>20.){
   auto direction=sum>0?1:-1;
   sum=0;delay=4;return direction;
  }
  sum*=.98;
  return 0;
 }
};

// Versions 4 and 5 end after the first six bindings. Version 5 appends
// the health display mode, so never interpret that field as a key.
template<std::size_t N, class Valid>
bool readKeys(std::istream& in,int version,std::array<int,N>& keys,Valid known){
 static_assert(N>=6);
 auto used=version<6?std::size_t{6}:version==6?std::min(N,std::size_t{8}):version==7?std::min(N,std::size_t{9}):N;
 auto result=keys;
 for(std::size_t i=0;i<used;++i){
  int code;
  if(!(in>>code)||code<0||(code&&(!known(code)||std::find(result.begin(),result.begin()+i,code)!=result.begin()+i)))return false;
  result[i]=code;
 }
 for(std::size_t i=used;i<N;++i)
  if(std::find(result.begin(),result.begin()+i,result[i])!=result.begin()+i)result[i]=0;
 keys=result;
 return true;
}

// A press can begin and end between two simulation ticks. Consume the
// pending press only on the game thread, without repeating a held input.
class Button {
 static constexpr unsigned held=1, pending=2;
 std::atomic<unsigned> bits{};
public:
 void update(bool down) {
  if(!down){bits.fetch_and(~held);return;}
  unsigned old=bits.load();
  while(!(old&held)&&!bits.compare_exchange_weak(old,held|pending)){}
 }
 bool press(){return (bits.fetch_and(~pending)&pending)!=0;}
 bool down()const{return (bits.load()&held)!=0;}
 void clear(){bits=0;}
};

// MouseAction has a wheel slot at 4. Windows reserves 3 for VK_CANCEL.
constexpr int mouseKey(int button) {
 switch(button){
  case 1:case 2:case 5:case 6:return button;
  case 3:return 4;
  default:return 0;
 }
}
}
