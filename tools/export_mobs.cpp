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
// Jointed humanoids use the Java mesh's own hinges. Each part follows one
// joint exactly. Its position keeps the pivot on the skinned mesh, so the
// waist, hips, shoulders and wrists stay attached in every pose.
struct Part{std::string name;int joint,parent;bool seam{},tool{};pose::Vec pivot{},last{};pose::Matrix mesh{};};
static pose::Vec turn(pose::Matrix const& m,pose::Vec v){return pose::transformPoint(m,v)-pose::transformPoint(m,{});}
static int exportJoints(rig::Rig const& src,rig::BoundClip const& bound,std::string const& path,std::vector<Part>& parts,double duration,int frames){
 rig::Sample sample;
 struct Frame{pose::Matrix rotation;pose::Vec pivot,place;double scale=1.;};
 bool const growing=path=="wither_skeleton/special_spawn";
 for(int i=0;i<=frames;++i){
  if(!rig::evaluate(src,bound,float(duration*i/frames),sample)){std::cerr<<"pose "<<path;return 4;}
  // The host moves the actor. Only the vertical root motion is visual.
  auto travel=pose::transformPoint(sample.model.front(),{})-pose::transformPoint(src.joints.front().bind,{});
  std::vector<std::optional<Frame>> frame(src.joints.size());
  for(auto& p:parts){
   auto const& joint=src.joints[p.joint];
   if(p.seam){
    // Java slides the outside of a bent hinge along the upper limb.
    if(joint.parent<0)return 6;
    // The minion starts at 1% scale with nested 1% joints. Use the
    // local key directly rather than invert that near-singular product.
    pose::Vec local{};
    if(growing){
     auto const& keys=bound.tracks[p.joint];
     auto transform=joint.bind;
     if(!keys.empty()){
      auto key=source::sample(keys,float(duration*i/frames));if(!key)return 6;
      auto m=source::sourceMatrix(*key);if(!m)return 6;
      transform=pose::multiply(transform,*m);
     }
     local=pose::transformPoint(transform,{});
    }else{
     auto inverse=source::inverseAffine(sample.model[joint.parent]);if(!inverse)return 6;
     local=pose::transformPoint(*inverse,pose::transformPoint(sample.model[p.joint],{}));
    }
    auto extension=(local.y-joint.bind.m[7])*16.;
    if(!std::isfinite(extension))return 6;
    std::cout<<"offset "<<i<<" "<<p.name<<" 0 "<<-std::clamp(extension,0.,3.)<<" 0\n"<<i<<" "<<p.name<<" 0 0 0\n";
    continue;
   }
   auto skin=pose::multiply(sample.skin[joint.sourceId],p.mesh);
   auto m=orientation(skin);
   auto const* parent=p.parent<0?nullptr:frame[p.parent]?&*frame[p.parent]:nullptr;
   if(p.parent>=0&&!parent){std::cerr<<"order "<<p.name;return 6;}
   // A tool scaled to nothing has no direction of its own.
   if(!m&&parent)m=parent->rotation;
   if(!m){std::cerr<<"rotation "<<path<<" "<<p.name<<" "<<i<<"\n";return 5;}
   // Held items sit on the Tool joint itself. Vanilla's socket is higher.
   Frame here{*m,p.pivot,p.tool?pose::transformPoint(sample.model[p.joint],{}):pose::transformPoint(skin,p.pivot)};
   if(growing){
    here.scale=std::hypot(skin.m[0],skin.m[4],skin.m[8]);
    if(!std::isfinite(here.scale)||here.scale<1.e-9)return 6;
    auto ratio=here.scale/(parent?parent->scale:1.);
    std::cout<<"scale "<<i<<" "<<p.name<<" "<<ratio<<" "<<ratio<<" "<<ratio<<"\n";
   }
   pose::Vec offset=here.place-p.pivot;
   auto local=*m;
   if(parent){
    auto back=retarget::transposeRotation(parent->rotation);
    offset=turn(back,here.place-parent->place)*(1./parent->scale)-(p.pivot-parent->pivot);
    local=pose::multiply(back,local);
   }else{offset.x-=travel.x;offset.z-=travel.z;}
   frame[p.joint]=here;
   for(int k:{1,2,4,8})local.m[k]*=-1;
   auto a=adapter::angles(local);if(!a||!collision::finite(offset)){std::cerr<<path<<p.name;return 7;}
   p.last=adapter::continuousAngles(*a,p.last);
   auto v=p.last*(180./std::numbers::pi);
   std::cout<<i<<" "<<p.name<<" "<<-v.x<<" "<<v.y<<" "<<-v.z<<"\n";
   std::cout<<"offset "<<i<<" "<<p.name<<" "<<-offset.x*16.<<" "<<offset.y*16.<<" "<<offset.z*16.<<"\n";
  }
 }
 return 0;
}
int main(int argc,char** argv){
 if(argc!=3)return 1;
 auto rigs=rig::load(argv[1]);
 auto lib=cache::load(argv[2]);
 std::string path,asset,model,mode;
 int count;
 while(std::cin>>path>>asset>>model>>mode>>count){
  auto src=std::find_if(rigs.begin(),rigs.end(),[&](auto& r){return r.name=="entity/"+model;});
  auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto& c){return c.name==asset;});
  if(src==rigs.end()||clip==lib.clips.end())return 2;
  auto bound=rig::bind(*src,*clip);
  if(!bound){std::cerr<<"bind "<<path;return 3;}
  if(mode!="trunk"&&mode!="joints"&&mode!="mesh")return 1;
  auto arms=stockpreview::rigidArms(*src,false);
  std::vector<ExportBone> bones;
  auto index=[&](std::string name){
   for(auto& j:src->joints)if(j.name==name)return int(j.sourceId);
   if(name!="-")throw std::runtime_error(path+" missing "+name);
   return -1;
  };
  std::vector<Part> parts;
  for(int i=0;i<count;++i){
   std::string dest,name,parent;std::cin>>dest>>name>>parent;
   if(mode=="trunk"){bones.push_back({dest,index(name),index(parent)});continue;}
   auto order=[&](std::string const& joint){
    auto it=std::find_if(src->joints.begin(),src->joints.end(),[&](auto& j){return j.name==joint;});
    if(it==src->joints.end()&&joint!="-")throw std::runtime_error(path+" missing "+joint);
    return joint=="-"?-1:int(it-src->joints.begin());
   };
   Part p{dest,order(name),order(parent)};
   p.tool=name.starts_with("Tool");
   p.seam=name.starts_with("Elbow")||name.starts_with("Knee");
   double x,y,z;if(!(std::cin>>x>>y>>z))return 1;
   // Geometry pixels to the source rig's blocks, mirrored on X.
   p.pivot={-x/16.,y/16.,z/16.};
   if(mode=="mesh")for(int k=0;k<12;++k)if(!(std::cin>>p.mesh.m[k]))return 1;
   parts.push_back(p);
  }
  double duration=0;
  for(auto const& t:bound->tracks)if(!t.empty())duration=std::max(duration,t.back().time);
  int frames=std::max(1,int(std::round(duration*60)));
  std::cout<<"clip "<<path<<" "<<duration<<" "<<frames<<"\n";
  if(mode=="joints"||mode=="mesh"){
   if(auto code=exportJoints(*src,*bound,path,parts,duration,frames))return code;
   continue;
  }
  rig::Sample sample;
  for(int i=0;i<=frames;++i){
   if(!rig::evaluate(*src,*bound,float(duration*i/frames),sample)||
      (arms&&!stockpreview::projectRigidArms(*arms,*src,sample,true))){std::cerr<<"pose "<<path;return 4;}
   for(auto& b:bones){
    auto m=orientation(sample.skin[b.joint]);if(!m){std::cerr<<"rotation "<<path<<" "<<b.name<<" "<<i<<"\n";return 5;}
    if(b.parent>=0){
     auto parent=orientation(sample.skin[b.parent]);if(!parent)return 6;
     *m=pose::multiply(retarget::transposeRotation(*parent),*m);
    }
    // Same X reflection and Bedrock Euler convention as the player exporter.
    for(int k:{1,2,4,8})m->m[k]*=-1;
    auto a=adapter::angles(*m);if(!a){std::cerr<<path<<b.name;return 7;}
    b.last=adapter::continuousAngles(*a,b.last);
    auto v=b.last*(180./std::numbers::pi);
    std::cout<<i<<" "<<b.name<<" "<<-v.x<<" "<<v.y<<" "<<-v.z<<"\n";
   }
  }
 }
}
