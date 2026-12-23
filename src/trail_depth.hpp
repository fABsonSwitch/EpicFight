#pragma once
#include "trail.hpp"
#include "world_sword.hpp"

namespace epic::trail {
// Keep old samples fixed in world space as the attacker translates and turns.
class Travel {
 struct Frame {double time;worldsword::ActorPose pose;};
 std::vector<Frame> frames;
public:
 void reset(){frames.clear();}
 void push(double time,worldsword::ActorPose pose){
  if(!std::isfinite(time)||!worldsword::modelToWorld(pose))return;
  if(!frames.empty()){
   if(time<frames.back().time||!worldsword::interpolate(frames.back().pose,pose,.5,true))reset();
   else if(time<=frames.back().time+.0001){frames.back()={time,pose};return;}
  }
  if(frames.size()>=512)frames.erase(frames.begin(),frames.begin()+128);
  frames.push_back({time,pose});
 }
 worldsword::ActorPose at(double t,worldsword::ActorPose fallback)const{
  if(frames.empty())return fallback;
  auto b=std::lower_bound(frames.begin(),frames.end(),t,[](auto const& f,double t){return f.time<t;});
  if(b==frames.end())return frames.back().pose;
  if(b==frames.begin())return b->pose;
  auto a=b-1;
  return worldsword::interpolate(a->pose,b->pose,(t-a->time)/(b->time-a->time),true).value_or(fallback);
 }
};

using Triangle=std::array<Vertex,3>;
using Box=std::array<Vec,8>;
// In eye space a solid cuboid hides the volume behind its visible faces
// and inside the planes from the eye through each silhouette edge.
struct Shadow {
 struct Plane {
  Vec n;
  double offset;
  double distance(Vec p)const{return collision::dot(n,p)+offset;}
 };
 std::array<Plane,18> planes{};
 int count{};
 bool create(Box const& box){
  using collision::cross;
  using collision::dot;
  count=0;
  auto center=(box[0]+box[7])*.5;
  for(auto p:box)if(!collision::finite(p)||p.z<=.05)return false;
  bool front[3][2]{};
  for(int i=0;i<3;++i)for(int side=0;side<2;++side){
   int k=side<<i;
   auto a=box[k];
   auto n=cross(box[k|(1<<((i+1)%3))]-a,box[k|(1<<((i+2)%3))]-a);
   if(dot(n,n)<1.e-14)return false;
   if(dot(n,center-a)<0)n=n*(-1.);
   if(dot(n,a)>1.e-9){
    front[i][side]=true;
    planes[count++]={n,-dot(n,a)};
   }
  }
  if(!count)return false;
  for(int i=0;i<3;++i)for(int k=0;k<8;++k){
   if(k&(1<<i))continue;
   int j=(i+1)%3,l=(i+2)%3;
   if(front[j][(k>>j)&1]==front[l][(k>>l)&1])continue;
   auto n=cross(box[k],box[k|(1<<i)]);
   if(dot(n,center)<0)n=n*(-1.);
   planes[count++]={n,0};
  }
  return true;
 }
 // Split along each plane, keeping the outside pieces. The final
 // interior polygon is the only portion hidden by the body.
 void subtract(Triangle const& tri,std::vector<Triangle>& result)const{
  for(int i=0;i<count;++i){
   auto p=planes[i];
   if(p.distance(tri[0].p)<0&&p.distance(tri[1].p)<0&&p.distance(tri[2].p)<0){
    result.push_back(tri);return;
   }
  }
  std::array<Vertex,24> poly{},inside{},outside{};
  std::copy(tri.begin(),tri.end(),poly.begin());
  int size=3;
  for(int i=0;i<count&&size>=3;++i){
   int ni=0,no=0;
   auto p=planes[i];
   auto a=poly[size-1];
   auto da=p.distance(a.p);
   for(int j=0;j<size;++j){
    auto b=poly[j];
    auto db=p.distance(b.p);
    if((da<0)!=(db<0))inside[ni++]=outside[no++]=mix(a,b,da/(da-db));
    if(db<0)outside[no++]=b;
    else inside[ni++]=b;
    a=b;da=db;
   }
   for(int j=2;j<no;++j)result.push_back({outside[0],outside[j-1],outside[j]});
   size=ni;
   std::copy_n(inside.begin(),size,poly.begin());
  }
 }
};
}
