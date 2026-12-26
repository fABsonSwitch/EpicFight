#include "wither.hpp"
#include "weapon_preview.hpp"
#include "armor_damage.hpp"
#include "targeted_sword.hpp"
#include <cassert>
#include <iostream>
using namespace epic;
using namespace epic::wither;
int main(int argc,char** argv){
 using enum Move;
 Brain b;
 assert(b.choose({8,0,4,300},.1f)==idle);
 assert(b.choose({8,0,4,300},.96f)==rush);
 assert(b.choose({8,0,4,300},.999f)==laser);
 assert(b.choose({8,0,31,140},.99f)==idle);
 assert(b.choose({2,0,8,150},.1f)==idle);
 assert(b.choose({2,0,8,149},.1f)==swirl);
 assert(b.choose({2,0,8,149},.9f)==backflip);
 assert(b.choose({2,25,8,149},.9f)==swirl);
 assert(b.choose({2,65,8,149},.9f)==idle);
 b.begin(rush);
 assert(b.blocks==3&&b.cooldown[1]==200&&b.choose({8,0,4,130},.01f)==laser);
 b.block();assert(b.move==blocked&&b.blocks==2);
 for(int i=1;i<=11;++i){
  b.tick();assert(b.retry()==(i==3||i==7||i==11));
  assert(!b.neutralized());
  if(b.retry())b.block();
 }
 assert(b.neutralized());
 b.enter(neutral);assert(!b.retry());
 b.begin(laser);assert(b.cooldown[4]==200);
 for(int i=1;i<=48;++i){
  b.tick();assert(b.event(.7)==(i==15));assert(b.event(.9)==(i==19));
  assert(b.event(2.3)==(i==47));assert(b.passed(b.clip().length)==(i==48));
 }
 b.enter(ward);assert(b.armor);
 for(int i=0;i<106;++i)b.tick();
 assert(!b.passed(b.clip().length));b.tick();assert(b.passed(b.clip().length));
 using Step=Brain::GhostStep;
 b.mask(1);assert(b.ghostMax==2);
 for(int i=1;i<=170;++i){
  b.tick();auto s=b.nextGhost(true);
  assert(s==(i==50?Step::spawn:i==100?Step::last:i==170?Step::returning:Step::wait));
 }
 assert(b.move==rush&&b.blocks==3&&b.ghostWait==600);
 b.mask(6);assert(b.ghostMax==3);
 b.mask(12);assert(b.ghostMax==4);
 for(int i=0;i<50;++i){b.tick();b.nextGhost(false);}
 assert(b.move==idle&&b.ghostWait==600);
 assert(!minionDecay(180)&&!minionDecay(200)&&minionDecay(210)&&minionDecay(240));
 auto v=chase({},{0,0,4},false);assert(v.z==0&&v.y==.3);
 v=chase({},{0,0,4},true);assert(v.z==.3&&v.y==0);
 auto ray=beam({0,0,0},{0,0,60});assert(ray);
 assert(collision::intersects(*ray,{{0,0,30},{.2,.2,.2}}));
 assert(!collision::intersects(*ray,{{.5,0,30},{.2,.2,.2}}));
 assert(!collision::intersects(*ray,{{0,0,61},{.2,.2,.2}}));
 ray=beam({1,0,1},{1,15,1});assert(ray&&collision::intersects(*ray,{{1,8,1},{.1,.1,.1}}));
 assert(!beam({},{0,0,0}));
 if(argc!=3)return 0;
 auto models=rig::load(argv[1]);auto library=cache::load(argv[2]);
 assert(models.size()==1&&library.clips.size()==10);
 auto& r=models.front();
 weaponpreview::Catalog catalog;
 for(auto const& c:library.clips)assert(catalog.add(r,c));
 for(auto const& c:clips)assert(catalog.find(c.name));
 assert(catalog.entries()[*catalog.find("wither/ghost_stand")].duration>69.7);
 armor::Defense natural;
 natural.natural("minecraft:wither",0);
 assert(natural.points==4);
 for(auto p:attacks){
  auto it=std::find_if(library.clips.begin(),library.clips.end(),[&](auto& c){return c.name==p.clip;});
  assert(it!=library.clips.end());
  auto bound=rig::bind(r,*it);assert(bound);
  auto travel=rig::attackTravel(r,*bound,float(p.duration));assert(travel);
  assert((p.clip=="wither/backflip"?*travel<0:*travel>0));
  rig::Sample scratch;sweep::Samples boxes;
  assert(sweep::collect(r,*bound,0,p,p.preDelay,p.contact,1.,0,
   [](float,double){return worldsword::modelToWorld({{},0});},scratch,boxes));
  assert(boxes.count==5);
  for(auto const& obb:boxes.view()){
   assert(collision::finite(obb.center));
   assert(std::abs(obb.half.x-.7)<1.e-4&&std::abs(obb.half.y-.9)<1.e-4&&std::abs(obb.half.z-.7)<1.e-4);
  }
  std::cout<<p.clip<<" samples="<<boxes.count<<" travel="<<*travel<<"\n";
 }
}
