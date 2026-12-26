#include "undead.hpp"
#include "stun.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
using namespace epic;
using namespace epic::undead;
// Sweep each authored strike when rigs and clips are supplied. The branch
// and equipment rules need no game assets, so CI always runs those.
static void sweepClips(char const* rigs,char const* library){
 auto models=rig::load(rigs);
 auto clips=cache::load(library);
 for(std::string_view name:{"vindicator","enderman","spider","cave_spider","ravager","vex","iron_golem","hoglin","zoglin"}){
  auto style=select("minecraft:"+std::string(name),"minecraft:iron_axe");
  auto model="entity/"+std::string(name=="vindicator"?"biped":name=="cave_spider"?"spider":name=="zoglin"?"hoglin":name);
  auto r=std::find_if(models.begin(),models.end(),[&](auto& m){return m.name==model;});
  assert(r!=models.end()&&!style.phases().empty());
  for(unsigned i=0;i<style.phases().size();++i){
   auto phase=style.phases()[i];
   auto c=std::find_if(clips.clips.begin(),clips.clips.end(),[&](auto& v){return v.name==phase.clip;});
   assert(c!=clips.clips.end());
   auto bound=rig::bind(*r,*c);assert(bound);
   auto distance=rig::attackTravel(*r,*bound,float(phase.recovery));assert(distance);
   Series series;series.equip(style);series.next=i;series.begin({{},0},1.);
   rig::Sample scratch;sweep::Samples boxes;
   if(phase.clip=="spider/jump_attack"){
    assert(bound->spiderJump);
    auto lift=rig::airDelta(*r,*bound,.05f,.0875f);
    assert(lift&&*lift>.2f);
    assert(rig::evaluate(*r,*bound,.25f,scratch));
    assert(std::abs(scratch.model.front().m[7]-r->joints.front().bind.m[7])<1e-6);
   }
   unsigned hits=0;double far=-100;
   while(series.attacking()){
    hits+=series.sample(*r,*bound,sweep::toolIndex(*r).value_or(0),{{},0},{{0,1,1},{10,10,10}},scratch,boxes);
    for(auto& box:boxes.view())far=std::max(far,box.center.z);
   }
   std::cout<<phase.clip<<" hits="<<hits<<" root="<<*distance<<" z="<<far<<std::endl;
   assert(hits==(phase.clip=="enderman/kick_twice"?2:1));
  }
 }
}
int main(int argc,char** argv){
 {
  for(auto id:{"zombie","husk","drowned","zombie_villager_v2","zombie_villager","zombie_pigman","zombified_piglin"}){
   auto name="minecraft:"+std::string(id);
   assert(approachWidth(name,true,.49)==.3);
   assert(approachWidth(name,false,.6)==.6);
  }
  assert(approachWidth("minecraft:zoglin",true,.75)==.75);
  Series s;s.equip(select("minecraft:zombie","minecraft:iron_sword"));
  auto stop=s.clearance(.15+.3);
  assert(std::abs(stop-.83)<1.e-6);
  for(auto phase:oneHand){
   auto push=defenderMotion(phase.clip,Family::SWORD,true,stun::impulse(.44f,40,0));
   assert(std::abs(push-.22f)<1.e-6);
   assert(defenderMotion(phase.clip,Family::AXE,true,.44f)==.44f);
   assert(defenderMotion(phase.clip,Family::SWORD,false,.44f)==.44f);
  }
  assert(defenderMotion(skeleton[0].clip,Family::SWORD,true,.44f)==.44f);
 }
 {
  // CommonEntityPatchProvider's ordinary mob registrations. Bosses and
  // projectiles have separate patches. Include both Bedrock alias sets.
  for(auto id:{"zombie","creeper","enderman","skeleton","wither_skeleton","stray","zombified_piglin",
               "zombie_villager","husk","spider","cave_spider","iron_golem","vindicator","evoker","witch",
               "drowned","pillager","ravager","vex","piglin","piglin_brute","hoglin","zoglin",
               "zombie_pigman","zombie_villager_v2","evocation_illager"})
   assert(known("minecraft:"+std::string(id)));
  assert(!known("minecraft:bogged")&&!known("minecraft:cow"));
  for(auto id:{"zombie","husk","drowned","piglin","zombie_pigman","zombie_villager_v2","hoglin","zoglin"}){
   auto name="minecraft:"+std::string(id);
   auto style=select(name,"");
   assert(style.modelScale()==1.);
   Series s;s.equip(style);s.begin({{},0},1.);
   style.baby=true;s.equip(style);
   assert(!s.active&&s.style.modelScale()==.5);
   auto walk=living(style,Motion::walk,body(name),false,false);
   assert((walk.clip=="undead/baby_run")==(name=="minecraft:piglin"));
  }
 }
 {
  auto horse="minecraft:skeleton_horse";
  auto sword="minecraft:iron_sword";
  Series s;
  s.equip(rider("minecraft:skeleton",sword,"",horse));
  assert(s.style.pattern==Pattern::mounted&&s.style.range()==1.8);
  auto can=[&](double r,bool level){return s.think(r,level,s.busy(),[]{return 0.f;});};
  assert(!can(1.8,true)&&!can(1.,false)&&can(1.79,true));
  s.begin({{},0},0.);
  assert(!can(1.,true)&&s.phase().clip=="biped/combat/sword_mount_attack");
  s.equip(rider("minecraft:skeleton",sword,"",""));
  assert(!s.active&&s.style.pattern==Pattern::bones);
  assert(rider("minecraft:husk",sword,"","minecraft:boat").pattern==Pattern::tool);
  assert(rider("minecraft:vindicator",sword,"","minecraft:ravager").phases().empty());
  assert(rider("minecraft:skeleton","minecraft:bow","",horse).phases().empty());
  assert(rider("minecraft:zombie","epicfight:uchigatana","",horse).phases().empty());
  assert(rider("minecraft:drowned","minecraft:trident","",horse).pattern==Pattern::mounted);
 }
 {
  using namespace epic::rangedmob;
  static_assert(tridentSpread(1)==10&&tridentSpread(2)==6&&tridentSpread(3)==2);
  Series drowned;
  drowned.equip(select("minecraft:drowned","minecraft:trident"));
  assert(drowned.style.phases().front().clip=="biped/combat/mob_spear_onehand");
  assert(gait(drowned.style,Motion::idle,true).clip=="undead/idle");
  assert(gait(drowned.style,Motion::chase,true).clip=="undead/walk");
  auto thrust=[&](double range){return drowned.think(range,true,false,[]{return 0.f;});};
  assert(thrust(1.79)&&!thrust(1.8)&&!thrust(2.8));
  assert(!inRange(5,5,10)&&inRange(5.01,5,10)&&!inRange(10,5,10));
  assert(drowned.throwing.ready(true,true,60));
  for(int i=1;i<=23;++i)assert(drowned.throwing.step()==(i==12));
  for(int i=1;i<60;++i)assert(!drowned.throwing.ready(true,true,60));
  assert(drowned.throwing.ready(true,true,60));
  drowned.equip(select("minecraft:drowned","minecraft:air"));
  assert(!drowned.throwing.active&&!drowned.throwing.cooldown);
  Spells spells;
  assert(spells.choose(0,9.,0,1)==Spell::summon);
  assert(spells.choose(0,9.,8,8)==Spell::line);
  assert(spells.choose(0,8.99,4,4)==Spell::rings);
  spells.start(Spell::summon,0);
  assert(spells.choose(100,9.,0,8)==Spell::line);
  spells.start(Spell::line,100);
  assert(spells.choose(199,9.,0,8)==Spell::none);
  assert(spells.choose(200,4.,0,8)==Spell::rings);
  spells.start(Spell::rings,300);
  assert(spells.choose(339,9.,0,8)==Spell::none);
  assert(spells.choose(340,9.,7,8)==Spell::summon);
  Throw shot;
  assert(shot.ready(true,true,50));
  for(int t=1;t<=23;++t)assert(shot.step()==(t==12));
  for(int i=1;i<50;++i)assert(!shot.ready(true,true,50));
  assert(shot.ready(true,true,50));
  static_assert(choose({8,8,false,false,false,false},0)==Potion::slow);
  static_assert(choose({8,8,false,true,false,false},0)==Potion::poison);
  static_assert(choose({3,7,false,false,false,false},.24f)==Potion::weak);
  static_assert(choose({3,7,false,false,false,false},.25f)==Potion::harm);
  static_assert(choose({8,4,true,false,false,false},0)==Potion::heal);
  static_assert(choose({8,5,true,false,false,false},0)==Potion::regen);
 }
 {
  assert(protectedAlly("minecraft:husk","minecraft:skeleton",false));
  assert(!protectedAlly("minecraft:husk","minecraft:skeleton",true));
  assert(!protectedAlly("minecraft:husk","minecraft:wither_skeleton",false));
  assert(protectedAlly("minecraft:ravager","minecraft:vindicator",false));
  assert(!protectedAlly("minecraft:ravager","minecraft:villager_v2",false));
  for(auto bystander:{"minecraft:witch","minecraft:creeper","minecraft:spider","minecraft:cave_spider",
                      "minecraft:wither","minecraft:ender_dragon"}){
   assert(protectedAlly("minecraft:hoglin",bystander,false));
   assert(!protectedAlly("minecraft:hoglin",bystander,true));
  }
  assert(!protectedAlly("minecraft:hoglin","minecraft:player",false));
  assert(!protectedAlly("minecraft:hoglin","minecraft:cow",false));
  assert(!protectedAlly("minecraft:hoglin","minecraft:zoglin",false));
  assert(protectedAlly("minecraft:zoglin","minecraft:zombie_pigman",false));
  assert(strikeLimit("minecraft:ravager","","")==8);
  assert(strikeLimit("minecraft:husk","minecraft:iron_sword","")==2);
  assert(strikeLimit("minecraft:husk","","")==1);
  SightMemory sight;
  assert(sightBudget("minecraft:vindicator","minecraft:player",false)==60);
  assert(sightBudget("minecraft:evocation_illager","minecraft:player",false)==300);
  assert(sightBudget("minecraft:husk","minecraft:villager_v2",false)==0);
  assert(sightBudget("minecraft:ravager","minecraft:villager_v2",false)==60);
  assert(sightBudget("minecraft:piglin_brute","minecraft:player",false)==0);
  assert(sight.keep(7,60,true));
  for(int i=0;i<30;++i)assert(sight.keep(7,60,false));
  assert(!sight.keep(7,60,false));
  assert(sight.keep(7,60,true)&&sight.unseen==0);
  assert(sight.keep(7,300,false));
  for(int i=1;i<150;++i)assert(sight.keep(7,60,false));
  assert(!sight.keep(7,60,false));
  assert(sight.keep(8,60,false)&&sight.unseen==2&&sight.limit==60);
  assert(sight.keep(0,0,false)&&sight.target==0);
 }
 static_assert(stun::baseArmor("minecraft:enderman")==8);
 static_assert(stun::baseArmor("minecraft:piglin_brute")==8);
 static_assert(stun::baseArmor("minecraft:wither_skeleton")==6);
 static_assert(stun::baseArmor("minecraft:creeper")==1);
 static_assert(stun::resistanceFloor("minecraft:iron_golem",0)==1.f);
 {
  auto golem=stun::heavyImpulse(true,.25f,1,0,0,0,0);
  assert(golem.x==0&&golem.z==0&&std::abs(golem.y-.3f)<1e-6f);
  auto blocked=stun::heavyImpulse(false,1,1,0,8,.5f,.8f);
  assert(!blocked.x&&!blocked.y&&!blocked.z);
  auto hoglin=stun::heavyImpulse(false,.5f,0,-2,0,.6f,.8f);
  assert(!hoglin.x&&std::abs(hoglin.y-.2f)<1e-6f&&std::abs(hoglin.z+.25f)<1e-6f);
 }
 static_assert(stun::resistanceFloor("minecraft:ravager",0)==.75f);
 static_assert(stun::resistanceFloor("minecraft:hoglin",0)==.6f);
 static_assert(stun::resistanceFloor("minecraft:zoglin",0)==.6f);
 static_assert(stun::resistanceFloor("minecraft:player",4)==.4f);
 assert(stun::impulse(.3f,40,0)==.3f);
 assert(std::abs(stun::impulse(.3f,102,.4f)-.07058824f)<1.e-6f);
 assert(stun::impulse(.3f,40,1)==0.f&&stun::impulse(.3f,0,0)==0.f);
 {
  using namespace stun;
  constexpr Strike sword{Kind::shortHit,1.4f};
  MobState brute;
  brute.observe(8,0,true);
  brute.advance();
  assert(std::abs(brute.reduction-.022f)<1e-6f);
  for(int i=0;i<39;++i)brute.advance();
  assert(brute.reduction==brute.baseline());
  assert(brute.receive("piglin_brute",sword).ticks==4);
  assert(brute.reduction==1.f);
  assert(!brute.receive("piglin_brute",sword).ticks&&brute.remaining==4);
  for(int i=0;i<100&&brute.falling;++i){
   float r=brute.reduction;
   brute.advance();
   assert(std::abs(brute.reduction-std::max(0.f,r-.1f*(1.1f-r*r)*(1.f-8.f/15.5f)))<1e-6f);
  }
  assert(!brute.falling&&brute.reduction==0.f);
  brute.advance();
  assert(std::abs(brute.reduction-.022f)<1e-6f);
  MobState ender;
  ender.observe(8,0,false);
  for(int i=0;i<40;++i)ender.advance();
  assert(ender.reduction==0.f&&ender.receive("enderman",sword).ticks==10);
  ender.advance();
  assert(ender.reduction>.77f&&ender.reduction<.78f);
  assert(!ender.endermanRage(false,5,12,40,false));
  assert(!ender.endermanRage(false,6,33,100,false));
  assert(ender.endermanRage(false,6,12,40,false)&&!ender.remaining&&ender.immunity==120000);
  ender.advance();
  assert(ender.endermanRage(true,7,12,40,false)&&ender.immunity==119999);
  for(auto kind:{Kind::shortHit,Kind::longHit,Kind::knockdown})
   assert(!ender.receive("enderman",{kind,4.f}).ticks);
  assert(ender.receive("enderman",{Kind::hold,1.f}).ticks);
  assert(ender.receive("enderman",{Kind::neutralize,1.f}).ticks==44);
  assert(!ender.endermanRage(true,8,14,40,false)&&!ender.immunity);
  assert(ender.receive("enderman",{Kind::longHit,1.f}).ticks);
  assert(ender.endermanRage(false,9,10,40,true)&&!ender.immunity);
  ender.immunity=1;
  ender.advance();
  assert(ender.endermanRage(true,120010,10,40,false)&&!ender.immunity);
  assert(MobState{}.receive("spider",sword).ticks==11);
  assert(MobState{}.receive("husk",sword).ticks==8);
  assert(MobState{}.receive("vex",sword).ticks==8);
  MobState ravager;
  ravager.remaining=37;
  assert(!ravager.receive("ravager",sword).ticks&&ravager.remaining==37);
  auto immune=State{}.apply({Kind::longHit,2.f},0,true);
  assert(immune.kind==Kind::none&&immune.push==.1f);
 }
 static_assert(stun::onBlock("minecraft:ravager",false).path.empty());
 static_assert(stun::onBlock("minecraft:vindicator",true).path.empty());
 constexpr auto groggy=stun::onBlock("minecraft:ravager",true);
 static_assert(groggy.path=="ravager/groggy"&&groggy.link==.16f&&groggy.ticks==60);
 constexpr auto stopped=stun::onBlock("minecraft:vex",false);
 static_assert(stopped.path=="vex/neutralized"&&stopped.link==.1f&&stopped.ticks==28);
 assert(argc==1||argc==3);
 {
  Series motion;
  auto idle=living(motion.style,Motion::idle,Body::standard,false,false);
  assert(motion.needsGait(idle)&&motion.gaitLink(idle)==0.f);
  motion.owned=true;motion.gaitClip=idle.clip;
  assert(!motion.needsGait(idle)&&motion.gaitLink(idle)==idle.blend);
  for(auto kind:{Motion::fall,Motion::mount}){
   auto next=living(motion.style,kind,Body::standard,false,false);
   assert(motion.needsGait(next));
   motion.gaitClip=next.clip;
   assert(!motion.needsGait(living(motion.style,kind,Body::standard,false,true)));
  }
  motion.cancel();
  assert(motion.needsGait(idle)&&motion.owned);
  motion.gaitClip=idle.clip;motion.owned=false;
  assert(motion.needsGait(idle)&&motion.gaitLink(idle)==0.f);
 }
 for(auto name:{"minecraft:piglin","minecraft:piglin_brute","minecraft:zombie_pigman","minecraft:pillager"}){
  assert(select(name,"minecraft:golden_sword").pattern==Pattern::tool);
 }
 assert(select("minecraft:piglin","minecraft:crossbow").pattern==Pattern::archer);
 assert(select("minecraft:pillager","minecraft:crossbow").pattern==Pattern::archer);
 assert(select("minecraft:evocation_illager","").pattern==Pattern::archer);
 assert(select("minecraft:witch","minecraft:potion").pattern==Pattern::archer);
 assert(select("minecraft:cave_spider","").pattern==Pattern::spider);
 assert(select("minecraft:cave_spider","").modelScale()==.7);
 assert(select("minecraft:spider","").modelScale()==1.);
 assert(select("minecraft:vindicator","minecraft:iron_axe").pattern==Pattern::axeChain);
 assert(select("minecraft:vindicator","minecraft:iron_sword").pattern==Pattern::axeChain);
 if(argc==3)sweepClips(argv[1],argv[2]);
 // Every table entry must name a clip of its own pattern.
 for(auto const& c:chains){
  assert(c.count&&c.first+c.count<=std::size(steps));
  auto all=Style{c.pattern}.phases();
  for(unsigned i=0;i<c.count;++i)
   assert(std::any_of(all.begin(),all.end(),[&](auto const& p){return p.clip==steps[c.first+i].clip;}));
 }
 auto roll=[](float v){return [v]{return v;};};
 auto clip=[](Series const& s){return s.style.phases()[s.next].clip;};
 Series s;
 // Looping chain: attacks follow each other from recovery, in order.
 s.equip(select("minecraft:zombie",""));
 for(std::string_view name:{"zombie/attack1","zombie/attack2","zombie/attack3","zombie/attack1"}){
  assert(s.think(1.,true,s.current>=0,roll(0))&&clip(s)==name);
 }
 // Out of reach: the chain is let go and a new one waits for the clip's end.
 // A looping chain resumes at its own step, also after a stun.
 assert(!s.think(1.8,true,true,roll(0))&&s.current==-1&&!s.think(1.,true,true,roll(0)));
 s.cancel();assert(s.think(1.,true,false,roll(0))&&clip(s)=="zombie/attack2");
 assert(!s.think(1.,false,true,roll(0)));
 // A finished chain gives no attack at recovery, then waits for the end.
 s.equip(select("minecraft:husk","epicfight:iron_dagger"));
 for(std::string_view name:{"biped/combat/mob_dagger_onehand1","biped/combat/mob_dagger_onehand2",
                            "biped/combat/mob_dagger_onehand3"})
  assert(s.think(1.,true,s.current>=0,roll(0))&&clip(s)==name);
 assert(!s.think(1.,true,true,roll(0))&&!s.think(1.,true,true,roll(0)));
 assert(s.think(1.,true,false,roll(0))&&clip(s)=="biped/combat/mob_dagger_onehand1");
 // Cooldowns only count while no action plays.
 s.equip(select("minecraft:husk","epicfight:iron_tachi"));
 assert(s.think(3.8,true,false,roll(0))&&clip(s)=="biped/combat/mob_tachi_special"&&s.current==-1);
 for(int i=0;i<500;++i)assert(!s.think(3.8,true,true,roll(0)));
 for(int i=0;i<99;++i)assert(!s.think(3.8,true,false,roll(0)));
 assert(s.think(3.8,true,false,roll(0)));
 // Weights 100 and 50, and the 30% finisher.
 auto great=select("minecraft:husk","epicfight:netherite_greatsword");
 s.restart();s.equip(great);assert(s.think(2.,true,false,roll(.66f))&&s.next==0);
 s.restart();s.equip(great);assert(s.think(2.,true,false,roll(.67f))&&s.next==2);
 s.restart();s.equip(great);assert(s.think(2.,true,false,roll(0))&&s.think(2.,true,true,roll(0))&&s.next==1);
 auto finisher=s;
 assert(finisher.think(2.,true,true,roll(.29f))&&finisher.next==2);
 assert(!s.think(2.,true,true,roll(.3f))&&s.current==-1&&!s.slots[0].step);
 s.equip(select("minecraft:zombie","epicfight:iron_dagger","epicfight:iron_dagger"));
 assert(!s.think(5.,true,false,roll(0))&&s.think(4.9,true,false,roll(0))&&s.next==1);
 s.equip({Pattern::spider});
 assert(!s.think(2.5,true,false,roll(0))&&s.think(2.1,true,false,roll(0))&&clip(s)=="spider/jump_attack");
 s.equip(select("minecraft:iron_golem",""));
 assert(!s.think(2.,true,false,roll(0)));
 assert(s.think(1.9,true,false,roll(0))&&clip(s)=="iron_golem/attack2");
 s.restart();
 assert(s.think(1.9,true,false,roll(.9f))&&clip(s)=="iron_golem/attack3");
 assert(s.think(3.1,true,true,roll(0))&&clip(s)=="iron_golem/attack4");
 assert(s.think(1.,true,true,roll(.29f))&&clip(s)=="iron_golem/attack1");
 for(auto name:{"minecraft:hoglin","minecraft:zoglin"}){
  s.restart();s.equip(select(name,""));
  assert(!s.think(2.,true,false,roll(0),0.));
  assert(!s.think(2.,true,false,roll(0),20.));
  assert(!s.think(4.,true,false,roll(0),15.));
  assert(s.think(3.99,true,false,roll(0),15.)&&clip(s)=="hoglin/attack");
 }
 s.equip({Pattern::ravager});
 assert(s.think(2.3,true,false,roll(.05f))&&clip(s)=="ravager/attack3");
 static_assert(!inRange(1.6,1.6,5.)&&inRange(1.61,1.6,5.)&&!inRange(5.,1.6,5.));
 assert(!teleportTarget({8,0,0},2.55)&&!teleportTarget({100,0,0},2.55));
 assert(teleportTarget({8.01,0,0},2.55)&&teleportTarget({0,0,99.99},2.55));
 assert(!teleportTarget({9,2.55,0},2.55)&&!teleportTarget({9,-3,0},2.55));
 s.equip({Pattern::ender});assert(s.think(4.5,true,false,roll(.15f))&&clip(s)=="enderman/rush_kick");
 assert(!s.think(4.5,true,false,roll(0)));
 s.restart();s.rage=true;
 assert(!s.think(2.,true,false,roll(0))&&s.think(1.9,true,false,roll(0))&&clip(s)=="enderman/grasp");
 // A vex rests for 20 goal runs, which is 40 ticks.
 s.equip({Pattern::vex});assert(!s.think(6.,true,false,roll(.1f))&&s.think(6.,true,false,roll(0)));
 for(int i=0;i<39;++i)s.tick();
 assert(!s.think(6.,true,false,roll(0)));s.tick();assert(s.think(6.,true,false,roll(0)));
 // Play speed is the clip length, so every ordinary swing lasts one second
 // after its blend. The greatsword combo has a basis speed of 1.
 for(auto style:{select("minecraft:husk",""),select("minecraft:skeleton","minecraft:iron_sword"),great,
                 select("minecraft:husk","epicfight:iron_dagger"),Style{Pattern::spider},Style{Pattern::axeChain}}){
  for(unsigned i=0;i<style.phases().size();++i){
   s.equip({});s.equip(style);s.next=i;s.begin({{},0},1.);
   auto phase=s.phase();
   double wanted=style.pattern==Pattern::great&&i<2?phase.duration+phase.blend:1+phase.blend/phase.duration;
   while(s.busy())++s.age;
   assert(s.age*.05>=wanted-.001&&s.age*.05<wanted+.0501);
  }
 }
}
