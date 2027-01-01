#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace epic::innate {
enum class Action {none,attack,skill};

// DeathHarvestOrb uses a normalized outward vector for ten ticks,
// then a squared attraction term and the owner's current mid-point.
struct HarvestOrb {
 struct Point {double x{},y{},z{};};
 Point position,direction;
 int value{};
 unsigned age{};
 static HarvestOrb launch(Point p,Point owner,Point random,int amount){
  Point d{random.x*(p.x>owner.x?1.:-1.),random.y*(p.y>owner.y?.75:-.75),random.z*(p.z>owner.z?1.:-1.)};
  double length=std::hypot(d.x,d.y,d.z);
  d=length<1.e-4?Point{}:Point{d.x/length,d.y/length,d.z/length};
  return {p,d,amount};
 }
 bool tick(Point dest){
  auto t=std::max(0.,(++age-10.)/10.);
  auto weight=t*t;
  auto advance=[&](double& current,double target,double out){
   current+=.23*((target-current)*weight+out*(1.-weight));
   return (target-current)*(target-current);
  };
  double delta=advance(position.x,dest.x,direction.x)+advance(position.y,dest.y,direction.y)+advance(position.z,dest.z,direction.z);
  return delta<.5625||age>40;
 }
};
// ControlEngine counts held updates from zero. A release is a basic
// attack only until the long press has already claimed the gesture.
struct Gesture {
 unsigned ticks{};
 bool pending{};
 Action update(bool press,bool held,unsigned threshold=2){
  if(press&&!pending){pending=true;ticks=0;}
  if(!pending)return Action::none;
  if(!held){pending=false;return Action::attack;}
  if(ticks++>threshold){pending=false;return Action::skill;}
  return Action::none;
 }
};

struct Whirlwind {
 static constexpr unsigned minimum=6,full=30,limit=60;
 static constexpr double capacity=60.;
 static constexpr std::array<double,3> start{0.,.45,1.};
 static constexpr std::array<double,3> end{.2,.65,1.2};
 double charge{};
 unsigned held{};
 bool holding{},released{};
 bool ready(bool creative)const{return creative||charge>=capacity;}
 void credit(double damage){
  if(damage>0.&&std::isfinite(damage))charge=std::min(capacity,charge+damage);
 }
 void cancel(){held=0;holding=released=false;}
 bool begin(bool creative){
  if(holding||!ready(creative))return false;
  cancel();holding=true;return true;
 }
 unsigned advance(bool down){
  if(!holding)return 0;
  if(!down)released=true;
  ++held;
  // ControlEngine defers early releases through the minimum tick.
  if(held<limit&&(!released||held<=minimum))return 0;
  unsigned ticks=std::min(held,full);
  cancel();return ticks;
 }
 double movement()const{return holding?1.-.8*std::min(held,full)/full:1.;}
 static double speed(unsigned ticks){return .6666+std::min(ticks,full)/20.;}
 static double travel(unsigned ticks,double base,double atSecondKey){
  return base+(.6666+std::min(ticks,full)/5.-1.)*std::min(base,atSecondKey);
 }
 // The Java speed modifier is evaluated at the start of each update.
 static double time(double initial,unsigned tick,double link=0.){
  auto fast=std::min(double(tick),std::ceil((1.05+link)*20./initial-1.e-8));
  return std::max(0.,(tick+fast*(initial-1.))/20.-link);
 }
};

// LinkAnimation.getStatesMap holds the opening pose until transitionTime.
// The fractional remainder on its last tick starts the real clip.
inline double attackTime(unsigned tick,double rate,double link,bool spin){
 return spin?Whirlwind::time(rate,tick,link):std::max(0.,tick*rate/20.-link);
}

template<int Cost> struct Charge {
 static constexpr double capacity=Cost;
 double charge{};
 void credit(double lost){
  if(lost>0.&&std::isfinite(lost))charge=std::min(capacity,charge+lost);
 }
 bool ready(bool creative)const{return creative||charge>=capacity;}
};
// Skill.setConsumption grants at most one stack on a damage event.
// Charge above the threshold is discarded, including when the stack fills.
template<unsigned Limit> struct StackedCharge {
 static constexpr double capacity=25;
 static constexpr unsigned maximum=Limit;
 double charge{};
 unsigned stacks{};
 void credit(double lost){
  if(stacks>=maximum||!std::isfinite(lost)||lost<=0.)return;
  charge+=lost;
  if(charge>=capacity){charge=0;++stacks;}
 }
 bool ready(bool creative)const{return creative||stacks;}
 void spend(bool creative){if(!creative&&stacks)--stacks;}
};
struct RushingTempo:StackedCharge<3> {static constexpr double damage=1.7;};
struct BladeRush:StackedCharge<4> {
 unsigned next{};
 void advance(bool creative){spend(creative);next=(next+1)%3;}
};
struct Relentless:Charge<20> {
 static constexpr double damage=.6;
 static constexpr std::array<double,8> start{.016,.133,.25,.366,.483,.6,.716,.833};
 static constexpr std::array<double,8> end{.066,.183,.3,.416,.533,.65,.766,.883};
};
struct DancingEdge:Charge<30> {
 static constexpr std::array<double,3> start{.25,.4,.6};
 static constexpr std::array<double,3> end{.4,.5,.7};
};
struct Battojutsu:Charge<30> {
 static constexpr double skip=.65;
 static constexpr unsigned delay=100,animation=10;
 unsigned idle{},remaining{};
 bool sheathed()const{return idle==delay;}
 void resetPassive(){idle=remaining=0;}
 bool tick(bool action,bool paused){
  if(action){resetPassive();return false;}
  if(remaining)--remaining;
  if(paused||sheathed()||++idle!=delay)return false;
  remaining=animation;
  return true;
 }
};
struct Spire:Charge<40> {
 static constexpr double follow=.75,damage=1.25;
};
struct Heartpiercer:Charge<40> {
 static constexpr std::array<double,3> start{.3,.5,.75};
 static constexpr std::array<double,3> end{.36,.56,.81};
};
struct SharpStab:Charge<30> {
 static constexpr double damage=.4;
};
using SweepingEdge=Charge<24>;
using Guillotine=Charge<24>;
using WrathfulLightning=Charge<50>;
using Tsunami=Charge<50>;
using Allegiance=Charge<40>;
// ThrownTridentPatch.tickEnd holds for ten ticks and then accelerates
// toward the owner's current eye point. The return never overshoots.
struct Recall {
 std::uint64_t projectile{};
 unsigned age{};
 bool returning{};
 float pitch{};
 static constexpr double speed(unsigned tick){
  double n=tick>10?tick-10:0;
  return std::min(10.,.0005*n*n+.05*n);
 }
 bool start(float angle){
  if(!projectile||returning||!std::isfinite(angle))return false;
  returning=true;pitch=angle;age=0;return true;
 }
 double advance(double distance){
  if(!returning||!std::isfinite(distance)||distance<0.)return 0.;
  pitch=std::remainder(pitch+60.f,360.f);
  return std::min(speed(++age),distance);
 }
};
enum class TridentSkill { none, tsunami, lightning, allegiance, spire };
constexpr TridentSkill tridentSkill(int riptide,int channeling,int loyalty){
 return riptide>0?TridentSkill::tsunami:channeling>0?TridentSkill::lightning:
        loyalty>0?TridentSkill::allegiance:TridentSkill::spire;
}
// HitEntityList.Priority.HOSTILITY keeps the encounter order within each
// group. A selected target can be passive. Skip unrelated passive mobs.
struct ThunderTargets {
 struct Entry {std::uint64_t id;int rank;};
 std::array<Entry,3> entries{};
 unsigned size{};
 static constexpr bool inRange(double distanceSquared){return distanceSquared>=0&&distanceSquared<=100;}
 void add(std::uint64_t id,double distanceSquared,bool selected,bool attacking,bool hostile){
  if(!id||!inRange(distanceSquared)||(!selected&&!attacking&&!hostile))return;
  int rank=selected?0:attacking?1:2;
  unsigned index=0;
  for(unsigned i=0;i<size;++i){
   if(entries[i].id==id)return;
   if(entries[i].rank<=rank)++index;
  }
  if(index==entries.size())return;
  if(size<entries.size())++size;
  for(auto i=size-1;i>index;--i)entries[i]=entries[i-1];
  entries[index]={id,rank};
 }
};
struct Eviscerate:Charge<25> {
 static double bonus(std::string_view item,double maxHealth,double health){
  if(!(health>0.)||!(maxHealth>health)||!std::isfinite(maxHealth))return 0.;
  int tier=item=="epicfight:netherite_dagger"?4:item=="epicfight:diamond_dagger"?3:
           item=="epicfight:iron_dagger"?2:item=="epicfight:stone_dagger"?1:0;
  return std::min(20.,(maxHealth-health)*(.10+.05*tier));
 }
};

struct Liechtenauer {
 static constexpr unsigned duration=240,refund=60;
 static constexpr double capacity=40.;
 double charge{};
 unsigned remaining{},ready{};
 bool active()const{return remaining!=0;}
 void tick(){
  if(remaining)--remaining;
  if(ready)--ready;
 }
 void cancel(){remaining=ready=0;}
 bool trigger(bool creative){
  if(active()){cancel();return true;}
  if(!creative&&charge<capacity)return false;
  if(!creative)charge=0.;
  remaining=duration;
  ready=6;
  return true;
 }
 void contact(double damage,double healthBefore,bool lethal){
  if(!(damage>0.)||!(healthBefore>0.)||!std::isfinite(damage)||!std::isfinite(healthBefore))return;
  if(!active())charge=std::min(capacity,charge+damage);
  else if(lethal&&damage>healthBefore)remaining=std::min(duration,remaining+refund);
 }
};
}
