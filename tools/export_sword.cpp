#include "stock_preview.hpp"
#include "render_snapshot.hpp"
#include <iostream>
#include <set>
#include "weapons.hpp"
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
 std::set<std::string_view> names{"biped/living/walk","biped/living/run","biped/living/fall","biped/living/jump"};
 for(auto const& c:weapons::combos){
  for(auto path:c.basic)names.insert(path);
  names.insert(c.dash);names.insert(c.air);names.insert(c.mount);
 }
 for(auto const& m:weapons::motions)for(auto path:m.variants)names.insert(path);
 for(auto path:names){
  if(path.empty())continue;
  auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& c){return c.name==weapons::asset(path);});
  if(clip==lib.clips.end()){std::cerr<<"Missing "<<path<<"\n";return 7;}
  auto bound=rig::bind(source,*clip);if(!bound)return 8;
  double duration=0;
  for(auto const& track:bound->tracks)for(auto const& key:track)duration=std::max(duration,key.time);
  bool moving=!path.starts_with("biped/combat/")||path.find("_aim_")!=path.npos;
  duration=std::max(.05,duration);
  for(auto const& action:reference::swordActions)if(action.clip==path)duration=action.duration;
  int frames=std::max(1,int(std::round(60*duration)));
  std::cout<<"clip "<<path<<" "<<duration<<" "<<frames<<" "<<moving<<"\n";
  rig::Sample sample;adapter::Result previous{};
  std::vector<adapter::Result> keys;
  for(int frame=0;frame<=frames;++frame){
   auto t=frame*duration/frames;
   adapter::Result pose{};
   if(!rig::evaluate(source,*bound,float(t),sample)){std::cerr<<"Sample "<<path<<" "<<t;return 9;}
   // Scaled animation tracks can shear the tool transform. Extract a
   // right-handed rotation for the rigid visual mesh only.
   for(size_t j=0;j<source.joints.size();++j){
    auto& mat=sample.skin[j];
    if(retarget::rotation(mat,false,true))continue;
    auto unit=[](pose::Vec v){return v*(1./std::sqrt(collision::dot(v,v)));};
    auto x=unit({mat.m[0],mat.m[4],mat.m[8]});
    auto z=unit(collision::cross(x,{mat.m[1],mat.m[5],mat.m[9]}));
    auto y=collision::cross(z,x);
    if(!collision::finite(x)||!collision::finite(y)||!collision::finite(z)){std::cerr<<"Singular "<<path;return 9;}
    mat.m={x.x,y.x,z.x,0,x.y,y.y,z.y,0,x.z,y.z,z.z,0,0,0,0,1};
   }
   if(!stockpreview::projectRigidArms(*arms,source,sample)||
      !adapter::evaluate(*profile,bones,{sample.skin.data(),source.joints.size()},pose,1.)){std::cerr<<"Map "<<path<<" "<<t;return 9;}
   // Unwrap the full pose first. Blending model-space quaternions toward
   // rest independently can flip the arm chain at the 180-degree boundary.
   if(!frame)previous.write=pose.write;
   adapter::maintainContinuity(pose,previous,n,profile->radiansPerUnit);
   keys.push_back(pose);previous=pose;
  }
  auto rest=previous;rest.rotation={};
  adapter::maintainContinuity(rest,previous,n,profile->radiansPerUnit);
  for(int frame=0;frame<=frames;++frame){
   auto weight=moving?1.:render::blendWeight(frame*duration/frames,duration);
   for(size_t i=0;i<n;++i)if(profile->bones[i].source>=0){
    auto a=keys[frame].rotation[i];
    for(unsigned axis=0;axis<3;++axis){
     auto end=frame>frames/2?rest.rotation[i][axis]:0.f;
     a[axis]=float(a[axis]*weight+end*(1.-weight));
    }
    std::cout<<frame<<" "<<bones[i].name<<" "<<a[0]<<" "<<a[1]<<" "<<a[2]<<"\n";
   }
  }
 }
}
