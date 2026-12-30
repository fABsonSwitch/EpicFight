#pragma once
#include "trail.hpp"
#include "world_sword.hpp"

namespace epic::trail {
// The deferred path can submit the item pass after the world projection
// is restored. Its 70 degree vertical field of view is independent of the
// world's FOV. Keep the live aspect ratio for ultrawide and windowed play.
inline std::array<double,2> handLens(double sx,double sy,double hx,double hy){
 if(hx>0&&hy>0&&std::abs(hx/hy-sx/sy)<.01&&std::abs(hy-sy)>.0001)return {hx,hy};
 auto scale=1./std::tan(35.*std::numbers::pi/180.);
 return {sx/sy*scale,scale};
}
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

// Record the difference between authored and rendered sockets. Keep
// each old edge at its own correction when the current pose changes.
class Attachment {
 std::vector<Edge> offsets;
public:
 void reset(){offsets.clear();}
 double track(Strip const& strip,double time,pose::Matrix const& joint,bool first,bool lifted=false){
  if(strip.keys.size()<2||!std::isfinite(time)||time<strip.keys.front().time-.05||
     time>strip.keys.back().time||strip.hand<0)return -1;
  auto const& path=strip.sockets.empty()?strip.keys:strip.sockets;
  if(path.size()<2)return -1;
  auto end=std::lower_bound(path.begin()+1,path.end(),time,
    [](Edge const& key,double t){return key.time<t;});
  auto begin=end-1;
  double t=std::clamp((time-begin->time)/(end->time-begin->time),0.,1.);
  auto delta=[&](Vec a,Vec b,Vec local){
   auto p=pose::transformPoint(joint,local);
   Vec point=first?Vec{p.x,24.-p.y+(lifted?-.8:.8),-p.z}:Vec{-p.x,24.-p.y,p.z};
   return point*(1./16.)-(a+(b-a)*t);
  };
  auto base=delta(begin->base,end->base,strip.localBase);
  auto tip=delta(begin->tip,end->tip,strip.localTip);
  auto gap=std::sqrt(std::max(collision::dot(base,base),collision::dot(tip,tip)));
  // Reject unrelated geometry passes and invalid or collapsed sockets.
  if(!collision::finite(base)||!collision::finite(tip))return -1;
  if(gap>.5||time<strip.keys.front().time)return gap;
  if(!offsets.empty()&&offsets.back().time>=time)offsets.pop_back();
  if(!offsets.empty()&&offsets.back().time>=time)reset();
  if(offsets.size()>=512)offsets.erase(offsets.begin(),offsets.begin()+128);
  offsets.push_back({time,base,tip});
  return gap;
 }
 Vec adjust(Vec original,double time,bool tip)const{
  if(offsets.empty()||time<offsets.front().time-.04||time>offsets.back().time+.04)return original;
  auto end=std::lower_bound(offsets.begin(),offsets.end(),time,[](Edge const& key,double t){return key.time<t;});
  auto value=[&](Edge const& e){return tip?e.tip:e.base;};
  if(end==offsets.end())return original+value(offsets.back());
  if(end==offsets.begin())return original+value(*end);
  auto begin=end-1;
  return original+value(*begin)+(value(*end)-value(*begin))*((time-begin->time)/(end->time-begin->time));
 }
};
using Triangle=std::array<Vertex,3>;
using Box=std::array<Vec,8>;
struct SkinBounds {
 struct Section {std::string name;Vec lo,hi;};
 std::array<Section,11> parts;
 bool load(std::istream& in){
  std::string tag;
  if(!(in>>tag)||tag!="EF_BODY_1")return false;
  for(auto& section:parts){
   auto& [name,a,b]=section;
   if(!(in>>name>>a.x>>a.y>>a.z>>b.x>>b.y>>b.z)||name.size()>24||
      !collision::finite(a)||!collision::finite(b)||a.x>=b.x||a.y>=b.y||a.z>=b.z||
      collision::dot(a,a)>256||collision::dot(b,b)>256)return false;
   for(auto const& other:parts){
    if(&other==&section)break;
    if(other.name==name)return false;
   }
  }
  return !(in>>tag);
 }
 static Box transform(Section const& s,pose::Matrix const& joint){
  Box result;
  for(unsigned i=0;i<8;++i)
   result[i]=pose::transformPoint(joint,{i&1?s.hi.x:s.lo.x,i&2?s.hi.y:s.lo.y,i&4?s.hi.z:s.lo.z});
  return result;
 }
};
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
