// Host-side Dragon controller. Keep the native actor, flight path target,
// damage callbacks and death sequence. Resolve actors afresh on each tick.
namespace dragonfight {
using namespace epic::dragon;
using enum Move;
using Id=std::uint64_t;
using V=::Vec3;
using Cause=::SharedTypes::Legacy::ActorDamageCause;
struct Breath {
 V pos{};
 int age{};
 std::unordered_map<Id,int> victims;
};
struct Bolt {
 Id id{};
 V origin{},axis{};
 float speed{};
 int age{};
};
struct Fight {
 Brain brain;
 unsigned generation{};
 int dimension{};
 Id id{},crystal{};
 std::uint64_t tick{};
 V center{},landing{},start{},destination{},anchor{};
 bool anchored{},dying{};
 double yaw{};
 bool waypoint{},clockwise{},diving{},linked{},playing{};
 Move shown{};
 int node{},blocked{};
 std::vector<Id> victims;
 std::array<Breath,4> clouds{};
 Bolt bolt;
};
static thread_local Fight fight;
// Deliver a mouth sample to the local renderer without sharing actors
// or Molang variables between the host and client.
struct Flame { V pos{}; unsigned gen{}; int dim{}; std::uint64_t owner{},stamp{}; };
static std::mutex flameLock;
static Flame pendingFlame;
static void emitBreath(LocalPlayer& player){
 Flame cue;
 {std::lock_guard lock(flameLock);cue=std::exchange(pendingFlame,Flame{});}
 if(!cue.owner||!battle||cue.gen!=generation.load()||cue.dim!=int(player.getDimensionId())||
    !player.hasRuntimeID()||cue.owner!=player.getRuntimeID().rawID||nowMillis()-cue.stamp>150)return;
 static const HashedString fire("epicfight:breath_flame");
 player.getLevel().addParticleEffect(fire,cue.pos,*player.mMolangVariables);
}
static void exhale(ServerPlayer& p,MobPoseAssets const& data,V pos){
 auto& b=fight.brain;
 auto clip=data.catalog.find(b.clip().name);
 auto world=epic::worldsword::modelToWorld({{pos.x,pos.y,pos.z},fight.yaw});
 if(!clip||!world)return;
 auto& rig=data.rig;
 epic::rig::Sample sample;
 if(!epic::rig::evaluate(rig,data.catalog.entries()[*clip].pose,float(std::fmod(b.age*.05,b.clip().length)),sample))return;
 for(size_t i=0;i<rig.joints.size();++i){
  if(rig.joints[i].name!="Mouth_Upper")continue;
  auto point=epic::pose::transformPoint(*world,epic::pose::transformPoint(sample.model[i],{}));
  V mouth{float(point.x),float(point.y),float(point.z)};
  std::lock_guard lock(flameLock);
  pendingFlame={mouth,fight.generation,fight.dimension,std::uint64_t(p.getRuntimeID().rawID),std::uint64_t(nowMillis())};
  return;
 }
}
static float sq(V d){return d.x*d.x+d.y*d.y+d.z*d.z;}
static float flat(V d){return std::hypot(d.x,d.z);}
static V forward(double yaw){
 auto a=yaw*std::numbers::pi/180.;
 return {float(-std::sin(a)),0.f,float(std::cos(a))};
}
static double heading(V d){return std::atan2(-d.x,d.z)*180./std::numbers::pi;}
static bool controls(::Actor& a){
 if(!fight.id||fight.dying||fight.generation!=generation.load()||!enabled||!battle||!mobCombat||!undeadEnabled||
    !a.hasRuntimeID()||a.getRuntimeID().rawID!=fight.id||a.isClientSide()||!a.isAlive())return false;
 return std::uint64_t(a.getLevel().getCurrentTick().tickID)-fight.tick<=2;
}
static bool playerContact(::Actor& target,float impact){
 if(!controls(target)||fight.brain.move!=Move::link)return false;
 fight.brain.impact(impact);
 logger().info("EPIC_DRAGON shield={} meleeImpact={}",fight.brain.shield,impact);
 return true;
}
static bool bodyHit(Player& player,::ActorDamageSource const& src){
 if(!fight.id||undead.striking==fight.id||player.isClientSide()||!src.isEntitySource())return false;
 auto* a=player.getLevel().fetchEntity(src.getEntityUniqueID(),false);
 return a&&controls(*a);
}
static bool shielded(::Mob& dragon,::ActorDamageSource const& src){
 if(!controls(dragon))return false;
 auto& b=fight.brain;
 if(b.move==Move::link){
  if(armorContact&&armorContact->matches(&dragon,src)){
   b.impact(armorContact->impact);
   logger().info("EPIC_DRAGON shield={} impact={}",b.shield,armorContact->impact);
  }
  return true;
 }
 if(sitting(b.move)&&src.mCause==Cause::Projectile){
  auto* arrow=dragon.getLevel().fetchEntity(src.getDamagingEntityUniqueID(),false);
  return arrow&&arrow->getTypeName()=="minecraft:arrow";
 }
 return false;
}
static void strikeEntity(ServerPlayer& player,::Mob& dragon,::Actor& victim,float damage,bool heavy){
 if(!victim.isAlive()||victim.isCreative()||victim.isSpectator())return;
 auto key=std::uint64_t(victim.getRuntimeID().rawID);
 if(std::find(fight.victims.begin(),fight.victims.end(),key)!=fight.victims.end())return;
 fight.victims.push_back(key);
 struct Reset {
  ~Reset(){undead.striking=0;undead.blow=epic::stun::Kind::none;undead.blowImpact=0;}
 } reset;
 undead.striking=fight.id;undead.guarded=false;undead.blowImpact=8;
 undead.blow=heavy?epic::stun::Kind::knockdown:epic::stun::Kind::shortHit;
 ShieldContact shield(player,dragon,&victim==&player&&controlsShield(player));
 auto box=actorBounds(victim);
 auto id=victim.getRuntimeID();
 auto result=epic::targetedsword::attackContact(victim,[&]{return player.getLevel().getRuntimeEntity(id,false);},[&]{
  ::ActorDamageByActorSource src(dragon,Cause::EntityAttack);
  ::HurtParameters args{};args.mIgnition=false;args.mKnockback=false;args.mExtraKnockbackPower=0;
  return victim.hurt(src,damage,args);
 });
 if(box&&strike(fight.brain.move)&&epic::impact::damagingContact(bool(result),shield.accepted,undead.guarded))
  impacts::submit({epic::impact::Kind::blunt,*box,fight.yaw,std::uint64_t(player.getRuntimeID().rawID),
                   fight.dimension,fight.generation,nowMillis(),true,0});
 logger().info("EPIC_DRAGON contact={} target={} age={} accepted={} blocked={}",fight.brain.clip().name,key,
               fight.brain.age,bool(result),shield.accepted||undead.guarded);
}
static void action(ServerPlayer& player,::Mob& dragon,MobPoseAssets const& data,V position,V dir){
 auto& f=fight;auto& b=f.brain;
 auto name=b.clip().name;
 auto index=data.catalog.find(name);
 if(!index)return;
 auto& pose=data.catalog.entries()[*index].pose;
 auto& rig=data.rig;
 double end=b.time(),begin=std::max(0.,end-.05);
 auto prev=epic::rig::attackTravel(rig,pose,float(begin));
 auto next=epic::rig::attackTravel(rig,pose,float(end));
 auto after=position;
 if(next&&prev)after+=dir*float(*next-*prev);
 if(b.move==jump){
  double diff=std::remainder(heading(player.getFeetPos()-position)-f.yaw,360.);
  f.yaw+=std::clamp(diff,-6.,6.);
 }
 if(sq(after-position)>1.e-9f)dragon.move(after-position);
 if(!strike(b.move))return;
 auto phase=attacks[unsigned(b.move)-unsigned(slam)];
 if(end<=phase.preDelay+1.e-7||begin>=phase.contact-1.e-7)return;
 epic::rig::Sample sample;epic::sweep::Samples boxes;
 if(!epic::sweep::collect(rig,pose,0,phase,begin,end,1.,0,[&](float,double fraction){
  auto p=position+(after-position)*float(fraction);
  return epic::worldsword::modelToWorld({{p.x,p.y,p.z},f.yaw});
 },sample,boxes))return;
 auto& region=dragon.getDimension().getBlockSourceFromMainChunkSource();
 V half{14,10,14};
 std::vector<Id> ids;
 for(::Actor* a:region.fetchEntities(&dragon,AABB(after-half,after+half),true,false)){
  if(!a||a==&dragon||!a->hasRuntimeID()||!a->isAlive()||(!a->isPlayer()&&!a->hasCategory(ActorCategory::Mob)))continue;
  auto hit=actorBounds(*a);
  if(hit&&epic::targetedsword::overlaps(boxes,*hit))ids.push_back(a->getRuntimeID().rawID);
 }
 for(auto id:ids)if(auto* a=player.getLevel().getRuntimeEntity(::ActorRuntimeID{id},false))
  strikeEntity(player,dragon,*a,10,b.move==slam||b.move==charge);
}
static void endCrystal(ServerPlayer& p,bool detonate){
 auto& f=fight;
 if(!f.crystal)return;
 auto* c=p.getLevel().getRuntimeEntity(::ActorRuntimeID{f.crystal},false);
 f.crystal=0;
 if(!c||!c->isType(ActorType::EnderCrystal))return;
 c->mInvulnerable=f.linked;
 if(detonate){
  auto where=c->getFeetPos();
  auto& region=c->getDimension().getBlockSourceFromMainChunkSource();
  p.getLevel().explode(region,nullptr,where,6.f,false,true,std::numeric_limits<float>::max(),false);
 }
}
static void separate(ServerPlayer& player,::EnderDragon& dragon,V pos,double yaw){
 auto center=pos+forward(yaw)*.5f;
 auto& region=dragon.getDimension().getBlockSourceFromMainChunkSource();
 AABB body(center-V{2.5f,0,2.5f},center+V{2.5f,3,2.5f});
 for(::Actor* a:region.fetchEntities(&dragon,body,true,false)){
  if(!a||a==&dragon||!a->isAlive()||a->isSpectator()||a->getVehicle()||
     (!a->isPlayer()&&!a->hasCategory(ActorCategory::Mob)))continue;
  auto k=a->getFeetPos()-pos;
  float push=float(separation(k.x,k.z));
  if(push<=0)continue;
  auto& v=*a->mBuiltInComponents->mStateVectorComponent->mPosDelta;
  v+=V{k.x*push,0,k.z*push};
  if(a==&player)sendDefenderMotion(player,v);
 }
}
static void tickBolt(ServerPlayer& player,Bolt& bolt){
 if(!bolt.id)return;
 auto* a=player.getLevel().getRuntimeEntity(::ActorRuntimeID{bolt.id},false);
 if(!a||!a->isType(ActorType::DragonFireball)||!a->isAlive()){bolt={};return;}
 auto moved=a->getPosition()-bolt.origin;
 auto travel=moved.x*bolt.axis.x+moved.y*bolt.axis.y+moved.z*bolt.axis.z;
 if(++bolt.age==2||bolt.age==10||bolt.age==15)
  logger().info("EPIC_DRAGON shot tick={} along={:.3f} lateral={:.3f}",bolt.age,travel,
    std::sqrt(std::max(0.f,sq(moved)-travel*travel)));
 bolt.speed=accelerate(bolt.speed,a->isInWater());
 *a->mBuiltInComponents->mStateVectorComponent->mPosDelta=bolt.axis*bolt.speed;
}
static void advance(ServerPlayer& player,::EnderDragon& dragon,MobPoseAssets const& assets){
 auto& f=fight;auto& b=f.brain;
 auto& level=player.getLevel();auto& random=level.getRandom();
 auto& region=dragon.getDimension().getBlockSourceFromMainChunkSource();
 auto surface=[&](int x,int z){return V{float(x),float(region.getHeightmapPos(BlockPos(x,0,z)).y),float(z)};};
 // The native flight step moves the multipart AABB even while sitting.
 // Reconcile that step against the last authoritative action position.
 auto pos=dragon.getFeetPos();
 if(f.anchored&&dragon.isAlive()){
  auto delta=f.anchor-pos;
  if(sq(delta)<16)dragon.move(delta);
  pos=dragon.getFeetPos();
 }
 auto target=player.getFeetPos(),d=target-pos;
 tickBolt(player,f.bolt);
 if(sitting(b.move))separate(player,dragon,pos,f.yaw);
 auto distance=std::sqrt(sq(d));
 auto relative=target-f.center;
 bool valid=player.isAlive()&&!player.isSpectator()&&!player.isCreative();
 bool arena=valid&&inside(relative.x,relative.y,relative.z);
 int count=std::max(0,int(dragon.mEnderCrystalsAlive));
 if(!count&&b.move!=death){
  for(auto* e:level.getRuntimeActorList())
   if(e&&e->isType(ActorType::EnderCrystal)&&e->isAlive()&&int(e->getDimensionId())==f.dimension&&flat(e->getFeetPos()-f.center)<100)++count;
 }
 auto& velocity=*dragon.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 auto enter=[&](Move next){b.enter(next);f.start=pos;f.waypoint=false;};
 auto steer=[&](V goal){
  if(flat(goal)>.001)f.yaw+=std::clamp(std::remainder(heading(goal)-f.yaw,360.),-6.,6.);
 };
 if(!dragon.isAlive()||dragon.getHealth()<=0){
  if(b.move!=death){endCrystal(player,false);enter(death);}
 }
 b.tick();
 if(f.crystal&&b.move!=Move::link)endCrystal(player,true);
 if(b.move==fly){
  if(!f.waypoint||sq(pos-f.destination)<100||sq(pos-f.destination)>22500){
   if(f.waypoint&&valid&&distance<100){
    if(dive(b.airstrikeDone,random.nextFloat(),count)){
     b.airstrikeDone=arena;f.diving=true;f.start=pos;
    }else if(arena){
     std::array options{surface(-3,-11),surface(17,0),surface(0,17)};
     f.landing=*std::max_element(options.begin(),options.end(),[&](V a,V z){return sq(a-pos)<sq(z-pos);});
     enter(approach);
    }
   }
   if(!f.diving&&b.move==fly){
    if(random.nextInt(8)==0){f.clockwise=!f.clockwise;f.node+=6;}
    f.node=(f.node+(f.clockwise?1:11))%12;
    auto v=forward(f.node*30.);
    f.destination=surface(int(v.x*60),int(v.z*60));
    f.destination.y=std::max(73.f,f.destination.y+5)+20.f*random.nextFloat();
    f.waypoint=true;
   }
  }
  if(f.diving&&sq(target+V{0,12,0}-pos)<900)enter(airstrike);
 }
 if((b.move==fly&&f.diving)||b.move==airstrike){
  if(!valid||flat(pos-f.start)>=flat(target-f.start)){
   f.diving=false;enter(fly);
  }else{
   f.destination=target+V{0,12,0};
   if(b.move==airstrike)exhale(player,assets,pos);
   if(b.move==airstrike&&f.tick%5==0){
    auto origin=pos+forward(f.yaw)*4.5f;
    f.clouds[(f.tick/5)%4]={origin,1,{}};
   }
  }
 }
 // AreaEffectBreath moves down each tick and has its own re-hit timer.
 for(auto& cloud:f.clouds){
  if(!cloud.age)continue;
  cloud.pos.y-=1;
  if(cloud.age>=15){cloud={};continue;}
  float radius=.5f+.2f*cloud.age;
  V box{radius,radius,radius};
  std::vector<Id> hits;
  for(::Actor* a:region.fetchEntities(&dragon,AABB(cloud.pos-V{radius,0,radius},cloud.pos+box+V{0,radius,0}),true,false)){
   if(!a||a==&dragon||!a->hasRuntimeID()||!a->isAlive()||a->isCreative()||a->isSpectator()||
      (!a->isPlayer()&&!a->hasCategory(ActorCategory::Mob))||flat(a->getFeetPos()-cloud.pos)>radius)continue;
   auto key=std::uint64_t(a->getRuntimeID().rawID);
   if(cloud.victims[key]>cloud.age)continue;
   hits.push_back(key);cloud.victims[key]=cloud.age+3;
  }
  for(auto key:hits)if(auto* a=level.getRuntimeEntity(::ActorRuntimeID{key},false)){
   ::ActorDamageByActorSource source(dragon,Cause::Magic);
   ::HurtParameters args{};args.mIgnition=false;args.mKnockback=false;
   a->mInvulnerableTime=0;
   undead.blow=epic::stun::Kind::shortHit;undead.blowImpact=2;undead.striking=f.id;
   a->hurt(source,3.f,args);
   undead.blow=epic::stun::Kind::none;undead.blowImpact=0;undead.striking=0;
  }
  ++cloud.age;
 }
 if(b.move==approach){
  f.destination=f.landing+V{0,10,0};
  auto offset=f.landing-pos;
  if(flat(offset)<20&&std::abs(offset.y)<14&&std::abs(std::remainder(heading(offset)-f.yaw,360.))<18.194)enter(land);
 }
 if(b.move==fly||b.move==approach||b.move==airstrike){
  steer(f.destination-pos);
  dragon.mTargetPos=f.destination;
 }else if(b.move!=death){
  velocity=V{0,0,0};
  dragon.mTargetPos=pos;
  if(b.move==land||b.move==takeoff){
   auto goal=b.move==land?f.landing:f.start+V{0,9.25f,0};
   auto t=std::clamp(float(b.time()/(b.move==land?1.35:1.45)),0.f,1.f);
   dragon.move(f.start+(goal-f.start)*t-pos);
   if(b.move==land&&b.event(1.1)){
    groundImpact(player,{goal.x,goal.y,goal.z},3.,false,true);
    auto sep=target-goal;
    if(std::abs(sep.x)<5&&std::abs(sep.z)<5&&sep.y<8&&sep.y>=-2)strikeEntity(player,dragon,player,6,true);
   }
   if(b.passed(b.clip().length))enter(b.move==land?idle:fly);
  }else if(b.move==idle||b.move==walk){
   if(!arena||distance>60)enter(takeoff);
   else{
    double angle=std::abs(std::remainder(heading(d)-f.yaw,360.));
    auto full=std::acos(std::clamp(std::cos(angle*std::numbers::pi/180.)*flat(d)/std::max(.001f,distance),-1.,1.))*180./std::numbers::pi;
    auto choice=b.choose({distance,full,angle,preciseHealth(dragon)/std::max(1,dragon.getMaxHealth()),count},
                         random.nextFloat(),random.nextFloat());
    if(choice==5){
     float nearest=std::numeric_limits<float>::max();::Actor* crystal=nullptr;
     for(auto* a:level.getRuntimeActorList()){
      if(!a||!a->hasRuntimeID()||!a->isAlive()||!a->isType(ActorType::EnderCrystal)||int(a->getDimensionId())!=f.dimension)continue;
      auto dist=sq(a->getFeetPos()-pos);
      if(dist<nearest){nearest=dist;crystal=a;}
     }
     if(!crystal)choice=-1;
     else{
      f.crystal=crystal->getRuntimeID().rawID;f.linked=bool(crystal->mInvulnerable);
      crystal->mInvulnerable=true;dragon.mNearestCrystal=crystal->getOrCreateUniqueID();
     }
    }
    if(choice>=0){f.start=pos;b.begin(choice,1);}
    else{
     if(b.move!=walk)enter(walk);
     steer(d);
     auto before=dragon.getFeetPos();
     dragon.move(forward(f.yaw)*.25f);
     if(flat(dragon.getFeetPos()-before)<.01f){if(++f.blocked>=60)enter(takeoff);}else f.blocked=0;
    }
   }
  }else if(b.move==Move::link){
   if(b.absorb>0){
    auto maximum=float(dragon.getMaxHealth());
    auto hp=b.event(7.)?maximum:std::min(maximum,preciseHealth(dragon)+.5f);
    dragon.getAttributes()->setCurrentValue(::SharedAttributes::HEALTH(),hp);
   }
   if(b.event(7.)){endCrystal(player,true);enter(idle);}
  }else if(b.move==stagger){if(b.passed(3.95))enter(rise);}
  else if(b.move==rise){if(b.passed(1.6))enter(takeoff);}
  else if(b.move==prepare){if(b.passed(.3))enter(jump);}
  else if(b.move==jump){action(player,dragon,assets,pos,forward(f.yaw));if(b.passed(1.))enter(settle);}
  else if(b.move==fireball){
   if(b.event(.65)&&valid){
    // Animations.lambda$build$290 chooses the launch point from the
    // target vector. Dragon rotation in Bedrock points away from its head.
    auto radial=d*(8.f/std::max(.001f,distance));
    auto from=pos+V{radial.x,2.f,radial.z};
    auto aim=player.getEyePos()-V{0,.5f,0}-from;
    auto axis=aim*(1.f/std::max(.001f,std::sqrt(sq(aim))));
    ::ActorDefinitionIdentifier type("minecraft:dragon_fireball");
    auto* shot=level.getSpawner().spawnProjectile(region,type,&dragon,from,axis);
    if(shot&&shot->hasRuntimeID()){
     f.bolt={shot->getRuntimeID().rawID,from,axis,.1f,0};
     *shot->mBuiltInComponents->mStateVectorComponent->mPosDelta=axis*.1f;
    }
    logger().info("EPIC_DRAGON fireball={} offset={:.2f},{:.2f},{:.2f} aim={:.2f},{:.2f},{:.2f}",
      shot!=nullptr,aim.x,aim.y,aim.z,axis.x,axis.y,axis.z);
   }
   if(b.passed(b.clip().length))enter(idle);
  }else if(strike(b.move)){
   // LivingEntityPatch.getYRotLimit applies until TURNING_LOCKED.
   if(b.time()<attacks[unsigned(b.move)-unsigned(slam)].antic&&flat(d)>.001f)
    f.yaw+=std::clamp(std::remainder(heading(d)-f.yaw,360.),-20.,20.);
   action(player,dragon,assets,pos,forward(f.yaw));
   if((b.move==slam&&b.event(.65))||(b.move==charge&&b.event(1.2))){
    auto tip=dragon.getFeetPos()+forward(f.yaw)*(b.move==slam?4.f:0.f);
    groundImpact(player,{tip.x,tip.y,tip.z},3.,false,true);
   }
   if(b.move==charge&&b.passed(1.85))enter(recover);
   else if(!b.chain(distance,random.nextFloat())&&b.passed(b.clip().length))enter(idle);
  }else if(b.passed(b.clip().length))enter(idle);
 }
 f.anchored=sitting(b.move)||b.move==land||b.move==takeoff;
 if(f.anchored){
  auto foot=dragon.getFeetPos();
  if(sitting(b.move)){
   // Follow solid terrain one step at a time. Ignore pillars and the
   // exit portal overhead when resolving the ground under the body.
   auto floor=surface(int(std::floor(foot.x)),int(std::floor(foot.z))).y;
   if(floor>=foot.y-2&&floor<=foot.y+1.01f)
    dragon.move(V{0,std::clamp(floor-foot.y,-1.f,1.f),0});
  }
  f.anchor=dragon.getFeetPos();
  dragon.mTargetPos=dragon.getPosition();
 }
 if(b.move!=death){
  auto rotation=std::remainder(f.yaw+180.,360.);
  dragon.setRotationWrapped({0.f,float(rotation)});
  dragon.setYBodyRotation(float(rotation));dragon.setYHeadRot(float(rotation));
 }
 if(!f.playing||f.shown!=b.move){
  f.victims.clear();
  if(b.move!=death)dragon.setSitting(sitting(b.move));
  f.playing=playReaction(player,dragon,b.clip().name,float(b.clip().link),0,true,strike(b.move));
  f.shown=b.move;
  logger().info("EPIC_DRAGON action={} packet={} pos={:.2f},{:.2f},{:.2f} distance={:.2f} crystals={} hp={} invulnerable={}",
    b.clip().name,f.playing,pos.x,pos.y,pos.z,distance,count,preciseHealth(dragon),bool(dragon.mInvulnerable));
 }
}
static void tick(ServerPlayer& player,unsigned gen){
 auto data=renderAssets.load();auto& f=fight;
 auto dim=int(player.getDimensionId());
 if(f.generation!=gen||f.dimension!=dim)f={};
 if(!enabled||!mobCombat||!undeadEnabled||!battle||!hostSwordEnabled||!resourcePlayback||!data||
    !data->dragonReady||!activeWorld()){
  if(f.id){endCrystal(player,false);f={};}
  return;
 }
 auto& level=player.getLevel();
 auto now=std::uint64_t(level.getCurrentTick().tickID);
 if(f.id&&f.tick==now)return;
 auto* a=f.id?level.getRuntimeEntity(::ActorRuntimeID{f.id},false):nullptr;
 if(!a||!a->isType(ActorType::Dragon)){
  if(f.id){endCrystal(player,false);f={};}
  if(dim!=2||now%10)return;
  for(auto* candidate:level.getRuntimeActorList()){
   if(candidate&&candidate->hasRuntimeID()&&candidate->isType(ActorType::Dragon)&&int(candidate->getDimensionId())==dim){
    a=candidate;break;
   }
  }
  if(!a||!a->isType(ActorType::Dragon))return;
  f.id=a->getRuntimeID().rawID;f.generation=gen;f.dimension=dim;
  f.yaw=a->getRotation().y+180.;
  auto& region=a->getDimension().getBlockSourceFromMainChunkSource();
  f.center=V{0,float(region.getHeightmapPos(BlockPos(0,0,0)).y),0};
 }
 f.tick=now;
 // Bedrock queues a final flight at lethal damage before isAlive turns
 // false. PhaseManagerPatch explicitly allows DYING to pre-empt combat.
 if(!f.dying&&a->isAlive()){
  auto goals=a->getEntityContext().tryGetComponent<::GoalSelectorComponent>();
  if(goals)for(auto& [id,entry]:*goals->mGoalMap){
   if(!entry.mGoal)continue;
   auto const& name=*entry.mGoal->mName;
   if(f.brain.age==0&&!f.playing&&mobDiagnostics)logger().info("EPIC_DRAGON goal={}",name);
   if(name!="minecraft:behavior.dragondeath"&&name!="minecraft:behavior.dragon_death")continue;
   if(entry.mGoal->canUse()){
    f.dying=true;
    endCrystal(player,false);
    logger().info("EPIC_DRAGON native death flight hp={}",preciseHealth(*a));
    break;
   }
  }
 }
 if(f.dying&&a->isAlive())return;
 advance(player,static_cast<::EnderDragon&>(*a),data->dragon);
}
} // namespace dragonfight
