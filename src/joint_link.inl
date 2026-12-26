namespace jointplay {
using epic::jointlink::Data;
static std::atomic<std::uint64_t> owner{};
static std::mutex lock;
static std::string clip;
static unsigned serial{},world{};
static epic::aimpose::Library aim;
static epic::aimpose::Gaits gaits;
static bool loadedGaits{};
static epic::aimpose::CameraLibrary cameras;
static epic::aimpose::CameraClip const* camera{};
static epic::aimpose::Clip const* aiming{};
static std::atomic<bool> hasAim{};
static void loadAim(std::filesystem::path const& file){
 std::lock_guard guard(lock);
 aiming=nullptr;hasAim=false;aim.clips.clear();
 camera=nullptr;cameras.clips.clear();
 if(!ready)return;
 std::ifstream stride(file.parent_path()/L"gait.txt");
 loadedGaits=gaits.load(stride);
 if(!loadedGaits)logger().warn("Missing locomotion samples");
 std::ifstream stream(file);
 hasAim=aim.load(stream);
 std::ifstream views(file.parent_path()/L"ranged.txt");
 if(!cameras.load(views))logger().warn("Missing ranged first-person tracks");
 else logger().info("EPIC_CAMERA ranged={}",cameras.clips.size());
 if(!hasAim)logger().warn("Missing pitch samples, using discrete aim poses");
}
static double duration{},lead{};
static bool fromIdle{};
static void start(std::uint64_t id,std::string_view name,double seconds,double hold){
 std::lock_guard guard(lock);
 auto gen=generation.load();
 fromIdle=epic::jointlink::shareIdle(clip,world==gen&&owner==id,hold);
 world=gen;
 owner=id;
 clip=name;
 camera=cameras.find(clip);
 auto it=aim.clips.find(clip);
 aiming=it==aim.clips.end()?nullptr:&it->second;
 duration=seconds;
 lead=hold;
 ++serial;
}
struct Track {
 int hierarchy=-1;
 unsigned gen{},sequence{};
 std::int64_t started{},updated{};
 epic::aimpose::CameraClock cameraClock;
 epic::aimpose::GaitClock gait;
 epic::aimpose::TridentLink trident;
 bool layered{};
 double previousClock{};
 std::vector<Data> start,last;
 std::vector<epic::jointlink::Arc> arcs;
 std::vector<unsigned> ids;
 std::vector<std::string> names;
};
// First-person hands and the player in the world can both be evaluated
// during one render frame. Each skeleton needs its own outgoing pose.
static std::array<Track,2> players;
static epic::aimpose::Motion itemMotion(::Player& actor){
 using epic::aimpose::Motion;
 if(auto* ride=actor.getVehicle())return gear::jumpingMount(ride->getTypeName())?Motion::mount:Motion::sit;
 if(actor.isGliding())return Motion::glide;
 if(actor.isSwimming())return Motion::swim;
 if(actor.isFlying()){
  auto delta=actor.getPosDelta();
  if(delta.x*delta.x+delta.z*delta.z<=.0001f)return Motion::hover;
  double yaw=actor.getRotation().y*std::numbers::pi/180.;
  return delta.z*std::cos(yaw)-delta.x*std::sin(yaw)<0?Motion::backward:Motion::forward;
 }
 if(actor.isOnGround())return Motion::ground;
 if(actor.isInWater())return Motion::floating;
 return actor.getPosDelta().y>.01f?Motion::jump:Motion::fall;
}
static void apply(std::string_view name,std::string_view friendly,float clock,BoneMap& map,::Player& actor){
 std::lock_guard guard(lock);
 if((name!=clip&&friendly!=clip)||world!=generation.load()||!std::isfinite(clock))return;
 auto now=nowMillis();
 epic::aimpose::Selection pitch{};
 if(aiming&&!firstDepth){
  auto velocity=actor.getPosDelta();
  bool flying=actor.isFlying()&&velocity.x*velocity.x+velocity.z*velocity.z>.0001f;
  pitch=epic::aimpose::select(actor.getRotation().x,false,actor.isSwimming()||actor.isGliding()||flying);
 }
 for(auto& [key,bones]:map){
  if(bones.size()<40||bones.size()>128)continue;
  auto& track=players[firstDepth!=0];
  auto id=static_cast<int>(key);
  if(track.hierarchy!=id||track.gen!=world||track.last.size()!=bones.size()){
   Track next;
   next.names.resize(bones.size());
   bool articulated=false;
   for(unsigned i=0;i<bones.size();++i){
    auto n=bones[i].mName->getString();
    for(auto& c:n)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    if(n=="rightforearm")articulated=true;
    if(n=="waist"||n=="body"||n=="head"||n=="rightarm"||n=="leftarm"||
       n=="rightforearm"||n=="leftforearm"||n=="rightitem"||n=="leftitem"||
       n=="rightleg"||n=="leftleg"||n=="rightshin"||n=="leftshin"||
       n=="rightelbow"||n=="leftelbow"||n=="rightknee"||n=="leftknee"||
       n=="rightkneefront"||n=="leftkneefront"||n=="rightkneefrontpants"||n=="leftkneefrontpants")
    {
     next.ids.push_back(i);
     next.names[i]=std::move(n);
    }
   }
   if(!articulated||next.ids.size()<13)continue;
   next.hierarchy=id;next.gen=world;next.last.resize(bones.size());next.sequence=serial-1;
   track=std::move(next);
  }
  using epic::aimpose::Overlay;
  auto mask=epic::aimpose::overlay(clip,aiming!=nullptr);
  bool use=epic::aimpose::rangedLayer(aiming!=nullptr,clip)||
    mask==Overlay::rightBody||clip=="animation.epicfight.living.spyglass_mainhand"||
    clip=="animation.epicfight.living.shield_mainhand"||clip=="animation.epicfight.living.shield_offhand"||
           clip=="animation.epicfight.living.dig_mainhand";
  bool layer=loadedGaits&&!firstDepth&&mask!=Overlay::none&&
    (use||(actor.isOnGround()&&!actor.getVehicle()&&!actor.isSwimming()&&!actor.isGliding()&&!actor.isFlying()));
  auto motion=layer&&use?itemMotion(actor):epic::aimpose::Motion::ground;
  mask=epic::aimpose::itemMask(clip,motion,mask);
  bool gaitChange=layer!=track.layered;
  track.layered=layer;
  if(layer){
   if(track.gait.advance(double(now-track.updated)*.001,gaitSpeed.load(),actor.isSneaking(),actor.isSprinting(),gaits,motion))
    gaitChange=true;
   if(gaitChange||track.sequence!=serial)
    logger().info("EPIC_RANGED_GAIT {} base={} speed={}",clip,track.gait.index,gaitSpeed.load());
  }else track.gait={};
  bool newClip=track.sequence!=serial;
  if(newClip||gaitChange){
   track.sequence=serial;
   track.started=now;
   track.cameraClock.reset(clock);track.previousClock=clock;
   track.arcs.assign(bones.size(),{});
   track.start.clear();
   if(track.updated&&now-track.updated<250&&duration>0)track.start=track.last;
   else if(firstDepth&&fromIdle&&clock<lead){
    auto const& body=players[0];
    if(body.gen==world&&body.updated&&now-body.updated<250&&body.names==track.names){
     // The world pass may already have started its blend this frame.
     if(body.sequence==serial)track.start=body.start;
     else if(body.sequence+1==serial)track.start=body.last;
    }
   }
  }
  // A strike's authored lead tracks the clip's own speed. Locomotion
  // can loop before its blend finishes, so use elapsed time there.
  double t=track.start.empty()?1.:lead>0?clock/lead:double(now-track.started)/1000./duration;
  if(t>=1.)track.start.clear();
  bool pov=firstDepth&&camera;
  bool cycle=false;
  double viewTime=clock;
  if(pov){
   cycle=clip.find("crossbow_aim")!=clip.npos||clip.find("hold_crossbow")!=clip.npos||
         clip.starts_with("animation.epicfight.layer.crossbow.");
   if(cycle&&aiming){
    viewTime=track.cameraClock.advance(clock,aiming->length);
   }else if(clip.starts_with("animation.epicfight.layer.crossbow.")){
    // Stride scales the leg loop only. The hands keep breathing at 1x.
    if(now>=track.updated&&now-track.updated<250&&now>track.started&&clock!=track.previousClock)
     track.cameraClock.elapsed+=double(now-track.updated)/1000.;
    track.previousClock=clock;
    viewTime=track.cameraClock.elapsed;
   }
   // Bow draw already carries AimAnimation's slowdown in anim_time_update.
   // A longer POV clip does not imply a faster draw or release.
  }
  static_assert(sizeof(::BoneOrientationTransform)==sizeof(Data));
  auto const& lower=gaits.clips[track.gait.index];
  double seconds=track.gait.phase*lower.length;
  bool mapLayer=!firstDepth&&clip.starts_with("animation.epicfight.layer.map_");
  Data waist{},chest{};
  if(mapLayer)for(auto i:track.ids){
   auto const& part=track.names[i];
   if(part=="waist"||part=="body")
    std::memcpy((part=="waist"?waist:chest).data(),std::addressof(*bones[i].mTransform),sizeof(Data));
  }
  Data oldRoot{},newRoot{};
  if(layer&&mask==Overlay::upper){
   for(auto i:track.ids)if(track.names[i]=="waist"){
    Data rest;
    std::memcpy(rest.data(),std::addressof(*bones[i].mDefaultTransform),sizeof(Data));
    std::memcpy(oldRoot.data(),std::addressof(*bones[i].mTransform),sizeof(Data));
    oldRoot=epic::aimpose::relativeTo(oldRoot,rest);
    if(pitch.weight&&aiming)oldRoot=aiming->sample(oldRoot,track.names[i],pitch,clock);
    newRoot=lower.sample(oldRoot,track.names[i],seconds,track.gait.looping());
    break;
   }
  }
  for(auto i:track.ids){
   auto& bone=*bones[i].mTransform;
   Data incoming;
   std::memcpy(incoming.data(),std::addressof(bone),sizeof(Data));
   bool mapArm=mapLayer&&((track.names[i]=="rightarm"&&clip.find("map_offhand.")==clip.npos)||
                          (track.names[i]=="leftarm"&&clip.find("map_mainhand.")==clip.npos));
   if(pov||pitch.weight||layer||mapArm){
    Data rest;
    std::memcpy(rest.data(),std::addressof(*bones[i].mDefaultTransform),sizeof(Data));
    auto offset=epic::aimpose::relativeTo(incoming,rest);
    auto sampled=pov?camera->sample(offset,track.names[i],viewTime,cycle):
                     aiming&&pitch.weight?aiming->sample(offset,track.names[i],pitch,clock):offset;
    if(layer){
     if(track.names[i]=="body"&&mask==Overlay::upper)sampled=epic::aimpose::rebaseTorso(sampled,oldRoot,newRoot);
     else if(epic::aimpose::gaitJoint(mask,track.names[i]))
      sampled=lower.sample(sampled,track.names[i],seconds,track.gait.looping());
    }
    if(mapArm)sampled=epic::aimpose::mapArm(sampled,waist,chest,actor.getRotation().x,track.names[i]=="rightarm");
    if(pov)sampled=epic::aimpose::cameraOrigin(sampled,track.names[i]);
    incoming=epic::aimpose::onSkeleton(sampled,rest);
    if(track.start.empty())std::memcpy(std::addressof(bone),incoming.data(),sizeof(Data));
   }
   if(track.start.empty())track.last[i]=incoming;
   else{
    auto& value=track.last[i];
    value=epic::jointlink::interpolate(track.start[i],incoming,t,track.arcs[i]);
    std::memcpy(std::addressof(bone),value.data(),sizeof(Data));
   }
  }
  if(!firstDepth&&(clip.starts_with("animation.epicfight.combat.javelin_aim_")||
                   clip.starts_with("animation.epicfight.combat.javelin_throw_"))){
   std::array<Data,4> chain{};
   unsigned socket=unsigned(bones.size()),found=0;
   for(auto i:track.ids){
    auto const& name=track.names[i];
    if(name=="rightitem"){socket=i;continue;}
    unsigned j=name=="waist"?0:name=="body"?1:name=="rightarm"?2:name=="rightforearm"?3:4;
    if(j<4){chain[j]=track.last[i];found|=1u<<j;}
   }
   if(found==15&&socket<bones.size()){
    auto& value=track.last[socket];
    if(newClip)track.trident.begin(track.start.empty()?value:track.start[socket],now,
                                  track.start.empty()?0.:duration);
    value=track.trident.apply(value,chain,actor.getRotation().x,now);
    std::memcpy(std::addressof(*bones[socket].mTransform),value.data(),sizeof(Data));
   }
  }
  if(!track.start.empty()&&now==track.started&&now!=track.updated){
   static unsigned traces{};
   if(traces<12){++traces;logger().info("EPIC_JOINT_LINK clip={} bones={} clock={} duration={}",clip,track.ids.size(),clock,duration);}
  }
  track.updated=now;
  break;
 }
}
}
