#pragma once
#include "trail_depth.hpp"

namespace epic::trail {
// First-person joints are in Bedrock model pixels. The hand draw has its
// own model and view matrices, including player scale and view bob.
struct HandSpace {
 pose::Matrix modelView;
 bool lifted{};
 template<class M> static std::optional<HandSpace> read(M const& projection,M const& view,M const& model){
  for(int i=0;i<4;++i)for(int j=0;j<4;++j)if(!std::isfinite(projection[i][j]))return {};
  if(!(projection[0][0]>.1&&projection[0][0]<10&&projection[1][1]>.1&&projection[1][1]<10&&
       std::abs(projection[2][3]+1.)<1.e-4&&std::abs(projection[3][3])<1.e-4&&
       std::abs(projection[0][3])+std::abs(projection[1][3])<1.e-4&&
       std::abs(projection[0][1])+std::abs(projection[1][0])<1.e-4&&
       std::abs(projection[3][0])+std::abs(projection[3][1])<1.e-4&&
       std::abs(projection[2][0])+std::abs(projection[2][1])<1.e-4))return {};
  auto matrix=[](M const& m){
   pose::Matrix out;
   for(int i=0;i<4;++i)for(int j=0;j<4;++j)out.m[i*4+j]=m[j][i];
   return out;
  };
  HandSpace result{pose::multiply(matrix(view),matrix(model))};
  auto const& m=result.modelView.m;
  for(auto x:m)if(!std::isfinite(x))return {};
  if(m[12]!=0||m[13]!=0||m[14]!=0||m[15]!=1)return {};
  // Exclude the world, equipment-only, flipped and off-center passes.
  auto x=Vec{m[0],m[4],m[8]},y=Vec{m[1],m[5],m[9]},z=Vec{m[2],m[6],m[10]};
  if(x.x<.7||y.y>-.7||z.z>-.7||std::abs(m[3])>.45||std::abs(m[7])>.65||std::abs(m[11])>.45)return {};
  auto scale=collision::dot(x,x);
  if(scale<.55||scale>1.6||std::abs(collision::dot(y,y)-scale)>.005||
     std::abs(collision::dot(z,z)-scale)>.005||std::abs(collision::dot(x,y))>.005||
     std::abs(collision::dot(x,z))>.005||std::abs(collision::dot(y,z))>.005)return {};
  return result;
 }
 Vec camera(Vec point)const{
  auto p=pose::transformPoint(modelView,point);
  return {p.x,p.y,-p.z};
 }
 Vec authored(Vec p)const{
  // Invert the source conversion in Attachment::track. The view basis
  // adds 0.8 pixel. Paired basic swings lift the waist by 1.6 pixels.
  return camera({p.x,(24.+(lifted?-.8:.8))/16.-p.y,-p.z});
 }
};


// Java renders the hand in RenderHandEvent after world particles. Here the
// trail is a HUD mesh. Subtract only the guaranteed opaque blade interior,
// leaving the guard, stair-step outline and all other items alone.
inline std::optional<Shadow> bladeMask(weapons::Family family,HandSpace const& space,
                                     pose::Matrix const& joint,double width,double height,double sx,double sy){
 bool heavy=family==weapons::Family::GREATSWORD;
 if(!heavy&&family!=weapons::Family::SWORD)return {};
 // Coordinates in each exported sprite, measured up from its lower left.
 // The solid diagonal narrows at the square-cut tip. Extrude both faces,
 // so a nearly edge-on blade still protects its one-texel thickness.
 double start=heavy?11.5:6.,end=heavy?31.96:15.96,side=heavy?1.45:.96;
 double grip=heavy?7.:3.5,pixel=heavy?1.:.85;
 // efBlade_* relative to rightItem in the paired player rig, in model pixels.
 Vec pivot=heavy?Vec{0,.055341,-.599529}:Vec{0,-1.364037,-.881925};
 double angle=(heavy?50.273888:60.273888)*std::numbers::pi/180.;
 auto c=std::cos(angle),s=std::sin(angle);
 std::array<Vec,10> corners;
 unsigned n=0;
 for(double face:{-.48,.48}){
  for(auto [u,v]:std::array<std::array<double,2>,5>{{
     {start+side,start-side},{end,end-2*side},{end,end},{end-2*side,end},{start-side,start+side}}}){
   double x=u-grip,y=v-grip;
   Vec local=pivot+Vec{face,-c*x+s*y,-s*x-c*y}*pixel;
   auto p=space.camera(pose::transformPoint(joint,local)*(1./16.));
   if(!collision::finite(p))return {};
   corners[n++]=p;
  }
 }
 // A swinging tip can cross the camera while the guard is still visible.
 // Clip the two pentagons and their five joining edges at the same near
 // plane as the ribbon. Only the in-front endpoint emits an intersection.
 constexpr double nearPlane=.05;
 std::array<Vec,25> pts;
 int count=0;
 auto project=[&](Vec p){
  auto& v=pts[count++];
  v={.5*width*(1.+p.x*sx/p.z),.5*height*(1.-p.y*sy/p.z),0};
  return collision::finite(v);
 };
 for(int i=0;i<10;++i){
  auto p=corners[i];
  if(p.z<nearPlane)continue;
  if(!project(p))return {};
  if(p.z==nearPlane)continue;
  for(int j:{i%5==0?i+4:i-1,i%5==4?i-4:i+1,i<5?i+5:i-5}){
   auto q=corners[j];
   if(q.z>=nearPlane)continue;
   auto hit=p+(q-p)*((nearPlane-p.z)/(q.z-p.z));
   hit.z=nearPlane;
   if(!project(hit))return {};
  }
 }
 if(count<3)return {};
 // Compute the silhouette after projection. Clipping directly in HUD
 // coordinates preserves the original affine UV and colour interpolation.
 std::sort(pts.begin(),pts.begin()+count,[](Vec a,Vec b){return a.x==b.x?a.y<b.y:a.x<b.x;});
 std::array<Vec,50> hull;
 int k=0;
 auto add=[&](Vec p,int base){
  while(k>=base&&collision::cross(hull[k-1]-hull[k-2],p-hull[k-2]).z<=1.e-8)--k;
  hull[k++]=p;
 };
 for(int i=0;i<count;++i)add(pts[i],2);
 int lower=k;
 for(int i=count-2;i>=0;--i)add(pts[i],lower+1);
 if(k<4||k>11)return {};
 Shadow out;
 for(int i=0;i<k-1;++i){
  Vec a=hull[i],d=hull[i+1]-a;
  Vec normal{-d.y,d.x,0};
  out.planes[out.count++]={normal,-collision::dot(normal,a)};
 }
 return out;
}

inline void protectBlade(std::vector<Vertex>& vertices,Shadow const& mask){
 if(vertices.empty()||vertices.size()%3||mask.count<3||mask.count>10)return;
 static thread_local std::vector<Triangle> cut;
 cut.clear();
 for(size_t i=0;i<vertices.size();i+=3){
  mask.subtract({vertices[i],vertices[i+1],vertices[i+2]},cut);
  if(cut.size()>4096)return;
 }
 vertices.clear();
 for(auto const& tri:cut)vertices.insert(vertices.end(),tri.begin(),tri.end());
}


// Keep the sampled leading edge at the wrist. Older particle knots use
// their own measured hand frame through fade, interruption and recovery.
class HandTrail {
 struct Sample {HandSpace space;Edge edge,error;};
 std::vector<Sample> samples;
 // The spline can swing past a weapon mid-tick. Compare to the same
 // high-rate joint path as Attachment, including fast katana draws.
 static std::optional<Edge> socket(Strip const& strip,double time){
  auto const& path=strip.sockets.empty()?strip.keys:strip.sockets;
  if(path.size()<2||!std::isfinite(time))return {};
  auto b=std::lower_bound(path.begin()+1,path.end(),time,
    [](Edge const& e,double t){return e.time<t;});
  if(b==path.end())b=path.end()-1;
  auto a=b-1;
  auto span=b->time-a->time;
  if(!(span>0))return {};
  auto u=std::clamp((time-a->time)/span,0.,1.);
  return Edge{time,a->base+(b->base-a->base)*u,a->tip+(b->tip-a->tip)*u};
 }
public:
 bool empty()const{return samples.empty();}
 bool push(Strip const& strip,double time,HandSpace const& space,pose::Matrix const& joint,double gap){
  if(strip.hand<0||strip.hand>1||strip.keys.size()<2||!(gap>=0&&gap<=.5)||
     !(time>=strip.keys.front().time&&time<=strip.keys.back().time))return false;
  auto anchor=socket(strip,time);
  if(!anchor)return false;
  auto measured=[&](Vec local){return space.camera(pose::transformPoint(joint,local)*(1./16.));};
  Edge edge{time,measured(strip.localBase),measured(strip.localTip)};
  Edge error{time,edge.base-space.authored(anchor->base),edge.tip-space.authored(anchor->tip)};
  if(!collision::finite(error.base)||!collision::finite(error.tip)||
     collision::dot(error.base,error.base)>.64||collision::dot(error.tip,error.tip)>.64)return false;
  if(!samples.empty()&&time<samples.back().edge.time)samples.clear();
  if(!samples.empty()&&time==samples.back().edge.time)samples.pop_back();
  if(samples.size()>=512)samples.erase(samples.begin(),samples.begin()+128);
  samples.push_back({space,edge,error});
  return true;
 }
 std::optional<Edge> lead(double time)const{
  if(empty()||std::abs(samples.back().edge.time-time)>1.e-6)return {};
  return samples.back().edge;
 }
 Vec at(Strip const& strip,Vec point,double time,bool tip)const{
  if(empty())return {point.x,point.y-1.67,-point.z};
  auto b=std::lower_bound(samples.begin(),samples.end(),time,
    [](Sample const& sample,double t){return sample.edge.time<t;});
  auto anchor=socket(strip,time);
  auto value=[&](Sample const& sample){
   auto p=sample.space.authored(point);
   if(!anchor)return p;
   // Retain the authored spline outside the measured contact interval.
   auto weight=std::clamp(1.-std::abs(sample.edge.time-time)/.05,0.,1.);
   auto wrist=sample.space.authored(tip?anchor->tip:anchor->base)+(tip?sample.error.tip:sample.error.base);
   return p+(wrist-p)*weight;
  };
  if(b==samples.end())return value(samples.back());
  if(b==samples.begin())return value(*b);
  auto a=b-1;
  auto t=(time-a->edge.time)/(b->edge.time-a->edge.time);
  auto prior=value(*a);
  return prior+(value(*b)-prior)*t;
 }
};
}
