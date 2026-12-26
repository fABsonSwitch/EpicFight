#pragma once
#include <cmath>
#include <cstdint>
#include <string_view>

namespace epic::rangedmob {
// Evoker.registerGoals gives summons priority over fangs. Each spell
// measures its interval from its own start, including casting time.
enum class Spell {none, rings, line, summon};
struct Spells {
 std::uint64_t summonAt{},fangsAt{};
 constexpr Spell choose(std::uint64_t tick,double distanceSq,int vexes,int roll)const{
  if(tick>=summonAt&&roll>vexes)return Spell::summon;
  if(tick<fangsAt)return Spell::none;
  return distanceSq<9.?Spell::rings:Spell::line;
 }
 constexpr void start(Spell spell,std::uint64_t tick){
  if(spell==Spell::summon)summonAt=tick+340;
  else if(spell!=Spell::none)fangsAt=tick+100;
 }
};
// AnimatedAttackGoal runs on the goal selector's two-tick clock. The
// cooldown does not advance during the action. BIPED_MOB_THROW links for
// .11 seconds, releases at .45 and finishes at 1.0 (20 Hz).
struct Throw {
 unsigned cooldown{},age{};
 bool active{};
 bool ready(bool selector,bool eligible,unsigned delay){
  if(active||!selector)return false;
  if(cooldown)--cooldown;
  if(!eligible||cooldown)return false;
  cooldown=delay;age=0;active=true;
  return true;
 }
 bool step(){
  if(!active)return false;
  if(++age>=23)active=false;
  return age==12;
 }
};
// Bedrock's vanilla witch shooter uses these splash potion aux values.
enum class Potion:int {slow=17,heal=21,harm=23,poison=25,regen=28,weak=34};
struct Target {
 double range,health;
 bool raider,slow,poison,weak;
};
constexpr Potion choose(Target t,float roll){
 if(t.raider)return t.health<=4.?Potion::heal:Potion::regen;
 if(t.range>=8.&&!t.slow)return Potion::slow;
 if(t.health>=8.&&!t.poison)return Potion::poison;
 if(t.range<=3.&&!t.weak&&roll<.25f)return Potion::weak;
 return Potion::harm;
}
constexpr bool raider(std::string_view type){
 return type=="minecraft:vindicator"||type=="minecraft:evocation_illager"||
        type=="minecraft:evoker"||type=="minecraft:pillager"||type=="minecraft:ravager"||
        type=="minecraft:witch";
}
struct Velocity {float x,y,z;};
constexpr int tridentSpread(int difficulty){return 14-4*difficulty;}
// Projectile.getMovementToShoot uses three independent triangular samples.
template<class Random>
Velocity shoot(double x,double y,double z,double speed,double spread,Random& random){
 auto length=std::hypot(x,y,z);
 auto component=[&](double v){
  auto a=random.nextFloat(),b=random.nextFloat();
  return float(speed*((length<1.e-4?0.:v/length)+.0172275*spread*(a-b)));
 };
 return {component(x),component(y),component(z)};
}
}
