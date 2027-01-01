// Optional progression provider. The game owns all players, tags and slots.
// Registration and dispatch share a lock so disabling a provider waits for
// any callback already running before its code can be unloaded.
namespace progression {
using namespace epic::skills;
static std::recursive_mutex callbacks;
static EpicFightHostTick tickFn{};
static EpicFightPlayerKill killFn{};
static void tick(ServerPlayer& p){
 std::lock_guard lock(callbacks);
 if(tickFn)tickFn(&p);
}
static void killed(ServerPlayer& p,Actor& victim){
 std::lock_guard lock(callbacks);
 if(killFn)killFn(&p,&victim);
}
static Entry const* find(ServerPlayer* player,char const* id){
 if(!player||!id||!enabled||!activeWorld()||player->isClientSide())return nullptr;
 std::string_view name(id);
 if(!name.starts_with("epicfight:"))return nullptr;
 name.remove_prefix(10);
 for(auto const& entry:entries)if(entry.name==name)return &entry;
 return nullptr;
}
static Slot occupied(Loadout const& s,Id id){
 for(unsigned i=0;i<unsigned(Slot::count);++i)if(s.equipped(Slot(i))==id)return Slot(i);
 return Slot::count;
}
static int has(ServerPlayer* p,char const* id){
 auto e=find(p,id);
 return e&&p->hasTag(learned(*e));
}
static int equipped(ServerPlayer* p,char const* id){
 auto e=find(p,id);
 return e&&occupied(skillmenu::read(*p),e->id)!=Slot::count;
}
static int grant(ServerPlayer* p,char const* id,int autoEquip){
 auto e=find(p,id);
 if(!e)return 0;
 if(p->hasTag(learned(*e)))return 1;
 if(autoEquip){
  auto s=skillmenu::read(*p);
  auto slot=e->slot;
  if(passive(slot)){
   slot=Slot::count;
   for(auto test:passives)if(s.get(test).id==Id::none){slot=test;break;}
  }
  if(slot!=Slot::count&&s.get(slot).id==Id::none)
   return skillmenu::changeSkill(*p,skillmenu::Operation::add,slot,e);
 }
 if(!p->addTag(learned(*e)))return 0;
 skillSessions[p->getUuid()].hidden&=~bit(e->id);
 return 1;
}
static int revoke(ServerPlayer* p,char const* id){
 auto e=find(p,id);
 if(!e)return 0;
 auto slot=occupied(skillmenu::read(*p),e->id);
 if(slot!=Slot::count)return skillmenu::changeSkill(*p,skillmenu::Operation::remove,slot,e);
 return !p->hasTag(learned(*e))||p->removeTag(learned(*e));
}
static int change(ServerPlayer* p,char const* key,int n){
 auto e=find(p,key);
 if(!e||!p->isAlive()||p->isSpectator()||n< -1||n>3)return 0;
 auto state=skillmenu::read(*p);
 if(!state.knows(e->id))return 0;
 auto slot=n<0?occupied(state,e->id):n==0?e->slot:passives[n-1];
 if(slot==Slot::count||(n>=0&&passive(e->slot)!=(n>0)))return 0;
 auto tick=std::uint64_t(p->getLevel().getCurrentTick().tickID);
 auto const& current=state.get(slot);
 if(!p->isCreative()&&current.until>tick)return -int(current.until-tick);
 if(n<0){
  if(!p->removeTag(current.tag))return 0;
  skillSessions[p->getUuid()].replace(slot,Id::none,tick);
  skillmenu::refresh(*p,skillmenu::read(*p));
 }else{
  if(!state.allowed(e->id,tick,p->isCreative(),Id::none,slot))return 0;
  skillmenu::select(*p,e->id,-1,slot);
 }
 return skillmenu::read(*p).equipped(slot)==(n<0?Id::none:e->id);
}
static constexpr EpicFightApi api{
 1,sizeof(EpicFightApi),has,grant,revoke,
 []()->int{if(!enabled||!activeWorld())return 0;skillsPressed=nowMillis();return 1;},
 [](EpicFightHostTick fn){
  std::lock_guard lock(callbacks);
  tickFn=fn;
  treeRegistered=fn!=nullptr;
  treeProvider=false;
  bookPressed=0;
  if(!fn)treeOpen=false;
  logger().info("EPIC_SKILL progression={}",fn?"tree":"books");
 },
 [](EpicFightPlayerKill fn){std::lock_guard lock(callbacks);killFn=fn;},
 []()->int{return enabled&&inputActive&&!skillpanel::opened&&!tps::editing&&!wheel::opened&&activeWorld();},
 [](int open){treeOpen=open!=0;},equipped,change,
 []()->void const*{return treeScene?tps::dialog.load():nullptr;},
 [](ServerPlayer* player,int number,char const** key)->int{
  if(!key||!player||number<1||number>int(passives.size())||player->isClientSide())return -1;
  auto state=skillmenu::read(*player);
  auto slot=passives[number-1];
  auto entry=lookup(state.equipped(slot));
  *key=entry?entry->name.data():nullptr;
  auto tick=std::uint64_t(player->getLevel().getCurrentTick().tickID);
  auto until=state.get(slot).until;
  return !player->isCreative()&&until>tick?int(until-tick):0;
 },
 []()->int{return enabled&&worldWeapons&&treeProvider;},
 []()->int{return treeOpen.load();}
};
}
extern "C" __declspec(dllexport) EpicFightApi const* EpicFight_GetApi(uint32_t minimum){
 return minimum<=progression::api.version?&progression::api:nullptr;
}

// Bit 0 owns the rear pivot. Bit 1 reserves modal input or TPS Setup.
// Actor zero is the modal input query. Never report a shoulder for it.
extern "C" __declspec(dllexport) std::uint32_t EpicFight_CameraV1(
 std::uint32_t slot,std::uint64_t actor) noexcept {
 if(!enabled||slot>=4)return 0;
 if(!actor)return slot==0&&(tps::editing||skillpanel::opened||wheel::opened||treeOpen||treeScene)?2u:0u;
 auto const& state=targetState;
 if(state.owner.actor!=actor||state.cameraSlot!=slot||state.gen!=generation.load())return 0;
 if(tps::editing)return 2u;
 return inputActive&&(state.shoulder||state.samplingShoulder)?1u:0u;
}

// Optional view ownership query, independent of the progression ABI.
extern "C" __declspec(dllexport) int EpicFight_InCombatV1() noexcept {
 return enabled.load() && battle.load() ? 1 : 0;
}

// The open wheel owns modal input. This query only covers the accepted
// body animation and its release. Actor zero asks about the local gesture.
extern "C" __declspec(dllexport) int EpicFight_EmoteV1(std::uint64_t actor) noexcept {
 return enabled.load() && poses.load() && wheel::playback.owns(actor) ? 1 : 0;
}
