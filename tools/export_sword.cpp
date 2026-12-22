#include "stock_preview.hpp"
#include "render_snapshot.hpp"
#include <iostream>
using namespace epic;
int main(int argc,char** argv){
 if(argc!=3)return 1;
 auto rigs=rig::load(argv[1]);
 auto lib=cache::load(argv[2]);
 auto it=std::find_if(rigs.begin(),rigs.end(),[](auto const& b){return b.name=="entity/biped";});
 if(it==rigs.end())return 2;
 auto& source=*it;
 auto arms=stockpreview::rigidArms(source);if(!arms)return 3;
 constexpr auto n=stockpreview::stockEdges.size();
 std::array<adapter::Bone,n> bones{};
 hierarchy::Parents parents{};
 for(size_t i=0;i<n;++i){
  auto const& edge=stockpreview::stockEdges[i];auto& b=bones[i];b.name=edge.name;b.parent=-2;
  for(unsigned k=0;k<3;++k){b.rest[k]=edge.translation[k];b.rest[k+6]=1;}
  b.current=b.rest;
 }
 if(!stockpreview::stockParents(bones,parents))return 4;
 for(size_t i=0;i<n;++i)bones[i].parent=parents[i];
 auto profile=stockpreview::makeCompatible(bones,source);if(!profile)return 5;
 for(size_t i=0;i<n;++i)if(bones[i].name!=profile->bones[i].name)return 6;
 int index=0;
 for(auto const& phase:reference::sword){
  ++index;
  auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& c){return c.name==phase.clip;});
  if(clip==lib.clips.end())return 7;
  auto bound=rig::bind(source,*clip);if(!bound)return 8;
  rig::Sample sample;adapter::Result previous{};
  for(int frame=0;frame<=36;++frame){
   auto t=frame/60.;
   adapter::Result pose{};
   if(!rig::evaluate(source,*bound,float(t),sample)||!stockpreview::projectRigidArms(*arms,source,sample)||
      !adapter::evaluate(*profile,bones,{sample.skin.data(),source.joints.size()},pose,render::blendWeight(t,phase.duration)))return 9;
   if(frame)adapter::maintainContinuity(pose,previous,n,profile->radiansPerUnit);
   for(size_t i=0;i<n;++i)if(profile->bones[i].source>=0){
    auto a=pose.rotation[i];
    std::cout<<index<<" "<<frame<<" "<<bones[i].name<<" "<<a[0]<<" "<<a[1]<<" "<<a[2]<<"\n";
   }
   previous=pose;
  }
 }
}
