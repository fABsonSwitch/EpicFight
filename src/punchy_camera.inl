// Keep camera switching on the local client. The server disconnect event
// only sets linkedWorldEnded. No player or option pointers survive a call.
namespace combatCamera {
static epic::mode::Perspective state{};
static std::mutex mutex;
static std::atomic<bool> watching{};

static bool requested(){
 HMODULE mod{};
 if(!GetModuleHandleExW(0,L"fABsPunchy.dll",&mod))return false;
 using Query=int(*)();
 auto query=reinterpret_cast<Query>(GetProcAddress(mod,"Punchy_AutoPerspectiveV1"));
 // Retain the existing Epic preference with a pre-camera Punchy build.
 bool enabledHere=query?query()==1:autoPerspective.load();
 FreeLibrary(mod);
 return enabledHere;
}

static bool movesSampling(){
 HMODULE mod{};
 if(!GetModuleHandleExW(0,L"fABsPunchyMoves.dll",&mod))return false;
 using Query=std::uint32_t(*)();
 auto query=reinterpret_cast<Query>(GetProcAddress(mod,"PunchyMoves_CameraProbeV1"));
 bool probing=query&&query()==1;
 FreeLibrary(mod);
 return probing;
}

static bool claimed(LocalPlayer& player){
 HMODULE mod{};
 if(!GetModuleHandleExW(0,L"fABsPunchyMoves.dll",&mod))return false;
 using Query=std::uint32_t(*)(std::uint32_t,std::uint64_t,std::int32_t);
 auto query=reinterpret_cast<Query>(GetProcAddress(mod,"PunchyMoves_ViewV1"));
 bool owns=!query||!player.hasRuntimeID()||
  epic::mode::Perspective::claimed(query(0,player.getRuntimeID().rawID,player.mTickCount));
 FreeLibrary(mod);
 return owns;
}

static void apply(IClientInstance& client,bool wanted,bool other){
 std::lock_guard lock(mutex);
 auto& options=client.getOptions();
 int before=options.getPlayerViewPerspective();
 int after=state.update(before,wanted,other);
 watching=state.active;
 if(before!=after){
  options.setPlayerViewPerspective(after);
  logger().info("EPIC_COMBAT_CAMERA from={} to={}",before,after);
 }
}

static void reset(){
 std::lock_guard lock(mutex);
 state={};watching=false;
}

static void release(IClientInstance& client){
 if(!watching||unsigned(client.getClientSubId())!=0)return;
 auto* player=client.getLocalPlayer();
 apply(client,false,player&&claimed(*player));
}

static void sync(LocalPlayer& player,bool combat){
 if(unsigned(player.getClientSubId())!=0||tps::editing)return;
 bool wanted=combat&&enabled&&hostCombat&&!linkedWorldEnded&&requested();
 if(wanted||watching)apply(player.mClient,wanted,claimed(player));
}

static void observe(IClientInstance& client){
 if(!watching||unsigned(client.getClientSubId())!=0)return;
 auto* player=client.getLocalPlayer();
 if(linkedWorldEnded||!hostCombat||!battle||!player){
  release(client);
  return;
 }
 if(tps::editing)return;
 std::lock_guard lock(mutex);
 state.observe(client.getOptions().getPlayerViewPerspective());
}

static void shutdown(){
 if(!watching)return;
 if(auto client=ll::service::getClientInstance())release(*client);
 reset();
}
} // namespace combatCamera
