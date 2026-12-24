#include "stock_preview.hpp"
#include <iostream>
#include <map>
using namespace epic;
struct ExportBone {std::string name;int joint,parent;collision::Vec last{};};
static std::optional<pose::Matrix> orientation(pose::Matrix const& m){
 // Imported tool tracks can have nonuniform scale. Keep the blade axis
 // and remove the shear before deriving local rotations.
 auto unit=[](pose::Vec v){return v*(1./std::sqrt(collision::dot(v,v)));};
 auto z=unit({m.m[2],m.m[6],m.m[10]});
 auto y=unit(collision::cross(z,{m.m[0],m.m[4],m.m[8]}));
 auto x=collision::cross(y,z);
 return retarget::rotation(pose::Matrix{{x.x,y.x,z.x,0,x.y,y.y,z.y,0,x.z,y.z,z.z,0,0,0,0,1}});
}
int main(int argc,char** argv){
 if(argc!=3)return 1;
 auto rigs=rig::load(argv[1]);
 auto lib=cache::load(argv[2]);
 std::string path,model;
 int count;
 while(std::cin>>path>>model>>count){
  auto src=std::find_if(rigs.begin(),rigs.end(),[&](auto& r){return r.name=="entity/"+model;});
  auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto& c){return c.name==path;});
  if(src==rigs.end()||clip==lib.clips.end())return 2;
  auto bound=rig::bind(*src,*clip);
  if(!bound){std::cerr<<"bind "<<path;return 3;}
  auto arms=stockpreview::rigidArms(*src,model=="enderman");
  if(model=="enderman"&&!arms)return 8;
  std::vector<ExportBone> bones;
  auto index=[&](std::string name){
   for(auto& j:src->joints)if(j.name==name)return int(j.sourceId);
   if(name!="-")throw std::runtime_error(path+" missing "+name);
   return -1;
  };
  for(int i=0;i<count;++i){
   std::string dest,name,parent;std::cin>>dest>>name>>parent;
   bones.push_back({dest,index(name),index(parent)});
  }
  double duration=0;
  for(auto const& t:bound->tracks)if(!t.empty())duration=std::max(duration,t.back().time);
  int frames=std::max(1,int(std::round(duration*60)));
  std::cout<<"clip "<<path<<" "<<duration<<" "<<frames<<"\n";
  rig::Sample sample;
  for(int i=0;i<=frames;++i){
   if(!rig::evaluate(*src,*bound,float(duration*i/frames),sample)||
      (arms&&!stockpreview::projectRigidArms(*arms,*src,sample))){std::cerr<<"pose "<<path;return 4;}
   auto lift=(sample.model[0].m[7]-src->joints[0].bind.m[7])*16.;
   if(path=="spider/jump_attack")
    std::cout<<"lift "<<i<<" "<<lift<<"\n";
   for(auto& b:bones){
    auto m=orientation(sample.skin[b.joint]);if(!m){std::cerr<<"rotation "<<path<<" "<<b.name<<" "<<i<<"\n";return 5;}
    if(b.parent>=0){
     auto parent=orientation(sample.skin[b.parent]);if(!parent)return 6;
     *m=pose::multiply(retarget::transposeRotation(*parent),*m);
    }
    // Same X reflection and Bedrock Euler convention as the player exporter.
    for(int k:{1,2,4,8})m->m[k]*=-1;
    if(model=="enderman"&&b.name=="body"){
     // Bedrock rotates around the neck. Translate the rotated torso so
     // its lower edge remains on the animated pelvis.
     auto hip=pose::transformPoint(*m,{0,-12,0});
     std::cout<<"pelvis "<<i<<" "<<hip.x<<" "<<lift-12-hip.y<<" "<<-hip.z<<"\n";
    }
    auto a=adapter::angles(*m);if(!a){std::cerr<<path<<b.name;return 7;}
    b.last=adapter::continuousAngles(*a,b.last);
    auto v=b.last*(180./std::numbers::pi);
    std::cout<<i<<" "<<b.name<<" "<<-v.x<<" "<<v.y<<" "<<-v.z<<"\n";
   }
  }
 }
}
