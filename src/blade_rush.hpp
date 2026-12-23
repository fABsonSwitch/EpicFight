#pragma once
#include "rig.hpp"
#include <numbers>
#include <string_view>

namespace epic::rush {
using collision::Vec;
struct Window {unsigned destination;double tracking,chain;};
inline constexpr std::array<Window,3> cuts{{{4,.25,.65},{2,.30,.65},{4,.25,.60}}};
inline bool inRange(Vec from,Vec to){
 auto delta=to-from;
 return collision::finite(delta)&&collision::dot(delta,delta)<100.;
}
inline bool biped(std::string_view type){
 if(type.starts_with("minecraft:"))type.remove_prefix(10);
 return type=="zombie"||type=="husk"||type=="drowned"||
        type=="skeleton"||type=="stray"||type=="creeper";
}
// TransformSheet.transformToWorldCoordOriginAsDest. The early keys
// anchor at the attacker, the late keys at the target. Past the designated
// frame only the authored exit delta is added, without stretching it.
inline std::optional<Vec> location(std::span<const pose::Key> keys,Window window,
                                   Vec start,Vec target,double seconds){
 auto dest=window.destination;
 if(dest<2||keys.size()<=dest||!collision::finite(start)||!collision::finite(target))return {};
 auto interval=source::interval(keys,float(seconds));
 if(!interval||keys[dest].time<=0.)return {};
 auto first=keys.front().value.translation;
 auto delta=target-start;
 double length=std::hypot(delta.x,delta.z),basis=std::hypot(first.x,first.z);
 if(basis<1e-5||!std::isfinite(length))return {};
 double ratio=length/basis;
 auto s=length>1e-6?-delta.x/length:0.,c=length>1e-6?delta.z/length:1.;
 auto world=[&](Vec v,double scale){
  return Vec{-c*v.x+s*v.z*scale,v.y,-s*v.x-c*v.z*scale};
 };
 auto before=[&](size_t i){
  auto raw=keys[i].value.translation;
  auto a=start+world(raw-first,ratio);
  if(i<=1)return a;
  auto b=target+world(raw,std::lerp(ratio,1.,double(i)/dest));
  return a+(b-a)*(keys[i].time/keys[dest].time);
 };
 auto at=[&](size_t i){
  if(i<=dest)return before(i);
  return before(dest)+world(keys[i].value.translation-keys[dest].value.translation,1.);
 };
 auto a=at(interval->left),b=at(interval->right);
 auto p=a+(b-a)*interval->alpha;
 return collision::finite(p)?std::optional<Vec>(p):std::nullopt;
}
struct Route {
 std::uint64_t target{};
 Vec dest{};
 Window window{};
 // Do not bank a missed step against a wall. Let normal collision and
 // ground resolution handle the impulse on each simulation side.
 std::optional<Vec> step(std::span<const pose::Key> keys,Vec start,Vec feet,double from,double to)const{
  auto a=location(keys,window,start,dest,from),b=location(keys,window,start,dest,to);
  if(!a||!b||!collision::finite(feet))return {};
  auto change=*b-*a;
  auto v=*b-feet;
  auto length=std::hypot(v.x,v.z);
  auto max=std::min(3.65,std::hypot(change.x,change.z)+.14);
  if(length>max){v.x*=max/length;v.z*=max/length;}
  v.y=std::clamp(v.y,-std::abs(change.y)-.12,std::abs(change.y)+.12);
  return v;
 }
};
}
