#pragma once
#include "outline.hpp"
#include <istream>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <vector>

namespace epic::outline {
struct BoundPiece {
 std::string joint,texture;
 Vec base,x,y,z;
 Corners corners(double u0=0,double u1=1,double v0=0,double v1=1)const{
  Corners box;
  for(unsigned i=0;i<8;++i)
   box[i]=base+x*((i&1)?u1:u0)+y*((i&2)?v1:v0)+z*((i&4)?1.:0.);
  return box;
 }
 template<class Emit>
 void columns(unsigned w,unsigned h,std::span<std::uint8_t const> rgba,Emit emit)const{
  if(!w||!h||w>512||h>512||rgba.size()!=4*w*h)return;
  for(unsigned u=0;u<w;++u){
   auto opaque=[&](unsigned v){return rgba[(v*w+u)*4+3]>=128;};
   for(unsigned v=0;v<h;){
    if(!opaque(v)){++v;continue;}
    auto start=v++;
    while(v<h&&opaque(v))++v;
    emit(corners(double(u)/w,double(u+1)/w,1.-double(v)/h,1.-double(start)/h));
   }
  }
 }
};
struct EquipmentBounds {
 std::unordered_set<std::string> armor,hand;
 std::unordered_map<std::string,std::vector<BoundPiece>> pieces;
 bool load(std::istream& input){
  std::string key;
  if(!(input>>key)||key!="EF_OUTLINE_1")return false;
  unsigned count=0;
  while(input>>key){
   if(++count>16384||key.size()>80)return false;
   if(key=="hand"||key=="armor"){
    std::string type;
    if(!(input>>type)||type.size()>64)return false;
    (key=="hand"?hand:armor).insert(type);
    continue;
   }
   BoundPiece p;
   if(!(input>>p.joint>>p.texture)||p.joint.size()>32||p.texture.size()>64)return false;
   if(p.texture!="-"&&p.texture.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789")!=std::string::npos)return false;
   for(auto* v:{&p.base,&p.x,&p.y,&p.z})
    if(!(input>>v->x>>v->y>>v->z)||!collision::finite(*v)||collision::dot(*v,*v)>16384)return false;
   pieces[key].push_back(std::move(p));
  }
  return input.eof()&&!pieces.empty();
 }
};
}
