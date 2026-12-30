#pragma once
#include "arsenal.hpp"
#include "joint_link.hpp"
#include "third_party/playback/abi.h"
#include <algorithm>
#include <atomic>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <string_view>
#include <type_traits>

// The recording already contains native TriggerAnimation messages. They
// do not carry the blended wrist transforms or indicate which first-person
// renderer owns that tick. Retain just that visual state for random access.
namespace epic::handreplay {
using ID=std::int64_t;
using Data=epic::jointlink::Data;
inline constexpr std::array<std::string_view,11> names{
 "root","waist","body","rightarm","rightforearm","rightelbow","rightitem",
 "leftarm","leftforearm","leftelbow","leftitem"
};
using Pose=std::array<Data,names.size()>;
constexpr std::uint64_t key(std::string_view id){
 if(id.empty()||id=="minecraft:air")return 0;
 std::uint64_t hash=14695981039346656037ull;
 for(unsigned char c:id)hash=(hash^c)*1099511628211ull;
 return hash;
}
constexpr std::uint64_t clipKey(std::string_view clip){
 return key(clip);
}
constexpr bool known(std::uint64_t hash){
 for(auto const& phase:epic::arsenal::phases)if(clipKey(phase.clip)==hash)return true;
 return false;
}
inline bool safe(Pose const& p){
 for(auto const& bone:p)for(unsigned i=0;i<9;++i){
  if(!(std::abs(bone[i])<=(i<3?256.f:i<6?8192.f:8.f)))return false;
 }
 return true;
}
struct Packet {
 std::uint64_t clip{},main{},off{};
 std::uint32_t sequence{},reserved{};
 ID sampled{};
 Pose first{},last{};
 bool operator==(Packet const&) const=default;
 bool valid(ID tick)const{
  if(!clip)return *this==Packet{};
  return !reserved&&sequence&&known(clip)&&sampled>=0&&sampled<=tick&&tick-sampled<=3&&
   safe(first)&&safe(last);
 }
};
static_assert(sizeof(Packet)==832&&std::is_trivially_copyable_v<Packet>);
static_assert(std::endian::native==std::endian::little&&sizeof(Packet)<=PLAYBACK_MOD_DATA_MAX_RECORD_SIZE);
inline bool recording(PlaybackState const& s){
 return (s.flags&PLAYBACK_STATE_RECORDING)&&!(s.flags&(PLAYBACK_STATE_RECORDING_PAUSED|PLAYBACK_STATE_REPLAY_ACTIVE))&&
  s.currentTick>=0&&s.currentTick<=2147483647;
}
inline bool watching(PlaybackState const& s){
 return (s.flags&PLAYBACK_STATE_REPLAY_ACTIVE)&&!(s.flags&PLAYBACK_STATE_CATCHING_UP)&&
  s.cameraMode==PLAYBACK_CAMERA_FIRST_PERSON&&s.followedActorRuntimeId&&
  s.followedActorRuntimeId==s.recordedPlayerRuntimeId&&s.currentTick>=0&&s.currentTick<=2147483647;
}
inline std::size_t index(std::string_view label){
 if(label.empty()||label.size()>13)return names.size();
 for(std::size_t i=0;i<names.size();++i){
  if(names[i].size()!=label.size())continue;
  if(std::equal(label.begin(),label.end(),names[i].begin(),[](char c,char expected){
   return (c>='A'&&c<='Z'?c-'A'+'a':c)==expected;
  }))return i;
 }
 return names.size();
}
template<typename Bones>
inline bool read(Bones const& bones,Pose& pose){
 if(bones.size()<40||bones.size()>128)return false;
 std::uint32_t seen{};
 for(auto const& bone:bones){
  auto n=index(bone.mName->getString());
  if(n==names.size())continue;
  if(seen&(1u<<n))return false;
  seen|=1u<<n;
  static_assert(sizeof(*bone.mTransform)==sizeof(Data));
  std::memcpy(pose[n].data(),std::addressof(*bone.mTransform),sizeof(Data));
 }
 return seen==(1u<<names.size())-1u;
}
template<typename Bones>
inline void write(Bones& bones,Pose const& pose){
 for(auto& bone:bones){
  auto n=index(bone.mName->getString());
  if(n!=names.size())std::memcpy(static_cast<void*>(std::addressof(*bone.mTransform)),pose[n].data(),sizeof(Data));
 }
}
inline Pose interpolate(Packet const& p,PlaybackState const& s,float fallback){
 float alpha=(s.flags&PLAYBACK_STATE_HAS_TICK_ALPHA)?s.tickAlpha:fallback;
 if(!(alpha>=0.f&&alpha<1.f))alpha=0.f;
 if(s.currentTick>p.sampled+1||p.first==p.last)return p.last;
 Pose out{};
 for(std::size_t i=0;i<names.size();++i){
  epic::jointlink::Arc arc{};
  out[i]=epic::jointlink::interpolate(p.first[i],p.last[i],alpha,arc);
 }
 return out;
}
// Playback calls receive synchronously inside registerChannel and seek.
// Never hold the channel mutex while crossing the SDK boundary.
class Channel {
 struct Frame { ID actor{},tick{};Packet value{}; };
 mutable std::mutex lock;
 Frame pending{},latest{};
 std::uint32_t handle{};
 ID firstSample{-1};
 ID sentActor{},sentTick{-1};
 bool hadPose{},paused{};
 static void reset(void* data)noexcept try{
  if(!data)return;
  auto& self=*static_cast<Channel*>(data);
  std::lock_guard guard(self.lock);
  self.latest={};self.firstSample=-1;
 }catch(...){}
 static void receive(void* data,PlaybackRecord const* r)noexcept try{
  if(!data||!r||r->structSize<sizeof(*r)||r->channelVersion!=1||
     !r->actorRuntimeId||!r->data||r->size!=sizeof(Packet)||r->tick<0||r->tick>2147483647||
     (r->flags&~std::uint32_t(PLAYBACK_RECORD_BASELINE|PLAYBACK_RECORD_CATCH_UP)))return;
  Packet p;
  std::memcpy(&p,r->data,sizeof(p));
  auto& self=*static_cast<Channel*>(data);
  std::lock_guard guard(self.lock);
  if(!p.valid(r->tick)||!p.clip){self.latest={};self.firstSample=-1;return;}
  auto const& prev=self.latest.value;
  if(self.latest.actor!=r->actorRuntimeId||prev.sequence!=p.sequence||prev.clip!=p.clip||
     prev.main!=p.main||prev.off!=p.off||prev.sampled>p.sampled||p.sampled-prev.sampled>3)self.firstSample=p.sampled;
  self.latest={r->actorRuntimeId,r->tick,p};
 }catch(...){}
public:
 bool attach(PlaybackApiV1 const& api){
  if(handle)return true;
  PlaybackChannelDesc d{sizeof(d),PLAYBACK_CHANNEL_STATE,1,0,"fabs.epicfight.hands",this,receive,reset};
  handle=api.registerChannel(&d);
  return handle!=0;
 }
 bool attached()const{return handle!=0;}
 void detach(PlaybackApiV1 const* api){
  if(api&&handle)api->unregisterChannel(handle);
  handle=0;
  sentActor=0;sentTick=-1;hadPose=paused=false;
  std::lock_guard guard(lock);
  latest=pending={};firstSample=-1;
 }
 // Preserve both ends of the captured tick. A seek sample and a forward
 // sample always use the same two poses, even when the editor is paused.
 void capture(PlaybackState const& s,ID actor,Packet p){
  if(!actor||!recording(s))return;
  p.sampled=p.clip?s.currentTick:0;
  p.first=p.last;
  if(!p.valid(s.currentTick))return;
  std::lock_guard guard(lock);
  auto const& old=pending.value;
  if(p.clip&&pending.actor==actor&&pending.tick==s.currentTick&&p.clip==old.clip&&
     p.sequence==old.sequence&&p.main==old.main&&p.off==old.off)p.first=old.first;
  pending={actor,s.currentTick,p};
 }
 bool publish(PlaybackApiV1 const& api,PlaybackState const& s){
  // No timeline time passes while recording is paused. Keep enough
  // state to clear a strike that ended during the pause on the very
  // first resumed tick, even if the camera is no longer on the hands.
  if(handle&&recording(s)&&s.currentTick==sentTick&&!paused)return false;
  Frame f{};
  {
   std::lock_guard guard(lock);
   f=pending;
   pending={};
  }
  if(!handle||!recording(s)){
   if(handle&&(s.flags&PLAYBACK_STATE_RECORDING)&&(s.flags&PLAYBACK_STATE_RECORDING_PAUSED)&&
      !(s.flags&PLAYBACK_STATE_REPLAY_ACTIVE)){paused=true;return false;}
   sentActor=0;sentTick=-1;hadPose=paused=false;return false;
  }
  if(sentTick>s.currentTick){sentActor=0;sentTick=-1;hadPose=false;}
  auto resumed=paused;paused=false;
  if(!f.actor||f.tick>s.currentTick||s.currentTick-f.tick>2){
   if(!hadPose||(!resumed&&s.currentTick-sentTick<=2))return false;
   f={sentActor,s.currentTick,{}};
  }
  if(!f.value.clip&&!hadPose)return false;
  if(!api.writeRecord(handle,f.actor,&f.value,sizeof(f.value)))return false;
  sentTick=s.currentTick;sentActor=f.actor;hadPose=f.value.clip!=0;
  return true;
 }
 // V1 stores the pose tick, not an attack start. Retain the first sample of
 // a continuous sequence, including catch-up packets supplied by the SDK.
 // A baseline in mid-combo starts at that sample, never at a guessed offset.
 unsigned action(PlaybackState const& s,std::uint64_t actor,std::uint64_t gen,
                 ID tick,std::string_view main,ID& start)const{
  if(!actor||!(s.flags&PLAYBACK_STATE_REPLAY_ACTIVE)||(s.flags&PLAYBACK_STATE_CATCHING_UP)||
     tick<0||tick>2147483647||tick!=s.currentTick||gen!=s.seekGeneration||
     actor!=std::uint64_t(s.recordedPlayerRuntimeId))return 0;
  std::lock_guard guard(lock);
  auto const& p=latest.value;
  if(!p.clip||latest.actor!=s.recordedPlayerRuntimeId||latest.tick>tick||tick-p.sampled>3||
     p.main!=key(main)||firstSample<0||firstSample>p.sampled)return 0;
  start=firstSample;
  return 1;
 }

 std::optional<Packet> resolve(PlaybackState const& s,std::string_view main,std::string_view off)const{
  if(!watching(s))return {};
  std::lock_guard guard(lock);
  auto const& p=latest.value;
  if(!p.clip||latest.actor!=s.followedActorRuntimeId||latest.tick>s.currentTick||
     s.currentTick-p.sampled>3||p.main!=key(main)||p.off!=key(off))return {};
  return p;
 }
};
}
