#include "targeting.hpp"
#include "health.hpp"
#include <cassert>
using namespace epic::targeting;

int main(){
 using namespace epic::health;
 Reading full{10,10,false},hurt{7,10,false},buff{10,10,true};
 assert(!full.visible(Mode::hurt,true,0));
 assert(buff.visible(Mode::hurt,false,399.99)&&!buff.visible(Mode::hurt,false,400));
 assert(hurt.visible(Mode::hurt,false,1)&&!hurt.visible(Mode::target,false,1));
 assert(full.visible(Mode::target,true,1)&&!hurt.visible(Mode::none,true,1));
 assert(full.visible(Mode::combined,true,1)&&hurt.visible(Mode::combined,false,1));
 assert(!full.visible(Mode::combined,false,1)&&!hurt.visible(Mode::combined,true,NAN));
 assert(hurt.fraction()==.7f&&full.fraction()==1.f&&Reading{}.fraction()==0.f);
 assert(faction("minecraft:blaze").row==20&&faction("minecraft:zombie").row==10);
 assert(faction("minecraft:villager_v2").sheet==2&&faction("minecraft:cow").row==0);
 Pick center;
 center.offer(1,-.5,0,1,20);
 center.offer(2,.15,0,361,20);
 center.offer(3,.01,0,400,20);
 center.offer(4,0,1.01,3,20);
 center.offer(5,NAN,0,3,20);
 assert(center.id==2);
 Pick left{-1,2},right{1,2};
 for(auto pick : {&left,&right}){
  pick->offer(2,.01,0,1,20);
  pick->offer(3,.4,0,1,20);
  pick->offer(4,-.3,0,1,20);
  pick->offer(5,0,0,1,20);
 }
 assert(left.id==4&&right.id==3);
 assert(angles(-1,0,0).yaw==90.);
 assert(angles(1,0,0).yaw==-90.);
 assert(angles(0,1,1).pitch<0);
 assert(std::abs(delta(-179.-179.)-2.)<1e-6);
 auto step=turn({0,179},{0,-179});
 assert(step.yaw>179&&step.yaw<181);
 assert(focusThreshold(0)==.8&&std::abs(focusThreshold(64)-.96)<1e-6);
 assert(frame({0,30},true,false).pitch==30.);
 assert(frame({10,30},true,false).pitch==45.);
 assert(frame({47,-60},true,false).pitch==75.);
 assert(frame({-60,-60},true,false).pitch==-15.);
 assert(frame({47,0},false,false).pitch==47.);
 assert(frame({7,0},true,true).pitch==7.);
 assert(frame({7,87},true,false).yaw==87.);
 Snap snap;
 assert(std::abs(step.yaw-179.8)<1e-6);
 assert(turn({0,0},{50,120}).yaw==30.);
 assert(turn({0,0},{50,120}).pitch==20.);
 Aim observed{.07,-4.74},goal{-10,-47.09};
 for(int i=0;i<20;++i){
  auto input=turnInput(observed,goal);
  observed.pitch-=input.pitch;
  observed.yaw+=input.yaw;
 }
 assert(std::abs(observed.pitch-goal.pitch)<.002);
 assert(std::abs(observed.yaw-goal.yaw)<.002);
 assert(turnInput({0,0},{40,10}).pitch==-16.);
 for(int i=0;i<100;++i){
  step=turn(step,{0,double(i%2?140:-130)});
  assert(!snap.update(0));
 }
 assert(!snap.update(133));
 assert(snap.update(4)==1);
 for(int i=0;i<4;++i)assert(snap.update(-150)==0);
 assert(snap.update(-134)==-1);
 Button button;
 assert(!button.down()&&!button.press());
 button.update(true);
 button.update(false);
 assert(!button.down()&&button.press()&&!button.press());
 button.update(true);
 assert(button.press()&&button.down());
 button.update(true);
 assert(!button.press());
 button.update(false);
 button.update(true);
 assert(button.press());
 button.update(false);
 button.update(true);
 button.clear();
 assert(!button.down()&&!button.press());
 static_assert(mouseKey(0)==0&&mouseKey(1)==1&&mouseKey(2)==2&&mouseKey(3)==4);
 static_assert(mouseKey(4)==0&&mouseKey(5)==5&&mouseKey(6)==6&&mouseKey(7)==0);
}
