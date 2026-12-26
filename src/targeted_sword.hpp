#pragma once
#include "world_sword.hpp"
#include "preview.hpp"
#include <chrono>
#include <atomic>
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
// Host-only testing milestone: the target is selected by an actual native
// player attack request, not a client-supplied hitbox/damage report. Delay
// that one request to contact time, replay at most once through native attack.
// Not air-swing acquisition, multi-target attacks or full Java parity.
struct Request{
 preview::Identity attacker{};
 std::uint64_t target{};
 std::string weapon;
 worldsword::ActorPose pose;
 std::string offhand{};
};
struct Contact{std::uint64_t target{};unsigned clip{};double from{},to{};worldsword::ActorPose before,after;std::uint64_t serial{};unsigned interval{};preview::Identity attacker{};};
class State{
 Request req_;
 unsigned next_{},clip_{},age_{};
 bool tracking_{},pending_{},issued_{};
 std::uint64_t serial_{};
 // Action tickets are process-wide, not per slot: two players can begin
 // identical target/clip/interval tuples concurrently, and a player can
 // reacquire a different slot after an unlock. Never accept a foreign ticket.
 static inline std::atomic<std::uint64_t> nextSerial_{0};
 static std::uint64_t ticket(){
  auto id=nextSerial_.fetch_add(1,std::memory_order_relaxed)+1;
  if(!id)id=nextSerial_.fetch_add(1,std::memory_order_relaxed)+1;
  return id;
 }
 void invalidate(){serial_=0;issued_=false;}
public:
 bool pending()const{return pending_;}
 bool tracking()const{return tracking_;}
 void clear(){invalidate();req_={};next_=clip_=age_=0;tracking_=pending_=false;}
 bool begin(Request req){
  if(!req.attacker.actor||!req.target||req.target==req.attacker.actor||!preview::sword(req.weapon)||!worldsword::modelToWorld(req.pose)){clear();return false;}
  if(tracking_&&(req.attacker!=req_.attacker||req.weapon!=req_.weapon||req.offhand!=req_.offhand||age_>preview::comboTimeoutTicks))clear();
  if(tracking_&&static_cast<double>(age_)/20.+1e-8<reference::sword[clip_].recovery)return false;
  req_=std::move(req);clip_=next_;next_=(next_+1)%static_cast<unsigned>(reference::sword.size());
  invalidate();serial_=ticket();age_=0;tracking_=pending_=true;return true;
 }
 // Call once per server player tick. Consume each interval even when the
 // adapter fails; never catch up or reuse a rejected contact.
 std::optional<Contact> tick(preview::Identity id,std::string_view weapon,worldsword::ActorPose now,std::string_view offhand={}){
  if(!tracking_)return {};
  issued_=false;
  if(id!=req_.attacker||weapon!=req_.weapon||offhand!=req_.offhand||!worldsword::interpolate(req_.pose,now,1)){clear();return {};}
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
  return Contact{req_.target,clip_,lo,hi,*a,*b,serial_,age_,req_.attacker};
 }
 // A contact from an earlier tick, cancelled request, or already consumed
 // interval cannot be replayed. The last contact interval remains valid
 // even though pending_ has become false at its end.
 bool consume(Contact const& c){
  if(!tracking_||!issued_||c.attacker!=req_.attacker||c.serial!=serial_||c.interval!=age_||c.target!=req_.target||c.clip!=clip_)return false;
  pending_=false;issued_=false;return true;
 }
};
// Fixed-capacity host table. Only active/recovering combos reserve a slot.
// A connected player who stops attacking must not exhaust the table forever.
// Callers serialize access and retain no slot pointer across unlocks.
template<std::size_t Capacity=32> class Slots {
 using Time=std::chrono::steady_clock::time_point;
public:
 struct Slot {preview::Identity identity{};State state;Time last{};};
private:
 std::array<Slot,Capacity> slots_{};
public:
 Slot* find(preview::Identity id,bool create,Time now){
  if(!id.actor)return nullptr;
  Slot* free=nullptr;Slot* match=nullptr;
  for(auto& slot:slots_){
   if(slot.identity.actor&&(!slot.state.tracking()||
      now-slot.last>std::chrono::seconds(5)||
      (slot.identity.actor==id.actor&&slot.identity.dimension!=id.dimension))){
    // Cancel the old ticket before making the slot available again.
    slot.state.clear();slot.identity={};slot.last={};
   }
   if(slot.identity==id)match=&slot;
   if(!slot.identity.actor&&!free)free=&slot;
  }
  if(match){match->last=now;return match;}
  if(!create||!free)return nullptr;
  free->identity=id;free->last=now;return free;
 }
};
inline bool touches(Contact const& c,rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
 if(c.clip>=reference::sword.size()||c.to<=c.from||!collision::finite(target.center)||!collision::validHalf(target.half))return false;
 auto world=[&](float t)->std::optional<pose::Matrix>{
  auto p=worldsword::interpolate(c.before,c.after,std::clamp((static_cast<double>(t)-c.from)/(c.to-c.from),0.,1.));
  return p?worldsword::modelToWorld(*p):std::nullopt;
 };
 if(!sweep::collect(r,clip,tool,reference::sword[c.clip],c.from,c.to,1,0,world,scratch,boxes))return false;
 for(auto const& box:boxes.view())if(collision::intersects(box,target))return true;
 return false;
}
}
