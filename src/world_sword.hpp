#pragma once
#include "host_sword.hpp"
#include <numbers>
namespace epic::worldsword {
// Reference 20.15.2 MultiCollider + MathUtils.getModelMatrixIntegral:
// T(-x,y,-z)*Ry(-yaw), then convert collider-space X/Z back to world.
// All distances in blocks. The supplied origin must be the actor's feet,
// not the camera/eye position. This does not prove Bedrock yaw/socket parity.
struct ActorPose{collision::Vec feet;double yawDegrees{};};
inline std::optional<pose::Matrix> modelToWorld(ActorPose p){
 if(!collision::finite(p.feet)||!std::isfinite(p.yawDegrees))return {};
 double rad=-std::remainder(p.yawDegrees,360.)*std::numbers::pi/180.;
 double c=std::cos(rad),s=std::sin(rad);
 return pose::Matrix{{-c,0,-s,p.feet.x,0,1,0,p.feet.y,s,0,-c,p.feet.z,0,0,0,1}};
}
inline std::optional<ActorPose> interpolate(ActorPose a,ActorPose b,double t,bool drawDash=false){
 if(!collision::finite(a.feet)||!collision::finite(b.feet)||!std::isfinite(a.yawDegrees)||!std::isfinite(b.yawDegrees)||!std::isfinite(t)||t<0||t>1)return {};
 // Reject teleport-like discontinuities rather than sweep through walls.
 auto delta=b.feet-a.feet;if(collision::dot(delta,delta)>(drawDash?37.:16.))return {};
 auto yaw=std::remainder(a.yawDegrees,360.);
 return ActorPose{a.feet+delta*t,yaw+std::remainder(std::remainder(b.yawDegrees,360.)-yaw,360.)*t};
}
inline std::optional<collision::Box> bounds(collision::Vec lo,collision::Vec hi){
 if(!collision::finite(lo)||!collision::finite(hi)||hi.x<lo.x||hi.y<lo.y||hi.z<lo.z)return {};
 auto half=(hi-lo)*.5;auto center=lo+half;
 if(!collision::finite(center)||!collision::validHalf(half))return {};
 return collision::Box{center,half};
}
inline bool overlap(collision::Box a,collision::Box b){
 if(!collision::finite(a.center)||!collision::finite(b.center)||!collision::validHalf(a.half)||!collision::validHalf(b.half))return false;
 auto delta=a.center-b.center;
 return std::abs(delta.x)<=a.half.x+b.half.x&&std::abs(delta.y)<=a.half.y+b.half.y&&std::abs(delta.z)<=a.half.z+b.half.z;
}
template<class Query,class Hit> bool querySweep(std::span<const collision::OBB> samples,std::uint64_t attacker,collision::StrikeLedger& ledger,unsigned limit,Query&& query,Hit&& hit){
 if(!attacker||!limit||limit>collision::StrikeLedger::capacity||samples.size()>128)return false;
 if(samples.empty()||ledger.hits>=limit)return true;
 auto broad=host::SwordCombat::bounds(samples);if(!broad)return false;
 std::array<collision::Target,256> targets{};
 auto count=query(*broad,std::span<collision::Target>{targets});
 if(!count||*count>targets.size())return false;
 auto end=std::remove_if(targets.begin(),targets.begin()+*count,[&](auto const& t){return !t.id||t.id==attacker||!overlap(*broad,t.bounds);});
 collision::strike(samples,{targets.data(),static_cast<std::size_t>(end-targets.begin())},limit,ledger,hit);
 return true;
}
}
