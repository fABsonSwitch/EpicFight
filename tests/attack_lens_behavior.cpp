// Hosted execution of the production FOV callback. SDK lookups below
// supply observations only. Camera correction is never reimplemented.
#include "attack_lens.hpp"
#include <string_view>
#include <atomic>
#include <optional>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <iostream>
static unsigned checks{};
#define check(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace mce {
struct UUID{
 std::string_view s;
 static UUID fromString(std::string_view x){return{x};}
 bool operator==(UUID const&)const=default;
};
}
enum class AttributeModifierOperation:int { OperationAddition,OperationMultiplyBase,OperationMultiplyTotal,OperationCap };
enum class AttributeOperands:int { OperandMin,OperandMax,OperandCurrent };
struct AttributeModifier {
 std::optional<mce::UUID> mId;
 AttributeModifierOperation mOperation{};
 float mAmount{};
 AttributeOperands mOperand{AttributeOperands::OperandCurrent};
};
std::vector<AttributeModifier> mods;
struct Attribute {
 float mDefaultValue=.1f,mCurrentValue=.1f;
 std::vector<AttributeModifier>* mModifierList=&mods;
} movement;
struct SharedAttributes {static int MOVEMENT_SPEED(){return 9;}};
struct LocalPlayer {
 bool id=true,alive=true,local=true,spectator=false,sleeping=false,flying=false,usingItem=false,attr=true;
 unsigned mTickCount{};
 bool hasRuntimeID()const{return id;}
 bool isAlive()const{return alive;}
 bool isLocalPlayer()const{return local;}
 bool isSpectator()const{return spectator;}
 bool isSleeping()const{return sleeping;}
 bool isFlying()const{return flying;}
 int getItemUseDuration()const{return usingItem?42:0;}
 struct ID {std::uint64_t rawID;};
 ID getRuntimeID()const{return{707};}
 struct Ref{Attribute* mPtr;};
 Ref getAttribute(int i)const{check(i==9);return{attr?&movement:nullptr};}
} player,other;
enum class OptionID{FieldOfViewToggle,FieldOfView};
enum class OptionType{Boolean,Float};
struct OptionInfo {OptionType mOptionType;};
struct Option {std::optional<OptionInfo> mImpl;};
struct FloatOption:Option {float mValue;};
struct BoolOption:Option {bool mValue;};
FloatOption fov{{OptionInfo{OptionType::Float}},60.f};
BoolOption toggle{{OptionInfo{OptionType::Boolean}},true};
struct IOptionRegistry {
 int mode=0;
 std::optional<Option const*> getIfValid(OptionID id)const{
  if(mode==1)return std::nullopt;
  if(mode==2)return nullptr;
  if(id==OptionID::FieldOfViewToggle)return &toggle;
  return &fov;
 }
} options;
struct Client {
 LocalPlayer* local=&player;
 LocalPlayer* camera=&player;
 LocalPlayer* target=&player;
 auto getLocalPlayer(){return local;}
 auto getCameraActor(){return camera;}
 auto getCameraTargetActor(){return target;}
 IOptionRegistry const& getOptions(){return options;}
} mClientInstance;
static bool enabled=true,battle=true,hostSwordEnabled=true,world=true;
bool activeWorld(){return world;}
static float mOFov,mFov,native;
static std::atomic_uint generation{7};
static unsigned calls{};
float origin(float,bool){++calls;return native;}
inline constexpr unsigned PLAYBACK_STATE_REPLAY_ACTIVE=4;
namespace epic::handreplay{struct State{unsigned flags;};State current;State state(){return current;}}
#define LL_TYPE_INSTANCE_HOOK(hook,pri,cls,addr,ret,...) ret hook(__VA_ARGS__)
#pragma warning(push)
#pragma warning(disable:4459)
#include "attack_lens.inl"
#pragma warning(pop)
using Op=AttributeModifierOperation;
using Oper=AttributeOperands;
static auto attack=mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff93");
static auto heavy=mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff92");
static auto sprint=mce::UUID::fromString("d208fc00-42aa-4aad-9276-d5446530de43");
static auto unknown=mce::UUID::fromString("unidentified movement");
static void base(){
 generation.fetch_add(1);mods.clear();movement={};options={};
 mClientInstance={};player={};other={};world=enabled=battle=hostSwordEnabled=true;
 epic::handreplay::current.flags=0;fov={{OptionInfo{OptionType::Float}},60.f};toggle={{OptionInfo{OptionType::Boolean}},true};
}
static float query(float a=1.f,bool variable=true){
 auto before=calls;auto got=attackview::AttackFov(a,variable);check(calls==before+1);return got;
}
static void run(float gain,bool longSword){
 base();
 auto weight=longSword?.8f:1.f;
 mFov=.5f+gain*weight;float expected=mFov;
 // Native sprint amount and operation from 08:05:08, tick 1679. Change
 // sprint both while locked and just after recovery, also while stationary.
 for(unsigned tick=0;tick<89;++tick){
  player.mTickCount=tick;
  bool fast=(tick>=4&&tick<=12)||(tick>=18&&tick<31)||(tick>=55&&tick<=70);
  bool locked=(tick>=9&&tick<=21)||(tick>=40&&tick<=55);
  mods.clear();
  if(longSword)mods.push_back({heavy,Op::OperationAddition,-.02f});
  if(fast)mods.push_back({sprint,Op::OperationMultiplyTotal,.3f});
  if(locked)mods.push_back({attack,Op::OperationMultiplyTotal,-1.f});
  auto ratio=weight*(fast?1.3f:1.f);
  movement.mCurrentValue=locked?0:.1f*ratio;
  mOFov=mFov;
  mFov=.5f*(mFov+.5f+(locked?0:gain*ratio));
  auto prior=expected;
  expected=.5f*(expected+.5f+gain*ratio);
  for(float alpha:{0.f,.17f,.51f,.69f,1.f}){
   native=fov.mValue*std::lerp(mOFov,mFov,alpha);
   check(query(alpha,false)==native);
   auto got=query(alpha);
   auto goal=fov.mValue*std::lerp(prior,expected,alpha);
   if(std::abs(got-goal)>.02f)std::printf("tick=%u a=%g got=%g goal=%g\n",tick,alpha,got,goal);
   check(std::abs(got-goal)<.02f);
   check(query(alpha)==got);
  }
 }
}
static void skipTest(int test) {
 base();
 mOFov=mFov=1.1f;native=66;check(query()==66);
 ++player.mTickCount;
 mods.push_back({attack,Op::OperationMultiplyTotal,-1.f});
 movement.mCurrentValue=0;
 mFov=.8f;native=48;
 bool variable=true;
 switch(test){
 case 0:enabled=false;break;
 case 1:battle=false;break;
 case 2:hostSwordEnabled=false;break;
 case 3:world=false;break;
 case 4:mClientInstance.local=nullptr;break;
 case 5:player.id=false;break;
 case 6:player.alive=false;break;
 case 7:player.local=false;break;
 case 8:player.spectator=true;break;
 case 9:player.sleeping=true;break;
 case 10:player.usingItem=true;break;
 case 11:mClientInstance.camera=&other;break;
 case 12:mClientInstance.camera=nullptr;mClientInstance.target=nullptr;break;
 case 13:player.flying=true;break;
 case 14:player.attr=false;break;
 case 15:toggle.mValue=false;break;
 case 16:options.mode=1;break;
 case 17:options.mode=2;break;
 case 18:toggle.mImpl.reset();break;
 case 19:fov.mImpl.reset();break;
 case 20:toggle.mImpl->mOptionType=OptionType::Float;break;
 case 21:fov.mImpl->mOptionType=OptionType::Boolean;break;
 case 22:epic::handreplay::current.flags=PLAYBACK_STATE_REPLAY_ACTIVE;break;
 case 23:variable=false;break;
 case 24:native=12;break; // independent zoom
 case 25:movement.mCurrentValue=.08f;break;
 case 26:movement.mDefaultValue=0;break;
 case 27:mods[0].mAmount=-.99f;break;
 case 28:mods[0].mOperation=Op::OperationAddition;break;
 case 29:mods[0].mId=unknown;break;
 case 30:mods.push_back({unknown,Op::OperationMultiplyTotal,.2f});break;
 case 31:mods.push_back({unknown,Op::OperationMultiplyTotal,-.15f});break;
 case 32:mods.push_back({heavy,Op::OperationMultiplyTotal,-.02f});break;
 case 33:mods.push_back({sprint,Op::OperationAddition,.3f});break;
 case 34:mods.clear();movement.mCurrentValue=.1f;break;
 case 35:generation.fetch_add(1);break;
 case 36:player.mTickCount=25;break;
 default:std::exit(3);
 }
 check(query(1.f,variable)==native);
}
static auto boost=mce::UUID::fromString("91aeaa56-376b-4498-935b-2f7f68070635");
static auto slow=mce::UUID::fromString("7107de5e-7ce8-4030-940e-514c1f160890");
static void trace(){
 std::ifstream input("tests/attack_lens_effects.txt");
 base();
 unsigned count=0,locked;
 float ratio,alpha,goal,worst{};
 while(input>>player.mTickCount>>locked>>ratio>>mOFov>>mFov>>alpha>>native>>goal){
  ++count;
  movement.mCurrentValue=locked?0.f:.1f*ratio;
  mods.clear();
  mods.push_back({ratio>1?boost:slow,Op::OperationMultiplyTotal,ratio>1?.2f:-.15f});
  if(locked)mods.push_back({attack,Op::OperationMultiplyTotal,-1.f});
  auto got=query(alpha);
  worst=std::max(worst,std::abs(got-goal));
  if(std::abs(got-goal)>.01f)std::printf("effect=%g tick=%u expected=%g got=%g\n",ratio,player.mTickCount,goal,got);
  check(std::abs(got-goal)<.01f);
 }
 check(count==64);
 std::printf("Effect archive %u rows max correction error %.7g deg\n",count,worst);
}
static void effects(float gain,float fast,float penalty,float weight,float sprinting){
 base();
 const float ratio=(1+fast)*(1+penalty)*weight*sprinting;
 const float target=.5f+gain*ratio;
 if(target>1.699f||target<.61f)return;
 float desired=target;
 mFov=target;
 for(unsigned i=0;i<43;++i){
  player.mTickCount=i;
  bool locked=(i>=4&&i<20);
  mods.clear();
  if(weight!=1.f)mods.push_back({heavy,Op::OperationAddition,-.02f});
  if(penalty)mods.push_back({slow,Op::OperationMultiplyTotal,penalty});
  if(locked)mods.push_back({attack,Op::OperationMultiplyTotal,-1.f});
  if(fast)mods.push_back({boost,Op::OperationMultiplyTotal,fast});
  if(sprinting!=1.f)mods.push_back({sprint,Op::OperationMultiplyTotal,.3f});
  movement.mCurrentValue=locked?0.f:.1f*ratio;
  mOFov=mFov;mFov=.5f*(mFov+(locked?.5f:target));
  for(float a:{0.f,.37f,.92f,1.f}){
   native=fov.mValue*std::lerp(mOFov,mFov,a);
   auto got=query(a);
   check(std::abs(got-fov.mValue*desired)<.02f);
  }
 }
}
static void malformed(){
 for(auto mod:{
   AttributeModifier{attack,Op::OperationMultiplyTotal,-1.f,Oper::OperandMax},
   AttributeModifier{sprint,Op::OperationMultiplyTotal,.3f,Oper::OperandMin},
   AttributeModifier{boost,Op::OperationMultiplyTotal,-.15f},
   AttributeModifier{slow,Op::OperationMultiplyTotal,.2f},
   AttributeModifier{boost,Op::OperationAddition,.2f},
   AttributeModifier{slow,Op::OperationCap,-.15f},
   AttributeModifier{slow,Op::OperationMultiplyTotal,-1.f}}){
  base();
  mOFov=mFov=1.1f;native=66;check(query()==66);
  ++player.mTickCount;mods.push_back({attack,Op::OperationMultiplyTotal,-1.f});
  mods.push_back(mod);movement.mCurrentValue=0;
  mFov=.8f;native=48;
  check(query()==native);
 }
}
int main(){
 for(float gain:{.5f,.6f})for(bool great:{true,false})run(gain,great);
 for(int i=0;i<=36;++i)skipTest(i);
 trace();malformed();
 for(float gain:{.5f,.6f})for(float plus:{0.f,.2f,.4f})for(float minus:{0.f,-.15f,-.3f})
 for(float weight:{1.f,.8f})for(float sprinting:{1.f,1.3f})effects(gain,plus,minus,weight,sprinting);
 std::printf("PASS %u assertions, 4 sprint + weight trajectories, 72 effect combinations, 37 bypasses, 7 malformed modifiers\n",checks);
}
