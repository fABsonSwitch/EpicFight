// Host simulation for the Wither. IDs are resolved again after each call
// which can cause death, removal, or a change in the level's actor list.
namespace witherfight {
using namespace epic::wither;
using enum Move;
using V=::Vec3;
using Id=std::uint64_t;
using Cause=::SharedTypes::Legacy::ActorDamageCause;
using Sound=::SharedTypes::Legacy::LevelSoundEvent;
struct Action {
 Brain brain;
 double yaw{};
 std::vector<Id> victims;
 V rushAxis{};
 bool playing{};
 Move shown{};
};
struct Clone {Id id{};Action action;};
struct Minion {Id id{};int age{};};
struct Head {Id target{};int delay{},idleChecks{};};
struct Fight {
 Id id{},tick{},target{},blocker{};
 unsigned gen{};
 int dim{},age{};
 bool started{},cleanup{},returning{};
 Action main;
 std::array<Head,2> heads{};
 std::array<Id,3> laserTargets{};
 std::array<std::optional<V>,3> endpoints{};
 std::vector<Clone> clones;
 std::vector<Minion> minions;
};
static thread_local std::unordered_map<Id,Fight> fights;
static thread_local unsigned epoch{};
static thread_local int dimension{};
static thread_local Id lastScan{};

static float sq(V d){return d.x*d.x+d.y*d.y+d.z*d.z;}
static float length(V d){return std::sqrt(sq(d));}
static V unit(V d){return d*(1.f/std::max(1.e-6f,length(d)));}
static V forward(double yaw){
 auto a=yaw*std::numbers::pi/180.;
 return {float(-std::sin(a)),0.f,float(std::cos(a))};
}
static double heading(V d){return std::atan2(-d.x,d.z)*180./std::numbers::pi;}
static V head(V feet,double yaw,int i){
 if(!i)return feet+V{0,3,0};
 return feet+V{0,2.2f,0}+forward(yaw-90.)*(i==1?1.3f:-1.3f);
}
static ::Actor* find(::Level& level,Id id){
 return id?level.getRuntimeEntity(::ActorRuntimeID{id},false):nullptr;
}
static bool controls(::Actor& a){
 if(fights.empty()||!enabled||!battle||!mobCombat||!undeadEnabled||!hostSwordEnabled||
    epoch!=generation.load()||a.isClientSide()||!a.hasRuntimeID()||!a.isAlive())return false;
 auto it=fights.find(a.getRuntimeID().rawID);
 return it!=fights.end()&&it->second.started&&it->second.main.brain.move!=death&&
  Id(a.getLevel().getCurrentTick().tickID)-it->second.tick<=2;
}
static bool bodyHit(Player& player,::ActorDamageSource const& src){
 if(player.isClientSide()||fights.empty()||!src.isEntitySource())return false;
 auto* a=player.getLevel().fetchEntity(src.getEntityUniqueID(),false);
 return a&&controls(*a)&&undead.striking!=a->getRuntimeID().rawID;
}
static bool shielded(::Mob& mob,::ActorDamageSource const& src){
 if(fights.empty()||mob.isClientSide()||src.mCause==Cause::Override||src.mCause==Cause::Void)return false;
 if(mob.isType(ActorType::WitherSkeleton)&&src.isEntitySource()&&mob.hasTag("epicfight.wither_minion")){
  auto* owner=mob.getLevel().fetchEntity(src.getEntityUniqueID(),false);
  if(!owner||!controls(*owner))return false;
  auto const& list=fights.at(owner->getRuntimeID().rawID).minions;
  return std::any_of(list.begin(),list.end(),[&](auto const& m){return m.id==mob.getRuntimeID().rawID;});
 }
 if(!mob.isType(ActorType::WitherBoss)||!controls(mob))return false;
 auto& b=fights.at(mob.getRuntimeID().rawID).main.brain;
 if(b.move==ward||b.move==ghost)return true;
 if((b.move==rush||b.move==blocked||b.armor)&&src.mCause==Cause::Projectile){
  auto* arrow=mob.getLevel().fetchEntity(src.getDamagingEntityUniqueID(),false);
  if(arrow&&(arrow->getTypeName()=="minecraft:arrow"||arrow->isType(::ActorType::Trident)))return true;
 }
 return false;
}
static bool eligible(::Actor const* a){
 return a&&a->hasRuntimeID()&&a->isAlive()&&!a->isCreative()&&!a->isSpectator()&&
  (a->isPlayer()||a->hasCategory(ActorCategory::Mob))&&!a->hasCategory(ActorCategory::Undead)&&
  !a->isType(ActorType::WitherBoss)&&a->getTypeName()!="epicfight:wither_ghost";
}
static std::vector<Id> nearby(::Mob& boss,float radius,float height,bool sight){
 auto p=boss.getFeetPos();
 auto& region=boss.getDimension().getBlockSourceFromMainChunkSource();
 V size{radius,height,radius};
 std::vector<Id> out;
 for(::Actor* a:region.fetchEntities(&boss,AABB(p-size,p+size+V{0,3.5f,0}),true,false)){
  if(a==&boss||!eligible(a)||!boss.canAttack(*a))continue;
  if(sight&&!boss.canSee(a->getHeadPos(),::ShapeType::Collision))continue;
  out.push_back(a->getRuntimeID().rawID);
 }
 return out;
}
static ::Actor* acquire(Fight& f,::Mob& boss){
 auto& level=boss.getLevel();
 auto valid=[&](::Actor* a){
  return eligible(a)&&int(a->getDimensionId())==f.dim&&sq(a->getFeetPos()-boss.getFeetPos())<=1600&&boss.canAttack(*a);
 };
 auto* target=level.fetchEntity(*boss.mTargetId,false);
 if(valid(target)){f.target=target->getRuntimeID().rawID;return target;}
 target=find(level,f.target);
 if(valid(target))return target;
 f.target=0;
 if(f.age%10!=1)return nullptr;
 float best=1600;
 for(auto id:nearby(boss,40,16,true)){
  auto* a=find(level,id);
  if(!a)continue;
  auto dist=sq(a->getFeetPos()-boss.getFeetPos());
  if(dist<best){best=dist;f.target=id;}
 }
 target=find(level,f.target);
 if(target)boss.setTarget(target);
 return target;
}
static bool skullImpact(::Actor& skull,::HitResult const& hit){
 if(fights.empty()||skull.isClientSide()||
    (!skull.isType(ActorType::WitherSkull)&&!skull.isType(ActorType::WitherSkullDangerous)))return false;
 auto& level=skull.getLevel();
 auto* owner=level.fetchEntity(skull.getOwnerId(),false);
 if(!owner||!controls(*owner))return false;
 if(hit.mType==HitResultType::Entity){
  auto* entity=hit.getEntity();
  return entity&&entity->hasTag("epicfight.wither_minion");
 }
 // WitherSkullPatch only rolls reinforcements on terrain impact.
 if(hit.mType!=HitResultType::Tile||level.getRandom().nextFloat()>=.2f||int(level.getDifficulty())==0)return false;
 auto& f=fights.at(owner->getRuntimeID().rawID);
 auto& region=skull.getDimension().getBlockSourceFromMainChunkSource();
 auto p=skull.getPosition()+V{0,.1f,0};
 auto x=int(std::floor(hit.mPos.x)),y=int(std::floor(hit.mPos.y)),z=int(std::floor(hit.mPos.z));
 if(!region.isSolidBlockingBlock(x,y-1,z))return false;
 ::AABB probe(p-V{.35f,0,.35f},p+V{.35f,2.4f,.35f});
 std::vector<::AABB> blocks;
 region.fetchAABBs(blocks,probe,false);
 if(region.containsAnyLiquid(probe)||std::any_of(blocks.begin(),blocks.end(),[&](auto const& b){return probe.intersects(b);}))return false;
 ::ActorDefinitionIdentifier type("minecraft:wither_skeleton");
 auto* mob=level.getSpawner().spawnMob(region,type,owner,p,false,false,false);
 if(!mob||!mob->hasRuntimeID())return false;
 mob->addTag("epicfight.wither_minion");
 mob->setRotationWrapped({0.f,skull.getRotation().y-180.f});
 if(auto* target=find(level,f.target))mob->setTarget(target);
 f.minions.push_back({mob->getRuntimeID().rawID});
 logger().info("EPIC_WITHER minion={} owner={}",mob->getRuntimeID().rawID,f.id);
 return false;
}
static void minionTick(Fight& f,ServerPlayer& player,bool dying){
 auto& level=player.getLevel();
 std::erase_if(f.minions,[&](Minion& m){
  auto* a=find(level,m.id);
  if(!a||!a->isAlive()||!a->isType(ActorType::WitherSkeleton))return true;
  if(dying){a->kill();return true;}
  if(!m.age)playReaction(player,*a,"wither_skeleton/special_spawn",0.f);
  if(minionDecay(++m.age)){
   float hp=preciseHealth(*a);
   if(hp<=1){a->kill();return true;}
   (void)a->getAttributes()->setCurrentValue(::SharedAttributes::HEALTH(),hp-1);
  }
  return false;
 });
}
static void shoot(::Mob& boss,V from,V to,bool blue){
 auto& level=boss.getLevel();
 auto& region=boss.getDimension().getBlockSourceFromMainChunkSource();
 auto axis=unit(to-from);
 ::ActorDefinitionIdentifier type(blue?"minecraft:wither_skull_dangerous":"minecraft:wither_skull");
 auto* shot=level.getSpawner().spawnProjectile(region,type,&boss,from,axis);
 if(!shot)return;
 boss.playSound(region,Sound::Shoot,from,-1);
 if(mobDiagnostics)logger().info("EPIC_WITHER skull={} blue={}",shot->getTypeName(),blue);
}
static void heads(Fight& f,::WitherBoss& boss){
 auto& level=boss.getLevel();auto& rng=level.getRandom();
 auto pos=boss.getFeetPos();
 for(int i=0;i<2;++i){
  auto& h=f.heads[i];
  if(--h.delay>0)continue;
  bool busy=f.main.brain.move!=idle;
  h.delay=busy?30:10+rng.nextInt(10);
  auto from=head(pos,f.main.yaw,i+1);
  if(!busy&&int(level.getDifficulty())>=2&&h.idleChecks++>15){
   shoot(boss,from,pos+V{20.f*rng.nextFloat()-10,10.f*rng.nextFloat()-5,20.f*rng.nextFloat()-10},true);
   h.idleChecks=0;
  }
  if(!h.target){
   auto possible=nearby(boss,20,8,true);
   if(!possible.empty())h.target=possible[rng.nextInt(int(possible.size()))];
   continue;
  }
  auto* t=find(level,h.target);
  if(!eligible(t)||sq(t->getFeetPos()-pos)>900||!boss.canSee(t->getHeadPos(),::ShapeType::Collision)){
   h.target=0;continue;
  }
  if(!busy){
   shoot(boss,from,t->getEyePos(),false);
   h.delay=40+rng.nextInt(20);h.idleChecks=0;
  }
 }
}
static bool hit(ServerPlayer& player,::Mob& source,::Actor& victim,Action const& action,bool retry){
 auto& b=action.brain;
 struct Reset {
  ~Reset(){
   undead.striking=0;undead.blow=epic::stun::Kind::none;undead.blowImpact=0;
   undead.defenderImpulse.reset();undead.guarded=false;
  }
 } reset;
 undead.striking=source.getRuntimeID().rawID;
 undead.guarded=false;
 undead.blowImpact=retry?4.f:3.f;
 undead.blow=b.move==swirl?epic::stun::Kind::shortHit:epic::stun::Kind::knockdown;
 ShieldContact shield(player,source,&victim==&player&&controlsShield(player));
 auto box=actorBounds(victim);
 auto id=victim.getRuntimeID();
 auto result=epic::targetedsword::attackContact(victim,[&]{return player.getLevel().getRuntimeEntity(id,false);},[&]{
  ArmorContact contact{&victim,source.getOrCreateUniqueID(),std::nullopt,0};
  contact.impact=undead.blowImpact;
  ArmorScope scope(contact);
  ::ActorDamageByActorSource src(source,Cause::EntityAttack);
  ::HurtParameters args{};args.mIgnition=false;args.mKnockback=false;args.mExtraKnockbackPower=0;
  return victim.hurt(src,retry?4.f:float(damage(b.move)),args);
 });
 if(box&&epic::impact::damagingContact(bool(result),shield.accepted,undead.guarded))
  impacts::submit({epic::impact::Kind::blunt,*box,action.yaw,std::uint64_t(player.getRuntimeID().rawID),
                   int(source.getDimensionId()),generation.load(),nowMillis(),true,0});
 if(mobDiagnostics)logger().info("EPIC_WITHER contact={} source={} target={} age={} accepted={} blocked={}",
   b.clip().name,source.getRuntimeID().rawID,id.rawID,b.age,bool(result),shield.accepted||undead.guarded);
 return shield.accepted||undead.guarded;
}
static void guard(Fight& f,::Mob& boss,Id id){
 auto* defender=find(boss.getLevel(),id);
 if(!defender||!defender->isAlive())return;
 f.blocker=id;f.main.brain.block();
 auto front=defender->getViewVector(1.f);
 boss.teleport(defender->getFeetPos()+V{front.x,0,front.z},boss.getDimensionId());
 f.main.yaw=heading(defender->getFeetPos()-boss.getFeetPos());
}
static bool griefing(::GameRules const& rules){
 for(auto const& entry:*rules.mGameRules){
  auto const& name=*entry.mName;
  if(name!="mobgriefing"&&name!="mobGriefing"&&name!="minecraft:mob_griefing"&&name!="mob_griefing")continue;
  if(auto value=std::get_if<bool>(&*entry.mValue))return *value;
 }
 return false;
}
static void attack(Fight& f,ServerPlayer& player,::Mob& source,MobPoseAssets const& data,Action& action){
 auto& b=action.brain;
 auto index=data.catalog.find(b.clip().name);
 if(!index)return;
 auto const& pose=data.catalog.entries()[*index].pose;
 auto const& rig=data.rig;
 double end=b.time(),begin=std::max(0.,end-.05);
 if(end<=0)return;
 auto prev=epic::rig::attackTravel(rig,pose,float(begin)),next=epic::rig::attackTravel(rig,pose,float(end));
 auto from=source.getFeetPos();
 auto dir=b.move==rush?action.rushAxis:forward(action.yaw);
 bool real=&action==&f.main;
 if(prev&&next&&std::abs(*next-*prev)>1.e-6){
  auto step=dir*float(*next-*prev);
  source.move(step);
 }
 auto to=source.getFeetPos();
 auto phase=attacks[unsigned(b.move)-unsigned(rush)];
 if(end<=phase.preDelay+1.e-7||begin>=phase.contact-1.e-7)return;
 auto& region=source.getDimension().getBlockSourceFromMainChunkSource();
 if(real&&b.move==rush&&griefing(source.getLevel().getGameRules())){
  auto& boss=static_cast<::WitherBoss&>(source);
  auto p=V{std::floor(to.x),std::floor(to.y),std::floor(to.z)};
  boss._destroyBlocks(source.getLevel(),AABB(p-V{1,0,1},p+V{1.99f,3.99f,1.99f}),region,0,
                      ::WitherBoss::WitherAttackType::Charge);
 }
 epic::rig::Sample sample;epic::sweep::Samples boxes;
 if(!epic::sweep::collect(rig,pose,0,phase,begin,end,1.,0,[&](float,double fraction){
  auto p=from+(to-from)*float(fraction);
  return epic::worldsword::modelToWorld({{p.x,p.y,p.z},action.yaw});
 },sample,boxes))return;
 V half{12,10,12};
 std::vector<std::pair<float,Id>> ids;
 for(::Actor* a:region.fetchEntities(&source,AABB(to-half,to+half),true,false)){
  if(!eligible(a)||a==&source)continue;
  auto id=Id(a->getRuntimeID().rawID);
  if(std::find(action.victims.begin(),action.victims.end(),id)!=action.victims.end())continue;
  auto bounds=actorBounds(*a);
  if(bounds&&epic::targetedsword::overlaps(boxes,*bounds))ids.emplace_back(sq(a->getFeetPos()-from),id);
 }
 std::sort(ids.begin(),ids.end());
 for(auto [dist,id]:ids){
  if(action.victims.size()>=maxHits(b.move))break;
  auto* a=find(source.getLevel(),id);
  if(!eligible(a))continue;
  action.victims.push_back(id);
  if(hit(player,source,*a,action,false)&&real&&b.move==rush){guard(f,source,id);break;}
 }
}
static void fireLaser(Fight& f,::Mob& boss){
 auto& b=f.main.brain;
 auto& level=boss.getLevel();
 if(b.event(.7)){
  for(int i=0;i<3;++i){
   auto* target=find(level,f.laserTargets[i]);
   if(!eligible(target))continue;
   if(auto box=actorBounds(*target)){
    auto c=box->center;f.endpoints[i]=V{float(c.x),float(c.y),float(c.z)};
   }
  }
 }
 if(b.event(2.3))f.endpoints={};
 if(!b.event(.9))return;
 auto& region=boss.getDimension().getBlockSourceFromMainChunkSource();
 std::vector<Id> victims;
 for(int i=0;i<3;++i){
  if(!f.endpoints[i])continue;
  auto from=head(boss.getFeetPos(),f.main.yaw,i);
  auto to=from+unit(*f.endpoints[i]-from)*200.f;
  auto clip=region.clip(from,to,false,::ShapeType::Collision,416,false,false,&boss,
    [](::BlockSource const&,::Block const&,bool){return true;},false);
  if(clip.mType==HitResultType::Tile)to=clip.mPos;
  auto ray=beam({from.x,from.y,from.z},{to.x,to.y,to.z});
  if(!ray)continue;
  laserEffect(from,to,f.gen,f.dim,true);
  for(auto* a:level.getRuntimeActorList()){
   if(!eligible(a)||int(a->getDimensionId())!=f.dim)continue;
   auto id=Id(a->getRuntimeID().rawID);
   if(std::find(victims.begin(),victims.end(),id)!=victims.end())continue;
   if(auto box=actorBounds(*a);box&&epic::collision::intersects(*ray,*box))victims.push_back(id);
  }
 }
 for(auto id:victims){
  auto* target=find(level,id);
  if(!eligible(target))continue;
  ::ActorDamageByActorSource src(boss,Cause::Magic);
  ::HurtParameters args{};args.mIgnition=false;args.mKnockback=false;args.mExtraKnockbackPower=0;
  (void)target->hurt(src,12.f,args);
 }
 if(mobDiagnostics)logger().info("EPIC_WITHER laser contacts={} age={}",victims.size(),b.age);
}
static void poseActor(::Mob& mob,double yaw){
 float rotation=float(std::remainder(yaw,360.));
 mob.setRotationWrapped({0,rotation});mob.setYBodyRotation(rotation);mob.setYHeadRot(rotation);
}
static void doubles(Fight& f,::WitherBoss& boss,ServerPlayer& player,MobPoseAssets const& data,bool dying){
 auto& level=boss.getLevel();
 std::erase_if(f.clones,[&](Clone& clone){
  auto* a=find(level,clone.id);
  if(!a||!a->isAlive()||a->getTypeName()!="epicfight:wither_ghost"||!a->hasCategory(ActorCategory::Mob))return true;
  auto& action=clone.action;
  action.brain.tick();
  if(dying||action.brain.age>=40){a->remove();return true;}
  auto& ghostMob=static_cast<::Mob&>(*a);
  poseActor(ghostMob,action.yaw);
  attack(f,player,ghostMob,data,action);
  if(mobDiagnostics&&action.brain.age==20){
   auto p=ghostMob.getFeetPos();
   logger().info("EPIC_WITHER clone={} position={:.2f},{:.2f},{:.2f} targets={}",clone.id,p.x,p.y,p.z,action.victims.size());
  }
  return false;
 });
}
static void ghosts(Fight& f,::WitherBoss& boss,::Actor* primary,ServerPlayer& player){
 auto& b=f.main.brain;
 auto& level=boss.getLevel();
 if(b.age%2||!b.age)return;
 using Step=Brain::GhostStep;
 std::vector<Id> victims;
 if(b.ghostDelay==1&&b.ghostCount<b.ghostMax)victims=nearby(boss,20,5,false);
 auto decision=b.nextGhost(b.ghostCount>=b.ghostMax?primary!=nullptr:!victims.empty());
 if(decision==Step::wait)return;
 if(decision==Step::returning){
  if(primary)b.enter(rush);
  f.returning=true;
  playReaction(player,boss,"wither/ghost_return",0);
  return;
 }
 auto& rng=level.getRandom();
 auto* victim=find(level,victims[rng.nextInt(int(victims.size()))]);
 if(victim){
  auto direction=forward(double(rng.nextFloat())*360.);
  auto p=victim->getFeetPos()+direction*6;
  auto& region=boss.getDimension().getBlockSourceFromMainChunkSource();
  ::ActorDefinitionIdentifier type("epicfight:wither_ghost");
  auto* clone=level.getSpawner().spawnMob(region,type,&boss,p,false,false,false);
  if(clone&&clone->hasRuntimeID()){
   auto& copy=f.clones.emplace_back();
   copy.id=clone->getRuntimeID().rawID;copy.action.brain.enter(rush);
   copy.action.rushAxis=direction*(-1.f);copy.action.yaw=heading(copy.action.rushAxis);
   poseActor(*clone,copy.action.yaw);
   // The clone's client entity starts its charge on spawn. Sending a
   // second animation here would double its root translation.
   logger().info("EPIC_WITHER clone={} count={}/{}",copy.id,b.ghostCount,b.ghostMax);
  }else logger().warn("EPIC_WITHER unable to spawn ghost clone");
 }
 if(decision==Step::last&&primary){
  auto direction=forward(double(rng.nextFloat())*360.);
  boss.teleport(primary->getFeetPos()+direction*6+V{0,5,0},boss.getDimensionId());
  f.main.yaw=heading(primary->getFeetPos()-boss.getFeetPos());
 }
}
static void aim(Fight& f,::WitherBoss& boss,::Actor* target){
 auto& a=f.main;
 if(!target)return;
 auto delta=target->getFeetPos()-boss.getFeetPos();
 a.yaw+=std::clamp(std::remainder(heading(delta)-a.yaw,360.),-10.,10.);
}
static void prepare(Fight& f,::WitherBoss& boss,::Actor* target){
 auto& a=f.main;
 auto& b=a.brain;
 a.victims.clear();
 if(b.move==rush){
  a.rushAxis=forward(a.yaw);
  if(target){
   // WITHER_CHARGE rotates and scales the original 8.055 block
   // displacement towards the victim. Clones use the unmodified clip.
   auto d=target->getFeetPos()-boss.getEyePos();
   auto dist=length(d);
   auto delta=a.rushAxis*dist+V{0,d.y,0};
   a.rushAxis=unit(delta)*std::min(5.f,length(delta)/8.055f);
  }
 }
 if(b.move==laser){
  f.endpoints={};
  f.laserTargets={f.target,f.heads[0].target?f.heads[0].target:f.target,
                           f.heads[1].target?f.heads[1].target:f.target};
 }
}
static void choose(Fight& f,::WitherBoss& boss,::Actor* target,float hp){
 auto& a=f.main;
 auto& b=a.brain;
 if(hp<=150&&!b.armor){b.enter(ward);return;}
 if(!target)return;
 aim(f,boss,target);
 if(b.armor&&!b.ghostWait){b.mask(int(nearby(boss,20,5,false).size()));return;}
 auto d=target->getFeetPos()-boss.getFeetPos();
 auto axis=forward(a.yaw);
 double angle=std::acos(std::clamp(double(axis.x*d.x+axis.z*d.z)/std::max(1.e-6f,length(d)),-1.,1.))*180./std::numbers::pi;
 double flat=std::abs(std::remainder(heading(d)-a.yaw,360.));
 if(f.age%2==0)b.begin(b.choose({length(d),angle,flat,hp},boss.getLevel().getRandom().nextFloat()));
}
static void advance(Fight& f,ServerPlayer& player,::WitherBoss& boss,MobPoseAssets const& data){
 auto& a=f.main;
 auto& b=a.brain;
 auto& level=boss.getLevel();
 auto& velocity=*boss.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 if(!boss.isAlive()||boss.getHealth()<=0){
  if(!f.cleanup){
   f.cleanup=true;b.enter(death);
   minionTick(f,player,true);doubles(f,boss,player,data,true);
   playReaction(player,boss,b.clip().name,float(b.clip().link),0,true);
   logger().info("EPIC_WITHER death={}",f.id);
  }
  return;
 }
 // Leave Bedrock responsible for the summon explosion, the boss bar and
 // the death drop. Only take over combat once the spawn timer has elapsed.
 if(boss.mSpawningFrames>0)return;
 if(!f.started){
  auto cap=float(boss.getMaxHealth());
  auto hp=preciseHealth(boss);
  if(cap>0&&cap!=300&&boss.getAttributes()->setMaxValue(::SharedAttributes::HEALTH(),300.f))
   (void)boss.getAttributes()->setCurrentValue(::SharedAttributes::HEALTH(),std::clamp(hp*300.f/cap,1.f,300.f));
  boss.mMaxHealth=300;
  f.started=true;a.yaw=boss.getRotation().y;
  logger().info("EPIC_WITHER start={} hp={}/{} armor={}",f.id,preciseHealth(boss),boss.getMaxHealth(),boss.getArmorValue());
 }
 ++f.age;b.tick();
 boss.mCharging=false;boss.mChargeFrames=0;boss.mPreparingCharge=0;
 boss.mTimeTillNextShot=3;boss.mMainHeadAttackCountdown=3;boss.mDelayShot=3;
 boss.mWantsMove=false;boss.mWantsToExplode=false;boss.mMaxSkeletons=0;boss.mSpinSpeed=0;
 auto hp=preciseHealth(boss);
 if(hp>150)b.armor=false;
 minionTick(f,player,false);doubles(f,boss,player,data,false);
 auto* target=acquire(f,boss);
 if(b.move!=idle&&b.move!=ghost&&b.passed(b.clip().length)){b.enter(idle);f.blocker=0;}
 if(b.move==idle)choose(f,boss,target,hp);
 if(b.move==ghost)ghosts(f,boss,target,player);
 if(!a.playing||a.shown!=b.move)prepare(f,boss,target);
 if(b.move==idle&&target){
  auto d=target->getFeetPos()-boss.getFeetPos();
  auto v=chase({velocity.x,velocity.y,velocity.z},{d.x,d.y,d.z},b.armor);
  velocity=V{float(v.x),float(v.y),float(v.z)};
 }else velocity=V{0,0,0};
 if(b.move==blocked){
  if(b.neutralized()){b.enter(neutral);f.blocker=0;}
  else if(f.blocker&&b.retry()){
   auto* enemy=find(level,f.blocker);
   if(eligible(enemy)&&sq(enemy->getFeetPos()-boss.getFeetPos())<9&&hit(player,boss,*enemy,a,true))
    guard(f,boss,f.blocker);
   else f.blocker=0;
  }
 }else if(strike(b.move))attack(f,player,boss,data,a);
 else if(b.move==laser)fireLaser(f,boss);
 poseActor(boss,a.yaw);
 heads(f,boss);
 if(f.returning){f.returning=false;return;}
 if(!a.playing||a.shown!=b.move){
  a.playing=playReaction(player,boss,b.clip().name,float(b.clip().link),0,true,b.move!=idle);
  a.shown=b.move;
  logger().info("EPIC_WITHER action={} packet={} hp={} target={} pos={:.2f},{:.2f},{:.2f}",b.clip().name,
   a.playing,hp,f.target,boss.getFeetPos().x,boss.getFeetPos().y,boss.getFeetPos().z);
 }
}
static void tick(ServerPlayer& player,unsigned gen){
 auto data=renderAssets.load();
 auto dim=int(player.getDimensionId());
 if(gen!=epoch||dim!=dimension){fights.clear();epoch=gen;dimension=dim;lastScan=0;}
 if(!enabled||!mobCombat||!undeadEnabled||!battle||!hostSwordEnabled||!resourcePlayback||!data||
    !data->witherReady||!activeWorld()){fights.clear();return;}
 auto& level=player.getLevel();
 auto now=Id(level.getCurrentTick().tickID);
 if(now==lastScan)return;
 if(!lastScan||now%10==0){
  for(auto* a:level.getRuntimeActorList()){
   if(!a||!a->hasRuntimeID()||!a->isType(ActorType::WitherBoss)||int(a->getDimensionId())!=dim)continue;
   auto id=Id(a->getRuntimeID().rawID);
   auto& f=fights[id];f.id=id;f.gen=gen;f.dim=dim;
  }
 }
 lastScan=now;
 for(auto it=fights.begin();it!=fights.end();){
  auto& f=it->second;
  auto* a=find(level,f.id);
  if(!a||!a->isType(ActorType::WitherBoss)||int(a->getDimensionId())!=dim){
   it=fights.erase(it);continue;
  }
  f.tick=now;
  advance(f,player,static_cast<::WitherBoss&>(*a),data->wither);
  ++it;
 }
}
} // namespace witherfight
