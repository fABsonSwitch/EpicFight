#pragma once
#include "rig.hpp"
#include "weapons.hpp"
#include "sword_reference.hpp"
#include <array>
#include <optional>
namespace epic::sweep {
struct Samples{
 std::array<collision::OBB,128> boxes{};
 unsigned count{};
 std::span<const collision::OBB> view()const{return {boxes.data(),count};}
};
// Transform the original OBB through an orthogonal affine socket. Preserve
// column scales and local collider offset. Reject sheared or singular inputs
// rather than approximating them as a larger hitbox.
inline std::optional<collision::OBB> box(pose::Matrix const& m,bool sourceRepair=false,weapons::Family family=weapons::Family::SWORD){
 if(!source::affine(m))return {};
 collision::OBB out{};
 auto half=collision::swordHalf,offset=collision::swordOffset;
 using F=weapons::Family;
 switch(family){
 case F::GREATSWORD:half={.5,.8,1};offset.z=-1;break;
 case F::SPEAR:half={.6,.6,1};offset.z=-1;break;
 case F::DAGGER:half.z=.6;offset.z=-.1;break;
 case F::FIST:half.z=.4;offset.z=0;break;
 case F::LONGSWORD:half.z=.8;offset.z=-.75;break;
 case F::TACHI:half.z=.95;offset.z=-.95;break;
 case F::UCHIGATANA:offset.z=-.7;break;
 case F::AXE:case F::HOE:case F::PICKAXE:case F::SHOVEL:half.z=.55;offset.z=-.25;break;
 default:break;
 }
 out.center=pose::transformPoint(m,offset);
 std::array<double,3> scale{};
 for(unsigned i=0;i<3;++i){
  collision::Vec c{m.m[i],m.m[4+i],m.m[8+i]};
  scale[i]=std::sqrt(collision::dot(c,c));
  if(!std::isfinite(scale[i])||scale[i]<1e-8)return {};
  out.axis[i]=c*(1/scale[i]);
 }
 out.half={half.x*scale[0],half.y*scale[1],half.z*scale[2]};
 if(sourceRepair){
  auto fixed=collision::repairSourceAxes(out.axis);if(!fixed)return {};
  out.axis=*fixed;
 }
 if(!collision::valid(out))return {};
 return out;
}
inline std::optional<std::size_t> toolIndex(rig::Rig const& r){
 auto it=std::find_if(r.joints.begin(),r.joints.end(),[](auto const& j){return j.name=="Tool_R";});
 if(it==r.joints.end())return {};
 return static_cast<std::size_t>(it-r.joints.begin());
}
// Call only with the host's actual clip-time interval and verified world
// transform provider. The preview uses identity, yielding MODEL-space samples.
// Contact timing uses the recorded source phase limits; Java's speed scaling,
// transition link behavior and attack-state logic still need integration.
// Empty contact interval is a successful empty sample, not a hit.
// No partial result is visible when any pose/transform is rejected.
template<class ModelToWorld>
bool collect(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,
             reference::SwordPhase phase,double from,double to,double speed,int extra,
             ModelToWorld&& worldAt,rig::Sample& scratch,Samples& out,weapons::Family family=weapons::Family::SWORD){
 out.count=0;
 if(tool>=r.joints.size()||r.joints[tool].name!="Tool_R"||
    !std::isfinite(from)||!std::isfinite(to)||from>to||from<0||
    !std::isfinite(phase.preDelay)||!std::isfinite(phase.contact)||phase.preDelay<0||phase.contact<phase.preDelay)return false;
 auto count=collision::sampleCount(speed,extra);if(!count)return false;
 auto a=std::max(from,phase.preDelay),b=std::min(to,phase.contact);
 if(a>b||to==from)return true;
 for(unsigned i=0;i<count;++i){
  auto t=a+(b-a)*static_cast<double>(i)/(count-1);
  auto time=static_cast<float>(t);
  if(!rig::evaluate(r,clip,time,scratch))return false;
  auto world=worldAt(time);if(!world||!source::affine(*world))return false;
  auto obb=box(pose::multiply(*world,scratch.model[tool]),true,family);if(!obb)return false;
  out.boxes[i]=*obb;
 }
 out.count=count;return true;
}
}
