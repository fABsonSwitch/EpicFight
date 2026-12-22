#include "targeting.hpp"
#include <cassert>
using namespace epic::targeting;

int main(){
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
 Snap snap;
 assert(!snap.update(20));
 assert(snap.update(1)==1);
 for(int i=0;i<4;++i)assert(snap.update(-30)==0);
 assert(snap.update(-21)==-1);
 Edge button;
 assert(!button.press(true)&&!button.press(false)&&button.press(true)&&!button.press(true));
}
