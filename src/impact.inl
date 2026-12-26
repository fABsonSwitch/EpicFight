// The host snapshots each victim before attack() can remove it. Drain the
// separate position records once on the local client, alongside swing audio.
namespace impacts {
using namespace epic::impact;
static std::mutex mutex;
static Batch pending;
static std::atomic<bool> ready{};
static void clear(){
 std::lock_guard lock(mutex);
 pending.count=0;ready=false;
}
static void submit(Cue const& cue){
 if(!resourcePlayback||!battle)return;
 std::lock_guard lock(mutex);
 if(pending.push(cue))ready=true;
}
static void play(LocalPlayer& player){
 if(!ready)return;
 static thread_local Batch frame;
 {
  std::lock_guard lock(mutex);
  pending.take(frame);ready=false;
 }
 if(!battle||!resourcePlayback||!player.hasRuntimeID()||!player.isAlive())return;
 auto owner=std::uint64_t(player.getRuntimeID().rawID);
 auto dim=static_cast<int>(player.getDimensionId());
 auto gen=generation.load();
 auto now=nowMillis();
 auto& level=player.getLevel();
 static thread_local std::minstd_rand rng(std::random_device{}());
 auto unit=[](){return std::generate_canonical<double,32>(rng);};
 auto vec=[](epic::collision::Vec p){return ::Vec3(float(p.x),float(p.y),float(p.z));};
 static const HashedString cut("epicfight:hit_cut"),flash("epicfight:hit_blunt"),
  dust("epicfight:hit_dust"),drops("epicfight:hit_drops"),burst("epicfight:hit_eviscerate"),
  x("variable.ef_burst_x"),z("variable.ef_burst_z"),blood("variable.ef_blood");
 for(std::size_t i=0;i<frame.count;++i){
  auto const& cue=frame.cues[i];
  if(!cue.current(owner,dim,gen,now))continue;
  bool blunt=cue.kind==Kind::blunt,finish=cue.kind==Kind::eviscerate;
  auto sound=finish?"epicfight.sword.eviscerate":cue.bluntSound?"epicfight.sword.blunt":"epicfight.sword.blade";
  try{
   auto engine=level.getSoundPlayer();
   auto handle=engine->play(sound,vec(cue.feet()),1.f,1.f,std::nullopt);
   logger().info("EPIC_LOCAL_AUDIO {} handle={} playing={} positional=true",sound,handle,engine->isPlayingSound(handle));
  }catch(...){logger().warn("Impact sound unavailable");}
  if(cue.criticals){
   // Java sends zero positional spread and unit Gaussian velocity per axis.
   std::normal_distribution<float> velocity(0.f,1.f);
   auto start=vec(cue.feet());
   for(unsigned n=0;n<cue.criticals;++n){
    ::Vec3 dir{velocity(rng),velocity(rng),velocity(rng)};
    level.addParticle(::ParticleType::Crit,start,dir,0,nullptr,false);
   }
  }
  auto at=vec(cue.origin(unit));
  auto& vars=*player.mMolangVariables;
  if(blunt){
   level.addParticleEffect(flash,at,vars);
   level.addParticleEffect(dust,at,vars);
  }else{
   bool show=bloodEffects.load();
   vars.setMolangVariable(blood,::MolangScriptArg(show?1.f:0.f));
   if(finish){
    auto velocity=cue.burst();
    vars.setMolangVariable(x,::MolangScriptArg(float(velocity.x)));
    vars.setMolangVariable(z,::MolangScriptArg(float(velocity.z)));
    level.addParticleEffect(burst,at,vars);
   }else{
    if(show)level.addParticleEffect(cut,at,vars);
    level.addParticleEffect(drops,at,vars);
   }
  }
  if(mobDiagnostics)logger().info("EPIC_IMPACT kind={} blood={} x={} y={} z={}",
   blunt?"blunt":finish?"eviscerate":"blade",!blunt&&bloodEffects.load(),at.x,at.y,at.z);
 }
}
}
