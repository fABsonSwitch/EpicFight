#pragma once
#include "preview.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace epic::movement {
// Java ActionAnimation rounds its link to whole updates at the current
// attack speed. Keep a shorter user setting, including instant switches.
inline float attackTransition(std::int64_t milliseconds,double link,double rate){
 if(!std::isfinite(rate)||rate<=0.||!std::isfinite(link)||link<=0.)return 0.f;
 auto ticks=std::ceil(link*20./rate-1.e-7);
 return float(std::min(std::clamp<std::int64_t>(milliseconds,0,300)/1000.,ticks/20.));
}
constexpr float transitionSeconds(std::int64_t milliseconds){
 return std::clamp<std::int64_t>(milliseconds,0,300)/1000.f;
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
 unsigned remaining{},still{};
 Clip current{};
public:
 bool moving()const{return current==Clip::walk||current==Clip::run;}
 Clip tick(preview::Identity id,double x,double z,bool eligible,bool sprint,bool attack,bool locked=false){
  if(owner!=id){*this={};owner=id;lastX=x;lastZ=z;}
  auto dx=x-lastX,dz=z-lastZ;
  lastX=x;lastZ=z;
  if(attack){remaining=12;current=Clip::idle;return Clip::idle;}
  if(remaining)--remaining;
  auto distance=dx*dx+dz*dz;
  if(!eligible||locked||remaining||!std::isfinite(distance)||distance>4)still=3;
  else if(distance>.0004)still=0;
  else if(still<3)++still;
  auto next=still>=3?Clip::idle:(sprint?Clip::run:Clip::walk);
  if(current==Clip::idle&&distance<=.0004)next=Clip::idle;
  if(next==current)return Clip::idle;
  current=next;
  return next==Clip::idle?Clip::release:next;
 }
};
}
