#pragma once
#include "collision.hpp"
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <numbers>
#include <string_view>

namespace epic::outline {
using collision::Vec;
using Corners=std::array<Vec,8>;
struct Point {double x{},y{};};
using Polygon=std::array<Point,8>;
// The camera needs an entity patch that allows outlines. Armour stands
// have no patch and EnderDragonPatch opts out. TargetIndicator is separate.
inline bool guideVisible(std::string_view type){
 return type!="minecraft:armor_stand"&&type!="minecraft:ender_dragon";
}
// The client reports actor scale 1 for wither skeletons. Their scaled
// bounds reflect the definition's 0.72 x 2.01 box. Use that ratio once,
// and only when both dimensions agree (e.g. no crouch or pose change).
inline double renderScale(std::string_view type,double current,double width,double height){
 if(type!="minecraft:wither_skeleton")return current;
 auto x=width/.72,y=height/2.01;
 if(!(x>0&&y>0&&std::isfinite(y)&&std::abs(x-y)<.002))return current;
 return y;
}
inline bool shieldPart(std::string_view name){
 return name=="shield"||name.starts_with("shield_")||name.ends_with("_shield")||
        name.starts_with("geometry.shield")||name.starts_with("geometry.item.shield");
}
// Bound EpicFight items are in item space until Bedrock attaches them.
// Projecting these cubes as actor bones places the weapon over the chest.
inline bool actorPart(std::string_view name,bool shield){
 return !name.starts_with("epicfight_grip")&&(shield||!shieldPart(name));
}
// Held attachables have their own hierarchy in item space. Armour and the
// body itself always include at least one of the wearer's main joints.
inline bool wearerJoint(std::string_view name){
 auto same=[&](std::string_view joint){
  return name.size()==joint.size()&&std::equal(name.begin(),name.end(),joint.begin(),[](char a,char b){
   return (a>='A'&&a<='Z'?char(a-'A'+'a'):a)==b;});
 };
 for(auto joint:{"head","body","body0","rightarm","rightleg","leftleg"})if(same(joint))return true;
 return false;
}
inline bool skeleton(std::string_view type){
 return type=="minecraft:wither_skeleton"||type=="minecraft:skeleton"||type=="minecraft:stray"||type=="minecraft:bogged";
}
struct Camera {
 Vec relativeFeet,forward,right,up;
 double scaleX{},scaleY{},yaw{},scale{1};

 // Bedrock bone matrices are relative to the model's 24-pixel origin.
 // Project the eight corners independently to preserve perspective.
 bool eyeSpace(Corners const& model,Corners& out,double lensX,double lensY)const{
  if(!(scale>0&&scaleX>0&&scaleY>0&&lensX>0&&lensY>0))return false;
  double angle=yaw*std::numbers::pi/180.,s=std::sin(angle),c=std::cos(angle);
  for(unsigned i=0;i<8;++i){
   auto p=model[i];
   Vec offset{c*p.x+s*p.z,24.-p.y,s*p.x-c*p.z};
   auto d=relativeFeet+offset*(scale/16.);
   auto depth=collision::dot(d,forward);
   if(!(depth>.05))return false;
   // The hand and world lenses share the same screen. Preserve distance
   // while mapping each point to the lens used to draw the trail.
   out[i]={collision::dot(d,right)*scaleX/lensX,collision::dot(d,up)*scaleY/lensY,depth};
   if(!collision::finite(out[i]))return false;
  }
  return true;
 }
 bool project(Corners const& model,Polygon& result)const{
  Corners eye;
  if(!eyeSpace(model,eye,scaleX,scaleY))return false;
  for(unsigned i=0;i<8;++i){
   auto x=eye[i].x*scaleX/eye[i].z,y=eye[i].y*scaleY/eye[i].z;
   if(!std::isfinite(x)||!std::isfinite(y)||std::abs(x)>100.||std::abs(y)>100.)return false;
   result[i]={.5+.5*x,.5-.5*y};
  }
  return true;
 }
};

// Keep nearby silhouettes separate from the target outline. A normal third
// person camera can be four blocks behind the player, so allow the reach of
// a long blade beyond that. Keep only the nearest visible actors.
struct Nearby {
 struct Entry {std::uint64_t id{};Camera camera{};double distance{};};
 std::array<Entry,4> entries{};
 void offer(std::uint64_t id,Camera const& camera){
  auto pos=camera.relativeFeet;
  auto distance=collision::dot(pos,pos);
  if(!id||!(distance<81.)||collision::dot(pos,camera.forward)<-1.)return;
  for(auto const& entry:entries)if(entry.id==id)return;
  Entry next{id,camera,distance};
  for(auto& entry:entries){
   if(!entry.id){entry=next;return;}
   if(next.distance<entry.distance||(next.distance==entry.distance&&next.id<entry.id))
    std::swap(next,entry);
  }
 }
};

// Build a mask of the union of all projected cuboids. Taking its outer
// edge only after the union avoids seams between overlapping limbs.
class Mask {
 static constexpr int maxWidth=1280,maxHeight=800;
 using Row=std::bitset<maxWidth>;
 std::array<Row,maxHeight+2> rows{};
 int width{},height{},top{},bottom{},left{},right{};
public:
 bool begin(int w,int h){
  for(int y=top;y<bottom;++y)rows[y+1].reset();
  width=std::clamp(w,0,maxWidth);height=std::clamp(h,0,maxHeight);
  top=height;bottom=0;left=width;right=0;
  return width&&height;
 }
 void add(Polygon const& shape){
  double lo=1.,hi=0.;
  for(auto p:shape){
   if(!std::isfinite(p.x)||!std::isfinite(p.y))return;
   lo=std::min(lo,p.y);hi=std::max(hi,p.y);
  }
  auto pixel=[](double n,int dim){return int(std::clamp(std::ceil(n*dim-.5),0.,double(dim)));};
  int first=pixel(lo,height),last=pixel(hi,height);
  for(int y=first;y<last;++y){
   double v=(y+.5)/height,x0=1.,x1=0.;
   for(unsigned i=0;i<8;++i)for(unsigned bit:{1u,2u,4u}){
    if(i&bit)continue;
    auto a=shape[i],b=shape[i|bit];
    if((a.y>v)==(b.y>v))continue;
    double x=std::lerp(a.x,b.x,(v-a.y)/(b.y-a.y));
    x0=std::min(x0,x);x1=std::max(x1,x);
   }
   int start=pixel(x0,width),end=pixel(x1,width);
   if(start>=end)continue;
   for(int x=start;x<end;++x)rows[y+1].set(x);
   left=std::min(left,start);right=std::max(right,end);
   top=std::min(top,y);bottom=std::max(bottom,y+1);
  }
 }
 template<class Draw> void edge(Draw draw)const{
  if(bottom<=top)return;
  // Combine identical runs on consecutive scanlines into a single UI call.
  struct Run{int a,b,start;};
  std::array<Run,maxWidth/2+1> a,b;
  auto* prev=a.data();auto* next=b.data();
  unsigned count=0;
  auto flush=[&](Run run,int y){
   draw(float(run.a)/width,float(run.start)/height,float(run.b)/width,float(y)/height);
  };
  for(int y=std::max(0,top-1);y<std::min(height,bottom+1);++y){
   auto const& center=rows[y+1];
   auto line=((center<<1)|(center>>1)|rows[y]|rows[y+2])&~center;
   unsigned index=0,size=0;
   int x=std::max(0,left-1),end=std::min(width,right+1);
   if(line.any())while(x<end){
    if(!line[x]){++x;continue;}
    int first=x++;
    while(x<end&&line[x])++x;
    while(index<count&&prev[index].a<first)flush(prev[index++],y);
    int start=y;
    if(index<count&&prev[index].a==first&&prev[index].b==x)start=prev[index++].start;
    next[size++]={first,x,start};
   }
   while(index<count)flush(prev[index++],y);
   std::swap(prev,next);count=size;
  }
  for(unsigned i=0;i<count;++i)flush(prev[i],std::min(height,bottom+1));
 }
};
}
