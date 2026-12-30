// Local tick owns the handoff clock. The render hooks and optional API
// consume only the published actor ID, never the host's mutable actions.
namespace handview {
static std::atomic<unsigned> releaseTicks{2};
static std::array<std::atomic<std::uint64_t>,4> released{};
static std::array<std::atomic<std::uint64_t>,4> pairedHands{};
static std::array<std::atomic<std::uint64_t>,4> calibrated{};
static bool lift(LocalPlayer& p,unsigned slot,std::uint64_t actor){
 auto const& id=p.getCarriedItem().getTypeName();
 return slot<pairedHands.size()&&actor&&pairedHands[slot].load()==actor&&
  p.isOnGround()&&!p.isSneaking()&&!p.getVehicle()&&!p.isSwimming()&&!p.isGliding()&&!p.isFlying()&&
  p.getOffhandSlot().isNull()&&((id.starts_with("epicfight:")&&id.ends_with("_greatsword"))||
                                  (id.starts_with("minecraft:")&&id.ends_with("_sword")));
}

static std::array<epic::view::Handoff,4> clocks{};
static std::array<epic::view::Prediction,4> predicted{};
static bool bridge{true},preserveStances{true};
static void clear(unsigned slot){
 if(slot>=released.size())return;
 released[slot]=0;pairedHands[slot]=0;calibrated[slot]=0;clocks[slot]={};predicted[slot]={};
}
static epic::view::Key keyFor(LocalPlayer& p,unsigned epoch){
 auto const& held=p.getCarriedItem();
 auto const& off=p.getOffhandSlot();
 return {std::uint64_t(p.getRuntimeID().rawID),epoch,int(p.getDimensionId()),p.getSelectedItemSlot(),
         held.isNull()?-1:held.getId(),off.isNull()?-1:off.getId()};
}
static void predict(LocalPlayer& p){
 auto slot=unsigned(p.getClientSubId());
 if(!bridge||slot>=released.size()||p.getItemUseDuration()>0)return;
 predicted[slot]={keyFor(p,generation.load()),p.mTickCount};
}
static bool accepts(char const* main, char const* off) {
 HMODULE mod{};
 if(!GetModuleHandleExW(0,L"fABsPunchy.dll",&mod))return false;
 using Query=int(*)(char const*,char const*);
 auto query=reinterpret_cast<Query>(GetProcAddress(mod,"Punchy_AcceptsViewV1"));
 bool ok=query&&query(main,off)==1;
 FreeLibrary(mod);
 return ok;
}
static bool yielded(unsigned slot,std::uint64_t actor) {
 return slot<released.size()&&actor&&released[slot].load()==actor;
}
static bool yielded(Actor const& actor) {
 return actor.hasRuntimeID()&&actor.isLocalPlayer()&&
  yielded(unsigned(static_cast<Player const&>(actor).getClientSubId()),actor.getRuntimeID().rawID);
}
static bool tick(LocalPlayer& p,std::uint64_t actor,int dim,unsigned epoch,bool ready) {
 auto slot=unsigned(p.getClientSubId());
 if(slot>=released.size())return false;
 auto const& held=p.getCarriedItem();
 auto main=held.getTypeName();
 auto off=p.getOffhandSlot().getTypeName();
 bool eligible=bridge&&ready&&battle&&poses&&arms&&p.mClient.getOptions().getPlayerViewPerspective()==0&&
  !p.isSleeping()&&!p.isSpectator()&&epic::view::supportedItem(main)&&epic::view::supportedItem(off,true)&&
  accepts(main.c_str(),off.c_str());
 epic::view::Activity activity{};
 auto key=keyFor(p,epoch);
 bool attack=predicted[slot].active(key,p.mTickCount,eligible&&p.getItemUseDuration()==0);
 if(eligible) {
  activity.attack=attack;
  activity.guard=guardRaised(p)||p.isBlocking();
  bool mounted=p.getVehicle()!=nullptr;
  std::lock_guard lock(previewMutex);
  if(localIdentity==epic::preview::Identity{actor,dim}) {
   for(auto const& entry:hostSlots)if(entry.identity==localIdentity) {
    activity.attack|=entry.state.playingFor(localIdentity,main);
    activity.skill|=entry.state.skillLocked(localIdentity,main);
   }
   activity.skill|=dodge.active()||mover.state.busy()||whirl.holding||recallLock||dash.locked();
   // Demolition Leap remains in INACTION for the full 1 s clip after
   // its shorter input lock. Phantom Ascent releases at the 0.5 s lock.
   activity.skill|=mover.state.equipped==epic::skills::Id::demolition_leap&&mover.state.animation;
   activity.guard|=guardState.blocking();
   activity.reaction=guardState.broken||guardState.stagger||bodyRecovery.remaining;
   auto pose=epic::view::nativePose(main,off,mounted,preserveStances,katana,stance);
   activity.skill|=pose.entering;
   activity.stance=pose.holding;
  }
 }
 auto& clock=clocks[slot];
 bool owned=clock.owns(key,p.mTickCount,eligible,activity,releaseTicks.load());
 bool pass=eligible&&!owned;
 pairedHands[slot]=eligible&&owned?actor:0;
 bool prior=released[slot].exchange(pass?actor:0)!=0;
 if(prior!=pass)logger().info("EPIC_VIEW punchy={} tick={} attack={} skill={} guard={} reaction={} stance={}",
    pass,int(p.mTickCount),activity.attack,activity.skill,activity.guard,activity.reaction,activity.stance);
 return pass;
}
}
extern "C" __declspec(dllexport) int EpicFight_OwnsViewV1(std::uint32_t slot,std::uint64_t actor) noexcept {
 if(!enabled||!battle||!poses||!arms||!activeWorld()||linkedWorldEnded)return 0;
 return handview::yielded(slot,actor)?0:1;
}
