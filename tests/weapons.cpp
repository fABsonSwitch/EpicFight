#include "locomotion.hpp"
#include "guard.hpp"
#include "stun.hpp"
#include "impact.hpp"
#include "skills.hpp"
#include "armor_damage.hpp"
#include "dodge.hpp"
#include "mover.hpp"
#include "skill_loot.hpp"
#include "innate.hpp"
#include "arsenal.hpp"
#include "targeted_sword.hpp"
#include "first_person.hpp"
#include "weapons.hpp"
#include "weapon_tooltip.hpp"
#include "weapon_preview.hpp"
#include "render_snapshot.hpp"
#include <cassert>
#include <bitset>
#include <utility>
using namespace epic::weapons;
static void heldMovement(){
 using Vector=std::pair<float,float>;
 using Flags=std::bitset<27>;
 struct State {
  enum class Flag{UpLeft=9,Right=16};
  std::optional<Vector> mAnalogMoveVector{Vector{.25f,1.f}};
  std::optional<Flags> mFlagValues{Flags{}};
 };
 struct Input {
  enum class Flag{MoveInputStateLocked=6};
  std::optional<Vector> mMove{Vector{.25f,1.f}};
  std::optional<Flags> mFlagValues{Flags{}};
  std::optional<State> mInputState{State{}},mRawInputState{State{}};
 } input,replacement;
 struct Physical {
  std::optional<Vector> mRawMove{Vector{.25f,1.f}};
  std::optional<State> mRawInput{State{}};
 } physical;
 auto* live=&input;
 auto* raw=&physical;
 auto travel=[&](auto tick){
  epic::movement::maskedTravel([&]{return live;},[&]{return raw;},tick);
 };
 for(unsigned bit=9;bit<=16;++bit){
  for(auto* s:{&*input.mInputState,&*input.mRawInputState,&*physical.mRawInput})
   s->mFlagValues->reset().set(bit).set(0);
  input.mFlagValues->set(6,bit%2);
  for(int t=0;t<15;++t){
   travel([&]{
    assert(input.mFlagValues->test(6)&&*input.mMove==Vector{}&&*physical.mRawMove==Vector{});
    for(auto* s:{&*input.mInputState,&*input.mRawInputState,&*physical.mRawInput}){
     assert(!s->mFlagValues->test(bit)&&s->mFlagValues->test(0)&&*s->mAnalogMoveVector==Vector{});
     s->mFlagValues->set(7);
    }
   });
   assert(input.mFlagValues->test(6)==bool(bit%2));
   assert(*input.mMove==Vector(.25f,1.f)&&*physical.mRawMove==*input.mMove);
   for(auto* s:{&*input.mInputState,&*input.mRawInputState,&*physical.mRawInput})
    assert(s->mFlagValues->test(bit)&&s->mFlagValues->test(7)&&*s->mAnalogMoveVector==*input.mMove);
  }
 }
 raw=nullptr;
 try{travel([]{throw 1;});}catch(int){}
 assert(*input.mMove==Vector(.25f,1.f)&&!input.mFlagValues->test(6));
 *replacement.mMove=Vector{};
 travel([&]{live=&replacement;});
 assert(*replacement.mMove==Vector{}&&!replacement.mRawInputState->mFlagValues->any());
 live=nullptr;
 bool ran=false;
 travel([&]{ran=true;});
 assert(ran);
}
int main(){
 for(double drift:{-.1765,-.0693,.0254,.0955,.1765}){
  for(unsigned tick=1;tick<=6;++tick){
   double adjust=epic::movement::openingStrafe(drift,tick,true,false);
   assert(std::abs(adjust)<=.035&&std::abs(drift+adjust)<=std::abs(drift));
   drift+=adjust;
  }
  assert(std::abs(drift)<.003);
 }
 assert(!epic::movement::openingStrafe(.08,2,false,false));
 assert(!epic::movement::openingStrafe(.08,2,true,true));
 assert(!epic::movement::openingStrafe(.08,7,true,false));
 assert(!epic::movement::openingStrafe(.30,2,true,false));
 {
  using epic::tooltip::describe;
  using epic::tooltip::skill;
  using epic::tooltip::detail;
  using F=epic::weapons::Family;
  assert(skill("minecraft:iron_sword",F::SWORD).name=="Dancing Edge");
  assert(skill("minecraft:iron_sword",F::unknown).name=="Sweeping Edge");
  assert(skill("epicfight:iron_spear",F::SHIELD).name=="Heartpiercer");
  assert(skill("epicfight:iron_spear",F::unknown).name=="Grasping Spire");
  assert(skill("epicfight:iron_dagger",F::DAGGER).name=="Blade Rush");
  assert(skill("minecraft:trident",F::unknown).name=="Grasping Spire");
  assert(skill("minecraft:trident",F::SHIELD).name=="Grasping Spire");
  assert(skill("minecraft:trident",F::unknown,epic::innate::TridentSkill::tsunami).name=="Tsunami");
  auto tempo=skill("epicfight:iron_tachi",F::unknown);
  assert(detail(tempo,"Left Shift",false).find("Left Shift")!=std::string::npos);
  assert(detail(tempo,"Left Shift",true).find("Rushing Tempo")!=std::string::npos);
  assert(detail(tempo,"",true).empty()&&detail({},"K",false).empty());
  using F=epic::weapons::Family;
  assert(describe("minecraft:apple",{},0).empty());
  assert(describe("minecraft:air",{},0).empty());
  auto spear=describe("epicfight:iron_spear",{F::SHIELD},0);
  assert(spear.find("One Handed")!=spear.npos&&spear.find("12% Armor Negation")!=spear.npos);
  assert(spear.find("2.8 Impact")!=spear.npos&&spear.find("Hit 2 Enemies")!=spear.npos);
  auto both=describe("epicfight:iron_spear",{},0);
  assert(both.find("1.20 Attack Speed")!=both.npos);
  epic::tooltip::Passives bonuses{45,1,9,{epic::skills::bit(epic::skills::Id::berserker)}};
  assert(!bonuses.forPlayer(46,1,9).mask&&!bonuses.forPlayer(45,2,9).mask&&!bonuses.forPlayer(45,1,10).mask);
  auto wounded=describe("minecraft:diamond_sword",{.traits=bonuses.forPlayer(45,1,9),.hp=10,.maxHp=20},0);
  assert(wounded.find("2.00 Attack Speed")!=both.npos);
  // A disconnected or dead actor must not lend its cached traits to a
  // new player with the same runtime identity in the same world.
  bonuses.retireActor(0);bonuses.retireActor(46);
  assert(bonuses.forPlayer(45,1,9).mask);
  bonuses.retireActor(45);
  assert(!bonuses.forPlayer(45,1,9).mask);
  bonuses={45,1,9,{epic::skills::bit(epic::skills::Id::berserker)}};
  assert(bonuses.forPlayer(45,1,9).mask);
  auto weighted=describe("epicfight:diamond_greatsword",{.weight=85},0);
  assert(weighted.find("0.96 Attack Speed")!=weighted.npos);
  assert(describe("minecraft:wooden_axe",{.weight=90},0).find("0.80 Attack Speed")!=both.npos);
  assert(both.find("Two Handed")!=both.npos&&both.find("Hit 4 Enemies")!=both.npos);
  assert(both.find("Armor Negation")==both.npos);
  auto tachi=describe("epicfight:iron_tachi",{},2);
  assert(tachi.find("3.1 Impact")!=tachi.npos);
  assert(describe("epicfight:iron_dagger",{F::DAGGER},0).find("Hit 2 Enemies")!=tachi.npos);
  assert(describe("minecraft:bow",{},0).find("Ranged")!=tachi.npos);
 }
 heldMovement();
 using epic::dodge::sampledDirection;
 using epic::dodge::tap;
 enum class Cause { EntityAttack, Projectile, RamAttack, Charging, MaceSmash, Thorns,
                    Magic, EntityExplosion, Fireworks, Fall, SonicBoom, Void, BlockExplosion, Override };
 for(auto cause:{Cause::Projectile,Cause::EntityAttack,Cause::SonicBoom}){
  assert(epic::stun::blocksProne(cause,true,false));
  assert(!epic::stun::blocksProne(cause,false,false));
  assert(!epic::stun::blocksProne(cause,true,true));
 }
 for(auto cause:{Cause::Magic,Cause::EntityExplosion,Cause::BlockExplosion,Cause::Fireworks,Cause::Void,Cause::Override})
  assert(!epic::stun::blocksProne(cause,true,false));
 for(auto cause:{Cause::EntityAttack,Cause::Projectile,Cause::RamAttack,
                 Cause::Charging,Cause::MaceSmash,Cause::Thorns}){
  assert(epic::dodge::accepts(cause,true));
  assert(!epic::dodge::accepts(cause,false));
 }
 for(auto cause:{Cause::Magic,Cause::EntityExplosion,Cause::Fireworks,
                 Cause::Fall,Cause::SonicBoom,Cause::Void})
  assert(!epic::dodge::accepts(cause,true));
 static_assert(sampledDirection(0,0,tap("key.back")).backward);
 static_assert(!sampledDirection(1,0,tap("key.back")).backward);
 static_assert(!sampledDirection(0,0,tap("key.back")|tap("key.forward")).backward);
 static_assert(sampledDirection(0,0,tap("key.back")|tap("key.left")).offset==45);
 static_assert(sampledDirection(0,0,tap("key.right")).side==-1);
 static_assert(!sampledDirection(0,0,0).backward);
 // DynamicAnimation.putOnPlayer ticks immediately. AnimationPlayer
 // advances by 0.05f and changes clips on strict overshoot. ServerAnimator
 // publishes the current state before installing the next animation.
 constexpr auto javaTicks=[](float clip){
  unsigned count=0;
  float clock=0;
  do{clock+=.05f;++count;}while(clock<=clip);
  return count;
 };
 for(float clip:{.35f,.6f,.6333f}){
  unsigned protectedTicks=javaTicks(.1f)-1+javaTicks(clip);
  for(unsigned t=0;t<20;++t)assert(epic::dodge::evades(t,.1+clip)==(t<protectedTicks));
 }
 {
  float body=0;
  for(unsigned t=0;t<16;++t){
   if(t>=javaTicks(.1f)-1)body+=.05f;
   assert(epic::dodge::locksActions(t,.1+.35f,true)==(body<.2f));
   assert(epic::dodge::locksActions(t,.1+.6333f,false)==(t<15));
   assert(epic::dodge::locksActions(t,.1+.6f,false)==(t<14));
  }
 }
 static_assert(epic::dodge::evades(0,.7333)&&epic::dodge::evades(1,.7333));
 static_assert(epic::dodge::evades(13,.1+.6f)&&!epic::dodge::evades(14,.1+.6f));
 static_assert(epic::dodge::evades(8,.1+.35f)&&!epic::dodge::evades(9,.1+.35f));
 static_assert(epic::dodge::evades(14,.7333)&&!epic::dodge::evades(15,.7333));
 static_assert(epic::dodge::sampleTime(2,.7333)==0.&&epic::dodge::sampleTime(3,.7333)>.049);
 {
  using epic::movement::ladderYaw;
  static_assert(ladderYaw(2)==0.f&&ladderYaw(3)==180.f);
  static_assert(ladderYaw(4)==-90.f&&ladderYaw(5)==90.f);
  static_assert(!ladderYaw(0)&&!ladderYaw(1)&&!ladderYaw(6));
  epic::movement::BodyRecovery body;
  for(int i=0;i<12;++i)assert(body.next(true,true,false,i==0)=="biped/combat/hit_on_mount");
  assert(body.next(true,true,false,false).empty());
  assert(!body.next(true,true,false,true).empty());
  assert(body.next(true,false,false,false).empty());
  for(int i=0;i<17;++i)assert(body.next(true,false,i==0,false)=="biped/living/landing");
  assert(body.next(true,false,false,false).empty());
  assert(!body.next(true,true,false,true).empty());
  assert(body.next(false,true,false,false).empty());
  assert(body.next(true,true,false,false).empty());
  for(unsigned i=0;i<6;++i)assert(body.next(true,false,false,i?0:6)=="biped/combat/player_hit");
  assert(body.next(true,false,false,0).empty());
  assert(body.next(true,false,false,7)=="biped/combat/player_hit");
  assert(body.next(true,false,false,1)=="biped/combat/player_hit");
  assert(body.next(true,false,false,0).empty());
  assert(body.next(true,false,true,5)=="biped/living/landing");
  assert(body.next(true,false,false,5)=="biped/combat/player_hit");
  assert(body.next(true,true,false,0).empty());
  for(unsigned i=0;i<17;++i)assert(body.next(true,false,false,i?0:17,i==0)=="biped/combat/player_hit_long");
  assert(body.next(true,false,false,0).empty());
  assert(body.next(true,true,false,17,true)=="biped/combat/hit_on_mount");
  assert(body.next(true,false,false,4)=="biped/combat/player_hit");
  for(unsigned i=0;i<49;++i)assert(body.next(true,false,false,i?0:49,true,true)=="biped/combat/player_knockdown");
  assert(body.next(true,false,false,0).empty());
  static_assert(!epic::dodge::bounds(1,.7,false,true).height);
  static_assert(!epic::dodge::bounds(14,.7,false,true).height);
  static_assert(epic::dodge::bounds(2,.7333,false,false).height==.8f);
  static_assert(epic::dodge::bounds(2,.45,true,true).height==1.65f);
  constexpr auto wakeBox=epic::dodge::bounds(2,.7,false,true);
  static_assert(wakeBox.width==.8f&&wakeBox.height==.6f);
  struct Point{float x,y,z;};
  struct {Point min,max;} box{{-.3f,1,-.3f},{.3f,2.8f,.3f}};
  auto againstWall=epic::dodge::fit({.6f,1.8f},wakeBox,box,[](auto b){return b.max.x>.3f;});
  assert(againstWall.width==.6f&&againstWall.height==.6f);
  auto clearSpace=epic::dodge::fit({.6f,1.8f},wakeBox,box,[](auto b){return b.min.y<=1.f||b.max.z>.41f;});
  assert(clearSpace.width==.8f&&clearSpace.height==.6f);
  epic::dodge::resize(box,wakeBox);
  assert(box.min.x==-.4f&&box.max.y==1.6f);
  box.min.z+=2;box.max.z+=2;box.min.y+=1;
  epic::dodge::resize(box,{.6f,1.8f});
  assert(box.max.z==2.3f&&box.min.y==2&&box.max.y==3.8f);
  static_assert(!epic::dodge::canWake(34)&&epic::dodge::canWake(33)&&!epic::dodge::canWake(0));
  for(int f:{-1,0,1})for(int l:{-1,0,1}){
   auto wake=epic::dodge::wakeDirection(epic::dodge::direction(f,l));
   assert(wake.offset==(l<0?90:-90));
  }
  epic::movement::TidalLanding fall;
  assert(!fall.tick(true,false,false)&&!fall.tick(true,true,false));
  fall.advance(.25,.34,false);
  assert(!fall.tick(true,true,true));
  fall.advance(.34,.39,true);
  assert(!fall.tick(true,true,true)&&!fall.tick(true,false,true));
  assert(!fall.tick(true,false,false)&&fall.tick(true,true,false));
  assert(!fall.tick(true,true,false));
  fall.advance(.30,.35,true);
  assert(!fall.tick(true,true,false)&&!fall.armed);
  fall.advance(.30,.35,false);
  assert(!fall.tick(false,false,true)&&!fall.tick(true,true,false));
  epic::movement::Climb climb;
  assert(climb.tick(0.,false)==0.f);
  assert(climb.tick(.04,false)==1.f);
  assert(climb.tick(0.,false)==-1.f);
  assert(climb.tick(.039,false)==0.f);
  assert(climb.tick(0.,false)==0.f);
  assert(climb.tick(-.15,true)==1.f);
  assert(climb.tick(-.15,false)==0.f);
  assert(climb.tick(NAN,false)==0.f&&!climb.initialized);
  epic::movement::Stride stride;
  assert(stride.tick(10.,-5.,false)==1.f);
  assert(stride.tick(10.25,-5.,true)==1.f&&stride.speed==.4f);
  assert(std::abs(stride.tick(10.5,-5.,false)-.64f*1.16f)<1.e-6f);
  for(int i=1;i<=40;++i)stride.tick(10.5,-5.+.3*i,false);
  assert(std::abs(stride.tick(10.5,7.3,false)-1.16f)<1.e-6f);
  assert(std::abs(stride.tick(10.5,7.3,false)-.6f*1.16f)<1.e-6f);
  assert(stride.tick(100.,0.,false)==1.f&&stride.speed==0.f);
  assert(stride.tick(NAN,0.,false)==1.f&&!stride.initialized);
  stride.tick(0.,0.,false);
  for(int i=1;i<=40;++i)stride.tick(i*.03,i*.04,false);
  assert(std::abs(stride.speed-.2f)<1.e-6f);
 }
 {
  using namespace epic::impact;
  static_assert(mobHit("minecraft:iron_sword","biped/combat/mob_onehand2").particle==Kind::blade);
  static_assert(mobHit("minecraft:iron_axe","illager/swing_axe").particle==Kind::blade);
  static_assert(mobHit("","zombie/attack1").particle==Kind::blunt);
  static_assert(mobHit("minecraft:rotten_flesh","zombie/attack1").particle==Kind::blunt);
  static_assert(damagingContact(true,false,false)&&!damagingContact(false,false,false));
  static_assert(!damagingContact(true,true,false)&&!damagingContact(true,false,true));
  constexpr auto stab=epic::impact::select("epicfight:iron_longsword","biped/skill/sharp_stab");
  static_assert(stab.particle==Kind::blunt&&!stab.bluntSound);
  constexpr auto shovel=epic::impact::select("minecraft:iron_shovel","biped/combat/axe_auto1");
  static_assert(shovel.particle==Kind::blade&&shovel.bluntSound);
  static_assert(epic::impact::select("epicfight:glove","biped/combat/fist_airslash").particle==Kind::blade);
  static_assert(epic::impact::select("","biped/combat/fist_airslash").particle==Kind::blunt);
  static_assert(epic::impact::select("epicfight:glove","biped/skill/relentless_combo").particle==Kind::blunt);
  static_assert(epic::impact::select("epicfight:glove","biped/combat/fist_auto2").particle==Kind::blunt);
  static_assert(epic::impact::select("epicfight:iron_dagger","biped/skill/eviscerate_second").particle==Kind::eviscerate);
  static_assert(epic::impact::select("minecraft:diamond_sword","biped/skill/revelation_normal").bluntSound);
  unsigned airClips=0;
  for(auto const& phase:epic::arsenal::phases){
   auto fx=epic::impact::select("epicfight:iron_spear",phase.clip);
   if(phase.clip.ends_with("_airslash")){assert(fx.criticals==15);++airClips;}
   else assert(!fx.criticals);
  }
  assert(airClips==12);
  Cue hit{Kind::blade,{{-2.,1.,4.},{.3,1.,.3}},90.,7,2,5,100};
  auto recall=hit;recall.centered=true;
  auto center=recall.origin([]{return .8;});
  assert(center.x==-2.&&center.y==1.4&&center.z==4.);
  auto point=hit.origin([]{return .5;});
  assert(point.x==-2.&&point.y==1.5&&point.z==4.&&hit.feet().y==0.);
  assert(hit.current(7,2,5,350)&&!hit.current(7,2,5,351));
  assert(!hit.current(6,2,5,120)&&!hit.current(7,1,5,120)&&!hit.current(7,2,6,120));
  Batch queue,client;
  assert(queue.push(hit));hit.body.center.x=3;assert(queue.push(hit));
  hit.kind=Kind::blunt;assert(queue.push(hit));
  assert(hit.origin([]{return .5;}).y==1.25);
  hit.kind=Kind::eviscerate;
  assert(hit.origin([]{return .8;}).y==1.);
  assert(std::abs(hit.burst().x-10.)<1.e-6&&std::abs(hit.burst().z)<1.e-6);
  queue.take(client);
  assert(!queue.count&&client.count==3&&client.cues[0].body.center.x==-2.);
  assert(client.cues[1].body.center.x==3&&client.cues[2].kind==Kind::blunt);
  queue.take(client);assert(!client.count);
  for(std::size_t i=0;i<queue.cues.size();++i)assert(queue.push(hit));
  assert(!queue.push(hit));
  queue.take(client);hit.yaw=NAN;assert(!queue.push(hit));
 }

 static_assert(swingSound(Family::DAGGER,false,true)=="epicfight.sword.small");
 static_assert(swingSound(Family::GREATSWORD,false,false)=="epicfight.sword.hard");
 static_assert(swingSound(Family::SPEAR,false,false)=="epicfight.sword.rod");
 static_assert(swingSound(Family::TRIDENT,false,true)=="epicfight.sword.swing");
 static_assert(swingSound(Family::TACHI,true,true)=="epicfight.sword.sharp");
 static_assert(swingSound(Family::SWORD,false,true)=="epicfight.sword.swordmaster");
 static_assert(bluntHit("epicfight:bokken")&&bluntHit("minecraft:wooden_sword"));
 static_assert(bluntHit("epicfight:wooden_greatsword")&&bluntHit("epicfight:wooden_dagger"));
 static_assert(bluntHit("minecraft:iron_shovel")&&!bluntHit("minecraft:wooden_axe"));
 static_assert(!bluntHit("epicfight:iron_spear")&&!bluntHit("minecraft:diamond_sword"));
 {
  RangedPose pose;
  using F=Family;
  auto event=[&](F held,bool use=false,bool charged=false,F projectile=F::unknown,int slot=1,unsigned pitch=0){
   return pose.advance(held,slot,use,charged,projectile,pitch);
  };
  assert(event(F::CROSSBOW,true)=="RELOAD");
  assert(event(F::CROSSBOW).empty());
  for(int n=0;n<25;++n)assert(event(F::CROSSBOW,true)=="RELOAD");
  for(int n=0;n<40;++n)assert(event(F::CROSSBOW,false,true)=="AIM");
  assert(event(F::CROSSBOW).empty());
  assert(event(F::BOW,true)=="AIM");
  assert(event(F::BOW).empty());
  for(auto family:{F::BOW,F::CROSSBOW,F::TRIDENT}){
   int duration=family==F::BOW?3:family==F::CROSSBOW?7:12;
   assert(event(family,false,false,family,1,2)=="SHOT");
   for(int n=1;n<duration;++n)assert(event(family)=="SHOT"&&pose.variant==2);
   assert(event(family).empty());
  }
  assert(event(F::FIST,false,false,F::TRIDENT)=="SHOT");
  assert(event(F::FIST)=="SHOT");
  assert(event(F::FIST,false,false,F::unknown,2).empty());
  assert(event(F::CROSSBOW,false,false,F::CROSSBOW)=="SHOT");
  assert(event(F::SWORD).empty());
 }
 {
  using namespace epic::skills;
  using namespace epic::meteor;
  using F=epic::weapons::Family;
  assert(!aim(F::SWORD,false,80,{0,12,0},{}));
  assert(!aim(F::TACHI,false,80,{0,6,0},{}));
  assert(!aim(F::SPEAR,false,39,{0,9,0},{}));
  assert(!aim(F::GREATSWORD,true,90,{0,9,0},{}));
  auto plan=aim(F::LONGSWORD,false,40,{0,7,0},{});
  assert(plan&&plan.rate==1&&std::abs(plan.radius(3)-std::log(21.))<.0001);
  assert(shock(3,0)==6&&shock(3,3)==3&&shock(3,4)==0);
  Landing landing;
  double pool=5;
  landing.start(pool);
  assert(landing.absorb(8,pool,false)==3&&pool==5);
  assert(landing.absorb(8,pool,true)==3&&pool==0);
  assert(landing.absorb(8,pool,true)==3&&pool==0);
  Revelation counter;
  static_assert(Revelation::threshold("minecraft:husk")==10);
  static_assert(Revelation::threshold("minecraft:wither_skeleton")==20);
  static_assert(Revelation::threshold("minecraft:player")==30);
  using D=Revelation::Defense;
  counter.tick(7);
  assert(counter.needed("minecraft:husk")==10);
  assert(!counter.defend(8,"minecraft:husk",D::dodge));
  assert(counter.defend(7,"minecraft:husk",D::parry)&&counter.stacks==6);
  counter.tick(3);
  assert(!counter.stacks&&counter.defend(3,"minecraft:zombie",D::dodge));
  assert(counter.stacks==8&&!counter.active&&counter.needed("minecraft:zombie")==2);
  assert(counter.defend(3,"minecraft:zombie",D::block)&&counter.active==20&&counter.stacks==0);
  counter.tick(0);
  assert(counter.active==19&&counter.needed("minecraft:zombie")==0);
  for(int i=0;i<19;++i)counter.tick(0);
  assert(!counter.active);
  Loadout state;
  state.read("epicfight.learned.revelation");
  state.read("epicfight.equipped.revelation.1");
  assert(state.equipped(Slot::identity)==Id::revelation);
  static_assert(drop("minecraft:zombie",.02f,.97f)==Id::endurance);
  static_assert(drop("minecraft:piglin_brute",.02f,.55f)==Id::endurance);
  static_assert(drop("minecraft:enderman",.02f,.4f)==Id::endurance);
  constexpr Bonuses kit{bit(Id::endurance)};
  static_assert(kit.health()==2&&kit.maximum()==19);
  Endurance shield;
  double stamina=19,health=20;
  auto traits=kit;
  auto pay=[&](double amount){
   auto payment=price(amount,stamina,health,traits);
   if(!payment.allowed)return false;
   stamina-=payment.stamina;health-=payment.health;
   return true;
  };
  for(int i=0;i<240;++i)shield.tick(kit);
  assert(!shield.trigger(true,stamina,pay));
  shield.tick(kit);
  assert(!shield.trigger(false,stamina,pay)&&stamina==19&&!shield.remaining);
  assert(shield.trigger(true,stamina,pay)&&std::abs(stamina-13.3)<1.e-5);
  assert(shield.duration==160&&shield.remaining==240);
  assert(std::abs(shield.absorb(.5f)-5.7f)<1.e-5&&std::abs(shield.shield-5.2f)<1.e-5);
  assert(std::abs(shield.maximum-5.7f)<1.e-5);
  for(int i=0;i<160;++i)shield.tick(kit);
  assert(shield.shield==0&&shield.maximum==0&&shield.remaining==80);
  for(int i=0;i<80;++i)shield.tick(kit);
  stamina=1.4;
  assert(!shield.trigger(true,stamina,pay));
  assert(shield.remaining==240&&!shield.duration&&stamina==1.4);
  stamina=2;
  assert(!shield.trigger(true,stamina,pay));
  for(int i=0;i<240;++i)shield.tick(kit);
  assert(shield.trigger(true,stamina,pay)&&stamina==.5);
  for(int i=0;i<240;++i)shield.tick(kit);
  traits.mask|=bit(Id::forbidden_strength);
  health=1;
  assert(!shield.trigger(true,stamina,pay)&&health==1&&stamina==.5);
  for(int i=0;i<240;++i)shield.tick(traits);
  health=2;
  assert(shield.trigger(true,stamina,pay)&&health==1&&stamina==0);
  assert(shield.absorb(3)==1.5f&&shield.shield==0);
  shield.tick({});
  assert(!shield.equipped&&!shield.duration&&!shield.remaining);
  struct V{float x,y,z;};
  using epic::guard::shieldFaces;
  assert(shieldFaces(0,0,2)&&shieldFaces(90,-2,0)&&shieldFaces(180,0,-3));
  assert(!shieldFaces(0,0,-1)&&!shieldFaces(90,0,2)&&!shieldFaces(180,2,0));
  assert(!shieldFaces(0,0,0)&&shieldFaces(0,1,.001)&&!shieldFaces(0,1,-.001));
  assert(!shieldFaces(90,-2.9802322e-8,1.0392554));
  auto strong=epic::guard::ravagerImpulse(V{0,0,2},false);
  auto light=epic::guard::ravagerImpulse(V{0,0,2},true);
  assert(strong.z==-2.f&&strong.y==.2f&&light.y==0&&std::abs(light.z+.05f)<1.e-6f);
  assert(epic::guard::ravagerImpulse(V{0,0,0},true).z==0.f);
  auto deflected=epic::guard::shieldRecoil(V{.2f,0,0},V{0,5,2},0,true);
  assert(deflected.x==.1f&&deflected.y==.4f&&deflected.z==-.5f);
  auto partial=epic::guard::shieldRecoil(V{0,-.1f,0},V{-2,0,0},.5f,false);
  assert(partial.x==.25f&&partial.y==-.1f);
  assert(epic::guard::shieldRecoil(V{.3f,0,0},V{1,0,0},1,true).x==.3f);
  using epic::guard::push;
  assert(push(true,0,false,0)==0.f&&push(true,0,true,0)==0.f);
  assert(push(true,2,true,.5f)==.1f&&push(true,2,false,1)==0.f);
  assert(push(false,0,true,0)==.1f&&push(false,0,false,0)==.25f);
  auto blocked=epic::guard::recoil(V{.2f,1.f,0},V{0,0,2},.2f,true);
  assert(blocked.x==.1f&&blocked.y==.4f&&blocked.z==-.2f);
  auto air=epic::guard::recoil(V{0,-.5f,0},V{-2,0,0},.1f,false);
  assert(air.x==.1f&&air.y==-.5f);
  epic::guard::State guard;
  guard.stagger=3;
  for(int i=0;i<3;++i){guard.tick("sword");assert(!guard.blocking());}
  guard.tick("sword");assert(guard.blocking());
 }
 {
  using namespace epic::skills;
  using Orb=epic::innate::HarvestOrb;
  constexpr Bonuses harvester{bit(Id::death_harvest)};
  static_assert(harvester.attribute()==1.15f);
  static_assert(drop("minecraft:wither_skeleton",.01f,.9f)==Id::death_harvest);
  static_assert(rareDrop("minecraft:wither",.99f,.99f)==Id::death_harvest);
  static_assert(rareDrop("minecraft:evocation_illager",.099f,.49f)==Id::death_harvest);
  static_assert(rareDrop("minecraft:evoker",.099f,.5f)==Id::emergency_escape);
  static_assert(rareDrop("minecraft:evoker",.1f,.49f)==Id::none);
  auto orb=Orb::launch({2,1,0},{0,1,0},{.5,0,0},8);
  for(unsigned i=0;i<10;++i)assert(!orb.tick({0,1,0}));
  assert(orb.age==10&&std::abs(orb.position.x-4.3)<1.e-6);
  while(!orb.tick({0,1,0}))assert(orb.age<=40);
  assert(orb.age>10&&orb.age<30&&orb.value==8);
  orb=Orb::launch({-3,1,1},{0,0,0},{.5,.7,.8},6);
  assert(orb.direction.x<0&&orb.direction.y>0&&orb.direction.z>0);
  orb.age=40;
  assert(orb.tick({20,1,0}));
  using epic::targetedsword::initialMovementAge;
  static_assert(initialMovementAge(1,1.265)==1);
  static_assert(initialMovementAge(1,2.01)==0);
  static_assert(initialMovementAge(epic::arsenal::grab,1.)==0);
  static_assert(initialMovementAge(epic::arsenal::spin,1.)==0);
 }
 {
  using namespace epic::skills;
  constexpr Bonuses kit{bit(Id::adaptive_skin)|bit(Id::emergency_escape)|bit(Id::catharsis)};
  static_assert(kit.health()==6&&kit.attribute()==1.1f);
  static_assert(drop("minecraft:skeleton",.024f,.99f)==Id::emergency_escape);
  static_assert(drop("minecraft:enderman",.024f,.51f)==Id::emergency_escape);
  assert(std::abs(kit.regen()-1.45)<1e-6);
  Escape e;
  e.tick(kit);
  assert(e.cancel(Family::FIST)&&e.cancel(Family::SWORD)&&e.cancel(Family::DAGGER)&&e.cancel(Family::UCHIGATANA));
  assert(!e.cancel(Family::TACHI)&&!e.cancel(Family::GREATSWORD));
  for(unsigned i=0;i<99;++i)e.tick(kit);
  assert(!e.free(false,0));
  e.tick(kit);
  assert(e.free(false,3)&&!e.free(true,3)&&!e.free(false,4)&&e.free(true,2.99));
  e.spend();assert(!e.free(false,0));
  e.tick({});assert(!e.cancel(Family::SWORD)&&!e.ready());
  AdaptiveSkin a;
  using E=Exposure;
  using C=AdaptiveSkin::Cue;
  assert(a.scale(E::melee)==1.f&&a.hit(E::melee)==C::increase);
  assert(a.scale(E::melee)==.85f&&a.scale(E::fire)==1.f);
  a.hit(E::melee);a.hit(E::melee);
  assert(a.hit(E::melee)==C::silent&&a.stacks==3&&std::abs(a.scale(E::melee)-.55f)<.0001);
  a.tick();
  assert(a.hit(E::none)==C::silent&&a.stacks==3);
  assert(a.hit(E::fire)==C::decrease&&a.stacks==2&&a.age==1&&a.type==E::melee);
  a.hit(E::projectile);
  assert(a.stacks==1&&a.type==E::melee);
  assert(a.hit(E::magic)==C::decrease&&a.age==0&&a.type==E::magic);
  for(unsigned i=0;i<300;++i)a.tick();
  assert(a.stacks==1);
  a.tick();assert(!a.stacks&&a.type==E::none);
 }
 {
  using namespace epic::skills;
  constexpr Bonuses trio{bit(Id::bonebreaker)|bit(Id::vengeance)|bit(Id::adrenaline_fiend)};
  static_assert(trio.health()==3&&trio.attribute()==1.075f*1.075f);
  assert(std::abs(trio.speed(Family::SWORD,2.,20,23)-2.53)<1e-6);
  Bonebreaker b;
  b.begin(1,0);
  b.hit(11);b.hit(12);
  assert(b.target==11&&b.stacks==1&&b.scale(11)==1.f);
  b.begin(1,1);
  b.hit(12);
  assert(b.scale(11)==1.1f&&b.scale(12)==1.f);
  b.hit(11);b.hit(13);
  assert(b.stacks==2&&b.target==11);
  for(unsigned i=2;i<12;++i){b.begin(i,0);b.hit(11);}
  b.begin(12,0);
  assert(b.stacks==8&&b.scale(11)==1.8f);
  b.hit(13);b.hit(12);
  assert(b.target==13&&b.stacks==1);
  Vengeance r;
  r.hurt(11);
  for(unsigned i=0;i<79;++i)r.tick();
  r.hurt(12);
  assert(r.mark==11&&r.scale(12)==1.f&&r.scale(11)==1.3f);
  r.tick();r.hurt(12);
  assert(r.mark==12&&!r.killed(11)&&r.killed(12));
  for(unsigned i=0;i<100;++i)r.tick();
  assert(r.scale(11)==1.15f);
  r.hurt(13);
  assert(!r.killed(13)&&r.remaining==100);
  for(unsigned i=0;i<160;++i)r.tick();
  assert(!r.mark&&r.scale(11)==1.f);
  Adrenaline a;
  unsigned delay=5;
  assert(!a.kill(trio,15,delay)&&!a.kill({},10,delay));
  assert(a.kill(trio,10,delay)&&delay==30&&!a.kill(trio,10,delay));
  delay=29;
  assert(a.kill(Bonuses{bit(Id::adrenaline_fiend)|bit(Id::technician)},10,delay)&&delay==30);
  for(unsigned i=0;i<30;++i)a.tick();
  assert(!a.remaining);
 }
 {
  using namespace epic::skills;
  constexpr Bonuses both{bit(Id::hypervitality)|bit(Id::forbidden_strength)};
  static_assert(both.health()==8&&both.maximum()==17&&both.attribute()==1.05f);
  static_assert(drop("minecraft:witch",.02f,.2f)==Id::forbidden_strength);
  static_assert(drop("minecraft:creeper",.01f,.1f)==Id::hypervitality);
  static_assert(epic::loot::pool("chests/stronghold_library")->select(4)==Id::hypervitality);
  static_assert(epic::loot::pool("chests/woodland_mansion")->select(5)==Id::forbidden_strength);
  assert(!price(4,1,3,both).allowed&&!price(4,1,20,{}).allowed);
  auto cost=price(4,1,4,both);
  assert(cost.allowed&&cost.stamina==1&&cost.health==3);
  Vitality v;
  for(int i=0;i<120;++i)v.tick(both,false);
  assert(!v.offer(25,3,20,both).allowed);
  v.tick(both,false);
  cost=v.offer(25,1,20,both);
  assert(cost.allowed&&cost.stamina==1&&cost.health==1.5);
  for(auto [cost,expected]:std::array<std::pair<int,unsigned>,7>{{
      {20,81},{24,96},{25,100},{30,120},{40,160},{50,200},{60,240}}}){
   v.used(cost,false);
   assert(v.remaining==expected);
   for(unsigned i=1;i<expected;++i)v.tick(both,false);
   assert(!v.offer(cost,10,20,both).allowed);
   v.tick(both,false);
   assert(v.offer(cost,10,20,both).allowed);
  }
  v.used(25,false);
  assert(v.remaining==100&&!v.offer(25,3,20,both).allowed);
  for(int i=0;i<100;++i)v.tick(both,false);
  assert(v.offer(40,10,20,both).stamina==4);
  v.used(40,true);
  for(int i=0;i<240;++i)v.tick(both,true);
  assert(v.remaining==160&&v.active);
  v.tick(both,false);
  assert(v.remaining==159&&!v.active);
  v.tick({},false);
  assert(!v.equipped);
 }
 {
  using namespace epic::loot;
  static_assert(!pool("other:chests/shipwreck"));
  static_assert(!pool("loot_tables/chests/shipwrecktreasure.json"));
  static_assert(pool("loot_tables/chests/shipwreck.json")->count()==7);
  static_assert(pool("minecraft:chests/bastion_other")->select(9)==Id::phantom_ascent);
  static_assert(pool("chests/desert_pyramid")->select(7)==Id::phantom_ascent);
  static_assert(pool("chests/simple_dungeon")->rolls==3);
  static_assert(pool("chests/simple_dungeon")->chance()==.15f);
  static_assert(pool("chests/jungle_temple")->chance()==.50f);
  int phantom=0;
  for(auto& table:tables){
   for(int i=0;i<table.count();++i)phantom+=table.select(i)==Id::phantom_ascent;
   assert(table.select(-1)==Id::none&&table.select(table.count())==Id::none);
  }
  assert(phantom==6);
  struct Random {
   std::array<float,4> samples{.49f,.99f,.5f,.24f};
   int i{};
   int nextInt(int n){return n-1;}
   float nextFloat(){return samples.at(i++);}
  } rng;
  std::vector<std::string_view> items;
  generate(*pool("chests/desert_pyramid"),rng,[&](auto type){items.push_back(type);});
  assert(items.size()==2&&items[0]=="epicfight:skillbook_phantom_ascent"&&items[1]=="epicfight:uchigatana");
 }
 {
  using namespace epic::mover;
  using namespace epic::skills;
  static_assert(!passive(Slot::mover));
  Loadout l;
  l.read(learned(*lookup(Id::phantom_ascent)));
  l.read(Loadout::choice(*lookup(Id::phantom_ascent)));
  assert(l.equipped(Slot::mover)==Id::phantom_ascent&&l.bonuses().mask==0);
  assert(!l.allowed(Id::demolition_leap,1,true,Id::none,Slot::passive1));
  State m;
  epic::guard::State stamina;
  auto skill=Id::phantom_ascent;
  auto tick=[&](Input in={},bool ground=false){
   return m.tick(skill,in,ground,true,-70,0,.1,stamina,false);
  };
  assert(!tick({.jump=true},true).launch&&!tick({.jump=true}).launch);
  tick();
  auto extra=tick({.jump=true,.forward=-1});
  assert(extra.launch&&extra.velocity.z==-.15f&&extra.velocity.y==.7f&&extra.velocity.addHorizontal);
  for(int i=0;i<15;++i)tick();
  assert(!tick({.jump=true}).launch&&m.protectedDamage(2.49f)==0&&m.protectedDamage(2.f)==0);
  tick({},true);
  assert(m.protectedDamage(2.f)==2.f);
  assert(tick({.jump=true,.left=1}).velocity.x==.15f&&m.protectedDamage(2.5f)==2.5f);
  skill=Id::demolition_leap;
  tick({true,true,true},true);
  assert(tick({false,false,true},true).jump);
  for(int i=0;i<4;++i)tick({i==0,true,true},true);
  assert(m.holding);
  for(int i=0;i<12;++i)assert(!tick({},true).launch);
  auto early=tick({},true);
  assert(early.launch&&early.amount==10&&early.velocity.y==1.25f);
  assert(std::abs(stamina.stamina-12.6)<.0001&&m.protectedDamage(5)==2.5f&&m.protectedDamage(5)==2.5f);
  m={};
  for(int i=0;i<=40;++i)tick({i==0,true},true);
  assert(m.amount==40&&tick({},true).velocity.y==2.f);
  auto tap=[&](bool creative,double weight,double available){
   m={};stamina.stamina=available;
   Event result{};
   for(int i=0;i<=13;++i)result=m.tick(skill,{i==0,false},true,true,-70,0,0,stamina,creative,{},0,nullptr,weight);
   return result;
  };
  assert(tap(true,40,15).amount==10&&std::abs(stamina.stamina-13.2)<.0001);
  assert(tap(false,60,15).amount==10&&std::abs(stamina.stamina-12.)<.0001);
  assert(!tap(false,60,.8).launch&&stamina.stamina==.8);
  assert(tap(false,40,.8).launch&&stamina.stamina==0&&m.amount==0);
  stamina={};
  auto north=leap(40,0,180);
  assert(std::abs(north.x)<1e-6&&north.z< -1.92f&&north.y>.70f);
  m={};
  for(int i=0;i<=81;++i)assert(!tick({i==0,true},true).launch);
  assert(!m.holding&&m.protectedDamage(4)==4);
 }
 {
  using namespace epic::skills;
  Loadout l;
  {
   struct NoBooks {
    int nextInt(int){assert(false);return 0;}
    float nextFloat(){return .125f;}
   } random;
   int swords=0;
   for(auto const& table:epic::loot::tables)
    epic::loot::generate(table,random,[&](auto item){assert(item=="epicfight:uchigatana");++swords;},0,false);
   assert(swords==2);
  }
  static_assert(fromBook("epicfight:skillbook_guard")==Id::guard);
  static_assert(fromBook("other:skillbook_guard")==Id::none);
  static_assert(drop("minecraft:zombie",.025f,.5f)==Id::none);
  static_assert(drop("minecraft:zombie",.024f,.5f)==Id::roll);
  static_assert(drop("minecraft:spider",.024f,.5f)==Id::step);
  static_assert(drop("minecraft:zombie_pigman",0,.5f)==Id::guard);
  static_assert(drop("other:spider",0,.5f)==Id::swordmaster);
  static_assert(mobBooks("other:wither").table=="custom_mobs");
  static_assert(mobBooks("minecraft:cow").table=="other_mobs");
  static_assert(drop("minecraft:wither",0,0)==Id::none);
  static_assert(drop("minecraft:wither_skeleton",0,.869f)==Id::roll);
  static_assert(drop("minecraft:wither_skeleton",0,.870f)==Id::death_harvest);
  static_assert(drop("minecraft:zombified_piglin",0,0)==Id::berserker);
  static_assert(drop("minecraft:armor_stand",0,0)==Id::none);
  static_assert(drop("minecraft:player",0,0)==Id::none);
  static_assert(drop("other:mob",.025f,0)==Id::none);
  static_assert(drop("other:mob",.02499f,.999f)==Id::roll);
  struct BookRandom {
   float v[4];
   int n=0;
   float nextFloat(){assert(n<4);return v[n++];}
  };
  for(auto type:{"minecraft:cow","minecraft:ender_dragon","minecraft:ravager","other:wither","example:new_mob"}){
   int hits=0;
   for(int i=0;i<10000;++i){
    BookRandom rng{{i/10000.f,(i%7+.5f)/7}};
    auto add=[&](Id skill){assert(skill==commonBooks[i%7]&&lookup(skill));++hits;};
    epic::loot::generateMob(type,false,true,rng,add);
    epic::loot::generateMob(type,true,false,rng,add);
    assert(rng.n==0);
    epic::loot::generateMob(type,true,true,rng,add);
   }
   assert(hits==250);
  }
  {
   BookRandom rng{{.024f,.5f,.099f,.25f}};
   std::vector<Id> rolls;
   auto add=[&](Id id){rolls.push_back(id);};
   epic::loot::generateMob("minecraft:wither",true,true,rng,add);
   assert(rolls.size()==1&&rolls[0]==Id::death_harvest&&rng.n==0);
   epic::loot::generateMob("minecraft:evocation_illager",true,true,rng,add);
   assert(rolls.size()==3&&rolls[1]==Id::impact_guard&&rolls[2]==Id::death_harvest);
  }
  assert(!l.allowed(Id::step,99,false,Id::none));
  assert(l.allowed(Id::step,99,true,Id::none));
  l.read("epicfight.equipped.step.20x");
  assert(l.get(Slot::dodge).id==Id::none);
  l.read("epicfight.equipped.roll.6099");
  SlotLocks session;
  session.replace(Slot::dodge,Id::roll,99);
  session.apply(l);
  assert(l.equipped(Slot::dodge)==Id::none);
  l.read(learned(*lookup(Id::roll)));
  assert(l.equipped(Slot::dodge)==Id::roll&&!l.allowed(Id::roll,9000,true,Id::roll));
  assert(l.allowed(Id::step,100,false,Id::step)&&!l.allowed(Id::step,100,false,Id::guard));
  l.read(learned(*lookup(Id::step)));
  assert(l.allowed(Id::step,6098,false,Id::step)&&!l.allowed(Id::step,6098,false,Id::guard));
  assert(!l.allowed(Id::step,6098,false,Id::none)&&l.allowed(Id::step,6099,false,Id::none));
  assert(l.allowed(Id::step,100,true,Id::none));
  auto respawn=l;
  session.apply(respawn);
  assert(!respawn.allowed(Id::step,100,false,Id::none));
  SlotLocks{}.apply(respawn);
  assert(respawn.equipped(Slot::dodge)==Id::roll&&respawn.allowed(Id::step,100,false,Id::none));
  assert(l.allowed(Id::guard,100,false,Id::guard));
  assert(!l.allowed(Id::berserker,100,true,Id::none,Slot::dodge));
  static_assert(slotNamed("passive16")==Slot::passive16&&slotNamed("passive17")==Slot::count);
  static_assert(slotNamed("passive0")==Slot::count&&slotNamed("passive01")==Slot::count);
  static_assert(!skillNamed("other:roll",Slot::dodge)&&!skillNamed("epicfight:roll",Slot::guard));
  static_assert(skillNamed("epicfight:berserker",Slot::passive16)->id==Id::berserker);
  Loadout expanded;
  expanded.read(learned(*lookup(Id::berserker)));
  expanded.read(Loadout::choice(*lookup(Id::berserker),Slot::passive16));
  assert(expanded.bonuses().maximum()==21&&expanded.equipped(Slot::passive16)==Id::berserker);
  session.hidden=bit(Id::roll);
  session.replace(Slot::dodge,Id::roll,0);
  assert(!session.hidden);
  l.read("epicfight.equipped.berserker.17.100");
  for(auto slot:passives)assert(l.get(slot).id==Id::none);
  auto equip=[&](Id id,Slot slot){
   auto* e=lookup(id);
   assert(l.allowed(id,100,false,id,slot));
   l.read(learned(*e));
   l.read(Loadout::choice(*e,slot));
   session.replace(slot,id,100);
   session.apply(l);
   assert(l.equipped(slot)==id&&!l.allowed(id,6200,true,id,Slot::passive3));
  };
  equip(Id::swordmaster,Slot::passive2);
  auto traits=l.bonuses();
  assert(traits.maximum()==17.&&traits.regen()==1.2);
  assert(traits.speed(Family::SWORD,1.,10,20)==1.3&&traits.speed(Family::TACHI,1.,10,20)==1.3);
  assert(traits.speed(Family::DAGGER,2.,10,20)==2.&&traits.speed(Family::GREATSWORD,1.,10,20)==1.);
  equip(Id::berserker,Slot::passive1);
  equip(Id::stamina_pillager,Slot::passive3);
  traits=l.bonuses();
  assert(traits.maximum()==26.&&traits.onKill(5.)==2.&&traits.onKill(25.)==.3);
  assert(std::abs(traits.speed(Family::SWORD,1.,10,20)-1.625)<1.e-6);
  assert(std::abs(traits.damage(10.1f,20.f)-1.147f)<1.e-6f);
  assert(traits.speed(Family::HOE,4.,2,20)==5.);
  epic::guard::State stamina;
  stamina.regen=traits.regen();stamina.maximum=traits.maximum();stamina.sinceSpend=0;
  for(int t=1;t<25;++t)stamina.tick({});
  assert(stamina.stamina==15.);
  stamina.tick({});assert(stamina.stamina>15.);
  stamina.maximum=15.;stamina.tick({});assert(stamina.stamina==15.);
  static_assert(drop("minecraft:skeleton",.01f,.2f)==Id::technician);
  static_assert(drop("minecraft:witch",.01f,.8f)==Id::berserker);
  static_assert(drop("minecraft:piglin",.01f,.2f)==Id::stamina_pillager);
 }
 {
  using namespace epic::armor;
  static_assert(undead("minecraft:husk")&&undead("zombie_pigman")&&!undead("mod:husk"));
  static_assert(undead("minecraft:bogged")&&!undead("minecraft:giant"));
  static_assert(arthropod("minecraft:bee")&&!arthropod("minecraft:husk"));
  static_assert(!spent(248,249,250)&&spent(249,250,250)&&spent(1624,1625,1625));
  static_assert(!spent(249,249,250)&&!spent(0,1,0));
  static_assert(swordWear("epicfight:iron_dagger")&&!swordWear("minecraft:iron_axe"));
  static_assert(!swordWear("epicfight:iron_axe")&&swordWear("epicfight:glove"));
  static_assert(enchantedBonus(0,0,0,true,false)==0.f);
  static_assert(enchantedBonus(1,0,0,false,false)==1.f);
  static_assert(enchantedBonus(5,0,0,true,false)==3.f);
  static_assert(enchantedBonus(0,4,0,true,false)==10.f);
  static_assert(enchantedBonus(0,4,0,false,true)==0.f);
  static_assert(enchantedBonus(0,0,3,false,true)==7.5f);
  static_assert(enchantedBonus(0,0,3,true,false)==0.f);
  static_assert(protectedDelta(5.f,4)==5.f);
  assert(std::abs(protectedDelta(-10.f,16)+3.6f)<1.e-5f);
  assert(std::abs(protectedDelta(-10.f,24)+2.f)<1.e-5f);
  static_assert(itemBonus("minecraft:iron_sword")==5.f);
  static_assert(itemBonus("minecraft:trident")==8.f);
  static_assert(thrownDelta(-20.5f,"minecraft:drowned",5)==-8.f);
  static_assert(thrownDelta(-8.f,"minecraft:guardian",5)==-20.5f);
  static_assert(thrownDelta(-13.f,"minecraft:salmon",2)==-13.f);
  static_assert(thrownDelta(-7.f,"guardian",3)==-7.f);
  static_assert(thrownDelta(-8.f,"guardian",0)==-8.f);
  static_assert(thrownDelta(-8.f,"guardian",6)==-8.f);
  static_assert(impalingBonus("minecraft:axolotl",5)==12.5f);
  static_assert(impalingBonus("elder_guardian",3)==7.5f);
  static_assert(impalingBonus("minecraft:drowned",5)==0.f&&impalingBonus("cow",4)==0.f);
  static_assert(itemBonus("epicfight:glove")==2.f&&itemBonus("epicfight:iron_dagger")==3.f);
  static_assert(itemBonus("epicfight:netherite_dagger")==5.f);
  static_assert(pairedWeapon("minecraft:netherite_sword","minecraft:iron_sword"));
  static_assert(!pairedWeapon("epicfight:glove","minecraft:shield"));
  static_assert(pairedWeapon("epicfight:iron_dagger","epicfight:golden_dagger"));
  static_assert(!pairedWeapon("epicfight:iron_dagger","minecraft:iron_sword"));
  static_assert(leftStrike("biped/combat/dagger_dual_auto4",0)&&!leftStrike("biped/combat/dagger_dual_auto4",1));
  static_assert(!leftStrike("biped/combat/sword_dual_auto3",0));
  for(unsigned i=0;i<8;++i){
   assert(leftStrike("biped/skill/relentless_combo",i)==(i%2==0));
   assert(leftStrike("biped/skill/dancing_edge",i)==(i==1));
  }
  static_assert(itemBonus("minecraft:mace")==5.f);
  static_assert(negation("minecraft:mace",false,"biped/combat/axe_auto1")==50);
  static_assert(negation("minecraft:iron_axe",false,"illager/swing_axe1")==20);
  static_assert(negation("other:mace",false,"illager/swing_axe1")==0);
  static_assert(itemBonus("minecraft:iron_axe")==8.f);
  static_assert(itemBonus("minecraft:stone_axe")==8.f);
  static_assert(itemBonus("minecraft:golden_axe")==6.f);
  static_assert(itemBonus("minecraft:netherite_axe")==9.f);
  static_assert(itemBonus("minecraft:iron_pickaxe")==3.f);
  static_assert(itemBonus("minecraft:diamond_hoe")==0.f);
  static_assert(itemBonus("minecraft:diamond_shovel")==4.5f);
  static_assert(!itemBonus("minecraft:copper_sword")&&!itemBonus("epicfight:iron_spear"));
  static_assert(negation("minecraft:iron_axe",false,"biped/skill/the_guillotine")==40);
  static_assert(negation("epicfight:iron_spear",true,"biped/skill/heartpiercer")==22);
  static_assert(negation("epicfight:netherite_tachi",false,"biped/skill/rushing_tempo3")==60);
  static_assert(negation("minecraft:netherite_sword",false,"biped/skill/sweeping_edge")==30);
  static_assert(negation("epicfight:iron_dagger",false,"biped/skill/eviscerate_first")==10);
  static_assert(negation("epicfight:iron_dagger",false,"biped/skill/eviscerate_second")==60);
  static_assert(weapon("epicfight:iron_spear",true)==12&&weapon("epicfight:iron_spear",false)==0);
  static_assert(weapon("epicfight:netherite_spear",true)==25&&weapon("epicfight:netherite_spear",false)==10);
  static_assert(weapon("other:netherite_axe",false)==0);
  Defense armor;
  assert(armor.add("")&&!armor.add("other:iron_boots"));
  assert(armor.reduce(8.f,0)==8.f);
  assert(armor.add("minecraft:diamond_helmet")&&armor.add("minecraft:diamond_chestplate")&&
         armor.add("minecraft:diamond_leggings")&&armor.add("minecraft:diamond_boots"));
  assert(armor.points==20&&armor.toughness==8);
  assert(std::abs(armor.reduce(10.f,0)-3.f)<1.e-5f);
  assert(std::abs(armor.reduce(10.f,20)-4.24f)<1.e-5f);
  assert(armor.reduce(10.f,110)==10.f);
  // Half of ten bypasses. The remaining five use 18.75 effective armour.
  assert(std::abs(armor.reduce(10.f,50)-6.25f)<1.e-5f);
  assert(std::abs(protectedDelta(*armor.healthDelta(-10.f,50),4)+5.25f)<1.e-5f);
  assert(std::abs(*armor.healthDelta(-10.f,50,1)+7.f)<1.e-5f);
  assert(std::abs(*armor.healthDelta(-10.f,50,4)+9.25f)<1.e-5f);
  assert(*armor.healthDelta(-10.f,100,4)==-10.f);
  assert(Defense{}.reduce(10.f,0,4)==10.f);
  armor.natural("minecraft:husk",22);
  assert(!armor.healthDelta(6.f,0)&&!armor.healthDelta(0.f,0)&&!armor.healthDelta(NAN,40));
  assert(std::abs(*armor.healthDelta(-6.f,0)+1.2f)<1.e-5f);
  assert(std::abs(*armor.healthDelta(-22.5f,40)+12.4425f)<1.e-5f);
  assert(*armor.healthDelta(-22.5f,100)==-22.5f);
  // One sweep, three independent victims. Absorption is applied
  // downstream of armor and only to the target wearing gold boots.
  Defense bare,boots,iron;
  bare.natural("minecraft:husk",0);
  assert(boots.add("minecraft:golden_boots"));
  boots.natural("minecraft:husk",1);
  for(auto piece:{"iron_helmet","iron_chestplate","iron_leggings","iron_boots"})
   assert(iron.add(std::string("minecraft:")+piece));
  iron.natural("minecraft:husk",15);
  assert(std::abs(*bare.healthDelta(-12.f,20)+11.8464f)<1.e-5f);
  assert(std::abs(*boots.healthDelta(-12.f,20)+11.7696f)<1.e-5f);
  assert(std::abs(*iron.healthDelta(-12.f,20)+7.3152f)<1.e-5f);
  assert(armor.points==22&&std::abs(armor.reduce(10.f,20)-3.6f)<1.e-5f);
  Defense gold;
  for(auto piece:{"golden_helmet","golden_chestplate","golden_leggings","golden_boots"})
   assert(gold.add(std::string("minecraft:")+piece));
  gold.natural("minecraft:skeleton",11);
  assert(gold.points==11&&gold.toughness==0&&std::abs(gold.reduce(20.f,0)-18.24f)<1.e-5f);
 }
 {
  epic::movement::PoseStart first;
  assert(!first.refresh({},true));
  assert(!first.refresh({21,0},false)&&first.refresh({21,0},true));
  assert(!first.refresh({21,0},false)&&!first.refresh({21,0},true));
  assert(first.refresh({21,1},true)&&first.refresh({22,1},true));
  first={};
  assert(first.refresh({22,1},true));
 }
 {
  using namespace epic::innate;
  Whirlwind spin;
  assert(!spin.begin(false));
  spin.credit(59);assert(!spin.begin(false));spin.credit(3);
  assert(spin.begin(false)&&!spin.begin(true));
  for(int t=1;t<=6;t++)assert(!spin.advance(false));
  assert(spin.advance(true)==7&&!spin.holding);
  assert(spin.begin(true));
  for(int t=1;t<60;t++){
   assert(!spin.advance(true));
   assert(std::abs(spin.movement()-(1.-.8*std::min(t,30)/30.))<1.e-7);
  }
  assert(spin.advance(true)==30&&!spin.advance(false));
  assert(std::abs(Whirlwind::time(Whirlwind::speed(30),10)-1.0833)<1.e-6);
  assert(std::abs(Whirlwind::time(Whirlwind::speed(30),11)-1.1333)<1.e-6);
  Gesture g;
  assert(g.update(true,false)==Action::attack);
  assert(g.update(false,false)==Action::none);
  assert(g.update(true,true)==Action::none);
  assert(g.update(false,true)==Action::none);
  assert(g.update(false,true)==Action::none);
  assert(g.update(false,true)==Action::skill);
  assert(g.update(false,true)==Action::none&&g.update(false,false)==Action::none);
  assert(g.update(true,true)==Action::none);
  g={};assert(g.update(false,false)==Action::none);
  Eviscerate skill;
  assert(!skill.ready(false)&&skill.ready(true));
  skill.credit(24.);assert(!skill.ready(false));
  skill.credit(5.);assert(skill.ready(false)&&skill.charge==25.);
  assert(skill.bonus("epicfight:iron_dagger",20.,10.)==2.);
  assert(skill.bonus("epicfight:diamond_dagger",20.,10.)==2.5);
  assert(skill.bonus("epicfight:netherite_dagger",300.,10.)==20.);
  assert(skill.bonus("epicfight:iron_dagger",20.,0.)==0.);
  Liechtenauer stance;
  assert(!stance.trigger(false));
  stance.contact(39.,50.,false);
  assert(!stance.trigger(false));
  stance.contact(10.,10.,true);
  assert(stance.charge==40.&&stance.trigger(false)&&stance.charge==0.);
  for(int i=0;i<6;++i)stance.tick();
  assert(!stance.ready&&stance.remaining==234);
  stance.contact(7.,7.,true);
  assert(stance.remaining==234&&stance.charge==0.);
  stance.contact(8.,7.,true);assert(stance.remaining==240);
  for(int i=0;i<100;++i)stance.tick();
  stance.contact(8.,7.,false);assert(stance.remaining==140);
  stance.contact(8.,7.,true);assert(stance.remaining==200);
  for(int i=0;i<200;++i)stance.tick();
  assert(!stance.active()&&stance.trigger(true)&&stance.active());
  assert(stance.trigger(false)&&!stance.active());
  using namespace epic::arsenal;
  epic::targetedsword::State block;
  epic::preview::Identity user{1,0};
  assert(!block.canDeflect());
  assert(block.begin({user,0,"epicfight:iron_longsword",{},true,false,{.ochs=true}}));
  assert(block.canDeflect());
  for(unsigned i=0;i<8;++i)block.tick(user,"epicfight:iron_longsword",{});
  assert(!block.canDeflect());
  block.clear();
  assert(block.begin({user,0,"epicfight:iron_longsword",{},true,false,{}}));
  assert(!block.canDeflect());
  for(unsigned i=0;i<3;++i){
   auto move=select("epicfight:iron_longsword",{.ochs=true},i,true);
   assert(move&&phases[move->clip].clip.starts_with("biped/combat/longsword_liechtenauer_auto"));
   assert(move->next==(i+1)%3);
  }
 }
 {
  using namespace epic::dodge;
  static_assert(!moving(0,0.)&&moving(0,.6333)&&moving(12,.6333)&&!moving(13,.6333));
  static_assert(!moving(13,.65)&&!moving(900,.6333));
  assert(!direction(0,0).backward&&direction(0,0).offset==0);
  assert(direction(-1,0).backward&&direction(-1,0).offset==0);
  assert(direction(1,1).offset==-45&&direction(1,-1).offset==45);
  assert(direction(-1,1).offset==45&&direction(-1,-1).offset==-45);
  assert(direction(0,1).offset==-90&&direction(0,-1).offset==90);
  for(int f=-1;f<=1;++f)for(int l=-1;l<=1;++l){
   auto input=direction(f,l);
   assert(input.modelOffset(false)==-l*(f?45*f:90));
   assert(input.modelOffset(input.side!=0)==-45*f*l);
   assert(wakeDirection(input).modelOffset(true)==0);
  }
  {
   epic::collision::Box target{{0.,0.,-2.},{.5,.5,.5}};
   assert(entry({},{0,0,-3},target)==.5);
   assert(entry({0,0,-4},{0,0,3},target)==.5);
   assert(entry({1,0,0},{0,0,-3},target)==1.);
   assert(entry({},{0,0,-1},target)==1.);
   assert(entry({0,0,-2},{0,0,-3},target)==1.);
   assert(entry({},{},target)==1.);
   assert(entry({1,1,0},{-1,-1,-3},target)==.5);
  }
  assert(cost(40)==4.&&cost(60)==6.&&cost(60,0)==4.);
  assert(direction(0,1).stepPath()=="biped/skill/step_left"&&direction(0,-1).stepPath()=="biped/skill/step_right");
  assert(direction(1,1).stepPath()=="biped/skill/step_forward"&&direction(-1,-1).stepPath()=="biped/skill/step_backward");
  assert(cost(40.,100.,true)==3.&&cost(60.,100.,true)==4.5);
  auto settle=epic::dodge::settle;
  constexpr double previous=-.15005371,from=-3.422467,to=-3.486076;
  assert(std::abs(settle(previous,from,to,-3.504396,0.)-.018320)<1.e-6);
  assert(settle(previous,from,to,-3.504396,.01)==0.);
  assert(settle(previous,from,to,-3.50,0.)==0.);
  assert(settle(previous,from,to,from,0.)==0.);
  assert(settle(previous,from,to,to,0.)==0.);
  assert(settle(previous,from,to,-3.60,0.)==0.);
  assert(step(0.,.86,0.,false,false,true)==.86);
  assert(step(0.,.4,.5,false,false)==0.&&step(0.,-.4,0.,true,false)==-.4);
  assert(step(3.,3.5,0.,false,false)<.65&&step(3.,3.5,2.,false,true)==0.);
  epic::guard::State life;
  life.broken=20;life.hits=3;life.stamina=4.5;
  life.join(true);
  assert(!life.interrupted()&&!life.hits&&life.stamina==4.5&&life.sinceSpend==0);
  life.join(false);
  for(unsigned i=0;i<29;++i)life.tick({});
  assert(life.stamina==0.);
  life.tick({});
  assert(std::abs(life.stamina-.15)<1.e-6);
  for(unsigned i=0;i<100;++i)life.tick({});
  assert(life.stamina==15.);
  epic::guard::State pool;
  pool.hits=1;pool.sinceHit=39;
  assert(spend(pool,60,false)&&pool.stamina==9.);
  // Action ticks do not shorten the post-roll or hit recovery wait.
  for(int i=0;i<15;++i)pool.tick({},epic::skills::Id::guard,true);
  assert(pool.sinceSpend==0&&pool.stamina==9.);
  pool.stagger=12;
  for(int i=0;i<12;++i)pool.tick({});
  assert(pool.sinceSpend==0&&pool.stamina==9.);
  for(int i=0;i<29;++i)pool.tick({});
  assert(pool.stamina==9.&&pool.hits==0);
  pool.tick({});
  assert(std::abs(pool.stamina-9.260204f)<1.e-6);
  auto previousStamina=pool.stamina;
  pool.tick({},epic::skills::Id::guard,true);
  assert(pool.stamina>previousStamina);
  pool.stamina=3.;
  assert(!spend(pool,40,false)&&spend(pool,40,true)&&pool.stamina==3.);
  pool.broken=1;assert(!spend(pool,40,true));
 }
 {
  using epic::guard::pose;
  epic::guard::State state;
  auto swordGuard=pose(Family::SWORD,Family::FIST);
  assert(pose(Family::SWORD,Family::SHIELD).empty()&&pose(Family::DAGGER,Family::FIST).empty());
  assert(pose(Family::TACHI,Family::FIST)=="biped/skill/guard_longsword");
  assert(pose(Family::SPEAR,Family::FIST)=="biped/skill/guard_spear");
  {
   using epic::guard::Source;
   using epic::skills::Id;
   epic::skills::Loadout skills;
   assert(!skills.allowed(Id::parrying,0,false,Id::parrying));
   skills.read(epic::skills::learned(*epic::skills::lookup(Id::guard)));
   assert(!skills.allowed(Id::parrying,0,false,Id::parrying));
   assert(!skills.allowed(Id::impact_guard,0,true,Id::impact_guard));
   skills.read(epic::skills::Loadout::choice(*epic::skills::lookup(Id::guard)));
   assert(skills.allowed(Id::parrying,0,false,Id::parrying));
   assert(skills.allowed(Id::impact_guard,0,false,Id::impact_guard));
   for(int age:{0,7,8,12}){
    epic::guard::State g;
    for(int i=0;i<=age;++i)g.tick(swordGuard,Id::parrying);
    assert(g.intercept(1.,Family::SWORD,Source::projectile));
    assert(g.parried==(age<8));
    if(g.parried){
     assert(g.clip()=="biped/skill/guard_sword_hit_active1"&&std::abs(g.stamina-14.95)<.0001);
     assert(g.intercept(1.)&&!g.parried);
     g.tick({},Id::parrying);g.tick(swordGuard,Id::parrying);
     assert(g.intercept(1.)&&g.parried&&g.clip()=="biped/skill/guard_sword_hit_active2");
    }
   }
   epic::guard::State heavy;
   heavy.tick(swordGuard);
   auto impact=epic::stun::impact("minecraft:iron_sword",false,2);
   assert(heavy.intercept(1.,Family::SWORD,Source::melee,impact));
   assert(std::abs(heavy.stamina-(15.-.6*1.736))<.00001);
   assert(heavy.intercept(1.,Family::SWORD,Source::melee,4.));
   assert(std::abs(heavy.stamina-(15.-.6*1.736-1.2*4.))<.00001);
   epic::guard::State meter;
   meter.tick(swordGuard);
   for(double expected:{12.3,6.9}){
    assert(meter.intercept(1.,Family::SWORD,Source::melee,4.5));
    for(int t=0;t<64;++t)meter.tick(swordGuard);
    assert(std::abs(meter.stamina-expected)<1.e-6&&meter.sinceSpend==0);
   }
   assert(meter.intercept(1.,Family::SWORD,Source::melee,4.5));
   assert(meter.broken==41&&std::abs(meter.stamina-6.9)<1.e-6);
   for(int t=0;t<40;++t)meter.tick(swordGuard);
   assert(meter.broken==1&&!meter.blocking()&&meter.penalty>0.&&meter.sinceSpend==0);
   meter.tick(swordGuard);
   assert(!meter.broken&&meter.blocking()&&meter.penalty==0.);
   assert(meter.intercept(1.,Family::SWORD,Source::melee,4.5)&&!meter.broken);
   for(int t=0;t<40;++t)meter.tick({});
   assert(meter.penalty>0.);
   meter.tick({});
   assert(meter.penalty==0.);
   meter.tick(swordGuard);
   assert(meter.intercept(1.)&&meter.penalty>.0);
   meter.dealtDamage();
   assert(!meter.hits&&meter.penalty==0.);
   epic::guard::State last;
   last.stamina=.01;
   last.tick(swordGuard,Id::parrying);
   assert(last.intercept(1.)&&last.parried&&!last.broken&&last.stamina==.01);
   // Holding guard without another incoming hit cannot clear its accumulated penalty.
   for(auto skill:{Id::guard,Id::parrying,Id::impact_guard}){
    epic::guard::State held;
    auto blade=pose(Family::LONGSWORD,Family::FIST);
    for(int i=0;i<9;++i)held.tick(blade,skill);
    assert(held.intercept(1.,Family::LONGSWORD));
    auto penalty=held.penalty;assert(penalty>0.);
    for(int i=0;i<80;++i)held.tick(blade,skill);
    assert(held.penalty==penalty&&held.hits==1);
    for(int i=0;i<40;++i)held.tick({},skill);
    assert(held.penalty==penalty);
    held.tick({},skill);assert(held.penalty==0.&&held.hits==0);
   }
   // A confirmed outgoing strike clears the accumulated block cost, but
   // cannot refund stamina or shorten guard recovery.
   for(auto skill:{Id::guard,Id::parrying,Id::impact_guard}){
    epic::guard::State g;
    auto blade=pose(Family::LONGSWORD,Family::FIST);
    for(int i=0;i<9;++i)g.tick(blade,skill);
    assert(g.intercept(1.,Family::LONGSWORD));
    assert(g.intercept(1.,Family::LONGSWORD)&&g.penalty>0.&&g.hits==2);
    auto stamina=g.stamina;auto reaction=g.reaction;auto parryTick=g.parryTick;
    auto penalty=g.penalty;
    g.dealtHealthDamage(false,20.,15.);
    g.dealtHealthDamage(true,20.,20.);
    g.dealtHealthDamage(true,20.,21.);
    assert(g.penalty==penalty&&g.hits==2);
    g.dealtHealthDamage(true,20.,15.);
    assert(g.penalty==0.&&g.hits==0&&g.stamina==stamina&&g.reaction==reaction&&g.parryTick==parryTick);
    assert(g.intercept(1.,Family::LONGSWORD));
    assert(std::abs(g.penalty-(skill==Id::impact_guard?.2:.6))<1.e-8&&g.hits==1);
   }
   epic::guard::State timed;
   timed.tick(swordGuard,Id::parrying);timed.tick({},Id::parrying);
   timed.tick(swordGuard,Id::parrying);
   assert(timed.intercept(1.)&&!timed.parried);
   epic::guard::State g;
   g.tick(pose(Family::SPEAR,Family::FIST),Id::impact_guard);
   assert(!g.intercept(-1.,Family::SPEAR,Source::magic));
   assert(!g.intercept(1.,Family::SWORD,Source::projectile));
   assert(g.intercept(1.,Family::SPEAR,Source::projectile)&&std::abs(g.stamina-14.9)<1.e-6);
   assert(g.intercept(1.,Family::SPEAR,Source::explosion,4.)&&std::abs(g.stamina-13.3)<1.e-6);
   static_assert(epic::skills::drop("minecraft:creeper",.01f,.6f)==Id::impact_guard);
   static_assert(epic::skills::drop("minecraft:enderman",.01f,.7f)==Id::parrying);
  }
  assert(!state.intercept(1.));
  state.tick(swordGuard);
  assert(!state.intercept(-1.)&&!state.intercept(0.));
  assert(state.intercept(1.)&&state.clip()=="biped/skill/guard_sword_hit");
  for(int t=0;t<10;++t)state.tick(swordGuard);
  assert(state.clip()==swordGuard);
  for(int t=0;t<15&&state.blocking();++t)assert(state.intercept(1.));
  assert(!state.intercept(1.)&&state.clip()=="biped/skill/guard_break1");
  for(int t=0;t<160;++t)state.tick({});
  assert(state.stamina==15.&&!state.hits&&!state.blocking());
 }
 using epic::movement::transitionSeconds;
 using epic::movement::fistView;
 static_assert(fistView(true,true,"",false)&&fistView(true,true,"",true));
 static_assert(fistView(true,true,"minecraft:air",false)&&fistView(true,true,"epicfight:glove",false));
 static_assert(!fistView(true,true,"minecraft:filled_map",false)&&!fistView(true,true,"minecraft:shield",false));
 static_assert(!fistView(true,false,"",false)&&!fistView(false,true,"",false)&&fistView(false,true,"",true));
 using epic::movement::hostEndpoint;
 using epic::movement::attackTransition;
 using epic::innate::attackTime;
 assert(attackTime(2,1.,.1,false)==0.);
 assert(std::abs(attackTime(2,1.25,.08,false)-.045)<1.e-8);
 assert(std::abs(attackTime(12,2.,.15,true)-1.05)<1.e-8);
 assert(std::abs(attackTime(13,2.,.15,true)-1.10)<1.e-8);
 static_assert(hostEndpoint("biped/living/landing")&&transitionSeconds("biped/living/landing")==.03f);
 static_assert(hostEndpoint("biped/combat/player_hit_long")&&transitionSeconds("biped/combat/player_hit_long")==.08f);
 static_assert(hostEndpoint("biped/combat/player_hit")&&transitionSeconds("biped/combat/player_hit")==.05f);
 static_assert(hostEndpoint("biped/combat/hit_on_mount")&&transitionSeconds("biped/combat/hit_on_mount")==.08f);
 static_assert(transitionSeconds("biped/living/idle")==.15f);
 static_assert(transitionSeconds("biped/living/walk")==.15f);
 static_assert(transitionSeconds("biped/living/run")==.15f);
 static_assert(transitionSeconds("biped/combat/bow_shot_up")==.05f);
 static_assert(transitionSeconds("biped/combat/crossbow_shot_mid")==.15f);
 static_assert(transitionSeconds("biped/combat/javelin_throw_down")==.08f);
 static_assert(transitionSeconds("biped/skill/guard_longsword_hit_active1")==.05f);
 static_assert(transitionSeconds("biped/living/jump")==.083f);
 static_assert(transitionSeconds("biped/skill/roll_forward")==.1f);
 static_assert(hostEndpoint("biped/skill/roll_backward")&&hostEndpoint("biped/skill/step_right"));
 static_assert(hostEndpoint("biped/combat/bow_shot_mid")&&hostEndpoint("biped/combat/crossbow_shot_up"));
 static_assert(hostEndpoint("biped/combat/javelin_throw_down")&&hostEndpoint("biped/combat/crossbow_reload"));
 static_assert(!hostEndpoint("biped/skill/guard_sword")&&!hostEndpoint("release"));
 static_assert(transitionSeconds("biped/skill/guard_greatsword_hit")==.05f);
 static_assert(transitionSeconds("biped/skill/guard_greatsword")==.25f);
 static_assert(transitionSeconds("biped/living/eat_mainhand")==.35f);
 assert(attackTransition(.25,1.05)==.25f);
 assert(attackTransition(.1,1.)==.1f);
 assert(attackTransition(.05,1.)==.05f);
 assert(attackTransition(.1,.8)==.15f);
 using epic::movement::curveTime;
 using epic::movement::elapsedAfterSample;
 // Two render passes at the same instant must preserve one frame of
 // progress. At the end, keep the reset performed by the controller.
 float elapsed=0.f;
 for(int i=0;i<6;++i){
  auto sample=curveTime(elapsed,.05f);
  elapsed=elapsedAfterSample(elapsed,sample,sample+1.f/120.f);
  sample=curveTime(elapsed,.05f);
  elapsed=elapsedAfterSample(elapsed,sample,sample);
 }
 assert(std::abs(elapsed-.05f)<1.e-6f);
 assert(elapsedAfterSample(elapsed,.4f,0.f)==0.f);
 for(float duration:{.05f,.083f,.1f,.15f,.25f,.35f}){
  assert(curveTime(0,duration)==0.f);
  assert(curveTime(duration/2,duration)==epic::movement::curveDuration/2);
  assert(curveTime(duration,duration)==epic::movement::curveDuration);
  assert(curveTime(duration+.05f,duration)==epic::movement::curveDuration);
 }
 assert(living(Family::TACHI,Style::TWO_HAND,"RUN","run")=="layer.tachi.run");
 assert(living(Family::TACHI,Style::TWO_HAND,"SWIM","swim")=="layer.tachi.swim");
 assert(living(Family::CROSSBOW,Style::ONE_HAND,"WALK","walk")=="layer.crossbow.walk");
 assert(living(Family::GREATSWORD,Style::TWO_HAND,"RUN","run")=="biped/living/run_greatsword");
 assert(living(Family::FIST,Style::ONE_HAND,"WALK","walk")=="biped/living/walk");
 static_assert(combos.size()==29&&motions.size()==108&&skills.size()==15);
 static_assert(classify("minecraft:diamond_sword")==Family::SWORD);
 static_assert(classify("minecraft:copper_axe")==Family::AXE);
 static_assert(classify("epicfight:diamond_dagger")==Family::DAGGER);
 static_assert(classify("tacz:diamond_sword")==Family::unknown);
 static_assert(classify("epicfight:uchigatana_sheath")==Family::unknown);
 static_assert(classify("minecraft:air")==Family::FIST);
 static_assert(style(Family::SPEAR,Family::SHIELD)==Style::ONE_HAND);
 static_assert(style(Family::SWORD,Family::SWORD)==Style::TWO_HAND);
 static_assert(combo(Family::DAGGER,Style::TWO_HAND)->count==4);
 static_assert(combo(Family::SWORD,Style::ONE_HAND)->count==3);
 static_assert(jumpingMount("minecraft:horse")&&jumpingMount("minecraft:camel"));
 static_assert(!jumpingMount("minecraft:boat")&&!jumpingMount("minecraft:minecart"));
 static_assert(!mountedStrike("minecraft:boat",true,Family::SWORD));
 static_assert(!mountedStrike("minecraft:horse",false,Family::SWORD));
 static_assert(mountedStrike("minecraft:horse",true,Family::SPEAR));
 static_assert(!mountedStrike("minecraft:horse",true,Family::GREATSWORD));
 static_assert(mountStows("minecraft:horse",Family::GREATSWORD));
 static_assert(mountStows("minecraft:mule",Family::LONGSWORD));
 static_assert(!mountStows("minecraft:boat",Family::GREATSWORD));
 static_assert(!mountStows("minecraft:horse",Family::BOW));
 static_assert(combo(Family::SPEAR,Style::MOUNT)->mount=="biped/combat/spear_mount_attack");
 static_assert(motion(Family::BOW,Style::ONE_HAND,"AIM")->count==4);
 static_assert(motion(Family::LONGSWORD,Style::TWO_HAND,"IDLE")->variants[0]=="biped/living/hold_longsword");
 for(auto const& c:combos){assert(c.count<=4);if(c.style==Style::MOUNT){assert(!c.mount.empty()&&!c.count);}else{assert(c.count&&!c.dash.empty()&&!c.air.empty());}}
 auto a=audit([](auto p){return !expectedMissing(p);});assert(a.missing==0&&a.knownMissing==0);
 auto b=audit([](auto){return false;});assert(b.missing==b.references&&b.knownMissing==2);
 // Synthetic local cache: verify source binding, sword parity, independent
 // combo state, missing-clip rejection, and non-sword render duration.
 epic::rig::Rig rig;epic::rig::Joint root;root.name="Root";root.sourceId=0;rig.joints.push_back(root);
 epic::weaponpreview::Catalog cat;
 auto make=[](std::string_view name,double duration){
  epic::cache::Clip clip;clip.name=name;epic::cache::Track track;track.name="Root";
  epic::cache::Key k;k.encoding=epic::cache::Encoding::trs;k.values[3]=1;k.values[7]=k.values[8]=k.values[9]=1;
  track.keys.push_back(k);k.seconds=duration;track.keys.push_back(k);clip.tracks.push_back(track);return clip;
 };
 for(auto const& phase:epic::reference::swordActions)assert(cat.add(rig,make(phase.clip,.6)));
 assert(cat.add(rig,make("biped/combat/axe_auto1",.8)));
 assert(cat.add(rig,make("biped/combat/axe_auto2",1.2)));
 auto bad=make("bad",.5);bad.tracks[0].name="Unmatched";assert(!cat.add(rig,bad));
 assert(cat.find("biped/combat/sword_dash")==epic::reference::dash);
 assert(cat.add(rig,make("biped/combat/sword_airslash",.5)));
 assert(cat.add(rig,make("biped/combat/sword_mount_attack",.9)));
 assert(cat.add(rig,make("biped/living/hold_dual",0)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto1",.6)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto2",.6)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto3",.6)));
 cat.buildSequences();
 auto dual=cat.select("minecraft:iron_sword","minecraft:diamond_sword");
 assert(dual&&dual->style==Style::TWO_HAND&&dual->count==3);
 assert(cat.select("minecraft:iron_sword","tacz:iron_sword")->style==Style::ONE_HAND);
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash)==cat.find("biped/combat/sword_dash"));
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::air)==cat.find("biped/combat/sword_airslash"));
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::mount)==cat.find("biped/combat/sword_mount_attack"));
 assert(!cat.attack(Family::AXE,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash));
 auto hold=cat.motion(Family::SWORD,Style::TWO_HAND,"IDLE");
 assert(hold&&cat.entries()[*hold].duration==0);
 assert(!cat.motion(Family::SWORD,Style::TWO_HAND,"IDLE",1));
 assert(!cat.motion(Family::SWORD,Style::ONE_HAND,"UNREGISTERED"));
 auto sword=cat.select("minecraft:iron_sword");auto axe=cat.select("minecraft:iron_axe");
 assert(sword&&axe&&!cat.select("tacz:iron_sword")&&!cat.select("minecraft:iron_hoe"));
 epic::weaponpreview::Clock clock;epic::preview::Identity id{42,0};
 assert(clock.align(id,sword,epic::reference::dash,true));
 assert(clock.initial(cat)->clip==epic::reference::dash);
 assert(!clock.align(id,sword,epic::reference::dash,false));
 clock.clear();
 assert(!clock.initial(cat));assert(clock.swing(id,sword,cat));
 epic::movement::Locomotion locomotion;
 using Move=epic::movement::Clip;
 {
  epic::movement::Locomotion hit;
  auto step=[&](double z,bool recoil,bool held=false){
   hit.tick(id,0,z,true,false,false,false,false,held,false,false,recoil);
   return hit.moving();
  };
  assert(!step(0,false));
  assert(step(.1,false,true));
  assert(!step(-.2,true));
  assert(!step(-.34,true));
  assert(!step(-.39,false)); // residual impulse on the first free tick
  assert(!step(-.39,false));
  assert(step(-.28,false));
  assert(!step(-.58,true,true));
  assert(step(-.48,false,true)); // held input resumes without a new key press
 }
 {
  epic::movement::Locomotion sneak;
  sneak.tick(id,0,0,true,false,false);
  assert(sneak.tick(id,.001,0,true,false,false)==Move::idle);
  assert(sneak.tick(id,.009,0,true,false,false,false,false,true,true)==Move::walk);
  sneak.tick(id,.2,0,true,false,false,true,false,false,false,true);
  assert(sneak.tick(id,.35,0,true,false,false)==Move::idle&&!sneak.moving());
  assert(sneak.tick(id,.45,0,true,false,false,false,false,true)==Move::walk);
  assert(epic::weapons::living(epic::weapons::Family::UCHIGATANA,epic::weapons::Style::TWO_HAND,"SNEAK","sneak")=="layer.uchigatana.sneak");
 }
 auto move=[&](double x,bool sprint=false,bool attack=false,bool eligible=true){
  return locomotion.tick(id,x,0,eligible,sprint,attack);
 };
 // Delayed root displacement must not start a walk on an idle combo.
 // Holding forward still resumes movement on the first unlocked step.
 {
  epic::movement::Locomotion chain;
  chain.tick(id,0,0,true,false,false,true);
  chain.tick(id,0,.59,true,false,false,true,true);
  chain.tick(id,0,1.28,true,false,false,false,true,false);
  assert(!chain.moving());
  assert(chain.tick(id,0,1.4,true,false,false,false,true,true)==Move::walk);
  assert(chain.tick(id,0,1.6,true,true,false,false,true,true)==Move::run);
 }
 assert(move(0)==Move::idle);
 assert(move(.2)==Move::walk);assert(move(.4)==Move::idle);
 assert(move(.7,true)==Move::run);
 assert(move(1,true,true)==Move::idle);
 for(int i=1;i<12;++i)assert(move(1+i*.1,true)==Move::idle);
 assert(locomotion.tick(id,2.15,0,true,true,false,true)==Move::idle);
 assert(move(2.2,true)==Move::run);
 assert(move(2.2,true)==Move::idle);assert(move(2.2,true)==Move::idle);
 assert(move(2.2,true)==Move::release);
 assert(move(2.4)==Move::walk);
 assert(move(2.6,false,false,false)==Move::release);
 assert(move(2.8,false,false,false)==Move::idle);
 auto initial=clock.initial(cat);assert(initial&&initial->clip==0&&initial->seconds==0.f);
 assert(clock.initial(cat));assert(!clock.swing(id,sword,cat));
 assert(clock.recovering(id));assert(!clock.recovering({0,0}));
 auto identity=epic::pose::Matrix{};
 for(auto name:{"minecraft:diamond_pickaxe","minecraft:copper_axe","minecraft:iron_shovel","minecraft:wooden_hoe"})
  assert(epic::firstperson::tool(name));
 for(auto name:{"minecraft:stone_sword","minecraft:bow","epicfight:glove","other:diamond_axe","minecraft:air"})
  assert(!epic::firstperson::tool(name));
 auto grip=epic::firstperson::blade(identity);assert(grip&&grip->grip.z==-.13&&grip->tip.z==-.95);
 assert(epic::firstperson::project(identity,0,.6)->x==0);
 assert(epic::firstperson::project(identity,.6,.6)->yaw==0);
 assert(epic::firstperson::project(identity,.2,.6)->yaw<0);
 identity.m[0]=NAN;assert(!epic::firstperson::project(identity,.2,.6));

 assert(clock.initial(cat)->seconds==0.f);
 for(unsigned i=1;i<=8;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==0&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(!clock.recovering(id));
 assert(!clock.initial(cat));assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==1);
 for(unsigned i=1;i<=8;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==1&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==2);
 for(unsigned i=1;i<=12;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==2&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==0);
 assert(!clock.tick(id,axe,cat));assert(clock.swing(id,axe,cat));
 auto f=clock.tick(id,axe,cat);assert(f&&f->clip==4&&std::abs(f->duration-.8)<1e-6);
 assert(!clock.swing(id,axe,cat));
 for(unsigned i=1;i<16;++i)assert(clock.tick(id,axe,cat));
 assert(clock.swing(id,axe,cat));assert(clock.tick(id,axe,cat)->clip==5);
 assert(!clock.tick({42,1},axe,cat));
 auto dash=cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash);
 assert(dash&&clock.swing(id,sword,cat,dash));
 auto dashFrame=clock.tick(id,sword,cat);
 assert(dashFrame&&dashFrame->clip==*dash);
 assert(!clock.swing(id,sword,cat));
 for(unsigned i=2;i<=12;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==*dash&&std::abs(f->seconds-i/20.)<1e-6);}
 // Source dash visual ends at .60; its separate recovery gate is .65.
 assert(!clock.swing(id,sword,cat));assert(!clock.tick(id,sword,cat));
 assert(clock.swing(id,sword,cat));assert(clock.tick(id,sword,cat)->clip==0);
 assert(!clock.tick(id,dual,cat));assert(clock.swing(id,dual,cat));
 assert(clock.tick(id,dual,cat)->clip==dual->ids[0]);
 assert(!clock.swing(id,dual,cat,999999u));assert(!clock.active());
 epic::render::Mailbox box;epic::render::Frame frame;std::array<epic::pose::Matrix,1> skin{};
 auto now=epic::render::Time{}+std::chrono::seconds(1);
 assert(box.publish(id,1,{4,1.1f,1.2},skin,now));
 assert(box.read(id,1,now,frame));
 assert(epic::render::renderTime(frame,now));
 assert(!box.publish(id,1,{4,1.3f,1.2},skin,now));
 assert(!box.publish(id,1,{4,0,0},skin,now));
}
