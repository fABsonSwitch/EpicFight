#include "host_sword.hpp"
#include "world_sword.hpp"
#include "targeted_sword.hpp"
#include "stun.hpp"
#include "undead.hpp"
#include <cassert>
using namespace epic;
int main(){
 {
  epic::undead::Series mob;
  using namespace epic::undead;
  mob.equip(epic::undead::select("minecraft:skeleton","minecraft:bow"));
  assert(!mob.think(1.,true,false,[]{return 0.f;})&&mob.style.phases().empty());
  assert(mob.locomotion({},true)==Motion::idle);
  for(int i=1;i<=12;++i)assert(mob.locomotion({0,0,i%2*.01},true)==Motion::idle);
  mob.locomotion({0,0,.1},true);
  assert(mob.locomotion({0,0,.2},true)==Motion::chase);
  for(int i=0;i<3;++i)assert(mob.locomotion({0,0,.2},true)==Motion::chase);
  assert(mob.locomotion({0,0,.2},true)==Motion::idle);
  assert(mob.lunge(.3,.6,.6,1)==0.&&mob.lunge(.3,1.2,.6,1)==.3);
  assert(std::abs(mob.lunge(.3,1.,.6,1)-.16)<1e-6);
  assert(mob.lunge(-.2,.5,.6,1)==-.2&&mob.lunge(.3,.5,.6,-1)==.3);
  assert(mob.lunge(.4,1.78,1.275,1)==0.);
  assert(!mob.awaitSelection(true));
  for(auto item:{"epicfight:iron_spear","epicfight:iron_greatsword"}){
   mob.equip(select("minecraft:husk",item));
   assert(std::abs(mob.clearance(.6)-1.84)<1e-6);
   assert(mob.lunge(.3,1.8,.6,1)==0.);
   assert(std::abs(mob.lunge(.4,2.,.6,1)-.16)<1e-6);
  }
  assert(select("minecraft:husk","epicfight:glove").weaponReach()==.2);
  assert(select("minecraft:husk","minecraft:air").weaponReach()==0.);
  assert(select("minecraft:enderman","").weaponReach()==0.);
  mob.equip(select("minecraft:husk","minecraft:iron_sword"));
  assert(std::abs(mob.clearance(.6)-1.04)<1e-6);
  assert(mob.lunge(.3,1.,.6,1)==0.);
  mob.begin({{},0.},1.);
  while(mob.busy())++mob.age;
  assert(mob.awaitSelection(true)&&mob.awaitSelection(true)&&!mob.awaitSelection(true));
  mob.cancel();
  assert(!mob.awaitSelection(true));
  mob.equip(select("minecraft:husk","minecraft:iron_sword","minecraft:diamond_sword"));
  assert(mob.style.pattern==Pattern::paired);
  for(unsigned i=0;i<2;++i){
   auto clip=mob.style.phases()[i].clip;
   assert(sweep::socket(clip,.42)=="Tool_L"&&sweep::socket(clip,.68)=="Tool_R");
  }
  using namespace stun;
  for(auto family:{weapons::Family::BOW,weapons::Family::CROSSBOW,weapons::Family::TRIDENT}){
   auto shot=rangedHit(family);
   bool thrown=family==weapons::Family::TRIDENT;
   assert(shot&&shot->strike.kind==Kind::shortHit&&shot->negation==(thrown?20:0));
   assert(shot->strike.impact==(thrown?1.3f:.5f));
   assert(State{}.apply(shot->strike).kind==Kind::shortHit);
  }
  assert(!rangedHit(weapons::Family::unknown));
  auto near=[](float a,float b){return std::abs(a-b)<1.e-5f;};
  static_assert(finisher("biped/combat/greatsword_dash")&&finisher("biped/combat/spear_twohand_airslash"));
  static_assert(!finisher("biped/skill/wrathful_lighting")&&!finisher("biped/combat/trident_auto1"));
  static_assert(stun::humanoid("minecraft:wither_skeleton")&&stun::humanoid("skeleton"));
  static_assert(!stun::humanoid("minecraft:creeper")&&!stun::humanoid("example:skeleton"));
  assert(!rush::biped("minecraft:wither_skeleton"));
  stun::State prone;
  prone.apply({Kind::knockdown,1.8f});
  for(int i=0;i<49;++i){assert(prone.down());prone.tick();}
  assert(!prone.down());
  for(auto kind:{Kind::shortHit,Kind::longHit,Kind::knockdown}){
   stun::State rider;
   rider.apply({kind,1.8f});
   rider.mountedRecoil();
   assert(!rider.down()&&!rider.heavy&&rider.remaining==12);
   for(int t=0;t<12;++t)rider.tick();
   assert(!rider.remaining);
  }
  assert(near(impact("minecraft:iron_sword",false),1.4f));
  assert(near(impact("minecraft:iron_sword",false,2),1.4f*1.24f));
  assert(near(impact("epicfight:iron_spear",true),2.8f));
  assert(near(impact("epicfight:iron_spear",false),2.1f));
  assert(near(impact("epicfight:stone_dagger",false),1.1f));
  assert(near(impact("minecraft:wooden_hoe",false),.1f));
  assert(near(armorValue("minecraft:turtle_helmet"),.75f));
  assert(near(arsenal::armor("minecraft:turtle_helmet"),5.));
  assert(near(armorValue("example:turtle_helmet"),0.)&&near(arsenal::armor("example:turtle_helmet"),0.));
  assert(near(armorValue("minecraft:netherite_leggings"),4.5f));
  assert(near(bodyWeight("minecraft:husk",true),bodyWeight("minecraft:husk",false)/4));
  assert(near(bodyWeight("zoglin",true),bodyWeight("zoglin",false)/4));
  assert(near(bodyWeight("piglin",true)+arsenal::armor("minecraft:iron_boots"),16.83332f));
  armor::Defense cloth;
  double weight=0,stunArmor=0;
  for(int i=0;i<4;++i){
   auto part=armor::strayCloth("minecraft:stray",i);
   assert(cloth.add(part));
   weight+=arsenal::armor(part);
   stunArmor+=armorValue(part);
  }
  assert(near(weight,4)&&near(stunArmor,1.2f)&&cloth.points==6&&cloth.toughness==0);
  assert(armor::strayCloth("minecraft:skeleton",0).empty()&&armor::strayCloth("minecraft:stray",3).empty());
  State victim;
  auto hit=victim.apply(strike(0,1.4f));
  assert(hit.kind==Kind::shortHit&&hit.ticks()==8&&near(hit.push,.39f));
  assert(near(victim.reduction,.8f));
  victim.tick();
  assert(victim.remaining==7&&near(victim.reduction,.754f));
  assert(victim.apply(strike(0,1.4f)).kind==Kind::shortHit);
  assert(victim.apply(strike(0,1.4f)).kind==Kind::none);
  auto heavy=victim.apply(strike(arsenal::edge,1.4f));
  assert(heavy.heavy()&&heavy.ticks()==17&&near(heavy.push,.112f));
  for(int i=0;i<17;++i)victim.tick();
  assert(!victim.remaining);
  auto hold=victim.apply(strike(arsenal::spire,2.1f));
  assert(!hold.heavy()&&!hold.push&&hold.ticks()==22);
  for(int i=0;i<60;++i)victim.tick();
  assert(!victim.remaining&&victim.reduction==0.f);
  victim.equip(7.5f);
  for(int i=0;i<50;++i)victim.tick();
  assert(near(victim.reduction,.5f));
  assert(victim.apply(strike(0,1.4f),0,true).kind==Kind::none);
  assert(victim.apply(strike(0,1.4f),0,false,1.5f).kind==Kind::none);
  assert(State{}.apply(strike(0,6)).kind==Kind::longHit);
  auto incoming=[](int level){return State{}.apply({Kind::shortHit,impact("epicfight:netherite_greatsword",false,level)});};
  assert(incoming(1).kind==Kind::shortHit);
  assert(incoming(2).kind==Kind::longHit&&incoming(2).ticks()==17);
  State worn;
  float mixed=armorValue("minecraft:chainmail_helmet")+armorValue("minecraft:diamond_chestplate")
             +armorValue("minecraft:netherite_leggings")+armorValue("minecraft:chainmail_boots");
  assert(near(mixed,10.5f));
  for(int i=0;i<60;++i){worn.equip(mixed);worn.tick();}
  assert(near(worn.reduction,10.5f/18.f));
  auto netherite=worn;
  assert(netherite.apply({Kind::shortHit,impact("epicfight:netherite_greatsword",false,2)},.1f).ticks()==7);
  auto reduced=worn.apply({Kind::shortHit,impact("epicfight:netherite_greatsword",false,2)});
  assert(reduced.kind==Kind::shortHit&&reduced.ticks()==8);
  for(int i=0;i<60;++i){worn.equip(0);worn.tick();}
  assert(worn.reduction==0.f);
 }
 assert(targetedsword::spentImpulse(0,1.675,0,.914));
 assert(targetedsword::spentImpulse(-.3,.4,-.15,.2));
 assert(!targetedsword::spentImpulse(0,1.,.2,.5));
 assert(!targetedsword::spentImpulse(0,1.,0.,-1.));
 assert(!targetedsword::spentImpulse(0,1.,0.,1.));
 assert(!targetedsword::spentImpulse(0,0.,0.,0.));
 {
  struct Victim {int mInvulnerableTime;};
  Victim husk{},other{7};
  auto find=[&]{return &husk;};
  for(int initial:{0,1,5,10,20}){
   husk.mInvulnerableTime=initial;
   for(bool hit:{true,false}){
    auto accepted=targetedsword::attackContact(husk,find,[&]{
     assert(!husk.mInvulnerableTime&&other.mInvulnerableTime==7);
     husk.mInvulnerableTime=10;
     return hit;
    });
    assert(accepted==hit&&husk.mInvulnerableTime==initial);
   }
  }
  targetedsword::attackContact(husk,[&]{return &other;},[]{return true;});
  assert(other.mInvulnerableTime==7);
  targetedsword::attackContact(husk,[]()->Victim*{return nullptr;},[]{return true;});
 }
 targetedsword::ThrustHit thrust{12,100};
 assert(thrust.matches(12,100,2)&&!thrust.matches(12,101,2));
 assert(!thrust.matches(11,100,2)&&!thrust.matches(12,100,0)&&!thrust.matches(12,100,11));
 // A local tick before the host must not consume a Battojutsu sample.
 static_assert(!targetedsword::drawTickReady(false,16,16));
 static_assert(targetedsword::drawTickReady(true,16,16));
 static_assert(targetedsword::drawTickReady(false,16,17));
 static_assert(!targetedsword::drawTickReady(false,17,16));
 // Replay the two observed client leads and a host-first schedule.
 for(int lead:{7,23,-5}){
  unsigned hostAge=0,clientAge=0;
  double hostPosition=0.,clientPosition=0.;
  auto tick=[&](bool host){
   auto& age=host?hostAge:clientAge;
   auto& position=host?hostPosition:clientPosition;
   if(!targetedsword::drawTickReady(host,age,hostAge))return;
   auto sample=[](unsigned i){return i<=16?0.:i==17?.17794:i==18?5.910486:7.820061;};
   position+=targetedsword::forwardStep(sample(age+1),sample(age),position,false,false,false,true);
   ++age;
   if(!host)assert(clientAge<=hostAge&&clientPosition<=hostPosition);
  };
  for(int ms=-25;ms<1250;++ms){
   if(ms>=0&&ms%50==0)tick(true);
   if(ms+lead>=0&&(ms+lead)%50==0)tick(false);
  }
  assert(std::abs(clientPosition-7.820061)<1e-6&&clientPosition==hostPosition);
 }
 for(double actual:{0.,.155}){
  double previous=0.;
  for(double planned:{.17794,5.910486,7.820061}){
   auto step=targetedsword::forwardStep(planned,previous,actual,false,false,false,true);
   assert(step>0.&&step<5.9);
   actual+=step;previous=planned;
   assert(std::abs(actual-planned)<1e-6);
  }
 }
 assert(targetedsword::forwardStep(7.82,7.82,1.,false,false,false,true)==0.);
 assert(targetedsword::forwardStep(1.,0.,0.,false)==.65);
 assert(targetedsword::forwardStep(1.674514,0.,0.,false,true)==1.674514);
 assert(targetedsword::forwardStep(2.,0.,0.,false,true)==1.675);
 assert(targetedsword::forwardStep(.86,0.,.02,false,true)==.84);
 assert(targetedsword::forwardStep(.86,.86,0.,false,true)==.14);
 assert(targetedsword::forwardStep(.5,.25,.4,false)<.101);
 assert(targetedsword::forwardStep(.4,.5,.5,false)==0.);
 assert(targetedsword::forwardStep(.99,.99,.29,false)==.14);
 assert(targetedsword::forwardStep(.99,.99,.29,true)==0.);
 assert(targetedsword::forwardStep(.8,.6,1.,false)==0.);
 assert(targetedsword::forwardStep(.8,.6,.6,true)==0.);
 assert(sweep::socket("biped/combat/fist_auto1",.1)=="Tool_L");
 assert(sweep::socket("biped/combat/fist_auto2",.1)=="Tool_R");
 assert(sweep::socket("biped/combat/fist_dash",.2)=="Shoulder_R");
 assert(sweep::socket("biped/combat/dagger_dual_auto4",.2)=="Tool_R");
 assert(arsenal::combatOnly("minecraft:iron_sword"));
 assert(arsenal::combatOnly("epicfight:iron_greatsword"));
 assert(!arsenal::combatOnly("minecraft:iron_pickaxe"));
 assert(!arsenal::combatOnly("minecraft:iron_axe"));
 assert(!arsenal::combatOnly("minecraft:air"));
 assert(!arsenal::combatOnly("other:iron_sword"));
 collision::Box close{{0,.9,1.5},{.3,.9,.3}};
 auto scale=targetedsword::dashScale({},close,.6,1.47772);
 assert(std::abs(scale*1.47772-.66)<.0001);
 assert(std::abs(targetedsword::dashScale({},close,.6,1.47772,.2)*1.47772-.46)<.0001);
 assert(targetedsword::dashScale({},close,.6,1.47772,1.)==0.);
 close.center.z=4;assert(targetedsword::dashScale({},close,.6,1.47772)==1);
 close.center.z=.6;assert(targetedsword::dashScale({},close,.6,1.47772)==0);
 // Native replay bypass must be one-shot and scoped to the exact pair.
 int attackerToken{},targetToken{},otherAttacker{},otherTarget{};
 targetedsword::ReplayGate replay(&attackerToken,&targetToken);
 using Decision=targetedsword::ReplayDecision;
 assert(replay.claim(&otherAttacker,&targetToken)==Decision::unrelated);
 assert(replay.claim(&attackerToken,&otherTarget)==Decision::unrelated);
 assert(replay.claim(&attackerToken,&targetToken)==Decision::allow);
 assert(replay.claim(&attackerToken,&targetToken)==Decision::duplicate);
 assert(replay.claim(&otherAttacker,&targetToken)==Decision::unrelated);
 targetedsword::ReplayGate invalidGate(nullptr,&targetToken);
 assert(invalidGate.claim(nullptr,&targetToken)==Decision::unrelated);
 rig::Rig r;rig::Joint root;root.name="Root";root.sourceId=0;
 rig::Joint tool;tool.name="Tool_R";tool.sourceId=1;tool.parent=0;r.joints={root,tool};
 std::array<rig::BoundClip,3> clips;
 for(auto& c:clips){c.tracks.resize(2);c.tracks[1]={{0,{}},{.1,{{2,0,0},{},{1,1,1}}}};}
 host::SwordCombat host(42);
 Eligibility e{true,true,false,true,false};
 host.advance(0,e);assert(host.accept({1,42,1,Command::enter},0,e));assert(host.accept({1,42,2,Command::attack},0,e));
 auto world=[](float)->std::optional<pose::Matrix>{return pose::Matrix{};};
 unsigned calls=0,queries=0;
 auto query=[&](collision::Box box,std::span<collision::Target> out)->std::optional<std::size_t>{
  ++queries;assert(box.half.x>0&&box.half.y>0&&box.half.z>0);
  out[0]={99,{{1,0,-.35},{1,1,1}}}; // attacker
  out[1]={1,{{1,0,-.35},{1,1,1}}};
  out[2]=out[1]; // duplicate
  out[3]={2,{{1,0,-.35},{1,1,1}}};
  out[4]={3,{{100,0,0},{.1,.1,.1}}}; // out of sweep
  return 5;
 };
 auto damage=[&](std::uint64_t id){assert(id==1||id==2);++calls;return id==2;};
 host.advance(1,e);assert(host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));assert(calls==2);
 assert(!host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));
 host.advance(2,e);assert(host.tickDamage(2,e,99,r,clips,1,2,world,query,damage));assert(calls==2&&queries==2);
 host.advance(8,e);assert(host.accept({1,42,3,Command::attack},8,e));
 host.advance(10,e);assert(host.tickDamage(10,e,99,r,clips,1,1,world,query,damage));assert(calls==4);
 host.advance(11,e);assert(host.tickDamage(11,e,99,r,clips,1,1,world,query,damage));assert(calls==4&&queries==3);
 host.advance(16,e);assert(host.accept({1,42,4,Command::attack},16,e));
 host.advance(18,e);auto invalid=[](float)->std::optional<pose::Matrix>{return {};};
 assert(!host.tickDamage(18,e,99,r,clips,1,1,invalid,query,damage));
 assert(!host.tickDamage(18,e,99,r,clips,1,1,world,query,damage));
 e.sleeping=true;host.advance(19,e);assert(!host.tickDamage(19,e,99,r,clips,1,1,world,query,damage));
 assert(calls==4&&!host.battle());

 // Reference world conversion: at yaw zero the source forward -Z
 // becomes world +Z; yaw 90 faces -X, and origin is at the feet.
 auto m=worldsword::modelToWorld({{10,64,20},0});assert(m);
 auto p=pose::transformPoint(*m,{0,1,-1});assert(p.x==10&&p.y==65&&p.z==21);
 m=worldsword::modelToWorld({{10,64,20},90});assert(m);
 p=pose::transformPoint(*m,{0,1,-1});assert(std::abs(p.x-9)<1e-7&&std::abs(p.z-20)<1e-7);
 auto mid=worldsword::interpolate({{0,64,0},179},{{2,64,0},-179},.5);
 assert(mid&&mid->feet.x==1&&std::abs(mid->yawDegrees-180)<1e-7);
 assert(!worldsword::interpolate({{0,0,0},0},{{10,0,0},0},.5));
 assert(!worldsword::bounds({1,0,0},{0,1,1}));
 auto b=worldsword::bounds({0,0,0},{2,2,2});assert(b&&b->half.x==1&&b->center.y==1);
 collision::StrikeLedger ledger;unsigned contacts=0;
 std::array<collision::OBB,1> boxes{collision::swordBox({})};
 auto worldQuery=[](collision::Box,std::span<collision::Target> out)->std::optional<std::size_t>{
  out[0]={99,{{0,0,0},{1,1,1}}};
  out[1]={1,{{0,0,0},{.1,.1,.1}}};
  out[2]=out[1];out[3]={2,{{100,0,0},{.1,.1,.1}}};return 4;
 };
 auto contact=[&](auto id){assert(id==1);++contacts;return true;};
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(contacts==1);

 // Host attack request is deferred to source contact time and consumed
 // once, independently of the native result. No duplicate vanilla replay.
 rig::Sample scratchForTest;sweep::Samples boxesForTest;
 targetedsword::State state;preview::Identity attacker{99,0};
 worldsword::ActorPose at{{0,0,0},0};
 auto request=[&](std::uint64_t id=1){return targetedsword::Request{attacker,id,"minecraft:iron_sword",at};};
 // A paired target callback retains its original dispatch ticket, but a
 // replacement before tick one must broadcast even if the clip is identical.
 {
  targetedsword::State dispatch;
  assert(!dispatch.startingTicket());
  auto swing=request(0);swing.sweepOnly=true;
  assert(dispatch.begin(swing));
  auto ticket=dispatch.startingTicket();auto clip=dispatch.startingClip();
  assert(ticket&&clip);
  auto paired=request();
  assert(dispatch.begin(paired)&&dispatch.startingTicket()==ticket);
  paired.weapon="minecraft:diamond_sword";
  assert(dispatch.begin(paired)&&dispatch.startingClip()==clip);
  assert(dispatch.startingTicket()&&dispatch.startingTicket()!=ticket);
  dispatch.tick(attacker,paired.weapon,at);
  assert(!dispatch.startingTicket());
  dispatch.clear();assert(!dispatch.startingTicket());
 }
 // A changed mainhand must invalidate the old action before startingClip,
 // sound and movement dispatch (not just later in tick).
 {
  targetedsword::State bound;
  assert(bound.begin(request()));
  assert(bound.startingClip()&&!bound.cancelIfMainhandChanged("minecraft:iron_sword"));
  assert(bound.cancelIfMainhandChanged("minecraft:diamond_sword"));
  assert(!bound.startingClip()&&!bound.tracking()&&!bound.startsSwingSound());
  assert(bound.begin(request()));
  std::optional<targetedsword::Contact> issued;
  for(unsigned tick=0;tick<30&&!issued;++tick)issued=bound.tick(attacker,"minecraft:iron_sword",at);
  assert(issued&&bound.cancelIfMainhandChanged("minecraft:diamond_sword"));
  targetedsword::ThrustHit previous;
  assert(!bound.claim(*issued,1,previous));
 }
 // A paired target callback cannot turn an equipment or dimension
 // change into a new attack before the accepted sweep's first tick.
 {
  targetedsword::State bound;
  auto swing=request(0);swing.sweepOnly=true;
  for(bool changedDimension:{false,true}){
   assert(bound.begin(swing));
   auto paired=request();
   if(changedDimension)paired.attacker={attacker.actor,1};
   else paired.weapon="minecraft:diamond_sword";
   assert(!bound.begin(paired));
   assert(!bound.tracking()&&!bound.startingTicket());
   assert(!bound.tick(paired.attacker,paired.weapon,at));
   // A subsequent independent input can start normally.
   assert(bound.begin(paired)&&bound.startingTicket());
   bound.clear();
  }
 }
 // An independent input can arrive after an exact offhand swap but before
 // HostPlayerTick observes it. Do not inherit the old combo's next clip.
 {
  targetedsword::State swapped;
  auto first=request();
  first.kit.off=weapons::Family::SWORD;
  first.offhand="minecraft:iron_sword";
  assert(swapped.begin(first));
  auto opener=swapped.startingClip();
  assert(opener);
  for(unsigned t=0;t<60&&swapped.basicLocked(attacker,first.weapon);++t)
   swapped.tick(attacker,first.weapon,at);
  assert(!swapped.basicLocked(attacker,first.weapon)&&swapped.tracking());
  // Establish that the unchanged equipment really would chain.
  assert(swapped.begin(first)&&swapped.startingClip()!=opener);
  for(unsigned t=0;t<60&&swapped.basicLocked(attacker,first.weapon);++t)
   swapped.tick(attacker,first.weapon,at);
  assert(!swapped.basicLocked(attacker,first.weapon)&&swapped.tracking());
  auto changed=first;changed.offhand="minecraft:diamond_sword";
  assert(swapped.begin(changed)&&swapped.startingClip()==opener);
  assert(!swapped.cancelIfOffhandChanged(*changed.offhand));
 }
 // Input gates run before begin(), and must not retain an aged recovery
 // lock after an equipment change. Tick-zero pairing remains unchanged.
 {
  targetedsword::State gate;
  auto first=request();first.kit.off=weapons::Family::SWORD;
  first.offhand="minecraft:iron_sword";
  auto changed=first;changed.offhand="minecraft:diamond_sword";
  assert(gate.begin(first));auto opener=gate.startingClip();
  assert(gate.basicLockedForEquipment(attacker,first.weapon,*changed.offhand));
  gate.tick(attacker,first.weapon,at);
  assert(gate.basicLockedForEquipment(attacker,first.weapon,*first.offhand));
  assert(!gate.basicLockedForEquipment(attacker,first.weapon,*changed.offhand));
  assert(gate.begin(changed)&&gate.startingClip()==opener);
  assert(gate.basicLockedForEquipment(attacker,changed.weapon,*changed.offhand));
 }
 // Recall consumes an input on the eligibility tick. A stale offhand
 // must be retired before the innate gate, not afterward.
 {
  targetedsword::State gate;
  auto first=request();
  first.offhand="minecraft:shield";
  first.kit.off=weapons::Family::SHIELD;
  assert(gate.begin(first));
  assert(gate.innateLocked(attacker,first.weapon));
  assert(!gate.cancelIfOffhandChanged(*first.offhand));
  assert(gate.innateLocked(attacker,first.weapon));
  assert(gate.cancelIfOffhandChanged("minecraft:air"));
  assert(!gate.innateLocked(attacker,first.weapon));
  assert(!gate.tracking()&&!gate.startingTicket());
 }
 // The accepted exact offhand, not just its weapon family, owns the action.
 {
  targetedsword::State bound;
  auto swing=request(0);swing.sweepOnly=true;
  swing.kit.off=weapons::Family::SWORD;swing.offhand="minecraft:iron_sword";
  assert(bound.begin(swing));
  auto paired=swing;paired.target=1;paired.sweepOnly=false;
  assert(bound.begin(paired)&&!bound.cancelIfOffhandChanged("minecraft:iron_sword"));
  assert(bound.cancelIfOffhandChanged("minecraft:diamond_sword"));
  assert(!bound.tracking()&&!bound.tick(attacker,swing.weapon,at));
  assert(bound.begin(swing));
  paired.offhand="minecraft:diamond_sword";
  assert(!bound.begin(paired)&&!bound.tracking());
  assert(bound.begin(swing));
  std::optional<targetedsword::Contact> issued;
  for(unsigned tick=0;tick<30&&!issued;++tick)issued=bound.tick(attacker,swing.weapon,at);
  assert(issued&&bound.cancelIfOffhandChanged("minecraft:air"));
  targetedsword::ThrustHit previous;
  assert(!bound.claim(*issued,1,previous));
 }

 {
  using targetedsword::skillWindowLocked;
  for(unsigned i=0;i<arsenal::phases.size();++i){
   auto name=arsenal::phases[i].clip;
   if(name=="biped/combat/greatsword_auto1"||name=="biped/combat/greatsword_auto2"){
    assert(skillWindowLocked(i,.499)&&!skillWindowLocked(i,.5));
   }
   if(name=="biped/combat/spear_twohand_auto1")
    assert(skillWindowLocked(i,.549)&&!skillWindowLocked(i,.55));
  }
  assert(skillWindowLocked(arsenal::heart,.33)&&!skillWindowLocked(arsenal::heart,.36));
  assert(skillWindowLocked(arsenal::heart,.5)&&!skillWindowLocked(arsenal::heart,.56));
  assert(skillWindowLocked(arsenal::spin,2.54)&&!skillWindowLocked(arsenal::spin,2.55));
  targetedsword::State cancel;
  auto sword=request();
  assert(cancel.begin(sword));
  for(unsigned t=0;t<4;++t){
   assert(cancel.skillLocked(attacker,sword.weapon)&&!cancel.sweepingEdge(sword));
   cancel.tick(attacker,sword.weapon,at);
  }
  assert(!cancel.skillLocked(attacker,sword.weapon)&&cancel.basicLocked(attacker,sword.weapon));
  assert(!cancel.begin(sword)&&cancel.sweepingEdge(sword));
  assert(cancel.startingClip()==arsenal::edge);
 }
 assert(state.begin(request()));assert(!state.begin(request(2)));
 auto contact1=state.tick(attacker,"minecraft:iron_sword",at);assert(contact1&&contact1->clip==0&&contact1->target==1);
 assert(targetedsword::touches(*contact1,r,clips[0],1,{{-.5,0,.35},{1,1,1}},scratchForTest,boxesForTest));
 assert(state.consume(*contact1));assert(!state.consume(*contact1));assert(!state.tick(attacker,"minecraft:iron_sword",at));
 for(int i=2;i<10;++i)assert(!state.tick(attacker,"minecraft:iron_sword",at));
 assert(state.begin(request(2)));assert(!state.tick(attacker,"minecraft:iron_sword",at));
 for(int i=1;i<3;++i)assert(!state.tick(attacker,"minecraft:iron_sword",at));
 auto contact2=state.tick(attacker,"minecraft:iron_sword",at);assert(contact2&&contact2->clip==1&&contact2->target==2);
 assert(!state.consume(*contact1));
 assert(!targetedsword::touches(*contact2,r,clips[1],1,{{100,0,100},{.1,.1,.1}},scratchForTest,boxesForTest));
 assert(!state.tick(attacker,"minecraft:diamond_sword",at));
 assert(!state.consume(*contact2));
 assert(!state.pending());assert(state.begin(request(2)));
 auto newContact=state.tick(attacker,"minecraft:iron_sword",at);assert(newContact&&newContact->clip==0);
 for(unsigned tick=1;tick<3;++tick)assert(state.tick(attacker,"minecraft:iron_sword",at));
 auto finalContact=state.tick(attacker,"minecraft:iron_sword",at);assert(finalContact&&!state.pending());
 assert(!state.consume(*newContact));assert(state.consume(*finalContact));assert(!state.consume(*finalContact));
 assert(!state.tick({99,1},"minecraft:iron_sword",at));
 assert(state.begin(request(3)));
 assert(!state.tick(attacker,"minecraft:iron_sword",{{100,0,0},0}));
 assert(!state.pending());
 // Action tickets must not be valid in another player's state or in a
 // replacement state for the same player, even with identical targets.
 {
  targetedsword::State a,b,c;
  preview::Identity other{123,0};
  assert(a.begin(request()));
  assert(b.begin({other,1,"minecraft:iron_sword",at}));
  assert(c.begin(request()));
  auto ac=a.tick(attacker,"minecraft:iron_sword",at);
  auto bc=b.tick(other,"minecraft:iron_sword",at);
  auto cc=c.tick(attacker,"minecraft:iron_sword",at);
  assert(ac&&bc&&cc);
  assert(ac->serial!=bc->serial&&ac->serial!=cc->serial);
  assert(!b.consume(*ac)&&!c.consume(*ac));
  assert(!a.consume(*bc)&&!a.consume(*cc));
  assert(a.consume(*ac)&&b.consume(*bc)&&c.consume(*cc));
  a.clear();b.clear();
  auto ar=request();ar.kit.off=weapons::Family::DAGGER;
  ar.weapon="epicfight:iron_dagger";
  auto br=ar;br.attacker=other;
  assert(a.begin(ar)&&b.begin(br));
  std::optional<targetedsword::Contact> ah,bh;
  for(unsigned i=0;i<20&&!ah;++i){
   ah=a.tick(attacker,ar.weapon,at);
   bh=b.tick(other,br.weapon,at);
  }
  assert(ah&&bh&&ah->limit>=2&&bh->limit>=2);
  targetedsword::ThrustHit prior;
  assert(!a.claim(*bh,1,prior)&&!b.claim(*ah,1,prior));
  assert(a.claim(*ah,1,prior)&&b.claim(*bh,1,prior));
  assert(a.ownsClaim(*ah,1)&&b.ownsClaim(*bh,1));
  assert(!a.ownsClaim(*ah,2)&&!a.ownsClaim(*bh,1)&&!b.ownsClaim(*ah,1));
  assert(!a.claim(*ah,1,prior)&&!b.claim(*bh,1,prior));
  // Reentry for another victim cannot steal the active reservation.
  assert(!a.claim(*ah,2,prior));
  assert(a.resolve(*ah,1,false));
  assert(!a.ownsClaim(*ah,1));
  assert(a.claim(*ah,2,prior)&&a.ownsClaim(*ah,2)&&a.resolve(*ah,2,true));
  assert(!a.ownsClaim(*ah,2));
  // An interrupted native call has no trustworthy outcome. The next
  // interval invalidates its ticket and releases the combo for a new attack.
  assert(!b.tick(other,br.weapon,at));
  assert(!b.playing()&&!b.pending());
  assert(!b.ownsClaim(*bh,1)&&!b.resolve(*bh,1,true)&&!b.claim(*bh,2,prior));
  assert(b.begin(br)&&b.startingClip()&&!b.ownsClaim(*bh,1));
 }
 {
  for(auto weapon:{"minecraft:iron_axe","minecraft:iron_sword"}){
   targetedsword::State sweep;
   auto r=request();r.weapon=weapon;
   assert(sweep.begin(r));
   std::optional<targetedsword::Contact> c;
   for(int i=0;i<20&&!c;++i)c=sweep.tick(attacker,r.weapon,at);
   assert(c&&c->limit==(r.weapon.ends_with("_axe")?1u:2u));
   targetedsword::ThrustHit previous;
   assert(sweep.claim(*c,101,previous));
   assert(sweep.resolve(*c,101,false));
   assert(!sweep.claim(*c,101,previous));
   for(unsigned n=0;n<c->limit;++n){
    assert(sweep.claim(*c,111+n,previous));
    assert(sweep.resolve(*c,111+n,true));
    assert(!sweep.resolve(*c,111+n,false));
   }
   assert(!sweep.claim(*c,120,previous));
   auto next=sweep.tick(attacker,r.weapon,at);
   assert(!sweep.resolve(*c,111,false));
   if(next)assert(!sweep.claim(*next,101,previous)&&!sweep.claim(*next,120,previous));
  }
 }
 assert(!state.begin(request(0)));
 auto air=request(0);air.sweepOnly=true;
 assert(state.begin(air));assert(state.begin(request(3)));
 assert(state.startingClip()==0);
 assert(state.recovering(attacker,air.weapon));
 assert(!state.recovering({attacker.actor,1},air.weapon));
 assert(!state.recovering(attacker,"minecraft:diamond_sword"));
 auto paired=state.tick(attacker,air.weapon,at);
 assert(!state.startingClip());
 assert(paired&&paired->target==3&&paired->clip==0);
 assert(state.consume(*paired));assert(!state.consume(*paired));
 // The second event must preserve the accepted loadout.
 {
  targetedsword::State snapshot;
  auto dagger=air;dagger.weapon="epicfight:iron_dagger";
  assert(snapshot.begin(dagger));
  auto clip=snapshot.startingClip();auto rate=snapshot.rate();
  auto later=dagger;later.target=3;later.sweepOnly=false;
  later.kit.off=weapons::Family::DAGGER;
  later.kit.weight=100;
  assert(snapshot.begin(later));
  assert(snapshot.startingClip()==clip&&snapshot.rate()==rate);
  std::optional<targetedsword::Contact> hit;
  for(unsigned i=0;i<20&&!hit;++i)hit=snapshot.tick(attacker,dagger.weapon,at);
  assert(hit&&hit->clip==*clip&&hit->target==3&&hit->limit==1);
  assert(snapshot.consume(*hit));
 }
 // A zero-windup sword's first contact must start at the accepted pose.
 {
  targetedsword::State snapshot;
  assert(snapshot.begin(air));
  auto later=request(3);later.pose.feet.x=.25;
  assert(snapshot.begin(later));
  auto hit=snapshot.tick(attacker,air.weapon,later.pose);
  assert(hit&&std::abs(hit->before.feet.x)<1e-8);
 }
 state.clear();assert(state.begin(air));
 auto swing=state.tick(attacker,air.weapon,at);
 assert(swing&&!swing->target&&state.consume(*swing));
 // Paired events in the same tick do not queue a second attack.
 state.clear();assert(state.begin(air));
 assert(!state.reserve(attacker,air.weapon,7));
 state.tick(attacker,air.weapon,at);
 for(unsigned i=0;i<16;++i)assert(state.reserve(attacker,air.weapon,7));
 assert(state.reserve(attacker,air.weapon,8));
 assert(!state.resume(attacker,air.weapon,at));state.tick(attacker,air.weapon,at);
 assert(state.reserve(attacker,air.weapon,8));
 for(unsigned i=2;i<10;++i){
  assert(!state.resume(attacker,air.weapon,at));state.tick(attacker,air.weapon,at);
 }
 assert(state.resume(attacker,air.weapon,at));
 assert(!state.resume(attacker,air.weapon,at));
 assert(state.startingClip()==1);
 state.tick(attacker,air.weapon,at);
 for(int i=1;i<3;++i)assert(!state.tick(attacker,air.weapon,at));
 auto buffered=state.tick(attacker,air.weapon,at);assert(buffered&&buffered->target==8);
 for(unsigned i=4;i<10;++i)state.tick(attacker,air.weapon,at);
 assert(state.begin(air));assert(state.startingClip()==2);
 state.tick(attacker,air.weapon,at);assert(state.reserve(attacker,air.weapon,0));
 for(unsigned i=1;i<14;++i)state.tick(attacker,air.weapon,at);
 assert(!state.resume(attacker,air.weapon,at)); // expired during finisher
 state.clear();assert(state.begin(air));state.tick(attacker,air.weapon,at);
 assert(state.reserve(attacker,air.weapon,8));
 assert(!state.resume(attacker,"minecraft:stone_sword",at));
 for(unsigned i=1;i<8;++i)state.tick(attacker,air.weapon,at);
 assert(!state.resume(attacker,air.weapon,at));
 for(auto name:{"epicfight:wooden_greatsword","epicfight:diamond_greatsword","epicfight:netherite_greatsword","minecraft:iron_sword"}){
  for(bool sprint:{false,true}){
   state.clear();auto req=air;req.weapon=name;req.sprint=sprint;assert(state.begin(req));
   auto due=unsigned(std::ceil(12./state.rate()-1e-8));
   for(unsigned tick=1;tick<=50;++tick){
    state.tick(attacker,req.weapon,at);
    bool expected=sprint&&req.weapon.ends_with("_greatsword")&&tick==due;
    assert((state.groundEvent()==epic::targetedsword::State::Fracture::dash)==expected);
   }
  }
 }
 state.clear();auto dash=air;dash.sprint=true;assert(state.begin(dash));
 for(unsigned tick=1;tick<=15;++tick){
  assert(state.startsSwingSound()==(tick==6));
  auto hit=state.tick(attacker,dash.weapon,at);
  assert(bool(hit)==(tick==6||tick==7));
  if(hit)assert(hit->clip==reference::dash);
  assert(state.recovering(attacker,dash.weapon)==(tick<15));
 }
 assert(state.begin(air));assert(state.startingClip()==0);
 // Each accepted strike sounds once at its own attack window.
 for(unsigned clip=0;clip<3;++clip){
  if(clip)assert(state.begin(air));
  assert(state.startingClip()==clip);
  unsigned sounds=0;
  for(unsigned tick=0;tick<12;++tick){
   if(state.startsSwingSound()){
    ++sounds;
    assert(tick==(clip==0?0:3));
   }
   state.tick(attacker,air.weapon,at);
  }
  assert(sounds==1);
 }
 for(auto const& phase:arsenal::phases){
  if(arsenal::grapple(unsigned(&phase-arsenal::phases.data())))assert(phase.preDelay==phase.contact);
  else assert(phase.preDelay<phase.contact);
  assert(phase.contact<=phase.recovery);
 }
 assert(arsenal::armor("minecraft:netherite_chestplate")==25);
 assert(arsenal::modifiedSpeed(2.4,40)==2.4);
 assert(arsenal::modifiedSpeed(2.4,100,-1)==2.4);
 assert(std::abs(arsenal::modifiedSpeed(2.4,100,50)-2.2)<1e-5);
 assert(arsenal::modifiedSpeed(.6,100)==.6);
 assert(arsenal::modifiedSpeed(2.4,100,101)==arsenal::modifiedSpeed(2.4,100));
 assert(std::abs(arsenal::modifiedSpeed(2.4,100)-2.)<1e-5);
 // PlayerPatch.getModifiedAttackSpeed at 100 weight (full diamond).
 for(auto [item,expected]:std::initializer_list<std::pair<std::string_view,double>>{
     {"minecraft:diamond_sword",1.4},{"epicfight:bokken",1.4},{"epicfight:iron_dagger",2.0},
     {"epicfight:iron_tachi",1.1},{"epicfight:iron_spear",1.1},{"epicfight:iron_longsword",1.1},
     {"epicfight:uchigatana",1.7},{"epicfight:glove",3.2},{"minecraft:trident",1.025},
     {"epicfight:wooden_greatsword",1.0625},{"epicfight:stone_greatsword",1.025},
     {"epicfight:iron_greatsword",.9875},{"epicfight:diamond_greatsword",.95},
     {"epicfight:netherite_greatsword",.9125},{"minecraft:stone_axe",.8},
     {"minecraft:iron_pickaxe",1.1},{"minecraft:diamond_shovel",.95},{"minecraft:iron_hoe",2.45}}){
  assert(std::abs(arsenal::equippedSpeed(item,{.weight=100})-expected)<1e-5);
 }
 for(auto item:{"","minecraft:air","epicfight:glove"}){
  assert(arsenal::combatOnly(item)==(std::string_view(item)=="epicfight:glove"));
  auto dash=arsenal::select(item,{},0,true);
  assert(dash&&dash->speed==1.&&arsenal::phases[dash->clip].clip=="biped/combat/fist_dash");
  for(unsigned step=0;step<3;++step){
   auto move=arsenal::select(item,{},step,false);
   assert(move&&move->speed==1.25&&move->next==(step+1)%3);
  }
 }
 {
  auto near=[](double a,double b){return std::abs(a-b)<1.e-5;};
  constexpr auto id="minecraft:trident";
  using namespace epic::innate;
  static_assert(tridentSkill(1,1,1)==TridentSkill::tsunami);
  static_assert(tridentSkill(0,1,3)==TridentSkill::lightning);
  static_assert(tridentSkill(0,0,2)==TridentSkill::allegiance);
  static_assert(tridentSkill(0,0,0)==TridentSkill::spire);
  Recall flight;
  assert(!flight.start(0));
  flight.projectile=51;
  assert(flight.start(20)&&!flight.start(0));
  for(int i=0;i<10;++i)assert(flight.advance(30.)==0.);
  assert(flight.pitch==-100.f);
  assert(std::abs(flight.advance(30.)-.0505)<1.e-6);
  assert(flight.advance(.02)==.02);
  assert(Recall::speed(110)==10.&&Recall::speed(200)==10.);
  Allegiance loyalty;
  assert(!loyalty.ready(false)&&loyalty.ready(true));
  loyalty.credit(39.99);assert(!loyalty.ready(false));
  loyalty.credit(1);assert(loyalty.ready(false));
  ThunderTargets list;
  assert(ThunderTargets::inRange(0.)&&ThunderTargets::inRange(100.));
  assert(!ThunderTargets::inRange(100.1)&&!ThunderTargets::inRange(-1.));
  // A ranked target moved outside the original cast radius is no longer eligible.
  assert(ThunderTargets::inRange(81.)&&!ThunderTargets::inRange(121.));
  list.add(1,100.1,true,true,true);list.add(2,1,false,false,false);assert(!list.size);
  for(auto v:{3,4,5,6})list.add(v,100,false,false,true);
  list.add(4,10,false,false,true);list.add(7,16,false,true,true);list.add(8,81,true,false,false);
  assert(list.size==3&&list.entries[0].id==8&&list.entries[1].id==7&&list.entries[2].id==3);
  auto cast=air;cast.weapon=id;state.clear();
  assert(state.wrathfulLightning(cast)&&!state.wrathfulLightning(cast));
  unsigned hits=0,bolts=0;
  for(int i=1;i<=40;++i){
   auto c=state.tick(attacker,id,at);
   if(c&&state.consume(*c)){assert(c->limit==1);++hits;}
   if(state.summonsThunder()){assert(i==10);++bolts;}
  }
  assert(hits==1&&bolts==1);
  for(bool wet:{false,true}){
   state.clear();assert(wet?state.reinforced(cast):state.tsunami(cast));
   int intervals=0;
   for(int i=1;i<=40;++i)if(auto c=state.tick(attacker,id,at)){
    assert(c->limit==14&&i>=12&&i<=(wet?17:24));
    assert(epic::stun::strike(c->clip,1.f).kind==epic::stun::Kind::knockdown);
    epic::targetedsword::ThrustHit prior{};
    for(unsigned v=100;v<115;++v){
     bool accepted=state.claim(*c,v,prior);
     assert(accepted==(!intervals&&v<114));
     if(accepted)assert(state.resolve(*c,v,true));
    }
    ++intervals;
   }
   assert(intervals==(wet?6:13));
  }
  state.clear();assert(state.wrathfulLightning(cast));
  state.tick(attacker,"minecraft:iron_sword",at);assert(!state.summonsThunder());
  using F=weapons::Family;
  assert(arsenal::combatOnly(id)&&arsenal::targets(id,F::SHIELD,0)==4);
  assert(near(stun::impact(id,false),1.8f));
  for(unsigned i=0;i<3;++i){
   auto hit=arsenal::select(id,{F::SHIELD},i,false);
   assert(hit&&hit->next==(i+1)%3&&near(hit->speed,.991));
   assert(arsenal::phases[hit->clip].clip=="biped/combat/trident_auto"+std::to_string(i+1));
  }
  assert(arsenal::phases[arsenal::select(id,{},1,true)->clip].clip=="biped/combat/spear_dash");
  assert(arsenal::phases[arsenal::select(id,{.air=true},1,false)->clip].clip=="biped/combat/spear_onehand_airslash");
  assert(arsenal::phases[arsenal::select(id,{.mounted=true},1,false)->clip].clip=="biped/combat/spear_mount_attack");
  for(auto weapon:{"minecraft:diamond_sword","epicfight:iron_spear","minecraft:trident"}){
   auto base=arsenal::select(weapon,{.mounted=true},1,false);
   double expected=std::string_view(weapon)=="minecraft:diamond_sword"?.907:
                   std::string_view(weapon)=="minecraft:trident"?.917:1.;
   assert(base&&base->speed==expected);
   for(bool sprint:{false,true})for(bool air:{false,true}){
    auto riding=arsenal::select(weapon,{.air=air,.mounted=true},1,sprint);
    assert(riding&&riding->clip==base->clip&&riding->speed==base->speed&&riding->next==0);
   }
  }
 }
 for(auto name:{"","minecraft:air","minecraft:trident","epicfight:iron_dagger","epicfight:wooden_tachi","epicfight:iron_longsword",
                "epicfight:diamond_spear","epicfight:netherite_greatsword","epicfight:uchigatana",
                "epicfight:bokken","epicfight:glove","minecraft:iron_axe","minecraft:iron_hoe"}){
  for(int event=0;event<3;++event){
   state.clear();auto item=air;item.weapon=name;item.kit.air=event==1;item.sprint=event==2;item.kit.weight=100;
   assert(state.begin(item));assert(state.startingClip());
   unsigned sounds=0,hits=0;
   for(unsigned t=0;t<100;++t){
    sounds+=state.startsSwingSound();
    auto hit=state.tick(attacker,name,at);
    if(hit&&state.consume(*hit))++hits;
   }
   assert(sounds==1&&hits==1);
  }
 }
 // Reject every premature request. No additional press after the
 // recovery boundary means no new attack, sound or movement.
 for(auto [name,ticks]:{std::pair{"epicfight:iron_tachi",std::array{13,13,20}},
                         std::pair{"minecraft:iron_sword",std::array{10,10,14}}}){
  state.clear();auto request=air;request.weapon=name;
  for(int window:ticks){
   assert(state.begin(request));
   for(int tick=0;tick<window;++tick){
    assert(state.recovering(attacker,name));
    if(tick)for(int i=0;i<8;++i)assert(!state.begin(request));
    state.tick(attacker,name,at);
   }
   assert(!state.recovering(attacker,name)&&!state.hasReservation());
  }
 }
 for(unsigned spacing:{20u,29u,30u}){
  state.clear();auto request=air;request.weapon="epicfight:iron_tachi";
  assert(state.begin(request));
  for(unsigned n=0;n<spacing;++n)state.tick(attacker,request.weapon,at);
  assert(state.begin(request));
  auto clip=state.startingClip();assert(clip);
  assert(arsenal::phases[*clip].clip==(spacing<=29?"biped/combat/tachi_auto2":"biped/combat/tachi_auto1"));
 }
 state.clear();
 {
  auto dagger=air;dagger.weapon="epicfight:iron_dagger";
  state.clear();
  assert(state.begin(dagger));
  for(int tick=1;tick<=15;++tick){
   state.tick(attacker,dagger.weapon,at);
   assert(state.recovering(attacker,dagger.weapon)==(tick<6));
   assert(state.showFollowThrough(false,false)==(tick<=14));
   assert(!state.showFollowThrough(true,false));
   assert(!state.showFollowThrough(false,true));
   auto switched=dagger;
   switched.kit.off=weapons::Family::DAGGER;
   if(tick<6)assert(!state.begin(switched));
   if(tick==6){
    auto chained=state;
    assert(chained.begin(dagger));
    assert(arsenal::phases[*chained.startingClip()].clip=="biped/combat/dagger_auto2");
   }
  }
 }
 {
  using F=weapons::Family;
  assert(arsenal::targets("epicfight:iron_spear",F::SHIELD,0)==2);
  assert(arsenal::targets("epicfight:iron_spear",F::unknown,0)==4);
  assert(arsenal::targets("epicfight:iron_dagger",F::DAGGER,0)==2);
  assert(arsenal::targets("epicfight:iron_tachi",F::unknown,0)==3);
  {
   static_assert(weapons::style(F::LONGSWORD,F::SHIELD,{.ochs=true})==weapons::Style::ONE_HAND);
   innate::BladeRush blade;
   assert(blade.ready(true)&&!blade.ready(false));
   for(int i=0;i<5;++i)blade.credit(25.);
   assert(blade.stacks==4&&!blade.next);
   auto pair=air;pair.weapon="epicfight:iron_dagger";pair.kit.off=F::DAGGER;
   auto target=pair.pose.feet+collision::Vec{0,0,5};
   state.clear();
   assert(!state.bladeRush(pair,0,target));
   pair.target=100;pair.sweepOnly=false;
   assert(!state.bladeRush(pair,0,pair.pose.feet+collision::Vec{0,0,10}));
   assert(!state.bladeRush(pair,3,target));
   for(unsigned i=0;i<3;++i){
    assert(blade.next==i&&state.bladeRush(pair,i,target));
    blade.advance(false);
    assert(state.rate()==1.&&state.startingClip()==arsenal::blade+i);
    unsigned hits=0;
    for(unsigned tick=1;tick<=(i==2?14u:15u);++tick){
     assert(!state.bladeRush(pair,i,target));
     if(auto c=state.tick(attacker,pair.weapon,at)){
      ++hits;
      assert(c->interval==(i==2?7:6)&&c->limit==1&&c->target==100);
      assert(state.consume(*c)&&!state.consume(*c));
     }
    }
    assert(hits==1&&state.recovering(attacker,pair.weapon)&&state.bladeReady(attacker,pair.weapon));
   }
   assert(!blade.next&&blade.stacks==1);
   rush::Instability marks;
   assert(!marks.hit(100,"cow"));
   assert(marks.hit(100,"minecraft:husk")==1&&marks.hit(100,"husk")==2);
   for(unsigned i=0;i<99;++i)marks.advance();
   assert(!marks.ready(100)&&marks.hit(100,"husk")==3&&marks.ready(100)&&!marks.ready(101));
   for(unsigned i=0;i<100;++i)marks.advance();
   assert(!marks.ready(100));
   for(bool grab:{true,false}){
    assert(state.bladeRush(pair,0,target,true));
    assert(state.startingClip()==arsenal::grab);
    for(int i=0;i<10;i++)assert(!state.tick(attacker,pair.weapon,at));
    auto c=state.tick(attacker,pair.weapon,at);
    assert(c&&c->target==100&&c->clip==arsenal::grab&&c->interval==11);
    assert(std::abs(c->from-.35)<1e-6&&c->to==.36&&state.resolveGrab(*c,grab));
    assert(!state.resolveGrab(*c,grab));
    assert(state.startingClip()==(grab?arsenal::execute:arsenal::miss));
    int sound=0,hits=0;
    for(unsigned i=1;i<=32;++i){
     assert(!state.startsSwingSound());
     if(state.bladeSound())++sound;
     if(auto hit=state.tick(attacker,pair.weapon,at)){
      assert(i==10&&grab&&hit->target==100&&state.consume(*hit)&&!state.consume(*hit));++hits;
     }
    }
    assert(sound==(grab?2:0)&&hits==(grab?1:0));
   }
   state.clear();
   innate::RushingTempo tempo;
   assert(!tempo.ready(false)&&tempo.ready(true));
   tempo.credit(24.);tempo.credit(10.);assert(tempo.stacks==1&&tempo.charge==0.);
   tempo.credit(80.);assert(tempo.stacks==2);
   tempo.credit(25.);tempo.credit(25.);assert(tempo.stacks==3);
   tempo.spend(true);assert(tempo.stacks==3);
   auto tachi=air;state.clear();
   tachi.weapon="epicfight:iron_tachi";
   assert(!state.rushingTempo(tachi));
   for(unsigned i=0;i<3;++i){
    assert(state.begin(tachi));
    assert(arsenal::followUp(arsenal::phases[*state.startingClip()].clip)==arsenal::tempo+i);
    for(unsigned tick=0;tick<(i?9u:10u);++tick){
     assert(!state.rushingTempo(tachi));
     state.tick(attacker,tachi.weapon,at);
    }
    assert(state.rushingTempo(tachi));
    assert(state.startingClip()==arsenal::tempo+i&&state.sharpSound()&&state.rate()==.75);
    tempo.spend(false);
    unsigned touched=0,sounds=0;
    for(unsigned tick=1;tick<=8;++tick){
     assert(!state.begin(tachi)&&!state.rushingTempo(tachi));
     sounds+=state.startsSwingSound();
     auto advance=at;advance.feet.z=tick*.125;
     auto c=state.tick(attacker,tachi.weapon,advance);
     assert(bool(c)==(tick>=(i==2?7:6)));
     if(c){
      // First and last contact frames can be shorter than the actor tick.
      assert(c->before.feet.z==(tick-1)*.125&&c->after.feet.z==tick*.125);
      if(tick==(i==2?7:6))assert(c->to-c->from<.03749);
     }
     if(!c)continue;
     targetedsword::ThrustHit prior;
     assert(c->limit==5&&!state.consume(*c));
     for(unsigned j=1;j<=6;++j)if(state.claim(*c,j+120,prior)){
      assert(state.resolve(*c,j+120,true));++touched;
     }
    }
    assert(touched==5&&sounds==1);
    assert(state.recovering(attacker,tachi.weapon)&&!state.basicLocked(attacker,tachi.weapon));
   }
   assert(!tempo.ready(false));
   state.clear();assert(state.begin(tachi));
   for(int i=0;i<27;++i)state.tick(attacker,tachi.weapon,at);
   assert(!state.rushingTempo(tachi));
  }
  {
   for(bool glove:{true,false}){
    auto req=air;state.clear();req.weapon=glove?"epicfight:glove":"minecraft:iron_sword";
    assert(!state.dancingEdge(req));
    if(!glove)req.kit.off=F::SWORD;
    auto start=[&]{return glove?state.relentless(req):state.dancingEdge(req);};
    req.kit.air=true;assert(!start());req.kit.air=false;
    assert(start()&&state.rate()==1.&&state.startingClip()==(glove?arsenal::flurry:arsenal::dance));
    unsigned sounds=0,hits=0;
    for(unsigned tick=1;tick<=(glove?23u:25u);++tick){
     assert(!start());sounds+=state.startsSwingSound();
     auto c=state.tick(attacker,req.weapon,at);
     if(!c)continue;
     assert(!state.consume(*c)&&c->limit==(glove?1u:3u));
     for(unsigned id=100;id<104;++id){
      targetedsword::ThrustHit prior;
      if(!state.claim(*c,id,prior))continue;
      assert(id<100+c->limit&&prior.matches(id,99+c->phase,5)==bool(c->phase));
      assert(state.resolve(*c,id,true));state.record(*c,id,100+c->phase);++hits;
     }
    }
    assert(sounds==(glove?8u:3u)&&hits==(glove?8u:9u)&&!state.recovering(attacker,req.weapon));
   }
   innate::Battojutsu draw;
   for(int i=0;i<99;++i)assert(!draw.tick(false,false));
   assert(!draw.tick(false,true)&&!draw.sheathed());
   assert(draw.tick(false,false)&&draw.sheathed()&&draw.remaining==10);
   assert(!draw.tick(false,false)&&draw.sheathed());
   assert(!draw.tick(true,false)&&!draw.sheathed()&&!draw.remaining);
   auto katana=air;katana.weapon="epicfight:uchigatana";
   for(bool sprint:{false,true})for(bool ready:{false,true}){
    katana.kit.sheathed=ready;katana.sprint=sprint;
    katana.kit.weight=80;
    auto basic=arsenal::select(katana.weapon,katana.kit,0,sprint);
    assert(basic&&arsenal::phases[basic->clip].clip.starts_with("biped/combat/uchigatana_sheath_")==ready);
    assert(arsenal::targets(katana.weapon,F::unknown,basic->clip)==(ready?5u:2u));
    state.clear();assert(state.battojutsu(katana));
    assert(state.rate()==1.&&state.sharpSound()&&state.startingClip()==(sprint?arsenal::battoDash:arsenal::batto));
    unsigned contact=0,swing=0,sheath=0;
    auto here=at;
    for(int tick=1;tick<=32;++tick){
     swing+=state.startsSwingSound();sheath+=state.sheathSound();
     if(sprint&&tick==(ready?5:18)){
      auto yaw=here.yawDegrees*std::numbers::pi/180.;
      here.feet.z+=5.73*std::cos(yaw);here.feet.x-=5.73*std::sin(yaw);
     }
     auto c=state.tick(attacker,katana.weapon,here);
     assert(state.recovering(attacker,katana.weapon)==(tick<(sprint?31:27)-(ready?13:0)));
     if(!c)continue;
     if(!contact)assert(tick==(sprint?18:19)-(ready?13:0));
     ++contact;assert(c->limit==8&&!state.consume(*c));
     for(unsigned i=0;i<9;++i){
      targetedsword::ThrustHit old;
      bool accepted=state.claim(*c,120+i,old);
      assert(accepted==(contact==1&&i<8));
      if(accepted)assert(state.resolve(*c,120+i,true));
     }
    }
    assert(contact==(sprint?2u:1u)&&swing==1&&sheath==unsigned(!ready));
   }
   for(auto off:{F::unknown,F::SHIELD}){
    auto fork=air;fork.weapon="minecraft:trident";fork.kit.off=off;
    state.clear();assert(state.graspingSpire(fork));
    bool struck=false,pulled=false,finished=false;
    for(unsigned tick=0;tick<50;++tick){
     auto pull=state.continueSpire(attacker,fork.weapon,off);
     if(pull.count){
      assert(struck&&!pulled&&pull.count==1&&pull.victims[0]==123);
      pulled=true;
     }
     auto c=state.tick(attacker,fork.weapon,at);
     if(!c)continue;
     assert(c->family==F::TRIDENT);
     if(c->clip==arsenal::spire&&!struck){
      targetedsword::ThrustHit old;
      assert(state.claim(*c,123,old));assert(state.resolve(*c,123,true));state.record(*c,123,985);struck=true;
     }
     if(c->clip==arsenal::spireFinish)finished=true;
    }
    assert(struck&&pulled&&finished);
   }
   auto spear=air;state.clear();spear.weapon="epicfight:iron_spear";
   for(unsigned landed:{0u,1u,3u}){
    state.clear();assert(state.graspingSpire(spear));
    assert(state.startingClip()==arsenal::spire&&state.rate()==1.);
    for(unsigned tick=1;tick<=17;++tick){
     assert(!state.continueSpire(attacker,spear.weapon,F::unknown).count);
     auto c=state.tick(attacker,spear.weapon,at);
     if(!c)continue;
     assert(c->limit==3&&!state.consume(*c));
     for(unsigned i=0;i<4;++i){
      targetedsword::ThrustHit old;
      if(state.claim(*c,100+i,old)){
       assert(i<3);
       // Count blocked contacts but only record successful damage for the pull.
       assert(state.resolve(*c,100+i,true));
       if(i<landed)state.record(*c,100+i,985);
      }
     }
    }
    auto pull=state.continueSpire(attacker,spear.weapon,F::unknown);
    assert(pull.count==landed);
    if(!landed){assert(!state.startingClip());continue;}
    assert(state.startingClip()==arsenal::spireFinish);
    for(unsigned i=0;i<landed;++i)assert(pull.victims[i]==100+i);
    unsigned hits=0;
    for(unsigned tick=1;tick<=21;++tick){
     assert(!state.continueSpire(attacker,spear.weapon,F::unknown).count);
     auto c=state.tick(attacker,spear.weapon,at);
     if(!c)continue;
     assert(c->limit==8&&!state.consume(*c));
     for(unsigned i=0;i<9;++i){
      targetedsword::ThrustHit old;
      if(state.claim(*c,100+i,old)){assert(i<8);assert(state.resolve(*c,100+i,true));++hits;}
     }
    }
    assert(hits==8&&!state.recovering(attacker,spear.weapon));
   }
   state.clear();assert(state.graspingSpire(spear));
   assert(!state.continueSpire(attacker,spear.weapon,F::SHIELD).count&&!state.playing());
   state.clear();
   assert(!state.heartpiercer(spear));
   spear.kit.off=F::SHIELD;spear.kit.air=true;assert(!state.heartpiercer(spear));
   spear.kit.air=false;assert(state.heartpiercer(spear));
   assert(state.rate()==1.&&state.startingClip()==arsenal::heart);
   unsigned sounds=0,hits=0;
   for(unsigned tick=1;tick<=24;++tick){
    assert(!state.begin(spear)&&!state.heartpiercer(spear));
    sounds+=state.startsSwingSound();
    auto c=state.tick(attacker,spear.weapon,at);
    assert(state.recovering(attacker,spear.weapon)==(tick<24));
    assert(bool(c)==(tick==9||tick==10||tick==13||tick==14||tick==18||tick==19));
    if(!c)continue;
    assert(!state.consume(*c)&&c->limit==2&&c->phase==(tick<13?0u:tick<18?1u:2u));
    for(unsigned victim:{101,102,103}){
     targetedsword::ThrustHit prior;
     if(!state.claim(*c,victim,prior))continue;
     assert(victim!=103&&prior.matches(victim,99+c->phase,5)==bool(c->phase));
     assert(!prior.matches(victim,777,5));
     assert(state.resolve(*c,victim,true));state.record(*c,victim,100+c->phase);++hits;
    }
   }
   assert(sounds==3&&hits==6);
  }
  {
   innate::SharpStab charge;
   charge.credit(29.9);assert(charge.ready(true)&&!charge.ready(false));
   charge.credit(8);assert(charge.ready(false)&&charge.charge==30.);
   auto lunge=air;state.clear();
   lunge.weapon="epicfight:iron_longsword";
   assert(!state.sharpStab(lunge));
   lunge.kit.off=F::SHIELD;lunge.kit.air=true;assert(!state.sharpStab(lunge));
   lunge.kit.air=false;lunge.kit.mounted=true;assert(!state.sharpStab(lunge));
   lunge.kit.mounted=false;
   assert(state.sharpStab(lunge)&&state.rate()==1.44&&state.startingClip()==arsenal::sharp);
   unsigned hits=0,sounds=0;
   for(unsigned i=1;i<=12;++i){
    assert(!state.sharpStab(lunge)&&!state.begin(lunge));
    sounds+=state.startsSwingSound();
    auto c=state.tick(attacker,lunge.weapon,at);
    assert(bool(c)==(i==4||i==5));
    assert(state.recovering(attacker,lunge.weapon)==(i<12));
    if(!c)continue;
    assert(c->limit==3&&!state.consume(*c));
    targetedsword::ThrustHit prior;
    for(unsigned j=1;j<=4;++j)if(state.claim(*c,100+j,prior)){
     assert(state.resolve(*c,100+j,true));++hits;
    }
   }
   assert(sounds==1&&hits==3);
   lunge.kit.weight+=60;
   assert(state.sharpStab(lunge)&&state.rate()<1.44);
  }
  for(auto name:{"minecraft:wooden_axe","minecraft:iron_axe","minecraft:netherite_axe"}){
   auto axe=air;state.clear();
   assert(!state.guillotine(axe));
   axe.weapon=name;axe.kit.air=true;assert(!state.guillotine(axe));
   axe.kit.air=false;axe.kit.mounted=true;assert(!state.guillotine(axe));
   axe.kit.mounted=false;assert(state.guillotine(axe));
   assert(state.rate()==1.&&state.startingClip()==arsenal::guillotine);
   unsigned sounds=0;
   for(unsigned tick=1;tick<=25;++tick){
    assert(!state.guillotine(axe)&&!state.begin(axe));
    sounds+=state.startsSwingSound();
    auto c=state.tick(attacker,name,at);
    assert(bool(c)==(tick==18));
    if(c)assert(c->limit==1&&state.consume(*c)&&!state.consume(*c));
    assert(state.recovering(attacker,name)==(tick<25));
   }
   assert(sounds==1);
  }
  innate::SweepingEdge charge;
  assert(!charge.ready(false)&&charge.ready(true));
  charge.credit(23.9);assert(!charge.ready(false));
  charge.credit(4.);assert(charge.ready(false)&&charge.charge==24.);
  for(bool skill:{false,true}){
   state.clear();auto item=air;
   item.kit.off=F::SWORD;assert(!state.sweepingEdge(item));
   item.kit.off=F::unknown;item.kit.air=true;assert(!state.sweepingEdge(item));
   item.kit.air=false;
   assert(skill?state.sweepingEdge(item):state.begin(item));
   unsigned targets=skill?3:2;
   unsigned hits=0,sounds=0;
   for(unsigned i=1;i<=(skill?18:10);++i){
    if(skill||i<=4)assert(!state.sweepingEdge(item));
    else assert(!state.innateLocked(attacker,item.weapon)&&state.basicLocked(attacker,item.weapon));
    sounds+=state.startsSwingSound();
    auto c=state.tick(attacker,item.weapon,at);
    if(skill){
     assert(bool(c)==(i>=6&&i<=8));
     assert(state.winding(attacker,item.weapon)==(i<5));
     assert(!state.winding(attacker,"minecraft:air"));
    }
    if(!c)continue;
    assert(c->limit==targets);
    targetedsword::ThrustHit prior;
    for(unsigned j=1;j<=targets+1;++j){
     bool accepted=state.claim(*c,j,prior);
     if(accepted){assert(state.resolve(*c,j,true));++hits;}
     assert(!state.claim(*c,j,prior));
    }
   }
   assert(hits==targets&&sounds==1&&!state.recovering(attacker,item.weapon));
  }
 }
 {
  auto req=air;req.weapon="epicfight:iron_greatsword";
  state.clear();
  assert(!state.whirlwind(req,6)&&!state.whirlwind(req,31));
  auto invalid=req;invalid.kit.air=true;assert(!state.whirlwind(invalid,20));
  for(unsigned charge=7;charge<=30;++charge){
   for(unsigned mask=0;mask<8;++mask){
    state.clear();
    assert(state.whirlwind(req,charge)&&state.startingClip()==arsenal::spin);
    assert(!state.begin(req));
    unsigned seen=0,hit=0,audio=0;
    for(unsigned i=0;i<60;++i){
     if(state.startsSwingSound())++audio;
     auto c=state.tick(attacker,req.weapon,at);
     if(!c)continue;
     assert(c->phase<3&&c->clip==arsenal::spin);
     assert(c->from>=innate::Whirlwind::start[c->phase]&&c->to<=innate::Whirlwind::end[c->phase]);
     auto bit=1u<<c->phase;
     seen|=bit;
     targetedsword::ThrustHit previous;
     assert(!state.consume(*c));
     if((mask&bit)&&!(hit&bit)){
      for(unsigned j=100;j<105;++j){
       assert(state.claim(*c,j,previous));
       if(hit)assert(previous.victim==j&&previous.timestamp);
       assert(state.resolve(*c,j,true));state.record(*c,j,200+c->phase);
       assert(!state.claim(*c,j,previous));
      }
      assert(!state.claim(*c,105,previous));
      hit|=bit;
     }else if(hit&bit)assert(!state.claim(*c,100,previous));
    }
    assert(seen==7&&hit==mask&&audio==3);
    assert(!state.recovering(attacker,req.weapon)&&!state.pending());
   }
  }
 }
 {
  auto req=air;req.weapon="epicfight:iron_dagger";
  for(int test=0;test<4;++test){
   state.clear();
   assert(state.eviscerate(req)&&state.startingClip()==arsenal::stab);
   assert(!state.begin(req));
   for(int i=1;i<=11;++i){
    auto hit=state.tick(attacker,req.weapon,at);
    if(i==3&&test){
     assert(hit&&state.consume(*hit));
     if(test>=2)assert(state.stabHit(*hit,345));
    }
    if(i<11)assert(!state.followTarget());
   }
   assert(state.followTarget()==(test>=2?345:0));
   auto follow=req;follow.target=345;
   if(test==3)follow.weapon="epicfight:diamond_dagger";
   if(test!=2){assert(!state.eviscerate(follow,true));continue;}
   assert(state.eviscerate(follow,true)&&state.startingClip()==arsenal::cut);
   for(int i=0;i<3;++i)assert(!state.tick(attacker,req.weapon,at));
   auto cut=state.tick(attacker,req.weapon,at);
   assert(cut&&cut->target==345&&cut->interval==4);
   assert(state.consume(*cut)&&!state.consume(*cut));
   assert(!state.stabHit(*cut,345)&&!state.followTarget());
  }
  state.clear();req.kit.off=weapons::Family::DAGGER;
  assert(!state.eviscerate(req));
 }
 auto dual=air;dual.weapon="epicfight:iron_dagger";dual.kit.off=weapons::Family::DAGGER;
 for(unsigned attack=0;attack<4;++attack){
  assert(state.begin(dual));unsigned hits=0;
  if(!attack)assert(arsenal::phases[*state.startingClip()].clip=="biped/combat/dagger_dual_auto1");
  for(int tick=0;tick<14;++tick){
   if(auto contact=state.tick(attacker,dual.weapon,at)){
    assert(state.consume(*contact));assert(!state.consume(*contact));++hits;
   }
  }
  assert(hits==(attack==3?2u:1u));
 }
 // A connected idle player must not reserve a host slot indefinitely.
 // Preserve recovery/combos, action ticket isolation and Eviscerate state.
 {
  targetedsword::Slots<2> slots;
  auto now=std::chrono::steady_clock::time_point{};
  preview::Identity other{100,0},third{101,0};
  auto* first=slots.find(attacker,true,now);assert(first&&first->state.begin(request()));
  auto* second=slots.find(other,true,now);assert(second&&second!=first);
  assert(second->state.begin({other,1,"minecraft:iron_sword",at}));
  assert(!slots.find(third,true,now));
  auto old=first->state.tick(attacker,"minecraft:iron_sword",at);
  assert(old&&first->state.consume(*old)&&first->state.tracking());
  assert(!slots.find(third,true,now));
  first->thrust={17,42};
  for(unsigned tick=0;tick<100;++tick){
   first->state.tick(attacker,"minecraft:iron_sword",at);
   if(!first->state.tracking())break;
   assert(slots.find(attacker,false,now)==first);
  }
  assert(!first->state.tracking());
  assert(!slots.find(attacker,false,now));
  auto* reused=slots.find(third,true,now);assert(reused==first&&!reused->thrust.victim);
  assert(reused->state.begin({third,1,"minecraft:iron_sword",at}));
  auto current=reused->state.tick(third,"minecraft:iron_sword",at);assert(current);
  assert(!reused->state.consume(*old)&&reused->state.consume(*current));
  assert(!slots.find({100,1},false,now));
  assert(slots.find({100,1},true,now)==second&&!second->state.tracking());
  // Failed allocations/requests cannot occupy a slot for a whole session.
  assert(slots.find({102,0},true,now)==second);
  assert(!slots.find(third,false,now+std::chrono::seconds(6)));
 }
 // Death of a remote player must immediately release their host slot
 // and invalidate issued contacts without interrupting another player.
 {
  targetedsword::Slots<2> slots;
  auto now=std::chrono::steady_clock::time_point{};
  preview::Identity remote{100,1},joining{101,0};
  // An allocated but idle slot is reclaimable on the next lookup.
  auto* local=slots.find(attacker,true,now);
  assert(local&&local->state.begin(request()));
  auto* dead=slots.find(remote,true,now);
  assert(dead&&local!=dead);
  assert(dead->state.begin({remote,1,"minecraft:iron_sword",at}));
  auto contact=dead->state.tick(remote,"minecraft:iron_sword",at);
  assert(contact);
  targetedsword::ThrustHit prior;
  assert(dead->state.claim(*contact,1,prior));
  dead->thrust={1,42};
  auto localContact=local->state.tick(attacker,"minecraft:iron_sword",at);
  assert(localContact&&!slots.find(joining,true,now));
  slots.retireActor(0);
  assert(dead->state.ownsClaim(*contact,1));
  slots.retireActor(remote.actor);
  assert(!dead->state.ownsClaim(*contact,1)&&!dead->state.resolve(*contact,1,true));
  assert(!slots.find(remote,false,now));
  assert(slots.find(attacker,false,now)==local&&local->state.consume(*localContact));
  auto* reused=slots.find(joining,true,now);
  assert(reused==dead&&!reused->thrust.victim);
  assert(reused->state.begin({joining,1,"minecraft:iron_sword",at}));
  auto fresh=reused->state.tick(joining,"minecraft:iron_sword",at);
  assert(fresh&&!reused->state.consume(*contact)&&reused->state.consume(*fresh));
 }
 // Disconnect followed by a rapid reconnect with the same runtime identity
 // must not allow a deferred contact from the departed session to resolve.
 {
  targetedsword::Slots<1> slots;
  auto now=std::chrono::steady_clock::time_point{};
  auto* departing=slots.find(attacker,true,now);
  assert(departing&&departing->state.begin(request()));
  auto stale=departing->state.tick(attacker,"minecraft:iron_sword",at);
  assert(stale);
  targetedsword::ThrustHit prior;
  assert(departing->state.claim(*stale,stale->target,prior));
  slots.retireActor(attacker.actor);
  auto* returning=slots.find(attacker,true,now);
  assert(returning==departing&&returning->state.begin(request()));
  auto fresh=returning->state.tick(attacker,"minecraft:iron_sword",at);
  assert(fresh&&!returning->state.resolve(*stale,stale->target,true));
  assert(!returning->state.consume(*stale)&&returning->state.consume(*fresh));
 }
 struct Rider {
  Rider* ride{};int dimension{};bool alive{true},runtime{true},player{};
  Rider* getVehicle(){return ride;}
  bool isAlive()const{return alive;}
  bool hasRuntimeID()const{return runtime;}
  bool isPlayer()const{return player;}
  int getDimensionId()const{return dimension;}
 };
 Rider camel,first{&camel},second{&camel},nested{&first},other;
 assert(targetedsword::sameVehicle(&first,&camel));
 assert(targetedsword::sameVehicle(&first,&second));
 assert(targetedsword::sameVehicle(&nested,&second));
 assert(!targetedsword::sameVehicle(&first,&other));
 // A retained skill victim may disappear, change dimension, die or mount
 // the attacker's vehicle before the next animation is scheduled.
 assert(targetedsword::validVictim(&first,&other));
 assert(!targetedsword::validVictim<Rider>(&first,nullptr));
 assert(!targetedsword::validVictim(&first,&first));
 assert(!targetedsword::validVictim(&first,&second));
 other.dimension=1;assert(!targetedsword::validVictim(&first,&other));other.dimension=0;
 other.alive=false;assert(!targetedsword::validVictim(&first,&other));other.alive=true;
 other.runtime=false;assert(!targetedsword::validVictim(&first,&other));other.runtime=true;
 other.player=true;assert(!targetedsword::validVictim(&first,&other));other.player=false;
 other.ride=&camel;assert(!targetedsword::validVictim(&first,&other));other.ride=nullptr;
 assert(targetedsword::validVictim(&first,&other));
 targetedsword::Nearest byFeet;
 byFeet.consider(1,targetedsword::sweepOffset({{0,.25,2.1},{.3,.25,.3}},{}));
 byFeet.consider(2,targetedsword::sweepOffset({{0,1.5,2},{.3,1.5,.3}},{}));
 assert(byFeet.id==2);
 for(auto item:{"minecraft:wooden_hoe","minecraft:stone_hoe","minecraft:iron_hoe","minecraft:diamond_hoe","minecraft:netherite_hoe"}){
  for(bool sprint:{false,true}){
   state.clear();auto hoe=air;hoe.weapon=item;hoe.sprint=sprint;
   assert(state.begin(hoe));
   bool visited=false;
   for(unsigned tick=0;tick<36;++tick){
    auto c=state.tick(attacker,item,at);
    if(!c)continue;
    assert(c->limit==(sprint?2:1));
    if(sprint){
     targetedsword::ThrustHit previous;
     assert(state.claim(*c,101,previous)==!visited);
     if(!visited)assert(state.resolve(*c,101,true));
     assert(!state.claim(*c,101,previous));
     assert(state.claim(*c,102,previous)==!visited);
     if(!visited)assert(state.resolve(*c,102,true));
     assert(!state.claim(*c,103,previous));
    }
    visited=true;
   }
   assert(visited);
  }
 }
 targetedsword::Nearest selected;
 selected.consider(5,{2,0,0});selected.consider(3,{1,0,0});selected.consider(2,{1,0,0});
 selected.consider(1,{NAN,0,0});selected.consider(0,{0,0,0});
 assert(selected.id==2);
}
