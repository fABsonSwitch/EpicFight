#include "undead.hpp"
#include <cassert>
#include <iostream>
using namespace epic;
using namespace epic::undead;
// Sweep each authored strike when rigs and clips are supplied. The branch
// and equipment rules need no game assets, so CI always runs those.
static void sweepClips(char const* rigs,char const* library){
 auto models=rig::load(rigs);
 auto clips=cache::load(library);
 for(std::string_view name:{"vindicator","enderman","spider","ravager","vex"}){
  auto style=select("minecraft:"+std::string(name),"minecraft:iron_axe");
  auto model="entity/"+std::string(name=="vindicator"?"biped":name);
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
 assert(argc==1||argc==3);
 for(auto name:{"minecraft:piglin","minecraft:piglin_brute","minecraft:zombie_pigman","minecraft:pillager"}){
  assert(select(name,"minecraft:golden_sword").pattern==Pattern::tool);
 }
 assert(select("minecraft:piglin","minecraft:crossbow").pattern==Pattern::archer);
 assert(select("minecraft:pillager","minecraft:crossbow").pattern==Pattern::archer);
 assert(select("minecraft:evocation_illager","").pattern==Pattern::archer);
 assert(select("minecraft:witch","minecraft:potion").pattern==Pattern::archer);
 assert(select("minecraft:cave_spider","").pattern==Pattern::spider);
 assert(select("minecraft:vindicator","minecraft:iron_axe").pattern==Pattern::axeChain);
 assert(select("minecraft:vindicator","minecraft:iron_sword").pattern==Pattern::axeChain);
 if(argc==3)sweepClips(argv[1],argv[2]);
 Series s;
 s.equip({Pattern::spider});assert(!s.pick(2.5,0,0)&&s.pick(2.1,0,0)&&s.next==1);
 s.equip({Pattern::ravager});assert(s.pick(2.,.05f,.9f)&&s.next==2);
 s.equip({Pattern::ender});assert(s.pick(4.,.05f,0)&&s.next==2&&!s.pick(4.,0,0));
 s.rage=true;assert(!s.pick(2.,0,0)&&s.pick(1.9,0,0)&&s.next==6);
}
