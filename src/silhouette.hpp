#pragma once
#include "outline.hpp"
#include <string>
#include <span>

namespace epic::outline {
// Render controller part_visibility patterns are evaluated in declaration order.
inline bool matchesPart(std::string_view pattern,std::string_view joint){
 size_t p=0,j=0,star=pattern.npos,back=0;
 auto fold=[](char c){return c>='A'&&c<='Z'?char(c+32):c;};
 while(j<joint.size()){
  if(p<pattern.size()&&pattern[p]=='*'){star=p++;back=j;}
  else if(p<pattern.size()&&fold(pattern[p])==fold(joint[j])){++p;++j;}
  else if(star!=pattern.npos){p=star+1;j=++back;}
  else return false;
 }
 while(p<pattern.size()&&pattern[p]=='*')++p;
 return p==pattern.size();
}
struct Cutout{
 int width{},height{};
 std::vector<unsigned char> bits;
 bool load(int w,int h,std::span<unsigned char const> rgba){
  if(w<=0||h<=0||w>4096||h>4096||rgba.size()<size_t(w)*h*4)return false;
  width=w;height=h;bits.resize(size_t(w)*h);
  for(size_t i=0;i<bits.size();++i)bits[i]=rgba[i*4+3]>=26;
  return true;
 }
 // Emit opaque rectangles in face space, merging equal runs on adjacent rows.
 // UVs may run backwards, or address a high resolution replacement texture.
 template<class Emit> bool trace(double u,double v,double du,double dv,Emit emit)const{
  if(!width||!height||!std::isfinite(u+v+du+dv)||std::abs(du)<1.e-7||std::abs(dv)<1.e-7||
     std::min(u,u+du)<-.001||std::min(v,v+dv)<-.001||std::max(u,u+du)>1.001||std::max(v,v+dv)>1.001)return false;
  int nx=std::clamp(int(std::round(std::abs(du)*width)),1,1024);
  int ny=std::clamp(int(std::round(std::abs(dv)*height)),1,1024);
  if(nx*ny>262144)return false;
  auto opaque=[&](int x,int y){
   int ix=std::clamp(int((u+du*(x+.5)/nx)*width),0,width-1);
   int iy=std::clamp(int((v+dv*(y+.5)/ny)*height),0,height-1);
   return bits[iy*width+ix]!=0;
  };
  struct Run{int begin,end,top;};
  std::vector<Run> prev,row;
  for(int y=0;y<=ny;++y){
   row.clear();
   if(y<ny)for(int x=0;x<nx;){
    if(!opaque(x,y)){++x;continue;}
    int l=x++;
    while(x<nx&&opaque(x,y))++x;
    row.push_back({l,x,y});
   }
   size_t k=0;
   for(auto old:prev){
    while(k<row.size()&&row[k].begin<old.begin)++k;
    if(k<row.size()&&row[k].begin==old.begin&&row[k].end==old.end)row[k].top=old.top;
    else emit(double(old.begin)/nx,double(old.top)/ny,double(old.end)/nx,double(y)/ny);
   }
   row.swap(prev);
  }
  return true;
 }
};
inline Vec turnCube(Vec point,Vec pivot,Vec rotation){
 auto v=point-pivot;
 auto turn=[](double& x,double& y,double angle){
  if(angle==0)return;
  auto c=std::cos(angle),s=std::sin(angle),a=x;
  x=a*c-y*s;y=a*s+y*c;
 };
 turn(v.y,v.z,rotation.x);turn(v.z,v.x,rotation.y);turn(v.x,v.y,rotation.z);
 return v+pivot;
}
// Converted meshes can store the cube pivot in a different frame. The
// baked part bounds are in joint space. Constrain translation only, keeping
// the rotated faces and their UVs intact, including zero-thickness planes.
inline Vec fitJoint(Corners const& points,Vec lo,Vec hi,Vec rotation={}){
 Vec low=points[0],high=points[0];
 for(auto p:points){
  low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
  high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
 }
 // Legacy quarter turns can store the pivot on the opposite side of
 // both transverse axes. Recover the common origin before clamping,
 // so layers such as a shell and belly retain their relative offsets.
 auto quarter=[](double angle){return std::abs(std::abs(angle)-std::numbers::pi/2)<1.e-5;};
 auto reversed=[](double a,double b,double start,double end){
  return (b<start||a>end)&&-b>=start-.001&&-a<=end+.001;
 };
 bool x=reversed(low.x,high.x,lo.x,hi.x),y=reversed(low.y,high.y,lo.y,hi.y),z=reversed(low.z,high.z,lo.z,hi.z);
 if(quarter(rotation.x)&&!rotation.y&&!rotation.z&&y&&z)return {0,-(low.y+high.y),-(low.z+high.z)};
 if(quarter(rotation.y)&&!rotation.x&&!rotation.z&&x&&z)return {-(low.x+high.x),0,-(low.z+high.z)};
 if(quarter(rotation.z)&&!rotation.x&&!rotation.y&&x&&y)return {-(low.x+high.x),-(low.y+high.y),0};
 auto fit=[](double a,double b,double start,double end){
  if(end<=start||b-a>end-start+.001)return 0.;
  return std::max(start-a,std::min(0.,end-b));
 };
 return {fit(low.x,high.x,lo.x,hi.x),fit(low.y,high.y,lo.y,hi.y),fit(low.z,high.z,lo.z,hi.z)};
}
// The engine stores face UVs in Down, Up, North, South, West, East order.
inline Corners faceRect(Corners const& box,unsigned face,unsigned turn,double u0,double v0,double u1,double v1){
 constexpr int basis[6][3]={{6,7,2},{0,1,4},{0,1,2},{5,4,7},{4,0,6},{1,5,3}};
 auto [a,b,c]=basis[face];
 Corners result;
 for(unsigned i=0;i<4;++i){
  double u=i&1?u1:u0,v=i&2?v1:v0;
  for(unsigned k=0;k<(turn&3);++k){double t=u;u=1-v;v=t;}
  result[i]=result[i+4]=box[a]+(box[b]-box[a])*u+(box[c]-box[a])*v;
 }
 return result;
}
}
