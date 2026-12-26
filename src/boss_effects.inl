// Copy only world coordinates across the host/client boundary. Audio and
// particle calls belong to the local renderer, never the AI tick.
namespace bossfx {
struct Event {
 ::Vec3 from,to;
 unsigned gen;
 int dim;
 std::string_view sound;
 float volume;
 bool beam;
};
static std::mutex guard;
static std::vector<Event> queue;
static std::atomic<bool> pending{};
static void push(Event event){
 std::lock_guard lock(guard);
 if(queue.size()>=64)return;
 queue.push_back(event);pending=true;
}
static void animation(::Actor& actor,std::string_view name){
 std::string_view sound;
 float volume=5;
 if(name=="dragon/airstrike")sound="breath";
 else if(name=="dragon/fly")sound="finale";
 else if(name=="dragon/crystal_link"){sound="link";volume=10;}
 else if(name=="wither/spell_wither_armor")sound="armor";
 else if(name=="wither/neutralized"||name=="dragon/neutralized")sound="stagger";
 else return;
 push({actor.getFeetPos(),{},generation.load(),int(actor.getDimensionId()),sound,volume,false});
}
static void play(LocalPlayer& player){
 static thread_local std::uint64_t breath{},link{};
 static thread_local unsigned prior{};
 auto gen=generation.load();
 bool reset=prior!=gen||!battle||!resourcePlayback;
 if(!pending&&(!reset||(!breath&&!link)))return;
 static thread_local std::vector<Event> events;
 {std::lock_guard lock(guard);events.clear();events.swap(queue);pending=false;}
 auto& level=player.getLevel();
 auto engine=level.getSoundPlayer();
 if(reset){
  if(breath)engine->stop(breath);
  if(link)engine->stop(link);
  breath=link=0;prior=gen;
 }
 if(!battle||!resourcePlayback)return;
 bool fired=false;
 for(auto& cue:events){
  if(cue.dim!=int(player.getDimensionId())||cue.gen!=gen)continue;
  if(cue.sound=="finale"&&!breath)continue;
  if(cue.sound=="finale"||cue.sound=="breath"){
   if(breath)engine->stop(breath);
   breath=0;
  }
  if(link&&(cue.sound=="stagger"||cue.sound=="link")){
   engine->stop(link);link=0;
  }
  if(!cue.beam||!fired){
   auto key="epicfight.boss."+std::string(cue.sound);
   auto handle=engine->play(key,cue.from,cue.volume,1.f,std::nullopt);
   if(cue.sound=="breath")breath=handle;
   if(cue.sound=="link")link=handle;
   if(mobDiagnostics)logger().info("EPIC_BOSS audio={} handle={}",key,handle);
  }
  if(!cue.beam)continue;
  fired=true;
  auto d=cue.to-cue.from;
  float length=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
  if(!std::isfinite(length)||length<.001f||length>201.f)continue;
  static const HashedString ray("epicfight:wither_beam"),x("variable.ef_ray_x"),y("variable.ef_ray_y"),z("variable.ef_ray_z");
  auto& vars=*player.mMolangVariables;
  int slices=std::max(1,int(std::ceil(length*4)));
  for(int i=0;i<=slices;++i){
   auto offset=d*(float(i)/slices);
   vars.setMolangVariable(x,::MolangScriptArg(offset.x));
   vars.setMolangVariable(y,::MolangScriptArg(offset.y));
   vars.setMolangVariable(z,::MolangScriptArg(offset.z));
   level.addParticleEffect(ray,cue.from,vars);
   if(i<int(length)*4)level.addParticle(::ParticleType::Smoke,cue.from+offset,::Vec3{0,0,0},0,nullptr,false);
  }
 }
}
}
namespace witherfight {
static void laserEffect(::Vec3 from,::Vec3 to,unsigned gen,int dimension,bool firing){
 if(firing)bossfx::push({from,to,gen,dimension,"beam",1.f,true});
}
}
