#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/memory/Hook.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/player/PlayerDisconnectEvent.h"
#include "mc/server/ServerPlayer.h"
#include "mc/legacy/ActorRuntimeID.h"
#include "mc/legacy/ActorUniqueID.h"
#include "mc/world/level/Tick.h"
#include "mc/molang/MolangVersion.h"
#include "mc/network/MinecraftPacketIds.h"
#include "mc/deps/shared_types/legacy/actor/ActorDamageCause.h"
#include "mc/world/actor/ActorHurtResult.h"
#include "mc/world/actor/ActorDamageSource.h"
#include "mc/world/actor/ActorCategory.h"
#include "mc/world/actor/ActorSwingSource.h"
#include "mc/world/item/HandSlot.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/item/registry/ItemRegistryRef.h"
#include "mc/world/level/Level.h"
#include "mc/world/level/ShapeType.h"
#include "mc/world/level/storage/GameRules.h"
#include "mc/world/level/storage/loot/LootTable.h"
#include "mc/world/level/storage/loot/LootTableContext.h"
#include "mc/world/Container.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/level/dimension/Dimension.h"
#include "mc/deps/shared_types/legacy/actor/ArmorSlot.h"
#include "mc/util/Random.h"
#include "mc/network/MinecraftPackets.h"
#include "mc/network/packet/AnimateEntityPacket.h"
#include <unordered_map>
#include <filesystem>
#include <memory>
#include "targeted_sword.hpp"
#include "weapon_preview.hpp"
#include "locomotion.hpp"
#include "skill_loot.hpp"

namespace dedicated {
namespace gear=epic::weapons;
namespace sword=epic::targetedsword;
using Id=std::uint64_t;
static auto& log(){return ll::mod::NativeMod::current()->getLogger();}
static epic::rig::Rig rig;
static epic::weaponpreview::Catalog clips;
static unsigned socketIndex{};
struct Fighter {sword::State swing; Id last{};};
static std::unordered_map<Id,Fighter> fighters;
static thread_local sword::ReplayGate* replay{};
static bool ready{};
static bool packs(ILevel& level){
 return ready&&bool(level.getItemRegistry().lookupByNameNoAlias(std::string_view{"epicfight:iron_tachi"}));
}
template<class> constexpr bool unsupportedSdk=false;
template<class A> static std::optional<epic::collision::Box> actorBounds(A const& a){
 auto const& b=a.getAABB();
 if constexpr(requires{b.min.x;b.min.y;b.min.z;b.max.x;b.max.y;b.max.z;})
  return epic::worldsword::bounds({b.min.x,b.min.y,b.min.z},{b.max.x,b.max.y,b.max.z});
 else if constexpr(requires{b.mMin.x;b.mMin.y;b.mMin.z;b.mMax.x;b.mMax.y;b.mMax.z;})
  return epic::worldsword::bounds({b.mMin.x,b.mMin.y,b.mMin.z},{b.mMax.x,b.mMax.y,b.mMax.z});
 else {static_assert(unsupportedSdk<A>,"Pinned SDK actor AABB adapter unavailable");return {};}
}
template<class A> static std::optional<epic::worldsword::ActorPose> worldPose(A const& actor){
 auto box=actorBounds(actor);if(!box)return {};
 double yaw{};
 if constexpr(requires{static_cast<double>(actor.getRotation().y);})yaw=actor.getRotation().y;
 else if constexpr(requires{static_cast<double>(actor.getYRot());})yaw=actor.getYRot();
 else {static_assert(unsupportedSdk<A>,"Pinned SDK actor yaw adapter unavailable");return {};}
 // Java Collider and MultiCollider transform the sweep with the same
 // living mount body matrix as PlayerPatch, even while looking sideways.
 if(actor.isPlayer()){
  if(auto* ride=actor.getVehicle();ride&&ride->hasCategory(ActorCategory::Mob))
   yaw=ride->getInterpolatedBodyRot(1.f);
 }
 epic::worldsword::ActorPose out{{box->center.x,box->center.y-box->half.y,box->center.z},yaw};
 if(!epic::worldsword::modelToWorld(out))return {};
 return out;
}

static std::string animationName(std::string_view path){
 if(path=="biped/living/walk")return "animation.epicfight.walk";
 if(path=="biped/living/run")return "animation.epicfight.run";
 for(unsigned i=0;i<4;++i)if(path==epic::reference::swordActions[i].clip)
  return "animation.epicfight.sword_"+std::to_string(i+1);
 if(path.starts_with("biped/"))path.remove_prefix(6);
 std::string name(path);std::replace(name.begin(),name.end(),'/','.');
 return "animation.epicfight."+name;
}
static bool melee(std::string_view id){
 auto family=gear::classify(id);
 return (family!=gear::Family::FIST||id=="epicfight:glove")&&gear::combo(family,gear::style(family,gear::Family::unknown));
}
static ::ActorHurtResult noHostHit(){
 ::ActorHurtResult result{};result.mType=::ActorHurtResult::Type::NotHurt;return result;
}
static void broadcast(ServerPlayer& p,unsigned index,double speed){
 if(index>=epic::arsenal::phases.size())return;
 auto packet=MinecraftPackets::createPacket(MinecraftPacketIds::TriggerAnimation);
 if(!packet||packet->getId()!=MinecraftPacketIds::TriggerAnimation)return;
 auto& a=static_cast<AnimateEntityPacket&>(*packet);
 a.mRuntimeIds->assign(1,p.getRuntimeID());
 *a.mAnimation=animationName(epic::arsenal::phases[index].clip);
 *a.mNextState="default";
 *a.mController="controller.animation.epicfight.sword";
 // Lease the articulated model only for the active animation. An expired
 // lease also restores the stock model after a controller interruption.
 *a.mStopExpression="v.ef_server_until = q.life_time + 0.1; v.epicfight_speed = "+
  std::to_string(speed)+"; return query.any_animation_finished;";
 a.mStopExpressionVersion=MolangVersion::Latest;
 a.mBlendOutTime=epic::movement::attackTransition(epic::arsenal::phases[index].blend,speed);
 p.getLevel().forEachPlayer([&](Player& other){
  if(other.getDimensionId()==p.getDimensionId())other.sendNetworkPacket(*packet);
  return true;
 });
}
static bool handles(Player& p){
 return p.isAlive()&&!p.isSpectator()&&p.hasRuntimeID()&&!p.isSleeping()&&!p.isBlocking()&&
  melee(p.getCarriedItem().getTypeName())&&packs(p.getLevel())&&!p.getVehicle()&&p.getItemUseDuration()<=0;
}
static void start(Player& p,Id victim){
 auto pose=worldPose(p);
 if(!pose)return;
 auto id=Id(p.getRuntimeID().rawID);
 auto& f=fighters[id]; f.last=p.getLevel().getCurrentTick().tickID;
 // Let the shared state reject a paired target callback if its exact
 // offhand differs from the already accepted swing. Clearing it first
 // would incorrectly turn that callback into a fresh attack.
 auto offhand=p.getOffhandSlot().getTypeName();
 bool paired=victim&&f.swing.startingTicket()&&!f.swing.target();
 if(!paired)f.swing.cancelIfOffhandChanged(offhand);
 epic::arsenal::Loadout kit;
 kit.air=!p.isOnGround();
 kit.off=gear::classify(offhand);
 for(int i=0;i<4;++i)kit.weight+=epic::arsenal::armor(p.getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i)).getTypeName());
 auto prev=f.swing.startingTicket();
 if(f.swing.begin({{id,int(p.getDimensionId())},victim,p.getCarriedItem().getTypeName(),*pose,!victim,p.isSprinting(),kit,std::string(offhand)})&&f.swing.startingTicket()!=prev){
  if(auto index=f.swing.startingClip())broadcast(static_cast<ServerPlayer&>(p),*index,f.swing.rate());
 }
}
using AttackWithParams=ActorHurtResult (Player::*)(Actor&,SharedTypes::Legacy::ActorDamageCause const&,Player::AttackParameters const&);
LL_TYPE_INSTANCE_HOOK(Attack,ll::memory::HookPriority::Normal,Player,static_cast<AttackWithParams>(&Player::attack),ActorHurtResult,
 Actor& target,SharedTypes::Legacy::ActorDamageCause const& cause,Player::AttackParameters const& parameters){
 if(cause!=SharedTypes::Legacy::ActorDamageCause::EntityAttack||target.isPlayer())return origin(target,cause,parameters);
 if(replay){
  auto decision=replay->claim(this,&target);
  if(decision==sword::ReplayDecision::allow)return origin(target,cause,parameters);
  if(decision==sword::ReplayDecision::duplicate)return noHostHit();
 }
 if(!target.hasRuntimeID()||!target.hasCategory(ActorCategory::Mob)||!handles(*this))return origin(target,cause,parameters);
 if(target.isAlive()&&canAttack(target)&&canSee(target.getHeadPos(),ShapeType::Collision))start(*this,target.getRuntimeID().rawID);
 return noHostHit();
}
LL_TYPE_INSTANCE_HOOK(Swing,ll::memory::HookPriority::Normal,ServerPlayer,&ServerPlayer::$swing,bool,ActorSwingSource source,HandSlot hand){
 bool ok=origin(source,hand);
 if(ok&&!replay&&source==ActorSwingSource::Attack&&hand==HandSlot::Mainhand&&handles(*this))start(*this,0);
 return ok;
}
LL_TYPE_INSTANCE_HOOK(Tick,ll::memory::HookPriority::Normal,ServerPlayer,&ServerPlayer::$normalTick,void){
 origin();
 if(!ready||!hasRuntimeID()||fighters.empty())return;
 auto& level=getLevel();
 Id now=level.getCurrentTick().tickID;
 static Id lastPrune{};
 if(now-lastPrune>=100){lastPrune=now;std::erase_if(fighters,[&](auto const& e){return now-e.second.last>100;});}
 Id me=getRuntimeID().rawID;
 auto it=fighters.find(me);
 if(it==fighters.end())return;
 auto pose=worldPose(*this);
 if(!pose||!handles(*this)){fighters.erase(it);return;}
 auto identity=epic::preview::Identity{me,int(getDimensionId())};
 auto mainhand=getCarriedItem().getTypeName();
 auto offhand=getOffhandSlot().getTypeName();
 if(it->second.swing.cancelIfOffhandChanged(offhand)){fighters.erase(it);return;}
 auto contact=it->second.swing.tick(identity,mainhand,*pose);
 if(!contact||contact->clip>=epic::arsenal::phases.size())return;
 auto ix=clips.find(epic::arsenal::phases[contact->clip].clip);
 epic::rig::Sample scratch; epic::sweep::Samples samples;
 if(!ix||!sword::sample(*contact,rig,clips.entries()[*ix].pose,socketIndex,scratch,samples))return;
 // A native replay may synchronously run other mods or remove entities.
 // Recheck the attacker, equipment and target before every contact.
 auto contactEligible=[&]{
  return ready&&hasRuntimeID()&&Id(getRuntimeID().rawID)==identity.actor&&
   int(getDimensionId())==identity.dimension&&handles(*this)&&
   getCarriedItem().getTypeName()==mainhand&&getOffhandSlot().getTypeName()==offhand;
 };
 auto eligible=[&](Actor* victim,Id id){
  if(!victim||victim==this||!victim->hasRuntimeID()||Id(victim->getRuntimeID().rawID)!=id||
     victim->isPlayer()||!victim->isAlive()||!victim->hasCategory(ActorCategory::Mob)||
     victim->getDimensionId()!=getDimensionId()||sword::sameVehicle<Actor>(this,victim))return false;
  auto bounds=actorBounds(*victim);
  return bounds&&sword::overlaps(samples,*bounds)&&canAttack(*victim)&&canSee(victim->getHeadPos(),ShapeType::Collision);
 };
 auto& region=getDimension().getBlockSourceFromMainChunkSource();
 auto pos=getFeetPos();Vec3 half{10,8,10};
 std::vector<std::pair<double,Id>> targets;
 for(auto entry:region.fetchEntities(this,AABB(pos-half,pos+half),true,false)){
  Actor* victim=entry;
  if(!victim||victim==this||!victim->hasRuntimeID()||victim->isPlayer()||!victim->isAlive()||!victim->hasCategory(ActorCategory::Mob))continue;
  Id id=victim->getRuntimeID().rawID;
  auto bounds=actorBounds(*victim);
  if(!bounds||!sword::overlaps(samples,*bounds))continue;
  // HitEntityList.DISTANCE ranks basic attacks by entity positions, not
  // AABB centers. The selected target does not outrank closer contacts.
  auto d=sword::sweepOffset(*bounds,contact->after.feet);
  auto distance=epic::collision::dot(d,d);
  if(std::isfinite(distance))targets.emplace_back(distance,id);
 }
 std::sort(targets.begin(),targets.end());
 for(auto [distance,id]:targets){
  if(!contactEligible())break;
  auto resolve=[&]{return level.getRuntimeEntity(ActorRuntimeID{id},false);};
  auto* victim=resolve();
  if(!eligible(victim,id))continue;
  sword::ThrustHit prev;
  auto owner=fighters.find(me);
  if(owner==fighters.end()||!owner->second.swing.claim(*contact,id,prev))continue;
  if(!contactEligible()||resolve()!=victim||!eligible(victim,id)){
   // No native call occurred, so release the reservation as a miss.
   if(auto current=fighters.find(me);current!=fighters.end())current->second.swing.resolve(*contact,id,false);
   continue;
  }
  // Eligibility checks may reenter native hooks. Do not replay an old
  // contact if the fighter was cleared or replaced during validation.
  auto current=fighters.find(me);
  if(current==fighters.end()||!current->second.swing.ownsClaim(*contact,id))continue;
  struct ScopedReplay{
   sword::ReplayGate gate;
   sword::ReplayGate* old=replay;
   ScopedReplay(Player* p,Actor* v):gate(p,v){replay=&gate;}
   ~ScopedReplay(){replay=old;}
  } scope(this,victim);
  auto hit=sword::attackContact(*victim,resolve,[&]{return static_cast<Player&>(*this).attack(*victim,SharedTypes::Legacy::ActorDamageCause::EntityAttack);});
  // Do not retain a reference into the fighter table across native damage.
  // The ticket check rejects resolution if the action has been replaced.
  if(auto current=fighters.find(me);current!=fighters.end())current->second.swing.resolve(*contact,id,bool(hit));
 }
}
LL_TYPE_INSTANCE_HOOK(SkillChest,ll::memory::HookPriority::Normal,LootTable,&LootTable::fill,void,
 ::Container& container,::Random& random,::LootTableContext& context){
 origin(container,random,context);
 if(!ready)return;
 auto* pool=epic::loot::pool(*mDir);
 if(!pool||!context.mLevel||!packs(*context.mLevel))return;
 auto size=container.getContainerSize();
 if(size<=0||size>256)return;
 std::array<int,256> empty{};
 int free=0;
 for(int i=0;i<size;++i)if(container.getItem(i).isNull())empty[free++]=i;
 auto before=free;
 epic::loot::generate(*pool,random,[&](std::string_view type){
  if(!free)return;
  ::ItemStack item;
  item.reinit(type,1,0);
  if(item.isNull()||item.getTypeName()!=type)return;
  auto index=random.nextInt(free);
  auto slot=empty[index];
  empty[index]=empty[--free];
  if(container.getItem(slot).isNull())container.setItem(slot,item);
 });
 log().info("EPIC_CHEST table={} free={} added={}",pool->table,before,before-free);
}
static bool mobLootEnabled(::GameRules const& rules){
 // The published index is not a stable key in the live rule registry.
 for(auto const& entry:*rules.mGameRules){
  auto const& name=*entry.mName;
  if(name!="domobloot"&&name!="doMobLoot"&&name!="minecraft:do_mob_loot"&&name!="do_mob_loot")continue;
  if(auto value=std::get_if<bool>(&*entry.mValue))return *value;
 }
 static std::atomic<bool> warned{};
 if(!warned.exchange(true))log().warn("Cannot resolve doMobLoot. Mob book drops suspended.");
 return false;
}

LL_TYPE_INSTANCE_HOOK(Drop,ll::memory::HookPriority::Normal,Mob,&Mob::$die,void,ActorDamageSource const& cause){
 auto& level=getLevel();
 if(!isPlayer()&&packs(level)){
  auto* killer=cause.isEntitySource()?level.fetchEntity(cause.getEntityUniqueID(),false):nullptr;
  if((!killer||!killer->isPlayer())&&mLastHurtByPlayerTime>0)killer=level.fetchEntity(*mLastHurtByPlayerId,false);
  epic::loot::generateMob(getTypeName(),killer&&killer->isPlayer(),mobLootEnabled(level.getGameRules()),level.getRandom(),[&](epic::skills::Id skill){
   if(auto* entry=epic::skills::lookup(skill)){
    ItemStack item;item.reinit(entry->book,1,0);
    if(!item.isNull()&&item.getTypeName()==entry->book)spawnAtLocation(item,.25f);
   }
  });
 }
 origin(cause);
}
class Server {
 bool attack{},swing{},tick{},chest{},drop{};
 ll::event::ListenerPtr leaveListener;
public:
 static Server& instance(){static Server s;return s;}
 bool load(){
  auto path=ll::mod::NativeMod::current()->getModDir()/L"resources";
  try{
   auto rigs=epic::rig::load(path/L"armatures.efrg");
   auto it=std::find_if(rigs.begin(),rigs.end(),[](auto const& r){return r.name=="entity/biped";});
   if(it==rigs.end())return false;
   rig=std::move(*it);
   auto socket=epic::sweep::toolIndex(rig);if(!socket)return false;
   socketIndex=*socket;
   auto lib=epic::cache::load(path/L"animations.efac");
   if(!epic::cache::referenceInventory(lib))return false;
   clips={};
   for(auto const& clip:lib.clips)if(clip.name.starts_with("biped/"))clips.add(rig,clip);
   if(!clips.find("biped/combat/sword_auto1"))return false;
   log().info("Loaded {} biped animations for dedicated combat",clips.entries().size());
   return true;
  }catch(std::exception const& e){log().error("Invalid combat resources: {}",e.what());return false;}
 }
 bool enable(){
  if(!(attack=Attack::hook(true)==0)||!(swing=Swing::hook(true)==0)||!(tick=Tick::hook(true)==0)||
     !(chest=SkillChest::hook(true)==0)||!(drop=Drop::hook(true)==0)){disable();return false;}
  // A disconnected player stops ticking. Do not let a reused runtime ID
  // inherit an accepted swing, contact ledger or recovery window.
  leaveListener=ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDisconnectEvent>(
   [](ll::event::PlayerDisconnectEvent& event){
    auto& player=event.self();
    if(player.hasRuntimeID())fighters.erase(Id(player.getRuntimeID().rawID));
   });
  if(!leaveListener){disable();return false;}
  ready=true;log().info("Dedicated melee and loot enabled");return true;
 }
 bool disable(){
  ready=false;
  if(leaveListener&&ll::event::EventBus::getInstance().removeListener(leaveListener))leaveListener.reset();
  if(drop&&Drop::unhook(true))drop=false;
  if(chest&&SkillChest::unhook(true))chest=false;
  if(tick&&Tick::unhook(true))tick=false;
  if(swing&&Swing::unhook(true))swing=false;
  if(attack&&Attack::unhook(true))attack=false;
  fighters.clear();return !attack&&!swing&&!tick&&!chest&&!drop&&!leaveListener;
 }
};
}
LL_REGISTER_MOD(dedicated::Server,dedicated::Server::instance());
