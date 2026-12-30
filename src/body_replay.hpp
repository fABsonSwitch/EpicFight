#pragma once
#include "hand_replay.hpp"
#include "stock_preview.hpp"
#include "weapon_preview.hpp"
#include "render_snapshot.hpp"

// A separate state channel keeps the v1 hand wire backwards compatible.
// The local integrated host supplies timed visual intervals for third and
// first person alike. Never restore attacks, effects, damage or host state.
namespace epic::bodyreplay {
using ID=std::int64_t;
struct Packet {
 std::uint64_t clip{},main{};
 float begin{},end{};
 std::uint32_t age{},reserved{};
 bool operator==(Packet const&)const=default;
 bool valid()const{
  if(!clip)return *this==Packet{};
  return !reserved&&age<=32768&&begin>=0&&begin<=end&&end<=60&&handreplay::known(clip);
 }
};
static_assert(sizeof(Packet)==32&&std::is_trivially_copyable_v<Packet>);
struct Frame {ID actor{};Packet packet{};};
class Channel {
 mutable std::mutex lock;
 Frame latest{};
 ID tick{-1};
 std::uint32_t handle{};
 ID last{-1},active{};
 bool paused{};
 static void reset(void* data)noexcept try{
  if(!data)return;
  auto& self=*static_cast<Channel*>(data);
  std::lock_guard guard(self.lock);self.latest={};self.tick=-1;
 }catch(...){}
 static void receive(void* data,PlaybackRecord const* r)noexcept try{
  if(!data||!r||r->structSize<sizeof(*r)||r->channelVersion!=1||
     !r->actorRuntimeId||!r->data||r->size!=sizeof(Packet)||r->tick<0||r->tick>2147483647||
     (r->flags&~std::uint32_t(PLAYBACK_RECORD_BASELINE|PLAYBACK_RECORD_CATCH_UP)))return;
  Packet p;
  std::memcpy(&p,r->data,sizeof(p));
  auto& self=*static_cast<Channel*>(data);
  std::lock_guard guard(self.lock);
  self.latest=p.clip&&p.valid()?Frame{r->actorRuntimeId,p}:Frame{};
  self.tick=r->tick;
 }catch(...){}
public:
 bool attach(PlaybackApiV1 const& api){
  if(!handle){
   PlaybackChannelDesc d{sizeof(d),PLAYBACK_CHANNEL_STATE,1,0,"fabs.epicfight.motion",this,receive,reset};
   handle=api.registerChannel(&d);
  }
  return handle!=0;
 }
 void detach(PlaybackApiV1 const* api){
  if(api&&handle)api->unregisterChannel(handle);
  handle=0;active=0;last=-1;paused=false;
  reset(this);
 }
 template<class Read>
 bool pump(PlaybackApiV1 const& api,PlaybackState const& s,Read read){
  if(!handle)return false;
  if(!handreplay::recording(s)){
   if((s.flags&PLAYBACK_STATE_RECORDING)&&(s.flags&PLAYBACK_STATE_RECORDING_PAUSED)&&
      !(s.flags&PLAYBACK_STATE_REPLAY_ACTIVE)){paused=true;return false;}
   active=0;last=-1;paused=false;return false;
  }
  if(s.currentTick<last){active=0;last=-1;}
  if(last==s.currentTick&&!paused)return false;
  paused=false;
  Frame next=read();
  if(!next.actor||!next.packet.valid()||!next.packet.clip)next={};
  // Retire a prior runtime ID before the first write on its successor.
  if(active&&active!=next.actor){
   constexpr Packet clear{};
   if(!api.writeRecord(handle,active,&clear,sizeof(clear)))return false;
   active=0;last=s.currentTick;
   if(!next.actor)return true;
  }
  if(!next.actor||!api.writeRecord(handle,next.actor,&next.packet,sizeof(next.packet)))return false;
  last=s.currentTick;active=next.actor;
  return true;
 }
 std::optional<Packet> read(PlaybackState const& s,std::uint64_t actor,std::uint64_t gen,
                            ID now,std::string_view main)const{
  if(!actor||actor!=std::uint64_t(s.recordedPlayerRuntimeId)||gen!=s.seekGeneration||
     !(s.flags&PLAYBACK_STATE_REPLAY_ACTIVE)||(s.flags&PLAYBACK_STATE_CATCHING_UP)||
     now<0||now>2147483647||now!=s.currentTick)return {};
  std::lock_guard guard(lock);
  // Playback 0.4.4 may display the just-consumed interval with the
  // playhead already on the next tick. Retain only that one interval,
  // never a future, cleared, or older pose. Keep the action start stable
  // on both snapshot boundaries while sampling the original source times.
  if(tick<0||now<tick||now-tick>1||latest.actor!=s.recordedPlayerRuntimeId||
     !latest.packet.clip||latest.packet.main!=handreplay::key(main))return {};
  Packet p=latest.packet;
  if(now!=tick){
   if(p.age>=32768)return {};
   ++p.age;
  }
  return p;
 }
};
inline Channel channel{};
inline constexpr std::array<std::string_view,10> labels{
 "root","waist","body","head","rightarm","leftarm","rightleg","leftleg","rightitem","leftitem"
};
inline constexpr auto components=labels.size()*9;
struct Stock {
 adapter::Profile profile;
 std::array<adapter::Bone,stockpreview::stockEdges.size()> bones{};
 std::array<unsigned,labels.size()> index{};
 static std::optional<Stock> bind(rig::Rig const& r){
  Stock s;
  auto& b=s.bones;
  for(unsigned i=0;i<b.size();++i){
   auto const& e=stockpreview::stockEdges[i];
   b[i].name=e.name;b[i].parent=-2;
   for(unsigned j=0;j<3;++j)b[i].rest[j]=e.translation[j];
   b[i].rest[6]=b[i].rest[7]=b[i].rest[8]=1;
   b[i].current=b[i].rest;
  }
  hierarchy::Parents parents{};
  if(!stockpreview::stockParents(b,parents))return {};
  for(unsigned i=0;i<b.size();++i)b[i].parent=parents[i];
  auto profile=stockpreview::makeCompatible(b,r);
  if(!profile||profile->bones.size()!=b.size())return {};
  s.profile=std::move(*profile);
  auto original=b;
  for(unsigned i=0;i<b.size();++i){
   auto const& target=s.profile.bones[i];
   auto found=std::find_if(original.begin(),original.end(),[&](auto const& v){return v.name==target.name;});
   if(found==original.end())return {};
   b[i]=*found;b[i].parent=target.parent;
  }
  for(unsigned i=0;i<labels.size();++i){
   auto found=std::find_if(b.begin(),b.end(),[&](auto const& v){return v.name==labels[i];});
   if(found==b.end())return {};
   s.index[i]=static_cast<unsigned>(found-b.begin());
  }
  return s;
 }
 // Bound stock pivots are immutable. Output local, rest-relative deltas,
 // not the sibling coordinates used in a Fluid & Foolish animation pack.
 unsigned sample(rig::Rig const& r,stockpreview::RigidArms const& limbs,weaponpreview::Catalog const& catalog,
                 Packet const& p,float alpha,float* out,unsigned count)const{
  if(!out||count!=components||!p.clip||!p.valid())return 0;
  auto phase=std::find_if(arsenal::phases.begin(),arsenal::phases.end(),
    [&](auto const& x){return handreplay::clipKey(x.clip)==p.clip;});
  if(phase==arsenal::phases.end())return 0;
  auto id=catalog.find(phase->clip);
  if(!id)return 0;
  auto const& e=catalog.entries()[*id];
  if(!(alpha>=0&&alpha<1))alpha=0;
  auto time=std::lerp(p.begin,p.end,alpha);
  auto weight=render::blendWeight(time,std::max(e.duration,phase->recovery));
  static thread_local rig::Sample pose;
  adapter::Result result;
  if(!rig::evaluate(r,e.pose,time,pose))return 0;
  // Tool_L in axe_dash and uchigatana_airslash has non-uniform scale.
  // A rigid socket cannot represent this shear. Recover only its original
  // local rotation before applying the inverse bind. Leave all host poses,
  // collision tolerances and the source clip itself untouched.
  auto socket=profile.bones[index[9]].source;
  if(socket<0||std::size_t(socket)>=r.joints.size())return 0;
  if(!retarget::rotation(pose.skin[socket],false,true)){
   auto it=std::find_if(r.joints.begin(),r.joints.end(),[&](auto const& j){return j.sourceId==unsigned(socket);});
   if(it==r.joints.end()||it->name!="Tool_L"||it->parent<0)return 0;
   // Recompose only the socket's parent chain, with the same bind and
   // authored orientations but unit local scale. A scaled lower arm can
   // shear a child even if the socket itself has no track.
   auto i=std::size_t(it-r.joints.begin());
   pose::Matrix model{};
   for(;;){
    auto const& j=r.joints[i];
    auto part=j.bind;
    if(!e.pose.tracks[i].empty()){
     auto joint=source::sample(e.pose.tracks[i],time);
     if(!joint)return 0;
     joint->scale={1,1,1};
     auto local=source::sourceMatrix(*joint);
     if(!local)return 0;
     part=pose::multiply(part,*local);
    }
    model=pose::multiply(part,model);
    if(j.parent<0)break;
    if(std::size_t(j.parent)>=i)return 0;
    i=std::size_t(j.parent);
   }
   pose.skin[socket]=pose::multiply(model,it->inverseGlobalBind);
  }
  if(!stockpreview::projectRigidArms(limbs,r,pose)||
     !adapter::evaluate(profile,bones,{pose.skin.data(),r.joints.size()},result,weight))return 0;
  std::array<float,components> values{};
  for(unsigned i=0;i<labels.size();++i){
   auto n=index[i];
   if(i&&weight>0&&!result.write[n])return 0;
   for(unsigned k=0;k<3;++k){
    values[9*i+3+k]=result.write[n]?result.rotation[n][k]:0.f;
    values[9*i+6+k]=1.f;
   }
  }
  std::copy(values.begin(),values.end(),out);
  return 0x3feu; // All except root. Position and physics stay with Playback.
 }
};
}
