#include "ll/api/Versions.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"
#include "ll/api/event/command/ServerCommandRegisterEvent.h"
#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"
#include "mc/server/commands/CommandSelector.h"
#include "ll/api/event/player/PlayerDisconnectEvent.h"
#include "ll/api/event/input/KeyInputEvent.h"
#include "ll/api/event/render/UIRenderEvent.h"
#include "mc/client/gui/GuiData.h"
#include "mc/client/gui/screens/SceneFactory.h"
#include "mc/client/gui/screens/ScreenView.h"
#include "mc/client/gui/screens/UIScene.h"
#include "mc/client/gui/screens/interfaces/ISceneStack.h"
#include "mc/client/gui/CaretMeasureData.h"
#include "mc/client/gui/TextMeasureData.h"
#include "mc/deps/minecraft_renderer/renderer/TexturePtr.h"
#include "mc/deps/minecraft_renderer/renderer/BedrockTextureData.h"
#include "mc/deps/core/file/PathView.h"
#include "mc/deps/core/resource/ResourceLocation.h"
#include "battle_hud.hpp"
#include "outline.hpp"
#include "silhouette.hpp"
#include "equipment_outline.hpp"
#include "mc/resources/ResourcePackManager.h"
#include "mc/deps/core/image/Image.h"
#include "trail_depth.hpp"
#include "trail_hand.hpp"
#include "trail_light.hpp"
#include "mc/client/particlesystem/particle/ParticleSystemEngine.h"
#include "mc/world/level/block/SculkSensorPhase.h"
#include "mc/deps/nbt/CompoundTagVariant.h"
#include "joint_link.hpp"
#include "aim_pose.hpp"
#include "mc/client/renderer/Tessellator.h"
#include "mc/client/renderer/RenderMaterialGroup.h"
#include "mc/deps/core_graphics/enums/PrimitiveMode.h"
#include "mc/deps/minecraft_renderer/renderer/MaterialPtr.h"
#include "mc/deps/minecraft_renderer/resources/ServerTexture.h"
#include "mc/deps/minecraft_renderer/resources/OffscreenCaptureDescription.h"
#include "mc/common/client/renderer/helpers/MeshHelpers.h"
#include "mc/deps/input/RectangleArea.h"
#include "mc/client/model/models/DataDrivenGeometry.h"
#include "mc/client/model/models/DataDrivenModel.h"
#include "mc/client/renderer/actor/ActorRenderer.h"
#include "mc/client/model/geom/ModelPart.h"
#include "mc/client/model/geom/Cube.h"
#include "mc/client/renderer/controller/RenderController.h"
#include "mc/client/renderer/actor/ActorResourceDefinition.h"
#include "mc/client/renderer/actor/ActorTextureInfo.h"
#include "mc/client/renderer/BaseActorRenderContext.h"
#include "mc/client/gui/screens/ScreenContext.h"
#include "mc/deps/renderer/Camera.h"
#include "armor_damage.hpp"
#include "mc/world/actor/CalculateAttackDamageSettings.h"
#include "mc/world/item/enchanting/EnchantUtils.h"
#include "mc/world/attribute/SharedAttributes.h"
#include "mc/world/attribute/AttributeInstance.h"
#include "mc/world/attribute/AttributeModifier.h"
#include "mc/world/attribute/MutableAttributeWithContext.h"
#include "mc/world/attribute/BaseAttributeMap.h"
#include "mc/world/attribute/AttributeInstanceConstRef.h"
#include "ll/api/event/input/MouseInputEvent.h"
#include "ll/api/service/TargetedBedrock.h"
#include "mc/client/game/ClientInstance.h"
#include "mc/entity/systems/VanillaOffsetSystem.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/memory/Hook.h"
#include "ll/api/memory/Symbol.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/client/options/IOptionRegistry.h"
#include "mc/client/input/Keymapping.h"
#include "mc/client/input/KeyboardRemappingLayout.h"
#include "mc/client/renderer/actor/v2/DataDrivenRendererV2.h"
#include "mc/client/renderer/actor/v2/RequestedDataDrivenRender.h"
#include "mc/client/renderer/actor/v2/GameplayRelatedRenderData.h"
#include "mc/legacy/ActorRuntimeID.h"
#include "cache.hpp"
#include "rig.hpp"
#include "preview.hpp"
#include "sword_sweep.hpp"
#include "impact.hpp"
#include "world_sword.hpp"
#include "targeted_sword.hpp"
#include "undead.hpp"
#include "dragon.hpp"
#include "wither.hpp"
#include "mc/world/actor/monster/EnderDragon.h"
#include "mc/world/actor/boss/WitherBoss.h"
#include "mc/world/actor/projectile/WitherSkull.h"
#include "mc/server/ServerPlayer.h"
#include "mc/world/actor/ActorHurtResult.h"
#include "mc/world/actor/ActorDamageSource.h"
#include "mc/world/actor/ActorDamageByActorSource.h"
#include "mc/world/actor/HurtParameters.h"
#include "mc/deps/vanilla_components/AABBShapeComponent.h"
#include <random>
#include <mc/comprehensive/ParticleType.h>
#include "mc/world/level/storage/GameRules.h"
#include "mc/world/level/storage/GameRuleId.h"
#include "mc/world/level/Weather.h"
#include "mc/util/Random.h"
#include "mc/network/packet/AddActorPacket.h"
#include "mc/network/packet/RemoveActorPacket.h"
#include "mc/world/level/ShapeType.h"
#include "mc/world/level/Level.h"
#include "mc/world/item/registry/ItemRegistryRef.h"
#include "render_snapshot.hpp"
#include "rotation_adapter.hpp"
#include "mob_calibration.hpp"
#include "hierarchy.hpp"
#include "stock_preview.hpp"
#include "weapons.hpp"
#include "weapon_preview.hpp"
#include "mc/client/model/models/SkeletalHierarchy.h"
#include "mc/client/model/models/SkeletalHierarchyBone.h"
#include "mc/world/actor/animation/ActorSkeletalAnimationPlayer.h"
#include "mc/world/actor/animation/BoneOrientationTransform.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/item/Item.h"
#include "mc/world/item/ItemInstance.h"
#include "mc/world/item/components/ComponentItem.h"
#include "mc/world/level/block/Block.h"
#include "mc/world/level/block/VanillaStates.h"
#include "mc/world/gamemode/GameMode.h"
#include "mc/world/actor/Actor.h"
#include "mc/world/actor/RenderParams.h"
#include "mc/world/actor/animation/ActorAnimationControllerPlayer.h"
#include "mc/client/world/actor/animation/ClientAnimationComponent.h"
#include "mc/world/actor/animation/ApplyAnimationContext.h"
#include "mc/world/actor/animation/BoneOrientation.h"
#include "mc/world/actor/SkeletalHierarchyIndex.h"
#include "mc/deps/core/string/HashedString.h"
#include <unordered_map>
#include <type_traits>
#include <cstring>
#include "mc/world/actor/ActorSwingSource.h"
#include "mc/world/item/HandSlot.h"
#include <Windows.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <filesystem>
#include <memory>
#include <exception>
#include <mutex>
#include "mc/world/level/BlockSource.h"
#include "mc/world/level/dimension/Dimension.h"
#include "mc/world/actor/ActorCategory.h"
#include "mc/world/actor/ActorType.h"
#include "mc/world/actor/projectile/ThrownTrident.h"
#include "mc/entity/components/RiptideTridentSpinAttackComponent.h"
#include "mc/world/level/Spawner.h"
#include "mc/world/actor/ActorDefinitionIdentifier.h"
#include "mc/world/actor/ai/goal/GoalId.h"
#include "mc/world/actor/ai/goal/RangedAttackGoal.h"
#include "mc/entity/components/PrioritizedGoal.h"
#include "mc/entity/components/GoalSelectorComponent.h"
#include "mc/entity/components/ActorOwnerComponent.h"
#include "mc/entity/systems/GoalSelectorSystem.h"
#include "mc/world/actor/ai/goal/SummonSpellStage.h"
#include "mc/world/actor/ai/goal/SummonSpellData.h"
#include "mc/world/actor/ai/goal/SummonActorGoal.h"
#include "mc/network/MinecraftPackets.h"
#include "mc/network/packet/AnimateEntityPacket.h"
#include "mc/network/packet/SetActorMotionPacket.h"
#include "first_person.hpp"
#include "held_item.hpp"
#include "stun.hpp"
#include "weapon_tooltip.hpp"
#include "mc/safety/RedactableString.h"
#include "locomotion.hpp"
#include "guard.hpp"
#include "dodge.hpp"
#include "mover.hpp"
#include "skill_loot.hpp"
#include "skill_tree_contract.hpp"
#include "parcool_snapshot.hpp"
#include "parcool_dodge.hpp"
#include "parcool_flip.hpp"
#include "mc/world/level/storage/loot/LootTable.h"
#include "mc/world/level/storage/loot/LootTableContext.h"
#include "mc/world/Container.h"
#include <mc/world/effect/MobEffectInstance.h>
#include "skills.hpp"
#include "skill_editor.hpp"
#include "ll/api/form/SimpleForm.h"
#include "mc/world/level/Tick.h"
#include "mc/deps/shared_types/legacy/LevelSoundEvent.h"
#include "innate.hpp"
#include "mc/deps/audio/SoundPlayerInterface.h"
#include "mc/deps/audio/ServerSoundHandle.h"
#include "mc/entity/components/MoveInputComponent.h"
#include "mc/entity/components_json_legacy/MoveControlComponent.h"
#include "mc/entity/components_json_legacy/NavigationComponent.h"
#include "mc/world/actor/ai/navigation/PathNavigation.h"
#include "mc/entity/components/RawMoveInputComponent.h"
#include "mc/world/actor/player/Inventory.h"
#include "mc/deps/shared_types/legacy/actor/ArmorSlot.h"
#include "mc/client/game/IClientInstance.h"
#include "mc/client/renderer/game/LevelRenderer.h"
#include "mc/client/renderer/game/ItemInHandRenderer.h"
#include "mc/world/actor/provider/SynchedActorDataAccess.h"
#include "mc/client/model/models/DataDrivenModel.h"
#include "mc/common/Brightness.h"
#include "mc/client/renderer/actor/ActorRenderData.h"
#include "mc/client/renderer/BaseActorRenderContext.h"
#include "mc/client/gui/screens/ScreenContext.h"
#include "mc/deps/renderer/Camera.h"
#include "ModMenuApi.h"
#include "mc/util/MolangVariableMap.h"
#include "mc/world/actor/player/SerializedSkinImpl.h"
#include "mc/world/actor/player/SerializedSkinRef.h"
#include "mc/util/MolangScriptArg.h"
#include "health.hpp"
#include "mc/world/phys/HitResult.h"
#include "mc/entity/components_json_legacy/ProjectileComponent.h"
#include "targeting.hpp"
#include "emote.hpp"
#include "view_handoff.hpp"
#include "punchy_mode.hpp"
#include "attack_lens.hpp"
#include "mc/client/options/IOptionRegistry.h"
#include "mc/options/option_types/BoolOption.h"
#include "mc/options/option_types/FloatOption.h"
#include "mc/client/renderer/game/LevelRendererPlayer.h"
#include "hand_replay_client.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
namespace epic_native {
namespace jointplay { static std::atomic<float> gaitSpeed{}; static std::atomic<bool> ready{}; }
static auto& logger(){return ll::mod::NativeMod::current()->getLogger();}
static std::atomic<bool> hostCombat{true},autoPerspective{};
static std::atomic<bool> battle{true}, poses{true}, gait{true}, arms{true}, everyday{true};
static std::atomic<std::int64_t> digUntil{};

static std::atomic<bool> enabled{false};
static std::atomic<unsigned> generation{0};
static std::atomic<bool> renderObserved{false},mobCapture{false};
static std::mutex mobMutex;
static epic::mobcal::Budget mobBudget;
static thread_local unsigned controllerDepth=0;
static std::atomic<bool> geometryPath{false};
static std::atomic<bool> geometryObserved{false};
// Local calibration only. Compare dispatch with the rendered right arm
// during one opener, without forcing screenshots or logging actor data.
static std::atomic<bool> traceArm{};
struct LinkTime {
 std::atomic<std::uint64_t> actor{};
 std::atomic<float> seconds{.15f};
 std::atomic<std::int64_t> until{};
};
static LinkTime bodyLink,viewLink;
static std::atomic<std::int64_t> traceStart{};
static std::atomic<std::uint64_t> traceActor{};
static thread_local unsigned geometryDepth=0;
// Diagnostic only: accepted swings are not synonymous with raw attack intent.
// Keep no actor pointers across callbacks and do not send or suppress packets.
static std::atomic<std::uint64_t> acceptedSwings{0},acceptedTargetAttacks{0};
static std::atomic<unsigned> combatTraceMask{0};
enum class Trace:unsigned{targetEntry,targetRejected,hostEntry,hostCause,hostClient,hostEligibility,hostBounds,hostVisibility,hostTick,hostMiss,renderMap,renderSample,renderAdapter,hostQueued};
static void trace(Trace t,std::string_view message){
 auto bit=1u<<static_cast<unsigned>(t);
 if(!(combatTraceMask.fetch_or(bit,std::memory_order_relaxed)&bit))
  ll::mod::NativeMod::current()->getLogger().info("EPIC_COMBAT_PATH {}",message);
}
struct MobPoseAssets{
 epic::rig::Rig rig;
 epic::weaponpreview::Catalog catalog;
 std::size_t socket{};
};
struct SwordPoseAssets{
 std::optional<epic::bodyreplay::Stock> replayBody;
 std::array<MobPoseAssets,7> mobRigs;
 MobPoseAssets dragon;
 bool dragonReady{};
 MobPoseAssets wither;
 bool witherReady{};
 bool mobsReady{};
 epic::rig::Rig rig;
 epic::weaponpreview::Catalog catalog;
 epic::trail::Registry trails;
 std::size_t toolIndex{};
 std::optional<epic::stockpreview::RigidArms> rigidArms;
 std::optional<epic::adapter::Profile> calibration;
 bool automatic{};
};
// Protect immutable asset lifetime and the single local preview clock across
// tick, swing and loader callbacks. No actor pointers survive callbacks.
static std::mutex previewMutex;
static epic::preview::Identity localIdentity{};
static epic::movement::Locomotion locomotion;
static std::string activeMotion;
static epic::movement::PoseStart poseStart;
static epic::weapons::RangedPose rangedPose;
struct ShotEvent {
 std::uint64_t actor{};
 unsigned gen{};
 int slot{};
 std::int64_t time{};
 epic::weapons::Family weapon{};
};
static std::mutex shotMutex;
static ShotEvent shotEvent;
struct FlightOrigin {
 std::uint64_t projectile{},owner{};
 unsigned gen{};
 epic::weapons::Family weapon{};
 ::Vec3 feet{};
};
// A piercing arrow may contact more than one actor. Retain its launch
// position independently of slot changes and the single bow release cue.
static std::array<FlightOrigin,256> flights;
static size_t nextFlight{};
static bool strikeLayer=false;
static std::atomic<unsigned> armLayer{};
static epic::guard::State guardState;
static thread_local epic::skills::Bonuses hostTraits{};
static thread_local std::uint64_t traitOwner{};
static thread_local unsigned killCredits{};
static thread_local epic::skills::Vitality vitality;
static thread_local epic::skills::Bonebreaker fractures;
static thread_local epic::skills::Vengeance revenge;
static thread_local epic::skills::Adrenaline adrenaline;
static thread_local epic::skills::AdaptiveSkin adaptation;
static thread_local epic::skills::Escape escapeSkill;
static thread_local epic::skills::Endurance enduranceShield;
static thread_local epic::skills::Revelation revelation;
static thread_local bool canCounter{},canSlam{};
static epic::meteor::Landing meteorLanding;
static thread_local epic::stun::State playerStun;
static thread_local unsigned pendingStagger{};
static thread_local std::vector<epic::innate::HarvestOrb> harvest;
static thread_local Actor const* innateVictim{};
struct InnateContact {
 Actor const* previous;
 explicit InnateContact(Actor const* victim):previous(std::exchange(innateVictim,victim)){}
 ~InnateContact(){innateVictim=previous;}
};
static epic::skills::Bonuses traitsOf(Actor const& actor){
 return traitOwner&&actor.hasRuntimeID()&&std::uint64_t(actor.getRuntimeID().rawID)==traitOwner?hostTraits:epic::skills::Bonuses{};
}
static std::atomic<bool> guardHeld{},guardAvailable{},walkRequested{};
static bool guardView=false;
static std::int64_t nowMillis();
static std::string_view activeGrip;
static std::atomic<unsigned> localAudio{};
static std::mutex slamAudioMutex;
static ::Vec3 slamPosition{};
static float slamRadius{};
namespace fracture {
using Name=std::string_view;
static Name material(Name block){
 static constexpr Name names[]={
#define EF_TILE(id,top,side) id,
#include "fracture_tiles.inc"
#undef EF_TILE
 };
 if(!block.starts_with("minecraft:"))return {};
 block.remove_prefix(10);
 if(block=="grass")return "grass_block";
 if(block=="brick_block")return "bricks";
 if(block=="stonebrick")return "stone_bricks";
 if(block=="end_brick")return "end_bricks";
 if(block=="snow_block")return "snow";
 if(block=="dirt_path")return "grass_path";
 if(block=="terracotta")return "hardened_clay";
 if(block=="normal_stone_stairs"||block=="normal_stone_slab")return "stone";
 if(block=="stone_stairs")return "cobblestone";
 if(block.ends_with("_stairs")||block.ends_with("_slab")){
  block=block.substr(0,block.rfind('_'));
  if(block=="quartz"||block=="smooth_quartz")return "quartz_block";
  if(block=="purpur")return "purpur_block";
  for(Name n:names){
   if(n.ends_with("_planks")&&n.substr(0,n.size()-7)==block)return n;
   if(n.ends_with("s")&&n.substr(0,n.size()-1)==block)return n;
  }
 }
 return std::binary_search(std::begin(names),std::end(names),block)?block:Name{};
}
struct V{float x,y,z;};
static V rotate(V p,V a,float degrees){
 float r=degrees*.01745329252f,c=std::cos(r),s=std::sin(r);
 float k=(1-c)*(a.x*p.x+a.y*p.y+a.z*p.z);
 return {p.x*c+a.x*k+s*(a.y*p.z-a.z*p.y),
         p.y*c+a.y*k+s*(a.z*p.x-a.x*p.z),
         p.z*c+a.z*k+s*(a.x*p.y-a.y*p.x)};
}
}
static void fractureVisual(LocalPlayer& player,::Vec3 center,float radius){
 using fracture::V;
 auto& region=player.getDimension().getBlockSourceFromMainChunkSource();
 auto& vars=*player.mMolangVariables;
 static thread_local std::minstd_rand rng(std::random_device{}());
 std::uniform_real_distribution<float> jitter(-7.5f,7.5f),spread(-5.f,5.f);
 int reach=int(std::ceil(radius)),count=0;
 // Sample the exposed surface independently. Never bridge a cliff or lift a ceiling.
 auto surface=[&](float x,float z){
  return region.clip({x,center.y+1.49f,z},{x,center.y-1.51f,z},false,::ShapeType::Collision,
    16,false,false,&player,[](::BlockSource const&,::Block const&,bool){return true;},false);
 };
 for(int x=-reach;x<=reach;++x)for(int z=-reach;z<=reach;++z){
  float dx=x+.5f,dz=z+.5f,d=std::hypot(dx,dz);
  if(d>radius)continue;
  float wx=center.x+dx,wz=center.z+dz;
  auto hit=surface(wx,wz);
  if(hit.mType!=HitResultType::Tile||std::abs(hit.mPos.y-center.y)>1.01f)continue;
  BlockPos pos{int(center.x)+x,int(std::floor(hit.mPos.y-.01f)),int(center.z)+z};
  auto const& type=region.getBlock(pos).getTypeName();
  auto tile=fracture::material(type);
  if(tile.empty()||region.isSolidBlockingBlock(pos.x,pos.y+1,pos.z))continue;
  float height=d*d*std::min(.1f,1.f/(radius*radius));
  float shift=std::max(0.f,d/radius-.5f)*.5f;
  float seconds=(30+int(rng()%(80*std::max(1,int(radius)))))*.05f;
  // LevelUtil composes a radial rotation with three independent local rotations.
  float angle=15.f*d/radius+spread(rng),rx=jitter(rng),ry=jitter(rng),rz=jitter(rng);
  auto turn=[&](V p){
   p=fracture::rotate(p,{0,0,1},rz);
   p=fracture::rotate(p,{0,1,0},ry);
   p=fracture::rotate(p,{1,0,0},rx);
   return fracture::rotate(p,{-dz/d,0,dx/d},angle);
  };
  auto set=[&](char const* key,float value){vars.setMolangVariable(HashedString(key),::MolangScriptArg(value));};
  set("variable.ef_bounce",height);set("variable.ef_rise",shift);set("variable.ef_life",seconds);
  auto face=[&](char const* plane,V offset,V normal,V right,V up,float width,float tall,float u,float v){
   auto q=turn(offset),n=turn(normal);
   set("variable.ef_x",q.x-offset.x);set("variable.ef_y",q.y-offset.y);set("variable.ef_z",q.z-offset.z);
   set("variable.ef_nx",n.x);set("variable.ef_ny",n.y);set("variable.ef_nz",n.z);
   set("variable.ef_roll",std::atan2(turn(right).y,turn(up).y)*57.2957795f);
   set("variable.ef_w",width);set("variable.ef_h",tall);
   set("variable.ef_u",u);set("variable.ef_v",v);
   HashedString effect(std::string("epicfight:fracture_")+std::string(tile)+plane);
   player.getLevel().addParticleEffect(effect,{wx+offset.x,pos.y+.5f+offset.y,wz+offset.z},vars);
  };
  bool stairs=std::string_view(type).ends_with("_stairs");
  int parts=stairs?2:1;
  float w=1.f/parts;
  for(int i=0;i<parts;++i)for(int j=0;j<parts;++j){
   float a=(i+.5f)*w-.5f,b=(j+.5f)*w-.5f,top=hit.mPos.y;
   if(stairs){
    auto quarter=surface(wx+a,wz+b);
    if(quarter.mType!=HitResultType::Tile)continue;
    top=quarter.mPos.y;
   }
   float h=top-pos.y;
   if(h<=0||h>1.001f)continue;
   face("_xz",{a,h-.498f,b},{0,1,0},{1,0,0},{0,0,-1},w,w,i*w,j*w);
   for(float s:{-1.f,1.f}){
    if(!stairs||s*a>0||h>.51f)
     face("_yz",{a+s*w*.5f,(h-1)*.5f,b},{s,0,0},{0,0,-s},{0,1,0},w,h,j*w,0);
    if(!stairs||s*b>0||h>.51f)
     face("_xy",{a,(h-1)*.5f,b+s*w*.5f},{0,0,s},{s,0,0},{0,1,0},w,h,i*w,0);
   }
  }
  ++count;
 }
 logger().info("EPIC_FRACTURE radius={} blocks={}",radius,count);
}
static constexpr std::array swordAudio{"epicfight.sword.swing","epicfight.sword.blade","epicfight.sword.blunt","epicfight.skill.roll","epicfight.sword.clash","epicfight.sword.eviscerate","epicfight.sword.sharp","epicfight.sword.sheath","item.trident.thunder","item.trident.riptide_3","item.trident.return","epicfight.sword.rod","epicfight.sword.swordmaster","epicfight.sword.technician","epicfight.sword.neutralize","epicfight.sword.tumble","epicfight.sword.rocket_jump","epicfight.sword.entity_move","epicfight.sword.hypervitality","epicfight.sword.forbidden_strength","epicfight.sword.adrenaline","epicfight.sword.vengeance",
 "epicfight.sword.adaptive_skin_increase","epicfight.sword.adaptive_skin_decrease","epicfight.sword.catharsis","epicfight.sword.emergency_escape","mob.wither.ambient","epicfight.sword.endurance",
 "epicfight.sword.small","epicfight.sword.hard","epicfight.sword.slam_light","epicfight.sword.slam_heavy"};
static_assert(swordAudio.size()<=32);
static_assert(swordAudio.size()<=std::numeric_limits<unsigned>::digits);
struct AttackMotion{
 epic::preview::Identity id{};
 std::string weapon;
 unsigned age{};
 double yaw{};
 double scale{1.};
 epic::collision::Vec start{};
 std::size_t index{};
 double rate{1},recovery{};
 unsigned hostAge{};
 bool thrust{},leap{};
 unsigned spinTicks{};
 double link{},offset{};
 bool drawDash{},leadImpulse{};
 epic::rush::Route route{};
 bool attached{},failedGrab{},tidal{},wet{};
 double pitch{};
 epic::meteor::Plan meteor{};
 unsigned phase{};
 bool meteorDue{},meteorSpent{};
 double clockAt(unsigned tick)const{return meteor?epic::meteor::time(tick,rate):offset+epic::innate::attackTime(tick,rate,link,spinTicks!=0);}
 bool locked()const{return id.actor&&clockAt(age)+1e-8<recovery;}
};
static AttackMotion dash;
static epic::movement::TidalLanding tidalLanding;
static epic::movement::BodyRecovery bodyRecovery;
// Only the movement direction crosses from the local input tick. The host
// chooses the action, cost, timeline, source clip and distance.
struct Roll {
 struct Request {
  epic::preview::Identity id{};
  epic::dodge::Direction direction{};
  std::int64_t time{};
  unsigned generation{};
 } request;
 AttackMotion motion{};
 bool backward{},quick{},lateral{};
 float modelYaw{};
 std::optional<float> initialYaw;
 double previousStep[2]{};
 epic::dodge::Indicator indicator{};
 unsigned parkourTicks{};
 bool locksActions()const{return parkourTicks||(motion.id.actor&&epic::dodge::locksActions(motion.hostAge,motion.recovery,quick));}
 bool active()const{return parkourTicks||(motion.id.actor&&epic::dodge::moving(motion.hostAge,motion.recovery));}
};
static Roll dodge;
struct Mover {
 epic::mover::Input input;
 epic::mover::State state;
 epic::mover::Event pending;
 bool host{},client{};

};
static Mover mover;
static std::atomic<bool> captureJump{};
struct SkillRequest {
 epic::preview::Identity id{};
 unsigned generation{};
 std::int64_t time{};
 bool dagger{};
 std::uint64_t aimed{};
 bool greatsword{},sword{},axe{},sharp{},tempo{},heart{},flurry{},dance{},spire{},batto{},rush{},lightning{},tidal{};
};
static SkillRequest skillRequest;
struct AttackHint {
 // The local swing can reach the host before the sprint update.
 SkillRequest request{};
 std::uint64_t target{};
 bool greatswordDash{};
};
static AttackHint attackHint;
static epic::innate::Liechtenauer stance;
static epic::innate::Eviscerate eviscerate;
static epic::innate::Whirlwind whirl;
static epic::innate::SweepingEdge edgeCharge;
static epic::innate::Guillotine axeCharge;
static epic::innate::WrathfulLightning lightningCharge;
static epic::innate::Tsunami tidalCharge;
static epic::innate::Allegiance loyaltyCharge;
static std::atomic<bool> recallAvailable{};
static std::atomic<std::int64_t> recallPressed{};
static unsigned recallLock{};
static epic::innate::TridentSkill tridentPower(::ItemStackBase const& item){
 if(item.getTypeName()!="minecraft:trident")return epic::innate::TridentSkill::none;
 if(!item.isEnchanted())return epic::innate::TridentSkill::spire;
 using Type=::Enchant::Type;
 auto lv=[&](Type t){return ::EnchantUtils::getEnchantLevel(t,item);};
 return epic::innate::tridentSkill(lv(Type::Riptide),lv(Type::Channeling),lv(Type::Loyalty));
}
static bool channeling(::ItemStack const& item){
 return tridentPower(item)==epic::innate::TridentSkill::lightning;
}
static bool riptide(::ItemStack const& item){
 return tridentPower(item)==epic::innate::TridentSkill::tsunami;
}
static epic::innate::SharpStab sharpCharge;
static epic::innate::Relentless gloveCharge;
static epic::innate::DancingEdge danceCharge;
static epic::innate::Battojutsu katana;
static epic::innate::Spire spireCharge;
static epic::innate::Heartpiercer heartCharge;
static epic::innate::BladeRush bladeCharge;
static epic::rush::Instability instability;
static unsigned rushWarning{},rushNotice{};
static epic::innate::RushingTempo tempoCharge;
static std::atomic<float> chargeMovement{1.f};
static thread_local float extraDamage{};
static std::atomic<bool> interceptAttack{},claimedMouse{},suppressSprint{};
static thread_local float measuredDamage{};
static void clearInnate(){
 tidalLanding={};bodyRecovery={};
 meteorLanding={};
 mover={};captureJump=false;
 recallAvailable=false;recallPressed=0;recallLock=0;loyaltyCharge={};
 strikeLayer=false;whirl={};edgeCharge={};axeCharge={};lightningCharge={};tidalCharge={};sharpCharge={};bladeCharge={};instability={};rushWarning=rushNotice=0;tempoCharge={};heartCharge={};spireCharge={};katana={};gloveCharge={};danceCharge={};chargeMovement=1.f;
 attackHint={};skillRequest={};stance={};eviscerate={};interceptAttack=false;claimedMouse=false;suppressSprint=false;
}
static bool climbing(Player const& p){
 return !p.isOnGround()&&!p.isSwimming()&&!p.isGliding()&&!p.getVehicle()&&p.onClimbableBlock();
}
static bool rollAllowed(Player const& p){
 if(climbing(p))return false;
 return p.isAlive()&&!p.isSleeping()&&!p.isBlocking()&&!p.isFlying()&&!p.isSwimming()&&
        !p.isInWater()&&!p.isGliding()&&!p.isSpectator()&&!p.getVehicle();
}
enum class StrikeHand {main,off,empty};
static thread_local StrikeHand strikeHand=StrikeHand::main;
static thread_local float attackScale=1.f;
static thread_local int negationPercent{};
static thread_local bool armorApplied{},lightningDamage{};
struct ArmorContact {
 ::Actor const* victim;
 ::ActorUniqueID attacker;
 std::optional<::ActorUniqueID> projectile;
 int negation;
 int impaling{},breach{};
 float impact=.5f;
 bool applied{};
 bool matches(::Actor const* actor,::ActorDamageSource const& source)const{
  using Cause=::SharedTypes::Legacy::ActorDamageCause;
  if(victim!=actor||!source.isEntitySource()||source.getEntityUniqueID()!=attacker)return false;
  if(!projectile)return source.mCause==Cause::EntityAttack;
  return source.mCause==Cause::Projectile&&source.getDamagingEntityUniqueID()==*projectile;
 }
};
static thread_local ArmorContact* armorContact{};
struct ArmorScope {
 ArmorContact* previous=armorContact;
 explicit ArmorScope(ArmorContact& contact){armorContact=&contact;}
 ~ArmorScope(){armorContact=previous;}
};
static thread_local Mob const* dashAttacker{};
static thread_local Actor const* dashTarget{};
static float preciseHealth(Actor const& actor){
 auto health=actor.getAttribute(::SharedAttributes::HEALTH());
 auto const* value=health.mPtr;
 if(!value)return float(actor.getHealth());
 float current=value->mCurrentValue;
 if(actor.isPlayer()){
  float displayed=float(actor.getHealth());
  if(!std::isfinite(current)||std::abs(current-displayed)>=1.f)return displayed;
 }
 return current;
}
LL_TYPE_INSTANCE_HOOK(DashDamage,ll::memory::HookPriority::Normal,Mob,&Mob::calculateAttackDamage,float,
 ::Actor const& target,::CalculateAttackDamageSettings const& settings){
 if(this!=dashAttacker||&target!=dashTarget)return origin(target,settings);
 auto adjusted=settings;
 auto const& stack=strikeHand==StrikeHand::main?getCarriedItem():getOffhandSlot();
 auto bonus=strikeHand==StrikeHand::empty?std::optional<float>(0.f):epic::armor::itemBonus(stack.getTypeName());
 if(bonus&&adjusted.mApplyCarriedItemBonus){
  adjusted.mApplyCarriedItemBonus=false;
  adjusted.mBonusDamage+=*bonus;
 }
 float enchantment=0.f;
 bool applyEnchant=adjusted.mApplyCarriedItemEnchantBonus;
 if(strikeHand!=StrikeHand::main)adjusted.mApplyCarriedItemEnchantBonus=false;
 if(applyEnchant&&strikeHand!=StrikeHand::empty&&stack.isEnchanted()){
  using Type=::Enchant::Type;
  auto level=[&](Type type){return ::EnchantUtils::getEnchantLevel(type,stack);};
  int sharp=level(Type::Sharpness),smite=level(Type::Smite),bane=level(Type::BaneOfArthropods);
  int impaling=stack.getTypeName()=="minecraft:trident"?level(Type::Impaling):0;
  if(impaling>0){
   adjusted.mApplyCarriedItemEnchantBonus=false;
   enchantment=epic::armor::impalingBonus(target.getTypeName(),impaling);
  }else if(sharp>0||smite>0||bane>0){
   adjusted.mApplyCarriedItemEnchantBonus=false;
   auto name=target.getTypeName();
   enchantment=epic::armor::enchantedBonus(sharp,smite,bane,
    target.hasCategory(ActorCategory::Undead)||epic::armor::undead(name),
    target.hasCategory(ActorCategory::Arthropod)||epic::armor::arthropod(name));
  }
 }
 auto traits=traitsOf(*this);
 float attribute=traits.attribute();
 auto amount=(origin(target,adjusted)*attribute+enchantment)*traits.damage(preciseHealth(*this),getMaxHealth());
 if(!(amount>0.f)||!std::isfinite(amount))return amount;
 measuredDamage=amount*attackScale+extraDamage;
 return measuredDamage;
}
// Redirect only the weapon wear call for this contact. Avoid moving
// inventory slots while Bedrock is notifying the target of the hit.
LL_TYPE_INSTANCE_HOOK(OffhandWear,ll::memory::HookPriority::Normal,ItemStackBase,&ItemStackBase::hurtAndBreak,bool,
 int amount,::Actor* owner){
 if(strikeHand==StrikeHand::main||owner!=dashAttacker||!owner||amount!=1||
    this!=static_cast<ItemStackBase const*>(&owner->getCarriedItem()))return origin(amount,owner);
 if(strikeHand==StrikeHand::off){
  auto const& off=owner->getOffhandSlot();
  if(epic::armor::pairedWeapon(getTypeName(),off.getTypeName())){
   ::ItemStack copy(off);
   copy.hurtAndBreak(amount,owner);
   owner->setOffhandSlot(copy);
  }
 }
 // The original stack remains intact, including when the offhand breaks.
 return false;
}
static void wearWeapon(::ItemStack& stack,::Mob& owner){
 auto* item=stack.mItem.get();
 if(!item)return;
 auto limit=item->getMaxDamage(),before=stack.getDamageValue();
 stack.hurtAndBreak(1,&owner);
 if(!stack.isNull()&&epic::armor::spent(before,stack.getDamageValue(),limit))stack.remove(1);
}
// ComponentItem can receive a temporary stack. Resolve the attacking
// hand here, before a pointer comparison against the carried slot.
LL_TYPE_INSTANCE_HOOK(MeleeWear,ll::memory::HookPriority::Normal,ComponentItem,&ComponentItem::$hurtActor,void,
 ::ItemStack& stack,::Actor& target,::Mob& attacker){
 if(dashAttacker==&attacker&&dashTarget==&target&&epic::armor::swordWear(stack.getTypeName())){
  if(strikeHand==StrikeHand::main)wearWeapon(stack,attacker);
  else if(strikeHand==StrikeHand::off){
   auto const& off=attacker.getOffhandSlot();
   if(epic::armor::pairedWeapon(stack.getTypeName(),off.getTypeName())){
    ::ItemStack copy(off);
    wearWeapon(copy,attacker);
    attacker.setOffhandSlot(copy);
   }
  }
  return;
 }
 origin(stack,target,attacker);
}
static void enduranceBeforeDamage(Player& player,::ActorDamageSource const& source);
// Only the one validated host contact in the current attack may
// substitute the armor stage. Preserve the ordinary durability,
// resistance and absorption paths for the target.
LL_TYPE_INSTANCE_HOOK(AttackArmor,ll::memory::HookPriority::Normal,Mob,&Mob::getDamageAfterArmorReduction,float,
 ::ActorDamageSource const& source,float amount){
 if(amount<0.f&&enduranceShield.equipped&&!enduranceShield.remaining&&isPlayer())
  enduranceBeforeDamage(static_cast<Player&>(static_cast<Mob&>(*this)),source);
 auto native=origin(source,amount);
 auto* contact=armorContact&&armorContact->matches(this,source)?armorContact:nullptr;
 if(!(amount<0.f)||!(native<0.f)||!std::isfinite(native))return native;
 if(contact){if(contact->applied)return native;}
 else if(this!=dashTarget||!dashAttacker||armorApplied||
    source.mCause!=(lightningDamage?::SharedTypes::Legacy::ActorDamageCause::Lightning:
                                    ::SharedTypes::Legacy::ActorDamageCause::EntityAttack)||!source.isEntitySource()||
    getLevel().fetchEntity(source.getEntityUniqueID(),false)!=dashAttacker)return native;
 epic::armor::Defense armor;
 for(int i=0;i<4;++i){
  auto const& piece=getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i));
  if(!armor.add(piece.isNull()?epic::armor::strayCloth(getTypeName(),i):std::string_view(piece.getTypeName())))return native;
 }
 armor.natural(getTypeName(),getArmorValue());
 int bypass=contact?contact->negation:negationPercent;
 auto input=contact&&contact->impaling?epic::armor::thrownDelta(amount,getTypeName(),contact->impaling):amount;
 if(input!=amount)logger().info("EPIC_IMPALING target={} level={} native={} input={}",getTypeName(),contact->impaling,-amount,-input);
 int breach=contact?contact->breach:0;
 if(!contact&&!lightningDamage&&strikeHand!=StrikeHand::empty){
  auto const& used=strikeHand==StrikeHand::main?dashAttacker->getCarriedItem():dashAttacker->getOffhandSlot();
  if(used.isEnchanted())breach=::EnchantUtils::getEnchantLevel(::Enchant::Type::Breach,used);
 }
 auto reduced=armor.healthDelta(input,bypass,breach);
 if(!reduced)return native;
 if(contact)contact->applied=true;
 else {armorApplied=true;measuredDamage=-*reduced;}
 logger().info("EPIC_ARMOR input={} native={} points={} toughness={} bypass={} output={} breach={}",
               -input,-native,armor.points,armor.toughness,bypass,-*reduced,breach);
 return *reduced;
}
// This stage follows armor. Limit the override to the corresponding
// source and victim, leaving unrelated sources and custom armor alone.
LL_TYPE_INSTANCE_HOOK(MeleeProtection,ll::memory::HookPriority::Normal,Mob,&Mob::$getDamageAfterEnchantReduction,float,
 ::ActorDamageSource const& source,float amount){
 auto native=origin(source,amount);
 auto* contact=armorContact&&armorContact->matches(this,source)?armorContact:nullptr;
 if(!(amount<0.f)||!std::isfinite(amount))return native;
 if(contact){if(!contact->applied)return native;}
 else if(this!=dashTarget||!dashAttacker||!armorApplied||
    source.mCause!=(lightningDamage?::SharedTypes::Legacy::ActorDamageCause::Lightning:
                                    ::SharedTypes::Legacy::ActorDamageCause::EntityAttack)||!source.isEntitySource()||
    getLevel().fetchEntity(source.getEntityUniqueID(),false)!=dashAttacker)return native;
 int protection=0;
 for(int i=0;i<4;++i){
  auto const& item=getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i));
  if(!item.isEnchanted())continue;
  protection+=::EnchantUtils::getEnchantLevel(::Enchant::Type::Protection,item);
  if(contact&&contact->projectile)protection+=2*::EnchantUtils::getEnchantLevel(::Enchant::Type::ProjectileProtection,item);
 }
 auto delta=protection>0?epic::armor::protectedDelta(amount,protection):native;
 if(!contact&&std::isfinite(delta)&&delta<=0.f)measuredDamage=-delta;
 return delta;
}
static std::shared_ptr<SwordPoseAssets const> swordPoses;
static std::atomic<std::shared_ptr<SwordPoseAssets const>> renderAssets;
static epic::weaponpreview::Clock previewClock;
static std::string previewMain,previewOff;
static epic::rig::Sample previewScratch;
static epic::rig::Sample collisionPoseScratch;
static epic::render::Mailbox renderMailbox;
static std::array<std::atomic<bool>,epic::cache::maxClips> writtenClips{};
static void resetWrittenClips(){for(auto& value:writtenClips)value.store(false,std::memory_order_relaxed);}
static bool previewReported=false,sweepReported=false;
static epic::sweep::Samples sweepScratch;
static bool worldProbe=false;
static std::atomic<bool> hostSwordEnabled{false};
static std::atomic<bool> resourcePlayback{false};
static std::atomic<bool> worldWeapons{false};
static bool activeWorld(){return !resourcePlayback.load()||worldWeapons.load();}
struct HostSlot{
 epic::preview::Identity identity{};
 epic::targetedsword::State state;
 epic::targetedsword::ThrustHit thrust;
 std::chrono::steady_clock::time_point last{};
};
static std::array<HostSlot,32> hostSlots{};
static thread_local epic::targetedsword::ReplayGate* hostReplay=nullptr;
static HostSlot* hostSlot(epic::preview::Identity id,bool create){
 if(!id.actor)return nullptr;
 auto now=std::chrono::steady_clock::now();HostSlot* free=nullptr;HostSlot* match=nullptr;
 for(auto& slot:hostSlots){
  // A transfer must cancel the previous dimension's pending strike, even
  // when the destination has no slot. Preserve the state serial on reuse
  // so an outstanding contact cannot match a recycled slot accidentally.
  if(slot.identity.actor&&(now-slot.last>std::chrono::seconds(5)||
     (slot.identity.actor==id.actor&&slot.identity.dimension!=id.dimension))){
   slot.state.clear();slot.identity={};slot.last={};
  }
  if(slot.identity==id)match=&slot;
  if(!slot.identity.actor&&!free)free=&slot;
 }
 if(match){match->last=now;return match;}
 if(!create||!free)return nullptr;
 free->identity=id;free->thrust={};free->last=now;return free;
}
static epic::collision::StrikeLedger worldLedger;
static std::optional<epic::worldsword::ActorPose> previousWorldPose;
static epic::preview::Identity previousWorldIdentity{};
template<class> inline constexpr bool unsupportedSdk=false;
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
template<class L> static std::optional<std::size_t> queryActors(L& level,epic::preview::Identity id,epic::collision::Box broad,std::span<epic::collision::Target> out){
 if constexpr(requires{level.getRuntimeActorList();}){
  auto actors=level.getRuntimeActorList();
  // Diagnostic only; never issue attacks on this list.
  if(actors.size()>4096)return {};
  std::size_t n=0;
  for(auto* actor:actors){
   if(!actor||!actor->isAlive()||!actor->hasRuntimeID()||static_cast<int>(actor->getDimensionId())!=id.dimension)continue;
   auto target=static_cast<std::uint64_t>(actor->getRuntimeID().rawID);
   if(target==id.actor)continue;
   auto bounds=actorBounds(*actor);if(!bounds||!epic::worldsword::overlap(broad,*bounds))continue;
   if(n==out.size())return {};
   out[n++]={target,*bounds};
  }
  return n;
 }else return {};
}
template<class A> static std::optional<std::size_t> queryLocalActors(A& actor,epic::preview::Identity id,epic::collision::Box broad,std::span<epic::collision::Target> out){
 if constexpr(requires{actor.getLevel();}){
  auto&& level=actor.getLevel();
  if constexpr(std::is_pointer_v<std::remove_reference_t<decltype(level)>>){
   if(!level)return {};
   return queryActors(*level,id,broad,out);
  }else return queryActors(level,id,broad,out);
 }else return {};
}
namespace gear=epic::weapons;
static std::atomic<int> tooltipKey{VK_LSHIFT};
static std::string_view keyLabel(int);
static std::mutex hoverMutex;
static epic::tooltip::Context hoverContext{};
static epic::tooltip::Passives hoverPassives{};
LL_TYPE_INSTANCE_HOOK(WeaponTooltip,ll::memory::HookPriority::Normal,ItemStackBase,&ItemStackBase::getFormattedHovertext,
 ::Bedrock::Safety::RedactableString,::Level& level,bool category){
 auto text=origin(level,category);
 if(!enabled||!battle)return text;
 auto name=getTypeName();
 if(gear::classify(name)==gear::Family::unknown)return text;
 int knockback=isEnchanted()?::EnchantUtils::getEnchantLevel(::Enchant::Type::Knockback,*this):0;
 auto ctx=[](){std::lock_guard guard(hoverMutex);return hoverContext;}();
 auto suffix=epic::tooltip::describe(name,ctx,knockback);
 if(int key=tooltipKey.load();key&&!suffix.empty()){
  auto info=epic::tooltip::skill(name,ctx.off,tridentPower(*this));
  if(!info.name.empty()){
   bool held=(GetAsyncKeyState(key)&0x8000)!=0;
   if(held)suffix.clear();
   suffix+=epic::tooltip::detail(info,keyLabel(key),held);
  }
 }
 if(!suffix.empty())text+=suffix;
 return text;
}
static bool melee(std::string_view id){
 auto family=gear::classify(id);
 return (family!=gear::Family::FIST||id=="epicfight:glove")&&gear::combo(family,gear::style(family,gear::Family::unknown));
}
static epic::arsenal::Loadout loadout(Player const& player){
 epic::arsenal::Loadout kit;
 kit.off=gear::classify(player.getOffhandSlot().getTypeName());
 kit.mounted=player.getVehicle()!=nullptr;
 bool local=player.hasRuntimeID()&&
  localIdentity.actor==static_cast<std::uint64_t>(player.getRuntimeID().rawID)&&localIdentity.dimension==static_cast<int>(player.getDimensionId());
 if(local){
  kit.traits=traitsOf(player);
  if(kit.traits.has(epic::skills::Id::berserker)){kit.hp=preciseHealth(player);kit.maxHp=player.getMaxHealth();}
 }
 kit.ochs=local&&stance.active();
 kit.sheathed=local&&katana.sheathed();
 kit.air=!player.isOnGround()&&!kit.mounted;
 for(int i=0;i<4;++i){
  auto slot=static_cast<::SharedTypes::Legacy::ArmorSlot>(i);
  kit.addArmor(player.getArmor(slot).getTypeName(),slot==::SharedTypes::Legacy::ArmorSlot::Torso);
 }
 return kit;
}
static bool previewMovementEligible(Player const& p){
 if(p.isInWater()&&riptide(p.getCarriedItem()))return !p.isGliding()&&!p.isFlying()&&!p.isSpectator();
 return epic::preview::movementEligible(p.isSwimming(),p.isGliding(),p.isInWater(),p.isFlying(),p.isSpectator());
}
static bool restrictedRide(Player const& p){
 auto* ride=p.getVehicle();
 if(!ride||p.isSpectator())return false;
 auto const& item=p.getCarriedItem().getTypeName();
 if(!melee(item)&&!(everyday&&(item.empty()||item=="minecraft:air")))return false;
 return !gear::mountedStrike(ride->getTypeName(),ride->getStatusFlag(::ActorFlags::Saddled),gear::classify(item));
}
static bool eligibleWeapon(Player const& p){
 if(!p.isAlive()||!p.hasRuntimeID()||p.isSleeping()||p.isBlocking()||!previewMovementEligible(p))return false;
 auto const& item=p.getCarriedItem().getTypeName();
 if(item=="minecraft:trident"&&p.getItemUseDuration()>0)return false;
 if(!melee(item)&&!(everyday&&(item.empty()||item=="minecraft:air")))return false;
 return !restrictedRide(p);
}
static bool hostEligible(Player const& p){return activeWorld()&&!p.isClientSide()&&eligibleWeapon(p);}
static ::ActorHurtResult noHostHit(){
 ::ActorHurtResult result{};result.mType=::ActorHurtResult::Type::NotHurt;return result;
}
// AttackResult.shouldCount includes a processed strike even when
// resistance absorbs the damage. A guard intercepts before processing.
static bool countsAsStrike(::ActorHurtResult const& result,bool blocked=false){
 return blocked||bool(result)||result.mType!=::ActorHurtResult::Type::NotHurt;
}
// Server AI and attack callbacks are synchronous with the integrated
// host. Store runtime IDs on that thread only. Never keep an Actor pointer.
struct MobReactions {
 unsigned epoch{};
 epic::preview::Identity owner{};
 std::unordered_map<std::uint64_t,epic::stun::MobState> victims;
 epic::stun::MobState& observe(::Actor& mob,std::uint64_t id,double* weight=nullptr){
  auto& state=victims[id];
  float worn=0;
  bool equipped=!mob.getCarriedItem().isNull()||!mob.getOffhandSlot().isNull();
  for(int i=0;i<4;++i){
   auto const& piece=mob.getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i));
   auto const& name=piece.getTypeName();
   auto item=piece.isNull()?epic::armor::strayCloth(mob.getTypeName(),i):std::string_view(name);
   if(item.empty())continue;
   equipped=true;
   worn+=epic::stun::armorValue(item);
   if(weight)*weight+=epic::arsenal::armor(item);
  }
  state.observe(epic::stun::baseArmor(mob.getTypeName()),worn,equipped);
  return state;
 }
 void tick(epic::preview::Identity player,unsigned gen){
  if(epoch!=gen||owner!=player||!battle){
   victims.clear();epoch=gen;owner=player;
  }
  std::erase_if(victims,[](auto const& entry){
   auto const& state=entry.second;
   return !state.observed&&!state.remaining&&!state.falling;
  });
  for(auto& [id,state]:victims){
   state.advance();
   state.observed=false;
  }
 }
 bool held(std::uint64_t id,bool heavyOnly=false)const{
  auto it=victims.find(id);
  return it!=victims.end()&&it->second.remaining&&(!heavyOnly||it->second.heavy);
 }
 bool down(std::uint64_t id)const{
  auto it=victims.find(id);
  return it!=victims.end()&&it->second.down();
 }
 bool blocked(::Mob const& mob)const{
  return !victims.empty()&&enabled&&battle&&hostSwordEnabled&&activeWorld()&&epoch==generation&&
         !mob.isClientSide()&&!mob.isPlayer()&&mob.hasRuntimeID()&&owner.dimension==int(mob.getDimensionId())&&
         held(std::uint64_t(mob.getRuntimeID().rawID));
 }
};
static thread_local MobReactions reactions;
static std::atomic<bool> undeadEnabled{},extraMobsReady{},mobCombat{true},mobDiagnostics{};
struct UndeadGroup{
 std::unordered_map<std::uint64_t,epic::undead::Series> nearby;
 epic::preview::Identity owner{};
 unsigned gen{},tick{};
 std::uint64_t striking{};
 epic::stun::Kind blow{};
 float blowImpact{};
 std::optional<float> defenderImpulse;
 bool guarded{},finishing{};
 bool controls(::Mob const& mob,bool posing=false)const{
  if(!mobCombat||!undeadEnabled||!enabled||!hostSwordEnabled||!battle||gen!=generation.load()||!activeWorld()||
     mob.isClientSide()||mob.isPlayer()||!mob.hasRuntimeID()||int(mob.getDimensionId())!=owner.dimension)return false;
  auto name=mob.getTypeName();
  if(!epic::undead::known(name)||(epic::undead::body(name)!=epic::undead::Body::standard&&!extraMobsReady))return false;
  // Every known mob keeps Java's motions. Only some also use its attacks.
  if(posing)return true;
  auto* ride=mob.getVehicle();
  auto style=epic::undead::rider(name,mob.getCarriedItem().getTypeName(),mob.getOffhandSlot().getTypeName(),
                                ride?std::string_view(ride->getTypeName()):std::string_view{});
  return style.pattern!=epic::undead::Pattern::native&&style.pattern!=epic::undead::Pattern::archer;
 }
};
static thread_local UndeadGroup undead;
// Discover mobs from the client's tracked actors. A server-side distance
// cutoff can drop a visible mob or send a track before its spawn arrives.
// Only IDs cross threads. The host resolves and validates every actor.
struct TrackedMobs {
 std::mutex mutex;
 epic::preview::Identity owner{};
 unsigned gen{},serial{};
 std::vector<std::uint64_t> ids;
 void observe(LocalPlayer& player,epic::preview::Identity id,unsigned epoch){
  static thread_local std::vector<std::uint64_t> next;
  next.clear();
  for(auto* actor:player.getLevel().getRuntimeActorList()){
   if(!actor||!actor->hasRuntimeID()||actor->isPlayer()||!actor->hasCategory(::ActorCategory::Mob)||
      !actor->isAlive()||int(actor->getDimensionId())!=id.dimension||
      !epic::undead::known(actor->getTypeName()))continue;
   next.push_back(std::uint64_t(actor->getRuntimeID().rawID));
  }
  std::lock_guard lock(mutex);
  ids.swap(next);owner=id;gen=epoch;
  if(++serial==0)++serial;
 }
 unsigned refresh(UndeadGroup& group){
  std::lock_guard lock(mutex);
  if(owner!=group.owner||gen!=group.gen)return 0;
  for(auto id:ids)group.nearby[id].seen=serial;
  return serial;
 }
};
static TrackedMobs trackedMobs;
// Catch native arrows and attacks outside the animation replay as well.
// Replay and mob contacts have already classified the exact clip below.
namespace witherfight {
 static bool shielded(::Mob&,::ActorDamageSource const&);
 static bool controls(::Actor&);
 static bool bodyHit(Player&,::ActorDamageSource const&);
 static bool skullImpact(::Actor&,::HitResult const&);
}
namespace dragonfight {
 static void emitBreath(LocalPlayer&);
 static bool shielded(::Mob&,::ActorDamageSource const&);
 static bool controls(::Actor&);
 static bool bodyHit(Player&,::ActorDamageSource const&);
}
LL_TYPE_INSTANCE_HOOK(ProneDamage,ll::memory::HookPriority::Normal,Mob,&Mob::$_hurt,::ActorHurtResult,
 ::ActorDamageSource const& source,float damage,::HurtParameters const& params){
 using Cause=::SharedTypes::Legacy::ActorDamageCause;
 if(damage>0&&(dragonfight::shielded(*this,source)||witherfight::shielded(*this,source)))return noHostHit();
 if(damage>0&&reactions.blocked(*this)&&reactions.down(std::uint64_t(getRuntimeID().rawID))){
  bool replay=hostReplay&&dashTarget==this&&source.mCause==Cause::EntityAttack&&dashAttacker&&
              source.isEntitySource()&&getLevel().fetchEntity(source.getEntityUniqueID(),false)==dashAttacker;
  bool finish=undead.finishing&&armorContact&&armorContact->matches(this,source);
  if(epic::stun::blocksProne<Cause>(source.mCause,source.isEntitySource(),replay||finish)){
   if(mobDiagnostics)logger().info("EPIC_KNOCKDOWN_BLOCK id={} native={}",getRuntimeID().rawID,int(Cause(source.mCause)));
   return noHostHit();
  }
 }
 return origin(source,damage,params);
}
LL_TYPE_INSTANCE_HOOK(StunMovement,ll::memory::HookPriority::Normal,Mob,&Mob::isAbleToMove,bool){
 if(reactions.blocked(*this)){
  auto id=std::uint64_t(getRuntimeID().rawID);
  auto& state=reactions.victims.at(id);
  if(!state.moveBlocked){
   logger().info("EPIC_STUN_MOVE id={} remaining={}",id,state.remaining);
   state.moveBlocked=true;
  }
  return false;
 }
 if(!undead.nearby.empty()&&undead.controls(*this)){
  auto it=undead.nearby.find(std::uint64_t(getRuntimeID().rawID));
  if(it!=undead.nearby.end()&&it->second.attacking())return false;
 }
 return origin();
}
LL_TYPE_INSTANCE_HOOK(StunAttack,ll::memory::HookPriority::Normal,Mob,&Mob::$attack,::ActorHurtResult,
 ::Actor& target,::SharedTypes::Legacy::ActorDamageCause const& cause){
 if(reactions.blocked(*this)){
  logger().info("EPIC_STUN_BLOCK id={}",getRuntimeID().rawID);
  return noHostHit();
 }
 if(cause==::SharedTypes::Legacy::ActorDamageCause::EntityAttack&&target.hasRuntimeID()&&undead.controls(*this)){
  auto id=std::uint64_t(getRuntimeID().rawID);
  if(undead.striking!=id){
   if(target.isPlayer()&&undead.owner.actor==std::uint64_t(target.getRuntimeID().rawID)){
    undead.nearby.try_emplace(id);
    return noHostHit();
   }
   // Only suppress native melee on a tracked mob's actual opponent.
   if(undead.nearby.contains(id)&&target.hasCategory(ActorCategory::Mob)&&
      *mTargetId==target.getOrCreateUniqueID())return noHostHit();
   return origin(target,cause);
  }
  undead.striking=0;
 }
 return origin(target,cause);
}
static constexpr char modId[]="fABsEpicFight";
static ModMenuApi const* menuApi(){
 auto dll=GetModuleHandleW(L"ModMenuBE.dll");
 auto get=dll?reinterpret_cast<ModMenu_GetApiFn>(GetProcAddress(dll,"ModMenu_GetApi")):nullptr;
 return get?get(1):nullptr;
}
namespace aim=epic::targeting;
#include "camera_setup.inl"
struct Binding {
 char const* id;
 char const* title;
 int initial;
 std::atomic<int> key;
 aim::Button button;
 Binding(char const* id,char const* title,int initial):id(id),title(title),initial(initial),key(initial){}
 bool down() const {return button.down();}
 bool press(){return button.press();}
};
static Binding bindings[]{
 {"target_lock","Lock-on",VK_MBUTTON},{"target_left","Switch left",VK_LEFT},
 {"target_right","Switch right",VK_RIGHT},{"target_free","Free shift",VK_XBUTTON2},
 {"guard_key","Guard",VK_RBUTTON},{"attack_key","Extra attack key",0},
 {"mode_key","Switch combat mode",VK_XBUTTON1},{"settings_key","Open EpicFight settings",0},
 {"dodge_key","Dodge",VK_LMENU},{"innate_key","Weapon innate skill",VK_LBUTTON},
 {"skills_key","Skills",'K'},{"mover_key","Mover",VK_SPACE},
 {"primary_attack","Attack",VK_LBUTTON},{"emote_wheel","Emotes",'Y'},
 {"camera_setup","TPS Setup",VK_F7}
};
static std::atomic<std::int64_t> skillsPressed{},bookPressed{};
static std::atomic<bool> holdingBook{};
static std::atomic<epic::skills::Id> learnedGuard{},learnedMover{};
static std::atomic<epic::skills::Id> learnedDodge{};
static epic::parcool::Snapshot parcoolView;
static epic::parcool::DodgeQueue parkourRequests;
static epic::parcool::FlipQueue parkourFlips;
static void resetParkour()noexcept{parcoolView.reset();parkourRequests.reset();parkourFlips.reset();}
static thread_local epic::skills::Id parcoolSlot{};
static std::uint32_t parcoolDodge(epic::skills::Id id)noexcept{
 using enum epic::skills::Id;
 return id==none?EPIC_PARCOOL_NONE:id==roll?EPIC_PARCOOL_ROLL:id==step?EPIC_PARCOOL_STEP:EPIC_PARCOOL_OTHER;
}
extern "C" __declspec(dllexport) std::uint32_t EpicFight_ParcoolV1(
 std::uint64_t actor,std::int32_t dimension,EpicFightParcoolStateV1* out)noexcept{
 auto gen=generation.load();
 auto combat=battle.load();
 bool available=enabled&&activeWorld()&&hostSwordEnabled&&guardAvailable;
 return parcoolView.read({actor,dimension,gen,nowMillis(),combat},available,bindings[8].key.load(),out);
}
extern "C" __declspec(dllexport) std::uint32_t EpicFight_ParcoolFlipV1(
 std::uint64_t actor,std::int32_t dimension,std::uint32_t gen,std::uint32_t direction)noexcept{
 EpicFightParcoolStateV1 snapshot{};
 snapshot.structSize=sizeof(snapshot);
 if(!EpicFight_ParcoolV1(actor,dimension,&snapshot)||gen!=generation.load())return 0;
 return parkourFlips.offer({actor,dimension,gen,nowMillis(),battle.load()},direction,snapshot);
}
extern "C" __declspec(dllexport) std::uint32_t EpicFight_ParcoolDodgeV1(
 std::uint32_t operation,EpicParcoolDodgeV1 const* data)noexcept{
 if(!data||data->structSize!=sizeof(*data)||data->apiVersion!=1)return EPC_DENIED;
 EpicFightParcoolStateV1 snapshot{};
 snapshot.structSize=sizeof(snapshot);
 if(operation==EPC_OFFER&&!EpicFight_ParcoolV1(data->actor,data->dimension,&snapshot))return EPC_DENIED;
 return parkourRequests.exchange(operation,*data,{data->actor,data->dimension,generation.load(),nowMillis(),battle.load()},&snapshot);
}
static ll::event::ListenerPtr keyboardListener,mouseListener,previewListener,hudListener,leaveListener,commandListener;
namespace skillmenu { static void registerCommands(); }
static thread_local std::unordered_map<mce::UUID,epic::skills::SlotLocks> skillSessions;
static std::int64_t hudTime{};
static unsigned hudGeneration{};
static epic::hud::Frame hudFrame;
static float previousStamina=15.f;
static std::atomic<bool> inputActive{},keyEvents{},mouseEvents{},treeRegistered{},treeProvider{},treeOpen{},treeScene{};
static std::atomic<bool> bloodEffects{true};
static std::atomic<bool> targetEnabled{true},targetIndicator{true},targetGuide{true},targetSnap{true};
static std::atomic<int> mouseTravel{};
static std::atomic<aim::Id> selectedTarget{},highlightTarget{},combatTarget{};
#include "emote_wheel.inl"
#include "skill_editor.inl"
#include "trail_light.inl"
#include "trail_view.inl"
LL_TYPE_INSTANCE_HOOK(TrailLightSnapshot,ll::memory::HookPriority::Normal,::ParticleSystemEngine,
 &::ParticleSystemEngine::tick,void,float delta,bool paused){
 origin(delta,paused);
 if(!enabled||!battle||mBeingDestroyed||!ribbons::active())return;
 auto const& grid=mLightTextureData.get();
 auto const& white=grid[15][15];
 if(white.r<=0.f&&white.g<=0.f&&white.b<=0.f)return;
 auto snap=std::make_shared<particlelight::Snapshot>();
 snap->engine=this;
 snap->grid=grid;snap->epoch=generation.load();
 particlelight::latest.store(std::move(snap));
}
static void suspendInput(){
 skillpanel::close();skillsPressed=0;
 wheel::reset();
 inputActive=false;mouseTravel=0;interceptAttack=false;claimedMouse=false;walkRequested=false;
 for(auto& b:bindings)b.button.clear();
}
static void dispatchButton(int code,bool down){
 if(!code||!inputActive)return;
 for(auto& b:bindings)if(b.key==code)b.button.update(down);
}
namespace indicators {static void render(::UIRenderContext&,float,float);}
static void drawOutline(::MinecraftUIRenderContext&,float,float,int,int);
static std::atomic<std::uint64_t> linkedActor{};
static std::atomic<bool> linkedWorldEnded{};
static void drawBattleHud(ll::event::AfterUIRenderEvent& event){
 if(linkedWorldEnded)return;
 if(!enabled||!inputActive||!resourcePlayback||!activeWorld())return;
 if(tps::editing||treeOpen)return;
 if(skillpanel::opened){
  auto name=event.screenView().getScreenName();
  if(name=="hud_screen"||name=="hud.hud_screen"){
   auto& ui=event.uiRenderContext();
   auto gui=ui.mClient.getGuiData();
   if(gui->mScreenSizeDataValid){
    auto size=*gui->mScreenSizeData->clientUIScreenSize;
    if(size.x>0&&size.y>0)skillpanel::render(ui,size.x,size.y);
   }
  }
  return;
 }
 if(!wheel::opened){
  auto name=event.screenView().getScreenName();
  if(name=="hud_screen"||name=="hud.hud_screen"){
   auto& ui=event.uiRenderContext();
   auto gui=ui.mClient.getGuiData();
   if(!ui.mClient.getOptions().getHideHud()&&gui->mScreenSizeDataValid){
    auto size=*gui->mScreenSizeData->clientUIScreenSize;
    if(size.x>=120&&size.y>=48){
     indicators::render(ui,size.x,size.y);
     tps::crosshair(ui,size.x,size.y);
    }
   }
  }
 }
 if(!battle&&!wheel::opened)return;
 epic::hud::Frame frame;
 {
  std::unique_lock lock(previewMutex,std::try_to_lock);
  if(!lock||hudGeneration!=generation.load())return;
  auto age=nowMillis()-hudTime;
  if(age<0||age>=300)return;
  frame=hudFrame;
  frame.stamina=std::lerp(previousStamina,frame.stamina,std::min(1.f,float(age)/50.f));
 }
 auto screen=event.screenView().getScreenName();
 if(screen!="hud_screen"&&screen!="hud.hud_screen")return;
 auto& client=event.uiRenderContext().mClient;
 bool hideHud=client.getOptions().getHideHud();
 auto gui=client.getGuiData();
 if(!gui->mScreenSizeDataValid)return;
 auto size=*gui->mScreenSizeData->clientUIScreenSize;
 if(!(size.x>=120&&size.y>=48))return;
 ::UIRenderContext& ui=event.uiRenderContext();
 if(wheel::opened){if(!hideHud)wheel::render(ui,size.x,size.y);return;}
 if(!battle)return;
 if(!hideHud)ribbons::render(event.uiRenderContext(),size.x,size.y);
 auto pixels=*gui->mScreenSizeData->clientScreenSize;
 drawOutline(event.uiRenderContext(),size.x,size.y,int(pixels.x),int(pixels.y));
 if(hideHud)return;
 if(!frame.bar()&&!frame.skill()&&!frame.leaping&&!frame.passive())return;
 ::HashedString material("ui_textured_and_glcolor");
 ::mce::Color white(1.f,1.f,1.f,1.f);
 if(frame.bar()){
  auto tex=ui.getTexture(::ResourceLocation{::Core::PathView("textures/particle/epicfight_battle")},false);
  auto* data=tex.mClientTexture.get();
  if(data&&data->mIsMissingTexture!=::IsMissingTexture::Yes){
   auto fraction=frame.fill();
   auto bar=[&](float y,float fill){
    float w=std::floor(118.f*fill);
    if(w>0)ui.drawImage(*data->mClientTexture,{size.x-120.f,size.y-10.f},{w,4.f},
                        {2.f/255.f,y/255.f},{std::floor(237.f*fill)/255.f,9.f/255.f},false);
   };
   bar(38,1);bar(47,fraction);
   ui.flushImages(::mce::Color(1.f,fraction,.25f,1.f),1.f,material);
  }
 }
 if(frame.passive()){
  float x=size.x-70.f,y=size.y-42.f;
  auto icon=[&](::Core::PathView path,unsigned value,unsigned color=0,bool counter=false){
   auto tex=ui.getTexture(::ResourceLocation{path},false);
   auto* data=tex.mClientTexture.get();
   if(!data||data->mIsMissingTexture==::IsMissingTexture::Yes)return;
   float side=counter?24.f:22.f;
   ui.drawImage(*data->mClientTexture,{x,y},{side,side},{0.f,0.f},{1.f,1.f},false);
   static constexpr float tints[][3]={{1,1,1},{.8901961f,.49803922f,.49803922f},{.4f,.77254903f,1},
    {.8980392f,.56078434f,.25882354f},{.8862745f,.6039216f,.91764706f},{.8117647f,.8039216f,.47058824f}};
   auto tint=tints[color<6?color:0];
   ui.flushImages(::mce::Color(tint[0],tint[1],tint[2],1.f),1.f,material);
   if(value||counter){
    auto area=counter?::RectangleArea{x+18,x+36,y+14,y+25} : ::RectangleArea{x+6,x+25,y+15,y+26};
    ui.drawDebugText(area,std::to_string(value),white,1.f,
      counter ? ::ui::TextAlignment::Left : ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,counter ? ::ui::TextAlignment::Left : ::ui::TextAlignment::Center},
      ::CaretMeasureData{-1,false});
    ui.flushText(0.f,std::nullopt);
   }
   x-=26.f;
  };
  if(frame.counterTarget)icon(::Core::PathView("textures/epicfight/hud/revelation"),frame.counterNeeded,0,true);
  if(frame.enduranceTime)icon(::Core::PathView("textures/epicfight/hud/endurance"),(frame.enduranceTime+19)/20);
  if(frame.layers)icon(::Core::PathView("textures/epicfight/hud/adaptive_skin"),frame.layers,frame.element);
  if(frame.escapeCooldown)icon(::Core::PathView("textures/epicfight/hud/emergency_escape"),(frame.escapeCooldown+19)/20);
  if(frame.boneStacks)icon(::Core::PathView("textures/epicfight/hud/bonebreaker"),frame.boneStacks);
  if(frame.marked||frame.vengeance)icon(::Core::PathView("textures/epicfight/hud/vengeance"),(frame.vengeance+19)/20);
  if(frame.hyperCooldown)icon(::Core::PathView("textures/epicfight/hud/hypervitality"),(frame.hyperCooldown+19)/20);
 }
 if(frame.charging||frame.leaping){
  auto tex=ui.getTexture(::ResourceLocation{::Core::PathView("textures/particle/epicfight_battle")},false);
  auto* atlas=tex.mClientTexture.get();
  if(atlas&&atlas->mIsMissingTexture!=::IsMissingTexture::Yes){
   float amount=std::min(1.f,frame.leaping?frame.leapAmount/40.f:frame.held/30.f);
   for(bool filled:{false,true}){
    float width=filled?amount:1.f;
    if(width>0)ui.drawImage(*atlas->mClientTexture,{size.x/2-59.f,size.y-58.f},{118.f*width,4.f},
                   {2.f/255.f,(filled?47.f:38.f)/255.f},{237.f*width/255.f,9.f/255.f},false);
   }
   ui.flushImages(white,1.f,material);
   ui.drawDebugText(::RectangleArea{size.x/2-70.f,size.x/2+70.f,size.y-70.f,size.y-59.f},frame.leaping?"Demolition Leap":"Steel Whirlwind",white,1.f,
     ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,::ui::TextAlignment::Center},
     ::CaretMeasureData{-1,false});
   ui.flushText(0.f,std::nullopt);
  }
 }
 if(!frame.skill())return;
 if(frame.rush&&frame.warning){
  ui.drawDebugText(::RectangleArea{size.x/2-90.f,size.x/2+90.f,size.y-70.f,size.y-59.f},
    frame.warning==1?"No targeted entity":"Target too far away",white,1.f,
    ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,::ui::TextAlignment::Center},
    ::CaretMeasureData{-1,false});
  ui.flushText(0.f,std::nullopt);
 }
 auto icon=frame.allegiance?::Core::PathView("textures/epicfight/hud/everlasting_allegiance"):
           frame.rush?::Core::PathView("textures/epicfight/hud/blade_rush"):
           frame.batto?::Core::PathView("textures/epicfight/hud/battojutsu"):
           frame.spire?::Core::PathView("textures/epicfight/hud/grasping_spire"):
           frame.flurry?::Core::PathView("textures/epicfight/hud/relentless_combo"):
           frame.dance?::Core::PathView("textures/epicfight/hud/dancing_edge"):
           frame.heart?::Core::PathView("textures/epicfight/hud/heartpiercer"):
           frame.tempo?::Core::PathView("textures/epicfight/hud/rushing_tempo"):
           frame.sharp?::Core::PathView("textures/epicfight/hud/sharp_stab"):
           frame.tidal?::Core::PathView("textures/epicfight/hud/tsunami"):
           frame.lightning?::Core::PathView("textures/epicfight/hud/wrathful_lighting"):
           frame.axe?::Core::PathView("textures/epicfight/hud/the_guillotine"):
           frame.sword?::Core::PathView("textures/epicfight/hud/sweeping_edge"):
           frame.greatsword?::Core::PathView("textures/epicfight/hud/steel_whirlwind"):frame.dagger?::Core::PathView("textures/epicfight/hud/eviscerate") : ::Core::PathView("textures/epicfight/hud/liechtenauer");
 auto tex=ui.getTexture(::ResourceLocation{icon},false);
 auto* data=tex.mClientTexture.get();
 if(!data||data->mIsMissingTexture==::IsMissingTexture::Yes)return;
 float x=size.x-42.f,y=size.y-48.f;
 for(bool filled:{false,true}){
  bool pending=false;
  epic::hud::slices(frame.progress(),filled,[&](int u,int v,int w,int h){
   ui.drawImage(*data->mClientTexture,{x+u,y+v},{float(w),float(h)},
                {u/32.f,v/32.f},{w/32.f,h/32.f},false);
   pending=true;
  });
  if(pending)ui.flushImages(!filled?::mce::Color(.5f,.5f,.5f,.6f):
    frame.executable?::mce::Color(.08f,.79f,.95f,1.f):white,1.f,material);
 }
 if((frame.rush||frame.tempo)&&frame.stacks&&!frame.creative){
  ui.drawDebugText(::RectangleArea{x+19,x+32,y+23,y+34},std::to_string(frame.stacks),white,1.f,
     ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,::ui::TextAlignment::Center},
     ::CaretMeasureData{-1,false});
  ui.flushText(0.f,std::nullopt);
 }
 if(frame.remaining||frame.progress()<1){
  ui.drawDebugText(::RectangleArea{x,x+32,y+13,y+24},std::to_string(frame.value()),white,1.f,
     ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,::ui::TextAlignment::Center},
     ::CaretMeasureData{-1,false});
  ui.flushText(0.f,std::nullopt);
 }
}
// A paused world stops the player tick, so the sampled state can outlive the
// gameplay screen. Menus must receive every press.
static bool gameplayInput(){
 if(!inputActive)return false;
 auto client=ll::service::getClientInstance();
 if(client&&(tps::editing||(client->isInGameInputEnabled()&&client->getMouseGrabbed())))return true;
 suspendInput();
 return false;
}
static void listenInput(){
 auto& bus=ll::event::EventBus::getInstance();
 commandListener=bus.emplaceListener<ll::event::ServerCommandRegisterEvent>([](ll::event::ServerCommandRegisterEvent&){
  skillmenu::registerCommands();
 });
 leaveListener=bus.emplaceListener<ll::event::PlayerDisconnectEvent>([](ll::event::PlayerDisconnectEvent& event){
  auto owner=linkedActor.load();
  if(owner&&event.self().hasRuntimeID()&&std::uint64_t(event.self().getRuntimeID().rawID)==owner)
   linkedWorldEnded=true;
  if(event.self().hasRuntimeID()&&std::uint64_t(event.self().getRuntimeID().rawID)==owner)resetParkour();
  skillSessions.erase(event.self().getUuid());
 });
 tps::behindHook=tps::PreviewWorld::hook(true)==0;
 tps::exitHook=tps::PreviewExit::hook(true)==0;
 logger().info("TPS scene world={} exit={}",tps::behindHook,tps::exitHook);
 previewListener=bus.emplaceListener<ll::event::BeforeUIRenderEvent>([](ll::event::BeforeUIRenderEvent& event){
  if(!tps::editing)return;
  auto& ui=event.uiRenderContext();
  if(!tps::top(ui.mClient))return;
  event.cancel();
  UIScene const& current=ui.mCurrentScene;
  if(static_cast<AbstractScene const*>(&current)!=tps::dialog.load())return;
  auto& view=event.screenView();
  auto size=view.mSize.get();
  tps::draw(ui,size.x,size.y,ui.mClient.getGuiData()->mInvGuiScale,view.mPointerLocationPrevious.get());
  if(tps::apply)tps::requestClose(ui.mClient);
 });
 hudListener=bus.emplaceListener<ll::event::AfterUIRenderEvent>([](ll::event::AfterUIRenderEvent& event){
  static std::atomic<bool> fault{};
  if(!fault)try{drawBattleHud(event);}catch(...){if(!fault.exchange(true))logger().warn("Combat HUD unavailable");}
 });
 keyboardListener=bus.emplaceListener<ll::event::KeyInputEvent>([](ll::event::KeyInputEvent& e){
  // Releasing K while the skill tree dialog closes must not clear the queued editor.
  if(treeOpen||treeScene||!gameplayInput())return;
  int k=e.keyCode();
  if(k>VK_XBUTTON2&&skillpanel::key(k,e.isDown())){e.cancel();return;}
  if(tps::key(k,e.isDown())){e.cancel();return;}
  if(k==VK_MENU)k=VK_LMENU;
  if(k==VK_SHIFT)k=VK_LSHIFT;
  if(k==VK_CONTROL)k=VK_LCONTROL;
  if(k>VK_XBUTTON2&&wheel::input(k,e.isDown())){e.cancel();return;}
  if(k>VK_XBUTTON2)dispatchButton(k,e.isDown());
  if(k==VK_SPACE&&bindings[11].key==k&&captureJump&&inputActive&&battle&&e.isDown())e.cancel();
 });
 mouseListener=bus.emplaceListener<ll::event::MouseInputEvent>([](ll::event::MouseInputEvent& e){
  if(treeOpen||treeScene||!gameplayInput())return;
  auto action=e.actionButtonId();
  if(tps::editing){
   if(tps::pointer(action,e.buttonData(),e.x(),e.y()))e.cancel();
   return;
  }
  if(skillpanel::pointer(action,e.buttonData(),e.dx(),e.dy())){e.cancel();return;}
  if(wheel::opened&&(action==0||action==7)){
   wheel::dx.fetch_add(e.dx());wheel::dy.fetch_add(e.dy());
   e.cancel();return;
  }
  if((action==0||action==7)&&!e.isCancelled()){
   // Snapping still sees the original motion before the camera consumes it.
   if(e.dx())mouseTravel.fetch_add(e.dx());
   static thread_local aim::LockedMouse mouse;
   mouse.filter(enabled&&battle&&targetEnabled?selectedTarget.load():0,
                bindings[3].down(),targetSnap,e.dx(),e.dy());
  }
  auto code=aim::mouseKey(action);
  if(!code||e.isCancelled())return;
  if(wheel::input(code,e.buttonData()!=0)){e.cancel();return;}
  if(code==VK_RBUTTON&&holdingBook&&enabled&&hostSwordEnabled){
   if(e.buttonData()!=0)bookPressed=nowMillis();
   e.cancel();return;
  }
  // Pair each captured press with its own release, even if the player
  // moved the crosshair from an entity to a mineable block in between.
  if(code==VK_LBUTTON){
   bool down=e.buttonData()!=0;
   bool capture=down?interceptAttack&&enabled&&battle&&hostSwordEnabled:claimedMouse.exchange(false);
   if(capture){
    if(down)claimedMouse=true;
    dispatchButton(code,down);e.cancel();return;
   }
   // The normal game path handles unshared Mouse 1 and tool mining.
   if(bindings[aim::attackKey].key==code||bindings[aim::skillKey].key==code)return;
  }
  dispatchButton(code,e.buttonData()!=0);
  // Creative Pick Block can silently replace a held weapon on lock.
  // Leave the normal action available when targeting is disabled.
  if(code==VK_MBUTTON&&inputActive&&targetEnabled&&battle&&enabled)
   for(unsigned i=0;i<4;++i)if(bindings[i].key==code){e.cancel();break;}
 });
 keyEvents=bool(keyboardListener);mouseEvents=bool(mouseListener);
 logger().info("EPIC_INPUT keyboardEvents={} mouseEvents={}",keyEvents.load(),mouseEvents.load());
}
static bool removeInput(){
 suspendInput();
 keyEvents=false;mouseEvents=false;
 auto& bus=ll::event::EventBus::getInstance();
 for(auto* p:{&previewListener,&keyboardListener,&mouseListener,&hudListener,&leaveListener,&commandListener})if(*p&&bus.removeListener(*p))p->reset();
 if(tps::behindHook&&tps::PreviewWorld::unhook(true))tps::behindHook=false;
 if(tps::exitHook&&tps::PreviewExit::unhook(true))tps::exitHook=false;
 return !tps::behindHook&&!tps::exitHook&&!previewListener&&!keyboardListener&&!mouseListener&&!hudListener&&!leaveListener&&!commandListener;
}
static void sampleInput(){
 inputActive=true;
 for(auto& b:bindings){
  int key=b.key;
  if(key&&!(key<=VK_XBUTTON2?mouseEvents.load():keyEvents.load()))
   b.button.update((GetAsyncKeyState(key)&0x8000)!=0);
 }
}
struct KeyList {
 std::vector<int> codes;
 std::string labels;
 KeyList(){
  auto add=[&](int k,std::string name){codes.push_back(k);labels+=name;labels.push_back('\0');};
  add(0,"Unbound");add(VK_LBUTTON,"Mouse 1");add(VK_RBUTTON,"Mouse 2");add(VK_MBUTTON,"Mouse 3");
  add(VK_XBUTTON1,"Mouse 4");add(VK_XBUTTON2,"Mouse 5");
  add(VK_LEFT,"Left");add(VK_RIGHT,"Right");add(VK_UP,"Up");add(VK_DOWN,"Down");
  add(VK_LMENU,"Left Alt");add(VK_LSHIFT,"Left Shift");add(VK_LCONTROL,"Left Ctrl");
  add(VK_SPACE,"Space");add(VK_TAB,"Tab");add(VK_CAPITAL,"Caps Lock");
  for(int k='A';k<='Z';++k)add(k,std::string(1,char(k)));
  for(int k='0';k<='9';++k)add(k,std::string(1,char(k)));
  for(int k=0;k<12;++k)if(k!=7)add(VK_F1+k,"F"+std::to_string(k+1));
 }
 int index(int code)const{
  auto it=std::find(codes.begin(),codes.end(),code);
  return it==codes.end()?0:int(it-codes.begin());
 }
};
static KeyList const keyList;
static std::string_view keyLabel(int key){
 std::string_view labels=keyList.labels;
 for(int n=keyList.index(key);n>0;--n){
  auto pos=labels.find('\0');
  if(pos==labels.npos)return {};
  labels.remove_prefix(pos+1);
 }
 return labels.substr(0,labels.find('\0'));
}
static std::atomic<int> targetRange{20},healthMode{3};
#include "indicators.inl"
#include "focus_outline.inl"
static std::atomic<std::int64_t> lastHostTick{};
static void resetTargetSettings(){
 tps::assign({});
 for(int i=0;i<epic::emote::count;++i)wheel::slots[i]=i;
 tooltipKey=VK_LSHIFT;bloodEffects=true;targetEnabled=true;targetIndicator=true;targetGuide=true;targetSnap=true;targetRange=20;healthMode=3;
 for(auto& b:bindings)b.key=b.initial;
}
static void loadTargetSettings(std::istream& in,int version){
 bool on,icon,guide,snap;
 int range;
 std::array<int,std::size(bindings)> values{};
 if(!(in>>on>>icon>>guide>>snap>>range)||range<1||range>64)return;
 for(size_t i=0;i<values.size();++i)values[i]=bindings[i].initial;
 if(!aim::readKeys(in,version,values,[](int k){return keyList.index(k)!=0;}))return;
 targetEnabled=on;targetIndicator=icon;targetGuide=guide;targetSnap=snap;targetRange=std::clamp(range,5,25);
 for(size_t i=0;i<values.size();++i)bindings[i].key=values[i];
}
static void registerTargetSettings(ModMenuApi const* api){
 api->addCategory(modId,"targeting","Targeting");
 auto read=[](void* p)->int{return static_cast<std::atomic<bool>*>(p)->load();};
 auto write=[](void* p,int value){static_cast<std::atomic<bool>*>(p)->store(value!=0);};
 api->addBool(modId,"focus","Targeting","Focus nearby mobs in local combat.",read,write,&targetEnabled);
 api->addBool(modId,"marker","Target indicator","Show the marker above your target.",read,write,&targetIndicator);
 api->addBool(modId,"guide","Target highlight","Draw a red outline around the focused mob.",read,write,&targetGuide);
 api->addBool(modId,"snap","Lock-on snapping","Flick sideways to switch. On death, look for another target.",read,write,&targetSnap);
 api->addInt(modId,"range","Focus range","In blocks. Weapon reach stays unchanged.",5,25,
  [](void*)->int64_t{return targetRange.load();},[](void*,int64_t v){targetRange=int(std::clamp<int64_t>(v,5,25));},nullptr);
 if(!api->addEnum)return;
 api->addEnum(modId,"health","Health bars","Hurt shows injured mobs and mobs with active effects.",
  "None\0Target\0Target and hurt\0Hurt\0",
  [](void*)->int64_t{return healthMode.load();},
  [](void*,int64_t v){if(v>=0&&v<=3)healthMode=int(v);},nullptr);
 tps::registerMenu(api);
 api->addCategory(modId,"bindings","Controls");
 for(auto& b:bindings)if(&b!=&bindings[13]||wheel::available)api->addEnum(modId,b.id,b.title,"Attack and Weapon innate skill can share a key for tap and hold. Other duplicates swap or clear conflicting keys.",keyList.labels.c_str(),
  [](void* p)->int64_t{return keyList.index(static_cast<Binding*>(p)->key.load());},
  [](void* p,int64_t v){
   if(v<0||size_t(v)>=keyList.codes.size())return;
   auto& bind=*static_cast<Binding*>(p);
   suspendInput();
   int key=keyList.codes[size_t(v)];
   std::array<int,std::size(bindings)> values{};
   for(size_t i=0;i<values.size();++i)values[i]=bindings[i].key;
   aim::rebind(values,size_t(&bind-bindings),key);
   for(size_t i=0;i<values.size();++i)bindings[i].key=values[i];
  },&b);
 api->addEnum(modId,"tooltip_key","Weapon skill tooltip","Hold while inspecting a weapon. Can share a gameplay key.",keyList.labels.c_str(),
  [](void*)->int64_t{return keyList.index(tooltipKey.load());},
  [](void*,int64_t v){if(v>=0&&size_t(v)<keyList.codes.size())tooltipKey=keyList.codes[size_t(v)];},nullptr);
 api->addButton(modId,"reset_keys","Reset bindings","Restore the original combat controls.",[](void*){
  suspendInput();
  tooltipKey=VK_LSHIFT;
  for(auto& b:bindings)b.key=b.initial;
 },nullptr);
 if(wheel::available){
  api->addCategory(modId,"gestures","Emotes");
  static constexpr char const* ids[]{"emote1","emote2","emote3","emote4","emote5","emote6"};
  static constexpr char const* titles[]{"Top","Upper right","Lower right","Bottom","Lower left","Upper left"};
  for(int i=0;i<epic::emote::count;++i)api->addEnum(modId,ids[i],titles[i],"Hold the emote key and point, or tap it and press 1 to 6.",
   "Frustrated\0Hopak\0Laugh\0Salute\0Slit Throat\0Wave Hand\0",
   [](void* p)->int64_t{return static_cast<std::atomic<int>*>(p)->load();},
   [](void* p,int64_t v){if(v>=0&&v<epic::emote::count)static_cast<std::atomic<int>*>(p)->store(int(v));},&wheel::slots[i]);
 }
}
#include "impact.inl"
#include "boss_effects.inl"
static void changeSetting(void* option,int value){
 std::lock_guard lock(previewMutex);
 if(option)static_cast<std::atomic<bool>*>(option)->store(value!=0);
 else {hostCombat=true;autoPerspective=false;battle=true;poses=true;gait=true;arms=true;everyday=true;mobCombat=true;mobDiagnostics=false;resetTargetSettings();}
 if(option==&hostCombat)battle=value!=0;
 guardState.stance={};guardState.reaction=0;
 attackHint={};skillRequest={};interceptAttack=false;claimedMouse=false;
 if(!battle){stance.cancel();suppressSprint=false;}
 wheel::playback.clear();wheel::reset();generation.fetch_add(1);hostSlots={};dash={};dodge={};mover={};captureJump=false;guardHeld=false;guardView=false;locomotion={};activeMotion="refresh";rangedPose={};localAudio=0;impacts::clear();previewClock.clear();renderMailbox.clear();
}
static bool writeSettings(){
 try{
  auto dir=ll::mod::NativeMod::current()->getConfigDir();
  std::filesystem::create_directories(dir);
  auto temp=dir/L"combat.tmp";
  std::ofstream out(temp);out<<"17 "<<hostCombat.load()<<' '<<poses.load()<<' '<<gait.load()<<' '<<arms.load()<<' '<<everyday.load()
   <<' '<<targetEnabled.load()<<' '<<targetIndicator.load()<<' '<<targetGuide.load()<<' '<<targetSnap.load()<<' '<<targetRange.load();
  for(auto& b:bindings)out<<' '<<b.key.load();
  out<<' '<<healthMode.load()<<' '<<autoPerspective.load();
  for(auto& slot:wheel::slots)out<<' '<<slot.load();
  out<<' '<<bloodEffects.load()<<' '<<tooltipKey.load()<<' '<<mobCombat.load()<<' '<<mobDiagnostics.load();
  tps::save(out);
  out<<'\n';out.close();
  if(!out||!MoveFileExW(temp.c_str(),(dir/L"combat.cfg").c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
   logger().warn("Could not save combat.cfg");return false;
  }
  return true;
 }catch(...){logger().warn("Combat settings unavailable");return false;}
}
static void saveSettings(void*){writeSettings();}
static void setupSettings(){
 std::ifstream in(ll::mod::NativeMod::current()->getConfigDir()/L"combat.cfg");
 int version;bool mode,visuals,move=true,hands=true,normal=true;
 if(in>>version>>mode>>visuals&&version>=1&&version<=17&&(version==1||(in>>move>>hands))&&
    aim::readEveryday(in,version,normal)){
  resetTargetSettings();if(version>=4)loadTargetSettings(in,version);
  int barMode;
  if(version>=5&&in>>barMode&&barMode>=0&&barMode<=3)healthMode=barMode;
  bool autoView=false;
  if(version>=6&&in>>autoView)autoPerspective=autoView;
  if(version>=13)for(auto& slot:wheel::slots){
   int index;
   if((in>>index)&&epic::emote::valid(index))slot=index;
  }
  bool blood;
  if(version>=14&&in>>blood)bloodEffects=blood;
  int tooltip;
  if(version>=15&&in>>tooltip&&(!tooltip||keyList.index(tooltip)))tooltipKey=tooltip;
  bool mobs,diagnostics;
  if(version>=16&&in>>mobs>>diagnostics){mobCombat=mobs;mobDiagnostics=diagnostics;}
  if(version>=17)tps::load(in);
  hostCombat=mode;battle=mode;poses=visuals;gait=move;arms=hands;everyday=normal;
 }
 else if(in.is_open()){hostCombat=false;battle=false;logger().warn("Invalid combat.cfg. Vanilla combat active.");}
 auto api=menuApi();
 if(!api||!api->beginScreen(modId,"fABs Epic Fight"))return;
 auto read=[](void* p)->int{return static_cast<std::atomic<bool>*>(p)->load();};
 api->addBool(modId,"battle","Host melee combat","Delay melee damage until blade contact in locally hosted worlds.",read,changeSetting,&hostCombat);
 api->addBool(modId,"undead","Mob combat","Enable supported mob melee and movement in locally hosted worlds.",read,changeSetting,&mobCombat);
 api->addBool(modId,"mob_log","Mob combat log","Log attack selections and contact damage for troubleshooting.",read,changeSetting,&mobDiagnostics);
 api->addBool(modId,"auto_view","Switch perspective","Switch views with combat mode. When paired with Punchy, use its combat camera setting.",read,
  [](void*,int value){autoPerspective=value!=0;},&autoPerspective);
 api->addBool(modId,"poses","Attack animations","Apply local attack poses on supported player models.",read,changeSetting,&poses);
 api->addBool(modId,"motion","Weapon movement","Play stances, walking, running, jumping and falling with supported weapons.",read,changeSetting,&gait);
 api->addBool(modId,"arms","First-person arms","Show arms with melee weapons and the body when both hands are empty.",read,changeSetting,&arms);
 api->addBool(modId,"blood","Blood effects","Show cut flashes and red droplets on blade hits. Turn off for muted particles.",read,
  [](void*,int value){bloodEffects=value!=0;},&bloodEffects);
 api->addBool(modId,"everyday","Everyday movement","Enable bare-handed combat, ordinary movement, swimming, climbing and item use.",read,changeSetting,&everyday);
 api->addButton(modId,"defaults","Reset to defaults","Enable all settings.",[](void*){changeSetting(nullptr,1);},nullptr);
 registerTargetSettings(api);
 api->setOnSave(modId,saveSettings,nullptr);
 logger().info("EPIC_MENU registered");
}
static bool versionOK(){
 auto v=ll::getLoaderVersion();
 if(v.major!=26||v.minor!=60||v.patch!=14)return false;
 wchar_t path[32768];auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return false;
 DWORD ignored=0;auto bytes=GetFileVersionInfoSizeW(path,&ignored);if(!bytes||bytes>1024*1024)return false;
 std::vector<std::byte> data(bytes);if(!GetFileVersionInfoW(path,0,bytes,data.data()))return false;
 VS_FIXEDFILEINFO* f=nullptr;UINT size=0;
 if(!VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&f),&size)||!f||size<sizeof(*f)||f->dwSignature!=0xfeef04bd)return false;
 return HIWORD(f->dwFileVersionMS)==1&&LOWORD(f->dwFileVersionMS)==26&&HIWORD(f->dwFileVersionLS)==60&&LOWORD(f->dwFileVersionLS)==5;
}
// Only an accepted host attack may control grounded travel. Feed horizontal displacement to
// normal movement so the engine retains vertical motion and block collisions.
static bool localSword(Player& p);
struct TidalMotion{
 bool attackLock{};
 std::optional<float> airDy;
 epic::dodge::Dimensions bounds{};
 bool splash{};
 struct Travel{
  epic::collision::Vec start{};
  double sine{},cosine{},expected{};
  unsigned tick{};
  bool last{};
 } travel;
};
static std::optional<::Vec3> attackStep(Player& player,bool host,std::optional<float>& lift,TidalMotion& tidal){
 if(!enabled||!hostSwordEnabled||!battle||!player.hasRuntimeID())return {};
 std::lock_guard lock(previewMutex);
 if(!dash.id.actor&&!dodge.motion.id.actor&&!recallLock&&!mover.state.holding)return {};
 epic::preview::Identity id{static_cast<std::uint64_t>(player.getRuntimeID().rawID),static_cast<int>(player.getDimensionId())};
 if((recallLock||mover.state.holding)&&id==localIdentity)return ::Vec3(0.f,0.f,0.f);
 if(id==dodge.motion.id&&id==localIdentity&&
    epic::dodge::moving(host?dodge.motion.hostAge:dodge.motion.age,dodge.motion.recovery)){
  auto& m=dodge.motion;
  if(!rollAllowed(player)||!swordPoses||m.index>=swordPoses->catalog.entries().size()){
   dodge={};return {};
  }
  // On some client frame schedules the local tick precedes the next
  // host tick. Predicting the first large Coord key early provokes a
  // correction to the beginning of the dodge two ticks later.
  tidal.bounds=epic::dodge::bounds(host?m.hostAge:m.age,m.recovery,dodge.quick,dodge.lateral);
  if(!host&&m.age>=m.hostAge)return ::Vec3(0.f,0.f,0.f);
  auto& tick=host?m.hostAge:m.age;
  auto p=worldPose(player);
  if(!p){dodge={};return {};}
  auto& clip=swordPoses->catalog.entries()[m.index].pose;
  auto at=[&](unsigned i){
   auto time=float(epic::dodge::sampleTime(i,m.recovery));
   return dodge.lateral?epic::rig::sideTravel(swordPoses->rig,clip,time):epic::rig::attackTravel(swordPoses->rig,clip,time);
  };
  auto from=at(tick),to=at(tick+1);
  if(!from||!to){dodge={};return {};}
  auto angle=m.yaw*std::numbers::pi/180.;
  auto delta=p->feet-m.start;
  auto distance=delta.z*std::cos(angle)-delta.x*std::sin(angle);
  bool last=!epic::dodge::moving(++tick,m.recovery);
  auto step=player.isOnGround()?epic::dodge::step(*from,*to,distance,dodge.backward,last,dodge.quick):0.;
  auto& previous=dodge.previousStep[host?1:0];
  if(!last&&!step&&player.isOnGround()&&!dodge.quick&&!epic::dodge::moving(tick+1,m.recovery)){
   auto lateral=delta.x*std::cos(angle)+delta.z*std::sin(angle);
   step=epic::dodge::settle(previous,*from,*to,distance,lateral);
  }
  previous=step;
  // The recovery tick has no displacement. Compare against the last
  // applied Java sample, not the unused fractional end of the curve.
  tidal.travel={m.start,std::sin(angle),std::cos(angle),last?*from:*to,tick,last};
  return ::Vec3(float(-std::sin(angle)*step),0.f,float(std::cos(angle)*step));
 }
 if(id!=dash.id)return {};
 if(!swordPoses||!localSword(player)||player.getVehicle()||
    player.getCarriedItem().getTypeName()!=dash.weapon||dash.index>=swordPoses->catalog.entries().size()){dash={};return {};}
 auto& age=host?dash.hostAge:dash.age;
 if(dash.clockAt(age)+1e-8>=dash.recovery)return {};
 auto actor=worldPose(player);
 if(!actor)return {};
 auto const& clip=swordPoses->catalog.entries()[dash.index].pose;
 if(epic::arsenal::phases[dash.phase].clip.ends_with("_airslash")){
  double from=dash.clockAt(age),to=dash.clockAt(age+1);
  ++age;
  if(player.isOnGround()||player.isFlying()||player.isGliding()||player.isInWater()){
   age=1000;return {};
  }
  tidal.airDy=epic::rig::airDelta(swordPoses->rig,clip,float(from),float(to));
  return {};
 }
 tidal.attackLock=true;
 // As with rolls, predicting a large impulse before the host simulates
 // it can rewind the client to the windup position two ticks later.
 if(dash.drawDash&&!epic::targetedsword::drawTickReady(host,age,dash.hostAge))
  return ::Vec3(0.f,0.f,0.f);
 if(dash.meteor){
  // Preserve native collision. The corrected Java track ends five
  // blocks through the surface, so stop applying it on landing.
  auto from=dash.clockAt(age+1),to=dash.clockAt(age+2);
  ++age;
  if(!player.isOnGround()&&!dash.meteorSpent&&from<.2-1.e-8){
   auto a=dash.meteor.displacement(clip.coord,from);
   auto b=dash.meteor.displacement(clip.coord,to);
   if(a&&b){
    auto step=*b-*a;
    // Native collision may consume only part of a large vertical sample.
    // Close the remaining gap without reversing or bypassing collision.
    step.y=dash.meteor.descent(b->y,actor->feet.y-dash.start.y);
    lift=float(step.y);
    return ::Vec3(float(step.x),0.f,float(step.z));
   }
  }
  if(!dash.meteorSpent&&!player.isOnGround()&&from>=.2&&actor->feet.y>dash.start.y+dash.meteor.delta.y)
   lift=float(dash.meteor.descent(dash.meteor.delta.y-.1,actor->feet.y-dash.start.y));
  return ::Vec3(0.f,0.f,0.f);
 }
 if(dash.tidal){
  auto t=dash.clockAt(age),end=std::min(dash.clockAt(age+1),dash.recovery);
  ++age;
  auto step=epic::rig::waterStep(swordPoses->rig,clip,float(t),float(end),dash.pitch);
  if(!step){dash={};return {};}
  auto angle=dash.yaw*std::numbers::pi/180.;
  if(host)tidalLanding.advance(t,end,player.isOnGround());
  if(end>0.)tidal.bounds={.6f,1.f};
  tidal.splash=!host&&end>=.35-1e-8&&end<1.-1e-8;
  if(!host&&t<.35-1e-8&&end>=.35-1e-8)localAudio.fetch_or(1u<<9);
  if(end>=(dash.wet?.15:.2)-1e-8&&t<(dash.wet?.85:1.1)-1e-8)lift=float(step->up);
  if(end>=dash.recovery-1e-8){
   auto delta=actor->feet-dash.start;
   logger().info("EPIC_TSUNAMI side={} reinforced={} pitch={} forward={} height={}",host?"host":"client",
                 dash.wet,dash.pitch,delta.z*std::cos(angle)-delta.x*std::sin(angle),delta.y);
  }
  return ::Vec3(float(-std::sin(angle)*step->forward),0.f,float(std::cos(angle)*step->forward));
 }
 if(dash.failedGrab){
  auto root=[&](unsigned tick)->std::optional<epic::collision::Vec>{
   if(clip.tracks.empty())return {};
   auto key=epic::source::sample(clip.tracks.front(),float(dash.clockAt(tick)));
   if(!key)return {};
   return epic::pose::transformPoint(swordPoses->rig.joints.front().bind,key->translation);
  };
  auto a=root(age),b=root(age+1);
  ++age;
  if(!a||!b)return ::Vec3(0.f,0.f,0.f);
  auto delta=*a-*b;
  double theta=dash.yaw*std::numbers::pi/180.,c=std::cos(theta),s=std::sin(theta);
  if(std::hypot(delta.x,delta.z)>2.)return ::Vec3(0.f,0.f,0.f);
  if(delta.y>0&&actor->feet.y>=dash.start.y-1.5)lift=float(-std::min(delta.y,.8));
  return ::Vec3(float(c*delta.x-s*delta.z),0.f,float(s*delta.x+c*delta.z));
 }
 if(dash.route.target){
  auto from=dash.clockAt(age),to=dash.clockAt(age+1);
  ++age;
  if(to<=0.)return ::Vec3(0.f,0.f,0.f);
  if(host&&from<dash.route.window.tracking-1e-8){
   auto* mob=player.getLevel().getRuntimeEntity(::ActorRuntimeID{dash.route.target},false);
   if(mob&&mob->isAlive()&&mob->getDimensionId()==player.getDimensionId()){
    auto pose=worldPose(*mob);
    if(pose&&epic::rush::inRange(dash.start,pose->feet))dash.route.dest=pose->feet;
   }
  }
  if(dash.attached){
   auto pos=epic::rush::attached(clip.coord,dash.route.dest,dash.yaw+180.,to);
   if(!pos){dash={};return {};}
   auto delta=*pos-actor->feet;
   auto length=std::hypot(delta.x,delta.z);
   // Do not accumulate movement through a blocked route or a teleport.
   if(length>1.4){delta.x*=1.4/length;delta.z*=1.4/length;}
   if(to<=.95+1e-8||delta.y>0.)lift=float(std::clamp(delta.y,-.8,.8));
   return ::Vec3(float(delta.x),0.f,float(delta.z));
  }
  auto step=dash.route.step(clip.coord,dash.start,actor->feet,from,to);
  if(!step){dash={};return {};}
  if(to>=dash.recovery-1e-8){
   auto moved=actor->feet-dash.start;
   logger().info("EPIC_RUSH_END side={} dx={} dy={} dz={}",host?"host":"client",moved.x,moved.y,moved.z);
   return ::Vec3(0.f,0.f,0.f);
  }
  if(from<.35||actor->feet.y>=dash.start.y-.08)lift=float(step->y);
  return ::Vec3(float(step->x),0.f,float(step->z));
 }
 auto at=[&](unsigned tick)->std::optional<double>{
  // The local host sees the resulting displacement one update after
  // movement consumes the impulse. Lead the Coord sample, never the
  // validated collision volume, and keep the original recovery clock.
  auto next=tick+unsigned(dash.leadImpulse);
  auto base=epic::rig::attackTravel(swordPoses->rig,clip,float(std::min(dash.recovery,dash.clockAt(next))));
  if(base&&dash.offset){
   auto start=epic::rig::attackTravel(swordPoses->rig,clip,float(dash.offset));
   if(!start)return {};
   *base-=*start;
  }
  if(!base||!dash.spinTicks)return base;
  if(clip.coord.size()<3)return {};
  auto key=epic::rig::attackTravel(swordPoses->rig,clip,clip.coord[2].time);
  if(!key)return {};
  return epic::innate::Whirlwind::travel(dash.spinTicks,*base,*key);
 };
 auto from=at(age),to=at(age+1);
 if(!from||!to){dash={};return {};}
 auto theta=dash.yaw*std::numbers::pi/180.;
 auto offset=actor->feet-dash.start;
 auto actual=offset.z*std::cos(theta)-offset.x*std::sin(theta);
 auto lateral=offset.x*std::cos(theta)+offset.z*std::sin(theta);
 bool last=dash.clockAt(age+1)+1e-8>=dash.recovery;
 // Only The Guillotine follows a vertical Coord track. Stop controlling
 // Y at landing or when the player drops below the starting platform.
 if(dash.leap&&offset.y>=-.08&&offset.y<=1.2){
  auto prev=epic::rig::attackHeight(clip,float(dash.clockAt(age)));
  auto next=epic::rig::attackHeight(clip,float(dash.clockAt(age+1)));
  if(prev&&next&&(*next>0.||*prev>0.)){
   // Limit correction to one authored step plus a small physics margin
   // so a ceiling collision cannot store up an impulse.
   auto limit=std::abs(*next-*prev)+.08;
   lift=float(std::clamp(*next-offset.y,-limit,limit));
  }
 }
 auto step=(player.isOnGround()||lift)&&dash.clockAt(age+1)>1.e-8?epic::targetedsword::forwardStep(*to*dash.scale,*from*dash.scale,actual,last,dash.thrust&&dash.clockAt(age)==0.,dash.spinTicks!=0,dash.drawDash):0.;
 if(last)logger().info("EPIC_STEP side={} ticks={} planned={} forward={} lateral={}",host?"host":"client",age+1,*to*dash.scale,actual,lateral);
 auto side=epic::movement::openingStrafe(lateral,age,player.isOnGround(),last);
 ++age;
 return ::Vec3(float(-std::sin(theta)*step+std::cos(theta)*side),0.f,
               float(std::cos(theta)*step+std::sin(theta)*side));
}
// Bedrock integrates the requested velocity between normalTick calls.
// Keep no component pointers across ticks. Yield to any native pose change.
struct DodgeShape {
 std::uint64_t actor{};
 epic::dodge::Dimensions original{},active{};
 static void set(Player& player,epic::dodge::Dimensions size){
  auto& shape=*player.mBuiltInComponents->mAABBShapeComponent;
  if(size.width!=shape.mBBDim->x)epic::dodge::resize(*shape.mAABB,size);
  else shape.mAABB->max.y=shape.mAABB->min.y+size.height;
  shape.mBBDim->x=size.width;shape.mBBDim->y=size.height;
 }
 void restore(Player& player){
  if(!actor||!player.hasRuntimeID()||actor!=std::uint64_t(player.getRuntimeID().rawID))return;
  auto& shape=*player.mBuiltInComponents->mAABBShapeComponent;
  if(shape.mBBDim->x==active.width&&shape.mBBDim->y==active.height)set(player,original);
  *this={};
 }
};
static thread_local DodgeShape priorShape[2];
// Ground travel reads the speed attribute after normalTick returns.
// Keep the animation impulse and collision active, but remove walking
// acceleration on both simulations until the first free tick.
static void attackSpeedLock(::Mob& player,bool locked){
 static auto const key=::mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff93");
 auto ref=player.getMutableAttribute(::SharedAttributes::MOVEMENT_SPEED());
 auto* speed=ref.mInstance->mPtr;
 if(!speed)return;
 auto const& mods=*speed->mModifierList;
 bool present=std::any_of(mods.begin(),mods.end(),[&](auto const& m){return *m.mId==key;});
 if(present==locked)return;
 if(!locked){speed->removeModifier(key,*ref.mContext);return;}
 auto mod=std::make_shared<::AttributeModifier>(key,"epicfight.attack_lock",-1.f,
     ::AttributeModifierOperation::OperationMultiplyTotal,::AttributeOperands::OperandCurrent,false);
 speed->addModifier(mod,*ref.mContext);
}
// Input is edge driven. Mask only the simulation step and put the
// directions back before Bedrock handles the next key-up or stick update.
template<class RunTick> static void movementTick(Player& player,bool host,RunTick run){
 std::optional<float> lift;
 TidalMotion tidal;
 auto step=attackStep(player,host,lift,tidal);
 // Record actual client-side suppression. A vertical air-slash correction,
 // charge slowdown or half-speed guard alone does not own horizontal input.
 auto observeMove=[&](bool locked){
  if(!host&&enabled&&player.hasRuntimeID())
   parcoolView.observeMove({std::uint64_t(player.getRuntimeID().rawID),int(player.getDimensionId()),
                            generation.load(),nowMillis(),battle.load()},locked);
 };
 if(step)observeMove(true);
 if(tidal.airDy){
  auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
  // ActionAnimation cancels one gravity step only on ascending keys.
  float dy=*tidal.airDy;
  if(dy>0)v.y=v.y<0?v.y+.08f:0.f;
  v.y+=dy;
 }
 if(player.hasRuntimeID()&&(host||player.isLocalPlayer()))attackSpeedLock(player,tidal.attackLock&&step.has_value());
 // The movement hook can precede integration by one tick. Sample again
 // after recovery without holding input, correcting positions or velocities.
 struct FollowUp{
  TidalMotion::Travel travel{};
  std::uint64_t actor{};
  unsigned gen{},age{};
  int dimension{};
 };
 static thread_local FollowUp samples[2];
 auto& sample=samples[host?1:0];
 if(sample.actor&&player.hasRuntimeID()&&sample.actor==std::uint64_t(player.getRuntimeID().rawID)){
  if(step||sample.gen!=generation.load()||sample.dimension!=int(player.getDimensionId())||!player.isAlive())sample={};
  else{
   ++sample.age;
   if(sample.age==1||sample.age==3||sample.age==6){
    if(auto pose=worldPose(player)){
     auto const& t=sample.travel;
     auto d=pose->feet-t.start;
     logger().info("EPIC_ROLL_AFTER side={} age={} forward={} lateral={} grounded={}",
      host?"host":"client",sample.age,d.z*t.cosine-d.x*t.sine,d.x*t.cosine+d.z*t.sine,player.isOnGround());
    }
    if(sample.age==6)sample={};
   }
  }
 }
 if(tidal.travel.last)sample={tidal.travel,std::uint64_t(player.getRuntimeID().rawID),generation.load(),0,int(player.getDimensionId())};
 if(!step&&enabled&&battle&&hostSwordEnabled&&player.hasRuntimeID()&&learnedMover!=epic::skills::Id::none){
  epic::mover::Event event{};
  {
   std::lock_guard lock(previewMutex);
   auto id=epic::preview::Identity{std::uint64_t(player.getRuntimeID().rawID),int(player.getDimensionId())};
   bool& waiting=host?mover.host:mover.client;
   if(id==localIdentity&&waiting){
    event=mover.pending;waiting=false;
   }
  }
  if(event.jump&&rollAllowed(player)){
   // Match the normal jump impulse on both simulations. Calling
   // jumpFromGround outside Bedrock's input phase loses momentum.
   auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
   auto boost=player.getEffect(8u);
   v.y=.42f+(boost?.1f*(1+boost->mAmplifier):0.f);
   if(player.isSprinting()){
    auto extra=epic::mover::vector(player.getRotation().y,.2,0.,true);
    v.x+=extra.x;v.z+=extra.z;
   }
   logger().info("EPIC_MOVER jump={} velocity={}",host?"host":"client",v.y);
  }
  if(event.launch&&rollAllowed(player)){
   auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
   auto impulse=event.velocity;
   v.x=impulse.x+(impulse.addHorizontal?v.x:0.f);
   v.z=impulse.z+(impulse.addHorizontal?v.z:0.f);
   v.y=impulse.y;
   logger().info("EPIC_MOVER side={} charge={} velocity={},{},{} y={}",host?"host":"client",event.amount,v.x,v.y,v.z,player.getFeetPos().y);
  }
 }
 if(tidal.splash){
  static const HashedString effect("epicfight:tsunami_splash"),x("variable.ef_splash_x"),
    y("variable.ef_splash_y"),z("variable.ef_splash_z");
  auto& vars=*player.mMolangVariables;
  static thread_local std::minstd_rand rng(std::random_device{}());
  std::uniform_real_distribution<float> unit(.00001f,1.f);
  for(int i:{-1,1})for(int k:{-1,1}){
   ::Vec3 d{unit(rng)*i,unit(rng),unit(rng)*k};
   d=d*(2.f/std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z));
   vars.setMolangVariable(x,::MolangScriptArg(d.x*2));
   vars.setMolangVariable(y,::MolangScriptArg(d.y*2));
   vars.setMolangVariable(z,::MolangScriptArg(d.z*2));
   player.getLevel().addParticleEffect(effect,player.getFeetPos()+d-::Vec3(0.f,1.f,0.f),vars);
  }
 }
 if(!step){
  float factor=chargeMovement.load();
  bool blocking=false;
  if(!host&&battle&&hostSwordEnabled){
   std::lock_guard lock(previewMutex);
   blocking=guardHeld&&guardState.blocking();
   if(guardState.stagger)factor=0.f;
   else if(blocking)factor=.5f;
  }
  if(!host&&factor<1.f&&inputActive&&localSword(player)){
   if(auto input=player.getEntityContext().tryGetComponent<::MoveInputComponent>()){
    observeMove(factor==0.f);
    auto saved=*input->mMove;
    *input->mMove=Vec2{factor==0.f?0.f:blocking?saved.x*.5f:saved.x,saved.y*factor};
    run();
    if(auto live=player.getEntityContext().tryGetComponent<::MoveInputComponent>();live&&live==input)*live->mMove=saved;
    return;
   }
  }
  observeMove(false);
  run();return;
 }
 auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 v.x=step->x;v.z=step->z;
 if(lift)v.y=*lift;
 auto simulate=[&]{
  // Scope the collision change to one physics update. Preserve lower
  // swimming poses and the feet position produced by native collision.
  auto& shape=*player.mBuiltInComponents->mAABBShapeComponent;
  epic::dodge::Dimensions original{shape.mBBDim->x,shape.mBBDim->y};
  auto size=tidal.bounds;
  bool resize=size.height>0.f&&original.height>size.height&&std::abs(original.width-.6f)<.001f;
  if(resize){
   size=epic::dodge::fit(original,size,*shape.mAABB,[&](::AABB const& probe){
    std::vector<::AABB> blocks;
    player.getDimension().getBlockSourceFromMainChunkSource().fetchAABBs(blocks,probe,false);
    for(auto const& block:blocks)if(probe.intersects(block))return true;
    return false;
   });
   if(size.width!=tidal.bounds.width&&tidal.travel.tick==3)
    logger().info("EPIC_DODGE_WALL side={} retainedWidth={}",host?"host":"client",size.width);
   DodgeShape::set(player,size);
  }
  run();
  bool maintain=resize&&tidal.travel.tick&&!tidal.travel.last&&player.hasRuntimeID()&&player.isAlive();
  if(maintain){
   if(shape.mBBDim->x==original.width&&shape.mBBDim->y==original.height)DodgeShape::set(player,size);
   priorShape[host?1:0]={std::uint64_t(player.getRuntimeID().rawID),original,size};
  }else if(resize&&shape.mBBDim->y==size.height&&shape.mBBDim->x==size.width)DodgeShape::set(player,original);
  if(auto const& travel=tidal.travel;travel.tick){
   if(travel.tick==3||travel.last)
    logger().info("EPIC_DODGE_SIZE side={} tick={} active={} size={}x{}",host?"host":"client",
                  travel.tick,maintain,shape.mBBDim->x,shape.mBBDim->y);
   if(auto pose=worldPose(player)){
    auto delta=pose->feet-travel.start;
    auto distance=delta.z*travel.cosine-delta.x*travel.sine;
    if(travel.last||travel.tick>=12||std::abs(distance-travel.expected)>.08)
     logger().info("EPIC_ROLL_{} side={} ticks={} expected={} actual={} input={} grounded={}",travel.last?"END":"DELTA",
        host?"host":"client",travel.tick,travel.expected,distance,step->z*travel.cosine-step->x*travel.sine,player.isOnGround());
   }
  }
  auto& residual=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
  if(epic::targetedsword::spentImpulse(step->x,step->z,residual.x,residual.z))
   residual.x=residual.z=0.f;
 };
 epic::movement::maskedTravel(
  [&]{return player.getEntityContext().tryGetComponent<::MoveInputComponent>();},
  [&]{return player.getEntityContext().tryGetComponent<::RawMoveInputComponent>();},simulate);
}
// Client replicas do not reliably carry mob HP. Pass value copies only
// from the local host, keyed by world generation and player identity.
struct HealthFrame {
 struct Entry {aim::Id id;epic::health::Reading reading;epic::health::Attribute health,shield,absorption;};
 epic::preview::Identity owner{};
 unsigned gen{};
 std::int64_t time{};
 size_t count{};
 std::array<Entry,128> mobs{};
};
static HealthFrame healthFrame;
static std::mutex healthMutex;
// Java syncs Player.DATA_PLAYER_ABSORPTION_ID. Other LivingEntity
// absorption remains server-side, even when the effect icon is visible.
static void readGold(HealthFrame::Entry& entry,Actor& actor){
 auto attr=actor.getAttribute(::SharedAttributes::ABSORPTION());
 auto& r=entry.reading;
 if(auto* a=attr.mPtr;r.max>0&&a&&std::isfinite(float(a->mCurrentValue)))
  r.absorption=std::max(0.f,float(a->mCurrentValue));
 entry.absorption.update(r.absorption,float(r.max),actor.mTickCount);
 r.animatedAbsorption=entry.absorption.sample(actor.mTickCount);
}
static void readHealth(ServerPlayer& player,epic::preview::Identity id,unsigned gen){
 if(!healthMode||!resourcePlayback||!inputActive)return;
 epic::rush::Instability marks;
 {std::lock_guard lock(previewMutex);if(id!=localIdentity)return;marks=instability;}
 auto now=nowMillis();
 // One host sample per normalTick. Entity order can change between ticks.
 static thread_local HealthFrame previous;
 bool same=previous.owner==id&&previous.gen==gen&&now-previous.time<=300;
 HealthFrame frame{id,gen,now};
 auto pos=player.getFeetPos();
 ::Vec3 r{20.f,20.f,20.f};
 ::AABB bounds(pos-r,pos+r);
 auto entities=player.getDimension().getBlockSourceFromMainChunkSource().fetchEntities(&player,bounds,true,false);
 // Passive stun armour has no bar. The local player becomes eligible
 // only while Endurance has a nonzero maximum stun shield.
 if(traitOwner==id.actor&&enduranceShield.maximum>0&&!player.isCreative()&&!player.isSpectator()){
  auto& self=frame.mobs[frame.count++];
  self.id=id.actor;
  self.reading={preciseHealth(player),player.getMaxHealth(),player.hasAnyEffects()};
  auto& r=self.reading;
  r.shield=enduranceShield.shield;r.maximumShield=enduranceShield.maximum;
  if(same&&previous.count&&previous.mobs[0].id==id.actor){
   self.shield=previous.mobs[0].shield;
   self.health=previous.mobs[0].health;
   self.absorption=previous.mobs[0].absorption;
  }
  readGold(self,player);
  self.shield.update(r.shield,r.maximumShield,player.mTickCount);
  self.health.update(r.hp,float(r.max),player.mTickCount);
  r.animatedShield=self.shield.sample(player.mTickCount);
  r.animated=self.health.sample(player.mTickCount);
 }
 for(auto mob:entities){
  if(frame.count==frame.mobs.size())break;
  if(!mob||mob==&player||!mob->hasRuntimeID()||!mob->hasCategory(ActorCategory::Mob)||
     (mob->isPlayer()&&(mob->isCreative()||mob->isSpectator()))||
     !mob->isAlive()||mob->isInvisible()||mob==player.getVehicle())continue;
  auto name=mob->getTypeName();
  if(name=="minecraft:wither"||name=="minecraft:ender_dragon"||name=="wither"||name=="ender_dragon")continue;
  auto d=mob->getFeetPos()-pos;
  if(d.x*d.x+d.y*d.y+d.z*d.z>=400.)continue;
  auto& entry=frame.mobs[frame.count++];
  entry.id=static_cast<aim::Id>(mob->getRuntimeID().rawID);
  entry.reading={preciseHealth(*mob),mob->getMaxHealth(),mob->hasAnyEffects()};
  if(same)for(size_t i=0;i<previous.count;++i)if(previous.mobs[i].id==entry.id){
   entry.health=previous.mobs[i].health;
   entry.absorption=previous.mobs[i].absorption;break;
  }
  if(mob->isPlayer())readGold(entry,*mob);
  auto& r=entry.reading;
  if(r.effects)for(unsigned k=1;k<=38;++k){
   // Instant effects have no lasting sprite in the Bedrock UI.
   if(k!=6&&k!=7&&k!=23&&mob->getEffect(k))r.icons|=1ull<<k;
  }
  if(auto hits=marks.stacks(entry.id))r.icons|=1ull<<(39+hits);
  if(auto it=reactions.victims.find(entry.id);it!=reactions.victims.end()&&it->second.immunity)
   r.icons|=1ull<<39;
  r.effects=r.effects||r.icons;
  entry.health.update(entry.reading.hp,float(entry.reading.max),mob->mTickCount);
  entry.reading.animated=entry.health.sample(mob->mTickCount);
 }
 previous=frame;
 std::lock_guard lock(healthMutex);healthFrame=frame;
}

static void drawHealth(LocalPlayer& player,epic::preview::Identity owner,unsigned gen,aim::Id focus){
 using namespace epic::health;
 indicators::Frame labels{gen,nowMillis()};
 if(!resourcePlayback||player.mClient.getOptions().getHideHud()){
  indicators::publish(std::move(labels));return;
 }
 auto& level=player.getLevel();
 auto feet=player.getFeetPos();
 if(focus&&targetIndicator){
  auto* mob=level.getRuntimeEntity(::ActorRuntimeID{focus},false);
  if(mob&&mob->isAlive()&&!mob->isInvisible()){
   auto d=mob->getFeetPos()-feet;
   auto box=actorBounds(*mob);
   if(box&&d.x*d.x+d.y*d.y+d.z*d.z<400.f){
    auto c=box->center;
    ::Vec3 pos{float(c.x),float(c.y+box->half.y+.25),float(c.z)};
    if(player.canSee(pos,::ShapeType::Collision)){
     auto item=indicators::attach(*mob,pos);
     item.marker=true;
     if(mob->mTickCount%2==0){
      auto patched=!faction(mob->getTypeName()).fallback;
      std::lock_guard lock(previewMutex);
      item.flash=hudGeneration==gen&&hudFrame.flash(focus,mob->mTickCount,patched);
     }
     labels.labels.push_back(item);
    }
   }
  }
 }
 auto mode=static_cast<Mode>(healthMode.load());
 HealthFrame frame;
 if(mode!=Mode::none){std::lock_guard lock(healthMutex);frame=healthFrame;}
 if(frame.owner==owner&&frame.gen==gen&&nowMillis()-frame.time<=300){
  for(size_t i=0;i<frame.count;++i){
   auto const& [id,reading,health,shield,absorption]=frame.mobs[i];
   bool self=id==owner.actor;
   if(self&&!player.mClient.getOptions().getPlayerViewPerspective())continue;
   auto* mob=self?&player:level.getRuntimeEntity(::ActorRuntimeID{id},false);
   if(!mob||!mob->isAlive()||mob->isInvisible()||mob->getDimensionId()!=player.getDimensionId()||mob==player.getVehicle())continue;
   auto d=mob->getFeetPos()-feet;
   if(!reading.visible(mode,id==focus,d.x*d.x+d.y*d.y+d.z*d.z))continue;
   auto box=actorBounds(*mob);if(!box)continue;
   auto c=box->center;
   ::Vec3 pos{float(c.x),float(c.y+box->half.y+.25),float(c.z)};
   if(!self&&!player.canSee(pos,::ShapeType::Collision))continue;
   auto item=indicators::attach(*mob,pos);
   item.hp=reading;item.art=faction(mob->getTypeName());
   item.damage=health.frames!=0;item.goldLoss=absorption.frames!=0;item.shieldLoss=shield.frames!=0;
   labels.labels.push_back(item);
  }
 }
 indicators::publish(std::move(labels));
}

struct TargetState {
 epic::preview::Identity owner{};
 unsigned gen{};
 aim::Id id{};
 bool locked{};
 unsigned trackTicks{};
 aim::Snap snap;
 aim::Zoom zoom;
 aim::TrackingTurn turn;
 bool freshGoal{};
 aim::CameraSettings camera;
 bool tracking{},shoulder{},samplingShoulder{};
 unsigned cameraSlot{};
 float sideClearance{1.f};
 std::int64_t lastGoal{};
 epic::innate::Gesture gesture;
};
static thread_local TargetState targetState;
static bool chargedBolt(::ItemStack const& item){
 return item.mChargedItem&&!item.mChargedItem->isNull();
}
// The integrated host consumes charged ammunition before the client stack
// necessarily changes. Never carry that observation across a slot or world.
struct BoltState {
 std::uint64_t actor{};
 unsigned gen{};
 int slot{};
 std::int64_t time{};
 bool loaded{};
};
static BoltState hostBolt;
struct LockedShot {
 epic::preview::Identity owner{};
 unsigned gen{};
 aim::Id target{};
 int slot{};
 std::int64_t time{};
 aim::Aim eyes{};
 bool instant{};
};
static LockedShot lockedShot;
static void releaseAim(epic::preview::Identity owner,bool keepThrow=false){
 if(!owner.actor)return;
 std::lock_guard lock(shotMutex);
 if(lockedShot.owner==owner&&!(keepThrow&&lockedShot.instant&&!lockedShot.target))lockedShot={};
}
static bool addonShooter(ItemStack const& stack){
 auto* item=stack.mItem.get();
 if(!item||stack.getTypeName().starts_with("minecraft:"))return false;
 static const HashedString shooter("minecraft:shooter");
 return item->getComponent(shooter)!=nullptr;
}
static bool loadedCrossbow(LocalPlayer& player){
 std::lock_guard lock(shotMutex);
 if(hostBolt.actor==player.getRuntimeID().rawID&&hostBolt.gen==generation.load()&&
    hostBolt.slot==player.getSelectedItemSlot()&&nowMillis()-hostBolt.time<100)
  return hostBolt.loaded;
 return chargedBolt(player.getCarriedItem());
}
#include "punchy_camera.inl"
static bool frameInstalled{},shoulderInstalled{};
static thread_local std::int64_t lastAimFrame{};
LL_TYPE_INSTANCE_HOOK(AimFrame,ll::memory::HookPriority::Normal,ClientInstance,&ClientInstance::$update,bool,
 bool initialized,bool allowUpdate){
 if(initialized&&enabled)combatCamera::observe(*this);
 auto& state=targetState;
 auto now=nowMillis();
 auto elapsed=now-lastAimFrame;
 if(initialized&&allowUpdate)lastAimFrame=now;
 if(initialized&&allowUpdate&&enabled&&inputActive&&state.tracking&&state.locked&&
    state.gen==generation.load()&&now-state.lastGoal<100&&elapsed>0&&elapsed<=75){
  auto* p=getLocalPlayer();
  if(p&&p->hasRuntimeID()&&p->getRuntimeID().rawID==state.owner.actor&&isInGameInputEnabled()&&getMouseGrabbed()){
   auto rot=p->getRotation();
   // Bedrock consumes the previous frame's turn after the tick callback.
   // Start each new interval from the rotation the camera actually reached.
   if(state.freshGoal){
    state.turn.sample({rot.x,rot.y},state.turn.target);
    state.freshGoal=false;
   }
   auto step=state.turn.advance({rot.x,rot.y},elapsed*.001);
   if(std::isfinite(step.pitch)&&std::isfinite(step.yaw))p->localPlayerTurn({float(step.pitch),float(step.yaw)});
  }
 }
 return origin(initialized,allowUpdate);
}
static ::Vec3 cameraRight(::Actor const& actor,::Vec3 view){
 auto side=aim::shoulderAxis(view.x,view.z,actor.getRotation().y);
 return {float(side.x),0.f,float(side.z)};
}
LL_STATIC_HOOK(AimShoulder,ll::memory::HookPriority::Normal,&VanillaOffsetSystem::getCameraPosition,
 ::Vec3,::Actor const& actor,float alpha){
 auto at=origin(actor,alpha);
 auto const& state=targetState;
 if(!state.shoulder||!enabled||!inputActive||state.gen!=generation.load()||
    !actor.hasRuntimeID()||actor.getRuntimeID().rawID!=state.owner.actor)return at;
 // The other camera's clearance rays also need the native eye.
 if(!battle&&combatCamera::movesSampling())return at;
 auto shift=state.zoom.offset(alpha,state.camera,state.sideClearance);
 auto view=actor.getViewVector(alpha);
 auto side=cameraRight(actor,view);
 return at+view*float(shift.forward)+side*float(shift.side)+::Vec3(0,float(shift.up),0);
}
// The integrated client and host share the local actor runtime ID. Never
// transfer a held shield to another player, hand, or a suspended world.
static std::atomic<std::uint64_t> shieldPlayer{};
static std::atomic<int> raisedHand{};
static std::atomic<bool> shieldWrist{};
static std::atomic<std::uint64_t> localShieldActor{};
static std::atomic<std::int64_t> shieldStart{},shieldSample{};
static int shieldHand(Player const& player){
 if(player.getCarriedItem().getTypeName()=="minecraft:shield")return 1;
 return player.getOffhandSlot().getTypeName()=="minecraft:shield"?2:0;
}
static void releaseShield(){shieldPlayer=0;raisedHand=0;}
static void sampleShield(LocalPlayer& player,std::uint64_t id,bool held){
 int hand=held?shieldHand(player):0;
 if(hand==2&&player.getItemUseDuration()>0)hand=0;
 auto now=nowMillis();
 if(hand!=raisedHand.load()||shieldPlayer!=id||now-shieldSample>300){
  shieldPlayer=0;shieldStart=now;raisedHand=hand;
 }
 shieldSample=now;
 shieldPlayer=id;
}
// Bedrock also drives shield presentation from synchronized flags,
// independently of the virtual damage check. Keep sneak for locomotion.
static bool controlsShield(Player const& p){
 auto owner=localShieldActor.load();
 return owner&&enabled&&p.hasRuntimeID()&&
        std::uint64_t(p.getRuntimeID().rawID)==owner&&shieldHand(p)!=0;
}
static bool guardRaised(Player const& p){
 return shieldPlayer&&shieldPlayer.load()==localShieldActor.load()&&raisedHand&&nowMillis()-shieldSample<=300&&shieldHand(p)==raisedHand&&
        (raisedHand==1||p.getItemUseDuration()==0);
}
// Stop Bedrock starting a crouch block inside normalTick. Clearing the
// synchronized bits after the tick leaves a transition in the hand renderer.
// Scope the filter to this player's context, never the Sneaking flag.
struct ShieldTick {
 inline static thread_local Player* current{};
 Player* prior=current;
 explicit ShieldTick(Player& p){current=controlsShield(p)?&p:nullptr;}
 ~ShieldTick(){current=prior;}
};
LL_STATIC_HOOK(ShieldFlags,ll::memory::HookPriority::Normal,&SynchedActorDataAccess::setActorFlag,void,
 ::EntityContext& entity,::ActorFlags flag,bool value){
 if(value&&(flag==ActorFlags::Blocking||flag==ActorFlags::TransitionBlocking)){
  auto* p=ShieldTick::current;
  if(p && &p->getEntityContext()==&entity&&(!guardRaised(*p)||(p->isClientSide()&&shieldWrist)))return;
 }
 origin(entity,flag,value);
}
static void syncShield(Player& player){
 if(!controlsShield(player))return;
 bool raised=guardRaised(player)&&!(player.isClientSide()&&shieldWrist);
 bool blocking=raised&&player.isBlocking();
 auto set=[&](ActorFlags flag,bool value){
  if(player.getStatusFlag(flag)!=value)
   SynchedActorDataAccess::setActorFlag(player.getEntityContext(),flag,value);
 };
 set(ActorFlags::Blocking,blocking);
 set(ActorFlags::TransitionBlocking,raised&&!blocking&&nowMillis()-shieldStart<250);
}
LL_TYPE_INSTANCE_HOOK(ShieldBlocking,ll::memory::HookPriority::Normal,Player,&Player::$isBlocking,bool){
 if(!controlsShield(*this))return origin();
 if(isClientSide()&&shieldWrist)return false;
 static HashedString const cooldown("shield");
 return guardRaised(*this)&&nowMillis()-shieldStart>=250&&isAlive()&&!isSpectator()&&
        !isItemOnCooldown(cooldown);
}
// Only override the angle for the direct controlled mob contact. Leave
// cooldowns, shield wear and the actual damage transaction with Bedrock.
struct ShieldContact {
 static inline thread_local ShieldContact* current{};
 ShieldContact* previous=current;
 Player& player;
 ::Mob& source;
 bool accepted{};
 ShieldContact(Player& p,::Mob& mob,bool active):player(p),source(mob){current=active?this:nullptr;}
 ~ShieldContact(){current=previous;}
};
LL_TYPE_INSTANCE_HOOK(ShieldAngle,ll::memory::HookPriority::Normal,Player,&Player::$isDamageBlocked,bool,
 ::ActorDamageSource const& source){
 auto* contact=ShieldContact::current;
 if(!contact||&contact->player!=this||source.mCause!=::SharedTypes::Legacy::ActorDamageCause::EntityAttack||
    !source.isEntitySource()||source.getEntityUniqueID()!=contact->source.getOrCreateUniqueID())return origin(source);
 auto d=contact->source.getFeetPos()-getFeetPos();
 contact->accepted=isBlocking()&&epic::guard::shieldFaces(getRotation().y,d.x,d.z);
 return contact->accepted;
}
static void clearFocus(){releaseAim(targetState.owner);releaseShield();suspendInput();targetState={};selectedTarget=0;highlightTarget=0;combatTarget=0;guardHeld=false;}

static bool showGuide(LocalPlayer& player,bool locked){
 if(!targetGuide)return false;
 auto const& hit=player.getLevel().getHitResult();
 if(locked||hit.mType!=HitResultType::Tile)return true;
 // NeoForge checks the main hand first, then the offhand. Bedrock's
 // tool effectiveness is the closest available harvest predicate.
 auto const& main=player.getCarriedItem();
 auto const& held=melee(main.getTypeName())?main:player.getOffhandSlot();
 auto* item=held.mItem.get();
 if(!item||!melee(held.getTypeName()))return false;
 if(epic::arsenal::combatOnly(held.getTypeName()))return true;
 auto const& block=player.getDimension().getBlockSourceFromMainChunkSource().getBlock(hit.mBlock);
 return !item->canDestroySpecial(block);
}

static thread_local char const* focusStage="input";
static float cameraClearance(LocalPlayer& player,::Vec3 eye,::Vec3 look,aim::Zoom const& zoom,aim::CameraSettings cfg){
 auto offset=zoom.offset(0.,cfg,1.,true);
 auto delta=look*float(offset.forward-4.)+cameraRight(player,look)*float(offset.side)
           +::Vec3(0,float(offset.up),0);
 float span=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
 auto& region=player.getDimension().getBlockSourceFromMainChunkSource();
 float fraction=1.f;
 for(int i=0;span>.001f&&i<8;++i){
  auto start=eye+::Vec3(i&1?.1f:-.1f,i&2?.1f:-.1f,i&4?.1f:-.1f);
  auto hit=region.clip(start,start+delta,false,::ShapeType::CollisionForCamera,8,false,false,&player,
    [](::BlockSource const&,::Block const&,bool){return true;},false);
  if(hit.mType==HitResultType::Tile){
   auto d=hit.mPos-eye;
   fraction=std::min(fraction,float(aim::cameraFraction(d.x,d.y,d.z,span)));
  }
 }
 return fraction;
}
#include "punchy_view.inl"
#include "punchy_mode.inl"
static void updateFocus(LocalPlayer& player,epic::preview::Identity owner,unsigned gen,bool input,bool grounded){
 // A missing sample relinquishes the old shoulder ray on this tick,
 // including F5, focus loss, free look and early editor returns.
 struct AimSample {
  epic::preview::Identity owner;
  bool refreshed{},keepThrow{};
  ~AimSample(){if(!refreshed)releaseAim(owner,keepThrow);}
 } aimSample{owner};
 targetState.tracking=false;
 targetState.shoulder=false;
 indicators::captureShoulder=false;
 tps::showCrosshair=false;
 static thread_local aim::CameraSettings before;
 static thread_local int priorView{};
 auto& options=player.mClient.getOptions();
 if(tps::editing&&(!input||tps::cancel||tps::apply||targetState.gen!=gen||
    targetState.owner!=owner||player.isSpectator()||options.getPlayerViewPerspective()!=1)){
  if(tps::dialog.load()){
   tps::requestClose(player.mClient);
   if(tps::dialog.load()&&targetState.gen==gen&&targetState.owner==owner)return;
   tps::dialog=nullptr;
  }
  if(tps::apply&&!tps::cancel){
   auto cfg=tps::settings();
   if(writeSettings())logger().info("TPS settings saved mode={} x={} y={} zoom={}",cfg.mode,cfg.horizontal,cfg.vertical,cfg.distance);
  }
  else tps::assign(before);
  if(options.getPlayerViewPerspective()==1)options.setPlayerViewPerspective(priorView);
  tps::editing=false;tps::cancel=false;tps::apply=false;
  suspendInput();
  return;
 }
 focusStage="input";
 if(!input||!hostSwordEnabled||nowMillis()-lastHostTick.load()>350||player.isSpectator()){
  clearFocus();return;
 }
 auto& state=targetState;
 if(state.owner!=owner||state.gen!=gen){clearFocus();state.owner=owner;state.gen=gen;}
 state.cameraSlot=unsigned(player.getClientSubId());
 if(!inputActive)wheel::readMovement(player.mClient.getOptions());
 sampleInput();
 if(skillpanel::opened||treeOpen||treeScene){
  for(auto& b:bindings)b.button.clear();
  guardHeld=false;releaseShield();holdingBook=false;mouseTravel=0;wheel::taps=0;
  interceptAttack=false;walkRequested=false;
  return;
 }
 if(bindings[14].press()&&!wheel::opened&&!tps::editing){
  before=tps::settings();priorView=options.getPlayerViewPerspective();
  if(tps::begin(player.mClient))options.setPlayerViewPerspective(1);
  else logger().warn("Camera settings screen unavailable");
 }
 if(tps::editing){
  auto eye=VanillaOffsetSystem::getCameraPosition(player,1.f);
  state.camera=tps::settings();state.camera.mode=2;state.shoulder=shoulderInstalled;
  state.sideClearance=cameraClearance(player,eye,player.getViewVector(1.f),{},state.camera);
  indicators::captureShoulder=true;
  state.zoom={};state.locked=false;state.tracking=false;state.id=0;
  selectedTarget=0;highlightTarget=0;combatTarget=0;guardHeld=false;
  for(auto& bind:bindings)bind.button.clear();
  return;
 }
 auto movementTaps=wheel::taps.exchange(0);
 holdingBook=!treeProvider&&epic::skills::fromBook(player.getCarriedItem().getTypeName())!=epic::skills::Id::none;
 if(bindings[10].press()&&!wheel::opened){skillsPressed=nowMillis();return;}
 if(bindings[7].press()){
  if(auto api=menuApi();api&&api->openMenu){
   clearFocus();api->openMenu(modId,1);return;
  }
 }
 if(bindings[6].press()&&hostCombat){
  automatic::manual(player);
  bool next=!battle;
  releaseShield();changeSetting(&battle,next);
  if(linkedActor==owner.actor)combatCamera::sync(player,next);
  else if(autoPerspective)player.mClient.getOptions().setPlayerViewPerspective(next?1:0);
  logger().info("EPIC_MODE combat={} perspective={}",next,player.mClient.getOptions().getPlayerViewPerspective());
  state.gen=generation.load();state.gesture={};state.zoom={};
  state.id=0;state.locked=false;state.snap={};selectedTarget=0;highlightTarget=0;combatTarget=0;
  for(unsigned i=0;i<std::size(bindings);++i)if(i!=6&&i!=7)bindings[i].button.clear();
  mouseTravel=0;
  return;
 }
 if(automatic::step(player,false)){
  gen=generation.load();state.gen=gen;state.gesture={};state.zoom={};
  state.id=0;state.locked=false;state.snap={};selectedTarget=0;highlightTarget=0;combatTarget=0;
 }
 bool pole=player.getCarriedItem().getTypeName()=="minecraft:trident";
 // Java chooses the main hand's zoom capability first, then the offhand.
 // The TPS camera is independent of the combat input and lock-on modes.
 auto zoomSource=[](ItemStack const& item){
  auto kind=gear::classify(item.getTypeName());
  if(kind==gear::Family::CROSSBOW)return 2;
  return kind==gear::Family::BOW||kind==gear::Family::TRIDENT||addonShooter(item)?1:0;
 };
 int source=zoomSource(player.getCarriedItem());
 bool offhand=!source;
 if(offhand)source=zoomSource(player.getOffhandSlot());
 bool ranged=source!=0;
 bool instant=aim::instantThrow(player.getCarriedItem().getTypeName())||
              aim::instantThrow(player.getOffhandSlot().getTypeName());
 bool canShoot=ranged||instant;
 bool zoomed=state.zoom.update(ranged,source==2?
    (offhand?chargedBolt(player.getOffhandSlot()):loadedCrossbow(player)):player.getItemUseDuration()>0);
 auto perspective=options.getPlayerViewPerspective();
 auto look=player.getViewVector(1.f);
 // Announce the camera before sampling its native pivot. Either hook may
 // run first and neither offset belongs in the clearance or launch ray.
 state.camera=tps::settings();
 bool useShoulder=shoulderInstalled&&perspective==1&&state.camera.active(zoomed);
 auto eye=[&]{
  struct EndSample { bool& flag; ~EndSample(){flag=false;} } end{state.samplingShoulder};
  state.samplingShoulder=useShoulder;
  return VanillaOffsetSystem::getCameraPosition(player,1.f);
 }();
 state.shoulder=useShoulder;
 if(state.shoulder)state.sideClearance=cameraClearance(player,eye,look,state.zoom,state.camera);
 indicators::captureShoulder=state.shoulder;
 tps::showCrosshair=state.shoulder;
 auto& level=player.getLevel();
 auto feet=player.getFeetPos();
 auto rot=player.getRotation();
 if(perspective==2)look=look*(-1.f);
 double range=targetRange.load();
 auto find=[&](aim::Id id)->Actor*{return id?level.getRuntimeEntity(::ActorRuntimeID{id},false):nullptr;};
 bool freeLook=bindings[3].down();
 // A final thrown item can leave its slot before the host callback.
 // Retain the existing 100 ms window only while this view still aims.
 aimSample.keepThrow=state.shoulder&&!canShoot&&(!battle||!freeLook);
 focusStage="camera";
 auto& camera=player.mClient.getCamera();
 auto origin=eye;
 if(perspective==1||perspective==2){
  // A simulation tick can precede the first camera frame. Use the
  // default distance until a matching third-person position arrives.
  origin=eye-look*4.f;
  auto const& pos=camera.mPosition;
  ::Vec3 view{pos->x,pos->y,pos->z};
  if(state.shoulder){
   // Use the same clipped end point as the render hook.
   auto offset=state.zoom.offset(0.,state.camera,state.sideClearance);
   auto side=cameraRight(player,look)*float(offset.side)+::Vec3(0,float(offset.up),0);
   origin=origin+look*float(offset.forward)+side;
   // mPosition may be relative to the render origin. Use the same world
   // coordinates as the lock marker, including near walls.
   std::lock_guard lock(indicators::mutex);
   auto const& frame=indicators::camera;
   if(frame.gen==gen&&nowMillis()-frame.time<75)view=frame.eye;
  }
  auto offset=eye-view;
  double back=offset.x*look.x+offset.y*look.y+offset.z*look.z;
  if(back>0.01&&back<=6&&offset.x*offset.x+offset.y*offset.y+offset.z*offset.z<=back*back+(state.shoulder?6.25:.25))origin=view;
 }
 // Region queries return a borrowed span which visibility checks
 // can reuse. Keep only IDs and reuse the allocation across ticks.
 static thread_local std::vector<aim::Id> ids;
 auto capture=[&](auto const& candidates){
  ids.clear();
  for(auto actor:candidates)
   if(actor&&actor->hasRuntimeID()&&actor->hasCategory(ActorCategory::Mob))
    ids.push_back(actor->getRuntimeID().rawID);
 };
 auto prepareShot=[&](aim::Id target,epic::collision::Vec point){
  auto desired=aim::angles(point.x-feet.x,point.y-eye.y,point.z-feet.z);
  std::lock_guard lock(shotMutex);
  auto now=nowMillis();
  auto prior=lockedShot.owner==owner&&lockedShot.gen==gen&&lockedShot.target==target&&
      lockedShot.instant==instant&&lockedShot.slot==player.getSelectedItemSlot()&&now-lockedShot.time<100
      ?lockedShot.eyes:aim::Aim{rot.x,rot.y};
  lockedShot={owner,gen,target,player.getSelectedItemSlot(),now,instant?desired:aim::shooterTurn(prior,desired),instant};
  aimSample.refreshed=true;
 };
 // Aim from the camera even if the player has turned off target selection.
 // Never publish a target or claim combat input in build mode.
 auto pickRay=[&]{
  // Vanilla mouse-over stops at interaction reach. Java separately
  // picks living entities along the camera ray up to the focus range.
  focusStage="region";
  auto& blocks=player.getDimension().getBlockSourceFromMainChunkSource();
  auto end=origin+look*float(range);
  focusStage="outline";
  auto hit=blocks.clip(origin,end,false,::ShapeType::Outline,int(range*2)+4,false,false,&player,
      [](::BlockSource const&,::Block const&,bool){return true;},false);
  double limit=range;
  if(hit.mType==HitResultType::Tile){
   auto delta=hit.mPos-origin;
   limit=std::min(limit,std::sqrt(double(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z)));
  }
  aim::FocusRay ray{{origin.x,origin.y,origin.z},{look.x,look.y,look.z},limit};
  end=origin+look*float(limit);
  ::AABB bounds(
   ::Vec3{std::min(origin.x,end.x)-1,std::min(origin.y,end.y)-1,std::min(origin.z,end.z)-1},
   ::Vec3{std::max(origin.x,end.x)+1,std::max(origin.y,end.y)+1,std::max(origin.z,end.z)+1});
  focusStage="candidates";
  auto candidates=blocks.fetchEntities(&player,bounds,true,false);
  capture(candidates);
  focusStage="visibility";
  for(auto id:ids){
   auto* actor=find(id);
   if(!actor||actor==&player||actor->isSpectator()||actor->hasCategory(ActorCategory::NonTargetable)||
      epic::targetedsword::sameVehicle<::Actor>(&player,actor))continue;
   auto box=actorBounds(*actor);
   if(!box)continue;
   ray.offer(id,*box);
  }
  if(state.shoulder&&canShoot&&(!battle||!freeLook)){
   double distance=ray.id||hit.mType==HitResultType::Tile?ray.limit:30.+45.*std::clamp(-rot.x/30.,0.,1.);
   prepareShot(0,ray.start+ray.direction*distance);
  }
  return ray;
 };
 if(state.shoulder&&canShoot&&(!battle||!targetEnabled))pickRay();
 if(!battle){
  drawHealth(player,owner,gen,0);
  sampleShield(player,owner.actor,!pole&&!holdingBook&&bindings[4].down());
  for(unsigned i=0;i<std::size(bindings);++i)if(i!=4&&i!=6&&i!=7)bindings[i].button.clear();
  mouseTravel=0;walkRequested=false;guardHeld=false;selectedTarget=0;highlightTarget=0;combatTarget=0;state.gesture={};interceptAttack=false;claimedMouse=false;
  return;
 }
 bool guardInput=!pole&&!climbing(player)&&!holdingBook&&bindings[4].down();
 sampleShield(player,owner.actor,guardInput);
 guardHeld=guardInput&&!shieldHand(player)&&guardAvailable&&learnedGuard!=epic::skills::Id::none;
 int forward=0,left=0;
 bool analog=false,jump=false;
 if(auto input=player.getEntityContext().tryGetComponent<::MoveInputComponent>()){
  using F=::MoveInputState::Flag;
  auto down=[&](F f){return input->mRawInputState->mFlagValues->test(unsigned(f));};
  jump=down(F::JumpDown)||down(F::JumpInputCurrentlyDown)||down(F::JumpInputWasPressed);
  forward=int(down(F::Up)||down(F::UpLeft)||down(F::UpRight))-int(down(F::Down)||down(F::DownLeft)||down(F::DownRight));
  left=int(down(F::Left)||down(F::UpLeft)||down(F::DownLeft))-int(down(F::Right)||down(F::UpRight)||down(F::DownRight));
  auto v=*input->mRawInputState->mAnalogMoveVector;
  analog=v.x*v.x+v.y*v.y>.01f;
 }
 walkRequested=forward||left||analog;
 if(walkRequested||jump)wheel::interrupted=true;
 {
 auto movement=learnedMover.load();
 bool leap=movement==epic::skills::Id::demolition_leap;
 bool pressed=bindings[11].press(),held=bindings[11].down(),shared=bindings[11].key==VK_SPACE;
 captureJump=leap&&rollAllowed(player)&&player.isOnGround();
 if(movement!=epic::skills::Id::none){
  std::lock_guard lock(previewMutex);
  if(owner==localIdentity&&gen==generation.load()){
   auto& input=mover.input;
   input={pressed||input.press,held,shared,shared?(held||pressed||jump):held||pressed,forward,left};
   if(grounded&&input.jump&&shared&&!leap)mover.state.wasJumping=true;
  }
 }
 }
 if(bindings[8].press()&&guardAvailable&&!guardHeld&&rollAllowed(player)&&player.isOnGround()){
  std::lock_guard lock(previewMutex);
  if(!recallLock&&!dodge.locksActions()&&owner==localIdentity)dodge.request={owner,epic::dodge::sampledDirection(forward,left,movementTaps),nowMillis(),gen};
 }
 bool longsword=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::LONGSWORD&&
                 eligibleWeapon(player)&&!player.getVehicle();
 bool greatsword=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::GREATSWORD&&
                 eligibleWeapon(player)&&!player.getVehicle();
 if((longsword||greatsword)&&suppressSprint&&player.isSprinting())player.setSprinting(false);
 bool spear=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::SPEAR&&
            eligibleWeapon(player)&&!player.getVehicle();
 bool heart=spear&&gear::classify(player.getOffhandSlot().getTypeName())==gear::Family::SHIELD;
 bool batto=player.getCarriedItem().getTypeName()=="epicfight:uchigatana"&&eligibleWeapon(player)&&!player.getVehicle();
 bool tachi=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::TACHI&&
            eligibleWeapon(player)&&!player.getVehicle();
 int primary=bindings[aim::attackKey].key;
 bool shared=primary!=0&&bindings[aim::skillKey].key==primary;
 bool tile=player.getLevel().getHitResult().mType==HitResultType::Tile;
 bool single=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::DAGGER&&
             gear::classify(player.getOffhandSlot().getTypeName())!=gear::Family::DAGGER&&
             eligibleWeapon(player)&&!player.getVehicle();
 bool rush=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::DAGGER&&
           gear::classify(player.getOffhandSlot().getTypeName())==gear::Family::DAGGER&&
           eligibleWeapon(player)&&!player.getVehicle();
 bool sword=epic::arsenal::singleSword(player.getCarriedItem().getTypeName(),gear::classify(player.getOffhandSlot().getTypeName()))&&
            eligibleWeapon(player)&&!player.getVehicle();
 // Preserve the normal axe mining control. A dedicated skill key
 // also works over blocks. A shared mouse press must begin off a block.
 bool axe=gear::classify(player.getCarriedItem().getTypeName())==gear::Family::AXE&&
          eligibleWeapon(player)&&!player.getVehicle()&&
          (!shared||primary!=VK_LBUTTON||state.gesture.pending||!tile);
 bool glove=player.getCarriedItem().getTypeName()=="epicfight:glove"&&eligibleWeapon(player)&&!player.getVehicle();
 bool dance=epic::arsenal::dualSword(player.getCarriedItem().getTypeName(),gear::classify(player.getOffhandSlot().getTypeName()))&&
            eligibleWeapon(player)&&!player.getVehicle();
 auto power=tridentPower(player.getCarriedItem());
 bool lightning=power==epic::innate::TridentSkill::lightning&&eligibleWeapon(player)&&!player.getVehicle();
 bool tidal=power==epic::innate::TridentSkill::tsunami&&eligibleWeapon(player)&&!player.getVehicle();
 bool spire=(spear&&!heart)||(power==epic::innate::TridentSkill::spire&&eligibleWeapon(player)&&!player.getVehicle());
 bool call=recallAvailable.load()&&!player.getVehicle();
 bool supportsSkill=call||tidal||lightning||glove||dance||longsword||single||greatsword||sword||axe||tachi||heart||spire||batto||rush;
 bool tapHold=supportsSkill&&shared&&(primary!=VK_LBUTTON||mouseEvents);
 interceptAttack=aim::ownsMouseAttack(eligibleWeapon(player),automatic::restrictMining(player)||epic::arsenal::combatOnly(player.getCarriedItem().getTypeName()),
                                     tile,tapHold&&primary==VK_LBUTTON,primary==VK_LBUTTON);
 bool pressed=bindings[aim::skillKey].press();
 bool attack=bindings[aim::attackKey].press();
 bool extra=bindings[5].press();
 using Action=epic::innate::Action;
 Action intent=Action::none;
 if(!supportsSkill||guardHeld)state.gesture={};
 else if(!shared){state.gesture={};if(pressed)intent=Action::skill;}
 else if(tapHold)intent=state.gesture.update(pressed,bindings[aim::skillKey].down());
 // Custom controls have no vanilla GameMode::attack packet. Preserve
 // only the crosshair ID. The host still validates the sampled blade.
 auto aimedMob=[&]{
  auto& hit=player.getLevel().getHitResult();
  auto* victim=hit.mType==HitResultType::Entity?hit.getEntity():nullptr;
  return victim&&victim->hasRuntimeID()&&!victim->isPlayer()&&victim->hasCategory(ActorCategory::Mob)?
    static_cast<std::uint64_t>(victim->getRuntimeID().rawID):0;
 };
 if(call&&intent==Action::skill){recallPressed=nowMillis();return;}
 if(intent==Action::skill){
  bool sharp=longsword&&gear::classify(player.getOffhandSlot().getTypeName())==gear::Family::SHIELD;
  auto aimed=(lightning||rush||single||sword||axe||sharp||tachi||heart||spire||batto||glove||dance)?aimedMob():0;
  std::lock_guard lock(previewMutex);
  if(rush&&!aimed&&targetEnabled)aimed=state.id;
  if(owner==localIdentity)skillRequest={owner,gen,nowMillis(),single,aimed,greatsword,sword,axe,sharp,tachi,heart,glove,dance,spire,batto,rush,lightning,tidal};
 }
 // A captured mouse edge belongs to the item at press time, even
 // if the crosshair has moved away from the block by this tick.
 if((extra||(attack&&!tapHold&&(primary!=VK_LBUTTON||mouseEvents))||intent==Action::attack)&&
    intent!=Action::skill&&eligibleWeapon(player)&&!guardHeld){
  auto target=aimedMob();
  {
   std::lock_guard lock(previewMutex);
   attackHint={{owner,gen,nowMillis()},target,greatsword&&player.isOnGround()&&player.isSprinting()};
  }
  if(!player.swing(::ActorSwingSource::Attack,::HandSlot::Mainhand)){
   std::lock_guard lock(previewMutex);
   attackHint={};
  }
 }
 bool toggle=bindings[0].press();
 bool requested=toggle;
 int side=int(bindings[2].press())-int(bindings[1].press());
 int motion=mouseTravel.exchange(0);
 bool lockedBefore=state.locked;
 auto previous=state.id;
 if(state.locked&&targetSnap&&!freeLook){
  auto snap=state.snap.update(motion);
  if(!side)side=snap;
 }else state.snap={};
 auto valid=[&](Actor* mob,bool switching=false){
  if(!mob||mob==&player||!mob->hasRuntimeID()||mob->isPlayer()||!mob->hasCategory(ActorCategory::Mob)||
     mob->hasCategory(ActorCategory::NonTargetable)||mob->getDimensionId()!=player.getDimensionId()||
     mob==player.getVehicle()||!mob->isAlive()||mob->isInvisible()||!player.canAttack(*mob))return false;
  auto pos=mob->getFeetPos(),d=pos-feet;
  if(d.x*d.x+d.y*d.y+d.z*d.z>range*range)return false;
  auto box=actorBounds(*mob);
  return box&&aim::canBeSeen({eye.x,eye.y,eye.z},{pos.x,pos.y,pos.z},box->half.y*2.,
                             switching?range:range*range,[&](auto p){
   return player.canSee(::Vec3(float(p.x),float(p.y),float(p.z)),::ShapeType::Collision);
  });
 };
 if(!targetEnabled){drawHealth(player,owner,gen,0);state.id=0;state.locked=false;state.snap={};selectedTarget=0;highlightTarget=0;combatTarget=0;return;}
 auto* current=find(state.id);
 bool replace=state.locked&&targetSnap&&(!current||!current->isAlive());
 if(!valid(current)){state.id=0;state.locked=false;current=nullptr;}
 if(toggle&&lockedBefore){state.locked=false;toggle=false;replace=false;}
 if(!replace&&(!state.locked||freeLook)){
  auto ray=pickRay();
  auto* nearest=find(ray.id);
  state.id=ray.resolve(state.id,nearest&&nearest->getTypeName()=="minecraft:armor_stand",
                       [&](aim::Id){return valid(nearest);});
  if(state.id&&!state.locked){
   auto* focused=find(state.id);
   if(!focused)state.id=0;
   else{
    auto pos=focused->getFeetPos();
    if(!aim::retainsFocus({feet.x,feet.y,feet.z},{origin.x,origin.y,origin.z},
                          {look.x,look.y,look.z},{pos.x,pos.y,pos.z}))state.id=0;
   }
  }
  if(state.id&&state.id!=previous&&state.id==ray.id)
   logger().info("EPIC_RAY focus={} distance={:.3f} range={:.3f}",ray.id,ray.limit,range);
 }
 if((toggle&&!state.id)||replace||(side&&state.locked)){
  focusStage="switch";
  aim::Pick pick{state.locked?side:0,state.id};
  ::Vec3 r{float(range),float(range),float(range)};
  ::AABB region(eye-r,eye+r);
  auto nearby=player.getDimension().getBlockSourceFromMainChunkSource().fetchEntities(&player,region,true,false);
  capture(nearby);
  double yaw=(rot.y+(perspective==2?180.:0.))*std::numbers::pi/180.;
  double pitch=(perspective==2?-rot.x:rot.x)*std::numbers::pi/180.;
  // Use the current frustum when available. The fallback is a 70 degree vertical FOV at 16:9.
  double projX=1./1.245,projY=1./.7002;
  if(!camera.projectionMatrixStack->stack->empty()){
   auto projection=camera.getProjectionMatrix();
   double x=std::abs(projection[0][0]),y=std::abs(projection[1][1]);
   if(x>.05&&x<20&&y>.05&&y<20){projX=x;projY=y;}
  }
  aim::View view{{origin.x,origin.y,origin.z},{look.x,look.y,look.z},
                 {-std::cos(yaw),0.,-std::sin(yaw)},
                 {-std::sin(yaw)*std::sin(pitch),std::cos(pitch),std::cos(yaw)*std::sin(pitch)},projX,projY};
  size_t visible=0;
  for(auto id:ids){
   auto* a=find(id);if(!a||a==&player||!a->isAlive())continue;
   auto box=actorBounds(*a);if(!box)continue;
   auto screen=view.project(*box);
   if(!screen||!valid(a,true))continue;
   auto d=a->getFeetPos()-feet;
   ++visible;
   double distanceSquared=d.x*d.x+d.y*d.y+d.z*d.z;
   if(requested&&visible<=6)logger().info("EPIC_FOCUS candidate={} x={:.2f} y={:.2f} distance={:.2f}",id,screen->x,screen->y,std::sqrt(distanceSquared));
   pick.offer(id,screen->x,distanceSquared,range);
  }
  logger().info("EPIC_FOCUS search mobs={} visibleAhead={} scale={:.2f},{:.2f} choice={}",ids.size(),visible,projX,projY,pick.id);
  if(pick.id)state.id=pick.id;
 }
 if(toggle||replace)state.locked=state.id!=0;
 if(state.locked!=lockedBefore||state.id!=previous)state.trackTicks=0;
 if(requested||side||state.locked!=lockedBefore||state.id!=previous)
  logger().info("EPIC_FOCUS target={} locked={} side={}",state.id,state.locked,side);
 combatTarget=state.id;
 selectedTarget=state.locked?state.id:0;
 auto* mob=find(state.id);
 highlightTarget=mob&&epic::outline::guideVisible(mob->getTypeName())&&showGuide(player,state.locked)?state.id:0;
 if(mob&&highlightTarget){surface::prepare(gen);prepareFocusGear(*mob,state.id,gen);}
 focusStage="health";
 drawHealth(player,owner,gen,state.id);
 focusStage="tracking";
 if(!mob)return;
 auto box=actorBounds(*mob);
 if(!box)return;
 if(state.id!=previous)logger().info("EPIC_FOCUS model={} scale={} width={} height={}",
    mob->getTypeName(),float(mob->mScale),box->half.x*2.,box->half.y*2.);
 auto c=box->center;
 if(state.locked&&!freeLook){
  auto targetEye=mob->getEyePos(),separation=mob->getFeetPos()-feet;
  auto distanceSq=separation.x*separation.x+separation.y*separation.y+separation.z*separation.z;
  auto goal=aim::trackingGoal({eye.x,eye.y,eye.z},{origin.x,origin.y,origin.z},
   {targetEye.x,targetEye.y,targetEye.z},c,distanceSq,perspective==1,state.shoulder);
  auto next=aim::turnInput({rot.x,rot.y},goal);
  if(std::isfinite(next.pitch)&&std::isfinite(next.yaw)){
   state.tracking=true;
   state.turn.target=goal;
   state.freshGoal=true;
   state.lastGoal=nowMillis();
   if(state.shoulder&&canShoot)prepareShot(state.id,aim::aimPoint({targetEye.x,targetEye.y,targetEye.z},c,distanceSq));
   if(!frameInstalled||state.lastGoal-lastAimFrame>75)
    player.localPlayerTurn({float(next.pitch),float(next.yaw)});
   if(state.trackTicks==0||state.trackTicks==1||state.trackTicks==10||state.trackTicks==30){
    logger().info("EPIC_TRACK view={} tick={} pitch={:.2f} yaw={:.2f} error=({:.2f},{:.2f})",perspective,state.trackTicks,rot.x,rot.y,goal.pitch-rot.x,aim::delta(goal.yaw-rot.y));
   }
   ++state.trackTicks;
  }
 }


}
// Vanilla adjusts body yaw again after normalTick. Publish the same
// interpolation pair before rendering so every frame uses the roll heading.
struct RollFacing { std::uint64_t actor; int dimension; float current,previous; };
static thread_local std::optional<RollFacing> pendingRoll;
LL_TYPE_INSTANCE_HOOK(ClientFacing,ll::memory::HookPriority::Normal,LevelRenderer,&LevelRenderer::preRenderUpdate,void,
 ::ScreenContext& context,::LevelRenderPreRenderUpdateParameters& params){
 if(pendingRoll&&enabled&&battle){
  auto* player=mClientInstance.getLocalPlayer();
  if(player&&player->hasRuntimeID()&&std::uint64_t(player->getRuntimeID().rawID)==pendingRoll->actor&&
     int(player->getDimensionId())==pendingRoll->dimension)
   player->setYBodyRotations(pendingRoll->current,pendingRoll->previous);
 }
 origin(context,params);
}
LL_TYPE_INSTANCE_HOOK(PlayerTick,ll::memory::HookPriority::Normal,LocalPlayer,&LocalPlayer::$normalTick,void){
 pendingRoll.reset();
 priorShape[0].restore(*this);
 bool grounded=enabled&&battle&&isOnGround();
 if(enabled&&hasRuntimeID())localShieldActor=std::uint64_t(getRuntimeID().rawID);
 movementTick(*this,false,[&]{ShieldTick scope(*this);origin();});
 if(!enabled.load())return;
 skillpanel::playClicks(*this);
 auto audio=localAudio.exchange(0);
 if(audio&&battle&&hasRuntimeID()&&isAlive()){
  try{
   auto engine=getLevel().getSoundPlayer();
   for(unsigned i=0;i<swordAudio.size();++i)if(audio&(1u<<i)){
    auto source=getPosition();
    float radius=0;
    if(i==30||i==31){
     std::lock_guard lock(slamAudioMutex);
     source=slamPosition;radius=slamRadius;
    }
    auto handle=engine->play(swordAudio[i],source,i==8?5.f:i==26?.3f:1.f,i==26?1.25f:1.f,std::nullopt);
    logger().info("EPIC_LOCAL_AUDIO {} handle={} playing={}",swordAudio[i],handle,engine->isPlayingSound(handle));
    if(radius>0)fractureVisual(*this,source,radius);
   }
  }catch(...){logger().warn("Client audio unavailable");}
 }
 try{impacts::play(*this);dragonfight::emitBreath(*this);bossfx::play(*this);}catch(...){logger().warn("Client hit effects unavailable");}
 struct Observation{unsigned gen{};std::uint64_t id{};int dim{};bool ready{},sleeping{};epic::movement::Stride stride{};epic::movement::Climb climb{};bool rig{},low{};int width{-2};unsigned modeIndex{~0u},strideIndex{~0u};};
 static thread_local Observation previous;
 try{
   if(!isAlive()||!hasRuntimeID()){
    handview::clear(unsigned(getClientSubId()));
    if(unsigned(getClientSubId())==0&&linkedActor)linkedWorldEnded=true;
    if(unsigned(getClientSubId())==0)combatCamera::release(mClient);
    resetParkour();
    clearFocus();previous={};std::lock_guard lock(previewMutex);localIdentity={};wheel::playback.clear();poseStart={};guardHeld=false;dodge={};clearInnate();guardState.join(false);guardView=false;armLayer=0;activeGrip={};activeMotion={};previewClock.clear();renderMailbox.clear();return;
   }
   automatic::prepare(*this);
   auto g=generation.load();
   auto id=static_cast<std::uint64_t>(getRuntimeID().rawID);
   auto dim=static_cast<int>(getDimensionId());auto sleeping=isSleeping();
   if(mobCombat&&battle&&undeadEnabled&&resourcePlayback&&activeWorld())
    trackedMobs.observe(*this,{id,dim},g);
   if(!previous.ready||previous.gen!=g||previous.id!=id||previous.dim!=dim||previous.sleeping!=sleeping){
      logger().info("Epic Fight native lifecycle observer: dimension={} sleeping={}",dim,sleeping);
      previous={g,id,dim,true,sleeping};
   }
   auto index=[](const char* name){
    auto full=MolangVariable::getVariableIndex(HashedString(name).getHash());
    return full!=MolangVariableIndex::Unknown?full:MolangVariable::getVariableIndex(HashedString(name+9).getHash());
   };
   auto publishView=[&]{
    bool ready=resourcePlayback&&activeWorld();
    bool pass=handview::tick(*this,id,dim,g,ready);
    auto viewSlot=unsigned(getClientSubId());
    if(!ready){if(viewSlot<handview::calibrated.size())handview::calibrated[viewSlot]=0;return;}
    auto publish=[&](char const* name,bool on){
     auto slot=index(name);
     if(slot!=MolangVariableIndex::Unknown)mMolangVariables->setMolangVariable(slot,::MolangScriptArg(on?1.f:0.f));
    };
    bool rig=battle&&poses&&!isSpectator();
    auto const& held=getCarriedItem().getTypeName();
    bool wrist=rig&&!pass&&arms&&jointplay::ready&&mClient.getOptions().getPlayerViewPerspective()==0&&
     (held=="minecraft:shield"||melee(held)||held=="minecraft:bow"||held=="minecraft:crossbow"||
      ((held.empty()||held=="minecraft:air")&&armLayer==2));
    shieldWrist=wrist;
    // The skeleton remembers the battle mode even if only the hands yield.
    publish("variable.ef_battle",rig);
    publish("variable.ef_shield_wrist",wrist);
    publish("variable.ef_combat",rig&&!pass);
    if(viewSlot<handview::calibrated.size()){
     auto key=index("variable.ef_pair_lift");
     bool lift=key!=MolangVariableIndex::Unknown&&rig&&!pass&&arms&&jointplay::ready&&
       handview::lift(*this,viewSlot,id);
     if(key!=MolangVariableIndex::Unknown)mMolangVariables->setMolangVariable(key,::MolangScriptArg(lift?1.f:0.f));
     handview::calibrated[viewSlot]=lift?id:0;
    }
   };
   bool linked=linkedActor==id&&unsigned(getClientSubId())==0;
   if(!linked)publishView();
   if(resourcePlayback&&activeWorld()){
    auto stride=index("variable.ef_stride"),combat=index("variable.ef_combat");
    if(ribbons::dynamicWidth){
     auto widthIndex=index("variable.ef_slim");
     int width=-1;
     // Read skin metadata on the local player's tick. The render thread
     // only needs the resulting width, never a borrowed skin reference.
     if(widthIndex!=MolangVariableIndex::Unknown){
      if(mSkin&&mSkin->mSkinImpl){
       auto const& skin=mSkin->mSkinImpl->mObject;
       auto const& name=skin.mDefaultGeometryName.get();
       using Size=SharedTypes::persona::ArmSizeType;
       if(name=="geometry.humanoid.customSlim")width=1;
       else if(name=="geometry.humanoid.custom")width=0;
       else if(skin.mIsPersona){
        if(skin.mArmSizeType==Size::Slim)width=1;
        else if(skin.mArmSizeType==Size::Wide)width=0;
       }
      }
      mMolangVariables->setMolangVariable(widthIndex,::MolangScriptArg(float(width)));
     }
     ribbons::armWidth.store(width);
     if(previous.width!=width){
      previous.width=width;
      logger().info("EPIC_SKIN width={} index={}",width==1?"slim":width==0?"classic":"pack",unsigned(widthIndex));
     }
    }
    auto item=getCarriedItem().getTypeName();
    auto family=gear::classify(item);
    // Skeleton selection follows the mode. The held item only selects
    // its animation and renderer, never the skeleton used by armor.
    bool useRig=battle&&poses&&!isSpectator();
    // The player pass has no attachable animation-frame query. Resolve
    // charged ammunition on the same client stack as the displayed item.
    if(useRig){
     auto shine=[&](char const* name,bool value){
      auto slot=index(name);
      if(slot!=MolangVariableIndex::Unknown)
       mMolangVariables->setMolangVariable(slot,::MolangScriptArg(value?1.f:0.f));
     };
     auto const& off=getOffhandSlot();
     bool onWall=climbing(*this);
     auto* ride=getVehicle();
     shine("variable.ef_stow",onWall||(ride&&gear::mountStows(ride->getTypeName(),gear::classify(item))));
     if(ride&&ride->hasCategory(ActorCategory::Mob)){
      // PlayerPatch.getModelMatrix uses the living mount's yaw pair.
      setYBodyRotations(ride->getInterpolatedBodyRot(1.f),ride->getInterpolatedBodyRot(0.f));
     }
     if(!ride&&!onWall){
      std::optional<std::pair<float,float>> facing;
      {
       std::lock_guard lock(previewMutex);
       if(dodge.motion.id==localIdentity&&dodge.motion.id.actor==id&&dodge.motion.id.dimension==dim&&
          epic::dodge::moving(dodge.motion.age,dodge.motion.recovery)){
        auto age=dodge.motion.age;
        if(!dodge.initialYaw)dodge.initialYaw=getInterpolatedBodyRot(0.f);
        auto yaw=[&](unsigned at){return epic::dodge::facing(*dodge.initialYaw,dodge.modelYaw,at);};
        facing=std::pair{yaw(age+1),yaw(age)};
       }
      }
      if(facing){
       pendingRoll=RollFacing{id,dim,facing->first,facing->second};
       setYBodyRotations(facing->first,facing->second);
      }
     }
     if(onWall){
      // Match UPDATE_Y_TO_NEARBY_LADDER without rotating movement or aim.
      auto& region=getDimension().getBlockSourceFromMainChunkSource();
      auto pos=getFeetBlockPos();
      for(int height=0;height<2;++height,++pos.y){
       auto const& block=region.getBlock(pos);
       if(block.getTypeName()!="minecraft:ladder")continue;
       auto face=block.getState<int>(VanillaStates::FacingDirection());
       if(auto yaw=epic::movement::ladderYaw(face.value_or(-1)))
        setYBodyRotations(*yaw,*yaw);
       break;
      }
     }
     bool mainShine=getCarriedItem().isEnchanted();
     shine("variable.ef_main_glint",mainShine);
     shine("variable.ef_left_glint",off.isEnchanted()||
      (mainShine&&item=="epicfight:glove"&&off.isNull()));
     auto bolt=index("variable.ef_bolt");
     if(family==gear::Family::CROSSBOW&&bolt!=MolangVariableIndex::Unknown){
      auto const& ammo=getCarriedItem().mChargedItem;
      float frame=!loadedCrossbow(*this)?0.f:ammo&&ammo->getTypeName()=="minecraft:firework_rocket"?5.f:4.f;
      mMolangVariables->setMolangVariable(bolt,::MolangScriptArg(frame));
     }
    }
    // Probe the headroom above a crouched player. Use the block shapes
    // so an upper slab counts, but grass and other passable blocks do not.
    auto lowIndex=index("variable.ef_low");
    if(lowIndex!=MolangVariableIndex::Unknown){
     bool low=false;
     if(useRig&&isSneaking()&&!isSwimming()&&!isCrawling()&&!getVehicle()){
      auto probe=getAABB();
      auto floor=getFeetPos().y;
      probe.min.y=floor+1.501f;
      probe.max.y=floor+1.799f;
      std::vector<::AABB> shapes;
      getDimension().getBlockSourceFromMainChunkSource().fetchAABBs(shapes,probe,false);
      for(auto const& shape:shapes){
       if(shape.min.y>=floor+1.499f&&probe.intersects(shape)){low=true;break;}
      }
     }
     mMolangVariables->setMolangVariable(lowIndex,::MolangScriptArg(low?1.f:0.f));
     if(previous.low!=low){
      previous.low=low;
      logger().debug("EPIC_CLEARANCE low={} index={}",low,unsigned(lowIndex));
     }
    }
    // The native overlay clock also runs before the pack registers its
    // stride variable. Only the write to Molang needs a valid index.
    if(useRig){
     auto feet=getFeetPos();
     bool linking=bodyLink.actor==id&&nowMillis()<bodyLink.until.load();
     auto speed=previous.stride.tick(feet.x,feet.z,linking);
     jointplay::gaitSpeed.store(previous.stride.speed*1.16f);
     auto climb=index("variable.ef_climb");
     if(climb!=MolangVariableIndex::Unknown)
      mMolangVariables->setMolangVariable(climb,::MolangScriptArg(previous.climb.tick(feet.y,linking)));
     if(stride!=MolangVariableIndex::Unknown)
      mMolangVariables->setMolangVariable(stride,::MolangScriptArg(speed));
    }else {previous.stride={};previous.climb={};jointplay::gaitSpeed.store(0.f);}
    if(previous.rig!=useRig||previous.modeIndex!=unsigned(combat)||previous.strideIndex!=unsigned(stride)){
     previous.modeIndex=unsigned(combat);previous.strideIndex=unsigned(stride);
     previous.rig=useRig;
     logger().info("EPIC_RIG combat={} modeIndex={} strideIndex={}",useRig,unsigned(combat),unsigned(stride));
    }
   }
   // Only sample the guard button in a focused, mouse-captured game.
   DWORD focus=0;
   GetWindowThreadProcessId(GetForegroundWindow(),&focus);
   auto menu=menuApi();
   bool inMenu=menu&&menu->isMenuOpen&&menu->isMenuOpen();
   const bool focused=!inMenu&&focus==GetCurrentProcessId()&&activeWorld()&&!sleeping;
   // A Bedrock dialog owns the pointer while a progression page is open.
   // It shares the camera editor's stack helpers, never its settings.
   if(treeOpen&&focused&&!tps::editing&&!treeScene){
    auto page=mClient.getSceneFactory().createCommonDialogInfoScreen("Skill Tree","");
    if(page){
     tps::closing=false;
     tps::dialog=page.get();
     treeScene=true;
     tps::stack(mClient)->pushScreen(page,false);
    }
   }
   if(treeScene){
    if(!tps::dialog.load()){
     treeScene=false;
     treeOpen=false;
     tps::apply=false;
    }else if(!treeOpen)tps::requestClose(mClient);
   }
   bool input=focused&&(tps::editing||treeOpen||treeScene||(mClient.isInGameInputEnabled()&&mClient.getMouseGrabbed()));
   static thread_local bool lastInput=false,previousInputReported=false;
   bool accepting=input&&hostSwordEnabled&&nowMillis()-lastHostTick.load()<=350&&!isSpectator();
   if(accepting!=lastInput||!previousInputReported){
    logger().info("EPIC_INPUT active={} focused={} game={} grabbed={} host={}",accepting,focus==GetCurrentProcessId(),mClient.isInGameInputEnabled(),mClient.getMouseGrabbed(),nowMillis()-lastHostTick.load()<=350);
    lastInput=accepting;previousInputReported=true;
   }
   try{
    updateFocus(*this,{id,dim},g,input,grounded);
    // Local input may toggle modes or start a new predicted attack this tick.
    if(linked){g=generation.load();publishView();}
    syncShield(*this);
    static thread_local int previousShield=-1;
    int state=shieldHand(*this)?1+2*int(isSneaking())+4*int(guardRaised(*this))+8*int(shieldWrist.load()):0;
    if(state!=previousShield){
     if(state)logger().info("EPIC_SHIELD crouch={} guard={} wrist={} stock={} transition={}",
       isSneaking(),guardRaised(*this),shieldWrist.load(),getStatusFlag(ActorFlags::Blocking),getStatusFlag(ActorFlags::TransitionBlocking));
     previousShield=state;
    }
   }
   catch(std::exception const& e){
    clearFocus();
    if(targetEnabled.exchange(false))logger().warn("Targeting unavailable at {} ({})",focusStage,e.what());
   }catch(...){
    clearFocus();
    if(targetEnabled.exchange(false))logger().warn("Targeting unavailable at {}",focusStage);
   }
   if(sleeping||!previewMovementEligible(*this)){
    std::lock_guard lock(previewMutex);previewClock.clear();renderMailbox.clear();
    worldLedger.reset();previousWorldPose.reset();previousWorldIdentity={};return;
   }
   std::lock_guard lock(previewMutex);
   if(localIdentity!=epic::preview::Identity{id,dim}){
    resetParkour();
    guardState.join(localIdentity.actor==id);
    dodge={};clearInnate();guardView=false;armLayer=0;activeGrip={};activeMotion={};locomotion={};wheel::playback.clear();}
   localIdentity={id,dim};
   if(battle&&enabled){
    auto snapshot=loadout(*this);
    parcoolView.observeEstimate({id,dim,g,nowMillis(),true},epic::dodge::cost(snapshot.weight,100.,false));
    std::lock_guard guard(hoverMutex);
    snapshot.traits=hoverPassives.forPlayer(id,dim,g);
    if(snapshot.traits.has(epic::skills::Id::berserker)){
     snapshot.hp=preciseHealth(*this);
     snapshot.maxHp=getMaxHealth();
    }
    hoverContext=snapshot;
   }
   if(!battle||!enabled.load()||g!=generation.load()||!swordPoses||!previewClock.active()){renderMailbox.clear();return;}
   auto currentWorld=worldProbe?worldPose(*this):std::nullopt;
   auto oldWorld=previousWorldIdentity==epic::preview::Identity{id,dim}?previousWorldPose:std::nullopt;
   previousWorldPose=currentWorld;previousWorldIdentity={id,dim};
   auto const& main=getCarriedItem().getTypeName();auto const& off=getOffhandSlot().getTypeName();
   if(main!=previewMain||off!=previewOff){
    previewClock.clear();renderMailbox.clear();worldLedger.reset();previousWorldPose.reset();previousWorldIdentity={};return;
   }
   auto frame=previewClock.tick({id,dim},swordPoses->catalog.select(main,off,{.sheathed=katana.sheathed(),.ochs=stance.active()}),swordPoses->catalog);
   if(frame){
     if(!epic::rig::evaluate(swordPoses->rig,swordPoses->catalog.entries()[frame->clip].pose,frame->seconds,previewScratch)){previewClock.clear();renderMailbox.clear();return;}
     renderMailbox.publish({id,dim},g,*frame,{previewScratch.skin.data(),swordPoses->rig.joints.size()},std::chrono::steady_clock::now());
     if(!previewReported){previewReported=true;logger().info("Epic Fight: native swing-driven source pose evaluated; vanilla damage unchanged");}
     // Sample the blade in SOURCE model space only. Never query entities or
     // apply damage using these coordinates until world basis is verified.
     if(worldProbe&&frame->seconds>0&&frame->clip<epic::reference::sword.size()){
       auto const& phase=epic::reference::sword[frame->clip];
       auto end=static_cast<double>(frame->seconds);
       auto identity=[](float)->std::optional<epic::pose::Matrix>{return epic::pose::Matrix{};};
       auto ok=epic::sweep::collect(swordPoses->rig,swordPoses->catalog.entries()[frame->clip].pose,swordPoses->toolIndex,phase,std::max(0.,end-.05),end,1,0,identity,collisionPoseScratch,sweepScratch);
       if(ok&&sweepScratch.count&&!sweepReported){sweepReported=true;logger().info("Epic Fight: source sword sweep sampled; damage not connected");}
       if(worldProbe&&currentWorld&&sweepScratch.count){
        auto begin=std::max(0.,end-.05);
        auto at=[&](float t)->std::optional<epic::pose::Matrix>{
         auto p=epic::worldsword::interpolate(oldWorld.value_or(*currentWorld),*currentWorld,std::clamp((static_cast<double>(t)-begin)/.05,0.,1.));
         return p?epic::worldsword::modelToWorld(*p):std::nullopt;
        };
        if(epic::sweep::collect(swordPoses->rig,swordPoses->catalog.entries()[frame->clip].pose,swordPoses->toolIndex,phase,begin,end,1,0,at,collisionPoseScratch,sweepScratch)){
         auto query=[&](epic::collision::Box b,std::span<epic::collision::Target> out){return queryLocalActors(*this,{id,dim},b,out);};
         epic::worldsword::querySweep(sweepScratch.view(),id,worldLedger,128,query,[&](auto target){
          logger().info("EPIC_SWORD_WORLD_CONTACT clip={} target={} (geometry only; no damage)",frame->clip,target);return true;
         });
        }
       }
     }
   }else{renderMailbox.clear();}
 }catch(...){previous={};std::lock_guard lock(previewMutex);previewClock.clear();renderMailbox.clear();}
}

static std::int64_t nowMillis(){
 return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static bool localSword(Player& p){
 return activeWorld()&&enabled&&battle&&hostSwordEnabled&&nowMillis()-lastHostTick.load()<=350&&eligibleWeapon(p);
}
// Allow vanilla swords through the normal inventory rules only for the
// local combat player. Bedrock still owns item transfers and validation.
LL_TYPE_INSTANCE_HOOK(OffhandSword,ll::memory::HookPriority::Normal,Player,&Player::canStackInOffhand,bool,ItemStack const& stack){
 if(enabled&&activeWorld()&&hostSwordEnabled&&!stack.isNull()&&!isSpectator()&&
    gear::classify(getCarriedItem().getTypeName())==gear::Family::GREATSWORD&&hasRuntimeID()){
  std::unique_lock lock(previewMutex,std::try_to_lock);
  if(!lock.owns_lock()||localIdentity.actor==static_cast<std::uint64_t>(getRuntimeID().rawID))return false;
 }
 if(origin(stack))return true;
 if(!enabled||!battle||!activeWorld()||!hostSwordEnabled||!hasRuntimeID()||isSpectator()||
    nowMillis()-lastHostTick.load()>350||!epic::arsenal::dualSword(stack.getTypeName(),gear::Family::SWORD))return false;
 std::unique_lock lock(previewMutex,std::try_to_lock);
 return lock.owns_lock()&&localIdentity.actor==static_cast<std::uint64_t>(getRuntimeID().rawID)&&
  localIdentity.dimension==static_cast<int>(getDimensionId());
}
static bool blockMining(Player& player){
 if(!activeWorld()||!enabled||!battle||!hostSwordEnabled||!player.isAlive()||player.isSpectator()||
    !(automatic::restrictMining(player)||epic::arsenal::combatOnly(player.getCarriedItem().getTypeName())))return false;
 if(player.isClientSide()&&nowMillis()-lastHostTick.load()>350)return false;
 static std::atomic<bool> seen{};
 if(!seen.exchange(true))logger().info("EPIC_MINING weapon break suppressed");
 return true;
}
// A press aimed at a block never reaches missedSwing. Forward only the
// initial press, once, through the ordinary local mainhand attack path.
static void strikeAtBlock(Player& player){
 if(!player.isClientSide()||(!localSword(player)&&!automatic::restrictMining(player)))return;
 static thread_local std::int64_t previous=0;
 auto now=nowMillis();
 if(now-previous<70)return;
 previous=now;
 auto accepted=player.swing(::ActorSwingSource::Attack,::HandSlot::Mainhand);
 logger().info("EPIC_BLOCK_ATTACK accepted={}",accepted);
}
LL_TYPE_INSTANCE_HOOK(StartMine,ll::memory::HookPriority::Normal,GameMode,&GameMode::$startDestroyBlock,bool,
 ::BlockPos const& pos,uchar face,bool& broken){
 if(mPlayer.isClientSide()&&mPlayer.isLocalPlayer())automatic::step(static_cast<LocalPlayer&>(mPlayer),true,true);
 if(blockMining(mPlayer)){
  if(automatic::restrictMining(mPlayer)&&mDestroyProgress>0)stopDestroyBlock(getDestroyBlockPos());
  broken=false;strikeAtBlock(mPlayer);return false;
 }
 return origin(pos,face,broken);
}
LL_TYPE_INSTANCE_HOOK(ContinueMine,ll::memory::HookPriority::Normal,GameMode,&GameMode::$continueDestroyBlock,bool,
 ::BlockPos const& pos,uchar face,::Vec3 const& at,bool& broken){
 if(blockMining(mPlayer)){
  if(automatic::restrictMining(mPlayer)&&mDestroyProgress>0)stopDestroyBlock(getDestroyBlockPos());
  broken=false;return false;
 }
 return origin(pos,face,at,broken);
}
LL_TYPE_INSTANCE_HOOK(FinishMine,ll::memory::HookPriority::Normal,GameMode,&GameMode::$destroyBlock,bool,
 ::BlockPos const& pos,uchar face){
 if(blockMining(mPlayer))return false;
 return origin(pos,face);
}
static std::atomic<bool> firstSeen{};
enum class InputPath:unsigned{miss,local,target,host};
static std::array<std::atomic<unsigned>,4> suppressed{};
static void noteRepeat(InputPath path){
 auto index=static_cast<unsigned>(path);
 auto n=++suppressed[index];
 constexpr char const* names[]={"miss","local","target","host"};
 if(n==1||n%32==0)logger().info("EPIC_RECOVERY path={} blocked={}",names[index],n);
}
static bool suppressRepeat(Player& p,InputPath path){
 if(!localSword(p))return false;
 auto const& main=p.getCarriedItem().getTypeName();
 epic::preview::Identity id{static_cast<std::uint64_t>(p.getRuntimeID().rawID),static_cast<int>(p.getDimensionId())};
 {
  std::lock_guard lock(previewMutex);
  auto* slot=hostSlot(id,false);
  if(id==localIdentity&&(recallLock||whirl.holding||mover.state.busy()||dodge.locksActions()||guardState.interrupted()||(guardHeld&&guardState.blocking())))return true;
  // The preview clock has only four fixed sword timings. It cannot
  // decide readiness for a different weapon or a scaled animation.
  if(!slot||!slot->state.basicLocked(id,main))return false;
  // Reject premature clicks completely, including their feedback.
  // A subsequent attack needs a fresh press after recovery.
 }
 noteRepeat(path);return true;
}
// Air attacks take a separate client path that can emit a miss sound even
// if the downstream arm swing is rejected. Gate it before native feedback.
LL_TYPE_INSTANCE_HOOK(MissedSword,ll::memory::HookPriority::Normal,LocalPlayer,&LocalPlayer::missedSwing,void){
 if(suppressRepeat(*this,InputPath::miss))return;
 origin();
}
static thread_local unsigned firstDepth=0;
#include "attack_lens.inl"
#include "hand_replay.inl"
static void reportShieldDraw(char const* path){
 static thread_local unsigned reports{};
 if(reports<6){++reports;logger().info("EPIC_SHIELD skipped stock {}",path);}
}
static bool stockWeaponPass(Actor& actor,ItemStack const& item,ItemContextFlags flags){
 if(replayHands::owns(actor)&&!(unsigned(flags)&4u)&&!item.isNull()&&
    item.getTypeName()==actor.getCarriedItem().getTypeName())return true;
 if(!enabled||!battle||!poses||!resourcePlayback||!jointplay::ready||!activeWorld()||
    (unsigned(flags)&4u)||!actor.isLocalPlayer()||actor.isSleeping()||actor.isInvisible()||
    !actor.isAlive()||static_cast<Player&>(actor).isSpectator())return false;
 auto const& id=item.getTypeName();
 if(id!=actor.getCarriedItem().getTypeName())return false;
 // The HUD paper doll can reset the owner's camera variables between
 // drawing the wrist and drawing the stock item. Use the actual pass.
 if(firstDepth||(unsigned(flags)&1u))return !handview::yielded(actor)&&arms&&melee(id);
 return id=="minecraft:trident";
}
static bool stockShieldPass(Actor& actor,ItemStack const& item,ItemContextFlags flags){
 auto pass=static_cast<unsigned>(flags);
 return enabled&&battle&&shieldWrist&&activeWorld()&&!(pass&4u)&&(firstDepth||(pass&1u))&&
        actor.isLocalPlayer()&&item.getTypeName()=="minecraft:shield";
}
// Keep the last Windows x64 argument slot intact. The SDK Brightness
// copy constructor introduces an indirect parameter, but Bedrock passes
// the light level by value here (including 0x0f in full light).
using ItemPassABI=void (ItemInHandRenderer::*)(::BaseActorRenderContext&,::Actor&,::ItemStack const&,::ItemContextFlags,std::uintptr_t);
static bool witchPotion(::Actor& actor,::ItemStack const& item){
 return enabled&&battle&&poses&&mobCombat&&undeadEnabled&&jointplay::ready&&
        actor.getTypeName()=="minecraft:witch"&&item.getTypeName()=="minecraft:potion"&&
        actor.hasRuntimeID()&&actor.mAnimationComponent.get();
}
static bool drinkPose(::Actor& actor,::MatrixStack& stack);
LL_TYPE_INSTANCE_HOOK(ShieldItemPass,ll::memory::HookPriority::Normal,ItemInHandRenderer,reinterpret_cast<ItemPassABI>(&ItemInHandRenderer::renderItemNew),void,
 ::BaseActorRenderContext& context,::Actor& actor,::ItemStack const& item,::ItemContextFlags flags,std::uintptr_t light){
 if(stockWeaponPass(actor,item,flags))return;
 if(stockShieldPass(actor,item,flags))return reportShieldDraw("itemNew");
 origin(context,actor,item,flags,light);
}
LL_TYPE_INSTANCE_HOOK(HandGlint,ll::memory::HookPriority::Normal,DataDrivenModel,&DataDrivenModel::render,void,
 std::shared_ptr<::DataDrivenRenderer> renderer,::ActorRenderData& data,::Vec3 const& pos,::Vec3 const& camera){
 auto draw=[&]{origin(std::move(renderer),data,pos,camera);};
 // The first-person renderer can supply its own animation component.
 // Its hierarchy keys overlap the cached actor's but the poses do not.
 std::optional<replayHands::Scope::Model> replayModel;
 if(replayHands::pass&&replayHands::pass->playing&&firstDepth==1&&!data.mIsInUI&&
    data.mActor==replayHands::pass->player&&!data.mItemStack){
  replayHands::pass->prime(5);
  replayModel.emplace().enter(*replayHands::pass,data.mAnimationComponent);
 }
 if(!enabled||!battle||!poses||!resourcePlayback||!arms||data.mIsInUI||
    (firstDepth&&data.mActor&&handview::yielded(*data.mActor)))return draw();
 if(shieldWrist&&activeWorld()&&((data.mActor&&data.mActor->isLocalPlayer())||(firstDepth&&!data.mActor))){
  auto const& name=mName->getString();
  // Attachable weapons bypass ItemInHandRenderer's sprite hooks. Only
  // skip the stock model, never the player mesh carrying both wrists.
  if(firstDepth&&data.mItemStack){
   auto const& heldId=data.mItemStack->getTypeName();
   if(melee(heldId)||heldId=="minecraft:bow"||heldId=="minecraft:crossbow")return;
  }
  if(name=="geometry.shield"||name=="shield"||name=="minecraft:shield"||
     (data.mItemStack&&data.mItemStack->getTypeName()=="minecraft:shield"))
   return reportShieldDraw("attachable");
 }
 if(data.mItemStack||data.glint)return draw();
 auto* actor=data.mActor;
 if(!actor||!actor->isLocalPlayer())return draw();
 auto& player=static_cast<Player&>(*actor);
 auto const& held=player.getCarriedItem();
 auto const& other=player.getOffhandSlot();
 bool main=held.isEnchanted(),left=other.isEnchanted();
 if(!main&&!left)return draw();
 auto id=held.getTypeName();
 auto* ride=player.getVehicle();
 bool onBack=climbing(player)||(ride&&gear::mountStows(ride->getTypeName(),gear::classify(id)));
 bool weapon=id=="minecraft:bow"||id=="minecraft:crossbow"||
  ((firstDepth||onBack)?melee(id):(id=="minecraft:trident"||id=="epicfight:glove"||epic::firstperson::tool(id)));
 bool paired=left&&(other.getTypeName()=="epicfight:glove"||((firstDepth||onBack)&&melee(id)));
 if(!(main&&weapon)&&!paired)return draw();
 // Wrist-mounted equipment is part of the player mesh. Bedrock
 // supplies no item stack to this pass, so its glint starts disabled.
 // Only the enchanted weapon material reads it.
 struct Restore{bool& value;bool before;~Restore(){value=before;}} guard{data.glint,data.glint};
 data.glint=true;
 draw();
}
static thread_local ::BaseActorRenderContext* handContext{};
static thread_local double handX{},handY{};
static thread_local std::optional<epic::trail::HandSpace> handSpace;
static thread_local std::uint64_t pairedActor{};
static void sampleHandProjection(::Actor const* actor=nullptr){
 if(!handContext)return;
 auto& camera=handContext->mScreenContext.camera;
 if(camera.projectionMatrixStack->stack->empty())return;
 auto p=camera.getProjectionMatrix();
 double sx=std::abs(p[0][0]),sy=std::abs(p[1][1]);
 if(sx>.1&&sx<10&&sy>.1&&sy<10&&std::abs(p[2][3])>.5){
  handX=sx;handY=sy;
  if(pairedActor&&actor&&actor->hasRuntimeID()&&std::uint64_t(actor->getRuntimeID().rawID)==pairedActor&&
     !camera.viewMatrixStack->stack->empty()&&!camera.worldMatrixStack->stack->empty()){
   auto measured=epic::trail::HandSpace::read(p,*camera.viewMatrixStack->top()._m,*camera.worldMatrixStack->top()._m);
   if(measured)handSpace=*measured;
  }
 }
}
LL_TYPE_INSTANCE_HOOK(FirstPass,ll::memory::HookPriority::Normal,ItemInHandRenderer,&ItemInHandRenderer::renderFirstPerson,void,
 ::BaseActorRenderContext& context,::Matrix const& projection,::ItemContextFlags flags){
 struct Depth{Depth(){++firstDepth;}~Depth(){--firstDepth;}} guard;
 std::optional<replayHands::Scope> replay;
 if(firstDepth==1&&replayHands::ready()){
  auto state=epic::handreplay::state();
  if(epic::handreplay::recording(state)||epic::handreplay::watching(state))
   replay.emplace().enter(context,flags,state);
 }
 // The parameter is prevProj, the world camera that will be restored
 // after the arm pass. Read the hand lens while its geometry is drawn.
 if(!ribbons::active())return origin(context,projection,flags);
 struct Scope{
  ::BaseActorRenderContext* previous=handContext;
  std::optional<epic::trail::HandSpace> space=handSpace;
  std::uint64_t owner=pairedActor;
  double x=handX,y=handY;
  ~Scope(){handContext=previous;handSpace=space;pairedActor=owner;handX=x;handY=y;}
 } scope;
 handContext=&context;
 handX=handY=0.;
 handSpace.reset();pairedActor=0;
 std::uint64_t firstActor{};
 auto slot=unsigned(context.mScreenContext.subClientId);
 if(slot<handview::pairedHands.size()&&enabled&&battle&&poses&&arms&&activeWorld()&&jointplay::ready){
  auto actor=ribbons::actorId.load();
  auto* player=context.mClientInstance.getLocalPlayer();
  if(actor&&player&&player->hasRuntimeID()&&actor==std::uint64_t(player->getRuntimeID().rawID)&&
     !context.mScreenContext.isDrawingUI&&!context.mIsRenderingOnMap){
   firstActor=actor;
   if(handview::pairedHands[slot].load()==actor&&!handview::yielded(slot,actor))pairedActor=actor;
  }
 }
 origin(context,projection,flags);
 auto const& p=*projection._m;
 double sx=std::abs(p[0][0]),sy=std::abs(p[1][1]);
 if(!(sx>0&&sy>0))return;
 auto lens=epic::trail::handLens(sx,sy,handX,handY);
 ribbons::View capture{nowMillis(),true,lens[0],lens[1]};
 capture.firstActor=firstActor;
 capture.pairedLift=pairedActor&&slot<handview::calibrated.size()&&handview::calibrated[slot].load()==pairedActor;
 if(pairedActor)capture.light=particlelight::capture(context);
 if(pairedActor&&handSpace&&std::abs(lens[0]-handX)+std::abs(lens[1]-handY)<1.e-4)
  capture.hand=handSpace;
 ribbons::view(capture);
 static bool reported{};
 if(!reported){
  reported=true;
  logger().info("EPIC_HAND_LENS world={} pass={} used={}",sy,handY,lens[1]);
 }
}
static bool worldItemPose(::Actor& actor,::MatrixStack& stack,bool block,bool mainHand,std::string_view item);
LL_TYPE_INSTANCE_HOOK(FirstSword,ll::memory::HookPriority::Normal,ItemInHandRenderer,&ItemInHandRenderer::renderItem,void,
 ::BaseActorRenderContext& context,::Actor& actor,::ItemStack const& item,bool json,::ItemContextFlags flags,bool asIs,bool mainHand){
 if(handContext)sampleHandProjection(&actor);
 if(mainHand&&stockWeaponPass(actor,item,flags))return;
 auto draw=[&]{origin(context,actor,item,json,flags,asIs,mainHand);};
 if(witchPotion(actor,item)){
  auto& stack=*context.mScreenContext.camera.worldMatrixStack;
  if(stack.stack->size()>=2){
   auto scope=stack.push(false);
   if(drinkPose(actor,stack))asIs=true;
   return draw();
  }
 }
 // With visible arms the item must inherit the equipped hand transform.
 // A second screen-space sword arc would detach the grip during attacks.
 if(!battle||!enabled||!poses||((firstDepth||(unsigned(flags)&1u))&&handview::yielded(actor)))return draw();
 if(resourcePlayback&&arms){
  // A sneaking player can get a separate stock shield draw even with
  // the attachable hidden. Only suppress it when the wrist pass owns it.
  if(stockShieldPass(actor,item,flags))return reportShieldDraw("item");
  // Bedrock keeps a separate stock arm for non-attachable items.
  // Only replace its transform on the local world pass.
  if(!firstDepth&&!(static_cast<unsigned>(flags)&5u)&&jointplay::ready&&activeWorld()&&actor.isLocalPlayer()&&
     !actor.isInvisible()&&gear::classify(item.getTypeName())==gear::Family::unknown&&
     !actor.isSleeping()&&!static_cast<Player&>(actor).isSpectator()){
   auto& stack=*context.mScreenContext.camera.worldMatrixStack;
   if(stack.stack->size()>=3){
    auto scope=stack.push(false);
    auto const& id=item.getTypeName();
    if(worldItemPose(actor,stack,item.mBlock!=nullptr,mainHand,id))
     asIs=true; // The raw sprite is already centred and oriented on the hand.
    return draw();
   }
  }
  // Both combat cameras carry tools on the articulated wrist or chest.
  if(mainHand&&activeWorld()&&actor.isLocalPlayer()&&!actor.isInvisible()&&jointplay::ready&&
     epic::firstperson::tool(item.getTypeName())){
   auto& player=static_cast<Player&>(actor);
   if(!player.isSpectator()&&!player.isSleeping())return;
  }
  return draw();
 }
 if(!mainHand||(!firstDepth&&!(static_cast<unsigned>(flags)&1u))||
    !actor.hasRuntimeID()||!melee(item.getTypeName()))return draw();
 auto now=std::chrono::steady_clock::now();
 static thread_local epic::render::Frame frame;
 epic::preview::Identity id{static_cast<std::uint64_t>(actor.getRuntimeID().rawID),static_cast<int>(actor.getDimensionId())};
 if(!renderMailbox.read(id,generation.load(),now,frame))return draw();
 auto t=epic::render::renderTime(frame,now);if(!t)return draw();
 auto assets=renderAssets.load(std::memory_order_acquire);
 if(!assets||assets->toolIndex>=assets->rig.joints.size()||frame.clip.clip>=assets->catalog.entries().size())return draw();
 static thread_local epic::rig::Sample handPose;
 auto const& motion=assets->catalog.entries()[frame.clip.clip];
 if(!epic::rig::evaluate(assets->rig,motion.pose,*t,handPose))return draw();
 auto offset=epic::firstperson::project(handPose.model[assets->toolIndex],*t,motion.duration);
 if(!offset)return draw();
 auto const& arc=*offset;
 auto& stack=*context.mScreenContext.camera.worldMatrixStack;
 if(stack.stack->empty())return draw();
 auto scope=stack.push(false);
 auto& matrix=stack.getTop();
 matrix.translate(arc.x,arc.y,arc.z);
 matrix.rotate(arc.yaw,0.f,1.f,0.f);
 matrix.rotate(arc.roll,0.f,0.f,1.f);
 matrix.rotate(arc.pitch,1.f,0.f,0.f);
 if(!firstSeen.exchange(true))logger().info("EPIC_FIRST_PERSON Tool_R sampled");
 draw();
}
// Exact signature observed in pinned 26.60.13 SDK LocalPlayer.h (CI run 47678436512).
LL_TYPE_INSTANCE_HOOK(PlayerSwing,ll::memory::HookPriority::Normal,LocalPlayer,&LocalPlayer::$swing,bool,::ActorSwingSource source,::HandSlot hand){
 if(source==::ActorSwingSource::Attack&&hand==::HandSlot::Mainhand)automatic::step(*this,true);
 if(source==::ActorSwingSource::Mine&&hand==::HandSlot::Mainhand){
  if(blockMining(*this))return false;
  if(activeWorld()&&everyday)digUntil=nowMillis()+300;
 }
 if(source==::ActorSwingSource::Attack&&hand==::HandSlot::Mainhand&&enabled&&battle&&
    hostSwordEnabled&&activeWorld()&&restrictedRide(*this))return false;
 bool sword=source==::ActorSwingSource::Attack&&hand==::HandSlot::Mainhand&&localSword(*this);
 if(sword&&(climbing(*this)||suppressRepeat(*this,InputPath::local))){
  if(poses&&resourcePlayback&&*mSwingingHand==::HandSlot::Mainhand){
   mSwingingHand->reset();mSwingTime=0;mAttackAnim=0.f;mOAttackAnim=0.f;
  }
  return false;
 }
 auto result=origin(source,hand);
 // Keep the accepted network request. The resource clip owns the local
 // mainhand pose; a second default swing would leak through its blend.
 if(sword&&result&&hasRuntimeID())handview::predict(*this);
 if(sword&&poses&&resourcePlayback&&result&&*mSwingingHand==::HandSlot::Mainhand){
  mSwingingHand->reset();mSwingTime=0;mAttackAnim=0.f;mOAttackAnim=0.f;
 }
 if(!battle||!activeWorld()||!result||!enabled.load(std::memory_order_acquire)||source!=::ActorSwingSource::Attack||hand!=::HandSlot::Mainhand)return result;
 try{
   if(!isAlive()||!hasRuntimeID()||isSleeping()||!previewMovementEligible(*this)){
    std::lock_guard lock(previewMutex);previewClock.clear();renderMailbox.clear();
    worldLedger.reset();previousWorldPose.reset();previousWorldIdentity={};return result;
   }
   auto previous=acceptedSwings.fetch_add(1,std::memory_order_relaxed);
   if(previous==0)logger().info("Epic Fight: native accepted mainhand attack swing observed (diagnostic; vanilla handling unchanged)");
   std::lock_guard lock(previewMutex);
   if(enabled.load()&&swordPoses){
    auto const main=getCarriedItem().getTypeName();
    auto const off=getOffhandSlot().getTypeName();
    if(main!=previewMain||off!=previewOff){
     previewClock.clear();renderMailbox.clear();previewMain=main;previewOff=off;
    }
    auto const* sequence=swordPoses->catalog.select(main,off,{.sheathed=katana.sheathed(),.ochs=stance.active()});
    std::optional<unsigned> special;
    using Event=epic::weaponpreview::Catalog::AttackEvent;
    if(sequence){
     std::optional<Event> event;
     auto grounded=isOnGround();
     if(getVehicle()){
      if(restrictedRide(*this))return result;
      event=Event::mount;
     }else if(!grounded)event=Event::air;
     else if(grounded&&isSprinting()&&!stance.active())event=Event::dash;
     if(event){
      special=swordPoses->catalog.attack(sequence->family,sequence->style,*event);
      if(!special){previewClock.clear();renderMailbox.clear();return result;}
     }
    }
    auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
    bool started=previewClock.swing(id,sequence,swordPoses->catalog,special);
    // A vanilla swing rejected by the source recovery gate must not
    // interrupt an ongoing preview pose; clearing eligibility still cancels.
    if(started||!previewClock.active()){if(!started)renderMailbox.clear();worldLedger.reset();previousWorldPose.reset();previousWorldIdentity={};}
    if(started){
     auto f=previewClock.initial(swordPoses->catalog);
     if(f&&epic::rig::evaluate(swordPoses->rig,swordPoses->catalog.entries()[f->clip].pose,0.f,previewScratch))
      renderMailbox.publish(id,generation.load(),*f,{previewScratch.skin.data(),swordPoses->rig.joints.size()},std::chrono::steady_clock::now(),true);
     else renderMailbox.clear();
    }
   }
 }catch(...){}
 return result;
}
// Exact signature in GameMode.h from pinned SDK run 47699805041.
 // This observes targeted vanilla attack acceptance, not server-side damage.
 // The target reference may cease to be valid during origin; do not access
 // the actor afterward or retain its address. No attack or packet replacement.
 LL_TYPE_INSTANCE_HOOK(TargetAttack,ll::memory::HookPriority::Normal,GameMode,&GameMode::$attack,bool,::Actor& target,::Vec3 const& hitPosition){
  if(mPlayer.isClientSide()&&mPlayer.isLocalPlayer())automatic::step(static_cast<LocalPlayer&>(mPlayer),true);
  if(enabled.load())try{trace(Trace::targetEntry,"GameMode targeted attack entered");}catch(...){}
  if(!target.isPlayer()&&mPlayer.isClientSide()&&target.hasRuntimeID()&&suppressRepeat(mPlayer,InputPath::target))return false;
  auto result=origin(target,hitPosition);
  if(!result&&enabled.load())try{trace(Trace::targetRejected,"GameMode returned false");}catch(...){}
  if(result&&enabled.load(std::memory_order_acquire)){
   try{
    if(acceptedTargetAttacks.fetch_add(1,std::memory_order_relaxed)==0)
      logger().info("Epic Fight: native targeted attack accepted; not a confirmed damage event");
   }catch(...){}
  }
  return result;
 }
// Experimental server-side targeted sword replacement. Do not apply a
// second damage event: intercept the original request, then invoke the same
// native attack once at a successful animated contact. Non-sword and client
// paths remain vanilla. This hook does not synthesize attack packets.
using AttackWithParams=::ActorHurtResult (Player::*)(::Actor&,::SharedTypes::Legacy::ActorDamageCause const&,Player::AttackParameters const&);
LL_TYPE_INSTANCE_HOOK(HostTargetAttack,ll::memory::HookPriority::Normal,Player,static_cast<AttackWithParams>(&Player::attack),::ActorHurtResult,
 ::Actor& target,::SharedTypes::Legacy::ActorDamageCause const& cause,Player::AttackParameters const& parameters){
 if(hostReplay&&cause==::SharedTypes::Legacy::ActorDamageCause::EntityAttack){
  using Decision=epic::targetedsword::ReplayDecision;
  auto decision=hostReplay->claim(this,std::addressof(target));
  if(decision==Decision::allow)return origin(target,cause,parameters);
  if(decision==Decision::duplicate)return noHostHit();
 }
 if(!activeWorld()||!enabled.load()||!battle.load()||!hostSwordEnabled.load())return origin(target,cause,parameters);
 try{
  trace(Trace::hostEntry,"Player::attack reached");
  if(isClientSide()){trace(Trace::hostClient,"Player::attack on client; vanilla");return origin(target,cause,parameters);}
  if(cause!=::SharedTypes::Legacy::ActorDamageCause::EntityAttack){trace(Trace::hostCause,"non-EntityAttack cause; vanilla");return origin(target,cause,parameters);}
  // A vanilla fallback must cancel an outstanding deferred request first.
  // Never call native origin while holding the preview mutex.
  auto cancel=[&](){
   if(!hasRuntimeID())return;
   auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
   std::lock_guard lock(previewMutex);
   if(auto* slot=hostSlot(id,false))slot->state.clear();
  };
  // A restricted rider cannot bypass the mount rules through vanilla damage.
  if(restrictedRide(*this)||getVehicle()==&target){cancel();return noHostHit();}
  if(!hostEligible(*this)||target.isPlayer()||!target.isAlive()||!target.hasRuntimeID()||target.getDimensionId()!=getDimensionId()){
   trace(Trace::hostEligibility,"host sword or target ineligible; vanilla");cancel();return origin(target,cause,parameters);
  }
  if(climbing(*this)){cancel();return noHostHit();}
  auto p=worldPose(*this);if(!p||!actorBounds(target)){trace(Trace::hostBounds,"host pose or target bounds unavailable; vanilla");cancel();return origin(target,cause,parameters);}
  if(!canAttack(target)||!canSee(target.getHeadPos(),::ShapeType::Collision)){trace(Trace::hostVisibility,"native target attackability or visibility rejected");cancel();return noHostHit();}
  auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
  std::unique_lock lock(previewMutex);
  auto* slot=hostSlot(id,true);
  if(id==localIdentity&&(recallLock||whirl.holding||mover.state.busy()||dodge.locksActions()||guardState.interrupted()||(guardHeld&&guardState.blocking())))return noHostHit();
  if(!enabled||!battle||!hostSwordEnabled||!swordPoses||!slot){
   lock.unlock();return origin(target,cause,parameters);
  }
  if(slot->state.begin({id,static_cast<std::uint64_t>(target.getRuntimeID().rawID),getCarriedItem().getTypeName(),*p,false,isSprinting(),loadout(*this)}))
   {trace(Trace::hostQueued,"first deferred host attack queued");logger().info("EPIC_HOST_SWORD_REQUEST accepted; native damage deferred to contact");}
  return noHostHit();
 }catch(...){return noHostHit();}
}
LL_TYPE_INSTANCE_HOOK(HostSwing,ll::memory::HookPriority::Normal,ServerPlayer,&ServerPlayer::$swing,bool,::ActorSwingSource source,::HandSlot hand){
 if(!hostReplay&&enabled&&battle&&hostSwordEnabled&&source==::ActorSwingSource::Attack&&
    hand==::HandSlot::Mainhand&&activeWorld()&&restrictedRide(*this))return false;
 if(!hostReplay&&enabled&&battle&&hostSwordEnabled&&source==::ActorSwingSource::Attack&&
    hand==::HandSlot::Mainhand&&hostEligible(*this)){
  if(climbing(*this))return false;
  epic::preview::Identity id{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
  std::lock_guard lock(previewMutex);
  auto slot=hostSlot(id,false);
  if(id==localIdentity&&(recallLock||whirl.holding||mover.state.busy()||dodge.locksActions()||guardState.interrupted()||(guardHeld&&guardState.blocking())))return false;
  if(slot&&slot->state.basicLocked(id,getCarriedItem().getTypeName())&&!slot->state.startingClip()){
   noteRepeat(InputPath::host);return false;
  }
 }
 auto accepted=origin(source,hand);
 if(!accepted||hostReplay||!battle||!enabled||!hostSwordEnabled||
    source!=::ActorSwingSource::Attack||hand!=::HandSlot::Mainhand)return accepted;
 try{
  if(!hostEligible(*this))return accepted;
  auto p=worldPose(*this);if(!p)return accepted;
  epic::preview::Identity id{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
  std::lock_guard lock(previewMutex);
  if(enabled&&battle&&hostSwordEnabled&&swordPoses){
   auto slot=hostSlot(id,true);
   std::uint64_t aimed=0;
   bool sprint=isSprinting();
   if(id==localIdentity&&attackHint.request.id==id){
    if(inputActive&&attackHint.request.generation==generation.load()&&nowMillis()-attackHint.request.time<=150){
     aimed=attackHint.target;
     if(attackHint.greatswordDash&&isOnGround()&&gear::classify(getCarriedItem().getTypeName())==gear::Family::GREATSWORD)
      sprint=true;
    }
    attackHint={};
   }
   if(slot&&slot->state.begin({id,aimed,getCarriedItem().getTypeName(),*p,aimed==0,sprint,loadout(*this)}))
    logger().info("EPIC_HOST_SWORD_REQUEST host swing");
  }
 }catch(...){}
 return accepted;
}
// Ask Bedrock to evaluate the resource clip as a separate controller.
// Never submit a command or replace the default animation controller.

static void playSwordSound(ServerPlayer& player,std::string_view sound){
 if(!resourcePlayback||!player.hasRuntimeID())return;
 std::lock_guard lock(previewMutex);
 if(localIdentity.actor!=static_cast<std::uint64_t>(player.getRuntimeID().rawID)||
    localIdentity.dimension!=static_cast<int>(player.getDimensionId()))return;
 for(unsigned i=0;i<swordAudio.size();++i)if(sound==swordAudio[i])localAudio.fetch_or(1u<<i);
}
static std::string animationName(std::string_view path){
 if(path.starts_with("parcool.epic."))return "animation."+std::string(path);
 if(path=="biped/living/walk")return "animation.epicfight.walk";
 if(path=="biped/living/run")return "animation.epicfight.run";
 for(unsigned i=0;i<4;++i)if(path==epic::reference::swordActions[i].clip)
  return "animation.epicfight.sword_"+std::to_string(i+1);
 if(path.starts_with("biped/"))path.remove_prefix(6);
 std::string name(path);std::replace(name.begin(),name.end(),'/','.');
 return "animation.epicfight."+name;
}
using BoneMap=std::unordered_map<::SkeletalHierarchyIndex,std::vector<::BoneOrientation>>;
#include "mob_link.inl"
static bool drinkPose(::Actor& actor,::MatrixStack& stack){
 auto const& frames=*stack.stack;
 // The carried stack can reach the client before the drink animation.
 // Follow the displayed hand throughout that transition as well.
 auto read=[](auto const& src){
  epic::pose::Matrix out;
  for(int i=0;i<3;++i)for(int j=0;j<4;++j)out.m[i*4+j]=src[j][i];
  return out;
 };
 for(auto const& [key,bones]:*actor.mAnimationComponent.get()->mBoneOrientations){
  if(!std::any_of(bones.begin(),bones.end(),[](auto const& b){
   auto const& name=b.mName->getString();
   return name=="rightforearm"||name=="rightForearm";
  }))continue;
  for(auto const& bone:bones){
   auto const& name=bone.mName->getString();
   if(name!="rightitem"&&name!="rightItem")continue;
   auto wrist=read(*bone.mMatrix->_m);
   auto result=epic::held::drinkBottle(read(*frames[frames.size()-3]._m),wrist);
   if(mobDiagnostics){
    static thread_local bool logged{};
    if(!logged)logger().info("EPIC_WITCH grip={} socket={} valid={}",name,wrist.m[7],bool(result));
    logged=true;
   }
   if(!result)return false;
   auto& out=*stack.getTop()._m;
   for(int i=0;i<3;++i)for(int j=0;j<4;++j)out[j][i]=float(result->m[i*4+j]);
   return true;
  }
 }
 return false;
}
static bool playReaction(Player& player,::Actor& victim,std::string_view path,float link,unsigned ticks=0,bool loop=false,bool attack=false){
 if(!resourcePlayback||!poses)return false;
 // A stagger or special pose replaces the swing in this callback, before
 // the next AI tick. Cut emission now, leaving the existing edges to fade.
 if(!attack&&!victim.isPlayer()&&ribbons::mobsActive()){
  auto id=std::uint64_t(victim.getRuntimeID().rawID);
  auto it=undead.nearby.find(id);
  if(it!=undead.nearby.end()&&it->second.trail){
   it->second.trail=false;
   ribbons::stopMob(id);
  }
 }
 // Mobs have Java's elbows and knees. Other players keep the vanilla skeleton.
 if(!victim.isPlayer())path=epic::undead::jointed(path);
 auto packet=::MinecraftPackets::createPacket(::MinecraftPacketIds::TriggerAnimation);
 if(!packet||packet->getId()!=::MinecraftPacketIds::TriggerAnimation)return false;
 auto& payload=static_cast<::AnimateEntityPacket&>(*packet);
 payload.mRuntimeIds->assign(1,victim.getRuntimeID());
 *payload.mAnimation=animationName(path);
 *payload.mNextState="default";
 *payload.mController="controller.animation.epicfight.reaction";
 *payload.mStopExpression=loop?std::string("0"):ticks?"query.anim_time >= "+std::to_string(.05f*ticks):"query.any_animation_finished";
 payload.mStopExpressionVersion=::MolangVersion::Latest;
 bool jointed=loop&&!victim.isPlayer()&&jointplay::ready;
 if(jointed)moblink::start(victim.getRuntimeID().rawID,*payload.mAnimation,link,attack);
 payload.mBlendOutTime=jointed?0.f:link;
 player.sendNetworkPacket(*packet);
 if(path.starts_with("wither/")||path.starts_with("dragon/"))bossfx::animation(victim,path);
 return true;
}
// Only replace the melee action. Navigation, hostility, sunlight, drops
// and target selection still belong to the server's actual mob.
static bool teleportKick(::Mob& mob,::Vec3 feet,::Vec3 delta){
 double distance=std::hypot(delta.x,delta.z);
 if(distance<.01)return false;
 auto& region=mob.getDimension().getBlockSourceFromMainChunkSource();
 auto x=feet.x-float(1.414*delta.x/distance),z=feet.z-float(1.414*delta.z/distance);
 auto y=float(std::floor(feet.y+.01f));
 if(!region.isSolidBlockingBlock(int(std::floor(x)),int(y)-1,int(std::floor(z))))return false;
 ::AABB probe({x-.31f,y+.01f,z-.31f},{x+.31f,y+2.95f,z+.31f});
 std::vector<::AABB> blocks;
 region.fetchAABBs(blocks,probe,false);
 for(auto const& block:blocks)if(probe.intersects(block))return false;
 if(region.containsAnyLiquid(probe))return false;
 mob.teleport({x,y,z},mob.getDimensionId());
 return true;
}
// Looping gaits run until replaced. Hand the mob back to its own animations
// whenever this controller stops owning it.
static void releaseGait(ServerPlayer& player,std::uint64_t id,epic::undead::Series& action){
 moblink::forget(id);
 if(action.trail){action.trail=false;ribbons::stopMob(id);}
 auto* entity=player.getLevel().getRuntimeEntity(::ActorRuntimeID{id},false);
 if(action.locked&&entity&&entity->hasCategory(::ActorCategory::Mob)&&!entity->isPlayer())
  attackSpeedLock(static_cast<::Mob&>(*entity),false);
 action.locked=false;
 if(!action.owned)return;
 action.owned=false;action.gaitClip={};
 if(entity&&entity->isAlive())playReaction(player,*entity,"undead/release",.15f);
 else if(entity&&action.style.pattern==epic::undead::Pattern::golem)
  playReaction(player,*entity,"iron_golem/death",.16f);
 else if(entity&&action.style.pattern==epic::undead::Pattern::hoglin)
  playReaction(player,*entity,"hoglin/death",.16f);
}
static void releaseGaits(ServerPlayer& player){
 for(auto& [id,action]:undead.nearby)releaseGait(player,id,action);
 undead={};
}
static void blockedAttacker(Player& player,::Actor* attacker);
static float knockbackResistance(::Actor& actor){
 auto attr=actor.getAttribute(::SharedAttributes::KNOCKBACK_RESISTANCE());
 float current=attr.mPtr?float(attr.mPtr->mCurrentValue):0.f;
 unsigned pieces=0;
 for(int i=0;i<4;++i){
  auto const& armor=actor.getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i));
  if(!armor.isNull()&&armor.getTypeName().starts_with("minecraft:netherite_"))++pieces;
 }
 // The engine may already include worn equipment. Never add it twice.
 return std::clamp(current,epic::stun::resistanceFloor(actor.getTypeName(),pieces),1.f);
}
static ::Vec3 stunMotion(::Actor& actor,::Vec3 away,float force){
 if(!(force>0.f))return {0,0,0};
 auto distance=std::hypot(away.x,away.z);
 if(distance<.01f){
  auto& random=actor.getLevel().getRandom();
  do{
   away.x=(random.nextFloat()-random.nextFloat())*.01f;
   away.z=(random.nextFloat()-random.nextFloat())*.01f;
   distance=std::hypot(away.x,away.z);
  }while(distance<.01f);
 }
 return {away.x/distance*force,0.f,away.z/distance*force};
}
static void sendDefenderMotion(Player& player,::Vec3 const& v){
 if(auto packet=::MinecraftPackets::createPacket(::MinecraftPacketIds::SetActorMotion)){
  auto& motion=static_cast<::SetActorMotionPacket&>(*packet);
  *motion.mRuntimeId=player.getRuntimeID();
  *motion.mMotion=v;
  player.sendNetworkPacket(*packet);
 }
}
// MoveCoordFunctions.MOB_ATTACK_TARGET_LOOK stops the pursuit path while
// turning into an attack. AttackAnimation locks locomotion through recovery.
// The displacement authored into the clip is applied separately below.
static void suspendPursuit(::Mob& mob){
 auto& context=mob.getEntityContext();
 if(auto nav=context.tryGetComponent<::NavigationComponent>();nav&&nav->mNavigation)
  nav->mNavigation->stop(*nav,mob);
 if(auto control=context.tryGetComponent<::MoveControlComponent>())control->mHasWanted=false;
}
static bool reactToHit(Player&,::Actor&,epic::stun::Strike,std::optional<::Vec3>);
// Keep the native target and navigation goals. Defer the shooter's next
// burst only while the host is driving this mob's animated throw.
static bool deferRangedAttack(::Mob& mob,bool report){
 auto goals=mob.getEntityContext().tryGetComponent<::GoalSelectorComponent>();
 if(!goals)return false;
 for(auto& [id,entry]:*goals->mGoalMap){
  auto* base=entry.mGoal.get();
  if(!base)continue;
  auto const& name=*base->mName;
  if(report)logger().info("EPIC_RANGED goal={} active={}",name,entry.mUsed);
  if(name!="ranged_attack"&&name!="behavior.ranged_attack"&&name!="minecraft:behavior.ranged_attack")continue;
  auto& attack=static_cast<::RangedAttackGoal&>(*base);
  if(attack.mReloadBurstTicks<4)attack.mReloadBurstTicks=4;
  return true;
 }
 return false;
}
// EvokerPatch leaves the vanilla spell goals intact. Keep the Bedrock
// spawner (ground checks, sound, damage and ownership), but present only
// Java's eligible choice for this goal update. Restore the definition
// immediately so other modes and unrelated summon goals are unaffected.
LL_STATIC_HOOK(MobGoals,ll::memory::HookPriority::Normal,&GoalSelectorSystem::_tickGoalSelectorComponent,void,
 ::ActorOwnerComponent& owner){
 using epic::rangedmob::Spell;
 auto* a=owner.mActor.get();
 if(a&&(dragonfight::controls(*a)||witherfight::controls(*a)))return;
 if(!a||undead.nearby.empty()||!a->hasRuntimeID())return origin(owner);
 auto it=undead.nearby.find(std::uint64_t(a->getRuntimeID().rawID));
 if(it==undead.nearby.end())return origin(owner);
 // DrownedTargetChasingGoal keeps pursuing after a throw. A native
 // ranged goal would otherwise stop ten blocks away during cooldown.
 if(a->getTypeName()=="minecraft:drowned"&&it->second.style.weapon==gear::Family::TRIDENT&&
    !a->getVehicle()&&undead.controls(static_cast<::Mob&>(*a),true)){
  auto selection=a->getEntityContext().tryGetComponent<::GoalSelectorComponent>();
  if(selection)for(auto& [id,entry]:*selection->mGoalMap){
   if(!entry.mGoal||*entry.mGoal->mName!="minecraft:behavior.ranged_attack")continue;
   auto& ranged=static_cast<::RangedAttackGoal&>(*entry.mGoal);
   auto radius=ranged.mAttackRadius;
   auto mode=ranged.mInRangeMovementMode;
   ranged.mInRangeMovementMode=::RangedAttackGoal::InRangeMovementMode::FollowTarget;
   ranged.mAttackRadius=1.8f;
   if(ranged.mReloadBurstTicks<4)ranged.mReloadBurstTicks=4;
   origin(owner);
   ranged.mInRangeMovementMode=mode;
   ranged.mAttackRadius=radius;
   return;
  }
 }
 if(epic::undead::body(a->getTypeName())!=epic::undead::Body::evoker||
    !undead.controls(static_cast<::Mob&>(*a),true))return origin(owner);
 auto& mob=static_cast<::Mob&>(*a);
 auto goals=mob.getEntityContext().tryGetComponent<::GoalSelectorComponent>();
 if(!goals)return origin(owner);
 for(auto& [id,entry]:*goals->mGoalMap){
  if(!entry.mGoal||*entry.mGoal->mName!="minecraft:behavior.summon_entity")continue;
  auto& goal=static_cast<::SummonActorGoal&>(*entry.mGoal);
  auto& choices=*goal.mSpells;
  if(choices.size()!=3||choices[0].stages->size()!=2||choices[1].stages->size()!=1||
     choices[2].stages->size()!=1)return origin(owner);
  auto& summon=choices[2].stages->front();
  auto& inner=choices[0].stages->front();
  if(*summon.entityIdentifier->mIdentifier!="vex"||*inner.entityIdentifier->mIdentifier!="evocation_fang"||
     inner.entityCount!=5||choices[1].stages->front().entityCount!=16)return origin(owner);
  auto& level=mob.getLevel();
  auto tick=std::uint64_t(level.getCurrentTick().tickID);
  auto& clock=it->second.spells;
  auto* target=level.fetchEntity(*mob.mTargetId,false);
  bool running=entry.mUsed;
  // Bedrock may acquire a target in the same update that starts a
  // summon. Leave acquisition alone and decide on the next update.
  if(!running&&(!target||!target->isAlive())){
   auto previous=goal.mCooldownStopTick;
   goal.mCooldownStopTick=tick+2;
   origin(owner);
   goal.mCooldownStopTick=previous;
   return;
  }
  int vexes=0,roll=0;
  auto pos=mob.getFeetPos();
  if(!running&&tick>=clock.summonAt){
   ::Vec3 radius(16,16,16);
   auto& region=mob.getDimension().getBlockSourceFromMainChunkSource();
   for(::Actor* other:region.fetchEntities(&mob,::AABB(pos-radius,pos+radius),true,false)){
    if(!other||!other->isAlive()||other->getTypeName()!="minecraft:vex")continue;
    auto d=other->getFeetPos()-pos;
    if(d.x*d.x+d.y*d.y+d.z*d.z<=256.f)++vexes;
   }
   roll=level.getRandom().nextInt(8)+1;
  }
  auto d=target?target->getFeetPos()-pos : ::Vec3(0,0,0);
  auto selected=clock.choose(tick,d.x*d.x+d.y*d.y+d.z*d.z,vexes,roll);
  auto delay=summon.baseDelay;
  summon.baseDelay=inner.baseDelay;
  auto cooldown=goal.mCooldownStopTick;
  std::array<float,3> minimum{},maximum{};
  for(unsigned i=0;i<3;++i){
   auto& s=choices[i];
   minimum[i]=s.minActivationRange;maximum[i]=s.maxActivationRange;
   if(!running){
    s.minActivationRange=int(selected)==int(i+1)?0.f:1024.f;
    s.maxActivationRange=1024.f;
   }
  }
  if(!running)goal.mCooldownStopTick=0;
  origin(owner);
  summon.baseDelay=delay;
  for(unsigned i=0;i<3;++i){
   choices[i].minActivationRange=minimum[i];choices[i].maxActivationRange=maximum[i];
  }
  if(!running&&!entry.mUsed)goal.mCooldownStopTick=cooldown;
  if(!running&&entry.mUsed&&goal.mCurrentSpellIndex>=0&&goal.mCurrentSpellIndex<3){
   clock.start(Spell(goal.mCurrentSpellIndex+1),tick);
   if(mobDiagnostics)logger().info("EPIC_SPELL tick={} selected={} index={} vex={} roll={} warmup={} cast={}",
    tick,int(selected),goal.mCurrentSpellIndex,vexes,roll,inner.baseDelay,goal.mCastTicksRemaining);
  }
  return;
 }
 origin(owner);
}
static void throwTrident(::Mob& mob,::Actor& enemy,double height){
 auto& level=mob.getLevel();
 auto source=mob.getEyePos();
 source.y-=.1f;
 auto d=enemy.getFeetPos()-source;
 auto range=std::hypot(d.x,d.z);
 auto spread=epic::rangedmob::tridentSpread(int(level.getDifficulty()));
 auto v=epic::rangedmob::shoot(d.x,d.y+height/3.+range*.2f,d.z,1.6,spread,level.getRandom());
 ::Vec3 velocity(v.x,v.y,v.z);
 auto& region=mob.getDimension().getBlockSourceFromMainChunkSource();
 ::ActorDefinitionIdentifier type("minecraft:thrown_trident");
 auto* shot=level.getSpawner().spawnProjectile(region,type,&mob,source,velocity);
 if(!shot||!shot->isType(::ActorType::Trident)){
  if(mobDiagnostics)logger().warn("EPIC_DROWNED trident spawn failed");
  return;
 }
 static_cast<::ThrownTrident*>(shot)->mIsPlayerOwned=false;
 *shot->mBuiltInComponents->mStateVectorComponent->mPosDelta=velocity;
 if(auto component=shot->getEntityContext().tryGetComponent<::ProjectileComponent>()){
  component->mGravity=.05f;component->mInertiaMod=.99f;component->mLiquidInertia=.99f;
 }
 mob.playSound(region,::SharedTypes::Legacy::LevelSoundEvent::TridentThrow,source,-1);
 if(mobDiagnostics)logger().info("EPIC_DROWNED id={} range={} spread={} x={} y={} z={}",
    mob.getRuntimeID().rawID,range,spread,v.x,v.y,v.z);
}
static void throwPotion(::Mob& mob,::Actor& enemy){
 using namespace epic::rangedmob;
 auto& level=mob.getLevel();
 auto& random=level.getRandom();
 auto feet=mob.getFeetPos();
 auto offset=enemy.getFeetPos()-feet;
 auto motion=*enemy.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 double x=offset.x+motion.x,z=offset.z+motion.z,range=std::hypot(x,z);
 double y=enemy.getEyePos().y-1.100000023841858-feet.y+.2*range;
 Target t{range,preciseHealth(enemy),raider(enemy.getTypeName()),enemy.getEffect(2u)!=nullptr,
          enemy.getEffect(19u)!=nullptr,enemy.getEffect(18u)!=nullptr};
 auto potion=choose(t,1.f);
 if(potion==Potion::harm&&range<=3.&&!t.weak)potion=choose(t,random.nextFloat());
 auto v=shoot(x,y,z,.75,8.,random);
 auto origin=mob.getEyePos();
 origin.y-=.1f;
 auto& region=mob.getDimension().getBlockSourceFromMainChunkSource();
 ::ActorDefinitionIdentifier definition("minecraft:splash_potion");
 ::Vec3 velocity(v.x,v.y,v.z);
 auto* projectile=level.getSpawner().spawnProjectile(region,definition,&mob,origin,velocity);
 if(!projectile){
  if(mobDiagnostics)logger().warn("EPIC_POTION spawn failed");
  return;
 }
 projectile->setAuxValue(int(potion));
 *projectile->mBuiltInComponents->mStateVectorComponent->mPosDelta=velocity;
 if(auto component=projectile->getEntityContext().tryGetComponent<::ProjectileComponent>()){
  component->mGravity=.05f;component->mInertiaMod=.99f;component->mLiquidInertia=.8f;
 }
 mob.playSound(region,::SharedTypes::Legacy::LevelSoundEvent::Throw,origin,-1);
 if(mobDiagnostics)logger().info("EPIC_POTION id={} aux={} range={} hp={} slow={} poison={} weak={} x={} y={} z={}",
   mob.getRuntimeID().rawID,int(potion),range,t.health,t.slow,t.poison,t.weak,v.x,v.y,v.z);
 if(t.raider)mob.setTarget(nullptr);
}
static void rewardDodge(ServerPlayer& player,::Actor& attacker);
static void tickUndead(ServerPlayer& player,epic::preview::Identity owner,unsigned gen){
 using epic::undead::Motion;
 auto data=renderAssets.load();
 if(!mobCombat||!undeadEnabled||!enabled||!battle||!hostSwordEnabled||!resourcePlayback||!data||!activeWorld()){
  releaseGaits(player);return;
 }
 if(undead.owner!=owner||undead.gen!=gen){releaseGaits(player);undead.owner=owner;undead.gen=gen;}
 auto& group=undead.nearby;
 auto& level=player.getLevel();
 ++undead.tick;
 auto serial=trackedMobs.refresh(undead);
 auto observer=actorBounds(player);
 epic::dodge::Indicator indicator;
 {
  std::lock_guard lock(previewMutex);
  if(owner==localIdentity&&owner==dodge.motion.id&&dodge.indicator.live(dodge.motion.hostAge))
   indicator=dodge.indicator;
 }
 static thread_local epic::rig::Sample scratch;
 for(auto it=group.begin();it!=group.end();){
  auto id=it->first;
  auto& action=it->second;
  auto* entity=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  if(!entity||!entity->isAlive()||!entity->hasCategory(::ActorCategory::Mob)||
     !undead.controls(static_cast<::Mob&>(*entity),true)){releaseGait(player,id,action);it=group.erase(it);continue;}
  ++it;
  auto& mob=static_cast<::Mob&>(*entity);
  if(action.pendingShield){
   auto [x,z]=*action.pendingShield;
   action.pendingShield.reset();
   if(player.isAlive()&&!player.isCreative()&&!player.isSpectator()){
    bool stunned=mob.getStatusFlag(::ActorFlags::Stunned);
    auto kick=epic::guard::ravagerImpulse(::Vec3(x,0,z),stunned);
    auto& velocity=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
    velocity+=kick;
    sendDefenderMotion(player,velocity);
    if(mobDiagnostics)logger().info("EPIC_RAVAGER_PUSH id={} stunned={} dx={} dz={} x={} y={} z={}",id,stunned,x,z,kick.x,kick.y,kick.z);
   }
  }
  // AnimatedAttackGoal and AnimatedCombatBehavior use the living target
  // selected by the mob. The local player only receives the animation.
  auto* enemy=level.fetchEntity(*mob.mTargetId,false);
  bool goal=enemy&&enemy!=entity&&enemy->hasRuntimeID()&&enemy->isAlive()&&
    int(enemy->getDimensionId())==owner.dimension&&
    (enemy->isPlayer()?(!enemy->isCreative()&&!enemy->isSpectator()):enemy->hasCategory(ActorCategory::Mob));
  auto targetId=goal?std::uint64_t(enemy->getRuntimeID().rawID):0;
  if(!goal)action.sight={};
  else if(action.sight.target!=targetId||(undead.tick+id)%2==0){
   bool retaliation=mob.mLastHurtByMobTime>0&&*mob.mLastHurtByMobId==*mob.mTargetId;
   auto budget=epic::undead::sightBudget(mob.getTypeName(),enemy->getTypeName(),retaliation);
   // Target retention uses eye-to-eye sight. Damage still checks the
   // three collision rays independently, even while a target is remembered.
   bool clear=!budget||mob.canSee(enemy->getEyePos(),::ShapeType::Collision);
   if(!action.sight.keep(targetId,budget,clear)){
    if(mobDiagnostics)logger().info("EPIC_MOB_FORGET id={} target={} unseen={} budget={}",id,targetId,action.sight.unseen,budget);
    mob.setTarget(nullptr);
    suspendPursuit(mob);
    goal=false;targetId=0;
   }
  }
  auto target=goal?actorBounds(*enemy):observer;
  auto feet=goal?enemy->getFeetPos():player.getFeetPos();
  bool targetChanged=targetId!=action.targetId;
  if(targetChanged){
   if(mobDiagnostics)logger().info("EPIC_MOB_TARGET id={} previous={} target={} type={}",id,action.targetId,
       targetId,goal?enemy->getTypeName():"none");
   action.targetId=targetId;
  }
  bool witchThrow=mob.getTypeName()=="minecraft:witch"&&!mob.getVehicle()&&
                  deferRangedAttack(mob,mobDiagnostics&&targetChanged);
  if(epic::stun::fighter(mob.getTypeName()))reactions.observe(mob,id);
  // Bedrock updates walking acceleration after this callback even with
  // an empty path. Release the temporary speed modifier on every exit
  // from the movement lock, including interrupts and equipment changes.
  struct Pursuit {
   ::Mob& actor;
   bool& locked;
   bool stop{};
   ~Pursuit(){if(locked!=stop){attackSpeedLock(actor,stop);locked=stop;}}
  } pursuit{mob,action.locked};
  // Never send a release on a transient miss. An unloaded client actor
  // loses its controllers, so replay its gait on the next appearance.
  bool visible=serial&&action.seen==serial;
  if(!visible)action.owned=false;
  auto* vehicle=mob.getVehicle();
  auto style=epic::undead::rider(mob.getTypeName(),mob.getCarriedItem().getTypeName(),mob.getOffhandSlot().getTypeName(),
                                 vehicle?std::string_view(vehicle->getTypeName()):std::string_view{});
  style.baby=mob.isBaby();
  action.equip(style);
  action.tick();
  // A clip holds its last frame until the next one, as Java's animator does.
  auto play=[&](std::string_view clip,float link,bool attack=false){
   action.owned=visible&&playReaction(player,mob,clip,link,0,true,attack);
   if(mobDiagnostics&&action.owned){
    auto delta=mob.getFeetPos()-feet;
    logger().info("EPIC_MOTION id={} clip={} link={} water={} mounted={} distance={}",
     id,clip,link,mob.isInWater(),mob.getVehicle()!=nullptr,std::hypot(delta.x,delta.y,delta.z));
   }
  };
  if(action.trail&&!action.active){action.trail=false;ribbons::stopMob(id);}
  // Rage conversion supersedes an existing stagger on the server tick
  // after the threshold-crossing hit. That hit itself still reacts.
  if(action.style.pattern==epic::undead::Pattern::ender){
   auto& state=reactions.victims[id];
   auto rage=state.endermanRage(action.rage,mob.mTickCount,preciseHealth(mob),float(mob.getMaxHealth()),
                               mob.getStatusFlag(::ActorFlags::Noai));
   if(rage!=action.rage){
    action.cancel();action.restart();action.rage=rage;action.teleportDelay=0;action.teleportReady=false;
    action.conversion=rage?20:0;
    if(rage)play("enderman/convert_rage",.16f);
    if(mobDiagnostics)logger().info("EPIC_ENDER_RAGE id={} active={} immunity={}",id,rage,state.immunity);
   }
  }
  if(reactions.held(id)){action.cancel();continue;}
  bool riding=vehicle!=nullptr;
  auto now=worldPose(mob);
  auto box=actorBounds(mob);
  if(!now||!target||!box){action.cancel();continue;}
  auto approachWidth=epic::undead::approachWidth(mob.getTypeName(),action.style.baby,2*box->half.x);
  auto approachRadii=approachWidth*.5+target->half.x;
  auto pos=mob.getFeetPos();
  auto kind=action.locomotion(now->feet,goal);
  if(riding)kind=Motion::mount;
  else if(mob.mBuiltInComponents->mStateVectorComponent->mPosDelta->y<-.55f)kind=Motion::fall;
  auto d=feet-pos;
  auto yaw=std::atan2(-d.x,d.z)*180./std::numbers::pi;
  using epic::undead::Body;
  using epic::undead::Pattern;
  auto species=epic::undead::body(mob.getTypeName());
  int slot=-1;
  switch(action.style.pattern){
  case Pattern::axeChain:slot=0;break;
  case Pattern::vex:slot=1;break;
  case Pattern::ender:slot=2;break;
  case Pattern::spider:slot=3;break;
  case Pattern::ravager:slot=4;break;
  case Pattern::golem:slot=5;break;
  case Pattern::hoglin:slot=6;break;
  default:break;
  }
  if(slot>=0&&!data->mobsReady)continue;
  auto const& rig=slot<0?data->rig:data->mobRigs[slot].rig;
  auto const& cat=slot<0?data->catalog:data->mobRigs[slot].catalog;
  auto socket=slot<0?data->toolIndex:data->mobRigs[slot].socket;
  if(species==Body::enderman){
   auto rage=action.rage;
   if(action.conversion){--action.conversion;continue;}
   if(action.teleportCooldown)--action.teleportCooldown;
   if(!goal||rage){action.teleportDelay=0;action.teleportReady=false;}
   if(!action.attacking()&&goal&&!rage&&!action.teleportCooldown){
    auto& random=level.getRandom();
    if(action.teleportDelay){
     if(!--action.teleportDelay){
      if(teleportKick(mob,feet,d))action.teleportReady=true;
      action.teleportCooldown=100;
     }
     continue;
    }
    // EndermanTeleportMove runs on Java's two-tick goal clock.
    if(!action.teleportReady&&(undead.tick+id)%2==0&&
       epic::undead::teleportTarget({d.x,d.y,d.z},mob.getEyePos().y-pos.y)){
     bool first=random.nextFloat()<.1f,second=random.nextFloat()<.1f;
     if(first||second){
      action.next=first&&(!second||random.nextFloat()<.5f)?4:5;
      action.teleportDelay=2*(21+unsigned(random.nextFloat()*5));
      action.gaitClip={};play("enderman/teleport",.05f);
      continue;
     }
    }
   }
  }
  std::string_view special;
  unsigned duration=0;
  if(species==Body::evoker&&mob.getStatusFlag(::ActorFlags::Casting)){special="illager/spellcast";duration=10;}
  if(species==Body::witch&&mob.getStatusFlag(::ActorFlags::Usingitem)){special="witch/drink";duration=29;}
  if(species==Body::piglin&&mob.getStatusFlag(::ActorFlags::Admiring)){special="piglin/admire";duration=117;}
  if(species==Body::ravager&&mob.getStatusFlag(::ActorFlags::Stunned)){
   // A native shield stun may arrive after the damage callback. Latch it
   // once and finish the action even when the engine clears its flag.
   if(action.special!="ravager/groggy")blockedAttacker(player,&mob);
   continue;
  }
  if(!special.empty()){
   if(action.special!=special||(species!=Body::evoker&&undead.tick>=action.gesture)||!action.owned){
    action.cancel();action.special=special;action.gesture=undead.tick+duration;
    play(special,.1f);
   }
   continue;
  }
  if(!action.special.empty()){action.special={};action.gaitClip={};}

  bool trident=mob.getTypeName()=="minecraft:drowned"&&action.style.weapon==gear::Family::TRIDENT&&!riding;
  if(trident)deferRangedAttack(mob,mobDiagnostics&&targetChanged);
  if(witchThrow||trident){
   auto& shot=action.throwing;
   bool eligible=goal&&epic::undead::inRange(std::hypot(d.x,d.y,d.z),trident?5.:0.,10.)&&
                 std::abs(d.y)<mob.getEyePos().y-pos.y;
   if(shot.ready(goal&&!action.busy()&&(undead.tick+id)%2==0,eligible,trident?60:50)){
    action.active=false;
    action.gaitClip={};
    play("biped/combat/mob_throw",.11f,true);
   }
   if(shot.active){
    pursuit.stop=true;
    suspendPursuit(mob);
    if(goal){mob.setYBodyRotation(float(yaw));mob.setYHeadRot(float(yaw));}
    if(shot.step()&&goal){
     if(trident)throwTrident(mob,*enemy,2.*target->half.y);
     else throwPotion(mob,*enemy);
    }
    continue;
   }
  }

  if(!action.attacking()){
   bool busy=action.busy();
   auto distance=std::hypot(d.x,d.y,d.z);
   auto& rng=level.getRandom();
   // AnimatedCombatBehavior runs on the brain clock. EntityPatch projects
   // only the target direction, keeping the vertical component of look.
   bool brain=species==Body::hoglin;
   double angle=0.;
   if(brain&&goal){
    auto look=mob.getViewVector(1.f);
    double span=std::hypot(d.x,d.z);
    if(span>0.)angle=std::acos(std::clamp((look.x*d.x+look.z*d.z)/span,-1.,1.))*180./std::numbers::pi;
   }
   if(goal&&!action.style.phases().empty()&&
      (brain?mob.canSee(enemy->getEyePos(),::ShapeType::Collision):(undead.tick+id)%2==0)&&
      action.think(distance,std::abs(d.y)<mob.getEyePos().y-pos.y,busy,[&]{return rng.nextFloat();},angle)){
    auto const& phase=action.style.phases()[action.next];
    auto index=cat.find(phase.clip);
    if(!index)continue;
    auto travel=epic::rig::attackTravel(rig,cat.entries()[*index].pose,float(phase.recovery));
    if(!travel)continue;
    now->yawDegrees=yaw;
    action.begin(*now,riding?0.:epic::targetedsword::dashScale(*now,*target,approachWidth,*travel,action.style.weaponReach()));
    auto link=phase.blend/action.speed();
    play(epic::undead::projected(phase.clip),float(link),true);
    if(slot<=0)action.trail=ribbons::startMob(player,mob,phase.clip,animationName(epic::undead::projected(phase.clip)),link,action.speed());
    if(mobDiagnostics)logger().info("EPIC_UNDEAD id={} attack={} range={} scale={}",id,phase.clip,std::hypot(d.x,d.z),action.scale);
   }else if(busy||action.awaitSelection(goal)){
    if(goal&&!riding&&action.style.pattern!=Pattern::vex&&mob.isOnGround()&&
       distance<=action.clearance(approachRadii)+1.e-5){
     pursuit.stop=true;
     suspendPursuit(mob);
     auto& v=*mob.mBuiltInComponents->mStateVectorComponent->mPosDelta;
     v.x=v.z=0;
    }
    ++action.age;action.prior=*now;
    continue;
   }else{
    action.active=false;
    auto gait=epic::undead::living(action.style,kind,species,action.rage,goal);
    if(visible&&action.needsGait(gait)){
     play(gait.clip,action.gaitLink(gait));
     action.gaitClip=gait.clip;
    }
    continue;
   }
  }
  auto index=cat.find(action.phase().clip);
  if(!index){action.cancel();continue;}
  auto const& clip=cat.entries()[*index].pose;
  if(!riding&&action.style.pattern!=Pattern::vex){pursuit.stop=true;suspendPursuit(mob);}
  if(action.opening()&&goal)now->yawDegrees=yaw;
  else now->yawDegrees=action.prior.yawDegrees;
  mob.setYBodyRotation(float(now->yawDegrees));
  mob.setYHeadRot(float(now->yawDegrees));
  auto prev=epic::rig::attackTravel(rig,clip,float(action.at(action.age)));
  auto next=epic::rig::attackTravel(rig,clip,float(action.at(action.age+1)));
  if(!riding&&prev&&next&&(mob.isOnGround()||action.style.pattern==Pattern::vex||clip.spiderJump)){
   auto angle=now->yawDegrees*std::numbers::pi/180.;
   auto delta=action.lunge((*next-*prev)*action.scale,std::hypot(d.x,d.z),
                            approachRadii,d.z*std::cos(angle)-d.x*std::sin(angle));
   auto& v=*mob.mBuiltInComponents->mStateVectorComponent->mPosDelta;
   if(clip.spiderJump){
    auto dy=epic::rig::airDelta(rig,clip,float(action.at(action.age)),float(action.at(action.age+1)));
    v.x=v.y=v.z=0;
    mob.move({float(-std::sin(angle)*delta),dy.value_or(0.f),float(std::cos(angle)*delta)});
    if(mobDiagnostics&&action.swing())
     logger().info("EPIC_SPIDER id={} lift={} range={}",id,mob.getFeetPos().y-action.start.y,std::hypot(d.x,d.z));
   }else if(action.style.pattern==Pattern::vex){
    v.x=float(-std::sin(angle)*delta);v.z=float(std::cos(angle)*delta);
    double height=target->center.y-box->center.y;
    v.y=float(std::clamp(height,-std::abs(delta),std::abs(delta)));
   }else{
    // ActionAnimation moves by the sampled displacement once. Passing
    // it as velocity lets pathfinding and momentum add extra steps.
    v.x=v.z=0;
    if(delta!=0.)mob.move({float(-std::sin(angle)*delta),0.f,float(std::cos(angle)*delta)});
    now->feet=worldPose(mob).value_or(*now).feet;
   }
  }
  if(action.swing()&&action.style.weapon!=epic::weapons::Family::FIST&&std::hypot(d.x,d.z)<4)localAudio.fetch_or(1u);
  epic::sweep::Samples boxes;
  if(!action.advance(rig,clip,socket,*now,scratch,boxes))continue;
  auto limit=epic::undead::strikeLimit(mob.getTypeName(),mob.getCarriedItem().getTypeName(),mob.getOffhandSlot().getTypeName());
  if(action.victims.hits>=limit)continue;
  auto bounds=epic::host::SwordCombat::bounds(boxes.view());
  if(!bounds)continue;
  auto lo=bounds->center-bounds->half,hi=bounds->center+bounds->half;
  ::AABB region(::Vec3(float(lo.x),float(lo.y),float(lo.z)),::Vec3(float(hi.x),float(hi.y),float(hi.z)));
  // HitEntityList.DISTANCE sorts each contact tick, not just at wind-up.
  // Snapshot runtime IDs only. Native damage can remove a later victim.
  std::vector<std::pair<float,std::uint64_t>> order;
  // Runtime ID zero represents the temporary, non-damaging contact.
  // Sort it with real victims so a closer target can exhaust the strike.
  if(indicator.available&&epic::targetedsword::overlaps(boxes,indicator.box)){
   auto from=mob.getFeetPos();
   auto delta=indicator.feet-epic::collision::Vec{from.x,from.y,from.z};
   order.emplace_back(float(epic::collision::dot(delta,delta)),0);
  }
  for(::Actor* other:mob.getDimension().getBlockSourceFromMainChunkSource().fetchEntities(&mob,region,true,false)){
   if(!other||other==entity||other==vehicle||!other->hasRuntimeID()||!other->isAlive()||
      (!other->isPlayer()&&!other->hasCategory(ActorCategory::Mob)))continue;
   auto key=std::uint64_t(other->getRuntimeID().rawID);
   if(action.victims.has(key)||epic::undead::protectedAlly(mob.getTypeName(),other->getTypeName(),key==targetId))continue;
   auto dist=other->getFeetPos()-mob.getFeetPos();
   order.emplace_back(dist.x*dist.x+dist.y*dist.y+dist.z*dist.z,key);
  }
  std::stable_sort(order.begin(),order.end(),[](auto a,auto b){return a.first<b.first;});
  for(auto const& entry:order){
   if(!action.active||action.victims.hits>=limit||!mob.isAlive())break;
   auto candidateId=entry.second;
   if(!candidateId){
    auto eye=mob.getEyePos();
    if(aim::contactVisible({eye.x,eye.y,eye.z},indicator.feet,indicator.box.half,[&](auto p){
     return mob.canSee(::Vec3(float(p.x),float(p.y),float(p.z)),::ShapeType::Collision);
    })){
     std::lock_guard lock(previewMutex);
     if(owner==localIdentity&&owner==dodge.motion.id&&dodge.indicator.consume(dodge.motion.hostAge)){
      indicator.available=false;
      rewardDodge(player,mob);
     }
    }
    continue;
   }
   auto* candidate=level.getRuntimeEntity(::ActorRuntimeID{candidateId},false);
   if(!candidate||!candidate->isAlive()||epic::targetedsword::sameVehicle<::Actor>(&mob,candidate)||
      (candidate->isPlayer()&&(candidate->isCreative()||candidate->isSpectator())))continue;
   auto contactBox=actorBounds(*candidate);
   if(!contactBox||!epic::targetedsword::overlaps(boxes,*contactBox))continue;
   auto contactFeet=candidate->getFeetPos();
   auto offset=contactFeet-mob.getFeetPos();
   auto kindName=candidate->getTypeName();
   auto eye=mob.getEyePos();
   if(!aim::contactVisible({eye.x,eye.y,eye.z},{contactFeet.x,contactFeet.y,contactFeet.z},contactBox->half,[&](auto p){
    return mob.canSee(::Vec3(float(p.x),float(p.y),float(p.z)),::ShapeType::Collision);
   })){
    if(mobDiagnostics)logger().info("EPIC_MOB_COVER id={} target={}",id,candidateId);
    continue;
   }
   if(!action.victims.record(candidateId))continue;
   auto hp=preciseHealth(*candidate);
   auto tick=action.age;
   struct End {~End(){undead.striking=0;undead.blow={};undead.blowImpact=0;undead.defenderImpulse.reset();undead.guarded=undead.finishing=false;}} end;
   auto struck=action.phase().clip;
   undead.finishing=epic::stun::finisher(struck);
   bool down=reactions.down(candidateId);
   if(down&&!undead.finishing){++action.victims.hits;continue;}
   undead.blow=(struck==epic::undead::greatsword[2].clip||struck=="iron_golem/attack1")?epic::stun::Kind::knockdown:
               struck=="enderman/knee"?epic::stun::Kind::longHit:epic::stun::Kind::shortHit;
   // Resolve once, before attack callbacks can change the held item.
   auto const& held=mob.getCarriedItem();
   auto const& hitItem=epic::sweep::socket(struck,action.at(action.age-1))=="Tool_L"?mob.getOffhandSlot():held;
   auto fx=epic::impact::mobHit(hitItem.isNull()?"":hitItem.getTypeName(),struck);
   auto kb=held.isEnchanted()?::EnchantUtils::getEnchantLevel(::Enchant::Type::Knockback,held):0;
   undead.blowImpact=struck=="enderman/rush_kick"?4.f:epic::stun::impact(held.getTypeName(),
     mob.getOffhandSlot().getTypeName()=="minecraft:shield",kb,epic::stun::baseImpact(mob.getTypeName()));
   undead.striking=id;undead.guarded=false;
   // NeoForge AttackAnimation scopes the damage timer to each accepted
   // phase. Guard and dodge checks still run in the ordinary attack path.
   auto victim=candidate->getRuntimeID();
   auto victimUnique=candidate->getOrCreateUniqueID();
   auto findVictim=[&]{return level.getRuntimeEntity(victim,false);};
   auto originalVictim=[&](::Actor* observed){
    return epic::targetedsword::originalActor(candidate,observed,victimUnique,[](auto& actor){return actor.getOrCreateUniqueID();});
   };
   auto origin=mob.getFeetPos();
   bool checkShield=candidate==&player&&controlsShield(player);
   bool groundedPlayer=candidate==&player&&player.isOnGround();
   auto defenderVelocity=*candidate->mBuiltInComponents->mStateVectorComponent->mPosDelta;
   bool youngBoar=species==Body::hoglin&&action.style.baby;
   bool heavy=species==Body::golem||(species==Body::hoglin&&!youngBoar);
   bool appliedStun=false;
   auto attackerVelocity=*mob.mBuiltInComponents->mStateVectorComponent->mPosDelta;
   ShieldContact shield(player,mob,checkShield);
   auto result=epic::targetedsword::attackContact(*candidate,
     [&]{return originalVictim(findVictim());},
     [&]{
      constexpr auto melee=::SharedTypes::Legacy::ActorDamageCause::EntityAttack;
      // MobPatch uses the same armour split as player attacks. Keep
      // player-only damage, stamina and weapon wear out of this scope.
      ArmorContact contact{candidate,mob.getOrCreateUniqueID(),std::nullopt,
        epic::armor::negation(mob.getCarriedItem().getTypeName(),
          mob.getOffhandSlot().getTypeName()=="minecraft:shield",struck)};
      contact.impact=undead.blowImpact;
      if(held.isEnchanted())contact.breach=::EnchantUtils::getEnchantLevel(::Enchant::Type::Breach,held);
      ArmorScope scope(contact);
      if(!youngBoar)return mob.attack(*candidate,melee);
      // HoglinBase.hurtAndThrowTarget skips both the random damage
      // roll and the throw for babies. Both species start at half a point.
      ::ActorDamageByActorSource source(mob,melee);
      ::HurtParameters hit{};hit.mIgnition=false;hit.mKnockback=false;hit.mExtraKnockbackPower=0.f;
      return candidate->hurt(source,.5f,hit);
     });
   auto* observed=findVictim();
   auto* live=originalVictim(observed);
   // A replacement actor's health is not evidence of damage to this victim.
   auto after=live?preciseHealth(*live):observed?hp:0.f;
   if(epic::impact::damagingContact(bool(result),shield.accepted,undead.guarded)){
    impacts::submit({fx.particle,*contactBox,now->yawDegrees,owner.actor,owner.dimension,gen,nowMillis(),fx.bluntSound,fx.criticals});
   }
   // Apply after Bedrock finishes its attack so native melee lift cannot
   // overwrite the cleared movement from LivingEntityPatch.applyStun.
   if(live==&player&&after>0&&after<hp&&undead.defenderImpulse){
    auto& velocity=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
    auto force=epic::undead::defenderMotion(struck,action.style.weapon,groundedPlayer,*undead.defenderImpulse);
    velocity=stunMotion(player,contactFeet-origin,force);
    appliedStun=true;
    if(!heavy)sendDefenderMotion(player,velocity);
    if(mobDiagnostics)logger().info("EPIC_PLAYER_PUSH from={} force={} x={} y={} z={}",
      id,force,velocity.x,velocity.y,velocity.z);
   }
   if(checkShield&&live==&player&&shield.accepted&&after==hp&&mob.isAlive()){
    auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
    if(species==Body::hoglin){
     v=defenderVelocity;
     *mob.mBuiltInComponents->mStateVectorComponent->mPosDelta=attackerVelocity;
    }else if(species==Body::ravager){
     v=defenderVelocity;
     if(!mob.getStatusFlag(::ActorFlags::Roaring))
      action.pendingShield=std::array<float,2>{origin.x-contactFeet.x,origin.z-contactFeet.z};
    }else{
     v=epic::guard::shieldRecoil(defenderVelocity,origin-contactFeet,knockbackResistance(player),player.isOnGround());
     *mob.mBuiltInComponents->mStateVectorComponent->mPosDelta=species==Body::vex?::Vec3(0,0,0):attackerVelocity;
    }
    if(species!=Body::hoglin||youngBoar)sendDefenderMotion(player,v);
    blockedAttacker(player,&mob);
   }
   // Re-resolve after native recoil/guard callbacks before using the victim.
   live=originalVictim(findVictim());
   if(checkShield&&mobDiagnostics&&live==&player){
    auto v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
    logger().info("EPIC_SHIELD_CONTACT mob={} raised={} accepted={} yaw={} dx={} dz={} hp={} after={} vx={} vy={} vz={} stunned={}",
      id,guardRaised(player),shield.accepted,player.getRotation().y,origin.x-contactFeet.x,origin.z-contactFeet.z,hp,after,v.x,v.y,v.z,mob.getStatusFlag(::ActorFlags::Stunned));
   }
   if(countsAsStrike(result,shield.accepted||undead.guarded))++action.victims.hits;
   if(!down&&result&&live&&after>0&&after<hp&&!live->isPlayer()&&group.contains(candidateId)){
    appliedStun=reactToHit(player,*live,{undead.blow,undead.blowImpact},origin);
    live=originalVictim(findVictim());
   }
   if(heavy&&live&&live->isAlive()&&after>0&&((after<hp&&!shield.accepted)||
       (species==Body::hoglin&&shield.accepted&&after==hp))){
    auto& velocity=*live->mBuiltInComponents->mStateVectorComponent->mPosDelta;
    // Replace any native throw instead of adding the same launch twice.
    if(!appliedStun)velocity=defenderVelocity;
    auto resistance=knockbackResistance(*live);
    bool golem=species==Body::golem;
    int angle=0;
    float power=0,lift=0;
    if(!golem&&resistance<1.f){
     auto& random=level.getRandom();
     angle=int(random.nextInt(21))-10;
     power=random.nextFloat();
     lift=random.nextFloat();
    }
    auto impulse=epic::stun::heavyImpulse(golem,resistance,offset.x,offset.z,angle,power,lift);
    velocity+=::Vec3(impulse.x,impulse.y,impulse.z);
    if(live==&player)sendDefenderMotion(player,velocity);
    if(mobDiagnostics)logger().info("EPIC_THROW id={} target={} shield={} resistance={} dx={} dy={} dz={} y={}",
      id,candidateId,shield.accepted,resistance,impulse.x,impulse.y,impulse.z,velocity.y);
   }
   if(mobDiagnostics)logger().info("EPIC_UNDEAD contact={} tick={} before={} after={} range={} radii={} target={} strikes={}/{} type={}",
     id,tick,hp,after,std::hypot(offset.x,offset.z),box->half.x+contactBox->half.x,candidateId,action.victims.hits,limit,kindName);
  }
 }
}
static bool reactToHit(Player& player,::Actor& victim,epic::stun::Strike strike,std::optional<::Vec3> firePosition={}){
 using namespace epic::stun;
 auto name=std::string_view(victim.getTypeName());
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 if(!epic::stun::fighter(name)||victim.isPlayer()||!victim.hasRuntimeID()||
    victim.getVehicle()||!victim.isAlive()||!victim.hasCategory(ActorCategory::Mob))return false;
 auto id=std::uint64_t(victim.getRuntimeID().rawID);
 double weight=bodyWeight(name,static_cast<::Mob&>(victim).isBaby());
 auto& state=reactions.observe(victim,id,&weight);
 auto before=state.reduction;
 auto resistance=knockbackResistance(victim);
 auto [result,clip,ticks]=state.receive(name,strike,resistance);
 logger().info("EPIC_STUN target={} impact={} kind={} duration={} ticks={} armor={} reduction={} species={} base={} prior={} clip={}",
               id,strike.impact,unsigned(result.kind),result.time,ticks,state.armor,state.reduction,name,baseArmor(name),before,clip.path);
 auto delta=victim.getFeetPos()-firePosition.value_or(player.getFeetPos());
 auto dist=std::hypot(delta.x,delta.z);
 auto force=impulse(result.push,weight,resistance);
 auto& v=*victim.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 v=stunMotion(victim,delta,force);
 if(mobDiagnostics)logger().info("EPIC_MOB_PUSH target={} weight={} resistance={} force={} x={} z={}",id,weight,resistance,force,v.x,v.z);
 if(!ticks)return true;
 if(dist>.01f){
  float yaw=float(std::atan2(delta.x,-delta.z)*180./std::numbers::pi);
  victim.setYHeadRot(yaw);
  static_cast<::Mob&>(victim).setYBodyRotation(yaw);
 }
 if(result.kind==Kind::neutralize)localAudio.fetch_or(1u<<14);
 // A mob in Java's motions waits in the last frame for its next one.
 bool hold=undead.controls(static_cast<::Mob&>(victim),true);
 if(hold){auto& motion=undead.nearby[id];motion.cancel();motion.owned=true;}
 playReaction(player,victim,clip.path,clip.link,state.remaining,hold);
 return true;
}
// VexPatch and RavagerPatch each have a distinct onAttackBlocked.
static void blockedAttacker(Player& player,::Actor* attacker){
 if(!attacker||!attacker->isAlive()||!attacker->hasRuntimeID())return;
 auto clip=epic::stun::onBlock(attacker->getTypeName(),attacker->getStatusFlag(::ActorFlags::Stunned));
 if(clip.path.empty())return;
 if(clip.path=="vex/neutralized")
  attacker->teleport(player.getEyePos()+player.getViewVector(1.f),attacker->getDimensionId());
 else *attacker->mBuiltInComponents->mStateVectorComponent->mPosDelta=::Vec3(0,0,0);
 auto id=std::uint64_t(attacker->getRuntimeID().rawID);
 auto& state=reactions.victims[id];
 state.remaining=clip.ticks;state.heavy=true;state.moveBlocked=state.knocked=false;
 auto mob=undead.nearby.find(id);
 bool hold=mob!=undead.nearby.end();
 if(hold){mob->second.cancel();mob->second.owned=true;mob->second.special=clip.path;}
 playReaction(player,*attacker,clip.path,clip.link,clip.ticks,hold);
 if(mobDiagnostics)logger().info("EPIC_BLOCK_REACTION id={} clip={} ticks={}",id,clip.path,clip.ticks);
}
// The bolt is visual only. The host applies one scoped damage source
// per chosen actor, never an area strike or a fire-producing server bolt.
struct BoltVisual {
 ::ActorUniqueID uid;
 unsigned remaining{};
};
static thread_local std::array<BoltVisual,3> flashes{};
static thread_local unsigned flashEpoch{};
static void retireBolts(ServerPlayer& player,unsigned epoch){
 if(flashEpoch!=epoch){flashes={};flashEpoch=epoch;}
 for(auto& bolt:flashes)if(bolt.remaining&&!--bolt.remaining){
  auto packet=::MinecraftPackets::createPacket(::MinecraftPacketIds::RemoveActor);
  if(!packet)continue;
  *static_cast<::RemoveActorPacket&>(*packet).mEntityId=bolt.uid;
  player.sendNetworkPacket(*packet);
 }
}
static void flash(ServerPlayer& player,::Vec3 at,unsigned index){
 auto packet=::MinecraftPackets::createPacket(::MinecraftPacketIds::AddActor);
 if(!packet||index>=flashes.size())return;
 auto& bolt=static_cast<::AddActorPacket&>(*packet);
 auto uid=player.getLevel().getNewUniqueID();
 *bolt.mEntityId=uid;
 *bolt.mRuntimeId=player.getLevel().getNextRuntimeID();
 *bolt.mActorType="minecraft:lightning_bolt";
 *bolt.mPos=::Vec3(std::floor(at.x)+.5f,std::floor(at.y),std::floor(at.z)+.5f);
 *bolt.mVelocity=::Vec3(0,0,0);
 *bolt.mRot=::Vec2(0,0);
 bolt.mYHeadRotation=0.f;bolt.mYBodyRotation=0.f;
 player.sendNetworkPacket(*packet);
 flashes[index]={uid,12};
}
// Never store actor pointers across host ticks. The native trident owns
// the stack, pickup permission, durability and its ordinary Loyalty return.
struct LoyaltyFlight {
 epic::preview::Identity owner{};
 unsigned generation{},search{};
 epic::innate::Recall motion{};
 epic::collision::Vec position{};
 bool used{};
};
struct LoyaltyEvent {bool outbound{},calling{},caught{},inFlight{};};
static thread_local LoyaltyFlight flight;
static thread_local std::uint64_t touchedTrident;
// Owner pickup can precede the last host position sample. The Java
// playerTouch injection also fires the catch on this callback.
LL_TYPE_INSTANCE_HOOK(TridentPickup,ll::memory::HookPriority::Normal,ThrownTrident,&ThrownTrident::$playerTouch,void,::Player& player){
 if(flight.motion.returning&&flight.generation==generation.load()&&!player.isClientSide()&&
    player.hasRuntimeID()&&hasRuntimeID()&&flight.owner.actor==static_cast<std::uint64_t>(player.getRuntimeID().rawID)&&
    flight.motion.projectile==static_cast<std::uint64_t>(getRuntimeID().rawID)&&
    getOwnerId()==player.getOrCreateUniqueID())touchedTrident=flight.motion.projectile;
 origin(player);
}
static void recallContact(ServerPlayer& player,ThrownTrident& trident){
 auto& level=player.getLevel();
 auto area=trident.getAABB();
 auto extent=::Vec3(1.f,1.f,1.f);
 ::AABB bounds(area.min-extent,area.max+extent);
 auto actors=player.getDimension().getBlockSourceFromMainChunkSource().fetchEntities(&trident,bounds,true,false);
 std::vector<std::uint64_t> targets;
 for(auto a:actors)if(a&&a!=&player&&a->hasRuntimeID()&&!a->isPlayer()&&a->hasCategory(::ActorCategory::Mob))
  targets.push_back(static_cast<std::uint64_t>(a->getRuntimeID().rawID));
 auto impaling=::EnchantUtils::getEnchantLevel(::Enchant::Type::Impaling,*trident.mTrident);
 for(auto id:targets){
  auto* a=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  if(!a||!a->isAlive()||a->getDimensionId()!=player.getDimensionId()||a->getOwnerId()==player.getOrCreateUniqueID()||
     !player.canAttack(*a)||!bounds.intersects(a->getAABB()))continue;
  auto hp=preciseHealth(*a);
  auto hitBounds=actorBounds(*a);
  float damage=1.4f*epic::armor::tridentDamage(a->getTypeName(),impaling);
  ::ActorDamageByActorSource source(player,::SharedTypes::Legacy::ActorDamageCause::EntityAttack);
  {
   struct Restore{
    ::Mob const* actor=dashAttacker;
    ::Actor const* target=dashTarget;
    int bypass=negationPercent;
    bool applied=armorApplied;
    float measured=measuredDamage;
    ~Restore(){dashAttacker=actor;dashTarget=target;negationPercent=bypass;armorApplied=applied;measuredDamage=measured;}
   } scope;
   dashAttacker=&player;dashTarget=a;negationPercent=30;armorApplied=false;
   ::HurtParameters hit{};
   hit.mIgnition=false;hit.mKnockback=false;hit.mExtraKnockbackPower=0.f;
   InnateContact contact(a);
   a->hurt(source,damage,hit);
  }
  auto* live=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  auto after=live?preciseHealth(*live):0.f;
  if(after<hp){
   if(live&&live->isAlive())reactToHit(player,*live,{epic::stun::Kind::hold,epic::stun::impact("minecraft:trident",false)});
   if(hitBounds&&battle&&resourcePlayback)
    impacts::submit({epic::impact::Kind::blade,*hitBounds,0.,std::uint64_t(player.getRuntimeID().rawID),
      static_cast<int>(player.getDimensionId()),generation.load(),nowMillis(),false,0,true});
   else playSwordSound(player,"epicfight.sword.blade");
   logger().info("EPIC_RECALL hit={} before={} after={}",id,hp,after);
  }
 }
}
static LoyaltyEvent updateLoyalty(ServerPlayer& player,epic::preview::Identity id,unsigned gen,bool canCast){
 auto& f=flight;
 LoyaltyEvent result;
 if(f.owner!=id||f.generation!=gen)f={id,gen};
 auto requested=recallPressed.exchange(0);
 if(!battle||!player.isAlive()||player.isSpectator()||player.getVehicle()){f={};return result;}
 auto& level=player.getLevel();
 auto power=tridentPower(player.getCarriedItem());
 bool equipped=power==epic::innate::TridentSkill::allegiance;
 bool aiming=equipped&&player.getItemUseDuration()>0;
 if(f.used&&!aiming)f.search=4;
 f.used=aiming;
 auto owned=[&](::Actor* a)->ThrownTrident*{
  if(!a||!a->hasRuntimeID()||!a->isType(::ActorType::Trident)||a->isClientSide()||
     a->getDimensionId()!=player.getDimensionId()||a->getOwnerId()!=player.getOrCreateUniqueID())return nullptr;
  auto* t=static_cast<ThrownTrident*>(a);
  return tridentPower(*t->mTrident)==epic::innate::TridentSkill::allegiance?t:nullptr;
 };
 auto& motion=f.motion;
 auto find=[&](){return owned(level.getRuntimeEntity(::ActorRuntimeID{motion.projectile},false));};
 auto* trident=motion.projectile?find():nullptr;
 if(motion.returning&&motion.projectile&&motion.projectile==touchedTrident){
  touchedTrident=0;
  result.caught=true;
  logger().info("EPIC_RECALL caught on touch id={} ticks={}",motion.projectile,motion.age);
  f={};
  return result;
 }
 if(!trident)motion={};
 if(!trident&&f.search){
  --f.search;
  auto eye=player.getEyePos(),span=::Vec3(12.f,12.f,12.f);
  ::AABB bounds(eye-span,eye+span);
  auto actors=player.getDimension().getBlockSourceFromMainChunkSource().fetchEntities(&player,bounds,true,false);
  for(auto a:actors)if(auto* t=owned(a);t&&!t->mDealtDamage){
   trident=t;motion.projectile=static_cast<std::uint64_t>(t->getRuntimeID().rawID);
   f.search=0;
   logger().info("EPIC_RECALL outbound={}",motion.projectile);
   break;
  }
 }
 if(!trident||(!motion.returning&&trident->mDealtDamage)){motion={};return result;}
 result.inFlight=true;
 result.outbound=!motion.returning&&(equipped||player.getCarriedItem().isNull());
 if(result.outbound&&requested&&nowMillis()-requested<=150&&canCast&&motion.start(trident->getRotation().x)){
  auto at=trident->getPosition();
  touchedTrident=0;f.position={at.x,at.y,at.z};
  trident->mDealtDamage=true;
  playSwordSound(player,"item.trident.return");
  result.calling=true;result.outbound=false;
  logger().info("EPIC_RECALL call={}",motion.projectile);
 }
 if(!motion.returning)return result;
 auto eye=player.getEyePos();
 auto delta=epic::collision::Vec{eye.x,eye.y,eye.z}-f.position;
 auto distance=std::sqrt(epic::collision::dot(delta,delta));
 if(!std::isfinite(distance)||distance>256.||motion.age>200){f={};return {};}
 auto step=motion.advance(distance);
 auto next=distance>1e-6?f.position+delta*(step/distance):f.position;
 *trident->mBuiltInComponents->mStateVectorComponent->mPosDelta=::Vec3(0.f,0.f,0.f);
 trident->_setPos(::Vec3(float(next.x),float(next.y),float(next.z)));
 trident->setRotationWrapped(::Vec2(motion.pitch,0.f));
 f.position=next;
 if(motion.age%3==0)playSwordSound(player,"epicfight.sword.rod");
 recallContact(player,*trident);
 if(distance-step<.65){
  if(auto* live=find())live->playerTouch(player);
  if(!find()){
   result.caught=true;result.inFlight=false;
   logger().info("EPIC_RECALL catch={} ticks={}",motion.projectile,motion.age);
   f={};
  }
 }
 return result;
}
// Retain the original actor identity across native damage and reaction callbacks.
struct AreaVictim {
 std::uint64_t id;
 ::Actor* actor;
 ::ActorUniqueID unique;
};
static void rememberAreaVictim(std::vector<AreaVictim>& targets,::Actor* actor){
 if(!actor||!actor->hasRuntimeID()||actor->isPlayer()||!actor->hasCategory(::ActorCategory::Mob))return;
 auto id=static_cast<std::uint64_t>(actor->getRuntimeID().rawID);
 if(std::any_of(targets.begin(),targets.end(),[&](auto const& target){return target.id==id;}))return;
 targets.push_back({id,actor,actor->getOrCreateUniqueID()});
}
static bool sameAreaVictim(AreaVictim const& target,::Actor* actor){
 return actor&&actor==target.actor&&actor->hasRuntimeID()&&
  static_cast<std::uint64_t>(actor->getRuntimeID().rawID)==target.id&&actor->getOrCreateUniqueID()==target.unique;
}
static void groundImpact(ServerPlayer& player,epic::collision::Vec tip,double radius,bool simple,bool visualOnly=false){
 if(!epic::collision::finite(tip)||!(radius>=.5&&radius<=8.))return;
 auto& level=player.getLevel();
 auto& region=player.getDimension().getBlockSourceFromMainChunkSource();
 auto clip=[&](::Vec3 from,::Vec3 to){
  return region.clip(from,to,false,::ShapeType::Collision,16,false,false,&player,
    [](::BlockSource const&,::Block const&,bool){return true;},false);
 };
 auto feet=player.getFeetPos();
 ::Vec3 end(float(tip.x),float(tip.y),float(tip.z));
 auto edge=clip(feet+::Vec3(0,.1f,0),end);
 auto point=edge.mType==HitResultType::Tile?edge.mPos:end;
 auto floor=clip(point+::Vec3(0,1.f,0),point-::Vec3(0,1.5f,0));
 // A steep view or an early contact can put the sampled tip below
 // the surface. Probe from above the feet before discarding the impact.
 if(floor.mType!=HitResultType::Tile){
  ::Vec3 above(point.x,feet.y+1.f,point.z);
  floor=clip(above,above-::Vec3(0,3.f,0));
  if(!simple&&floor.mType!=HitResultType::Tile&&player.isOnGround())
   floor=clip(feet+::Vec3(0,.2f,0),feet-::Vec3(0,1.f,0));
  if(floor.mType!=HitResultType::Tile)return;
 }
 auto center=floor.mPos;
 center.x=std::floor(center.x);center.z=std::floor(center.z);
 // LevelUtil chooses the landing sound by fracture radius.
 {
  std::lock_guard lock(slamAudioMutex);
  slamPosition=center;slamRadius=float(radius);
  localAudio.fetch_or(1u<<(radius<1.5?30:31));
 }
 // FRACTURE_GROUND_SIMPLE is client-only. Its 1.1 radius skips the air burst.
 if(simple)return;
 static const HashedString effect("epicfight:air_burst"),size("variable.ef_burst");
 auto& vars=*player.mMolangVariables;
 vars.setMolangVariable(size,::MolangScriptArg(float(radius*2)));
 level.addParticleEffect(effect,center+::Vec3(0,.05f,0),vars);
 if(visualOnly)return;
 auto extent=::Vec3(float(radius),2.f,float(radius));
 ::AABB bounds(center-extent,center+extent);
 std::vector<AreaVictim> targets;
 for(auto a:region.fetchEntities(&player,bounds,true,false))rememberAreaVictim(targets,a);
 ::ActorDamageByActorSource source(player,::SharedTypes::Legacy::ActorDamageCause::EntityAttack);
 unsigned count=0;
 for(auto const& target:targets){
  auto id=target.id;
  auto* mob=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  if(!sameAreaVictim(target,mob)||mob==&player||!mob->isAlive()||mob->isPlayer()||
     !mob->hasCategory(::ActorCategory::Mob)||!player.canAttack(*mob)||
     mob->getDimensionId()!=player.getDimensionId()||mob->getOwnerId()==player.getOrCreateUniqueID())continue;
  auto d=mob->getFeetPos()-center;
  auto amount=epic::meteor::shock(radius,std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z));
  if(amount<=0||!player.canSee(mob->getHeadPos(),::ShapeType::Collision))continue;
  auto hp=preciseHealth(*mob);
  ::HurtParameters hit{};hit.mIgnition=false;hit.mKnockback=false;hit.mExtraKnockbackPower=0.f;
  mob->hurt(source,amount,hit);
  auto* live=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  if(live&&!sameAreaVictim(target,live))continue;
  if(!live||preciseHealth(*live)<hp){
   ++count;
   if(live&&live->isAlive())reactToHit(player,*live,{epic::stun::Kind::knockdown,.5f});
  }
 }
 logger().info("EPIC_METEOR ground={} {} {} radius={} hits={}",center.x,center.y,center.z,radius,count);
}
static void summonThunder(ServerPlayer& player,std::uint64_t selected){
 if(!channeling(player.getCarriedItem()))return;
 auto& level=player.getLevel();
 auto& dimension=player.getDimension();
 auto area=actorBounds(player);if(!area)return;
 auto extent=area->half+epic::collision::Vec{10,4,10};
 auto vec=[](auto p){return ::Vec3(float(p.x),float(p.y),float(p.z));};
 ::AABB bounds(vec(area->center-extent),vec(area->center+extent));
 auto actors=dimension.getBlockSourceFromMainChunkSource().fetchEntities(&player,bounds,true,false);
 std::vector<AreaVictim> targets;
 for(auto a:actors)rememberAreaVictim(targets,a);
 auto origin=player.getFeetPos();
 auto check=[&](AreaVictim const& target)->::Actor*{
  auto* a=level.getRuntimeEntity(::ActorRuntimeID{target.id},false);
  if(!sameAreaVictim(target,a)||!a->isAlive()||a->isPlayer()||!a->hasCategory(::ActorCategory::Mob)||a->getDimensionId()!=player.getDimensionId()||
     a->getOwnerId()==player.getOrCreateUniqueID()||!player.canAttack(*a)||
     !player.canSee(a->getHeadPos(),::ShapeType::Collision))return nullptr;
  return a;
 };
 epic::innate::ThunderTargets list;
 for(auto const& target:targets)if(auto* a=check(target)){
  auto d=a->getFeetPos()-origin;
  list.add(target.id,d.x*d.x+d.y*d.y+d.z*d.z,target.id==selected,*a->mTargetId==player.getOrCreateUniqueID(),
           a->hasCategory(::ActorCategory::Monster));
 }
 using Cause=::SharedTypes::Legacy::ActorDamageCause;
 ::ActorDamageByActorSource source(player,Cause::Lightning);
 unsigned count=0;
 for(unsigned i=0;i<list.size;++i){
  auto id=list.entries[i].id;
  auto target=std::find_if(targets.begin(),targets.end(),[&](auto const& entry){return entry.id==id;});
  if(target==targets.end())continue;
  auto* a=check(*target);if(!a)continue;
  auto at=a->getFeetPos();
  auto hp=preciseHealth(*a);
  {
   struct Scope {
    ::Mob const* attacker=dashAttacker;
    ::Actor const* victim=dashTarget;
    int bypass=negationPercent;
    bool applied=armorApplied,bolt=lightningDamage;
    float damage=measuredDamage;
    ~Scope(){dashAttacker=attacker;dashTarget=victim;negationPercent=bypass;
             armorApplied=applied;lightningDamage=bolt;measuredDamage=damage;}
   } scope;
   dashAttacker=&player;dashTarget=a;negationPercent=100;armorApplied=false;lightningDamage=true;
   ::HurtParameters hit{};
   hit.mIgnition=false;hit.mKnockback=false;hit.mExtraKnockbackPower=0.f;
   InnateContact contact(a);
   a->hurt(source,8.f,hit);
  }
  auto* live=level.getRuntimeEntity(::ActorRuntimeID{id},false);
  auto after=sameAreaVictim(*target,live)?preciseHealth(*live):live?hp:0.f;
  if(sameAreaVictim(*target,live)&&live->isAlive()){
   if(after<hp){
    reactToHit(player,*live,{epic::stun::Kind::knockdown,epic::stun::impact("minecraft:trident",false)});
    live=level.getRuntimeEntity(::ActorRuntimeID{id},false);
   }
   if(sameAreaVictim(*target,live)&&live->isAlive())live->onLightningHit();
  }
  flash(player,at,count++);
  logger().info("EPIC_THUNDER target={} rank={} before={} after={}",id,list.entries[i].rank,hp,after);
 }
 if(count){
  playSwordSound(player,"item.trident.thunder");
  auto& weather=dimension.mWeather;
  auto& random=level.getRandom();
  ::GameRuleId cycle{};
  cycle.mValue=int(::GameRules::GameRulesIndex::DoWeatherCycle);
  if(weather&&level.getGameRules().getBool(cycle,false)&&weather->mLightningLevel<1.f&&random.nextFloat()<.08f){
   auto time=12000+random.nextInt(168001);
   level.updateWeather(1.f,time,1.f,time);
  }
 }
}
#include "joint_link.inl"

static bool worldItemPose(::Actor& actor,::MatrixStack& stack,bool block,bool mainHand,std::string_view item){
 if(!actor.hasRuntimeID()||!actor.mAnimationComponent.get())return false;
 auto const& sets=*actor.mAnimationComponent.get()->mBoneOrientations;
 int rig=-1;
 {
  std::lock_guard guard(jointplay::lock);
  if(jointplay::owner!=actor.getRuntimeID().rawID||jointplay::world!=generation.load())return false;
  rig=jointplay::players[0].hierarchy;
 }
 auto read=[](auto const& src){
  epic::pose::Matrix out;
  for(int i=0;i<3;++i)for(int j=0;j<4;++j)out.m[i*4+j]=src[j][i];
  return out;
 };
 std::optional<epic::pose::Matrix> live,stock;
 for(auto const& [index,bones]:sets){
  bool current=static_cast<int>(index)==rig;
  if(!current&&bones.size()>=40)continue;
  for(auto const& bone:bones){
   auto const& name=bone.mName->getString();
   if(mainHand?(name!="rightItem"&&name!="rightitem"):(name!="leftItem"&&name!="leftitem"))continue;
   (current?live:stock)=read(*bone.mMatrix->_m);
   break;
  }
 }
 static thread_local unsigned sampled{};
 auto bit=1u<<(mainHand?0:1);
 if(!(sampled&bit)){
  sampled|=bit;
  logger().info("EPIC_HELD rig={} sets={} live={} stock={} main={}",rig,sets.size(),bool(live),bool(stock),mainHand);
 }
 if(!live||!stock)return false;
 auto const& frames=*stack.stack;
 auto& out=*stack.getTop()._m;
 auto base=read(*frames[frames.size()-3]._m);
 using Grip=epic::held::MapGrip;
 auto grip=Grip::none;
 if(item=="minecraft:filled_map")
  grip=mainHand&&static_cast<Player&>(actor).getOffhandSlot().isNull()?Grip::both:Grip::single;
 bool raw=false;
 bool generated=item.starts_with("minecraft:")&&item!="minecraft:fishing_rod"&&
                item!="minecraft:carrot_on_a_stick"&&item!="minecraft:warped_fungus_on_a_stick";
 auto result=epic::held::rebase(base,read(out),*stock,*live,block,grip,generated,mainHand,&raw);
 if(!result)return false;
 for(int i=0;i<3;++i)for(int j=0;j<4;++j)out[j][i]=float(result->m[i*4+j]);
 return raw;
}
static void playTrack(ServerPlayer& player,std::string_view path,bool action=false,double rate=1.,bool view=false,bool quick=false){
 if(!resourcePlayback||(!poses&&path!="release"&&path!="arms_off"&&path!="grip.reset"))return;
 auto packet=::MinecraftPackets::createPacket(::MinecraftPacketIds::TriggerAnimation);
 if(!packet||packet->getId()!=::MinecraftPacketIds::TriggerAnimation)return;
 auto& payload=static_cast<::AnimateEntityPacket&>(*packet);
 payload.mRuntimeIds->assign(1,player.getRuntimeID());
 auto name=animationName(path);
 if(view)name.insert(sizeof("animation.epicfight.")-1,"view.");
 if(quick)name+=".draw";
 *payload.mAnimation=name;
 *payload.mNextState="default";
 auto const& phases=epic::arsenal::phases;
 auto phase=std::find_if(phases.begin(),phases.end(),[&](auto const& p){return p.clip==path;});
 bool strike=action&&phase!=phases.end();
 if(strike&&!view&&path=="biped/combat/dagger_auto1"&&traceArm.exchange(false)){
  traceActor=player.getRuntimeID().rawID;
  traceStart=nowMillis();
 }
 if(path=="biped/skill/demolition_leap_charge")*payload.mStopExpression="0.0";
 else if(strike||(!view&&jointplay::ready&&epic::movement::hostEndpoint(path)))
  *payload.mStopExpression="v.epicfight_speed = "+std::to_string(rate)+"; return 0.0;";
 else if(action)*payload.mStopExpression="v.epicfight_speed = "+std::to_string(rate)+"; return query.any_animation_finished;";
 else if(path=="release"||path=="grip.reset"||path=="arms_off"||(path=="biped/living/jump"||path.ends_with(".jump"))||
         path.find("_shot_")!=path.npos||path.find("_throw_")!=path.npos||path.ends_with("_reload"))
  *payload.mStopExpression="query.any_animation_finished";
 else *payload.mStopExpression="0.0";
 *payload.mController=path.starts_with("grip.")?"controller.animation.epicfight.grip":(path=="arms"||path=="gauntlet"||path=="arms_off"||path=="unarmed_body"||path=="unarmed_guard")?"controller.animation.epicfight.arms":"controller.animation.epicfight.sword";
 if(view)*payload.mController="controller.animation.epicfight.view";
 payload.mStopExpressionVersion=::MolangVersion::Latest;
 auto blend=strike?epic::movement::attackTransition(phase->blend,rate):epic::movement::transitionSeconds(path);
 if(path.starts_with("parcool.epic."))blend=.05f;
 if(path.starts_with("biped/emote/"))
  for(auto const& e:epic::emote::clips)if(path==e.path)blend=e.link;
 if(path=="biped/skill/everlasting_allegiance_call")blend=.1f;
 if(path=="biped/skill/everlasting_allegiance_catch")blend=.05f;
 bool timed=view||*payload.mController=="controller.animation.epicfight.sword";
 if(timed){
  auto& link=view?viewLink:bodyLink;
  link.seconds=blend;
  link.until=nowMillis()+std::lround(blend*1000.f);
  link.actor=player.getRuntimeID().rawID;
 }
 bool jointed=timed&&!view&&jointplay::ready;
 if(jointed)replayHands::marker.start(player.getRuntimeID().rawID,path,strike);
 if(jointed){
  bool dodge=path.starts_with("biped/skill/knockdown_wakeup_")||path.starts_with("biped/skill/roll_")||path.starts_with("biped/skill/step_");
  jointplay::start(player.getRuntimeID().rawID,name,blend,strike?phase->blend:dodge?epic::dodge::link:0.);
 }
 payload.mBlendOutTime=jointed?0.f:timed?epic::movement::curveDuration:blend;
 player.sendNetworkPacket(*packet);
 if(!view&&timed){
  if(strike)ribbons::start(player,path,name,phase->blend,blend,rate,quick);
  else ribbons::stop(player.getRuntimeID().rawID);
 }
 logger().info("EPIC_PLAYBACK {} linkMs={}",*payload.mAnimation,std::lround(blend*1000.f));

}
static std::string_view gripFor(gear::Family f){
 using F=gear::Family;
 switch(f){
 case F::GREATSWORD:return "grip.greatsword";
 case F::DAGGER:return "grip.dagger";
 case F::SPEAR:return "grip.spear";
 case F::LONGSWORD:return "grip.longsword";
 case F::TACHI:return "grip.tachi";
 case F::UCHIGATANA:return "grip.uchigatana";
 case F::SWORD:return "grip.bokken";
 case F::FIST:return "grip.glove";
 default:return {};
 }
}
// Java SKIP_ENTITY leaves the projectile in flight. Invalidate only
// contacts with the protected player, never another actor or a tile.
LL_TYPE_INSTANCE_HOOK(DodgeImpact,ll::memory::HookPriority::Normal,ProjectileComponent,&ProjectileComponent::onHit,void,
 ::Actor& projectile,::HitResult const& hit){
 if(enabled&&battle&&hostSwordEnabled&&!projectile.isClientSide()&&activeWorld()&&witherfight::skullImpact(projectile,hit))return;
 if(enabled&&battle&&hostSwordEnabled&&hit.mType==HitResultType::Entity&&activeWorld()){
  auto* actor=hit.getEntity();
  if(actor&&actor->isPlayer()&&actor->hasRuntimeID()&&rollAllowed(static_cast<Player&>(*actor))){
   auto id=epic::preview::Identity{std::uint64_t(actor->getRuntimeID().rawID),int(actor->getDimensionId())};
   bool client=actor->isClientSide(),skip=false;
   unsigned age{};
   {
    std::lock_guard lock(previewMutex);
    auto const& motion=dodge.motion;
    age=client?motion.age:motion.hostAge;
    skip=id==localIdentity&&id==motion.id&&epic::dodge::evades(age,motion.recovery);
   }
   if(skip){
    auto clear=[actor](HitResult& result){
     if(result.mType!=HitResultType::Entity||result.getEntity()!=actor)return false;
     result.mType=HitResultType::NoHit;
     result.mPos=result.mStartPos+result.mRayDir;
     return true;
    };
    auto current=clear(*mHitResult),cached=clear(*mCachedHitResult);
    if(current||cached){
     mHitActor=false;
     mHitState->mDelayedHandlingNeeded=false;
    }
    auto pos=projectile.getPosition(),v=projectile.getPosDelta();
    // Bedrock already integrates drag, but does not advance position on
    // the impact path. Stop short of any subsequent native collision.
    auto length=std::hypot(v.x,v.y,v.z);
    if(current&&std::isfinite(length)&&length>0.f&&length<=64.f){
     auto& region=projectile.getDimension().getBlockSourceFromMainChunkSource();
     auto wall=region.clip(pos,pos+v,false,::ShapeType::Collision,128,false,false,&projectile,
      [](::BlockSource const&,::Block const&,bool){return true;},false);
     double fraction=1.;
     if(wall.mType==HitResultType::Tile){
      auto d=wall.mPos-pos;
      fraction=std::min(1.,double(std::hypot(d.x,d.y,d.z)/length));
     }
     auto mid=pos+v*.5f;
     Vec3 extent{std::abs(v.x)*.5f+1,std::abs(v.y)*.5f+1,std::abs(v.z)*.5f+1};
     for(auto other:region.fetchEntities(&projectile,AABB(mid-extent,mid+extent),true,false)){
      if(!other||other==actor||!other->isAlive())continue;
      if(auto bounds=actorBounds(*other)){
       bounds->half=bounds->half+epic::collision::Vec{.3,.3,.3};
       fraction=std::min(fraction,epic::dodge::entry({pos.x,pos.y,pos.z},{v.x,v.y,v.z},*bounds));
      }
     }
     if(fraction<1.)fraction=std::max(0.,fraction-.001/length);
     projectile._setPos(pos+v*float(fraction));
     logger().info("EPIC_PROJECTILE skip={} tick={} travel={} fraction={}",
      projectile.hasRuntimeID()?projectile.getRuntimeID().rawID:0,age,length,fraction);
    }
    return;
   }
  }
 }
 if(enabled&&battle&&hostSwordEnabled&&activeWorld()&&!projectile.isClientSide()&&
    hit.mType==HitResultType::Entity&&projectile.hasRuntimeID()){
  auto* victim=hit.getEntity();
  auto& level=projectile.getLevel();
  auto* owner=level.getPlayer(projectile.getOwnerId());
  if(victim&&!victim->isPlayer()&&victim->hasCategory(ActorCategory::Mob)&&victim->hasRuntimeID()&&
     owner&&owner->hasRuntimeID()&&victim->isAlive()){
   FlightOrigin flight{};
   auto shot=std::uint64_t(projectile.getRuntimeID().rawID);
   auto epoch=generation.load();
   {
    std::lock_guard lock(shotMutex);
    for(auto const& f:flights)if(f.projectile==shot&&f.gen==epoch&&
         f.owner==std::uint64_t(owner->getRuntimeID().rawID)){flight=f;break;}
   }
   if(auto action=epic::stun::rangedHit(flight.weapon)){
    auto victimId=victim->getRuntimeID();
    float hp=preciseHealth(*victim);
    ArmorContact contact{victim,projectile.getOwnerId(),projectile.getOrCreateUniqueID(),action->negation};
    contact.impact=action->strike.impact;
    if(flight.weapon==gear::Family::TRIDENT&&projectile.isType(::ActorType::Trident)){
     auto& thrown=static_cast<ThrownTrident&>(projectile);
     contact.impaling=::EnchantUtils::getEnchantLevel(::Enchant::Type::Impaling,*thrown.mTrident);
    }
    {
     ArmorScope scope(contact);
     origin(projectile,hit);
    }
    auto* live=level.getRuntimeEntity(victimId,false);
    auto* shooter=level.getPlayer(contact.attacker);
    if(shooter&&epoch==generation&&battle&&(!live||!live->isAlive()||preciseHealth(*live)<hp)){
     std::lock_guard lock(previewMutex);
     if(flight.owner==localIdentity.actor)guardState.dealtDamage();
    }
    if(live&&shooter&&epoch==generation&&battle&&live->isAlive()&&preciseHealth(*live)<hp){
     bool reacted=reactToHit(*shooter,*live,action->strike,flight.feet);
     logger().info("EPIC_RANGED_HIT shot={} impact={} armor={} reaction={}",shot,action->strike.impact,contact.applied,reacted);
    }
    return;
   }
  }
 }
 origin(projectile,hit);
}
// The crossbow applies its own shoot() after spawnProjectile returns.
// Rotate the completed launch once, before collision and gravity, retaining
// the game's power, enchantments and random spread.
struct LaunchFrame {
 std::uint64_t id{};
 unsigned gen{};
 std::int64_t time{};
 aim::Aim view{},eyes{};
};
static thread_local std::array<LaunchFrame,16> pendingShots;
static thread_local unsigned nextShot{};
LL_TYPE_INSTANCE_HOOK(LaunchVelocity,ll::memory::HookPriority::Normal,ProjectileComponent,
 &ProjectileComponent::handleMovementAndGravity,void,::Actor& projectile,bool skip){
 if(enabled&&!skip&&nextShot&&!projectile.isClientSide()&&projectile.hasRuntimeID()){
  auto id=std::uint64_t(projectile.getRuntimeID().rawID);
  for(auto& shot:pendingShots)if(shot.id==id){
   shot.id=0;
   if(shot.gen!=generation.load()||nowMillis()-shot.time>200)break;
   auto& velocity=*projectile.mBuiltInComponents->mStateVectorComponent->mPosDelta;
   auto v=aim::launch({velocity.x,velocity.y,velocity.z},shot.view,shot.eyes);
   if(finite(v))velocity=::Vec3(float(v.x),float(v.y),float(v.z));
   break;
  }
 }
 origin(projectile,skip);
}
LL_TYPE_INSTANCE_HOOK(ProjectileShot,ll::memory::HookPriority::Normal,Spawner,&Spawner::$spawnProjectile,Actor*,
 ::BlockSource& region,::ActorDefinitionIdentifier const& definition,::Actor* actor,::Vec3 const& position,::Vec3 const& direction){
 auto* result=origin(region,definition,actor,position,direction);
 if(!enabled||!result||!actor||!actor->isPlayer()||actor->isClientSide()||!actor->hasRuntimeID())return result;
 if(result->hasRuntimeID()){
  auto& shooter=static_cast<::Player&>(*actor);
  LockedShot shot;
  {std::lock_guard lock(shotMutex);shot=lockedShot;}
  if(shot.target==selectedTarget&&shot.gen==generation.load()&&
     shot.owner.actor==actor->getRuntimeID().rawID&&shot.owner.dimension==int(actor->getDimensionId())&&
     shot.slot==shooter.getSelectedItemSlot()&&nowMillis()-shot.time<100){
   auto eligible=[](ItemStack const& item){
    auto family=gear::classify(item.getTypeName());
    return family==gear::Family::CROSSBOW||family==gear::Family::BOW||family==gear::Family::TRIDENT||addonShooter(item);
   };
   // The last bottle or egg can have left the inventory by this callback.
   auto thrown=[&]{
    using T=::ActorType;
    return result->isType(T::ThrownPotion)||result->isType(T::LingeringPotion)||
           result->isType(T::ExperiencePotion)||result->isType(T::ThrownEgg)||
           result->isType(T::Snowball)||result->isType(T::Enderpearl)||
           result->isType(T::WindChargeProjectile);
   };
   if((shot.instant&&thrown())||eligible(shooter.getCarriedItem())||eligible(shooter.getOffhandSlot())){
    auto rot=actor->getRotation();
    pendingShots[nextShot++%pendingShots.size()]={std::uint64_t(result->getRuntimeID().rawID),
      shot.gen,nowMillis(),{rot.x,rot.y},shot.eyes};
   }
  }
 }
 if(!battle)return result;
 auto& player=static_cast<::Player&>(*actor);
 using F=gear::Family;
 auto weapon=gear::classify(player.getCarriedItem().getTypeName());
 if(result->isType(::ActorType::Trident))weapon=F::TRIDENT;
 else{
  bool rocket=weapon==F::CROSSBOW&&result->isType(::ActorType::FireworksRocket);
  bool arrow=(weapon==F::BOW||weapon==F::CROSSBOW)&&result->isType(::ActorType::Arrow);
  if(!rocket&&!arrow)return result;
 }
 // Collapse multishot projectiles emitted during a single update.
 std::lock_guard lock(shotMutex);
 auto owner=static_cast<std::uint64_t>(actor->getRuntimeID().rawID);
 if(result->hasRuntimeID()&&!result->isType(::ActorType::FireworksRocket))
  flights[nextFlight++%flights.size()]={std::uint64_t(result->getRuntimeID().rawID),owner,generation.load(),weapon,player.getFeetPos()};
 if(poses)shotEvent={owner,generation.load(),player.getSelectedItemSlot(),nowMillis(),weapon};
 return result;
}
static std::string livingTrack(ServerPlayer& player,gear::Family family,gear::Style style,bool moving){
 using F=gear::Family;
 auto track=[&](std::string_view event,unsigned variant=0){
  auto m=gear::motion(family,style,event);
  return m&&m->count?std::string(m->variants[std::min<unsigned>(variant,unsigned(m->count-1))]):std::string{};
 };
 auto living=[&](std::string_view event,std::string_view base){return gear::living(family,style,event,base);};
 auto const& held=player.getCarriedItem();
 auto projectile=F::unknown;
 int selected=player.getSelectedItemSlot();
 {
  std::lock_guard lock(shotMutex);
  if(family==F::CROSSBOW)
   hostBolt={std::uint64_t(player.getRuntimeID().rawID),generation.load(),selected,nowMillis(),chargedBolt(held)};
  else hostBolt={};
  if(shotEvent.actor==player.getRuntimeID().rawID){
   if(shotEvent.gen==generation.load()&&shotEvent.slot==selected&&nowMillis()-shotEvent.time<=100)
    projectile=shotEvent.weapon;
   shotEvent={};
  }
 }
 auto pitch=player.getRotation().x;
 auto event=rangedPose.advance(family,selected,player.getItemUseDuration()>0,
    family==F::CROSSBOW&&chargedBolt(held),projectile,jointplay::hasAim?0u:pitch<-30?1u:pitch>30?2u:0u);
 if(event=="SHOT"){
  if(auto* m=gear::motion(rangedPose.firing,gear::Style::COMMON,event);m&&rangedPose.variant<m->count)
   return std::string(m->variants[rangedPose.variant]);
 }
 if(controlsShield(player)?guardRaised(player):player.isBlocking()){
  if(family==F::SHIELD)return "biped/living/shield_mainhand";
  if(player.getOffhandSlot().getTypeName()=="minecraft:shield")return "biped/living/shield_offhand";
  return track("BLOCK");
 }
 if(everyday&&player.getItemUseDuration()>0&&held.mItem&&!climbing(player)){
  using A=SharedTypes::Legacy::UseAnimation;
  auto action=held.mItem->mUseAnim;
  if(action==A::Drink)return "biped/living/drink_mainhand";
  if(action==A::Eat||held.mItem->isFood())return "biped/living/eat_mainhand";
  if(action==A::Spyglass)return "biped/living/spyglass_mainhand";
 }
 if(everyday&&event.empty()&&!player.getItemUseDuration()){
  if(nowMillis()<digUntil&&!epic::arsenal::combatOnly(held.getTypeName())&&!climbing(player))
   return "biped/living/dig_mainhand";
  auto const& off=player.getOffhandSlot();
  bool mainMap=held.getTypeName()=="minecraft:filled_map";
  if(mainMap||off.getTypeName()=="minecraft:filled_map"){
   auto hand=mainMap?(off.isNull()?"twohand":"mainhand"):"offhand";
   auto* ride=player.getVehicle();
   auto layer=[&](char const* state){return std::string("layer.map_")+hand+"."+state;};
   if(ride)return layer(gear::jumpingMount(ride->getTypeName())?"mount":"sit");
   if(player.isSwimming())return layer("swim");
   if(!player.isGliding()&&!player.isFlying()&&!climbing(player)){
    if(player.isOnGround()){
     if(player.isSneaking())return layer(moving?"sneak":"kneel");
     return layer(!moving?"idle":player.isSprinting()?"run":"walk");
    }
    if(player.isInWater())return layer("float");
   }
  }
 }
 // AbstractClientPlayerPatch resolves the item layer independently
 // from mount, swim, flight and ground motion.
 if(jointplay::hasAim&&!event.empty())return track(event,rangedPose.variant);
 if(auto* ride=player.getVehicle())
  return gear::jumpingMount(ride->getTypeName())?living("MOUNT","mount"):living("SIT","sit");
 if(player.isGliding()||player.getStatusFlag(::ActorFlags::Damagenearbymobs)||
    player.getEntityContext().tryGetComponent<::RiptideTridentSpinAttackComponent>())
  return living("FLY","fly");
 if(player.isSwimming())return living("SWIM","swim");
 if(climbing(player))return "biped/living/climb";
 if(player.isFlying()){
  auto delta=player.getPosDelta();
  auto yaw=player.getRotation().y*std::numbers::pi/180.;
  if(!moving)return living("CREATIVE_IDLE","creative_idle");
  return living("CREATIVE_FLY",delta.z*std::cos(yaw)-delta.x*std::sin(yaw)<0?"creative_fly_backward":"creative_fly_forward");
 }
 if(player.isInWater()&&!player.isOnGround())return living("FLOAT","float");
 if(!event.empty())return track(event,rangedPose.variant);
 if(!player.isOnGround())return player.getPosDelta().y>.01f?living("JUMP","jump"):living("FALL","fall");
 if(player.isSneaking())return moving?living("SNEAK","sneak"):living("KNEEL","kneel");
 if(!moving)return living("IDLE","idle");
 return style!=gear::Style::OCHS&&player.isSprinting()?living("RUN","run"):living("WALK","walk");
}
// Resolve protection on the landing itself, before Bedrock decides
// whether to queue a hit for the player.
LL_TYPE_INSTANCE_HOOK(MoverFall,ll::memory::HookPriority::Normal,Player,&Player::$causeFallDamageToActor,float,
 float distance,float multiplier,::ActorDamageSource source){
 using Id=epic::skills::Id;
 Id protection=Id::none;
 if(enabled&&hostSwordEnabled&&activeWorld()&&distance>0&&multiplier>0&&hasRuntimeID()){
  std::lock_guard lock(previewMutex);
  if(localIdentity==epic::preview::Identity{std::uint64_t(getRuntimeID().rawID),int(getDimensionId())})
   protection=mover.state.protection;
 }
 if(protection==Id::phantom_ascent){
  auto boost=getEffect(8u);
  auto loss=std::ceil((distance-3.f-(boost?1+boost->mAmplifier:0))*multiplier);
  if(loss<2.5f)multiplier=0.f;
 }
 auto result=origin(distance,multiplier,source);
 if(protection!=Id::none)
  logger().info("EPIC_MOVER side={} fall={} scale={} result={}",isClientSide()?"client":"host",distance,multiplier,result);
 return result;
}
static epic::skills::Exposure exposure(::SharedTypes::Legacy::ActorDamageCause cause){
 using Cause=::SharedTypes::Legacy::ActorDamageCause;
 using enum epic::skills::Exposure;
 switch(cause){
  case Cause::EntityAttack:return melee;
  case Cause::Projectile:return projectile;
  case Cause::Fire:case Cause::FireTick:case Cause::Lava:case Cause::Magma:
  case Cause::Campfire:case Cause::SoulCampfire:return fire;
  case Cause::Magic:return magic;
  case Cause::BlockExplosion:case Cause::EntityExplosion:case Cause::Fireworks:return explosion;
  default:return none;
 }
}
// Only the currently held weapon receives passive charge. This runs
// under previewMutex and never grants an activation or spends a stack.
static bool creditHeld(Player& player,double amount){
 using enum gear::Family;
 auto const& held=player.getCarriedItem();
 auto const& item=held.getTypeName();
 auto off=gear::classify(player.getOffhandSlot().getTypeName());
 auto credit=[&](auto& meter){
  if constexpr(requires{meter.stacks;}){if(meter.stacks>=meter.maximum)return false;}
  if(meter.charge>=meter.capacity)return false;
  meter.credit(amount);return true;
 };
 switch(gear::classify(item)){
  case FIST:return item=="epicfight:glove"&&credit(gloveCharge);
  case SWORD:return epic::arsenal::dualSword(item,off)?credit(danceCharge):epic::arsenal::singleSword(item,off)&&credit(edgeCharge);
  case SPEAR:return off==SHIELD?credit(heartCharge):credit(spireCharge);
  case DAGGER:return off==DAGGER?credit(bladeCharge):credit(eviscerate);
  case GREATSWORD:return credit(whirl);
  case AXE:return credit(axeCharge);
  case TACHI:return credit(tempoCharge);
  case UCHIGATANA:return credit(katana);
  case LONGSWORD:
   if(off==SHIELD)return credit(sharpCharge);
   if(stance.active()||stance.charge>=stance.capacity)return false;
   stance.contact(amount,1.,false);return true;
  case TRIDENT:
   if(riptide(held))return credit(tidalCharge);
   if(channeling(held))return credit(lightningCharge);
   if(tridentPower(held)==epic::innate::TridentSkill::spire)return credit(spireCharge);
   return tridentPower(held)==epic::innate::TridentSkill::allegiance&&credit(loyaltyCharge);
  default:return false;
 }
}
static float attackAttribute(Player& player){
 ::CalculateAttackDamageSettings calc{};
 auto bonus=epic::armor::itemBonus(player.getCarriedItem().getTypeName());
 calc.mApplyAttributes=true;
 calc.mApplyMobEffects=true;
 calc.mApplyCarriedItemBonus=!bonus;
 calc.mApplyCarriedItemEnchantBonus=false;
 calc.mBonusDamage=bonus.value_or(0.f);
 return player.calculateAttackDamage(player,calc)*traitsOf(player).attribute();
}
static epic::innate::HarvestOrb::Point midpoint(Actor& actor){
 auto const& box=actor.getAABB();
 auto pos=actor.getFeetPos();
 return {pos.x,pos.y+(box.max.y-box.min.y)*.5,pos.z};
}
static void tickHarvest(Player& player){
 if(harvest.empty())return;
 if(!player.isAlive()){harvest.clear();return;}
 auto dest=midpoint(player);
 std::erase_if(harvest,[&](auto& orb){
  if(!orb.tick(dest)){
   auto p=orb.position;
   player.getLevel().spawnParticleEffect("minecraft:basic_smoke_particle",
     ::Vec3(float(p.x),float(p.y),float(p.z)),&player.getDimension());
   return false;
  }
  std::lock_guard lock(previewMutex);
  auto credited=creditHeld(player,orb.value);
  logger().info("EPIC_SKILL death_harvest ticks={} value={} credited={}",orb.age,orb.value,credited);
  return true;
 });
}
static void recordDefense(::Actor* attacker,epic::skills::Revelation::Defense action){
 if(!canCounter||!attacker||!attacker->hasRuntimeID())return;
 revelation.select(combatTarget.load());
 if(revelation.defend(std::uint64_t(attacker->getRuntimeID().rawID),attacker->getTypeName(),action))
  logger().info("EPIC_REVELATION defense={} target={} stacks={} active={}",int(action),revelation.focus,revelation.stacks,revelation.active);
}
// Called on the host with previewMutex held after the indicator was consumed.
static void rewardDodge(ServerPlayer& player,::Actor& attacker){
 auto traits=traitsOf(player);
 if(traits.has(epic::skills::Id::technician)){
  auto amount=epic::dodge::refund(learnedDodge.load(),loadout(player).weight);
  if(amount>0.){
   guardState.stamina=std::min(guardState.maximum,guardState.stamina+amount);
   localAudio.fetch_or(1u<<13);
   logger().info("EPIC_SKILL technician stamina={} refund={} age={}",guardState.stamina,amount,dodge.motion.hostAge);
  }
 }
 if(traits.has(epic::skills::Id::catharsis)){
  auto gain=attackAttribute(player);
  if(gain>0&&creditHeld(player,gain)){
   localAudio.fetch_or(1u<<24);
   logger().info("EPIC_SKILL catharsis gain={}",gain);
  }
 }
 recordDefense(&attacker,epic::skills::Revelation::Defense::dodge);
}
static float wornStunArmor(Player const& player){
 float total=0;
 for(int i=0;i<4;++i)
  total+=epic::stun::armorValue(player.getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i)).getTypeName());
 return total;
}
// Roll only bypasses validated melee and projectile hits. Guard checks
// frontal melee separately. Environmental damage remains with Bedrock.
// HurtableEntityPatch.knockBackEntity is called on the defending player.
// The attacker's onAttackBlocked callback is a separate reaction.
static void guardRecoil(Player& player,::Actor& offender,::Vec3 delta,bool parried){
 bool living=offender.hasCategory(::ActorCategory::Mob)||offender.isPlayer();
 int level=0;
 if(living){
  auto const& weapon=offender.getCarriedItem();
  if(weapon.isEnchanted())level=::EnchantUtils::getEnchantLevel(::Enchant::Type::Knockback,weapon);
 }
 auto strength=epic::guard::push(living,level,parried,knockbackResistance(player));
 if(!(strength>0))return;
 auto& rng=player.getLevel().getRandom();
 while(delta.x*delta.x+delta.z*delta.z<.0001f){
  delta.x=(rng.nextFloat()-rng.nextFloat())*.01f;
  delta.z=(rng.nextFloat()-rng.nextFloat())*.01f;
 }
 auto& v=*player.mBuiltInComponents->mStateVectorComponent->mPosDelta;
 v=epic::guard::recoil(v,delta,strength,player.isOnGround());
 sendDefenderMotion(player,v);
 if(mobDiagnostics)logger().info("EPIC_GUARD_PUSH strength={} knockback={} parry={} x={} z={}",strength,level,parried,v.x,v.z);
}
// Called under previewMutex by host skill casts and the incoming damage stage.
static bool paySkillCost(Player& player,epic::skills::Cost cost){
 if(!cost.allowed)return false;
 if(cost.health>0){
  auto value=preciseHealth(player)-float(cost.health);
  if(!(value>0.f)||!player.getAttributes()->setCurrentValue(::SharedAttributes::HEALTH(),value))return false;
  logger().info("EPIC_SKILL forbidden_strength cost={} health={}",cost.health,preciseHealth(player));
  localAudio.fetch_or(1u<<19);
 }
 guardState.stamina=std::max(0.,guardState.stamina-cost.stamina);
 guardState.sinceSpend=0;
 return true;
}
// TAKE_DAMAGE_PRE runs after guard and dodge rejection but before health
// loss. The native armor stage excludes hits rejected by the hurt cooldown.
static void enduranceBeforeDamage(Player& player,::ActorDamageSource const& source){
 if(!enabled||!hostSwordEnabled||!battle||!activeWorld()||player.isClientSide()||
    !player.isAlive()||player.isSpectator()||!source.isEntitySource()||
    !traitsOf(player).has(epic::skills::Id::endurance)||
    !player.getLevel().fetchEntity(source.getEntityUniqueID(),false))return;
 epic::preview::Identity id{traitOwner,int(player.getDimensionId())};
 std::lock_guard lock(previewMutex);
 if(id!=localIdentity)return;
 auto* slot=hostSlot(id,false);
 if(!slot||!slot->state.winding(id,player.getCarriedItem().getTypeName()))return;
 auto paid=enduranceShield.trigger(true,guardState.stamina,[&](float amount){
  auto traits=player.isCreative()?epic::skills::Bonuses{}:hostTraits;
  return paySkillCost(player,epic::skills::price(amount,guardState.stamina,preciseHealth(player),traits));
 });
 if(paid){
  localAudio.fetch_or(1u<<27);
  logger().info("EPIC_SKILL endurance shield={} stamina={}",enduranceShield.shield,guardState.stamina);
 }else if(mobDiagnostics)logger().info("EPIC_SKILL endurance unpaid stamina={} cooldown={}",guardState.stamina,enduranceShield.remaining);
}
#include "dragon_runtime.inl"
#include "wither_runtime.inl"
LL_TYPE_INSTANCE_HOOK(GuardDamage,ll::memory::HookPriority::Normal,Player,&Player::$_hurt,::ActorHurtResult,
 ::ActorDamageSource const& source,float damage,::HurtParameters const& params){
 using Cause=::SharedTypes::Legacy::ActorDamageCause;
 if(source.mCause==Cause::EntityAttack&&(dragonfight::bodyHit(*this,source)||witherfight::bodyHit(*this,source)))return noHostHit();
 if(source.mCause==Cause::Fall&&enabled&&hostSwordEnabled&&activeWorld()&&damage>0&&hasRuntimeID()){
  std::lock_guard lock(previewMutex);
  if(localIdentity==epic::preview::Identity{std::uint64_t(getRuntimeID().rawID),int(getDimensionId())}){
   auto loss=mover.state.protectedDamage(damage);
   if(meteorLanding.protectedFall){
    loss=meteorLanding.absorb(loss,guardState.stamina,!isClientSide());
    logger().info("EPIC_METEOR fall side={} raw={} final={} stamina={}",isClientSide()?"client":"host",damage,loss,guardState.stamina);
   }
   if(loss!=damage)logger().info("EPIC_MOVER side={} damage={} final={}",isClientSide()?"client":"host",damage,loss);
   damage=loss;
  }
 }
 if(enabled&&hostSwordEnabled&&battle&&activeWorld()&&!isClientSide()&&damage>0&&hasRuntimeID()&&
    source.isEntitySource()){
  auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
  std::lock_guard lock(previewMutex);
  bool tracked=armorContact&&armorContact->matches(this,source);
  if(id==localIdentity&&playerStun.down()&&epic::stun::blocksProne<Cause>(source.mCause,true,tracked&&undead.finishing)){
   if(tracked)undead.guarded=true;
   if(mobDiagnostics)logger().info("EPIC_KNOCKDOWN_BLOCK player={} remaining={}",id.actor,playerStun.remaining);
   return noHostHit();
  }
  if(id==localIdentity&&id==dodge.motion.id&&epic::dodge::evades(dodge.motion.hostAge,dodge.motion.recovery)&&
     epic::dodge::accepts<Cause>(source.mCause,true)&&rollAllowed(*this)){
   if(getLevel().fetchEntity(source.getEntityUniqueID(),false)){
    logger().info("EPIC_ROLL_MISS tick={} damage={} cause={}",dodge.motion.hostAge,damage,int(Cause(source.mCause)));
    return noHostHit();
   }
  }
 }
 if(enabled&&hostSwordEnabled&&battle&&activeWorld()&&(guardHeld||suppressSprint)&&!isClientSide()&&damage>0&&
    hasRuntimeID()&&source.isEntitySource()){
  using Kind=epic::guard::Source;
  Kind kind;
  switch(source.mCause){
   case Cause::EntityAttack:kind=Kind::melee;break;
   case Cause::Projectile:kind=Kind::projectile;break;
   case Cause::EntityExplosion:case Cause::Fireworks:kind=Kind::explosion;break;
   case Cause::Magic:case Cause::Fire:kind=Kind::magic;break;
   default:kind=Kind::melee;break;
  }
  auto attacker=getLevel().fetchEntity(source.getEntityUniqueID(),false);
  if(kind!=Kind::melee){
   if(auto* direct=getLevel().fetchEntity(source.getDamagingEntityUniqueID(),false);direct&&direct!=this)attacker=direct;
  }
  auto pose=epic::guard::pose(gear::classify(getCarriedItem().getTypeName()),gear::classify(getOffhandSlot().getTypeName()));
  if((kind!=Kind::melee||source.mCause==Cause::EntityAttack)&&attacker&&attacker!=this&&!pose.empty()&&eligibleWeapon(*this)){
   auto d=attacker->getPosition()-getPosition(),look=getViewVector(1.f);
   auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
   std::lock_guard lock(previewMutex);
   if(kind==Kind::melee&&id==localIdentity&&stance.active()&&d.x*look.x+d.y*look.y+d.z*look.z>0&&
      gear::classify(getCarriedItem().getTypeName())==gear::Family::LONGSWORD){
    if(auto slot=hostSlot(id,false);slot&&slot->state.canDeflect()){
     localAudio.fetch_or(1u<<4);
     undead.guarded=true;
     logger().info("EPIC_INNATE_BLOCK Liechtenauer damage={}",damage);
     return noHostHit();
    }
   }
   // GuardSkill uses the scoped Epic Fight damage source, falling back
   // to 0.5 only for ordinary damage. Impact Guard substitutes blast damage.
   float incomingImpact=.5f;
   if(armorContact&&armorContact->matches(this,source))incomingImpact=armorContact->impact;
   else if(kind==Kind::projectile&&attacker->isType(::ActorType::Trident))
    incomingImpact=epic::stun::rangedHit(gear::Family::TRIDENT)->strike.impact;
   else if(kind==Kind::explosion)incomingImpact=damage;
   if(id==localIdentity&&guardHeld&&pose==guardState.stance&&
      guardState.intercept(d.x*look.x+d.z*look.z,gear::classify(getCarriedItem().getTypeName()),kind,incomingImpact)){
    bool reduced=kind!=Kind::melee&&guardState.skill==epic::skills::Id::impact_guard;
    localAudio.fetch_or((1u<<4)|(guardState.broken?1u<<14:0u));
    logger().info("EPIC_GUARD skill={} parry={} source={} incoming={} impact={} stamina={} breakTicks={}",
                  int(guardState.skill),guardState.parried,int(kind),damage,incomingImpact,guardState.stamina,guardState.broken);
    guardRecoil(*this,*attacker,d,guardState.parried);
    if(kind==Kind::melee)blockedAttacker(*this,getLevel().fetchEntity(source.getEntityUniqueID(),false));
    if(!reduced){
     undead.guarded=true;
     using Defense=epic::skills::Revelation::Defense;
     if(!guardState.broken)recordDefense(getLevel().fetchEntity(source.getEntityUniqueID(),false),guardState.parried?Defense::parry:Defense::block);
     return noHostHit();
    }
    damage*=.2f;
   }
  }
 }
 auto incoming=(enabled&&hostSwordEnabled&&activeWorld()&&!isClientSide()&&damage>0&&
                traitsOf(*this).has(epic::skills::Id::adaptive_skin))?exposure(source.mCause):epic::skills::Exposure::none;
 auto result=origin(source,damage*adaptation.scale(incoming),params);
 if(result&&incoming!=epic::skills::Exposure::none){
  using Cue=epic::skills::AdaptiveSkin::Cue;
  auto cue=adaptation.hit(incoming);
  if(cue!=Cue::silent)localAudio.fetch_or(1u<<(cue==Cue::increase?22:23));
 }
 if(result&&enabled&&hostSwordEnabled&&!isClientSide()&&activeWorld()&&source.isEntitySource()&&
    hasRuntimeID()&&isAlive()&&std::uint64_t(getRuntimeID().rawID)==traitOwner){
  auto* attacker=getLevel().fetchEntity(source.getEntityUniqueID(),false);
  if(damage>0&&attacker!=this&&traitOwner==linkedActor.load()&&!linkedWorldEnded){
   auto* direct=attacker?attacker:getLevel().fetchEntity(source.getDamagingEntityUniqueID(),false);
   if(direct&&direct!=this)automatic::hit=traitOwner;
  }
  if(attacker&&attacker!=this&&attacker->hasRuntimeID()&&attacker->hasCategory(ActorCategory::Mob)){
   if(hostTraits.has(epic::skills::Id::vengeance))revenge.hurt(std::uint64_t(attacker->getRuntimeID().rawID));
   auto identity=epic::preview::Identity{traitOwner,int(getDimensionId())};
   if(battle&&!isSpectator()&&isAlive()){
    std::lock_guard lock(previewMutex);
    if(identity==localIdentity){
     auto* slot=hostSlot(identity,false);
     bool winding=slot&&slot->state.winding(identity,getCarriedItem().getTypeName());
     if(source.mCause==Cause::EntityAttack&&epic::stun::fighter(attacker->getTypeName())&&!guardState.broken&&
        !(undead.finishing&&playerStun.down())){
      auto& mob=static_cast<::Mob&>(*attacker);
      auto const& weapon=mob.getCarriedItem();
      int knockback=weapon.isEnchanted()?::EnchantUtils::getEnchantLevel(::Enchant::Type::Knockback,weapon):0;
      auto impact=epic::stun::impact(weapon.getTypeName(),mob.getOffhandSlot().getTypeName()=="minecraft:shield",knockback,
                                      epic::stun::baseImpact(mob.getTypeName()));
      if(armorContact&&armorContact->matches(this,source))impact=armorContact->impact;
      playerStun.equip(wornStunArmor(*this));
      auto reduction=playerStun.reduction;
      float resist=knockbackResistance(*this);
      auto prior=enduranceShield.absorb(impact);
      bool ours=undead.blow!=epic::stun::Kind::none;
      auto kind=ours?undead.blow:epic::stun::Kind::shortHit;
      auto reaction=playerStun.apply({kind,impact},resist,false,prior);
      if(ours&&!getVehicle()){
       auto weight=loadout(*this).weight;
       undead.defenderImpulse=epic::stun::impulse(reaction.push,weight,resist);
       if(mobDiagnostics)logger().info("EPIC_STUN_FORCE push={} weight={} resistance={}",reaction.push,weight,resist);
      }
      if(reaction.kind!=epic::stun::Kind::none){
       if(getVehicle())playerStun.mountedRecoil();
       pendingStagger=guardState.stagger=playerStun.remaining;
       if(slot)slot->state.clear();
       dash={};skillRequest={};whirl.holding=false;
       mover.state.holding=false;activeMotion="refresh";
      }
      logger().info("EPIC_PLAYER_HIT winding={} impact={} shield={} remaining={} stagger={} armor={} reduction={}",
       winding,impact,prior,enduranceShield.shield,reaction.kind==epic::stun::Kind::none?0u:playerStun.remaining,playerStun.armor,reduction);
     }
    }
   }
  }
 }
 return result;
}
namespace skillmenu {
using namespace epic::skills;
static Loadout read(Player& player){
 Loadout out;
 for(auto& tag:player.getTags())if(tag.starts_with("epicfight."))out.read(tag);
 skillSessions[player.getUuid()].apply(out);
 return out;
}
// GreatswordItem.createGreatswordAttributes applies ADD_VALUE to the
// main hand in either mode. Leave armor weight and attack speed separate.
static void movementSpeed(Player& player){
 static auto const key=::mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff92");
 auto ref=player.getMutableAttribute(::SharedAttributes::MOVEMENT_SPEED());
 auto* speed=ref.mInstance->mPtr;
 if(!speed)return;
 auto const& mods=*speed->mModifierList;
 auto it=std::find_if(mods.begin(),mods.end(),[&](auto const& m){return *m.mId==key;});
 bool heavy=player.isAlive()&&!player.isSpectator()&&gear::classify(player.getCarriedItem().getTypeName())==gear::Family::GREATSWORD;
 if(heavy==(it!=mods.end()))return;
 if(heavy){
  auto mod=std::make_shared<::AttributeModifier>(key,"epicfight.greatsword",-0.02f,
    ::AttributeModifierOperation::OperationAddition,::AttributeOperands::OperandCurrent,false);
  speed->addModifier(mod,*ref.mContext);
 }else speed->removeModifier(key,*ref.mContext);
 logger().info("EPIC_SPEED heavy={} current={}",heavy,float(speed->mCurrentValue));
}
static void maxHealth(Player& player,float amount){
 // This modifier belongs to the equipped skills. Keep potion, armor and
 // other mods' modifiers separate, and rebuild ours from the saved slots.
 static auto const key=::mce::UUID::fromString("06fb3f66-b900-11ed-afa1-0242ac120002");
 auto ref=player.getMutableAttribute(::SharedAttributes::HEALTH());
 auto* hp=ref.mInstance->mPtr;
 if(!hp)return;
 auto const& mods=*hp->mModifierList;
 auto it=std::find_if(mods.begin(),mods.end(),[&](auto const& m){return *m.mId==key;});
 if(it!=mods.end()&&it->mAmount==amount)return;
 if(it==mods.end()&&!amount)return;
 if(amount){
  auto mod=std::make_shared<::AttributeModifier>(key,"epicfight.passives",amount,
    ::AttributeModifierOperation::OperationAddition,::AttributeOperands::OperandMax,false);
  if(it==mods.end())hp->addModifier(mod,*ref.mContext);
  else hp->updateModifier(*mod,*ref.mContext);
 }else hp->removeModifier(key,*ref.mContext);
 logger().info("EPIC_SKILL health bonus={} max={}",amount,player.getMaxHealth());
}
static void refresh(Player& player,Loadout const& state){
 bool reset=!player.hasRuntimeID()||traitOwner!=std::uint64_t(player.getRuntimeID().rawID);
 hostTraits=state.bonuses();
 if(reset||!hostTraits.has(Id::hypervitality))vitality={};
 if(reset||!hostTraits.has(Id::bonebreaker))fractures={};
 if(reset||!hostTraits.has(Id::vengeance))revenge={};
 if(reset||!hostTraits.has(Id::adrenaline_fiend))adrenaline={};
 if(reset){harvest.clear();playerStun={};pendingStagger=0;}
 if(reset||!hostTraits.has(Id::endurance))enduranceShield={};
 if(reset||!hostTraits.has(Id::adaptive_skin))adaptation={};
 if(reset||!hostTraits.has(Id::emergency_escape))escapeSkill={};
 maxHealth(player,hostTraits.health());
 traitOwner=player.hasRuntimeID()?std::uint64_t(player.getRuntimeID().rawID):0;
 {
  auto dim=static_cast<int>(player.getDimensionId());
  std::lock_guard guard(hoverMutex);
  hoverPassives={traitOwner,dim,generation.load(),hostTraits};
 }
 killCredits=0;
 canCounter=state.equipped(Slot::identity)==Id::revelation;
 canSlam=state.equipped(Slot::identity)==Id::meteor_slam;
 if(reset||!canCounter)revelation={};
 learnedMover=state.equipped(Slot::mover);
 auto dodgeSkill=state.equipped(Slot::dodge);
 parcoolSlot=dodgeSkill;
 learnedDodge=player.isCreative()&&dodgeSkill==Id::none?Id::roll:dodgeSkill;
 auto guardSkill=state.equipped(Slot::guard);
 learnedGuard=player.isCreative()&&guardSkill==Id::none?Id::guard:guardSkill;
}
#include "skill_commands.inl"
static void select(Player& player,Id chosen,int bookSlot,Slot target){
 if(!enabled||!hostSwordEnabled||!activeWorld()||!player.isAlive()||player.isSpectator()||player.isClientSide())return;
 auto* entry=lookup(chosen);
 if(!entry)return;
 auto state=read(player);
 auto tick=std::uint64_t(player.getLevel().getCurrentTick().tickID);
 auto book=bookSlot>=0&&player.getSelectedItemSlot()==bookSlot?fromBook(player.getCarriedItem().getTypeName()):Id::none;
 if(bookSlot>=0&&(treeProvider||book!=chosen))return;
 if(!state.allowed(chosen,tick,player.isCreative(),book,target))return;
 auto const& old=state.get(target);
 auto equipped=Loadout::choice(*entry,target);
 bool learning=!state.knows(chosen);
 if(learning&&!player.addTag(learned(*entry)))return;
 if(!player.addTag(equipped)){
  if(learning)player.removeTag(learned(*entry));
  return;
 }
 if(!old.tag.empty()&&!player.removeTag(old.tag)){
  player.removeTag(equipped);
  if(learning)player.removeTag(learned(*entry));
  return;
 }
 if(book!=Id::none&&!player.isCreative()){
  player.setSelectedItem(ItemStack::EMPTY_ITEM());
  player.sendInventory(true);
 }
 skillSessions[player.getUuid()].replace(target,chosen,tick);
 refresh(player,read(player));
 logger().info("EPIC_SKILL equipped={} learned={} creative={} until={}",entry->name,learning,player.isCreative(),tick+cooldown);
 player.sendMessage(std::string(entry->title)+" equipped");
}
static void open(Player& player,Id pageId=Id::none,bool useBook=false){
 if(!activeWorld()||player.isClientSide()||!player.isAlive()||player.isSpectator())return;
 auto state=read(player);
 auto tick=std::uint64_t(player.getLevel().getCurrentTick().tickID);
 auto book=useBook?fromBook(player.getCarriedItem().getTypeName()):Id::none;
 if(useBook&&book==Id::none)return;
 auto* page=lookup(pageId==Id::none?book:pageId);
 auto active=learnedDodge.load();
 auto* move=lookup(active);
 auto* defense=lookup(learnedGuard.load());
 auto* mobility=lookup(learnedMover.load());
 auto* identity=lookup(state.equipped(Slot::identity));
 std::string body="Dodge  "+(move?std::string(move->title):"Empty")+"\nGuard  "+(defense?std::string(defense->title):"Empty");
 body+="\nMover  "+(mobility?std::string(mobility->title):"Empty");
 body+="\nIdentity  "+(identity?std::string(identity->title):"Empty");
 for(auto slot:passives){
  auto* passiveSkill=lookup(state.equipped(slot));
  body+="\nPassive "+std::to_string(number(slot))+"  "+(passiveSkill?std::string(passiveSkill->title):"Empty");
 }
 if(page)body+="\n\n"+std::string(page->summary);
 if(!page&&!player.isCreative())body+="\n\nHold a skill book and use it to learn a new skill.";
 ll::form::SimpleForm menu(page?std::string(page->title)+(book==page->id?" skill book":""):"Skills",body);
 unsigned options=0;
 for(auto const& entry:entries){
  if(page&&entry.id!=page->id)continue;
  bool known=state.knows(entry.id)&&!(skillSessions[player.getUuid()].hidden&bit(entry.id));
  if(!page&&!known&&!player.isCreative())continue;
  auto isPassive=passive(entry.slot);
  if(state.equipped(entry.slot)==entry.id||(isPassive&&state.bonuses().has(entry.id))){
   if(page)menu.appendLabel("Already equipped");
   continue;
  }
  if(book!=Id::none&&state.needsGuard(entry.id)){
   menu.appendLabel("Equip Guard before using this book.");continue;
  }
  auto image="textures/items/epicfight/skillbook_"+std::string(isPassive?"passive":entry.slot==Slot::guard?"guard":entry.slot==Slot::mover?"mover":entry.slot==Slot::identity?"identity":"dodge");
  if(!page&&isPassive){
   menu.appendButton(std::string(entry.title),image,"path",[id=entry.id](Player& p){open(p,id);});
   ++options;continue;
  }
  auto offer=[&](Slot target){
   auto const& slot=state.get(target);
   std::string name=isPassive?"Passive "+std::to_string(number(target)):std::string(entry.title);
   if(!state.allowed(entry.id,tick,player.isCreative(),book,target)){
    if(known&&slot.until>tick)menu.appendLabel(name+" available in "+std::to_string((slot.until-tick+19)/20)+" s");
    return;
   }
   std::string text=book!=Id::none&&!player.isCreative()?(known?"Use book to equip ":"Learn and equip "):"Equip ";
   if(isPassive)text+="in ";
   int held=book==entry.id?player.getSelectedItemSlot():-1;
   menu.appendButton(text+name,image,"path",[id=entry.id,held,target](Player& p){select(p,id,held,target);});
   ++options;
  };
  if(isPassive){for(auto slot:passives)offer(slot);}else offer(entry.slot);
 }
 menu.appendButton("Close");
 menu.sendTo(player);
 logger().info("EPIC_SKILL opened choices={} book={}",options,int(book));
}
static void edit(ServerPlayer& player,epic::preview::Identity id,unsigned gen,bool start,bool useBook){
 using namespace skillpanel;
 if(!player.isAlive()||player.isSpectator()||!activeWorld()||!inputActive){skillpanel::close();return;}
 auto tick=std::uint64_t(player.getLevel().getCurrentTick().tickID);
 auto& session=skillSessions[player.getUuid()];
 auto state=read(player);
 Request pending;
 Slot category;
 int held=-1;
 Id book{};
 {
  std::lock_guard lock(skillpanel::mutex);
  if(start){
   page={};page.actor=id.actor;page.gen=gen;
   if(useBook){
    page.detail=fromBook(player.getCarriedItem().getTypeName());
    if(page.detail==Id::none)return;
    page.book=player.getSelectedItemSlot();
   }
  }else if(!opened||page.actor!=id.actor||page.gen!=gen){opened=false;return;}
  held=page.book;
  if(held>=0)book=page.detail;
  category=page.category;
  pending=page.pending;page.pending={};
 }
 auto snapshotNow=[&]{return snapshot(state,tick,player.isCreative(),session.hidden,category);};
 auto model=snapshotNow();
 if(held>=0){
  if(treeProvider||player.getSelectedItemSlot()!=held||book!=fromBook(player.getCarriedItem().getTypeName())){
   skillpanel::close();return;
  }
  if(pending.skill==book&&pending.slot!=Slot::count&&state.allowed(book,tick,player.isCreative(),book,pending.slot)){
   select(player,book,held,pending.slot);
   skillpanel::close();return;
  }
 }else if(pending.skill!=Id::none){
  auto checked=model.action(pending.skill,pending.remove);
  if(checked.skill==pending.skill&&checked.slot==pending.slot){
   if(!checked.remove)select(player,checked.skill,-1,checked.slot);
   else if(player.removeTag(state.get(checked.slot).tag)){
    session.replace(checked.slot,Id::none,tick);
    refresh(player,read(player));
    logger().info("EPIC_SKILL unequipped={} slot={}",int(checked.skill),int(checked.slot));
   }
   state=read(player);model=snapshotNow();
  }
 }
 if(start)logger().info("EPIC_SKILL editor tabs={} creative={}",model.count,player.isCreative());
 std::lock_guard lock(skillpanel::mutex);
 if(page.category!=category||page.actor!=id.actor||page.gen!=gen)return;
 page.model=model;
 if(held>=0)page.available=state.allowed(book,tick,player.isCreative(),book);
 page.first=std::clamp(page.first,0,model.last());
 if(page.row>=model.size)page.row=-1;
 if(start&&inputActive)opened=true;
}
static void tick(ServerPlayer& player,epic::preview::Identity id,unsigned gen){
 static thread_local epic::preview::Identity last{};
 static thread_local unsigned previous{};
 static thread_local bool creative{};
 if(id!=last||gen!=previous||!player.isAlive())traitOwner=0;
 if(!player.isAlive())return;
 // The integrated server can reuse the same runtime ID after quitting
 // to the main menu. Only the first host tick of a login is a fresh join.
 if(skillSessions.try_emplace(player.getUuid()).second){
  traitOwner=0;
  std::lock_guard lock(previewMutex);
  resetParkour();
  guardState.join(false);guardHeld=false;guardView=false;
  dodge={};dash={};clearInnate();hostSlots={};
 }
 if(traitOwner!=id.actor||creative!=player.isCreative()){
  refresh(player,read(player));last=id;previous=gen;creative=player.isCreative();
  std::lock_guard lock(previewMutex);
  logger().info("EPIC_SKILL load dodge={} guard={} passives={} maximum={} regen={} stamina={}",int(learnedDodge.load()),int(learnedGuard.load()),hostTraits.mask,hostTraits.maximum(),hostTraits.regen(),guardState.stamina);
 }
 auto key=skillsPressed.exchange(0);
 auto book=bookPressed.exchange(0);
 if(treeProvider)book=0;
 auto at=std::max(key,book);
 if(skillpanel::opened||(resourcePlayback&&at&&nowMillis()-at<=300)){
  edit(player,id,gen,!skillpanel::opened,book>key);return;
 }
 if(at&&nowMillis()-at<=300&&player.isAlive()&&!player.isSpectator()&&activeWorld())open(player,Id::none,book>key);
}
}
#include "skill_provider.inl"
static_assert(std::is_same_v<decltype(&EpicFight_GetApi), EpicFightGetApiFn>);
static_assert(epic::skill_tree_contract::available(progression::api),
              "Skill Trees requires the complete progression API v1");
LL_TYPE_INSTANCE_HOOK(SkillChest,ll::memory::HookPriority::Normal,LootTable,&LootTable::fill,void,
 ::Container& container,::Random& random,::LootTableContext& context){
 origin(container,random,context);
 if(!enabled||!hostSwordEnabled||!activeWorld()||!worldWeapons)return;
 auto* pool=epic::loot::pool(*mDir);
 if(!pool)return;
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
 },0,!treeProvider);
 logger().info("EPIC_CHEST table={} free={} added={}",pool->table,before,before-free);
}
static bool mobLootEnabled(::GameRules const& rules){
 // The published index is not a stable key in the live rule registry.
 for(auto const& entry:*rules.mGameRules){
  auto const& name=*entry.mName;
  if(name!="domobloot"&&name!="doMobLoot"&&name!="minecraft:do_mob_loot"&&name!="do_mob_loot")continue;
  if(auto value=std::get_if<bool>(&*entry.mValue))return *value;
 }
 static std::atomic<bool> warned{};
 if(!warned.exchange(true))logger().warn("Cannot resolve doMobLoot. Mob book drops suspended.");
 return false;
}
LL_TYPE_INSTANCE_HOOK(SkillDrop,ll::memory::HookPriority::Normal,Mob,&Mob::$die,void,::ActorDamageSource const& cause){
 if(enabled&&hostSwordEnabled&&activeWorld()&&!isClientSide()&&!isPlayer()){
  auto& level=getLevel();
  auto* killer=cause.isEntitySource()?level.fetchEntity(cause.getEntityUniqueID(),false):nullptr;
  if(killer&&killer->isPlayer()){
   using enum epic::skills::Id;
   auto traits=traitsOf(*killer);
   if(traits.has(stamina_pillager)||traits.has(adrenaline_fiend))++killCredits;
   if(traits.has(death_harvest)&&innateVictim==this){
    auto& rng=level.getRandom();
    auto& owner=static_cast<Player&>(*killer);
    auto value=static_cast<int>(attackAttribute(owner));
    harvest.push_back(epic::innate::HarvestOrb::launch(midpoint(*this),midpoint(owner),
      {rng.nextFloat(),rng.nextFloat(),rng.nextFloat()},value));
    localAudio.fetch_or(1u<<26);
   }
   if(traits.has(vengeance)&&hasRuntimeID()&&revenge.killed(std::uint64_t(getRuntimeID().rawID))){
    localAudio.fetch_or(1u<<21);
    logger().info("EPIC_SKILL vengeance ticks={}",revenge.remaining);
   }
  }
  // Killed-by-player credit can outlive the last direct hit. Keep this
  // separate from the direct-kill skill triggers above.
  if((!killer||!killer->isPlayer())&&mLastHurtByPlayerTime>0)
   killer=level.fetchEntity(*mLastHurtByPlayerId,false);
  if(killer&&killer->isPlayer()){
   auto& rng=level.getRandom();
   auto grant=[&](epic::skills::Id skill){
    auto* book=epic::skills::lookup(skill);
    if(!book)return;
    ::ItemStack item;
    item.reinit(book->book,1,0);
    if(!item.isNull()&&item.getTypeName()==book->book&&spawnAtLocation(item,.25f))
     logger().info("EPIC_SKILL dropped={} mob={}",book->name,getTypeName());
   };
   if(treeProvider)progression::killed(static_cast<ServerPlayer&>(*killer),*this);
   else epic::loot::generateMob(getTypeName(),true,mobLootEnabled(level.getGameRules()),rng,grant);
  }
 }
 origin(cause);
}
LL_TYPE_INSTANCE_HOOK(HostPlayerTick,ll::memory::HookPriority::Normal,ServerPlayer,&ServerPlayer::$normalTick,void){
 priorShape[1].restore(*this);
 // The DLL is installed per instance. A different world may have
 // neither pack. Check the live item registry before accepting input.
 if(enabled&&hostSwordEnabled&&resourcePlayback){
  bool installed=false,stones=false;
  try{
   auto registry=getLevel().getItemRegistry();
   auto item=registry.lookupByNameNoAlias(std::string_view{"epicfight:iron_tachi"});
   installed=bool(item);
   if(installed&&treeRegistered)
    stones=bool(registry.lookupByNameNoAlias(std::string_view{"epicskills:ability_stone"}));
  }catch(...){}
  if(treeProvider.exchange(stones)!=stones){
   treeOpen=false;
   bookPressed=0;
   logger().info("EPIC_WORLD progression={}",stones?"tree":"books");
  }
  if(worldWeapons.exchange(installed)!=installed){
    resetParkour();
   std::lock_guard lock(previewMutex);
   poseStart={};
   wheel::playback.clear();
   hostSlots={};dash={};dodge={};clearInnate();guardState={};guardHeld=false;guardView=false;locomotion={};armLayer=0;activeGrip={};activeMotion={};
   lastHostTick=0;localAudio=0;impacts::clear();previewClock.clear();renderMailbox.clear();
   logger().info("EPIC_WORLD weapons={}",installed);
  }
  if(!installed){origin();return;}
 }
 movementTick(*this,true,[&]{ShieldTick scope(*this);origin();});
 if(!enabled.load()||!hostSwordEnabled.load())return;
 try{
  lastHostTick.store(nowMillis());
  skillmenu::movementSpeed(*this);
  syncShield(*this);
  trace(Trace::hostTick,"ServerPlayer::normalTick reached");
  if(!hasRuntimeID())return;
  // A fast respawn can occur between two client frames. Invalidate the
  // host's combat state and reload the surviving skill choices on return.
  if(!isAlive()){
   auto actor=std::uint64_t(getRuntimeID().rawID);
   if(traitOwner==actor)traitOwner=0;
   std::lock_guard lock(previewMutex);
   if(localIdentity.actor==actor){
    guardState.join(false);guardHeld=false;guardView=false;
    resetParkour();
    if(auto* dead=hostSlot(localIdentity,false))dead->state.clear();
    dodge={};dash={};clearInnate();localIdentity={};wheel::playback.clear();
   }
   return;
  }
  auto id=epic::preview::Identity{static_cast<std::uint64_t>(getRuntimeID().rawID),static_cast<int>(getDimensionId())};
  auto gen=generation.load();
  try{readHealth(*this,id,gen);}
  catch(...){if(healthMode.exchange(0))logger().warn("Host health unavailable");}
  epic::targetedsword::State::Pull pull;
  epic::rush::Route route;
  epic::meteor::Plan slam;
  double fractureRadius=0;bool simpleFracture=false;
  epic::collision::Vec fracturePoint{};
  std::optional<epic::targetedsword::Contact> contact;
  std::optional<unsigned> starting;
  bool localEffects=false,thunder=false,bladeSound=false,whoosh=false,sharpSound=false,sheathSound=false,quick=false,sheathing=false,holdingDash=false,wasRecovering=false;
  std::string_view rollClip;
  bool parkourFlip=false;
  epic::mover::Event movement{};
  bool enterStance=false,stopSprint=false;
  double rate=1.;
  std::string transition,viewTransition;
  std::string_view armTransition,gripTransition;
  bool onClimb=battle&&climbing(*this);
  auto p=battle&&!onClimb&&hostEligible(*this)?worldPose(*this):std::nullopt;
  auto pay=[&](epic::skills::Cost cost){return paySkillCost(*this,cost);};
  auto alternative=[&](double capacity){
   return vitality.offer(capacity,guardState.stamina,preciseHealth(*this),hostTraits);
  };
  auto ready=[&](auto const& meter){
   return meter.ready(isCreative())||alternative(meter.capacity).allowed;
  };
  auto useVitality=[&](auto const& meter,bool sustain=false){
   if(isCreative())return false;
   if constexpr(requires{meter.ready(false);}){if(meter.ready(false))return false;}
   else if(meter.charge>=meter.capacity)return false;
   if(!pay(alternative(meter.capacity)))return false;
   vitality.used(meter.capacity,sustain);
   localAudio.fetch_or(1u<<18);
   logger().info("EPIC_SKILL hypervitality capacity={} stamina={} ticks={}",meter.capacity,guardState.stamina,vitality.remaining);
   return true;
  };
  unsigned hitTicks=0;
  bool recallLocal=false,canRecall=false,landedTidal=false;
  if(isAlive()&&!isSpectator()&&!getOffhandSlot().isNull()&&gear::classify(getCarriedItem().getTypeName())==gear::Family::GREATSWORD){
   bool local;
   {std::lock_guard lock(previewMutex);local=id==localIdentity;}
   if(local){
    // Selecting a greatsword can bypass the slot insertion check. Keep
    // the original stack intact if there is nowhere to put it.
    auto& inventory=getInventory();
    int slot=inventory.getFirstEmptySlot();
    if(slot>=0&&slot<inventory.getContainerSize()&&inventory.getItem(slot).isNull()){
     auto copy=getOffhandSlot();
     setOffhandSlot(ItemStack::EMPTY_ITEM());
     inventory.setItem(slot,copy);
     sendInventory(false);
    }else for(int i=0;i<9;++i){
     if(gear::classify(inventory.getItem(i).getTypeName())==gear::Family::GREATSWORD)continue;
     setSelectedSlot(i);sendInventory(true);break;
    }
   }
  }
  {
   std::lock_guard lock(previewMutex);
   recallLocal=id==localIdentity;
   if(recallLocal){
    if(dodge.parkourTicks)--dodge.parkourTicks;
    if(isOnGround()||!isAlive()||!battle||getVehicle()||!canSlam)meteorLanding={};
    vitality.tick(hostTraits,stance.active());
    auto* current=hostSlot(id,false);
    landedTidal=tidalLanding.tick(battle&&isAlive()&&!isSleeping()&&!isSpectator()&&!getVehicle()&&
       !onClimb&&!isSwimming()&&!isInWater()&&!isGliding()&&!isFlying(),isOnGround(),dash.tidal&&dash.locked());
    if(landedTidal){
     if(current)current->state.clear();
     dash={};skillRequest={};activeMotion="refresh";
     // The guard clock advances once below, before the clip is sent.
     guardState.stagger=std::max(guardState.stagger,tidalLanding.recoveryTicks+1u);
    }
    canRecall=!onClimb&&inputActive&&!mover.state.busy()&&!recallLock&&!guardHeld&&!guardState.interrupted()&&!dodge.active()&&!dash.locked()&&
     (!current||!current->state.innateLocked(id,getCarriedItem().getTypeName()))&&ready(loyaltyCharge);
   }
  }
  if(recallLocal){
   skillmenu::tick(*this,id,gen);
   if(treeProvider)progression::tick(*this);
   tickHarvest(*this);
   adrenaline.tick();
   adaptation.tick();
   escapeSkill.tick(hostTraits);
   enduranceShield.tick(hostTraits);
   // Stun resistance builds while armour is worn, including before
   // the first strike. A damage callback alone misses equipment changes.
   if(isAlive()){
    playerStun.equip(wornStunArmor(*this));
    playerStun.tick();
   }else{
    playerStun={};
    pendingStagger=0;
   }
   revenge.tick();
   auto present=[&](std::uint64_t target){
    auto* entity=getLevel().getRuntimeEntity(::ActorRuntimeID{target},false);
    return entity&&entity->isAlive()&&entity->getDimensionId()==getDimensionId();
   };
   if(revenge.mark&&!present(revenge.mark))revenge.mark=0;
   if(fractures.target&&!present(fractures.target))fractures.target=fractures.stacks=0;
  }
  auto recall=recallLocal?updateLoyalty(*this,id,gen,canRecall):LoyaltyEvent{};
  {
   std::lock_guard lock(previewMutex);
   auto* slot=hostSlot(id,false);
   if(id==localIdentity){
    auto const& held=getCarriedItem().getTypeName();
    guardState.maximum=hostTraits.maximum();
    guardState.regen=hostTraits.regen();
    guardState.stamina=std::min(guardState.stamina,guardState.maximum);
    for(unsigned count=std::exchange(killCredits,0u);count;--count){
     if(adrenaline.kill(hostTraits,guardState.stamina,guardState.sinceSpend)){
      localAudio.fetch_or(1u<<20);
      logger().info("EPIC_SKILL adrenaline ticks={}",adrenaline.remaining);
     }
     if(!hostTraits.has(epic::skills::Id::stamina_pillager))continue;
     auto restored=hostTraits.onKill(guardState.stamina);
     guardState.stamina+=restored;
     logger().info("EPIC_SKILL stamina_pillager restored={} stamina={}",restored,guardState.stamina);
    }
    bool single=gear::classify(held)==gear::Family::DAGGER&&
                gear::classify(getOffhandSlot().getTypeName())!=gear::Family::DAGGER;
    if(!single||!isAlive()||isSpectator())eviscerate={};
    bool dualDagger=!single&&gear::classify(held)==gear::Family::DAGGER&&isAlive()&&!isSpectator();
    if(!dualDagger){bladeCharge={};rushNotice=0;}
    localEffects=true;
    recallAvailable=recall.outbound;
    if(recallLock)--recallLock;
    if(recall.calling||recall.caught){
     recallLock=recall.caught?17:13;
     if(recall.calling&&!isCreative()&&!useVitality(loyaltyCharge))loyaltyCharge={};
     if(slot)slot->state.clear();
     dash={};skillRequest={};activeMotion={};
    }
    reactions.tick(id,gen);
    instability.advance();
    if(rushNotice)--rushNotice;
    if(canCounter&&battle&&isAlive()&&!isSpectator())revelation.tick(combatTarget.load());
    else revelation={};
    auto cast=skillRequest;
    bool heavy=gear::classify(held)==gear::Family::GREATSWORD;
    if(!heavy||!isAlive()||isSpectator())whirl={};
    if(cast.dagger||cast.greatsword||cast.sword||cast.axe||cast.sharp||cast.tempo||cast.heart||cast.flurry||cast.dance||cast.spire||cast.batto||cast.rush||cast.lightning||cast.tidal)skillRequest={};
    if(revelation.active&&revelation.focus&&cast.id==id&&cast.generation==gen&&nowMillis()-cast.time<=150&&
       p&&swordPoses&&inputActive&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&
       !mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&!recallLock&&!whirl.holding){
     auto target=revelation.focus;
     auto* mob=getLevel().getRuntimeEntity(::ActorRuntimeID{target},false);
     if(epic::targetedsword::validVictim<::Actor>(this,mob)&&
        static_cast<std::uint64_t>(mob->getRuntimeID().rawID)==target&&
        mob->hasCategory(ActorCategory::Mob)&&canAttack(*mob)&&canSee(mob->getHeadPos(),::ShapeType::Collision)){
      auto facing=*p;
      auto delta=mob->getFeetPos()-getFeetPos();
      facing.yawDegrees=std::atan2(-delta.x,delta.z)*180./std::numbers::pi;
      if(!slot)slot=hostSlot(id,true);
      if(slot&&slot->state.revelation({id,target,held,facing,false,false,loadout(*this)})){
       p->yawDegrees=facing.yawDegrees;
       revelation.active=0;cast={};skillRequest={};
       logger().info("EPIC_REVELATION counter target={} weapon={}",target,held);
      }
     }
    }
    if(cast.rush&&dualDagger&&cast.id==id&&cast.generation==gen&&nowMillis()-cast.time<=150&&
       p&&swordPoses&&inputActive&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&
       !mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&ready(bladeCharge)){
     auto target=selectedTarget.load();
     if(!target)target=cast.aimed;
     auto* mob=target?getLevel().getRuntimeEntity(::ActorRuntimeID{target},false):nullptr;
     auto goal=epic::targetedsword::validVictim<::Actor>(this,mob)&&
               static_cast<std::uint64_t>(mob->getRuntimeID().rawID)==target&&
               mob->hasCategory(ActorCategory::Mob)&&canAttack(*mob)&&canSee(mob->getHeadPos(),::ShapeType::Collision)?
               worldPose(*mob):std::nullopt;
     rushWarning=!goal?1:!epic::rush::inRange(p->feet,goal->feet)?2:0;
     rushNotice=rushWarning?40:0;
     auto cut=bladeCharge.next;
     if(!rushWarning&&!slot)slot=hostSlot(id,true);
     bool grab=!rushWarning&&(instability.ready(target)||reactions.held(target,true))&&epic::rush::biped(mob->getTypeName());
     bool accepted=!rushWarning&&slot&&slot->state.bladeRush({id,target,held,*p,false,false,loadout(*this)},cut,goal->feet,grab);
     if(accepted){
      route={target,goal->feet,grab?epic::rush::approach:epic::rush::cuts[cut]};
      auto freeCast=isCreative()||useVitality(bladeCharge);
      if(grab){bladeCharge.spend(freeCast);bladeCharge.next=0;}
      else bladeCharge.advance(freeCast);
     }
     logger().info("EPIC_INNATE Blade Rush cut={} target={} accepted={} warning={} stacks={} grab={}",cut+1,target,accepted,rushWarning,bladeCharge.stacks,grab);
    }
    bool tempo=gear::classify(held)==gear::Family::TACHI;
    if(!tempo||!isAlive()||isSpectator())tempoCharge={};
    if(cast.tempo&&cast.id==id&&cast.generation==gen&&nowMillis()-cast.time<=150&&
       tempo&&p&&swordPoses&&inputActive&&isOnGround()&&!getVehicle()&&!guardHeld&&
       !guardState.interrupted()&&!mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&ready(tempoCharge)){
     auto target=selectedTarget.load();
     if(!target)target=cast.aimed;
     bool accepted=slot&&strikeLayer&&slot->state.rushingTempo({id,target,held,*p,!target,false,loadout(*this)});
     if(accepted)tempoCharge.spend(isCreative()||useVitality(tempoCharge));
     logger().info("EPIC_INNATE Rushing Tempo accepted={} stacks={} charge={}",accepted,tempoCharge.stacks,tempoCharge.charge);
    }
    auto family=gear::classify(held);
    auto off=gear::classify(getOffhandSlot().getTypeName());
    bool sharp=family==gear::Family::LONGSWORD&&off==gear::Family::SHIELD;
    bool heart=family==gear::Family::SPEAR&&off==gear::Family::SHIELD;
    if(sharp)stance={};
    auto activate=[&](bool equipped,bool requested,auto& meter,auto start,std::string_view name){
     if(!equipped||!isAlive()||isSpectator()){meter={};return;}
     if(!requested||cast.id!=id||cast.generation!=gen||nowMillis()-cast.time>150||
        !p||!swordPoses||!inputActive||(!isOnGround()&&!cast.tidal)||getVehicle()||guardHeld||guardState.interrupted()||
        mover.state.busy()||dodge.locksActions()||dodge.request.id.actor||!ready(meter))return;
     auto target=selectedTarget.load();
     if(!target)target=cast.aimed;
     if(!slot)slot=hostSlot(id,true);
     bool accepted=slot&&(slot->state.*start)({id,target,held,*p,!target,cast.batto&&isSprinting(),loadout(*this)});
     if(accepted&&!isCreative()&&!useVitality(meter))meter.charge=0.;
     logger().info("EPIC_INNATE {} accepted={} charge={}",name,accepted,meter.charge);
    };
    using State=epic::targetedsword::State;
    activate(family==gear::Family::UCHIGATANA,cast.batto,katana,&State::battojutsu,"Battojutsu");
    activate(held=="epicfight:glove",cast.flurry,gloveCharge,&State::relentless,"Relentless Combo");
    activate(epic::arsenal::dualSword(held,off),cast.dance,danceCharge,&State::dancingEdge,"Dancing Edge");
    activate((family==gear::Family::SPEAR&&!heart)||tridentPower(getCarriedItem())==epic::innate::TridentSkill::spire,cast.spire,spireCharge,&State::graspingSpire,"Grasping Spire");
    activate(heart,cast.heart,heartCharge,&State::heartpiercer,"Heartpiercer");
    activate(sharp,cast.sharp,sharpCharge,&State::sharpStab,"Sharp Stab");
    bool reinforced=cast.tidal&&isInWaterOrRain();
    activate(riptide(getCarriedItem()),cast.tidal,tidalCharge,reinforced?&State::reinforced:&State::tsunami,
             reinforced?"Tsunami Reinforced":"Tsunami");
    activate(channeling(getCarriedItem()),cast.lightning,lightningCharge,&State::wrathfulLightning,"Wrathful Lightning");
    activate(family==gear::Family::AXE,cast.axe,axeCharge,&State::guillotine,"The Guillotine");
    activate(epic::arsenal::singleSword(held,off),cast.sword,edgeCharge,&State::sweepingEdge,"Sweeping Edge");
    bool canSpin=heavy&&p&&swordPoses&&inputActive&&isOnGround()&&!getVehicle()&&!guardHeld&&
      !guardState.interrupted()&&!mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&(!slot||!slot->state.innateLocked(id,held));
    if(!canSpin)whirl.cancel();
    else if(cast.greatsword&&cast.id==id&&cast.generation==gen&&nowMillis()-cast.time<=150&&ready(whirl)&&whirl.begin(true)){
     if(slot)slot->state.clear();
     dash={};
     logger().info("EPIC_INNATE Steel Whirlwind charging");
    }else if(auto ticks=whirl.advance(bindings[9].down())){
     if(!slot)slot=hostSlot(id,true);
     bool accepted=ready(whirl)&&slot&&slot->state.whirlwind({id,0,held,*p,true,false,loadout(*this)},ticks);
     if(accepted&&!isCreative()&&!useVitality(whirl))whirl.charge=0.;
     logger().info("EPIC_INNATE Steel Whirlwind ticks={} accepted={}",ticks,accepted);
    }
    chargeMovement=float(whirl.movement());
    bool requested=cast.dagger&&cast.id==id&&cast.generation==gen&&nowMillis()-cast.time<=150;
    auto follow=slot?slot->state.followTarget():0;
    if(follow||requested){
     auto* victim=follow?getLevel().getRuntimeEntity(::ActorRuntimeID{follow},false):nullptr;
     bool valid=single&&p&&swordPoses&&isOnGround()&&!getVehicle()&&inputActive&&!guardHeld&&
                !guardState.interrupted()&&!mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&
                (follow?(epic::targetedsword::validVictim<::Actor>(this,victim)&&
                         static_cast<std::uint64_t>(victim->getRuntimeID().rawID)==follow):ready(eviscerate));
     bool accepted=false;
     if(valid){
      auto target=follow?follow:selectedTarget.load();
      if(!target)target=cast.aimed;
      if(!slot)slot=hostSlot(id,true);
      if(slot)accepted=slot->state.eviscerate({id,target,held,*p,!target,false,loadout(*this)},follow!=0);
      if(accepted&&!follow&&!isCreative()&&!useVitality(eviscerate))eviscerate.charge=0.;
     }
     if(follow&&!accepted&&slot)slot->state.cancelFollow();
     logger().info("EPIC_INNATE Eviscerate stage={} accepted={} charge={}",follow?2:1,accepted,eviscerate.charge);
    }
   }
   if(slot&&(!p||!swordPoses))slot->state.clear();
   if(id==localIdentity&&dash.id.actor&&(!p||!slot||!swordPoses))dash={};
   if(slot&&p&&swordPoses){
    auto const& weapon=getCarriedItem().getTypeName();
    pull=slot->state.continueSpire(id,weapon,gear::classify(getOffhandSlot().getTypeName()));
    if(canSlam&&id==localIdentity&&!isOnGround()&&!getVehicle()&&getRotation().x>=40.f&&
       slot->state.startingClip()&&epic::meteor::supported(gear::classify(weapon))){
     auto eye=getEyePos();
     auto ray=getDimension().getBlockSourceFromMainChunkSource().clip(eye,eye+getViewVector(1.f)*50.f,
       false,::ShapeType::Collision,104,false,false,this,[](::BlockSource const&,::Block const&,bool){return true;},false);
     if(ray.mType==HitResultType::Tile){
      auto dest=ray.mPos;
      auto plan=epic::meteor::aim(gear::classify(weapon),false,getRotation().x,p->feet,{dest.x,dest.y,dest.z});
      if(slot->state.meteorSlam(plan)){
       slam=plan;
       meteorLanding.start(guardState.stamina);
       localAudio.fetch_or(1u<<17);
       logger().info("EPIC_METEOR distance={} rate={} dy={} stamina={}",slam.distance,slam.rate,slam.delta.y,guardState.stamina);
      }
     }
    }
    starting=slot->state.startingClip();
    whoosh=slot->state.startsSwingSound();
    bladeSound=slot->state.bladeSound();
    sharpSound=slot->state.sharpSound();
    sheathSound=slot->state.sheathSound();
    quick=slot->state.offset()!=0.;
    if(starting)rate=slot->state.rate();
    if(id==localIdentity&&starting){
     if(!adrenaline.remaining)guardState.sinceSpend=0;
     logger().info("EPIC_ATTACK {} weight={} speed={}",epic::arsenal::phases[*starting].clip,loadout(*this).weight,slot->state.rate());
     dash={};
     if(!dodge.locksActions())dodge.motion={};
     auto& phase=epic::arsenal::phases[*starting];
     auto motionIndex=swordPoses->catalog.find(phase.clip);
     bool attached=*starting==epic::arsenal::execute;
     if(motionIndex&&(isOnGround()||phase.clip.ends_with("_airslash")||slam||epic::arsenal::tsunami(*starting)||epic::arsenal::grapple(*starting))&&!getVehicle()){
      dash={id,weapon,0,p->yawDegrees,1.,p->feet,*motionIndex,rate,phase.recovery};
      dash.phase=*starting;
      dash.meteor=slam;
      dash.tidal=epic::arsenal::tsunami(*starting);
      dash.wet=*starting==epic::arsenal::tidalWet;
      if(dash.tidal){
       dash.recovery=phase.duration;
       dash.pitch=dash.wet?getRotation().x:0.;
      }
      dash.failedGrab=*starting==epic::arsenal::miss;
      dash.thrust=*starting==epic::arsenal::stab;
      dash.leap=*starting==epic::arsenal::guillotine||*starting==epic::arsenal::dance;
      dash.spinTicks=slot->state.spinCharge();
      dash.link=phase.blend;
      dash.age=dash.hostAge=epic::targetedsword::initialMovementAge(*starting,rate);
      dash.leadImpulse=dash.age!=0;
      dash.offset=slot->state.offset();
      dash.drawDash=*starting==epic::arsenal::battoDash;
      if(attached){
       auto target=slot->state.target();
       auto* mob=getLevel().getRuntimeEntity(::ActorRuntimeID{target},false);
       auto goal=mob&&mob->isAlive()&&mob->getDimensionId()==getDimensionId()?worldPose(*mob):std::nullopt;
       if(goal){
        route={target,goal->feet,{0,.5,0}};
        dash.attached=true;
       }
      }
      if(route.target&&(epic::arsenal::bladeRush(*starting)||epic::arsenal::grapple(*starting))){
       dash.route=route;
       auto delta=route.dest-dash.start;
       if(std::hypot(delta.x,delta.z)>1e-5)dash.yaw=std::atan2(-delta.x,delta.z)*180./std::numbers::pi;
      }
      if(auto aimed=slot->state.target();aimed&&!dash.tidal&&!dash.drawDash&&!dash.route.target&&!epic::arsenal::grapple(*starting)){
       auto* target=getLevel().getRuntimeEntity(::ActorRuntimeID{aimed},false);
       auto actor=actorBounds(*this);
       auto travel=epic::rig::attackTravel(swordPoses->rig,swordPoses->catalog.entries()[*motionIndex].pose,float(phase.recovery));
       if(target&&actor&&travel)if(auto box=actorBounds(*target))
        dash.scale=epic::targetedsword::dashScale(*p,*box,2*actor->half.x,*travel);
      }
      if(!phase.clip.ends_with("_airslash"))attackSpeedLock(*this,true);
      logger().info("EPIC_TRAVEL scale={} recovery={} rate={}",dash.scale,phase.recovery,rate);
     }
    }
    if(id==localIdentity&&dash.locked()&&dash.age>=2)p->yawDegrees=dash.yaw;
    holdingDash=id==localIdentity&&dash.locked();
    wasRecovering=slot->state.recovering(id,weapon);
    contact=slot->state.tick(id,weapon,*p);
    thunder=id==localIdentity&&slot->state.summonsThunder();
    auto event=slot->state.groundEvent();
    using Fracture=epic::targetedsword::State::Fracture;
    simpleFracture=event==Fracture::dash;
    bool landed=false;
    if(id==localIdentity&&dash.id==id&&dash.meteor&&dash.weapon==weapon&&!dash.meteorSpent){
     auto clock=dash.clockAt(dash.hostAge);
     if(event==Fracture::meteor||clock>=.25)dash.meteorDue=true;
     landed=dash.meteorDue&&clock<dash.recovery&&isOnGround()&&canSlam&&isAlive()&&!getVehicle();
     if(landed){
      dash.meteorSpent=true;
      logger().info("EPIC_METEOR landed weapon={} y={} tick={}",weapon,p->feet.y,dash.hostAge);
     }
    }
    if(id==localIdentity&&dash.id==id&&(simpleFracture||landed)&&dash.index<swordPoses->catalog.entries().size()){
     auto world=epic::worldsword::modelToWorld(*p);
     auto& clip=swordPoses->catalog.entries()[dash.index].pose;
     if(world&&epic::rig::evaluate(swordPoses->rig,clip,simpleFracture?.55f:.3f,collisionPoseScratch)){
      auto tool=epic::pose::multiply(*world,collisionPoseScratch.model[swordPoses->toolIndex]);
      fracturePoint=epic::pose::transformPoint(tool,simpleFracture?epic::collision::Vec{0,-.24,-2}:epic::collision::Vec{0,-.2,-1.8});
      fractureRadius=simpleFracture?1.1:dash.meteor.radius(epic::stun::impact(weapon,getOffhandSlot().getTypeName()=="minecraft:shield"));
     }
    }
    if(contact&&contact->clip==epic::reference::dash&&id==localIdentity&&dash.id.actor){
     auto delta=p->feet-dash.start;
     logger().info("EPIC_DASH interval={} distance={}",contact->interval,std::hypot(delta.x,delta.z));
    }
    if(starting&&id==localIdentity){
     auto const& off=getOffhandSlot().getTypeName();
     auto const& cat=swordPoses->catalog;
     auto index=cat.find(epic::arsenal::phases[*starting].clip);
     auto seq=cat.select(weapon,off,{.sheathed=katana.sheathed(),.ochs=stance.active()});
     if(index&&(*starting<4?previewClock.align(id,seq,*starting,false):previewClock.startAction(id,seq,*index))){
      previewMain=weapon;previewOff=off;
      auto f=previewClock.initial(cat);
      if(f&&epic::rig::evaluate(swordPoses->rig,cat.entries()[f->clip].pose,0.f,previewScratch))
       renderMailbox.publish(id,gen,*f,{previewScratch.skin.data(),swordPoses->rig.joints.size()},std::chrono::steady_clock::now(),true);
     }
    }
   }
   if(id==localIdentity){
    auto const& item=getCarriedItem().getTypeName();
    auto family=gear::classify(item);
    bool wielding=family==gear::Family::LONGSWORD&&gear::classify(getOffhandSlot().getTypeName())!=gear::Family::SHIELD;
    if(!wielding||!isAlive()||isSpectator()){
     stance={};
    }else if(!battle||getVehicle())stance.cancel();
    bool wasActive=stance.active();
    stance.tick();
    auto cast=skillRequest;
    skillRequest={};
    if(wielding&&cast.id==id&&cast.generation==gen&&inputActive&&nowMillis()-cast.time<=150&&
       p&&battle&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!mover.state.busy()&&!dodge.locksActions()&&!dodge.request.id.actor&&
       !starting&&!holdingDash&&(!slot||!slot->state.recovering(id,item))){
     bool substitute=!stance.active()&&!isCreative()&&stance.charge<stance.capacity&&alternative(stance.capacity).allowed;
     bool accepted=stance.trigger(isCreative()||substitute);
     if(accepted&&substitute)useVitality(stance,true);
     enterStance=accepted&&stance.active();
     logger().info("EPIC_INNATE Liechtenauer accepted={} charge={} remaining={}",accepted,stance.charge,stance.remaining);
    }
    if(wasActive!=stance.active()&&slot&&!slot->state.recovering(id,item))slot->state.clear();
    stopSprint=stance.active()||whirl.holding;
    suppressSprint=stopSprint;
    auto pose=worldPose(*this);
    bool movementEnabled=pose&&battle&&poses&&isAlive()&&!isSleeping()&&!isSpectator()&&
      !isDancing()&&!isCrawling()&&
      ((gait&&(melee(item)||family==gear::Family::BOW||family==gear::Family::CROSSBOW||family==gear::Family::TRIDENT))||
       (everyday&&gear::everydayPose(family,item)));
    std::string_view itemName=item;
    // The renderer can drop animation packets while the world loads.
    // Re-send only the presentation layers when input first becomes live.
    if(poseStart.refresh(id,inputActive&&movementEnabled&&!starting&&!dodge.active()&&!bodyRecovery.remaining)){
     armLayer=0;activeGrip={};activeMotion="refresh";
     logger().info("EPIC_POSE_READY");
    }
    auto grip=poses&&battle&&itemName.starts_with("epicfight:")?gripFor(family):std::string_view{};
    if(grip!=activeGrip){activeGrip=grip;gripTransition=grip.empty()?"grip.reset":grip;}
    // Ranged weapons use the articulated left tool joint. Keep this
    // presentation decision separate from melee input and damage.
    bool rangedArms=jointplay::ready&&movementEnabled&&
      (family==gear::Family::BOW||family==gear::Family::CROSSBOW||family==gear::Family::SHIELD);
    bool showArms=battle&&poses&&arms&&(melee(item)||rangedArms)&&isAlive()&&!isSleeping()&&!isSpectator()&&!isInvisible();
    bool body=battle&&poses&&arms&&isAlive()&&!isSleeping()&&!isSpectator()&&!isInvisible()&&
      (itemName.empty()||itemName=="minecraft:air")&&!isSwimming()&&!isGliding()&&!getVehicle();
    bool fists=body&&everyday&&epic::movement::fistView(jointplay::ready,movementEnabled,
      getOffhandSlot().getTypeName(),slot&&slot->state.playing());
    unsigned view=fists?4u:showArms?(family==gear::Family::FIST?3u:1u):body?2u:0u;
    if(view!=armLayer){armLayer=view;armTransition=fists?"unarmed_guard":view==3?"gauntlet":showArms?"arms":body?"unarmed_body":"arms_off";}
    bool attacking=holdingDash||(slot&&slot->state.recovering(id,item));
    auto request=dodge.request;
    dodge.request={};
    // Keep a contact issued by this tick intact. A new skill may replace
    // the remaining travel on the following tick, without unlocking combos.
    bool skillLocked=slot&&slot->state.skillLocked(id,item);
    bool ordinaryCancel=slot&&!skillLocked&&!starting&&!contact;
    bool cancel=attacking&&(ordinaryCancel||escapeSkill.cancel(family));
    bool escapeBreak=guardState.interrupted()&&escapeSkill.ready();
    if(request.id==id&&!playerStun.down()&&parkourRequests.sharesEmptySlot(
        {id.actor,id.dimension,gen,nowMillis(),battle.load()},bindings[8].key.load(),parcoolSlot!=epic::skills::Id::none))
     request={};
    if(!battle||!pose||!rollAllowed(*this)||!swordPoses)dodge={};
    else if(request.id==id&&request.generation==gen&&nowMillis()-request.time<=150&&inputActive&&
            isOnGround()&&!guardHeld&&!starting&&((!attacking&&!skillLocked)||cancel)&&!mover.state.busy()&&!dodge.locksActions()&&guardAvailable){
     auto selected=learnedDodge.load();
     bool wake=playerStun.down()&&epic::dodge::canWake(playerStun.remaining);
     if(wake)request.direction=epic::dodge::wakeDirection(request.direction);
     bool quick=!wake&&selected==epic::skills::Id::step;
     auto path=wake?epic::dodge::wakePath(request.direction):quick?request.direction.stepPath():request.direction.path();
     auto index=swordPoses->catalog.find(path);
     if((wake||(!playerStun.down()&&selected!=epic::skills::Id::none))&&index){
      auto duration=swordPoses->catalog.entries()[*index].duration;
      auto before=guardState.stamina;
      auto cost=epic::dodge::cost(loadout(*this).weight,100.,quick)*(wake?1.5:1.);
      bool free=!wake&&escapeSkill.free(quick,before);
      if(std::abs(duration-(wake?.6:quick?.35:.6333))<.0001&&(wake||!guardState.interrupted()||escapeBreak)&&!guardState.blocking()&&
         (isCreative()||free||pay(epic::skills::price(cost,before,preciseHealth(*this),hostTraits)))){
       if(wake){
        guardState.stagger=playerStun.remaining=pendingStagger=0;
        bodyRecovery={};escapeBreak=false;
       }
       if(escapeBreak)guardState.broken=guardState.stagger=0;
       if(!isCreative()&&(free||escapeBreak)){
        escapeSkill.spend();
        localAudio.fetch_or(1u<<25);
        logger().info("EPIC_SKILL emergency_escape free={} break={}",free,escapeBreak);
       }
       if(cancel){
        contact.reset();pull={};thunder=false;strikeLayer=false;
        previewClock.clear();renderMailbox.clear();
        if(mobDiagnostics)logger().info("EPIC_CANCEL dodge weapon={} ordinary={}",item,ordinaryCancel);
       }
       if(dodge.active())logger().info("EPIC_STEP_CHAIN tick={} stamina={}",dodge.motion.hostAge,guardState.stamina);
       // A paid Step may replace another Step during its recovery.
       // Drop the previous displacement and passive refund only on success.
       dodge={};
       if(auto box=actorBounds(*this))dodge.indicator.begin(pose->feet,*box);
       dodge.quick=quick;dodge.lateral=wake||(quick&&request.direction.side);
       duration+=epic::dodge::link;
       dodge.backward=request.direction.backward;
       dodge.modelYaw=float(pose->yawDegrees+request.direction.modelOffset(dodge.lateral));
       dodge.motion={id,{},0,pose->yawDegrees+request.direction.offset,1.,pose->feet,*index,1.,duration};
       dash={};
       if(slot&&(!quick||cancel))slot->state.clear();
       rollClip=path;
       logger().info("EPIC_ROLL {} offset={} stamina={}",path,request.direction.offset,guardState.stamina);
      }
     }
    }
    if(parkourRequests.waiting()){
     bool allowed=enabled&&activeWorld()&&hostSwordEnabled&&guardAvailable&&inputActive&&battle&&pose&&
      poses&&resourcePlayback&&jointplay::ready&&swordPoses&&rollAllowed(*this)&&isOnGround()&&
      !isSneaking()&&!isCrawling()&&!getItemUseDuration()&&!guardHeld&&!guardState.blocking()&&!guardState.interrupted()&&
      !starting&&!attacking&&!skillLocked&&!recallLock&&!whirl.holding&&!playerStun.down()&&!mover.state.busy()&&
      !mover.input.press&&!mover.input.held&&!dodge.active()&&!dash.locked()&&!wheel::playback.active()&&
      !request.id.actor&&traitOwner==id.actor&&generation.load()==gen;
     auto parkour=parkourRequests.settle({id.actor,id.dimension,gen,nowMillis(),battle.load()},allowed,
       bindings[8].key.load(),parcoolSlot!=epic::skills::Id::none,isCreative(),guardState.stamina,
       epic::dodge::cost(40.,100.,false));
     if(!parkour.empty()){
      // Only the animation reserves the combat controller. ParCool owns
      // the movement and its seven protected ticks, including edge clipping.
      dodge.parkourTicks=parkour.ends_with("left")||parkour.ends_with("right")?8u:9u;
      rollClip=parkour;stopSprint=true;suppressSprint=true;
     }
    }
    attacking=attacking||dodge.active()||recallLock;
    auto selectedMover=learnedMover.load();
    auto& flight=mover.state;
    auto wasCharging=flight.holding;
    bool canMove=battle&&inputActive&&pose&&rollAllowed(*this)&&!attacking&&!starting&&!guardHeld&&!guardState.interrupted();
    auto boost=selectedMover==epic::skills::Id::phantom_ascent&&mover.input.jump?getEffect(8u):nullptr;
    movement=flight.tick(selectedMover,mover.input,isOnGround(),canMove,getRotation().x,
                         pose?pose->yawDegrees:0.,boost?.1*(1+boost->mAmplifier):0.,guardState,isCreative(),
                         hostTraits,preciseHealth(*this),pay,
                         selectedMover==epic::skills::Id::demolition_leap&&!wasCharging&&(mover.input.press||mover.input.held)
                          ?loadout(*this).weight:40.);
    mover.input.press=false;
    if(!inputActive)mover.input={};
    if(movement.launch||movement.jump){
     mover.pending=movement;mover.host=mover.client=true;
     if(movement.launch)dash={};
    }
    if(movement.launch||flight.holding)stopSprint=true;
    if(!movement.clip.empty()){
     rollClip=movement.clip;
     logger().info("EPIC_MOVER {} ticks={} stamina={}",rollClip,flight.charge,guardState.stamina);
    }
    if(wasCharging&&!flight.holding&&!movement.launch){viewTransition="release";activeMotion="refresh";}
    if(parkourFlips.waiting()){
     bool allowed=canMove&&enabled&&activeWorld()&&hostSwordEnabled&&guardAvailable&&poses&&
       resourcePlayback&&jointplay::ready&&swordPoses&&!flight.busy()&&!movement.launch&&!movement.jump&&
       rollClip.empty()&&!whirl.holding&&!playerStun.down()&&!dash.locked()&&!wheel::playback.active()&&
       !getItemUseDuration()&&generation.load()==gen&&traitOwner==id.actor;
     auto flip=parkourFlips.take({id.actor,id.dimension,gen,nowMillis(),battle.load()},allowed);
     if(!flip.empty()){
      rollClip=flip;parkourFlip=true;
      flight.startTrick();
     }
    }
    if(starting||dodge.active()){flight.animation=0;flight.trick=false;}
    attacking=attacking||flight.holding||flight.animation;
    if(family==gear::Family::UCHIGATANA&&battle&&isAlive()&&!isSpectator()&&!getVehicle()){
     sheathing=katana.tick(starting||!rollClip.empty()||guardHeld,attacking||getItemUseDuration()>0||!inputActive);
    }else katana.resetPassive();
    auto style=gear::style(family,gear::classify(getOffhandSlot().getTypeName()),{.sheathed=katana.sheathed(),.ochs=stance.active()});
    auto block=guardHeld&&p&&!starting&&!skillLocked&&!getVehicle()?epic::guard::pose(family,gear::classify(getOffhandSlot().getTypeName())):std::string_view{};
    if(!block.empty()&&attacking&&ordinaryCancel&&!guardState.interrupted()&&!dodge.active()&&!recallLock&&
       !flight.holding&&!flight.animation&&slot->state.recovering(id,item)){
     slot->state.clear();dash={};attacking=false;strikeLayer=false;
     previewClock.clear();renderMailbox.clear();
     if(mobDiagnostics)logger().info("EPIC_CANCEL guard weapon={}",item);
    }
    if(attacking)block={};
    hitTicks=guardState.stagger?pendingStagger:0;pendingStagger=0;
    if((hitTicks||(!rollClip.empty()&&!parkourFlip&&!rollClip.starts_with("parcool.epic.")))&&!adrenaline.remaining)guardState.sinceSpend=0;
    bool inaction=(slot&&slot->state.playing())||dodge.active()||recallLock||
                  flight.inaction()||whirl.holding;
    // Match State::tick before it decrements stagger and broken timers.
    bool const observedInaction=inaction||guardState.interrupted();
    guardState.tick(block,learnedGuard.load(),inaction);
    if(guardState.blocking()){stopSprint=true;suppressSprint=true;}
    auto now=nowMillis();
    previousStamina=hudGeneration==gen&&now-hudTime<200?hudFrame.stamina:float(guardState.stamina);
    hudFrame={float(guardState.stamina),float(stance.charge),stance.remaining,wielding,isCreative(),
              p&&battle&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&
              (isCreative()||stance.active()||stance.charge>=40||alternative(stance.capacity).allowed)};
    hudFrame.maximum=float(guardState.maximum);
    if(traitOwner==id.actor&&gen==generation.load()&&!isSpectator()){
     parcoolView.observeHost({{id.actor,id.dimension,gen,now,battle.load()},observedInaction,hudFrame.creative,
        parcoolDodge(parcoolSlot),parcoolDodge(learnedDodge.load()),guardState.stamina,guardState.maximum,
        epic::dodge::cost(40.,100.,false)});
    }else resetParkour();
    if(item=="epicfight:glove"||epic::arsenal::dualSword(item,gear::classify(getOffhandSlot().getTypeName()))){
     hudFrame.flurry=item=="epicfight:glove";hudFrame.dance=!hudFrame.flurry;
     hudFrame.charge=float(hudFrame.flurry?gloveCharge.charge:danceCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&
      (hudFrame.flurry?ready(gloveCharge):ready(danceCharge));
    }
    if(family==gear::Family::UCHIGATANA){
     hudFrame.batto=true;hudFrame.charge=float(katana.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(katana);
    }
    if((family==gear::Family::SPEAR&&style==gear::Style::TWO_HAND)||tridentPower(getCarriedItem())==epic::innate::TridentSkill::spire){
     hudFrame.spire=true;hudFrame.charge=float(spireCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(spireCharge);
    }
    if(family==gear::Family::SPEAR&&style==gear::Style::ONE_HAND){
     hudFrame.heart=true;hudFrame.charge=float(heartCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(heartCharge);
    }
    if(family==gear::Family::TACHI){
     hudFrame.tempo=true;hudFrame.charge=float(tempoCharge.charge);hudFrame.stacks=tempoCharge.stacks;
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!dodge.active()&&
                        strikeLayer&&slot&&slot->state.canTempo(id,item)&&ready(tempoCharge);
    }
    if(family==gear::Family::LONGSWORD&&style==gear::Style::ONE_HAND){
     hudFrame.sharp=true;hudFrame.charge=float(sharpCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(sharpCharge);
    }
    if(family==gear::Family::DAGGER&&style==gear::Style::TWO_HAND){
     hudFrame.rush=true;hudFrame.stacks=bladeCharge.stacks;hudFrame.charge=float(bladeCharge.charge);
     hudFrame.warning=rushNotice?rushWarning:0;
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!dodge.active()&&
                         (!slot||slot->state.bladeReady(id,item))&&ready(bladeCharge);
    }
    if(family==gear::Family::DAGGER&&style==gear::Style::ONE_HAND){
     hudFrame.dagger=true;hudFrame.charge=float(eviscerate.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(eviscerate);
    }
    if(tridentPower(getCarriedItem())==epic::innate::TridentSkill::allegiance||
       (recall.inFlight&&getCarriedItem().isNull())){
     hudFrame.allegiance=true;hudFrame.charge=float(loyaltyCharge.charge);
     hudFrame.executable=recall.outbound&&canRecall&&!starting;
    }else if(!recall.inFlight&&getItemUseDuration()==0&&!getCarriedItem().isNull())loyaltyCharge={};
    if(riptide(getCarriedItem())){
     hudFrame.tidal=true;hudFrame.charge=float(tidalCharge.charge);
     hudFrame.executable=p&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(tidalCharge);
    }
    if(channeling(getCarriedItem())){
     hudFrame.lightning=true;hudFrame.charge=float(lightningCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(lightningCharge);
    }
    if(family==gear::Family::AXE){
     hudFrame.axe=true;hudFrame.charge=float(axeCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(axeCharge);
    }
    if(epic::arsenal::singleSword(item,gear::classify(getOffhandSlot().getTypeName()))){
     hudFrame.sword=true;hudFrame.charge=float(edgeCharge.charge);
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(edgeCharge);
    }
    if(family==gear::Family::GREATSWORD){
     hudFrame.greatsword=true;hudFrame.charge=float(whirl.charge);
     hudFrame.charging=whirl.holding;hudFrame.held=whirl.held;
     hudFrame.executable=p&&isOnGround()&&!getVehicle()&&!guardHeld&&!guardState.interrupted()&&!attacking&&!starting&&ready(whirl);
    }
    hudFrame.counterTime=revelation.active;
    if(revelation.focus){
     if(auto* target=getLevel().getRuntimeEntity(::ActorRuntimeID{revelation.focus},false)){
      hudFrame.counterTarget=revelation.focus;
      hudFrame.counterNeeded=revelation.needed(target->getTypeName());
     }
    }
    hudFrame.enduranceTime=enduranceShield.duration?enduranceShield.duration:enduranceShield.remaining;
    hudFrame.layers=adaptation.stacks;
    hudFrame.element=unsigned(adaptation.type);
    hudFrame.escapeCooldown=escapeSkill.remaining;
    hudFrame.boneStacks=fractures.stacks;
    hudFrame.marked=revenge.mark!=0;
    hudFrame.vengeance=revenge.remaining;
    hudFrame.hyperCooldown=vitality.remaining;
    hudFrame.leaping=flight.holding;
    hudFrame.leapAmount=flight.amount;
    hudGeneration=gen;hudTime=now;
    bool guarding=poses&&(guardState.blocking()||guardState.broken);
    if(guardView&&(!guarding||!arms)){
     if(!starting)viewTransition="release";
     guardView=false;
    }
    // The last displacement from the attack can arrive a tick after
    // recovery. Only deliberate movement should cancel the remaining pose.
    bool tail=slot&&movementEnabled&&activeMotion.empty()&&slot->state.showFollowThrough(false,guarding);
    locomotion.tick(id,pose?pose->feet.x:0,pose?pose->feet.z:0,movementEnabled,!stopSprint&&isSprinting(),false,
                    attacking||wasRecovering,tail,walkRequested.load(),isSneaking(),dodge.active(),
                    hitTicks!=0||(bodyRecovery.recoil&&bodyRecovery.remaining!=0));
    bool finishing=tail&&!locomotion.moving();
    // Release both controllers explicitly. Never leave a held frame
    // visible on unequip, disabled poses or an interrupted airborne cut.
    if(starting)strikeLayer=true;
    else if(strikeLayer&&(!rollClip.empty()||stance.ready||(!attacking&&!finishing))){
     strikeLayer=false;
     if(rollClip.empty()&&viewTransition.empty()&&!guarding)viewTransition="release";
     if(activeMotion.empty())activeMotion="refresh";
    }
    auto choice=wheel::request.exchange(-1);
    auto velocity=getPosDelta();
    bool interrupted=wheel::interrupted.exchange(false);
    bool canEmote=!interrupted&&(choice>=0||wheel::playback.active())&&wheel::available&&inputActive&&poses&&pose&&
      velocity.x*velocity.x+velocity.z*velocity.z<.0001f&&isAlive()&&!isSleeping()&&!isSpectator()&&
      isOnGround()&&!isSwimming()&&!isGliding()&&!isDancing()&&!isCrawling()&&!getVehicle()&&
      !walkRequested&&!locomotion.moving()&&!isSprinting()&&!getItemUseDuration()&&!guarding&&
      !guardState.interrupted()&&!attacking&&!starting&&!finishing&&!stance.ready&&!katana.remaining&&
      !whirl.holding&&rollClip.empty()&&!dodge.active()&&!mover.state.busy()&&!hitTicks;
    auto emote=wheel::playback.advance(canEmote,choice,id.actor);
    if(!movementEnabled||starting||attacking||finishing||!rollClip.empty()||guarding||stance.ready||katana.remaining)
     rangedPose={};
    if(starting||!rollClip.empty()||guarding)stance.ready=0;
    auto recovery=bodyRecovery.next(movementEnabled&&!starting&&rollClip.empty()&&!attacking&&!guarding,
                                    getVehicle()!=nullptr,landedTidal,hitTicks,playerStun.heavy,playerStun.down());
    if(!recovery.empty()){
     if(recovery!=activeMotion||landedTidal||hitTicks){transition=recovery;activeMotion=recovery;}
    }
    else if(!rollClip.empty())activeMotion="refresh";
    else if(starting||stance.ready||katana.remaining)activeMotion={};
    else if(!attacking&&!finishing){
     auto name=guarding?guardState.clip():movementEnabled?livingTrack(*this,family,style,locomotion.moving()):std::string{};
     if(whirl.holding&&movementEnabled)name=locomotion.moving()?"skill.steel_whirlwind_charging.walk":"skill.steel_whirlwind_charging";
     if(guarding){
      auto clip=name;
      // Articulated players sample their gait independently of the guard.
      if(!jointplay::ready&&!guardState.reaction&&locomotion.moving())name+=".walk";
      if(arms&&(!guardView||(clip!=activeMotion&&clip+".walk"!=activeMotion))){viewTransition=clip;guardView=true;}
     }
     if(!emote.empty())name=emote;
     if(name!=activeMotion||(!emote.empty()&&choice>=0)){transition=name.empty()?"release":name;activeMotion=name;}
    }
   }
  }
  if(enabled&&gen==generation.load()){
   if(pull.count&&battle&&p){
    // Animations.lambda$build$359 places each victim 30% of the way
    // from a point one block ahead back to its original position.
    auto yaw=p->yawDegrees*std::numbers::pi/180.;
    auto anchor=getFeetPos()+::Vec3(float(-std::sin(yaw)),0.f,float(std::cos(yaw)));
    unsigned moved=0;
    for(auto victim:std::span(pull.victims).first(pull.count)){
     auto* mob=getLevel().getRuntimeEntity(::ActorRuntimeID{victim},false);
     if(!mob||mob->isPlayer()||!mob->isAlive()||mob->getDimensionId()!=getDimensionId()||
        !canAttack(*mob)||!canSee(mob->getHeadPos(),::ShapeType::Collision))continue;
     auto offset=anchor-mob->getFeetPos();
     if(!(offset.x*offset.x+offset.y*offset.y+offset.z*offset.z<=36.f))continue;
     mob->move(offset*.7f);++moved;
    }
    logger().info("EPIC_SPIRE hit={} moved={}",pull.count,moved);
   }
   if(stopSprint&&isSprinting())setSprinting(false);
   if(landedTidal&&battle){
    logger().info("EPIC_TSUNAMI_LANDING ticks={}",epic::movement::TidalLanding::recoveryTicks);
   }
   else if(hitTicks&&battle){
    if(getVehicle()){
     logger().info("EPIC_MOUNT_HIT ticks={}",hitTicks);
    }
    else if(transition=="biped/combat/player_knockdown")
     logger().info("EPIC_PLAYER_DOWN ticks={}",hitTicks);
    else if(transition=="biped/combat/player_hit_long")
     logger().info("EPIC_PLAYER_LONG_HIT ticks={}",hitTicks);
    else if(transition=="biped/combat/player_hit")
     logger().info("EPIC_PLAYER_HIT ticks={}",hitTicks);
    else if(isAlive()&&playerStun.down())playReaction(*this,*this,"biped/combat/knockdown",.08f);
    else if(isAlive()&&playerStun.heavy)playReaction(*this,*this,"biped/combat/hit_long",.08f);
    else if(isAlive())playReaction(*this,*this,"biped/combat/hit_short",.05f,hitTicks);
   }
   if(sheathing&&battle){
    playTrack(*this,"biped/living/uchigatana_scrap",true);
    logger().info("EPIC_SHEATH ready");
   }
   if(enterStance&&battle)playTrack(*this,"biped/living/liechtenauer_ready",true);
   if(!viewTransition.empty())playTrack(*this,viewTransition,false,1.,true);
   if(!gripTransition.empty())playTrack(*this,gripTransition);
   if(!armTransition.empty())playTrack(*this,armTransition);
   if(bladeSound&&battle)playSwordSound(*this,"epicfight.sword.blade");
   if(sheathSound&&battle)playSwordSound(*this,"epicfight.sword.sheath");
   if(whoosh&&battle)try{
    bool master=traitsOf(*this).has(epic::skills::Id::swordmaster);
    playSwordSound(*this,gear::swingSound(gear::classify(getCarriedItem().getTypeName()),sharpSound,master));}
    catch(...){logger().warn("Swing sound unavailable");}
   if((recall.calling||recall.caught)&&battle){
    auto path=recall.caught?"biped/skill/everlasting_allegiance_catch":"biped/skill/everlasting_allegiance_call";
    playTrack(*this,path,true);
    if(arms)playTrack(*this,path,true,1.,true);
   }else if(!rollClip.empty()&&battle){
    playTrack(*this,rollClip,true);
    if(arms&&!rollClip.starts_with("parcool.epic."))playTrack(*this,rollClip,true,1.,true);
    if(rollClip.starts_with("biped/skill/step_")){
     auto& region=getDimension().getBlockSourceFromMainChunkSource();
     auto pos=getFeetBlockPos();--pos.y;
     playSound(region,::SharedTypes::Legacy::LevelSoundEvent::Hit,getFeetPos(),int(region.getBlock(pos).mNetworkId));
    }else if(movement.launch){
     if(movement.velocity.addHorizontal)playSwordSound(*this,"epicfight.sword.tumble");
     else{
      playSwordSound(*this,"epicfight.sword.rocket_jump");
      playSwordSound(*this,"epicfight.sword.entity_move");
     }
     static const HashedString effect("epicfight:air_burst"),size("variable.ef_burst");
     auto& vars=*mMolangVariables;
     vars.setMolangVariable(size,::MolangScriptArg(movement.velocity.addHorizontal?2.f:movement.amount*.1f));
     getLevel().addParticleEffect(effect,getFeetPos()+::Vec3(0.f,movement.velocity.addHorizontal?.9f:.05f,0.f),vars);
    }else if(!parkourFlip&&movement.clip.empty()&&!rollClip.starts_with("parcool.epic."))playSwordSound(*this,"epicfight.skill.roll");
   }else if(starting&&battle){
    try{
     auto path=epic::arsenal::phases[*starting].clip;
     playTrack(*this,path,true,rate,false,quick);
     if(arms)playTrack(*this,path,true,rate,true,quick);
    }catch(...){logger().warn("Sword animation dispatch failed");}
   }else if(!transition.empty())playTrack(*this,transition);
  }
  if(localEffects){
   retireBolts(*this,gen);
   tickUndead(*this,id,gen);
   dragonfight::tick(*this,gen);
   witherfight::tick(*this,gen);
  }
  if(fractureRadius>0&&battle&&gen==generation)groundImpact(*this,fracturePoint,fractureRadius,simpleFracture);
  if(thunder&&battle&&gen==generation)summonThunder(*this,selectedTarget.load());
  if(!contact)return;
  bool executing=contact->clip==epic::arsenal::execute;
  bool grabbing=contact->clip==epic::arsenal::grab;
  epic::sweep::Samples samples;
  if(!executing){
   std::lock_guard lock(previewMutex);
   auto clip=contact->clip;
   if(!swordPoses||gen!=generation.load()||clip>=epic::arsenal::phases.size())return;
   auto index=swordPoses->catalog.find(epic::arsenal::phases[clip].clip);
   if(!index)return;
   if(!epic::targetedsword::sample(*contact,swordPoses->rig,swordPoses->catalog.entries()[*index].pose,
      swordPoses->toolIndex,collisionPoseScratch,samples))return;
  }
  auto eligible=[&](::Actor* a){
   if(!epic::targetedsword::validVictim<::Actor>(this,a))return false;
   auto box=actorBounds(*a);
   if(!box||!canAttack(*a)||!canSee(a->getHeadPos(),::ShapeType::Collision))return false;
   if(grabbing||executing){
    if(std::uint64_t(a->getRuntimeID().rawID)!=contact->target||!epic::rush::biped(a->getTypeName()))return false;
    if(executing){
     auto delta=box->center-contact->after.feet;
     return epic::collision::dot(delta,delta)<=9.;
    }
   }
   return epic::targetedsword::overlaps(samples,*box);
  };
  if(grabbing){
   auto* victim=getLevel().getRuntimeEntity(::ActorRuntimeID{contact->target},false);
   bool caught=eligible(victim);
   if(victim)if(auto box=actorBounds(*victim)){
    auto before=box->center-contact->before.feet,after=box->center-contact->after.feet;
    logger().info("EPIC_RUSH_CHECK interval={} distance={} to={} dy={} overlap={} visible={} allowed={}",
     contact->interval,std::hypot(before.x,before.z),std::hypot(after.x,after.z),after.y,
     epic::targetedsword::overlaps(samples,*box),canSee(victim->getHeadPos(),::ShapeType::Collision),canAttack(*victim));
   }
   {
    std::lock_guard lock(previewMutex);
    auto* slot=hostSlot(id,false);
    if(!slot||gen!=generation.load()||!slot->state.resolveGrab(*contact,caught))return;
   }
   if(caught){
    *victim->mBuiltInComponents->mStateVectorComponent->mPosDelta=::Vec3(0.f,0.f,0.f);
    auto delta=getFeetPos()-victim->getFeetPos();
    float yaw=float(std::atan2(-delta.x,delta.z)*180./std::numbers::pi);
    victim->setYHeadRot(yaw);
    if(victim->hasCategory(ActorCategory::Mob))static_cast<::Mob*>(victim)->setYBodyRotation(yaw);
    reactions.victims[contact->target].knocked=false;
    reactions.victims[contact->target].remaining=30;
    reactions.victims[contact->target].moveBlocked=false;
    bool hold=victim->hasCategory(ActorCategory::Mob)&&undead.controls(*static_cast<::Mob*>(victim),true);
    if(hold){auto& motion=undead.nearby[contact->target];motion.cancel();motion.owned=true;}
    playReaction(*this,*victim,"biped/interact/blade_rush_hit",.1f,30,hold);
   }
   logger().info("EPIC_RUSH_GRAB target={} caught={}",contact->target,caught);
   return;
  }
  bool finisher=contact->clip==epic::arsenal::cut;
  bool spinning=contact->clip==epic::arsenal::spin;
  bool drawing=epic::arsenal::draw(contact->clip);
  bool hooking=contact->clip==epic::arsenal::spire;
  bool piercing=contact->clip==epic::arsenal::heart;
  bool punching=contact->clip==epic::arsenal::flurry;
  bool dancing=contact->clip==epic::arsenal::dance;
  unsigned counted=0;
  auto applyContact=[&](std::uint64_t victimId){
   auto* target=getLevel().getRuntimeEntity(::ActorRuntimeID{victimId},false);
   if(!eligible(target)){trace(Trace::hostMiss,"Target outside blade or unavailable");return;}
   bool groundedVictim=reactions.down(victimId);
   epic::targetedsword::ThrustHit thrust;
   {
    std::lock_guard lock(previewMutex);
    auto* slot=hostSlot(id,false);if(!slot||!swordPoses||!enabled||!battle||!hostSwordEnabled||gen!=generation.load())return;
    if(!slot->state.claim(*contact,victimId,thrust))return;
    if(groundedVictim&&!executing&&!epic::stun::finisher(epic::arsenal::phases[contact->clip].clip)){
     if(slot->state.resolve(*contact,victimId,true))++counted;
     logger().info("EPIC_KNOCKDOWN_BLOCK id={} clip={} counted={}",victimId,contact->clip,counted);
     return;
    }
    if(finisher)thrust=slot->thrust;
    slot->thrust={};
   }
   if(!hostEligible(*this)||!target->isAlive()||!enabled.load()||!battle.load()||!hostSwordEnabled.load()||gen!=generation.load())return;
   struct Replay{
    epic::targetedsword::ReplayGate gate;
    epic::targetedsword::ReplayGate* previous;
    Replay(Player* attacker,::Actor* target):gate(attacker,target),previous(hostReplay){hostReplay=&gate;}
    ~Replay(){hostReplay=previous;}
   } replay(static_cast<Player*>(this),target);
   struct Bonus{
    Mob const* previousAttacker=dashAttacker;
    Actor const* previousTarget=dashTarget;
    float previousScale=attackScale,previousDamage=measuredDamage,previousExtra=extraDamage;
    int previousNegation=negationPercent;
    bool previousArmor=armorApplied;
    StrikeHand previousHand=strikeHand;
    Bonus(Mob* actor,Actor* victim,std::string_view path,unsigned phase){
     auto main=actor->getCarriedItem().getTypeName();
     auto off=actor->getOffhandSlot().getTypeName();
     strikeHand=!epic::armor::leftStrike(path,phase)?StrikeHand::main:
       epic::armor::pairedWeapon(main,off)?StrikeHand::off:StrikeHand::empty;
     attackScale=(path.starts_with("biped/skill/battojutsu")||path=="biped/combat/uchigatana_sheath_auto"||
                  path=="biped/combat/uchigatana_sheath_dash")?2.f:
                 path=="biped/skill/grasping_spire_second"?float(epic::innate::Spire::damage):
                 path=="biped/skill/relentless_combo"?float(epic::innate::Relentless::damage):
                 path.starts_with("biped/skill/rushing_tempo")?float(epic::innate::RushingTempo::damage):
                 path=="biped/skill/sharp_stab"?float(epic::innate::SharpStab::damage):
                 path=="biped/skill/the_guillotine"?2.5f:path=="biped/skill/sweeping_edge"?2.f:
                 path.ends_with("_dash")?1.1f:path.ends_with("_airslash")?1.5f:1.f;
     measuredDamage=0.f;armorApplied=false;
     negationPercent=epic::armor::negation(strikeHand==StrikeHand::main?main:
                      strikeHand==StrikeHand::off?off:std::string{},off=="minecraft:shield",path);
     extraDamage=path=="biped/skill/eviscerate_second"?
      float(epic::innate::Eviscerate::bonus(actor->getCarriedItem().getTypeName(),victim->getMaxHealth(),preciseHealth(*victim))):0.f;
     dashAttacker=actor;dashTarget=victim;
    }
    ~Bonus(){strikeHand=previousHand;negationPercent=previousNegation;armorApplied=previousArmor;extraDamage=previousExtra;measuredDamage=previousDamage;attackScale=previousScale;dashAttacker=previousAttacker;dashTarget=previousTarget;}
   } bonus(this,target,epic::arsenal::phases[contact->clip].clip,contact->phase);
   // EntityEvents uses Integer.MAX_VALUE for an unresisted execution.
   // Apply it only inside this victim's validated replay and armor scope.
   if(executing){negationPercent=100;extraDamage=2147483647.f;}
   bool counter=epic::arsenal::revelation(contact->clip);
   if(counter){attackScale=0;extraDamage=2.f;negationPercent=0;}
   auto traits=traitsOf(*this);
   bool bones=traits.has(epic::skills::Id::bonebreaker);
   if(bones)fractures.begin(contact->serial,contact->phase);
   float scale=(bones?fractures.scale(victimId):1.f)*
               (traits.has(epic::skills::Id::vengeance)?revenge.scale(victimId):1.f);
   if(!executing&&!counter){attackScale*=scale;extraDamage*=scale;}
   auto hp=preciseHealth(*target);
   auto hitBounds=actorBounds(*target);
   bool stab=contact->clip==epic::arsenal::stab;
   bool hold=drawing||stab||punching||hooking||piercing||epic::arsenal::rushing(contact->clip);
   auto const& strikingItem=strikeHand==StrikeHand::main?getCarriedItem():getOffhandSlot();
   auto effect=epic::impact::select(strikeHand==StrikeHand::empty?std::string_view{}:std::string_view(strikingItem.getTypeName()),
                                    epic::arsenal::phases[contact->clip].clip);
   int knockback=strikeHand!=StrikeHand::empty&&strikingItem.isEnchanted()?
     ::EnchantUtils::getEnchantLevel(::Enchant::Type::Knockback,strikingItem):0;
   auto impact=epic::stun::impact(strikeHand==StrikeHand::empty?std::string_view{}:std::string_view(strikingItem.getTypeName()),
                                   getOffhandSlot().getTypeName()=="minecraft:shield",knockback);
   if(dragonfight::playerContact(*target,epic::stun::strike(contact->clip,impact).impact)){
    std::lock_guard lock(previewMutex);
    auto* slot=hostSlot(id,false);
    if(!slot||!slot->state.resolve(*contact,victimId,true))return;
    ++counted;
    return;
   }
   int cooldown=target->mInvulnerableTime;
   bool chained=executing||((spinning||punching||dancing||piercing||finisher)&&thrust.matches(victimId,target->mLastHurtTimestamp,cooldown));
   auto targetUnique=target->getOrCreateUniqueID();
   auto findVictim=[&]{return getLevel().getRuntimeEntity(::ActorRuntimeID{victimId},false);};
   auto originalVictim=[&](::Actor* observed){
    return epic::targetedsword::originalActor(target,observed,targetUnique,[](auto& actor){return actor.getOrCreateUniqueID();});
   };
   auto result=[&]{
    // Forge PlayerPatch.attack clears fall distance for the strike so
    // an animated leap cannot add a second, vanilla critical multiplier.
    auto fall=getFallDistance();
    auto restore=[&]{
     if(fall>0.f)setFallDistance(fall);
    };
    struct Restore { decltype(restore)& fn; ~Restore(){fn();} } guard{restore};
    if(fall>0.f)setFallDistance(0.f);
    InnateContact innate(!counter&&contact->clip!=epic::arsenal::slam&&epic::arsenal::phases[contact->clip].clip.starts_with("biped/skill/")?target:nullptr);
    return epic::targetedsword::attackContact(*target,
     [&]{return originalVictim(findVictim());},
     [&]{return static_cast<Player&>(*this).attack(*target,::SharedTypes::Legacy::ActorDamageCause::EntityAttack);});
   }();
   // A rejected damage request does not spend a strike. Effects-only
   // and absorbed hits still count even when health stays unchanged.
   bool counts=countsAsStrike(result);
   {
    std::lock_guard lock(previewMutex);
    auto* slot=hostSlot(id,false);
    if(!slot||!slot->state.resolve(*contact,victimId,counts))return;
    if(result&&id==localIdentity)guardState.dealtDamage();
   }
   if(counts)++counted;
   if(!executing&&result&&hitBounds){
    impacts::submit({effect.particle,*hitBounds,contact->after.yawDegrees,id.actor,id.dimension,gen,nowMillis(),effect.bluntSound,effect.criticals});
   }
   auto* observed=findVictim();
   auto* after=originalVictim(observed);
   // A reused runtime ID is not evidence of a kill or health loss.
   auto remaining=after?std::max(0.,double(preciseHealth(*after))):observed?hp:0.;
   if(result&&remaining<hp){
    if(bones)fractures.hit(victimId);
    if(revenge.mark==victimId)revenge.age=0;
   }
   // EntityEvents converts HOLD to a short stun without knockback.
   // LivingEntityPatch.applyStun also clears the victim's previous velocity.
   if(!groundedVictim&&!executing&&static_cast<bool>(result)&&after&&remaining>0.&&remaining<hp){
    auto applied=reactToHit(*this,*after,epic::stun::strike(contact->clip,impact));
    after=originalVictim(findVictim());
    if(!applied&&hold&&after)*after->mBuiltInComponents->mStateVectorComponent->mPosDelta=::Vec3(0.f,0.f,0.f);
   }
   if(epic::arsenal::bladeRush(contact->clip)&&static_cast<bool>(result)&&after&&remaining>0.&&hp>remaining){
    std::lock_guard lock(previewMutex);
    if(id==localIdentity&&gen==generation.load()){
     auto marks=instability.hit(victimId,after->getTypeName());
     logger().info("EPIC_RUSH_MARK target={} count={}",victimId,marks);
    }
   }
   if(stab||finisher)logger().info("EPIC_THRUST stage={} cooldown={} chained={} damage={}",stab?1:2,cooldown,chained,measuredDamage);
   if(static_cast<bool>(result)&&contact->family==gear::Family::DAGGER&&hp>0){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle&&
       gear::classify(getOffhandSlot().getTypeName())!=gear::Family::DAGGER){
     if(contact->clip==epic::arsenal::stab){
      if(auto* slot=hostSlot(id,false);slot&&after&&remaining>0.&&slot->state.stabHit(*contact,victimId)){
       slot->thrust={victimId,after->mLastHurtTimestamp};
      }
     }else if(!finisher)eviscerate.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
     logger().info("EPIC_INNATE_HIT Eviscerate charge={} bonus={}",eviscerate.charge,extraDamage);
    }
   }
   if(static_cast<bool>(result)&&hp>remaining&&
      (contact->family==gear::Family::FIST||contact->family==gear::Family::SWORD)){
    std::lock_guard lock(previewMutex);
    if(id==localIdentity&&gen==generation.load()&&battle){
     if(punching||dancing){
      if(auto slot=hostSlot(id,false);slot&&after)slot->state.record(*contact,victimId,after->mLastHurtTimestamp);
     }else if(contact->clip!=epic::arsenal::edge){
      auto amount=remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage));
      auto item=getCarriedItem().getTypeName();
      auto off=gear::classify(getOffhandSlot().getTypeName());
      if(item=="epicfight:glove")gloveCharge.credit(amount);
      else if(epic::arsenal::dualSword(item,off))danceCharge.credit(amount);
      else if(epic::arsenal::singleSword(item,off))edgeCharge.credit(amount);
     }
    }
   }
   bool tridentSpire=contact->family==gear::Family::TRIDENT&&tridentPower(getCarriedItem())==epic::innate::TridentSkill::spire;
   if(static_cast<bool>(result)&&(contact->family==gear::Family::SPEAR||tridentSpire)&&hp>0){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle){
     if(hooking||piercing){
      if(auto slot=hostSlot(id,false);slot&&after)slot->state.record(*contact,victimId,after->mLastHurtTimestamp);
      if(piercing)logger().info("EPIC_HEART phase={} chained={} hpBefore={} hpAfter={}",contact->phase+1,chained,hp,remaining);
     }else if(!tridentSpire&&gear::classify(getOffhandSlot().getTypeName())==gear::Family::SHIELD)
      heartCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
     else if(contact->clip!=epic::arsenal::spireFinish)
      spireCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
    }
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::DAGGER&&hp>0&&
      gear::classify(getOffhandSlot().getTypeName())==gear::Family::DAGGER&&!epic::arsenal::bladeRush(contact->clip)&&!executing){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle)
     bladeCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::UCHIGATANA&&hp>0&&!drawing){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle)
     katana.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::TACHI&&hp>0&&!epic::arsenal::rushing(contact->clip)){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle)
     tempoCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::TRIDENT&&hp>remaining&&
      tridentPower(getCarriedItem())==epic::innate::TridentSkill::allegiance){
    std::lock_guard lock(previewMutex);
    if(id==localIdentity&&gen==generation.load()&&battle)
     loyaltyCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::TRIDENT&&hp>remaining&&
      !epic::arsenal::tsunami(contact->clip)&&riptide(getCarriedItem())){
    std::lock_guard lock(previewMutex);
    if(id==localIdentity&&gen==generation.load()&&battle)
     tidalCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::TRIDENT&&hp>remaining&&
      contact->clip!=epic::arsenal::thunder&&channeling(getCarriedItem())){
    std::lock_guard lock(previewMutex);
    if(id==localIdentity&&gen==generation.load()&&battle)
     lightningCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::AXE&&hp>0&&contact->clip!=epic::arsenal::guillotine){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle)
     axeCharge.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::GREATSWORD&&hp>0){
    std::lock_guard lock(previewMutex);
    if(hp>remaining&&id==localIdentity&&gen==generation.load()&&battle){
     if(spinning){
      if(auto slot=hostSlot(id,false);slot&&after)slot->state.record(*contact,victimId,after->mLastHurtTimestamp);
      logger().info("EPIC_SPIN phase={} chained={} hpBefore={} hpAfter={}",contact->phase+1,chained,hp,remaining);
     }else whirl.credit(remaining>0?hp-remaining:std::max(double(hp),double(measuredDamage)));
    }
   }
   if(static_cast<bool>(result)&&contact->family==gear::Family::LONGSWORD&&hp>0){
    double lost=hp-remaining;
    std::lock_guard lock(previewMutex);
    if(lost>0&&id==localIdentity&&gen==generation.load()&&battle){
     // Only credit actual successful contacts. The damage hook supplies
     // an overkill estimate when Bedrock clamps remaining HP to zero.
     auto amount=remaining>0?lost:std::max(lost,double(measuredDamage));
     if(contact->clip!=epic::arsenal::sharp){
      if(gear::classify(getOffhandSlot().getTypeName())==gear::Family::SHIELD){
       sharpCharge.credit(amount);
       logger().info("EPIC_INNATE_HIT Sharp Stab amount={} charge={}",amount,sharpCharge.charge);
      }else{
       stance.contact(amount,hp,remaining==0.);
       logger().info("EPIC_INNATE_HIT Liechtenauer amount={} charge={} remaining={}",amount,stance.charge,stance.remaining);
      }
     }
    }
   }
   after=originalVictim(findVictim());
   logger().info("EPIC_HOST_SWORD_CONTACT clip={} tick={} nativeAttackAccepted={} hpBefore={} hpAfter={} hurtTicks={} restoredTicks={} victim={} result={} counted={} phase={} cap={}",
     contact->clip,contact->interval,static_cast<bool>(result),hp,after?remaining:-1,cooldown,after?int(after->mInvulnerableTime):-1,
     victimId,int(result.mType),counts,contact->phase,contact->limit);
  };
  if(executing){applyContact(contact->target);return;}
  auto targetId=contact->target;
  // Eviscerate follows its first victim. Only Blade Rush explicitly selects
  // HitEntityList.TARGET. Camera focus does not grant ordinary swings priority.
  if(finisher){if(targetId)applyContact(targetId);return;}
  if(targetId&&epic::arsenal::bladeRush(contact->clip)&&
     eligible(getLevel().getRuntimeEntity(::ActorRuntimeID{targetId},false))){
   applyContact(targetId);
   if(counted)return;
  }
  {
   auto area=epic::host::SwordCombat::bounds(samples.view());if(!area)return;
   auto vec=[](epic::collision::Vec v){return ::Vec3(float(v.x),float(v.y),float(v.z));};
   ::AABB bounds(vec(area->center-area->half),vec(area->center+area->half));
   auto nearby=getDimension().getBlockSourceFromMainChunkSource().fetchEntities(this,bounds,true,false);
   std::array<std::uint64_t,128> ids{};
   size_t n=0;
   // The aimed entity still has to overlap the blade and compete by distance.
   if(targetId)ids[n++]=targetId;
   for(auto entry:nearby){
    if(n==ids.size())break;
    if(!entry||!entry->hasRuntimeID()||!entry->hasCategory(::ActorCategory::Mob))continue;
    auto other=static_cast<std::uint64_t>(entry->getRuntimeID().rawID);
    if(other!=targetId)ids[n++]=other;
   }
   std::array<std::pair<double,std::uint64_t>,128> order{};
   size_t count=0;
   for(size_t i=0;i<n;++i){
    auto* a=getLevel().getRuntimeEntity(::ActorRuntimeID{ids[i]},false);
    if(eligible(a))if(auto box=actorBounds(*a)){
     auto offset=epic::targetedsword::sweepOffset(*box,contact->after.feet);
     auto dist=epic::collision::dot(offset,offset);
     if(std::isfinite(dist))order[count++]={dist,ids[i]};
    }
   }
   std::sort(order.begin(),order.begin()+count);
   for(size_t i=0;i<count&&counted<contact->limit;++i)applyContact(order[i].second);
  }
 }catch(...){}
}
// Confirmed by actual 26.60.13 SDK declarations in run 48100595423.
// Read-only by default; experimental calibrated writes are opt-in.
// Vec3[3] semantic order and target bind basis need live calibration.
// The controller may also be nested or layered.

// Registry contains static geometry topology even when animation pose entries
// have not resolved parent links. Access only within the engine callback;
// validate the registry index, unique names, count and every available edge.
static bool resolveParents(::SkeletalHierarchyIndex key,std::vector<::BoneOrientation> const& bones,epic::hierarchy::Parents& out){
 auto n=bones.size();if(!n||n>epic::hierarchy::maxBones)return false;
 auto index=static_cast<int>(key);if(index<0)return false;
 // The generated accessor is not exported in the pinned import library.
 // Resolve the exact declared function optionally; never require its import.
 using Registry=std::vector<std::unique_ptr<::SkeletalHierarchy>>;
 using Accessor=Registry& (*)();
 static auto accessor=reinterpret_cast<Accessor>(ll::memory::SymbolView{"?_globalSkeletalHierarchies@SkeletalHierarchy@@SAAEAV?$vector@V?$unique_ptr@VSkeletalHierarchy@@U?$default_delete@VSkeletalHierarchy@@@std@@@std@@V?$allocator@V?$unique_ptr@VSkeletalHierarchy@@U?$default_delete@VSkeletalHierarchy@@@std@@@std@@@2@@std@@XZ"}.resolve(true));
 if(!accessor)return false;
 auto const& all=accessor();
 if(static_cast<std::size_t>(index)>=all.size())return false;
 auto const& entry=all[static_cast<std::size_t>(index)];
 if(!entry||entry->mGlobalSkeletalHierarchyIndex!=key)return false;
 auto const& registry=*entry->mHierarchyBones;
 if(registry.size()!=n)return false;
 std::array<epic::hierarchy::Bone,epic::hierarchy::maxBones> r{},t{};
 for(std::size_t i=0;i<n;++i){
  auto const& b=bones[i];
  auto ph=static_cast<int>(b.mParentSkeletalHierarchyIndex);
  if(ph!=-1&&ph!=index)return false;
  r[i]={(*registry[i].mName).getString(),registry[i].mParentIndex};
  t[i]={(*b.mName).getString(),b.mParentBoneIndex};
 }
 return epic::hierarchy::resolve({r.data(),n},{t.data(),n},out);
}
// The stock local player can be resolved without the unavailable SDK
// accessor. Exact rest translations and topology are required; do not
// apply this fallback to mobs or non-stock geometry.
static bool resolvePlayerParents(::SkeletalHierarchyIndex key,std::vector<::BoneOrientation> const& bones,epic::hierarchy::Parents& out){
 if(resolveParents(key,bones,out))return true;
 // Already resolved engine parent indices can be used without the registry.
 // Never reinterpret -2 as a root or infer unknown resource-pack topology.
 if(!bones.empty()&&bones.size()<=epic::hierarchy::maxBones){
  std::array<epic::hierarchy::Bone,epic::hierarchy::maxBones> actual{};
  bool valid=true;auto hierarchy=static_cast<int>(key);
  for(std::size_t i=0;i<bones.size();++i){
   auto const& b=bones[i];auto ph=static_cast<int>(b.mParentSkeletalHierarchyIndex);
   if((ph!=-1&&ph!=hierarchy)||b.mParentBoneIndex< -1){valid=false;break;}
   actual[i]={(*b.mName).getString(),b.mParentBoneIndex};
  }
  if(valid&&epic::hierarchy::resolve({actual.data(),bones.size()},{actual.data(),bones.size()},out))return true;
 }
 if(bones.size()!=17&&bones.size()!=22&&bones.size()!=26)return false;
 std::array<epic::adapter::Bone,26> input{};
 auto hierarchy=static_cast<int>(key);
 for(std::size_t i=0;i<bones.size();++i){
  auto const& b=bones[i];auto ph=static_cast<int>(b.mParentSkeletalHierarchyIndex);
  if(ph!=-1&&ph!=hierarchy)return false;
  input[i].name=(*b.mName).getString();input[i].parent=b.mParentBoneIndex;
  std::memcpy(input[i].rest.data(),std::addressof(*b.mDefaultTransform),sizeof(input[i].rest));
 }
 return epic::stockpreview::stockParents({input.data(),bones.size()},out);
}
static void captureMob(::Actor const& actor,BoneMap const& dest){
 if(!mobCapture.load(std::memory_order_relaxed)||dest.empty())return;
 auto index=epic::mobcal::index(actor.getTypeName());
 if(!index)return;
 std::size_t total=0;
 for(auto const& [key,bones]:dest){(void)key;total+=bones.size();}
 if(!total||total>128||dest.size()>8)return;
 std::unique_lock lock(mobMutex,std::try_to_lock);
 if(!lock.owns_lock()||!enabled.load()||!mobCapture.load())return;
 auto sample=mobBudget.take(*index,std::chrono::steady_clock::now());if(!sample)return;
 auto type=epic::mobcal::name(*index);
 logger().info("EPIC_MOB_BEGIN type={} sample={} hierarchies={} bones={}",type,*sample,dest.size(),total);
 for(auto const& [key,bones]:dest){
  auto hierarchy=static_cast<int>(key);
  epic::hierarchy::Parents parents{};
  bool resolved=resolveParents(key,bones,parents);
  logger().info("EPIC_MOB_HIERARCHY type={} sample={} hierarchy={} bones={}",type,*sample,hierarchy,bones.size());
  logger().info("EPIC_RIG_STATUS type={} sample={} hierarchy={} resolved={}",type,*sample,hierarchy,resolved);
  for(std::size_t i=0;i<bones.size();++i){
   auto const& b=bones[i];
   if(resolved)logger().info("EPIC_RIG_PARENT type={} sample={} hierarchy={} index={} name={} parent={}",type,*sample,hierarchy,i,(*b.mName).getString(),parents[i]);
   static_assert(sizeof(::BoneOrientationTransform)==9*sizeof(float));
   std::array<float,9> c{},r{};std::array<float,3> pivot{};
   std::memcpy(c.data(),std::addressof(*b.mTransform),sizeof(c));
   std::memcpy(r.data(),std::addressof(*b.mDefaultTransform),sizeof(r));
   static_assert(sizeof(::Vec3)==3*sizeof(float));
   std::memcpy(pivot.data(),std::addressof(*b.mPivot),sizeof(pivot));
   logger().info("EPIC_MOB_BONE type={} sample={} hierarchy={} index={} name={} parentHierarchy={} parent={} pivot=[{},{},{}] rawCurrent=[{},{},{};{},{},{};{},{},{}] rawRest=[{},{},{};{},{},{};{},{},{}]",
     type,*sample,hierarchy,i,(*b.mName).getString(),static_cast<int>(b.mParentSkeletalHierarchyIndex),b.mParentBoneIndex,
     pivot[0],pivot[1],pivot[2],c[0],c[1],c[2],c[3],c[4],c[5],c[6],c[7],c[8],
     r[0],r[1],r[2],r[3],r[4],r[5],r[6],r[7],r[8]);
  }
 }
 logger().info("EPIC_MOB_END type={} sample={}",type,*sample);
}
// Optional fallback for entities using skeletal clips without a controller.
// Capture only; do not apply any Epic Fight poses to mobs.
LL_TYPE_INSTANCE_HOOK(SkeletalPose,ll::memory::HookPriority::Normal,ActorSkeletalAnimationPlayer,&ActorSkeletalAnimationPlayer::$applyToPose,void,
 ::ApplyAnimationContext const& context,::RenderParams& params,BoneMap& dest,float weight){
 if(enabled&&params.mActor&&params.mActor->isLocalPlayer()&&activeWorld()){
  auto const& clip=getRawName().getString();
  if(clip.starts_with("animation.shield.")||clip.starts_with("animation.player.shield_block")||
     clip=="animation.player.first_person.shield_block"){
   bool blocked=clip.find("block")!=std::string::npos;
   if(shieldWrist&&battle){
    // Skipping wield alone leaves the stock mesh at the camera origin.
    // Only collapse the stock shield, never either efShield wrist mesh.
    if(clip.starts_with("animation.shield.")){
     for(auto& entry:dest)for(auto& bone:entry.second){
      if(bone.mName->getString()!="shield")continue;
      std::array<float,9> hidden{};
      static_assert(sizeof(::BoneOrientationTransform)==sizeof(hidden));
      std::memcpy(std::addressof(*bone.mTransform),hidden.data(),sizeof(hidden));
      reportShieldDraw("shield bone");
     }
    }
    return;
   }
   if(blocked&&!raisedHand)return;
  }
 }
 origin(context,params,dest,weight);
 if(enabled&&(!battle||!mobCombat||!poses||!undeadEnabled)&&weight>0&&params.mActor&&
    params.mActor->getTypeName()=="minecraft:enderman"&&context.shouldAnimateBones(params))
  moblink::stockEnderman(dest);
 if(enabled&&battle&&jointplay::ready&&weight>.99f&&params.mActor&&!params.mActor->isPlayer()&&
    params.mActor->hasRuntimeID()&&getRawName().getString().starts_with("animation.epicfight.")&&
    context.shouldAnimateBones(params))
  moblink::apply(params.mActor->getRuntimeID().rawID,getRawName().getString(),mAnimTime,dest);
 if(handContext)sampleHandProjection(params.mActor);
 if(enabled&&poses&&battle&&jointplay::ready&&weight>.99f&&params.mActor&&params.mActor->hasRuntimeID()&&
    params.mActor->getRuntimeID().rawID==jointplay::owner.load()&&params.mActor->isPlayer()&&
    context.shouldAnimateBones(params))
  jointplay::apply(getRawName().getString(),mFriendlyName->getString(),mAnimTime,dest,
                   static_cast<::Player&>(*params.mActor));
 if(replayHands::pass&&weight>0&&params.mActor)
  replayHands::pass->evaluated(params.mActor,dest,2);
 if(enabled&&weight>0&&ribbons::mobsActive()&&params.mActor&&params.mActor->hasRuntimeID()&&!params.mActor->isPlayer())
  ribbons::sampleMob(params.mActor->getRuntimeID().rawID,getRawName().getString(),mFriendlyName->getString(),mAnimTime);
 if(enabled&&ribbons::active()&&params.mActor&&params.mActor->hasRuntimeID()&&
    params.mActor->getRuntimeID().rawID==ribbons::actorId&&weight>0)
  ribbons::sample(getRawName().getString(),mFriendlyName->getString(),mAnimTime);
 if(controllerDepth||!enabled.load()||!mobCapture.load())return;
 try{
  auto* actor=params.mActor;
  if(actor&&actor->hasRuntimeID()&&actor->isAlive()&&std::isfinite(weight)&&weight>0)captureMob(*actor,dest);
 }catch(...){}
}

// Single pose writer shared by the legacy controller path and the new
// geometry consumer. A geometry call must return the exact vector owned
// by this actor's animation component. Never write a copied/attachable map.
static void applyCombatPose(::Actor* actor,BoneMap& dest,std::vector<::BoneOrientation>* only=nullptr){
 if(!battle||!poses.load()||!actor||!enabled.load(std::memory_order_acquire)||!actor->hasRuntimeID()||!actor->isAlive())return;
 try{
   epic::preview::Identity id{static_cast<std::uint64_t>(actor->getRuntimeID().rawID),static_cast<int>(actor->getDimensionId())};
   static thread_local epic::render::Frame frame;
   if(!renderMailbox.read(id,generation.load(),std::chrono::steady_clock::now(),frame))return;
   if(dest.empty())return;
   if(resourcePlayback&&battle&&hostSwordEnabled)return;
   // Combat-only rendering: verified stock-core rig, or explicit local profile.
   // Resolve -2 using registered topology; no partial mutation.
   {
    auto swordPoses=renderAssets.load(std::memory_order_acquire);
    if(swordPoses&&enabled.load()&&frame.generation==generation.load()&&(swordPoses->calibration||swordPoses->automatic)&&
       renderMailbox.read(id,frame.generation,std::chrono::steady_clock::now(),frame)){
      auto const& calibration=swordPoses->calibration;
      std::vector<::BoneOrientation>* match=nullptr;
      epic::hierarchy::Parents targetOrder{};
      std::optional<epic::adapter::Profile> automatic;
      epic::adapter::Profile const* cached=nullptr;
      static thread_local epic::stockpreview::ProfileCache profileCache;
      // A layered player exposes independent armor and skin vectors.
      // Validate each requested geometry against its exact measured layout.
      static thread_local epic::stockpreview::ProfileCache clothing,armor;
      for(auto& [key,bones]:dest){
       bool layer=only&&!calibration&&(bones.size()==22||bones.size()==26);
       if(only&&!calibration&&(only->size()==22||only->size()==26)&&only!=&bones)continue;
       if(bones.empty()||bones.size()>epic::hierarchy::maxBones||(calibration&&bones.size()!=calibration->bones.size()))continue;
       epic::hierarchy::Parents parents{},order{};
       if(!resolvePlayerParents(key,bones,parents))continue;
       std::array<epic::hierarchy::Bone,epic::hierarchy::maxBones> target{},profileBones{};
       for(std::size_t i=0;i<bones.size();++i)target[i]={(*bones[i].mName).getString(),parents[i]};
       std::optional<epic::adapter::Profile> candidate;
       if(!calibration){
        std::array<epic::adapter::Bone,epic::hierarchy::maxBones> observed{};
        for(std::size_t i=0;i<bones.size();++i){
         auto const& b=bones[i];auto& v=observed[i];v.name=target[i].name;v.parent=parents[i];
         std::memcpy(v.current.data(),std::addressof(*b.mTransform),sizeof(v.current));
         std::memcpy(v.rest.data(),std::addressof(*b.mDefaultTransform),sizeof(v.rest));
        }
        if(dest.size()==1||layer){
         auto& profiles=layer?(bones.size()==22?armor:clothing):profileCache;
         if(layer){epic::hierarchy::Parents verified{};
          if(!epic::stockpreview::stockParents({observed.data(),bones.size()},verified))continue;}
         cached=profiles.get({observed.data(),bones.size()},swordPoses->rig,frame.generation,order);
         if(cached){match=&bones;targetOrder=order;break;}
         continue;
        }
        candidate=epic::stockpreview::makeCompatible({observed.data(),bones.size()},swordPoses->rig);
       }
       if(!calibration&&!candidate)continue;
       auto const& profile=calibration?*calibration:*candidate;
       for(std::size_t i=0;i<profile.bones.size();++i)profileBones[i]={profile.bones[i].name,profile.bones[i].parent};
       if(epic::hierarchy::order({target.data(),bones.size()},{profileBones.data(),profile.bones.size()},order)){
        if(match){match=nullptr;break;}match=&bones;targetOrder=order;automatic=std::move(candidate);
       }
      }
      if(!match)trace(Trace::renderMap,"no uniquely compatible target hierarchy");
      // Only the uniquely selected vector may be mutated by this consumer.
      if(match&&(!only||match==only)){
       auto const& p=calibration?*calibration:(cached?*cached:*automatic);
       std::array<epic::adapter::Bone,epic::rig::maxJoints> input{};
       for(std::size_t i=0;i<match->size();++i){
        auto const& b=(*match)[static_cast<std::size_t>(targetOrder[i])];auto& v=input[i];v.name=(*b.mName).getString();v.parent=p.bones[i].parent;
        std::memcpy(v.current.data(),std::addressof(*b.mTransform),sizeof(v.current));
        std::memcpy(v.rest.data(),std::addressof(*b.mDefaultTransform),sizeof(v.rest));
       }
       static thread_local epic::adapter::Result result;
       static thread_local epic::rig::Sample visualScratch;
       struct Continuity{
        epic::preview::Identity id{};unsigned generation{},clip{};
        std::optional<epic::render::Time> started;
        std::size_t count{};int hierarchy{-1};epic::hierarchy::Parents order{};
        std::array<std::string,epic::rig::maxJoints> names{};
        epic::adapter::Result pose,entrance;bool ready{},hasEntrance{};
       };
       static thread_local Continuity baseContinuity,armorContinuity,clothingContinuity;
       auto& continuity=match->size()==22?armorContinuity:match->size()==26?clothingContinuity:baseContinuity;
       // Resample source joints at a bounded sub-tick time; never lerp raw
       // skin matrices (which can introduce non-orthogonal rotations).
       auto visualTime=std::chrono::steady_clock::now();
       bool matchedRest=(calibration||epic::stockpreview::compatibleRest(p,{input.data(),match->size()}));
       bool sampled=matchedRest&&frame.clip.clip<swordPoses->catalog.entries().size()&&
          epic::render::sampleFrame(frame,visualTime,swordPoses->rig,swordPoses->catalog.entries()[frame.clip.clip].pose,visualScratch);
       auto time=epic::render::renderTime(frame,visualTime);
       auto duration=epic::render::duration(frame.clip);
       double weight=time&&duration?epic::render::blendWeight(*time,*duration):0.;
       if(sampled&&!calibration&&swordPoses->rigidArms)
        sampled=epic::stockpreview::projectRigidArms(*swordPoses->rigidArms,swordPoses->rig,visualScratch);
       // During a chained attack's entrance, blend from the preceding
       // combat pose, not a sudden return to the stock idle/swing pose.
       static thread_local epic::adapter::Result outgoingPose;
       static thread_local epic::rig::Sample outgoingScratch;
       bool transitioning=false;
       int hierarchy=-1;
       for(auto const& [key,bones]:dest)if(&bones==match){hierarchy=static_cast<int>(key);break;}
       auto n=match->size();
       bool sameRig=continuity.ready&&continuity.id==id&&continuity.generation==frame.generation&&
          continuity.count==n&&continuity.hierarchy==hierarchy;
       if(sameRig)for(std::size_t i=0;i<n;++i)if(continuity.names[i]!=input[i].name||continuity.order[i]!=targetOrder[i]){sameRig=false;break;}
       bool sameAttack=sameRig&&continuity.clip==frame.clip.clip&&continuity.started==frame.started;
       bool preceding=sameRig&&frame.outgoing&&continuity.clip==frame.outgoing->clip.clip&&continuity.started==frame.outgoing->started;
       if(sampled&&time&&duration&&frame.outgoing&&*time<std::min(.075,*duration*.25)){
        // Freeze the actual last displayed pose once, not the outgoing
        // clip reblended with a changing vanilla base on every callback.
        // Keep this entrance even as continuity.pose changes to the new clip.
        if(sameAttack&&continuity.hasEntrance){outgoingPose=continuity.entrance;transitioning=true;}
        else if(preceding){outgoingPose=continuity.pose;transitioning=true;}
        else {
        auto const& old=frame.outgoing->clip;
        auto oldDuration=epic::render::duration(old);
        double oldWeight=oldDuration?epic::render::blendWeight(old.seconds,*oldDuration):0.;
        if(oldWeight>0&&old.clip<swordPoses->catalog.entries().size()&&
           epic::rig::evaluate(swordPoses->rig,swordPoses->catalog.entries()[old.clip].pose,old.seconds,outgoingScratch)&&
           (calibration||!swordPoses->rigidArms||epic::stockpreview::projectRigidArms(*swordPoses->rigidArms,swordPoses->rig,outgoingScratch)))
         transitioning=epic::adapter::evaluate(p,{input.data(),match->size()},{outgoingScratch.skin.data(),frame.count},outgoingPose,oldWeight);
        }
       }
       bool evaluated=sampled&&epic::adapter::evaluate(p,{input.data(),match->size()},{visualScratch.skin.data(),frame.count},result,weight,transitioning?&outgoingPose:nullptr);
       if(!matchedRest)trace(Trace::renderMap,"target rest validation failed");
       else if(!sampled)trace(Trace::renderSample,"source frame stale or sample failed");
       else if(!evaluated)trace(Trace::renderAdapter,"source rotation adapter rejected pose");
       if(evaluated&&enabled.load()&&frame.generation==generation.load()&&renderMailbox.stillActive(frame)){
        bool same=sameAttack||(transitioning&&preceding);
        if(same&&(weight>0||transitioning))epic::adapter::maintainContinuity(result,continuity.pose,n,p.radiansPerUnit);
        if(weight>0||transitioning){
         if(!same)for(std::size_t i=0;i<n;++i){continuity.names[i]=input[i].name;continuity.order[i]=targetOrder[i];}
         continuity.id=id;continuity.generation=frame.generation;continuity.clip=frame.clip.clip;
         continuity.started=frame.started;continuity.count=n;continuity.hierarchy=hierarchy;
         continuity.pose=result;continuity.ready=true;
         continuity.hasEntrance=transitioning;if(transitioning)continuity.entrance=outgoingPose;
        }else {continuity.ready=false;continuity.hasEntrance=false;}
        for(std::size_t i=0;i<match->size();++i)if(result.write[i]){
         auto& target=*(*match)[static_cast<std::size_t>(targetOrder[i])].mTransform;
         std::memcpy(reinterpret_cast<std::byte*>(std::addressof(target))+p.slot*3*sizeof(float),result.rotation[i].data(),3*sizeof(float));
        }
        // Only the exact stock-compatible local rig, basic grounded sword
        // clips and validated rest translation may receive the support
        // correction. Never move the actor or write its collision bounds.
        if(!calibration&&(weight>0||transitioning)&&frame.clip.clip<epic::reference::sword.size()&&
           actor->isOnGround()&&!actor->isInWater()&&!actor->isSwimming()&&
           !actor->isGliding()&&p.anchorStockRoot&&std::abs(result.rootHeightOffset)>1e-4f){
         auto& root=*(*match)[static_cast<std::size_t>(targetOrder[0])].mTransform;
         float height=input[0].current[1]+result.rootHeightOffset;
         if(std::isfinite(height)&&std::abs(input[0].current[1]-input[0].rest[1])<.001f)
          std::memcpy(reinterpret_cast<std::byte*>(std::addressof(root))+sizeof(float),&height,sizeof(height));
        }
        if(weight>0&&!writtenClips[frame.clip.clip].exchange(true,std::memory_order_relaxed)){
         if(frame.clip.clip<epic::reference::sword.size())logger().warn("EPIC_SWORD_POSE_WRITTEN clip={} automatic={} (visual verification required)",frame.clip.clip,!calibration);
         logger().warn("EPIC_WEAPON_POSE_WRITTEN name={} automatic={} (visual verification required)",swordPoses->catalog.entries()[frame.clip.clip].name,!calibration);
         logger().info("EPIC_POSE_STAGE {}",only?"geometry-access":"controller-legacy");
        }
       }
      }
    }
   }
   if(renderObserved.exchange(true))return;
   logger().info("Epic Fight: controller pose callback matched local source sword frame {}; {} target hierarchies",frame.clip.clip,dest.size());
   std::size_t reported=0;
   for(auto const& [hierarchy,bones]:dest){
     epic::hierarchy::Parents parents{};
     bool resolved=resolvePlayerParents(hierarchy,bones,parents);
     logger().info("Epic Fight: target hierarchy contains {} bones",bones.size());
     logger().info("EPIC_RIG_STATUS type=player hierarchy={} resolved={}",static_cast<int>(hierarchy),resolved);
     for(std::size_t i=0;i<bones.size();++i){
       auto const& bone=bones[i];
       if(resolved)logger().info("EPIC_RIG_PARENT type=player hierarchy={} index={} name={} parent={}",static_cast<int>(hierarchy),i,(*bone.mName).getString(),parents[i]);
       if(reported++>=128)return;
       // SDK declares BoneOrientationTransform as a 36-byte Vec3[3].
       // Report raw float slots rather than assuming their semantic ordering.
       // Read object representations only; no target bone mutation.
       static_assert(sizeof(::BoneOrientationTransform)==9*sizeof(float));
       static_assert(std::is_same_v<decltype(bone.mParentBoneIndex),int>);
       std::array<float,9> current{},rest{};
       std::memcpy(current.data(),std::addressof(*bone.mTransform),sizeof(current));
       std::memcpy(rest.data(),std::addressof(*bone.mDefaultTransform),sizeof(rest));
       logger().info("Epic Fight: target bone {} parent={} rawCurrent=[{},{},{};{},{},{};{},{},{}] rawRest=[{},{},{};{},{},{};{},{},{}]",
         (*bone.mName).getString(),bone.mParentBoneIndex,
         current[0],current[1],current[2],current[3],current[4],current[5],current[6],current[7],current[8],
         rest[0],rest[1],rest[2],rest[3],rest[4],rest[5],rest[6],rest[7],rest[8]);
     }
   }
 }catch(...){}
}

LL_TYPE_INSTANCE_HOOK(ControllerPose,ll::memory::HookPriority::Normal,ActorAnimationControllerPlayer,&ActorAnimationControllerPlayer::$applyToPose,void,
 ::ApplyAnimationContext const& context,::RenderParams& params,BoneMap& dest,float weight){
 struct Depth{unsigned& d;explicit Depth(unsigned& v):d(v){++d;}~Depth(){--d;}} guard(controllerDepth);
 // Only the two EpicFight tracks on the local player participate.
 // Sample the engine's curve with the incoming link duration. Restore
 // its elapsed time before any other controller or render pass runs.
 auto* owner=params.mActor;
 auto const& name=mFriendlyName->getString();
 auto* link=name=="controller.animation.epicfight.sword"?&bodyLink:
            name=="controller.animation.epicfight.view"?&viewLink:nullptr;
 if(link&&int(mBlendTransitionStateIndex)>=0&&enabled&&owner&&owner->hasRuntimeID()&&
    link->actor.load()==static_cast<std::uint64_t>(owner->getRuntimeID().rawID)){
  auto& clock=mBlendTransitionTime;
  // applyToPose also advances the clock. Preserve that delta once per
  // evaluation, including a zero delta on a repeated render pass.
  float elapsed=clock;
  float sample=epic::movement::curveTime(elapsed,link->seconds.load());
  clock=sample;
  origin(context,params,dest,weight);
  clock=epic::movement::elapsedAfterSample(elapsed,sample,clock);
 }else origin(context,params,dest,weight);
 if(controllerDepth!=1||!enabled.load(std::memory_order_acquire))return;
 if(replayHands::pass&&weight>0&&params.mActor)
  replayHands::pass->evaluated(params.mActor,dest,4);
 try{
  auto* actor=params.mActor;
  if(!actor||!actor->hasRuntimeID()||!actor->isAlive()||!std::isfinite(weight)||weight<=0)return;
  captureMob(*actor,dest);
  if(!geometryPath.load(std::memory_order_acquire))applyCombatPose(actor,dest);
 }catch(...){}
}
// The SDK exposes the geometry bone vector separately from individual
// controller players. Use this consumer boundary instead of injecting
// between partial controller evaluations. Its call order and downstream
// matrix consumption still need engine verification, not just compilation.
LL_TYPE_INSTANCE_HOOK(GeometryPose,ll::memory::HookPriority::Normal,ClientAnimationComponent,&ClientAnimationComponent::getBoneOrientationsFromGeometry,std::vector<::BoneOrientation>&,
 ::DataDrivenGeometry const& sourceGeo){
 struct Depth{unsigned& d;explicit Depth(unsigned& v):d(v){++d;}~Depth(){--d;}} guard(geometryDepth);
 auto& bones=origin(sourceGeo);
 if(geometryDepth==1&&replayHands::pass){
  if(replayHands::pass->geometry(this,(*mRenderParams).mActor,bones))return bones;
 }
 if(geometryDepth==1&&enabled&&ribbons::visible()){
  auto* actor=(*mRenderParams).mActor;
  sampleHandProjection(actor);
  if(actor&&actor->hasRuntimeID()&&ribbons::watches(actor->getRuntimeID().rawID)){
   auto id=actor->getRuntimeID().rawID;
   bool found=false;
   if(bones.size()<40&&jointplay::ready){
    for(auto const& [key,rig]:*mBoneOrientations)
     if(ribbons::articulated(id,rig)){found=true;break;}
   }
   if(!found)captureOutline(id,sourceGeo,bones,true);
  }
 }
 if(geometryDepth==1&&enabled){
  auto id=geometryTarget();
  auto* actor=(*mRenderParams).mActor;
  if(actor&&actor->hasRuntimeID()){
   auto key=aim::Id(actor->getRuntimeID().rawID);
   if((id&&key==id)||depthActor(key))captureOutline(key,sourceGeo,bones,false,actor);
  }
 }
 if(geometryDepth!=1||controllerDepth||!enabled.load()||!geometryPath.load())return bones;
 try{
  auto& params=*mRenderParams;auto* actor=params.mActor;
  if(!actor||!actor->hasRuntimeID()||!actor->isAlive())return bones;
  auto& dest=*mBoneOrientations;
  auto found=std::find_if(dest.begin(),dest.end(),[&](auto const& pair){return std::addressof(pair.second)==std::addressof(bones);});
  if(found==dest.end())return bones;
  epic::preview::Identity id{static_cast<std::uint64_t>(actor->getRuntimeID().rawID),static_cast<int>(actor->getDimensionId())};
  if(auto start=traceStart.load();start&&traceActor==id.actor){
   auto time=nowMillis()-start;
   static thread_local std::int64_t last{};
   if(time>925)traceStart=0;
   else if(time>=0&&nowMillis()-last>=24){
    for(auto const& bone:bones){
     auto name=(*bone.mName).getString();
     if(name!="rightArm"&&name!="rightarm")continue;
     std::array<float,9> v{};
     static_assert(sizeof(::BoneOrientationTransform)==sizeof(v));
     std::memcpy(v.data(),std::addressof(*bone.mTransform),sizeof(v));
     last=nowMillis();
     logger().info("EPIC_ARM ms={} count={} a={} {} {} b={} {} {} c={} {} {}",time,bones.size(),
       v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8]);
     break;
    }
   }
  }
  static thread_local epic::render::Frame active;
  if(!renderMailbox.read(id,generation.load(),std::chrono::steady_clock::now(),active))return bones;
  // Repeated geometry requests can share one component update. Avoid
  // blending from our own previously written pose on every mesh request.
  static thread_local epic::render::GeometryPasses passes;
  auto hierarchy=static_cast<int>(found->first);auto frame=static_cast<int64>(mLastUpdateFrame);
  if(!passes.claim(active,frame,hierarchy))return bones;
  if(!geometryObserved.exchange(true))logger().info("EPIC_GEOMETRY_CONSUMER matched active player, hierarchy={}, update={}",hierarchy,frame);
  applyCombatPose(actor,dest,&bones);
 }catch(...){}
 return bones;
}
class Mod{
 bool fallInstalled=false,protectionInstalled=false,wearInstalled=false,offhandInstalled=false,offWearInstalled=false;
 bool shieldItemInstalled=false,shieldFlagsInstalled=false,shieldInstalled=false,shieldAngleInstalled=false,startMine=false,continueMine=false,finishMine=false;
 bool spellsInstalled=false;
 bool impactInstalled=false,shotInstalled=false,launchInstalled=false,chestInstalled=false,bookDropInstalled=false,stunMovementInstalled=false,stunAttackInstalled=false,proneInstalled=false,pickupInstalled=false;
 bool facingInstalled=false,tooltipInstalled=false,armorInstalled=false,damageInstalled=false,tickInstalled=false,swingInstalled=false,attackInstalled=false,poseInstalled=false,geometryInstalled=false,skeletalInstalled=false,hostAttackInstalled=false,hostTickInstalled=false;
 bool missInstalled=false,handInstalled=false,passInstalled=false,glintInstalled=false;
 bool lightSampler=false;
 bool hostSwingInstalled=false;
 bool legacyController=false;
 bool requestHostSword=false;
 std::unique_ptr<epic::cache::IndexedLibrary> assets;
 // Reproduce the measured 17-bone stock profile and run all three original
 // clips through the actual native adapter before accepting combat assets.
 // No asset redistribution and no engine writes during this preflight.
 static bool preflightSword(SwordPoseAssets const& a){
  if(!a.rigidArms)return false;
  constexpr auto n=epic::stockpreview::stockEdges.size();
  std::array<epic::adapter::Bone,n> input{},ordered{};
  epic::hierarchy::Parents parents{},order{};
  for(std::size_t i=0;i<n;++i){
   auto const& e=epic::stockpreview::stockEdges[i];auto& b=input[i];b.name=e.name;b.parent=-2;
   for(unsigned j=0;j<3;++j)b.rest[j]=e.translation[j];
   b.rest[6]=b.rest[7]=b.rest[8]=1;b.current=b.rest;
  }
  if(!epic::stockpreview::stockParents(input,parents))return false;
  std::array<epic::hierarchy::Bone,n> actual{},mapped{};
  for(std::size_t i=0;i<n;++i){input[i].parent=parents[i];actual[i]={input[i].name,parents[i]};}
  auto p=epic::stockpreview::makeCompatible(input,a.rig);if(!p)return false;
  for(std::size_t i=0;i<n;++i)mapped[i]={p->bones[i].name,p->bones[i].parent};
  if(!epic::hierarchy::order(actual,mapped,order))return false;
  for(std::size_t i=0;i<n;++i){ordered[i]=input[static_cast<std::size_t>(order[i])];ordered[i].parent=p->bones[i].parent;}
  epic::rig::Sample scratch;epic::adapter::Result result;epic::sweep::Samples boxes;
  auto identity=[](float)->std::optional<epic::pose::Matrix>{return epic::pose::Matrix{};};
  bool all=true;
  for(unsigned i=0;i<epic::reference::swordActions.size();++i){
   auto const& phase=epic::reference::swordActions[i];auto const& clip=a.catalog.entries()[i].pose;
   unsigned accepted=0;
   constexpr unsigned samples=145; // 240 Hz over the .6-second sword clip
   for(unsigned j=0;j<samples;++j){
    auto t=static_cast<float>(phase.duration*j/(samples-1));
    if(epic::rig::evaluate(a.rig,clip,t,scratch)&&epic::stockpreview::projectRigidArms(*a.rigidArms,a.rig,scratch)&&epic::adapter::evaluate(*p,ordered,{scratch.skin.data(),a.rig.joints.size()},result,epic::render::blendWeight(t,phase.duration)))++accepted;
   }
   bool swept=epic::sweep::collect(a.rig,clip,a.toolIndex,phase,phase.preDelay,phase.contact,1,0,identity,scratch,boxes)&&boxes.count>0;
   logger().info("EPIC_SWORD_PREFLIGHT clip={} mappedSamples={}/{} sweep={}",i,accepted,samples,swept);
   all=all&&accepted==samples&&swept;
  }
  return all;
 }
 void loadSwordPoses(std::filesystem::path const& file){
   try{
     if(!std::filesystem::exists(file)){logger().info("Epic Fight: no local armature cache; pose binding unavailable");return;}
     auto rigs=epic::rig::load(file);
     std::size_t jointCount=0;for(auto const& rig:rigs)jointCount+=rig.joints.size();
     if(rigs.size()!=14||jointCount!=250)throw std::runtime_error("unexpected source armature inventory");
     auto biped=std::find_if(rigs.begin(),rigs.end(),[](auto const& rig){return rig.name=="entity/biped";});
     if(biped==rigs.end())throw std::runtime_error("source biped missing");
     auto tool=epic::sweep::toolIndex(*biped);if(!tool)throw std::runtime_error("source weapon socket missing");
     auto candidate=std::make_shared<SwordPoseAssets>();candidate->rig=std::move(*biped);candidate->toolIndex=*tool;candidate->rigidArms=epic::stockpreview::rigidArms(candidate->rig);
     candidate->replayBody=epic::bodyreplay::Stock::bind(candidate->rig);
     for(auto const& joint:candidate->rig.joints)
       logger().info("Epic Fight: source joint {} id={} parent={}",joint.name,joint.sourceId,joint.parent);
     constexpr std::array<std::string_view,4> names{"biped/combat/sword_auto1","biped/combat/sword_auto2","biped/combat/sword_auto3","biped/combat/sword_dash"};
     // Keep the first three IDs and the exact original sword timing intact.
     for(auto name:names){
       auto clip=assets->clip(name);
       if(!clip||!candidate->catalog.add(candidate->rig,*clip))throw std::runtime_error("invalid source sword pose");
     }
     // Import all compatible original biped clips once. Unbindable clips
     // remain unavailable, never replaced with an unrelated animation.
     for(auto const& clip:assets->inventory().clips)
       if(clip.name.starts_with("biped/")||clip.name.starts_with("zombie/")||clip.name.starts_with("wither_skeleton/"))candidate->catalog.add(candidate->rig,clip);
     candidate->catalog.buildSequences();
     auto dragonRig=file.parent_path()/L"dragon.efrg",dragonLib=file.parent_path()/L"dragon.efac";
     if(std::filesystem::exists(dragonRig)&&std::filesystem::exists(dragonLib)){
      try{
       auto rigs=epic::rig::load(dragonRig);
       auto motions=epic::cache::load(dragonLib);
       auto& dst=candidate->dragon;
       if(rigs.size()!=1||rigs.front().name!="entity/dragon"||rigs.front().joints.size()!=38)
        throw std::runtime_error("invalid dragon rig");
       dst.rig=std::move(rigs.front());
       for(auto const& clip:motions.clips)if(!dst.catalog.add(dst.rig,clip))
        throw std::runtime_error("invalid dragon clip "+std::string(clip.name));
       for(auto const& clip:epic::dragon::clips)if(!dst.catalog.find(clip.name))
        throw std::runtime_error("missing dragon clip "+std::string(clip.name));
       candidate->dragonReady=true;
       logger().info("EPIC_DRAGON rig ready, {} clips",motions.clips.size());
      }catch(std::exception const& e){logger().warn("Dragon resources unavailable: {}",e.what());}
     }
     auto witherRig=file.parent_path()/L"wither.efrg",witherLib=file.parent_path()/L"wither.efac";
     if(std::filesystem::exists(witherRig)&&std::filesystem::exists(witherLib)){
      try{
       auto rigs=epic::rig::load(witherRig);
       auto motions=epic::cache::load(witherLib);
       auto& dst=candidate->wither;
       if(rigs.size()!=1||rigs.front().name!="entity/wither"||rigs.front().joints.size()!=6)
        throw std::runtime_error("invalid wither rig");
       dst.rig=std::move(rigs.front());
       for(auto const& clip:motions.clips)if(!dst.catalog.add(dst.rig,clip))
        throw std::runtime_error("invalid wither clip "+std::string(clip.name));
       for(auto const& clip:epic::wither::clips)if(!dst.catalog.find(clip.name))
        throw std::runtime_error("missing wither clip "+std::string(clip.name));
       candidate->witherReady=true;
       logger().info("EPIC_WITHER rig ready, {} clips",motions.clips.size());
      }catch(std::exception const& e){logger().warn("Wither resources unavailable: {}",e.what());}
     }
     auto mobRig=file.parent_path()/L"mob.efrg",mobLib=file.parent_path()/L"mob.efac";
     if(std::filesystem::exists(mobRig)&&std::filesystem::exists(mobLib)){
      try{
       auto models=epic::rig::load(mobRig);
       auto motions=epic::cache::load(mobLib);
       constexpr std::string_view names[]{"entity/biped","entity/vex","entity/enderman","entity/spider","entity/ravager","entity/iron_golem","entity/hoglin"};
       std::array<std::span<const epic::reference::SwordPhase>,std::size(names)> phases{
        epic::undead::axes,epic::undead::charge,epic::undead::kicks,epic::undead::arachnid,epic::undead::beast,
        epic::undead::golemAttacks,epic::undead::hoglinAttacks};
       for(unsigned i=0;i<std::size(names);++i){
        auto& dst=candidate->mobRigs[i];
        auto r=std::find_if(models.begin(),models.end(),[&](auto& m){return m.name==names[i];});
        if(r==models.end())throw std::runtime_error("missing mob rig");
        dst.rig=std::move(*r);
        dst.socket=epic::sweep::toolIndex(dst.rig).value_or(0);
        for(auto& phase:phases[i]){
         auto c=std::find_if(motions.clips.begin(),motions.clips.end(),[&](auto& v){return v.name==phase.clip;});
         if(c==motions.clips.end()||!dst.catalog.add(dst.rig,*c))throw std::runtime_error("unbound "+std::string(phase.clip));
        }
       }
       candidate->mobsReady=true;
       logger().info("EPIC_MOBS 7 combat armatures ready");
      }catch(std::exception const& e){logger().warn("Epic Fight mob resources unavailable: {}",e.what());}
     }
     std::ifstream trailConfig(file.parent_path()/L"trails.txt");
     if(!candidate->trails.load(trailConfig))logger().warn("Weapon trail registry unavailable");
     else candidate->trails.addVindicatorAxes(epic::undead::axes);
     logger().info("EPIC_BIPED_PLAYBACK clips={} rejected={} completeBasicSequences={} (non-sword timing provisional)",
       candidate->catalog.entries().size(),candidate->catalog.rejected,candidate->catalog.sequences().size());
     std::optional<epic::adapter::Profile> profile;
     auto profilePath=file.parent_path()/L"preview-calibration.txt";
     if(std::filesystem::exists(profilePath)){
       try{
        if(std::filesystem::file_size(profilePath)>16384)throw std::runtime_error("calibration too large");
        std::ifstream input(profilePath);
        profile=epic::adapter::load(input,candidate->rig);
        logger().warn("Epic Fight: opt-in experimental local rotation preview enabled");
       }catch(std::exception const& e){logger().warn("Epic Fight: calibration rejected: {}",e.what());}
     }
     bool passed=preflightSword(*candidate);
     bool disabled=std::filesystem::exists(file.parent_path()/L"disable-sword-preview.flag");
     legacyController=std::filesystem::exists(file.parent_path()/L"legacy-controller-pose.flag");
     if(disabled)profile.reset();
     bool automatic=passed&&!disabled&&!profile.has_value();
     worldProbe=std::filesystem::exists(file.parent_path()/L"world-hitbox-probe.flag");
     requestHostSword=passed&&!disabled&&std::filesystem::exists(file.parent_path()/L"experimental-host-sword.flag");
     logger().info("EPIC_COMBAT_MODE preflight={} automatic={} calibration={} disabled={} hostRequested={}",passed,automatic,profile.has_value(),disabled,requestHostSword);
     if(!passed)logger().warn("Epic Fight: original sword preflight incomplete; automatic combat poses and host damage replacement disabled");
     {std::lock_guard lock(previewMutex);candidate->calibration=std::move(profile);candidate->automatic=automatic;resetWrittenClips();swordPoses=std::move(candidate);previewClock.clear();renderMailbox.clear();renderAssets.store(swordPoses,std::memory_order_release);previewReported=false;sweepReported=false;sweepScratch.count=0;}
     logger().info("Epic Fight: original biped clips bound; experimental automatic stock-rig basic attack rendering available unless disabled");
   }catch(std::exception const& e){logger().warn("Epic Fight: local armature cache rejected: {}",e.what());}
 }
 void clearAssets(){{std::lock_guard lock(previewMutex);wheel::playback.clear();worldProbe=false;worldWeapons=false;treeProvider=false;treeOpen=false;poseStart={};hostSwordEnabled=false;requestHostSword=false;hostSlots={};dash={};dodge={};clearInnate();guardState={};guardHeld=false;guardView=false;locomotion={};activeMotion={};rangedPose={};localAudio=0;worldLedger.reset();previousWorldPose.reset();previousWorldIdentity={};renderAssets.store({},std::memory_order_release);swordPoses.reset();resetWrittenClips();previewClock.clear();renderMailbox.clear();previewReported=false;sweepReported=false;sweepScratch.count=0;}assets.reset();}
 static inline int moduleAnchor=0;
 void loadAssets(){
   // Resolve alongside this DLL, never from the process working directory.
   HMODULE dll=nullptr;
   if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&moduleAnchor),&dll)){logger().warn("Epic Fight asset directory unavailable");return;}
   wchar_t path[32768];auto n=GetModuleFileNameW(dll,path,32768);
   if(!n||n>=32768){logger().warn("Epic Fight DLL path unavailable");return;}
   auto file=std::filesystem::path(path).parent_path()/L"resources"/L"animations.efac";
   traceStart=0;
   jointplay::ready=std::filesystem::exists(file.parent_path()/L"jointed.flag");
   jointplay::loadAim(file.parent_path()/L"aim.txt");
   skillpanel::load(file.parent_path()/L"skill_pages.txt");
   ribbons::loadSkin(file.parent_path()/L"jointed.flag");
   loadFocusGear(file.parent_path()/L"equipment.efob");
   traceArm=std::filesystem::exists(file.parent_path()/L"arm-calibration.flag");
   resourcePlayback=std::filesystem::exists(file.parent_path()/L"resource-playback.flag");
   wheel::available=resourcePlayback&&std::filesystem::exists(file.parent_path()/L"emotes.flag");
   {std::lock_guard lock(mobMutex);mobBudget.reset();mobCapture=std::filesystem::exists(file.parent_path()/L"mob-calibration.flag");}
   if(mobCapture.load())logger().info("EPIC_MOB_CAPTURE enabled: up to three samples per supported type");
   try{
     if(!std::filesystem::exists(file)){logger().info("Epic Fight: no local animation cache installed; observer only");return;}
     auto decoded=epic::cache::load(file);
     if(!epic::cache::referenceInventory(decoded)){logger().warn("Epic Fight: unexpected animation inventory; cache rejected");return;}
     auto candidate=std::make_unique<epic::cache::IndexedLibrary>(std::move(decoded));
     if(!candidate->clip("biped/combat/sword_auto1")||!candidate->clip("biped/combat/sword_auto2")||!candidate->clip("biped/combat/sword_auto3")){logger().warn("Epic Fight: sword clips absent; cache rejected");return;}
     logger().info("Epic Fight: indexed {} clips and {} keyframes; rendering not connected",candidate->inventory().clips.size(),candidate->inventory().keys);
     auto weaponAudit=epic::weapons::audit([&](std::string_view path){return candidate->clip(path)!=nullptr;});
     logger().info("EPIC_WEAPON_REGISTRY combos={} motions={} skills={} references={} missing={} knownMissing={} (registry audit; compatible biped clips bound separately)",epic::weapons::combos.size(),epic::weapons::motions.size(),epic::weapons::skills.size(),weaponAudit.references,weaponAudit.missing,weaponAudit.knownMissing);
     assets=std::move(candidate);
     loadSwordPoses(file.parent_path()/L"armatures.efrg");
   }catch(std::exception const& e){logger().warn("Epic Fight: local cache rejected: {}",e.what());}
 }
public:
 static Mod& instance(){static Mod m;return m;}
 bool load(){logger().info("fABs Epic Fight v1.0.3 | Windows client");return true;}
 bool enable(){
   if(tickInstalled&&swingInstalled&&attackInstalled&&poseInstalled)return true;
   if(spellsInstalled||facingInstalled||tooltipInstalled||impactInstalled||shotInstalled||stunMovementInstalled||stunAttackInstalled||proneInstalled||guardAvailable||fallInstalled||chestInstalled||bookDropInstalled||shieldItemInstalled||shieldFlagsInstalled||shieldAngleInstalled||shieldInstalled||startMine||continueMine||finishMine||offWearInstalled||offhandInstalled||wearInstalled||protectionInstalled||armorInstalled||damageInstalled||tickInstalled||swingInstalled||attackInstalled||poseInstalled||geometryInstalled||skeletalInstalled||hostAttackInstalled||hostTickInstalled||hostSwingInstalled||handInstalled||passInstalled||glintInstalled||lightSampler||missInstalled){logger().warn("Epic Fight: partial hook state; disable before retrying");return false;}
   try{
      if(!versionOK()){logger().warn("Unsupported runtime; no hooks installed");return true;}
      loadAssets();
      if(!swordPoses&&!mobCapture.load()){logger().warn("No usable rig. Vanilla combat active.");clearAssets();return true;}
      setupSettings();
      automatic::setup();
      if(PlayerTick::hook(true)!=0){logger().error("LocalPlayer tick hook unavailable");clearAssets();return false;}
      tickInstalled=true;
      if(ClientFacing::hook(true)==0)facingInstalled=true;
      else logger().warn("Client roll facing correction unavailable");
      if(PlayerSwing::hook(true)!=0){logger().error("LocalPlayer swing hook unavailable; reverting observer");if(!disable())logger().error("Epic Fight: hook rollback incomplete");return false;}
      swingInstalled=true;
      if(TargetAttack::hook(true)!=0){logger().error("GameMode targeted attack hook unavailable; reverting observer");if(!disable())logger().error("Epic Fight: hook rollback incomplete");return false;}
      attackInstalled=true;
      if(ControllerPose::hook(true)!=0){logger().error("Controller pose hook unavailable; reverting observer");if(!disable())logger().error("Epic Fight: hook rollback incomplete");return false;}
      poseInstalled=true;
      if(!legacyController){
       if(GeometryPose::hook(true)!=0){
        logger().error("Epic Fight: geometry pose hook unavailable; no automatic fallback to the broken controller renderer");
        geometryPath.store(true);requestHostSword=false;
       }else{
        geometryInstalled=true;geometryPath.store(true);
        logger().info("EPIC_RENDER_PATH geometry-access; controller writes disabled");
       }
      }else {geometryPath.store(false);logger().warn("EPIC_RENDER_PATH legacy-controller (explicit local opt-in)");}
      if(requestHostSword&&swordPoses){
       if(HostPlayerTick::hook(true)==0){
        hostTickInstalled=true;
        chestInstalled=SkillChest::hook(true)==0;
        logger().info("EPIC_CHEST hook={}",chestInstalled);
        bookDropInstalled=SkillDrop::hook(true)==0;
        if(!bookDropInstalled)logger().warn("Skill book loot hook unavailable");
        tooltipInstalled=WeaponTooltip::hook(true)==0;
        logger().info("EPIC_TOOLTIP hook={}",tooltipInstalled);
        impactInstalled=DodgeImpact::hook(true)==0;
        logger().info("EPIC_PROJECTILE impact={}",impactInstalled);
        shotInstalled=ProjectileShot::hook(true)==0;
        launchInstalled=LaunchVelocity::hook(true)==0;
        spellsInstalled=MobGoals::hook(true)==0;
        logger().info("EPIC_SPELL selector={}",spellsInstalled);
        logger().info("EPIC_PROJECTILE hook={}",shotInstalled);
        pickupInstalled=TridentPickup::hook(true)==0;
        if(!pickupInstalled)logger().warn("Trident pickup callback unavailable");
        if(HostTargetAttack::hook(true)==0){hostAttackInstalled=true;damageInstalled=DashDamage::hook(true)==0;
         armorInstalled=damageInstalled&&AttackArmor::hook(true)==0;
         protectionInstalled=armorInstalled&&MeleeProtection::hook(true)==0;
         offWearInstalled=damageInstalled&&OffhandWear::hook(true)==0;
         if(!offWearInstalled)logger().warn("Offhand wear redirection unavailable");
         offhandInstalled=OffhandSword::hook(true)==0;
         if(!offhandInstalled)logger().warn("Offhand sword inventory hook unavailable");
         wearInstalled=damageInstalled&&MeleeWear::hook(true)==0;
         if(!wearInstalled)logger().warn("Weapon wear hook unavailable, retaining native durability");
         if(!protectionInstalled)logger().warn("Melee protection hook unavailable, retaining native enchantment reduction");
         logger().info("EPIC_DASH damageHook={} armorHook={}",damageInstalled,armorInstalled);hostSwingInstalled=HostSwing::hook(true)==0;hostSwordEnabled=true;logger().info("EPIC_SWEEP hostSwing={}",hostSwingInstalled);logger().warn("Epic Fight: experimental host targeted sword enabled; disposable test worlds only");}
        else logger().warn("Epic Fight: host attack hook unavailable; vanilla damage retained");
       }else logger().warn("Epic Fight: host tick hook unavailable; vanilla damage retained");
      }
      if(jointplay::ready||mobCapture.load()||(swordPoses&&!swordPoses->trails.windows.empty())){
       if(SkeletalPose::hook(true)==0)skeletalInstalled=true;
       else {jointplay::ready=false;logger().warn("Skeletal capture unavailable, weapon trails will use host timing");}
      }
      if(hostSwordEnabled){
       stunMovementInstalled=StunMovement::hook(true)==0;
       stunAttackInstalled=StunAttack::hook(true)==0;
       proneInstalled=ProneDamage::hook(true)==0;
       logger().info("EPIC_KNOCKDOWN hook={}",proneInstalled);
       auto available=[](auto const& series){
        return std::all_of(series.begin(),series.end(),[](auto const& p){return swordPoses->catalog.find(p.clip).has_value();});
       };
       extraMobsReady=swordPoses&&swordPoses->mobsReady;
       undeadEnabled=stunMovementInstalled&&stunAttackInstalled&&resourcePlayback&&swordPoses&&
        available(epic::undead::combo)&&available(epic::undead::oneHand)&&available(epic::undead::skeleton)&&available(epic::undead::greatsword)&&
        available(epic::undead::katana)&&available(epic::undead::tachi)&&available(epic::undead::polearm)&&
        available(epic::undead::spear)&&available(epic::undead::paired)&&available(epic::undead::dagger)&&available(epic::undead::knives);
       logger().info("EPIC_UNDEAD melee controller ready={}",undeadEnabled.load());
       logger().info("EPIC_STUN_HOOK move={} attack={}",stunMovementInstalled,stunAttackInstalled);
       startMine=StartMine::hook(true)==0;
       continueMine=ContinueMine::hook(true)==0;
       finishMine=FinishMine::hook(true)==0;
       logger().info("EPIC_MINING start={} continue={} finish={}",startMine,continueMine,finishMine);
      }
      highlightHook=FocusHighlight::hook(true)==0;
      if(highlightHook)outlineModelHook=OutlineModel::hook(true)==0;
      frameInstalled=AimFrame::hook(true)==0;
      shoulderInstalled=AimShoulder::hook(true)==0;
      logger().info("EPIC_CAMERA frame={} shoulder={}",frameInstalled,shoulderInstalled);
      logger().info("EPIC_HIGHLIGHT renderer={}",highlightHook.load());
      listenInput();
      shieldInstalled=ShieldBlocking::hook(true)==0;
      shieldAngleInstalled=ShieldAngle::hook(true)==0;
      logger().info("EPIC_SHIELD directional={}",shieldAngleInstalled);
      shieldItemInstalled=ShieldItemPass::hook(true)==0;
      shieldFlagsInstalled=ShieldFlags::hook(true)==0;
      logger().info("EPIC_SHIELD hook={} flags={} item={}",shieldInstalled,shieldFlagsInstalled,shieldItemInstalled);
      guardAvailable=GuardDamage::hook(true)==0;
      fallInstalled=MoverFall::hook(true)==0;
      logger().info("EPIC_MOVER landing hook={}",fallInstalled);
      logger().info("EPIC_GUARD hook={}",guardAvailable.load());
      attackview::installed=attackview::AttackFov::hook(true)==0;
#ifdef EPIC_REPLAY_DIAGNOSTICS
      logger().info("EPIC_ATTACK_LENS installed={}",attackview::installed);
#endif
      missInstalled=MissedSword::hook(true)==0;
      logger().info("EPIC_INPUT missedSwing={}",missInstalled);
      passInstalled=FirstPass::hook(true)==0;
      handInstalled=FirstSword::hook(true)==0;
      glintInstalled=passInstalled&&HandGlint::hook(true)==0;
      lightSampler=passInstalled&&TrailLightSnapshot::hook(true)==0;
      if(!lightSampler)logger().warn("Epic Fight: particle light table unavailable");
      if(!glintInstalled)logger().warn("Epic Fight: weapon glint unavailable");
      logger().info("EPIC_FIRST_HOOK pass={} item={}",passInstalled,handInstalled);
      if(passInstalled&&handInstalled&&geometryInstalled)epic::handreplay::start();
      renderObserved.store(false);geometryObserved.store(false);acceptedSwings.store(0);acceptedTargetAttacks.store(0);combatTraceMask.store(0);generation.fetch_add(1);enabled=true;return true;
   }catch(...){disable();return false;}
 }
 bool disable(){
   if(!epic::handreplay::stop())return false;
   combatCamera::shutdown();
   tps::editing=false;
   tps::dialog=nullptr;
   if(auto api=menuApi())api->unregister(modId);
   enabled=false;mobCapture=false;undeadEnabled=false;hostSwordEnabled=false;generation.fetch_add(1);bool ok=removeInput();selectedTarget=0;highlightTarget=0;combatTarget=0;guardHeld=false;
   if(outlineModelHook){if(OutlineModel::unhook(true))outlineModelHook=false;else ok=false;}
   if(highlightHook){if(FocusHighlight::unhook(true))highlightHook=false;else ok=false;}
   if(frameInstalled){if(AimFrame::unhook(true))frameInstalled=false;else ok=false;}
   if(shoulderInstalled){if(AimShoulder::unhook(true))shoulderInstalled=false;else ok=false;}
   if(fallInstalled){if(MoverFall::unhook(true))fallInstalled=false;else ok=false;}
   releaseShield();
   localShieldActor=0;shieldWrist=false;
   if(shieldItemInstalled){if(ShieldItemPass::unhook(true))shieldItemInstalled=false;else ok=false;}
   if(shieldFlagsInstalled){if(ShieldFlags::unhook(true))shieldFlagsInstalled=false;else ok=false;}
   if(shieldAngleInstalled){if(ShieldAngle::unhook(true))shieldAngleInstalled=false;else ok=false;}
   if(shieldInstalled){if(ShieldBlocking::unhook(true))shieldInstalled=false;else ok=false;}
   if(guardAvailable){if(GuardDamage::unhook(true))guardAvailable=false;else ok=false;}
   if(proneInstalled){if(ProneDamage::unhook(true))proneInstalled=false;else ok=false;}
   if(stunAttackInstalled){if(StunAttack::unhook(true))stunAttackInstalled=false;else ok=false;}
   if(stunMovementInstalled){if(StunMovement::unhook(true))stunMovementInstalled=false;else ok=false;}
   if(startMine){if(StartMine::unhook(true))startMine=false;else ok=false;}
   if(continueMine){if(ContinueMine::unhook(true))continueMine=false;else ok=false;}
   if(finishMine){if(FinishMine::unhook(true))finishMine=false;else ok=false;}
   if(attackview::installed){if(attackview::AttackFov::unhook(true))attackview::installed=false;else ok=false;}
   if(missInstalled){if(MissedSword::unhook(true))missInstalled=false;else ok=false;}
   if(handInstalled){if(FirstSword::unhook(true))handInstalled=false;else ok=false;}
   if(lightSampler){if(TrailLightSnapshot::unhook(true))lightSampler=false;else ok=false;}
   particlelight::latest.store({});
   if(glintInstalled){if(HandGlint::unhook(true))glintInstalled=false;else ok=false;}
   if(passInstalled){if(FirstPass::unhook(true))passInstalled=false;else ok=false;}
   if(hostSwingInstalled){if(HostSwing::unhook(true))hostSwingInstalled=false;else ok=false;}
   if(offWearInstalled){if(OffhandWear::unhook(true))offWearInstalled=false;else ok=false;}
   if(offhandInstalled){if(OffhandSword::unhook(true))offhandInstalled=false;else ok=false;}
   if(wearInstalled){if(MeleeWear::unhook(true))wearInstalled=false;else ok=false;}
   if(protectionInstalled){if(MeleeProtection::unhook(true))protectionInstalled=false;else ok=false;}
   if(armorInstalled){if(AttackArmor::unhook(true))armorInstalled=false;else ok=false;}
   if(damageInstalled){if(DashDamage::unhook(true))damageInstalled=false;else ok=false;}
   if(hostAttackInstalled){if(HostTargetAttack::unhook(true))hostAttackInstalled=false;else ok=false;}
   if(chestInstalled){if(SkillChest::unhook(true))chestInstalled=false;else ok=false;}
   if(bookDropInstalled){if(SkillDrop::unhook(true))bookDropInstalled=false;else ok=false;}
   if(tooltipInstalled){if(WeaponTooltip::unhook(true))tooltipInstalled=false;else ok=false;}
   if(impactInstalled){if(DodgeImpact::unhook(true))impactInstalled=false;else ok=false;}
   if(shotInstalled){if(ProjectileShot::unhook(true))shotInstalled=false;else ok=false;}
   if(launchInstalled){if(LaunchVelocity::unhook(true))launchInstalled=false;else ok=false;}
   if(spellsInstalled){if(MobGoals::unhook(true))spellsInstalled=false;else ok=false;}
   if(pickupInstalled){if(TridentPickup::unhook(true))pickupInstalled=false;else ok=false;}
   if(hostTickInstalled){if(HostPlayerTick::unhook(true))hostTickInstalled=false;else ok=false;}
   if(skeletalInstalled){if(SkeletalPose::unhook(true))skeletalInstalled=false;else ok=false;}
   {std::lock_guard lock(mobMutex);mobBudget.reset();}
   if(geometryInstalled){if(GeometryPose::unhook(true))geometryInstalled=false;else ok=false;}
   if(poseInstalled){if(ControllerPose::unhook(true))poseInstalled=false;else ok=false;}
   if(attackInstalled){if(TargetAttack::unhook(true))attackInstalled=false;else ok=false;}
   if(swingInstalled){if(PlayerSwing::unhook(true))swingInstalled=false;else ok=false;}
   if(facingInstalled){if(ClientFacing::unhook(true))facingInstalled=false;else ok=false;}
   if(tickInstalled){if(PlayerTick::unhook(true))tickInstalled=false;else ok=false;}
   clearAssets();acceptedSwings.store(0);acceptedTargetAttacks.store(0);return ok;
 }
};
}
LL_REGISTER_MOD(epic_native::Mod,epic_native::Mod::instance());
