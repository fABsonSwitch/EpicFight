// Local integrated host only. Host damage can signal the owning client,
// but mode changes and input dispatch remain on the local game thread.
namespace automatic {
static std::atomic<std::uint64_t> hit{};
static std::filesystem::path file;
static epic::mode::Options options;
static epic::mode::Session session;
static bool loaded{};
static void setup(){
 file=ll::mod::NativeMod::current()->getConfigDir()/L"punchy-mode.json";
 options={};session={};hit=0;loaded=false;
 linkedActor=0;linkedWorldEnded=false;
 combatCamera::reset();
 handview::releaseTicks=2;handview::bridge=true;handview::preserveStances=true;
 for(unsigned i=0;i<handview::released.size();++i)handview::clear(i);
}
static void load(){
 loaded=true;
 try{
  nlohmann::ordered_json data=nlohmann::ordered_json::object();
  auto exists=std::filesystem::exists(file);
  if(exists){std::ifstream input(file);input>>data;}
  auto field=[&](char const* name,auto& value){
   if(exists)value=data.value(name,value);
   else data[name]=value;
  };
  field("enabled",options.enabled);
  field("startInBuild",options.startInBuild);
  field("enterOnAttack",options.enterOnAttack);
  field("enterOnHit",options.enterOnHit);
  field("enterOnAction",options.enterOnAction);
  field("enterAtBlock",options.enterAtBlock);
  field("exitOnTimeout",options.exitOnTimeout);
  field("switchGrace",options.switchGrace);
  field("combatMiningAxesPickaxesOnly",options.combatMiningAxesPickaxesOnly);
  field("firstPersonBridge",options.firstPersonBridge);
  field("preserveNativeStances",options.preserveNativeStances);
  field("pinManualMode",options.pinManualMode);
  field("combatTimeoutSeconds",options.seconds);
  field("firstPersonReleaseTicks",options.releaseTicks);
  options.seconds=std::clamp(options.seconds,0,300);
  options.releaseTicks=std::clamp(options.releaseTicks,0,5);
  handview::releaseTicks=unsigned(options.releaseTicks);
  if(!exists){
   std::filesystem::create_directories(file.parent_path());
   std::ofstream output(file);
   if(!(output<<data.dump(2)<<'\n'))logger().warn("Could not write punchy-mode.json");
  }
 }catch(...){
  options.enabled=false;
  logger().warn("Invalid punchy-mode.json. Combat Punchy compatibility is off.");
 }
 handview::bridge=options.enabled&&options.firstPersonBridge;
 handview::preserveStances=options.preserveNativeStances;
}
static void manual(LocalPlayer& p){
 if(!p.hasRuntimeID()||unsigned(p.getClientSubId())!=0||linkedActor!=std::uint64_t(p.getRuntimeID().rawID))return;
 session.chooseManual(options.pinManualMode,!battle);
 hit=0;
}
static bool transition(LocalPlayer& p,bool next){
 if(next==battle.load())return false;
 releaseShield();
 changeSetting(&battle,next);
 logger().info("EPIC_AUTO combat={} tick={}",next,int(p.mTickCount));
 return true;
}
static void prepare(LocalPlayer& p){
 if(unsigned(p.getClientSubId())!=0)return;
 bool linked=hostCombat&&hostSwordEnabled&&activeWorld()&&handview::accepts("","");
 if(linked&&!loaded)load();
 if(!linked||!options.enabled){
  combatCamera::release(p.mClient);
  if(session.actor&&hostCombat)transition(p,session.initialBattle);
  linkedActor=0;linkedWorldEnded=false;session={};hit=0;
  return;
 }
 auto actor=std::uint64_t(p.getRuntimeID().rawID);
 bool initial=session.actor?session.initialBattle:battle.load();
 if(linkedWorldEnded)session={};
 if(session.bind(actor,int(p.getDimensionId()),p.mTickCount,initial,reinterpret_cast<std::uintptr_t>(&p.getLevel()))){
  combatCamera::release(p.mClient);
  // The same runtime ID and inventory can be reused on rejoining a world.
  // Invalidate both the HUD generation and the view before the first draw.
  clearFocus();hit=0;handview::clear(0);shieldWrist=false;
  bool next=!options.startInBuild&&initial;
  if(!transition(p,next))changeSetting(&battle,next);
  {
   std::lock_guard lock(previewMutex);
   localIdentity={};guardState={};clearInnate();poseStart={};armLayer=0;activeGrip={};
  }
  session.initialized=true;
  linkedActor=actor;linkedWorldEnded=false;
 }
 combatCamera::sync(p,battle.load());
}
static epic::mode::Tags itemTags(ItemStack const& held){
 auto* item=held.mItem.get();
 if(!item)return {};
 static const HashedString axe("minecraft:is_axe"),pick("minecraft:is_pickaxe"),sword("minecraft:is_sword"),
                           hoe("minecraft:is_hoe"),shovel("minecraft:is_shovel");
 return {item->hasTag(axe),item->hasTag(pick),item->hasTag(sword),item->hasTag(hoe),item->hasTag(shovel)};
}
static bool restrictMining(Player& p){
 if(!p.isClientSide()||!p.isLocalPlayer()||!battle||!hostCombat||!p.hasRuntimeID()||linkedWorldEnded||
    linkedActor!=std::uint64_t(p.getRuntimeID().rawID)||!options.combatMiningAxesPickaxesOnly)return false;
 auto const& held=p.getCarriedItem();
 return !epic::mode::miningTool(held.getTypeName(),itemTags(held));
}
static bool step(LocalPlayer& p,bool attacking,bool forcedBlock=false){
 if(!enabled||!hostSwordEnabled||!hostCombat||!activeWorld()||!inputActive||!p.hasRuntimeID()||
    nowMillis()-lastHostTick.load()>350||!p.isAlive()||p.isSpectator()||p.isSleeping()||
    tps::editing||wheel::opened||skillpanel::opened||treeOpen||treeScene||unsigned(p.getClientSubId())!=0)return false;
 auto actor=std::uint64_t(p.getRuntimeID().rawID);
 auto dim=int(p.getDimensionId());
 if(linkedWorldEnded||linkedActor!=actor||session.manual||!options.enabled)return false;
 session.lastTick=p.mTickCount;
 auto const& held=p.getCarriedItem();
 auto const& main=held.getTypeName();
 auto pressed=[](unsigned i){return bindings[i].button.pendingPress();};
 bool weapon=melee(main)&&epic::mode::weapon(main,itemTags(held));
 auto target=p.getLevel().getHitResult().mType;
 bool tile=forcedBlock||target==HitResultType::Tile;
 auto usable=[](ItemStack const& stack){
  return stack.mItem.get()&&stack.mItem->mUseAnim!=::SharedTypes::Legacy::UseAnimation::None;
 };
 bool usingItem=p.getItemUseDuration()>0;
 bool blocking=p.isBlocking()||guardRaised(p);
 bool blockStart=blocking&&!session.blocking;
 session.blocking=blocking;
 // The regular guard path reads down(), leaving the edge for this listener.
 bool guard=bindings[4].press()&&!holdingBook&&(bindings[4].key!=VK_RBUTTON||
    (target==HitResultType::NoHit&&!usable(held)&&!usable(p.getOffhandSlot())))&&
    (shieldHand(p)||(weapon&&learnedGuard!=epic::skills::Id::none&&guardAvailable));
 bool dodgeKey=pressed(8)&&learnedDodge!=epic::skills::Id::none&&guardAvailable&&rollAllowed(p)&&p.isOnGround();
 bool moverKey=pressed(11)&&learnedMover!=epic::skills::Id::none&&bindings[11].key!=VK_SPACE;
 bool innate=weapon&&bindings[aim::skillKey].key!=bindings[aim::attackKey].key&&pressed(aim::skillKey);
 bool attack=!usingItem&&(attacking||pressed(aim::attackKey)||pressed(5))&&eligibleWeapon(p);
 bool incoming=hit.exchange(0)==actor;
 bool busy=blocking,enteringPose=false;
 if(battle){
  auto const& off=p.getOffhandSlot().getTypeName();
  bool mounted=p.getVehicle()!=nullptr;
  std::lock_guard lock(previewMutex);
  if(localIdentity==epic::preview::Identity{actor,dim}){
   enteringPose=epic::view::nativePose(main,off,mounted,handview::preserveStances,katana,stance).entering;
   for(auto const& slot:hostSlots)if(slot.identity==localIdentity)
    busy|=slot.state.playingFor(localIdentity,main)||slot.state.skillLocked(localIdentity,main);
   busy|=guardState.blocking()||guardState.stagger||bodyRecovery.remaining||
      dodge.active()||mover.state.busy()||whirl.holding||recallLock||dash.locked();
  }
 }
 bool action=blockStart||(!usingItem&&(guard||dodgeKey||moverKey||innate));
 auto decision=session.update(options,{battle,weapon,attack,tile,incoming,action,busy});
 // Do not cut a passive sheathing animation short or restart the idle timeout.
 if(enteringPose&&decision==epic::mode::Decision::Build)return false;
 if(decision==epic::mode::Decision::Keep)return false;
 bool changed=transition(p,decision==epic::mode::Decision::Combat);
 if(changed)combatCamera::sync(p,battle.load());
 return changed;
}
}
