#include "dragon.hpp"
#include "undead.hpp"
#include <cassert>
#include <iostream>
using namespace epic;
using namespace epic::dragon;
int main(int argc,char** argv){
 using enum Move;
 Brain b;
 assert(separation(.009,-.001)==0&&std::abs(separation(2,1)*2-.2)<1e-6);
 assert(std::abs(separation(.25,0)*.25-.1)<1e-6);
 assert(std::abs(accelerate(.1f,false)-.285f)<1e-5f);
 assert(b.choose({6,20,10,1,0},.05f,.2f)==0);
 assert(b.choose({6,20,10,1,0},.2f,.2f)==-1);
 assert(b.choose({3,30,30,1,0},.5f,.1f)==1);
 assert(b.choose({3,135,130,1,0},.5f,.1f)==3);
 assert(b.choose({18,32,31,1,0},.5f,.1f)==2);
 assert(b.choose({23,5,5,1,0},.5f,.1f)==4);
 assert(b.choose({42,35,35,.28,1},.5f,.1f)==5);
 assert(b.choose({42,35,35,.42,1},.5f,.1f)==6);
 assert(b.choose({42,35,35,.28,0},.5f,.1f)==-1);
 b.begin(2,1);assert(b.wait[3]==100&&b.wait[2]==200);
 b.begin(1,1);
 for(int i=0;i<21;++i)b.tick();
 assert(!b.chain(2,0));b.tick();assert(b.chain(2,0)&&b.move==left);
 for(int i=0;i<22;++i)b.tick();
 assert(b.chain(2,.39f)&&b.move==slam);
 b.begin(5,3);assert(b.shield==50&&b.absorb==158);
 assert(b.impact(49)&&b.move==link);
 assert(b.impact(1)&&b.move==stagger&&!b.impact(20));
 b.enter(fireball);
 for(int i=1;i<=30;++i){b.tick();assert(b.event(.65)==(i==17));}
 assert(dive(false,.51f,5)&&!dive(false,.5f,5)&&!dive(true,.9f,1));
 if(argc!=3)return 0;
 auto models=rig::load(argv[1]);auto lib=cache::load(argv[2]);
 assert(models.size()==1&&models.front().joints.size()==38);
 auto& r=models.front();
 for(auto p:attacks){
  auto it=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto& c){return c.name==p.clip;});
  assert(it!=lib.clips.end());
  auto bound=rig::bind(r,*it);assert(bound);
  auto travel=rig::attackTravel(r,*bound,float(p.recovery));assert(travel);
  rig::Sample scratch;sweep::Samples boxes;
  assert(sweep::collect(r,*bound,0,p,p.preDelay,p.contact,1.,0,
   [](float,double){return worldsword::modelToWorld({{},0});},scratch,boxes));
  assert(boxes.count==(p.clip=="dragon/attack4"?1:3));
  auto const& box=boxes.boxes[0];
  auto c=box.center;
  if(p.clip=="dragon/attack4"){
   double vertical=std::abs(box.axis[0].y)*box.half.x+std::abs(box.axis[1].y)*box.half.y+
                   std::abs(box.axis[2].y)*box.half.z;
   assert(c.y-vertical<=0&&c.y+vertical>=1.8);
   std::cout<<"body interval="<<c.y-vertical<<","<<c.y+vertical<<"\n";
  }
  std::cout<<p.clip<<" center="<<c.x<<","<<c.y<<","<<c.z<<" travel="<<*travel<<"\n";
 }
}
