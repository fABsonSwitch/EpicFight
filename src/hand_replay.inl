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
  }
  pass=this;
 }
 void geometry(::ClientAnimationComponent* component,::Actor* actor,std::vector<::BoneOrientation>& bones){
  if(!player||actor!=player||component!=player->mAnimationComponent.get()||firstDepth!=1)return;
  if(capture){
   if(!found&&read(bones,sample.last)&&safe(sample.last))found=true;
   return;
  }
  if(!playing)return;
  for(auto& [key,rig]:*component->mBoneOrientations){
   if(std::addressof(rig)!=std::addressof(bones))continue;
   auto id=static_cast<int>(key);
   for(unsigned i=0;i<count;++i)if(saved[i].rig==id){
    write(bones,pose);
    return;
   }
   if(count>=saved.size()||!read(bones,saved[count].pose))return;
   saved[count++].rig=id;
   write(bones,pose);
   found=true;
   return;
  }
 }
 ~Scope(){
  if(pass==this)pass=nullptr;
  if(!player)return;
  try{
   if(count&&player->mAnimationComponent.get()){
    for(auto& [key,rig]:*player->mAnimationComponent.get()->mBoneOrientations)
     for(unsigned i=0;i<count;++i)if(static_cast<int>(key)==saved[i].rig){
      Pose current;
      if(read(rig,current)&&current==pose)write(rig,saved[i].pose);
     }
   }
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
     logger().info("EPIC_HAND_REPLAY tick={} generation={} recording={} pose={} clip={} actor={} sequence={}",
      tick,last,capture,found,sample.clip,player->getRuntimeID().rawID,sample.sequence);
    }
   }
#endif
  }catch(...){}
 }
};
static bool owns(Actor const& actor){return pass&&pass->playing&&pass->player==&actor&&firstDepth==1;}
}
// Hand provider only. The global combat, stance and camera APIs continue
// to describe the live game. Old recordings and mismatched items decline.
extern "C" __declspec(dllexport) int EpicFight_ReplayViewV1(char const* main,char const* off)noexcept try{
 if(!replayHands::ready()||!main||!off)return 0;
 auto s=epic::handreplay::state();
 return epic::handreplay::channel.resolve(s,main,off)?1:0;
}catch(...){return 0;}
