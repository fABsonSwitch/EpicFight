namespace replayHands {
namespace stream=epic::handreplay;
using namespace stream;
struct Marker {
 std::mutex mutex;
 std::uint64_t actor{},clip{};
 unsigned epoch{},sequence{};
 void start(std::uint64_t player,std::string_view path,bool strike){
  std::lock_guard guard(mutex);
  actor=player;
  epoch=generation.load();
  clip=strike?clipKey(path):0;
  if(!++sequence)++sequence;
 }
 bool current(std::uint64_t player,stream::Packet& p){
  std::lock_guard guard(mutex);
  if(!clip||actor!=player||epoch!=generation.load())return false;
  p.clip=clip;p.sequence=sequence;
  return true;
 }
};
static Marker marker;
static bool ready(){
 return enabled&&poses&&arms&&resourcePlayback&&jointplay::ready&&geometryPath&&stream::running;
}
static epic::bodyreplay::Frame readBody(){
 if(!enabled||!poses||!battle||!activeWorld()||!jointplay::ready||!resourcePlayback)return {};
 // Avoid hostSlot(): it retires expired gameplay slots as a side effect.
 std::lock_guard guard(previewMutex);
 if(!strikeLayer||!localIdentity.actor)return {};
 for(auto const& slot:hostSlots)if(slot.identity==localIdentity){
  if(auto v=slot.state.visualInterval(localIdentity))
   return {ID(localIdentity.actor),{clipKey(v->clip),key(v->main),float(v->begin),float(v->end),v->age}};
  break;
 }
 return {};
}
struct Scope;
static thread_local Scope* pass{};
struct Scope {
 struct Saved { int rig{};Pose pose{}; };
 struct Variable {
  MolangVariableIndex index{MolangVariableIndex::Unknown};
  MolangScriptArg original;
 };
 LocalPlayer* player{};
 PlaybackState state{};
 stream::Packet sample{};
 Pose pose{};
 std::array<Saved,4> saved{};
 std::array<Variable,4> vars{};
 unsigned count{},assigned{};
 bool capture{},found{},playing{};
 bool change(char const* name,float value){
  auto slot=MolangVariable::getVariableIndex(HashedString(name).getHash());
  if(slot==MolangVariableIndex::Unknown)
   slot=MolangVariable::getVariableIndex(HashedString(name+9).getHash());
  if(slot==MolangVariableIndex::Unknown)return false;
  auto& map=*player->mMolangVariables;
  auto* field=map._getOrAddMolangVariable(slot);
  if(!field)return false;
  auto& variable=vars[assigned];
  variable.original=*field->mValue;
  variable.index=slot;
  ++assigned;
  map.setMolangVariable(slot,MolangScriptArg(value));
  return true;
 }
 void enter(::BaseActorRenderContext& ctx,::ItemContextFlags flags,PlaybackState const& current){
  if(pass||firstDepth!=1||!ready()||unsigned(ctx.mScreenContext.subClientId)!=0||
     (unsigned(flags)&4u)||ctx.mScreenContext.isDrawingUI||ctx.mIsRenderingOnMap||
     ctx.mScreenContext.isCapturingPanorama)return;
  state=current;
  if(!recording(state)&&!watching(state))return;
  player=ctx.mClientInstance.getLocalPlayer();
  if(!player||!player->hasRuntimeID()||player->isSpectator()||player->isInvisible()||
     !player->isAlive()||player->isSleeping()||!player->mAnimationComponent.get())return;
  auto actor=std::uint64_t(player->getRuntimeID().rawID);
  auto main=player->getCarriedItem().getTypeName();
  auto off=player->getOffhandSlot().getTypeName();
  if(recording(state)){
   if(!battle||!activeWorld()||handview::yielded(0,actor)||!marker.current(actor,sample)){
    channel.capture(state,ID(actor),{});
    return;
   }
   capture=true;
   sample.main=key(main);sample.off=key(off);
  }else{
   auto resolved=channel.resolve(state,main,off);
   if(!resolved)return;
   sample=*resolved;
   pose=interpolate(sample,state,ctx.mFrameAlpha);
   if(!safe(pose))return;
   // Scope ownership to this single render call. Never toggle the
   // gameplay combat mode, replay an input or send an animation packet.
   if(!change("variable.ef_combat",1.f)||
      !change("variable.epicfight_hide_arms",0.f)||
      !change("variable.epicfight_body",sample.main?0.f:1.f)||
      !change("variable.ef_shield_wrist",sample.main?1.f:0.f))return;
   playing=true;
   // A paused replay can reuse an already evaluated skin. In that case
   // neither controller nor geometry lookup runs inside the hand pass.
   // Scope the cached pose to this draw as well as any fresh evaluations.
   prime(1);
  }
  pass=this;
 }
 unsigned source{};
 void prime(unsigned stage){
  if(!playing||!player||!player->mAnimationComponent.get()||firstDepth!=1)return;
  for(auto& [key,rig]:*player->mAnimationComponent.get()->mBoneOrientations)
   if(apply(static_cast<int>(key),rig))source=stage;
 }
 bool observe(std::vector<::BoneOrientation> const& bones,unsigned stage){
  if(!capture||stage<source)return false;
  Pose now{};
  if(!read(bones,now)||!safe(now))return false;
  sample.last=now;
  source=stage;
  found=true;
  return true;
 }
 struct Model {
  Scope* owner{};
  ::AnimationComponent* component{};
  std::array<Saved,4> held{};
  unsigned size{};
  void enter(Scope& s,::AnimationComponent& data){
   if(!s.playing||!s.player||s.model||firstDepth!=1||&data==s.player->mAnimationComponent.get())return;
   component=&data;
   owner=&s;
   s.model=this;
   for(auto& [key,rig]:*component->mBoneOrientations)
    if(s.apply(static_cast<int>(key),rig,this))s.source=6;
  }
  ~Model(){
   if(!owner)return;
   owner->model=nullptr;
   owner->restore(*component,held,size);
  }
 };
 Model* model{};
 void restore(::AnimationComponent& component,std::array<Saved,4>const& originals,unsigned n)noexcept try{
  if(!n)return;
  for(auto& [key,rig]:*component.mBoneOrientations)
   for(unsigned i=0;i<n;++i)if(static_cast<int>(key)==originals[i].rig){
    Pose current;
    if(read(rig,current)){
     for(unsigned j=0;j<pose.size();++j)
      for(unsigned k=0;k<pose[j].size();++k)
       if(current[j][k]==pose[j][k])current[j][k]=originals[i].pose[j][k];
     write(rig,current);
    }
   }
 }catch(...){}
 bool apply(int id,std::vector<::BoneOrientation>& bones,Model* target=nullptr){
  if(!playing)return false;
  auto& originals=target?target->held:saved;
  auto& n=target?target->size:count;
  Pose now{};
  if(!read(bones,now)||!safe(now))return false;
  for(unsigned i=0;i<n;++i)if(originals[i].rig==id){
   // A later controller can legitimately replace only part of the pose.
   for(unsigned j=0;j<pose.size();++j)
    for(unsigned k=0;k<pose[j].size();++k)
     if(now[j][k]!=pose[j][k])originals[i].pose[j][k]=now[j][k];
   write(bones,pose);
   return true;
  }
  if(n>=originals.size())return false;
  originals[n++]={id,now};
  write(bones,pose);
  found=true;
  return true;
 }
 // The geometry requested for a hand can be just the sleeve or held
 // item. The full articulated skin is present in the animation target.
 template<class Map>
 void evaluated(::Actor* actor,Map& rigs,unsigned stage){
  if(!player||actor!=player||firstDepth!=1||!player->mAnimationComponent.get())return;
  auto& local=*player->mAnimationComponent.get()->mBoneOrientations;
  auto* target=model&&std::addressof(*model->component->mBoneOrientations)==std::addressof(rigs)?model:nullptr;
  if(playing&&!target&&std::addressof(local)!=std::addressof(rigs))return;
  for(auto& [key,rig]:rigs){
   if(capture){
    if(observe(rig,stage))break;
   }else if(playing&&apply(static_cast<int>(key),rig,target))source=target?7:stage;
  }
 }
 bool geometry(::ClientAnimationComponent* component,::Actor* actor,std::vector<::BoneOrientation>& bones){
  auto* target=model&&component==model->component?model:nullptr;
  if(!player||actor!=player||(!target&&component!=player->mAnimationComponent.get())||firstDepth!=1)return false;
  if(capture){observe(bones,3);return false;}
  if(playing)for(auto& [key,rig]:*component->mBoneOrientations){
   if(std::addressof(rig)==std::addressof(bones)){
    if(!apply(static_cast<int>(key),rig,target))return false;
    source=target?8:3;
    return true;
   }
  }
  return false;
 }
 ~Scope(){
  if(pass==this)pass=nullptr;
  if(!player)return;
  try{
   if(capture&&!found&&player->mAnimationComponent.get())
    evaluated(player,*player->mAnimationComponent.get()->mBoneOrientations,1);
   if(count&&player->mAnimationComponent.get())restore(*player->mAnimationComponent.get(),saved,count);
   while(assigned){
    auto& v=vars[--assigned];
    player->mMolangVariables->setMolangVariable(v.index,v.original);
   }
   if(capture&&found)channel.capture(state,ID(player->getRuntimeID().rawID),sample);
#ifdef EPIC_REPLAY_DIAGNOSTICS
   if(capture||playing){
    static thread_local ID tick{-1};
    static thread_local std::uint64_t last=0;
    if(tick!=state.currentTick||last!=state.seekGeneration){
     tick=state.currentTick;last=state.seekGeneration;
     logger().info("EPIC_HAND_REPLAY tick={} generation={} recording={} pose={} clip={} actor={} sequence={} source={} rigs={}",
      tick,last,capture,found,sample.clip,player->getRuntimeID().rawID,sample.sequence,source,count);
    }
   }
#endif
  }catch(...){}
 }
};
static bool owns(Actor const& actor){return pass&&pass->playing&&pass->found&&pass->player==&actor&&firstDepth==1;}
}
// A retained combat pose can drive a remote visual strike in Moves
// even when Playback is in free camera. No input or combat is issued.
extern "C" __declspec(dllexport) std::uint32_t EpicFight_ReplayActionV1(
 std::uint64_t actor,std::uint64_t gen,std::int64_t tick,char const* main,std::int64_t* start
)noexcept try{
 if(!enabled||!poses||!main||!start)return 0;
 auto s=epic::handreplay::state();
 if(auto p=epic::bodyreplay::channel.read(s,actor,gen,tick,main)){
  *start=tick-p->age;
  return 1;
 }
 if(!replayHands::ready())return 0;
 return epic::handreplay::channel.action(s,actor,gen,tick,main,*start);
}catch(...){return 0;}

// Optional full body for stock remote rigs. Return a ten-bit authored
// bone mask and 10*9 local deltas. No state from the first-person pass.
extern "C" __declspec(dllexport) std::uint32_t EpicFight_ReplayBodyV1(
 std::uint64_t actor,std::uint64_t gen,std::int64_t tick,char const* main,float* out,std::uint32_t count
)noexcept try{
 if(!enabled||!poses||!main||!out||count!=epic::bodyreplay::components)return 0;
 auto s=epic::handreplay::state();
 auto packet=epic::bodyreplay::channel.read(s,actor,gen,tick,main);
 if(!packet)return 0;
 auto data=renderAssets.load(std::memory_order_acquire);
 if(!data||!data->replayBody||!data->rigidArms)return 0;
 auto alpha=(s.flags&PLAYBACK_STATE_HAS_TICK_ALPHA)?s.tickAlpha:0.f;
 return data->replayBody->sample(data->rig,*data->rigidArms,data->catalog,*packet,alpha,out,count);
}catch(...){return 0;}

// Hand provider only. The global combat, stance and camera APIs continue
// to describe the live game. Old recordings and mismatched items decline.
extern "C" __declspec(dllexport) int EpicFight_ReplayViewV1(char const* main,char const* off)noexcept try{
 if(!replayHands::ready()||!main||!off)return 0;
 auto s=epic::handreplay::state();
 return epic::handreplay::channel.resolve(s,main,off)?1:0;
}catch(...){return 0;}
