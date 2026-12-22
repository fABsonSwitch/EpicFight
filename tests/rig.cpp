#include "first_person.hpp"
#include "rig.hpp"
#include <cassert>
#include <iostream>
using namespace epic;
bool near(double a,double b){return std::abs(a-b)<1e-5;}
int main(int argc,char** argv){
 if(argc<2){std::array<std::byte,8> empty{};bool rejected=false;try{rig::decode(empty);}catch(std::runtime_error const&){rejected=true;}assert(rejected);return 0;}
 auto rigs=rig::load(argv[1]);
 if(argc==3){
  assert(rigs.size()==14);std::size_t total=0;for(auto const& r:rigs)total+=r.joints.size();assert(total==250);
  auto lib=cache::load(argv[2]);auto b=std::find_if(rigs.begin(),rigs.end(),[](auto const& r){return r.name=="entity/biped";});assert(b!=rigs.end());
  auto tool=std::find_if(b->joints.begin(),b->joints.end(),[](auto const& j){return j.name=="Tool_R";});assert(tool!=b->joints.end());
  for(auto const& phase:std::array<std::string_view,4>{"biped/combat/sword_auto1","biped/combat/sword_auto2","biped/combat/sword_auto3","biped/combat/sword_dash"}){
   auto c=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& x){return x.name==phase;});assert(c!=lib.clips.end());auto bound=rig::bind(*b,*c);assert(bound);
   rig::Sample sample;for(unsigned frame=0;frame<=12;++frame)assert(rig::evaluate(*b,*bound,frame/20.f,sample));
   for(unsigned tick=0;tick<=144;++tick){
    auto t=tick/240.f;assert(rig::evaluate(*b,*bound,t,sample));
    auto view=firstperson::project(sample.model[tool-b->joints.begin()],t,.6);
    assert(view&&std::abs(view->x)<=.681&&std::abs(view->roll)<=93.01);
    if(!tick||tick==144)assert(view->x==0&&view->yaw==0);
   }
   std::cout<<phase<<" sampled with "<<b->joints.size()<<" source joints\n";
  }
  return 0;
 }
 assert(rigs.size()==1);auto const& r=rigs[0];assert(r.joints.size()==3&&r.joints[1].sourceId==2&&r.joints[2].sourceId==1);
 cache::Clip c;rig::Sample s;auto bound=rig::bind(r,c);assert(bound&&rig::evaluate(r,*bound,0,s));
 assert(near(s.model[2].m[3],3));for(unsigned i=0;i<3;++i){for(unsigned j=0;j<16;++j)assert(near(s.skin[i].m[j],pose::Matrix{}.m[j]));}
 cache::Track track;track.name="Arm_R";cache::Key key;key.encoding=cache::Encoding::trs;key.values={1,0,0,1,0,0,0,1,1,1};track.keys.push_back(key);c.tracks.push_back(track);
 bound=rig::bind(r,c);assert(bound&&rig::evaluate(r,*bound,0,s));assert(near(s.model[2].m[3],4));assert(near(s.skin[1].m[3],1));
 c.tracks[0].name="unknown";assert(!rig::bind(r,c));
}
