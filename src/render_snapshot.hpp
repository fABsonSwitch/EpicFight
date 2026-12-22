#pragma once
#include "preview.hpp"
#include "retarget.hpp"
#include <chrono>
#include <atomic>
#include <memory>
namespace epic::render {
using Time=std::chrono::steady_clock::time_point;
struct Frame {
 preview::Identity id{};
 unsigned generation{};
 preview::Frame clip{};
 Time published{};
 std::optional<Time> started;
 struct Outgoing{preview::Frame clip;std::optional<Time> started;};
 std::optional<Outgoing> outgoing;
 std::size_t count{};
 std::array<pose::Matrix,rig::maxJoints> skin{};
};
// Geometry consumers may request A, B, then A again in one component
// update. Track all attempted hierarchy passes, not just the last one:
// reblending from a previously modified pose compounds the rotation.
// Fixed capacity; on overflow skip extra passes rather than risk rewriting.
class GeometryPasses{
 struct Update{
  preview::Identity id{};
  unsigned generation{},clip{};
  std::int64_t frame{};
  std::optional<Time> started;
  friend bool operator==(Update const&,Update const&)=default;
 };
 std::optional<Update> update_;
 std::array<int,64> hierarchies_{};
 std::size_t count_{};
public:
 bool claim(Frame const& f,std::int64_t frame,int hierarchy){
  Update next{f.id,f.generation,f.clip.clip,frame,f.started};
  if(!update_||*update_!=next){update_=next;count_=0;}
  for(std::size_t i=0;i<count_;++i)if(hierarchies_[i]==hierarchy)return false;
  if(count_==hierarchies_.size())return false;
  hierarchies_[count_++]=hierarchy;
  return true;
 }
};
// One local player's diagnostic pose. Fixed storage; no renderer-owned
// pointers, allocation, or blocking wait in the consumer. A contended
// read falls back to vanilla for that frame. Actor/world identity and
// lifecycle generation must be checked against the actual render context.
inline std::optional<double> duration(preview::Frame const& f){
 if(f.duration!=0){if(f.clip>=cache::maxClips||!std::isfinite(f.duration)||f.duration<=0||f.duration>60)return {};return f.duration;}
 if(f.clip>=reference::sword.size())return {};
 return reference::sword[f.clip].duration;
}
// Single serialized producer (the game-side preview mutex) publishes an
// immutable snapshot. A renderer never waits for the combat/tick lock and
// never substitutes vanilla solely because a publication is in progress.
// Atomic shared_ptr may use a short internal lock on some standard libraries.
inline std::optional<float> renderTime(Frame const& f,Time now);
class Mailbox{
 std::atomic<std::shared_ptr<Frame const>> frame_{};
public:
 void clear(){frame_.store({},std::memory_order_release);}
 bool publish(preview::Identity id,unsigned generation,preview::Frame clip,
              std::span<const pose::Matrix> skin,Time now,bool begin=false){
  auto previous=frame_.load(std::memory_order_acquire);
  // Do not replace a newer published pose with an out-of-order timestamp
  // within the same actor/lifecycle. This includes begin/transition frames.
  if(previous&&previous->id==id&&previous->generation==generation&&now<previous->published)return false;
  bool continuation=!begin&&previous&&previous->id==id&&previous->generation==generation&&previous->clip.clip==clip.clip&&clip.seconds>=previous->clip.seconds&&now>=previous->published;
  auto length=duration(clip);
  if(!id.actor||!generation||!length||
     !std::isfinite(clip.seconds)||clip.seconds<0||clip.seconds>*length+1e-6||
     skin.empty()||skin.size()>rig::maxJoints){clear();return false;}
  for(auto const& m:skin)if(!source::affine(m)){clear();return false;}
  auto next=std::make_shared<Frame>();
  next->id=id;next->generation=generation;next->clip=clip;next->published=now;next->count=skin.size();
  next->started=continuation?previous->started:std::optional<Time>{now-std::chrono::duration_cast<Time::duration>(std::chrono::duration<double>(clip.seconds))};
  if(continuation)next->outgoing=previous->outgoing;
  else if(begin&&previous&&previous->id==id&&previous->generation==generation){
   // Freeze the last outgoing source time at the accepted new attack.
   // No stale clip or unrelated actor is ever carried into a transition.
   if(auto t=renderTime(*previous,now)){
    auto old=previous->clip;old.seconds=*t;
    auto oldLength=duration(old);
    if(oldLength&&*t<*oldLength)next->outgoing=Frame::Outgoing{old,previous->started};
   }
  }
  std::copy(skin.begin(),skin.end(),next->skin.begin());
  frame_.store(std::move(next),std::memory_order_release);return true;
 }
 bool read(preview::Identity id,unsigned generation,Time now,Frame& out)const{
  auto frame=frame_.load(std::memory_order_acquire);
  if(!frame||frame->id!=id||frame->generation!=generation||
     now<frame->published||now-frame->published>std::chrono::milliseconds(100))return false;
  out=*frame;return true;
 }
 bool stillActive(Frame const& observed)const{
  auto current=frame_.load(std::memory_order_acquire);
  return current&&current->id==observed.id&&current->generation==observed.generation&&
   current->clip.clip==observed.clip.clip&&current->started==observed.started;
 }
};
// Visual-only sub-tick time. Never advance more than one game tick beyond
// the latest authoritative preview sample. Stale frames fall back to stock.
// Collision uses its separate tick-time sweep, not this visual clock.
inline std::optional<float> renderTime(Frame const& f,Time now){
 auto length=duration(f.clip);
 if(!length||!std::isfinite(f.clip.seconds)||f.clip.seconds<0||
    f.clip.seconds>*length+1e-6||
    now<f.published||now-f.published>std::chrono::milliseconds(100))return {};
 // Anchor to the accepted swing, not each tick publication. The first
 // tick repeats sample zero; resetting interpolation there causes a visible
 // rewind. Nondecreasing tick times bound the visual clock to one tick ahead.
 auto base=static_cast<double>(f.clip.seconds);
 double elapsed=f.started?std::chrono::duration<double>(now-*f.started).count():
                         base+std::chrono::duration<double>(now-f.published).count();
 return static_cast<float>(std::min(*length,std::clamp(elapsed,base,base+.05)));
}
// Smooth visual transitions only; leave original attack/contact times
// and authoritative collider samples unchanged. The first frame is stock,
// then the source pose is blended in and back out with zero endpoint slope.
inline double blendWeight(double seconds,double duration){
 if(!std::isfinite(seconds)||!std::isfinite(duration)||duration<=0)return 0;
 auto in=std::min(.075,duration*.25),out=std::min(.12,duration*.25);
 auto t=std::clamp(std::min(seconds/in,(duration-seconds)/out),0.,1.);
 return t*t*(3-2*t);
}
inline bool sampleFrame(Frame const& f,Time now,rig::Rig const& r,rig::BoundClip const& clip,rig::Sample& scratch){
 auto t=renderTime(f,now);
 if(!t||!f.count||f.count!=r.joints.size())return false;
 return rig::evaluate(r,clip,*t,scratch);
}
// Render adapter entry point: actual owner/rig calibration remains the
// responsibility of the concrete SDK hook. Never infer identity from
// a reused model pointer or write to animation components outside rendering.
inline bool retargetFrame(Frame const& frame,std::span<const retarget::BoneMapping> mapping,
                          std::span<const pose::Matrix> stock,pose::Matrix const& basis,
                          Context context,retarget::Output& output){
 auto ownership=resolve(context);
 if(ownership.pose!=Owner::epic||!frame.count||frame.count>rig::maxJoints)return false;
 return retarget::evaluate(mapping,stock,{frame.skin.data(),frame.count},basis,ownership,output);
}
}
