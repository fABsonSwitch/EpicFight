#pragma once
#include "collision.hpp"
#include "sword_reference.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace epic::wither {
enum class Move { idle,rush,swirl,backflip,laser,ward,blocked,neutral,ghost,death };
struct Clip { std::string_view name; double link,length; };
inline constexpr Clip clips[]{
 {"wither/idle",.15,2.6667},{"wither/rush",.35,2.0667},{"wither/swirl",.2,1.65},
 {"wither/backflip",.2,1.6},{"wither/laser",.05,2.35},{"wither/spell_wither_armor",.35,5},
 {"wither/charging_blocked",.05,1},{"wither/neutralized",.05,4},
 {"wither/ghost_stand",.16,69.7167},{"wither/death",.16,5}
};
// Animations.build 342, 353, 361. The backflip recovery marker is
// beyond the source clip, so the clip itself ends the action.
inline constexpr reference::SwordPhase attacks[]{
 {"wither/rush",.35,.35,.35,.66,2.05,2.0667,1},
 {"wither/swirl",.2,.05,.4,.51,1.6,1.65,1},
 {"wither/backflip",.2,.3,.5,.66,2.1,1.6,1}
};
constexpr bool strike(Move m){return m>=Move::rush&&m<=Move::backflip;}
constexpr int damage(Move m){return m==Move::rush?15:m==Move::swirl?6:m==Move::backflip?10:0;}
constexpr unsigned maxHits(Move m){return m==Move::swirl?3:101;}
constexpr bool minionDecay(int age){return age>200&&age%30==0;}
struct Target {double distance,angle,horizontal,health;};
struct Brain {
 using enum Move;
 Move move=idle;
 int age{},blocks{},ghostDelay{},ghostCount{},ghostMax{},ghostWait{};
 std::array<int,5> cooldown{};
 bool armor{};
 Clip clip()const{return clips[unsigned(move)];}
 double time()const{return std::max(0.,age*.05-clip().link);}
 bool passed(double t)const{return age*.05+1e-6>=clip().link+t;}
 bool event(double t)const{return passed(t)&&(age-1)*.05+1e-6<clip().link+t;}
 void enter(Move next){
  move=next;age=0;
  if(move==rush)blocks=3;
  if(move==ward)armor=true;
 }
 void tick(){
  ++age;
  for(auto& value:cooldown)if(value>0)--value;
  if(ghostWait>0)--ghostWait;
 }
 // WitherPatch.onAttackBlocked decrements the initial count before the
 // first retry. After that the three checks occur at +3, +7, +11 ticks.
 void block(){
  if(move==rush)enter(blocked);
  if(move==blocked)--blocks;
 }
 bool retry()const{return move==blocked&&blocks>=0&&age%4==3;}
 bool neutralized()const{return move==blocked&&blocks<0;}
 // This leaves the original 3000-weight empty action in phase one.
 Move choose(Target t,float random)const{
  int weights[]{3000,100,500,500,50};
  bool eligible[]{t.health>150,t.distance>6&&t.distance<10&&t.horizontal<30,
   t.health<150&&t.distance<2.5&&t.angle<60,t.health<150&&t.distance<2.5&&t.angle<20,
   t.distance>3&&t.distance<20&&t.horizontal<20};
  int total=0;
  for(int i=0;i<5;++i)if(eligible[i]&&!cooldown[i])total+=weights[i];else weights[i]=0;
  double pick=double(random)*total;
  for(int i=0;i<5;++i)if((pick-=weights[i])<0)return Move(i);
  return idle;
 }
 void begin(Move next){
  constexpr int waits[]{0,200,60,180,200};
  if(next>idle&&next<=laser){cooldown[unsigned(next)]=waits[unsigned(next)];enter(next);}
 }
 void mask(int nearby){
  enter(ghost);ghostMax=std::clamp(nearby/2,2,4);ghostCount=0;ghostDelay=25;
 }
 // WitherGhostAttackGoal is a standard two-game-tick Goal. After the
 // last double, the original repositions and waits 35 more goal ticks.
 enum class GhostStep { wait,spawn,last,returning };
 GhostStep nextGhost(bool available){
  if(move!=ghost||age%2||--ghostDelay>0)return GhostStep::wait;
  if(!available||ghostCount>=ghostMax){
   ghostWait=600;enter(available?rush:idle);return GhostStep::returning;
  }
  ++ghostCount;
  ghostDelay=ghostCount==ghostMax?35:25;
  return ghostCount==ghostMax?GhostStep::last:GhostStep::spawn;
 }
};

// MixinWitherBoss and WitherChasingGoal damp the old velocity before
// seeking the target. They leave head rotation independent of the body.
inline collision::Vec chase(collision::Vec velocity,collision::Vec delta,bool powered){
 velocity.y*=.6;
 if(delta.y>0||(!powered&&delta.y+5>0))
  velocity.y=.4*std::max(0.,velocity.y)+.3;
 double d=std::hypot(delta.x,delta.z);
 if(d>(powered?3.:7.)){
  velocity.x=.4*velocity.x+.3*delta.x/d;
  velocity.z=.4*velocity.z+.3*delta.z/d;
 }
 return velocity;
}

inline std::optional<collision::OBB> beam(collision::Vec from,collision::Vec to){
 using namespace collision;
 auto direction=to-from;
 auto length=std::sqrt(dot(direction,direction));
 if(!std::isfinite(length)||length<1.e-5)return {};
 auto z=direction*(1./length);
 auto horizontal=std::hypot(z.x,z.z);
 auto x=horizontal>1.e-7?Vec{z.z/horizontal,0,-z.x/horizontal}:Vec{1,0,0};
 return OBB{(from+to)*.5,{.25,.25,length*.5},{x,cross(z,x),z}};
}
} // namespace epic::wither
