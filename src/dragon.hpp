#pragma once
#include "sword_reference.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace epic::dragon {
// NeoForge 21.17.3.1, Animations and MobCombatBehaviors. All contact
// intervals are in clip seconds after the link, not wall-clock seconds.
enum class Move { fly,airstrike,approach,land,idle,walk,slam,right,left,charge,
                  recover,fireball,prepare,jump,settle,link,stagger,rise,takeoff,death };
struct Clip { std::string_view name; double link,length; };
inline constexpr Clip clips[]{
 {"dragon/fly",.35,1.1667},{"dragon/airstrike",.35,.9333},{"dragon/fly",.35,1.1667},
 {"dragon/fly_to_ground",.35,3.1833},{"dragon/idle",.6,2.6667},{"dragon/walk",.35,1.3333},
 {"dragon/attack1",.35,2},{"dragon/attack2",.35,2},{"dragon/attack3",.35,2},
 {"dragon/attack4",.35,1.9},{"dragon/attack4_recovery",.35,2},{"dragon/fireball",.16,1.3333},
 {"dragon/backjump_prepare",.35,.3167},{"dragon/backjump_move",0,1.0667},
 {"dragon/backjump_recovery",0,1.1667},{"dragon/crystal_link",.5,9.8},
 {"dragon/neutralized",.1,4},{"dragon/neutralized_recovery",.05,1.6833},
 {"dragon/ground_to_fly",.25,1.5},{"dragon/death",1.,9}
};
inline constexpr reference::SwordPhase attacks[]{
 {"dragon/attack1",.35,.4,.65,.76,1.9,2.,1.},
 {"dragon/attack2",.35,.25,.45,.66,.75,2.,1.},
 {"dragon/attack3",.35,.25,.45,.66,.75,2.,1.},
 {"dragon/attack4",.35,.5,1.15,1.26,1.9,1.9,1.}
};
constexpr bool strike(Move m){return m>=Move::slam&&m<=Move::charge;}
constexpr bool sitting(Move m){return m>=Move::idle&&m<Move::takeoff;}
constexpr bool inside(double x,double y,double z){return x*x+y*y+z*z<2000.;}
constexpr bool dive(bool prior,float random,int crystals){return !prior&&random>crystals*.1f;}
// EnderDragonPatch.preTickServer uses the largest horizontal component,
// then normalizes and caps the push independently of the weapon impulse.
inline double separation(double x,double z){
 double extent=std::max(std::abs(x),std::abs(z));
 if(extent<.01)return 0;
 double length=std::sqrt(extent);
 return .2*std::min(1.,1./length)/length;
}
constexpr float accelerate(float speed,bool water){return (speed+.2f)*(water?.8f:.95f);}
struct Target { double distance,angle,horizontal,healthRatio; int crystals; };
struct Brain {
 using enum Move;
 Move move=fly;
 int age{},series=-1,index{},absorb{};
 float shield{};
 bool airstrikeDone{};
 std::array<int,7> wait{};
 Clip clip()const{return clips[unsigned(move)];}
 double time()const{return std::max(0.,age*.05-clip().link);}
 bool passed(double mark)const{return age*.05+1e-6>=clip().link+mark;}
 bool event(double mark)const{return passed(mark)&&(age-1)*.05+1e-6<clip().link+mark;}
 void enter(Move m){
  move=m;age=0;
  if(m==takeoff)airstrikeDone=false;
  if(m==approach)wait[6]=1600;
  if(m!=link){shield=0;absorb=0;}
 }
 void tick(){
  ++age;
  if(sitting(move)&&move!=link&&move!=stagger&&move!=rise)
   for(auto& t:wait)if(t>0)--t;
  if(move==link&&absorb>0)--absorb;
 }
 void connect(int players){
  enter(link);absorb=158;shield=20.f+15.f*std::max(0,players-1);
 }
 bool impact(float amount){
  if(move!=link||absorb<=0||amount<=0)return false;
  shield=std::max(0.f,shield-amount);
  if(shield==0)enter(stagger);
  return true;
 }
 int choose(Target t,float chance,float pick)const{
  int weights[]{50,50,50,100,100,1000,10};
  bool eligible[]{chance<.1f&&t.distance<7&&t.angle<60,
    t.distance<5&&t.angle<60,t.distance>15&&t.distance<20&&t.angle<40,
    t.distance<4&&t.angle>90,t.distance>15&&t.distance<30&&t.horizontal<10,
    t.healthRatio<.3f&&t.crystals>0,t.healthRatio<.5f&&t.crystals>0};
  int total=0;
  for(int i=0;i<7;++i)if(eligible[i]&&!wait[i])total+=weights[i];else weights[i]=0;
  double value=pick*total;
  for(int i=0;i<7;++i)if((value-=weights[i])<0)return i;
  return -1;
 }
 void begin(int choice,int players){
  constexpr Move first[]{slam,right,charge,prepare,fireball,link,takeoff};
  constexpr int cooldown[]{0,0,200,100,240,0,1600};
  if(choice<0||choice>6)return;
  series=choice;index=0;wait[choice]=cooldown[choice];
  if(choice==2||choice==3)wait[5-choice]=cooldown[5-choice];
  if(choice==5)connect(players);else enter(first[choice]);
 }
 bool chain(double distance,float chance){
  if((series!=0&&series!=1)||index>=2||!strike(move))return false;
  if(!passed(attacks[unsigned(move)-unsigned(slam)].recovery))return false;
  ++index;
  if((series==0&&index==1&&distance>=7)||(series==1&&index==2&&(distance>=7||chance>=.4f))){
   series=-1;return false;
  }
  enter(index==1?left:series==0?right:slam);
  return true;
 }
};
} // namespace epic::dragon
