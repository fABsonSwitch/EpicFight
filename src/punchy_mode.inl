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
 handview::releaseTicks=2;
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
  logger().warn("Invalid punchy-mode.json. Automatic combat mode is off.");
 }
}
static void manual(LocalPlayer& p){
 if(!handview::accepts("","")||!p.hasRuntimeID())return;
 session.bind(p.getRuntimeID().rawID,int(p.getDimensionId()),p.mTickCount,battle);
 session.manual=true;
}
static bool transition(LocalPlayer& p,bool next){
 if(next==battle.load())return false;
 releaseShield();
 changeSetting(&battle,next);
 if(autoPerspective)p.mClient.getOptions().setPlayerViewPerspective(next?1:0);
 logger().info("EPIC_AUTO combat={} tick={}",next,int(p.mTickCount));
 return true;
}
static bool step(LocalPlayer& p,bool attacking){
 if(!enabled||!hostSwordEnabled||!hostCombat||!activeWorld()||!inputActive||!p.hasRuntimeID()||
    nowMillis()-lastHostTick.load()>350||!p.isAlive()||p.isSpectator()||p.isSleeping()||
    tps::editing||wheel::opened||skillpanel::opened||treeOpen||treeScene||unsigned(p.getClientSubId())!=0)return false;
 if(!handview::accepts("","")){
  bool restore=session.initialized&&!session.manual;
  auto initial=session.initialBattle;
  session={};hit=0;
  return restore&&transition(p,initial);
 }
 if(!loaded)load();
 if(!options.enabled)return false;
 auto actor=std::uint64_t(p.getRuntimeID().rawID);
 auto dim=int(p.getDimensionId());
 session.bind(actor,dim,p.mTickCount,battle);
 if(session.manual)return false;
 auto const& main=p.getCarriedItem().getTypeName();
 auto pressed=[](unsigned i){return bindings[i].button.pendingPress();};
 bool weapon=melee(main)&&!main.ends_with("_pickaxe")&&!main.ends_with("_hoe")&&!main.ends_with("_shovel");
 bool tile=p.getLevel().getHitResult().mType==HitResultType::Tile;
 bool guard=bindings[4].down()&&!holdingBook&&
    (shieldHand(p)||(weapon&&learnedGuard!=epic::skills::Id::none&&guardAvailable));
 bool dodgeKey=pressed(8)&&learnedDodge!=epic::skills::Id::none&&guardAvailable&&rollAllowed(p)&&p.isOnGround();
 bool moverKey=pressed(11)&&learnedMover!=epic::skills::Id::none&&
    (bindings[11].key!=VK_SPACE||!p.isOnGround()||learnedMover==epic::skills::Id::demolition_leap);
 bool innate=weapon&&bindings[aim::skillKey].key!=bindings[aim::attackKey].key&&pressed(aim::skillKey);
 bool attack=(attacking||pressed(aim::attackKey)||pressed(5))&&eligibleWeapon(p);
 bool incoming=hit.exchange(0)==actor;
 bool busy=guard||p.isBlocking();
 if(battle){
  std::lock_guard lock(previewMutex);
  if(localIdentity==epic::preview::Identity{actor,dim}){
   for(auto const& slot:hostSlots)if(slot.identity==localIdentity)
    busy|=slot.state.recovering(localIdentity,main)||slot.state.skillLocked(localIdentity,main);
   busy|=previewClock.active()||guardState.blocking()||guardState.stagger||bodyRecovery.remaining||
      dodge.active()||mover.state.busy()||whirl.holding||recallLock||dash.locked();
  }
 }
 auto decision=session.update(options,{battle,weapon,attack,tile,incoming,guard||dodgeKey||moverKey||innate,busy});
 if(decision==epic::mode::Decision::Keep)return false;
 return transition(p,decision==epic::mode::Decision::Combat);
}
}
