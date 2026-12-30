#include "attack_lens.hpp"
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <algorithm>
using namespace epic::attacklens;
static unsigned cases{},observations{},drifted{};
static float worst{};static int at{};
static void sample(float speed,float gain,unsigned skip,unsigned length,unsigned period,unsigned offset){
 Lens lens;
 float steady=.5f+speed*gain,previous=steady,current=steady;
 View t{102,0,7,steady,steady,0,0,60.f,speed,false,true,false};
 ++cases;
 for(unsigned i=0;i<69;++i){
  bool locked=(i>=5&&i<20)||(i>=32&&i<46);
  previous=current;
  current=.5f*(current+(locked?.5f:steady));
  if((i>=skip&&i<skip+length)||(period>1 && i>1 && i%period!=offset))continue;
  t.tick=int(i);t.last=previous;t.current=current;t.locked=locked;
  for(float alpha:{0.f,.25f,.6f,.95f,1.f}){
   t.alpha=alpha;t.degrees=std::lerp(previous,current,alpha)*60.f;
   float d=std::abs(lens.apply(t)-steady*60.f);
   ++observations;if(d>.03f)++drifted;
   if(d>worst){worst=d;at=int(i);}
  }
 }
}
int main(){
 for(float movement:{.8f,1.f,1.2f,1.3f})for(float gain:{.5f,.6f}){
  for(unsigned skip=2;skip<64;++skip)for(unsigned missed:{1u,2u})sample(movement,gain,skip,missed,1,0);
  for(unsigned period:{2u,3u})for(unsigned offset=0;offset<period;++offset)sample(movement,gain,0,0,period,offset);
 }
 std::printf("%u trajectories / %u sampled ages, %u above .03 deg, max %g at t=%d\n",cases,observations,drifted,worst,at);
 return drifted?1:0;
}
