#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace epic::targeting {
using Id = std::uint64_t;
struct Aim {
 double pitch{}, yaw{};
};

inline double delta(double degrees) { return std::remainder(degrees, 360.); }

inline Aim angles(double x, double y, double z) {
 constexpr auto deg = 180./std::numbers::pi;
 return {-std::atan2(y, std::hypot(x,z))*deg, std::atan2(-x,z)*deg};
}

inline Aim turn(Aim current, Aim goal) {
 auto step = [](double diff) {
  return std::abs(diff)<.15 ? diff : std::clamp(diff*.55,-30.,30.);
 };
 return {std::clamp(current.pitch+step(goal.pitch-current.pitch),-89.9,89.9),
         current.yaw+step(delta(goal.yaw-current.yaw))};
}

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

struct Snap {
 double sum{};
 unsigned delay{};
 int update(double yawChange) {
  if(delay)--delay;
  else sum+=yawChange;
  if(std::abs(sum)>20.){
   auto direction=sum>0?1:-1;
   sum=0;delay=4;return direction;
  }
  sum*=.98;
  return 0;
 }
};

struct Edge {
 bool previous{true};
 bool press(bool down) {
  bool started=down&&!previous;
  previous=down;
  return started;
 }
};
}
