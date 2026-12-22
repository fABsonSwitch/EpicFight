#pragma once
#include "world_sword.hpp"
#include "preview.hpp"
namespace epic::targetedsword {
// A native replay bypass belongs to exactly one attacker/target pair
// and one synchronous EntityAttack invocation. Other reentrant requests
// must not inherit the bypass. The addresses are only compared, never
// dereferenced or stored beyond the native call's stack scope.
enum class ReplayDecision{unrelated,allow,duplicate};
class ReplayGate{
 void const* attacker_;
 void const* target_;
 bool used_{};
public:
 ReplayGate(void const* attacker,void const* target):attacker_(attacker),target_(target){}
 ReplayGate(ReplayGate const&)=delete;
 ReplayGate& operator=(ReplayGate const&)=delete;
 ReplayDecision claim(void const* attacker,void const* target){
  if(!attacker_||!target_||attacker!=attacker_||target!=target_)return ReplayDecision::unrelated;
  if(used_)return ReplayDecision::duplicate;
  used_=true;return ReplayDecision::allow;
 }
};
// A zero target is valid only for an accepted host swing.
struct Request{
 preview::Identity attacker{};
 std::uint64_t target{};
 std::string weapon;
 worldsword::ActorPose pose;
 bool sweepOnly{};
};
struct Contact{std::uint64_t target{};unsigned clip{};double from{},to{};worldsword::ActorPose before,after;std::uint64_t serial{};unsigned interval{};};
class State{
 Request req_;
 unsigned next_{},clip_{},age_{};
 bool tracking_{},pending_{},issued_{};
 std::uint64_t serial_{};
 void invalidate(){if(++serial_==0)++serial_;issued_=false;}
public:
 std::optional<unsigned> startingClip()const{
  if(tracking_&&pending_&&age_==0)return clip_;
  return {};
 }
 bool pending()const{return pending_;}
 void clear(){invalidate();req_={};next_=clip_=age_=0;tracking_=pending_=false;}
 bool begin(Request req){
  if(!req.attacker.actor||(!req.target)!=req.sweepOnly||req.target==req.attacker.actor||!preview::sword(req.weapon)||!worldsword::modelToWorld(req.pose)){clear();return false;}
  if(tracking_&&(req.attacker!=req_.attacker||req.weapon!=req_.weapon||age_>preview::comboTimeoutTicks))clear();
  // A paired target event before tick one narrows the same action.
  if(tracking_&&!age_&&req_.sweepOnly&&req.target){req_=std::move(req);return true;}
  if(tracking_&&static_cast<double>(age_)/20.+1e-8<reference::sword[clip_].recovery)return false;
  req_=std::move(req);clip_=next_;next_=(next_+1)%static_cast<unsigned>(reference::sword.size());
  invalidate();age_=0;tracking_=pending_=true;return true;
 }
 // Call once per server player tick. Consume each interval even when the
 // adapter fails; never catch up or reuse a rejected contact.
 std::optional<Contact> tick(preview::Identity id,std::string_view weapon,worldsword::ActorPose now){
  if(!tracking_)return {};
  issued_=false;
  if(id!=req_.attacker||weapon!=req_.weapon||!worldsword::interpolate(req_.pose,now,1)){clear();return {};}
  auto old=req_.pose;req_.pose=now;
  if(age_>preview::comboTimeoutTicks){clear();return {};}
  auto from=static_cast<double>(age_++)/20.,to=static_cast<double>(age_)/20.;
  if(!pending_)return {};
  auto const& phase=reference::sword[clip_];
  auto lo=std::max(from,phase.preDelay),hi=std::min(to,phase.contact);
  if(to>=phase.contact-1e-8)pending_=false;
  if(hi-lo<=1e-8)return {};
  auto a=worldsword::interpolate(old,now,(lo-from)/(to-from));
  auto b=worldsword::interpolate(old,now,(hi-from)/(to-from));
  if(!a||!b){clear();return {};}
  issued_=true;
  return Contact{req_.target,clip_,lo,hi,*a,*b,serial_,age_};
 }
 // A contact from an earlier tick, cancelled request, or already consumed
 // interval cannot be replayed. The last contact interval remains valid
 // even though pending_ has become false at its end.
 bool consume(Contact const& c){
  if(!tracking_||!issued_||c.serial!=serial_||c.interval!=age_||c.target!=req_.target||c.clip!=clip_)return false;
  pending_=false;issued_=false;return true;
 }
};
inline bool sample(Contact const& c,rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,rig::Sample& scratch,sweep::Samples& boxes){
 if(c.clip>=reference::sword.size()||c.to<=c.from)return false;
 auto world=[&](float t)->std::optional<pose::Matrix>{
  auto p=worldsword::interpolate(c.before,c.after,std::clamp((static_cast<double>(t)-c.from)/(c.to-c.from),0.,1.));
  return p?worldsword::modelToWorld(*p):std::nullopt;
 };
 return sweep::collect(r,clip,tool,reference::sword[c.clip],c.from,c.to,1,0,world,scratch,boxes);
}
inline bool overlaps(sweep::Samples const& boxes,collision::Box target){
 if(!collision::finite(target.center)||!collision::validHalf(target.half))return false;
 for(auto const& box:boxes.view())if(collision::intersects(box,target))return true;
 return false;
}
inline bool touches(Contact const& c,rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
 return sample(c,r,clip,tool,scratch,boxes)&&overlaps(boxes,target);
}
struct Nearest {
 std::uint64_t id{};
 double distance{};
 void consider(std::uint64_t candidate,collision::Vec offset){
  auto d=collision::dot(offset,offset);
  if(candidate&&std::isfinite(d)&&(!id||d<distance||(d==distance&&candidate<id))){
   id=candidate;distance=d;
  }
 }
};
}
