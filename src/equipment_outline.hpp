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
// geometry.player.armor1 has an inflated head and a second, larger hat.
// Only opaque armour texels contribute to Java's entity outline. The
// unarmoured head remains visible through gaps between these faces.
inline std::string_view armorAtlas(std::string_view id,std::string_view slot){
 if(!id.starts_with("minecraft:")||!id.ends_with(slot))return {};
 auto material=id.substr(10,id.size()-10-slot.size());
 if(material=="golden")return "gold";
 if(material=="chainmail")return "chain";
 if(material=="iron"||material=="diamond"||material=="netherite"||
    material=="copper"||material=="leather"||material=="turtle")return material;
 return {};
}
inline std::string_view helmetAtlas(std::string_view id){return armorAtlas(id,"_helmet");}
// Upper arm panels use the first six rows of the sleeve. Do not project
// transparent rows past the cuff. Test all four sides of the texture.
inline double panelCoverage(unsigned w,unsigned h,std::span<std::uint8_t const> rgba,
                            unsigned u,double start,double length){
 if(!w||w>2048||w%64||h<32*(w/64)||h>2048||rgba.size()!=4*w*h||
    u>48||!(start>=20&&length>0&&start+length<=32.001))return 1;
 auto scale=w/64;
 auto bottom=std::min(h,unsigned(std::ceil((start+length)*scale)));
 for(unsigned y=bottom;y>start*scale;--y)
  for(unsigned x=u*scale;x<(u+16)*scale;++x)
   if(rgba[((y-1)*w+x)*4+3])return std::min(1.,(double(y)/scale-start)/length);
 return 0;
}
inline double sleeveCoverage(unsigned w,unsigned h,std::span<std::uint8_t const> rgba){
 return panelCoverage(w,h,rgba,40,20,6);
}
template<class Emit>
void helmetFaces(unsigned w,unsigned h,std::span<std::uint8_t const> rgba,Emit emit){
 if(!w||w>2048||w%64||h<w/4||h>2048||rgba.size()!=4*w*h)return;
 unsigned scale=w/64;
 for(unsigned layer=0;layer<2;++layer){
  double radius=layer?5.5:5.;
  double top=-4-radius,bottom=-4+radius;
  auto face=[&](unsigned u,unsigned v,Vec base,Vec du,Vec dv){
   unsigned n=8*scale;
   auto pos=[&](unsigned x,unsigned y){
    return base+du*(2*radius*x/n)+dv*(2*radius*y/n);
   };
   for(unsigned y=0;y<n;++y){
    auto opaque=[&](unsigned x){
     auto offset=((v*scale+y)*w+(u+layer*32)*scale+x)*4;
     return rgba[offset+3]!=0;
    };
    for(unsigned x=0;x<n;){
     if(!opaque(x)){++x;continue;}
     unsigned start=x++;
     while(x<n&&opaque(x))++x;
     Corners box;
     for(unsigned i=0;i<8;++i)box[i]=pos(i&1?x:start,y+((i>>1)&1));
     emit(box);
    }
   }
  };
  face(8,0,{-radius,top,radius},{1,0,0},{0,0,-1});
  face(16,0,{-radius,bottom,-radius},{1,0,0},{0,0,1});
  face(0,8,{-radius,top,radius},{0,0,-1},{0,1,0});
  face(8,8,{-radius,top,-radius},{1,0,0},{0,1,0});
  face(16,8,{radius,top,-radius},{0,0,1},{0,1,0});
  face(24,8,{radius,top,radius},{-1,0,0},{0,1,0});
 }
}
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
