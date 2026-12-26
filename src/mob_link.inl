// StaticAnimation.setLinkAnimation starts from the pose already on screen.
// Bedrock's packet crossfade evaluates both overriding tracks against the
// stock pose. Run only the incoming clip and link the joints ourselves.
namespace moblink {
using epic::jointlink::Data;
struct Skeleton {
 std::vector<Data> last,from;
 std::vector<epic::jointlink::Arc> arcs;
 unsigned serial{};
 std::int64_t updated{};
};
struct Track {
 struct Link {std::string clip;float seconds{};bool attack{};};
 Link active,pending;
 float clock{};
 unsigned serial{};
 std::int64_t started{};
 std::unordered_map<int,Skeleton> rigs;
};
static std::mutex mutex;
static std::unordered_map<std::uint64_t,Track> tracks;
static unsigned world{};
static bool shown(std::uint64_t id){
 std::lock_guard guard(mutex);
 auto it=tracks.find(id);
 if(world!=generation.load()||it==tracks.end())return false;
 auto now=nowMillis();
 for(auto const& [_,rig]:it->second.rigs)
  if(now-rig.updated<250)return true;
 return false;
}
static void forget(std::uint64_t id){
 std::lock_guard guard(mutex);
 tracks.erase(id);
}
// Vanilla keeps its own eight Enderman bones in the merged hierarchy.
// In build mode pass through its look, gait and carrying rotations, but
// never transfer the stock translations onto the taller articulated rig.
static void stockEnderman(BoneMap& map){
 for(auto& [key,bones]:map){
  if(bones.size()!=29)continue;
  for(auto& target:bones){
   std::string_view name=target.mName->getString();
   if(!name.starts_with("ef_"))continue;
   name.remove_prefix(3);
   if(name!="head"&&name!="body"&&name!="leftarm"&&name!="rightarm"&&
      name!="leftleg"&&name!="rightleg")continue;
   auto src=std::find_if(bones.begin(),bones.end(),[&](auto const& b){return b.mName->getString()==name;});
   if(src==bones.end())continue;
   Data pose,stock;
   std::memcpy(pose.data(),std::addressof(*target.mDefaultTransform),sizeof(pose));
   std::memcpy(stock.data(),std::addressof(*src->mTransform),sizeof(stock));
   std::copy_n(stock.begin()+3,3,pose.begin()+3);
   std::memcpy(std::addressof(*target.mTransform),pose.data(),sizeof(pose));
  }
 }
}
static void start(std::uint64_t id,std::string const& name,float seconds,bool attack){
 std::lock_guard guard(mutex);
 if(world!=generation.load()){tracks.clear();world=generation.load();}
 auto& track=tracks[id];
 track.pending={name,seconds,attack};
}
static void apply(std::uint64_t id,std::string_view name,float clock,BoneMap& map){
 if(!std::isfinite(clock)||name.starts_with("animation.epicfight.held."))return;
 std::lock_guard guard(mutex);
 auto it=tracks.find(id);
 if(world!=generation.load()||it==tracks.end())return;
 auto& track=it->second;
 // The integrated host can issue the next request while the previous
 // blend still has frames left on the client. Keep rendering those
 // frames until the new animation actually reaches the skeleton.
 if(track.pending.clip==name&&(track.active.clip!=name||clock<track.clock)){
  track.active=std::move(track.pending);
  track.pending={};
  ++track.serial;track.started=0;
 }
 if(track.active.clip!=name)return;
 track.clock=clock;
 auto now=nowMillis();
 if(!track.started)track.started=now;
 // Gaits can stop their own clock at zero speed. Attacks instead have
 // a fixed lead baked into their clip at the host's playback rate.
 double elapsed=track.active.attack?double(clock):double(now-track.started)*.001;
 double t=track.active.seconds>0?std::clamp(elapsed/track.active.seconds,0.,1.):1.;
 for(auto& [key,bones]:map){
  if(bones.empty()||bones.size()>256)continue;
  auto& rig=track.rigs[static_cast<int>(key)];
  if(rig.serial!=track.serial||rig.last.size()!=bones.size()){
   if(t<1.&&rig.serial+1==track.serial&&rig.last.size()==bones.size()&&now-rig.updated<250){
    rig.from=rig.last;rig.arcs.assign(bones.size(),{});
   }else rig.from.clear();
   rig.serial=track.serial;rig.last.resize(bones.size());
  }
  if(t>=1.)rig.from.clear();
  rig.updated=now;
  for(std::size_t i=0;i<bones.size();++i){
   auto& value=rig.last[i];
   auto* transform=std::addressof(*bones[i].mTransform);
   static_assert(sizeof(*transform)==sizeof(Data));
   std::memcpy(value.data(),transform,sizeof(value));
   if(!rig.from.empty()){
    value=epic::jointlink::interpolate(rig.from[i],value,t,rig.arcs[i]);
    std::memcpy(transform,value.data(),sizeof(value));
   }
  }
 }
}
}
