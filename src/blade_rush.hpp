#pragma once
#include "rig.hpp"
#include <numbers>
#include <string_view>
#include <vector>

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
inline constexpr Window approach{3,.36,0};
// Instability starts at amplifier zero. Each hit renews the full five
// seconds on that victim, independently of the attacker's combo counter.
class Instability {
 struct Mark {std::uint64_t id{};unsigned ticks{},hits{};};
 std::vector<Mark> marks;
public:
 void advance(){
  for(auto& m:marks)--m.ticks;
  std::erase_if(marks,[](Mark const& m){return !m.ticks;});
 }
 unsigned hit(std::uint64_t id,std::string_view type){
  if(!id||!biped(type))return 0;
  for(auto& m:marks)if(m.id==id){
   m.ticks=100;return m.hits=std::min(m.hits+1,3u);
  }
  marks.push_back({id,100,1});return 1;
 }
 unsigned stacks(std::uint64_t id)const{
  for(auto& m:marks)if(m.id==id)return m.hits;
  return 0;
 }
 bool ready(std::uint64_t id)const{return stacks(id)>=3;}
};
// MoveCoordFunctions.ATTACHED rotates the authored coordinates by
// the victim's yaw. The two participants face one another.
inline std::optional<Vec> attached(std::span<const pose::Key> keys,Vec target,double yaw,double seconds){
 if(!collision::finite(target)||!std::isfinite(yaw)||keys.empty())return {};
 auto key=source::sample(keys,float(seconds));if(!key)return {};
 auto p=key->translation;
 auto a=-yaw*std::numbers::pi/180.,c=std::cos(a),s=std::sin(a);
 return target+Vec{c*p.x+s*p.z,p.y,-s*p.x+c*p.z};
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
