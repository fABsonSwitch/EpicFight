#pragma once
#include "collision.hpp"
#include <algorithm>
#include <vector>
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
 // The client entity applies this after Actor::mScale.
 if(type=="minecraft:vindicator")return current*.9375;
 if(type!="minecraft:wither_skeleton")return current;
 auto x=width/.72,y=height/2.01;
 if(!(x>0&&y>0&&std::isfinite(y)&&std::abs(x-y)<.002))return current;
 return y;
}
struct ArmVisibility {
 bool separate{true},item{true},folded{true};
 bool accepts(std::string_view bone)const{
  if(bone=="arms")return folded;
  if(bone=="rightarm"||bone=="leftarm"||bone=="rightforearm"||bone=="leftforearm"||
     bone=="rightelbow"||bone=="leftelbow")return separate;
  return true;
 }
};
// Keep the outline in step with the visibility expressions in mob_rig.
inline ArmVisibility arms(std::string_view type,bool animated,bool angry,bool casting,bool celebrating){
 bool axe=type=="minecraft:vindicator",spell=type=="minecraft:evocation_illager"||type=="minecraft:evoker";
 if(!axe&&!spell&&type!="minecraft:witch")return {};
 bool free=animated||(axe&&(angry||celebrating))||(spell&&(casting||celebrating));
 return {free,!axe||animated||angry,!free};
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

// Build a mask of the union of all projected cuboids. Taking its
// edge only after the union avoids seams between overlapping limbs.
class Mask {
 std::vector<std::vector<unsigned char>> rows;
 int width{},height{},top{},bottom{},left{},right{};
public:
 bool begin(int w,int h){
  if(w<=0||h<=0||w>16384||h>16384||std::int64_t(w)*h>67108864)return false;
  if(width!=w||height!=h){
   rows.resize(h);
   for(auto& line:rows)line.assign(w,0);
  }else for(int y=top;y<bottom;++y)std::fill(rows[y].begin()+left,rows[y].begin()+right,0);
  width=w;height=h;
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
   std::fill(rows[y].begin()+start,rows[y].begin()+end,1);
   left=std::min(left,start);right=std::max(right,end);
   top=std::min(top,y);bottom=std::max(bottom,y+1);
  }
 }
 // Java evaluates alpha differences on both sides of the silhouette.
 // The two linear-filtered blur passes each cover five physical pixels.
 // RGB is averaged, while opacity accumulates half the edge samples.
 struct Shade {int red{},alpha{};};
 struct Span {int x,y,end;Shade shade;};
 template<class Draw> void edge(Draw draw){
  if(bottom<=top)return;
  int x0=std::max(0,left-3),x1=std::min(width,right+3);
  int y0=std::max(0,top-3),y1=std::min(height,bottom+3);
  int length=x1-x0;
  // Five horizontal results suffice for the vertical pass. Work only
  // within the bounding rectangle of this target, even on an ultrawide.
  scratch.resize(5*length);
  for(int row=y0-2;row<y1+2;++row){
   int y=std::clamp(row,0,height-1);
   auto& up=rows[std::max(0,y-1)];
   auto& mid=rows[y];
   auto& down=rows[std::min(height-1,y+1)];
   auto sample=[&](int x){
    x=std::clamp(x,0,width-1);
    int n=mid[x]+up[x]+down[x]+mid[std::max(0,x-1)]+mid[std::min(width-1,x+1)];
    return Shade{n,int(n!=0&&n!=5)};
   };
   Shade taps[5]{},sum{};
   auto* line=scratch.data()+((row-y0+2)%5)*length;
   for(int x=x0-2;x<x1+2;++x){
    auto& old=taps[(x-x0+2)%5];
    auto now=sample(x);
    sum.red+=now.red-old.red;sum.alpha+=now.alpha-old.alpha;
    old=now;
    if(x>=x0+2)line[x-x0-2]={sum.red,std::min(2,sum.alpha)};
   }
   if(row<y0+2)continue;
   Span run{x0,row-2,x0,{}};
   for(int x=x0;x<x1;++x){
    Shade s{};
    for(int j=0;j<5;++j){
     auto tap=scratch[j*length+x-x0];
     s.red+=tap.red;s.alpha+=tap.alpha;
    }
    s.alpha=std::min(4,s.alpha);
    if(s.alpha!=run.shade.alpha||s.red!=run.shade.red){
     if(run.shade.alpha)draw(run);
     run={x,row-2,x,s};
    }
    ++run.end;
   }
   if(run.shade.alpha)draw(run);
  }
 }
private:
 std::vector<Shade> scratch;
};
}
