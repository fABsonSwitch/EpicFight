#pragma once
#include "joint_link.hpp"
#include <istream>
#include <string>
#include <unordered_map>
#include <vector>

namespace epic::aimpose {
using jointlink::Data;
using Curve=std::vector<Data>;
struct Selection {
 unsigned index{};
 double weight{};
};
inline Selection select(float pitch,bool first,bool lying){
 if(first)return {};
 if(lying)return {2,1.};
 if(!std::isfinite(pitch))return {};
 return {pitch>0?1u:0u,std::min(1.,std::abs(double(pitch))/90.)};
}
struct Clip {
 double length{};
 std::unordered_map<std::string,std::array<Curve,3>> joints;
 Data sample(Data forward,std::string const& joint,Selection choice,double clock)const{
  if(!choice.weight||choice.index>=3||!std::isfinite(clock)||!(length>0))return forward;
  auto row=joints.find(joint);
  if(row==joints.end())return forward;
  auto const& keys=row->second[choice.index];
  if(keys.empty())return forward;
  double frame=std::clamp(clock/length,0.,1.)*(keys.size()-1);
  auto i=std::min(std::size_t(frame),keys.size()-1);
  auto value=keys[i];
  if(i+1<keys.size())for(unsigned k=0;k<9;++k)
   value[k]=std::lerp(value[k],keys[i+1][k],float(frame-i));
  // The Java pose blends each joint independently from the forward
  // sample to the high or low sample at the same playback time.
  jointlink::Arc arc;
  return jointlink::interpolate(forward,value,choice.weight,arc);
 }
};
struct Library {
 std::unordered_map<std::string,Clip> clips;
 bool load(std::istream& input){
  decltype(clips) parsed;
  std::string header;
  if(!(input>>header)||header!="EF_AIM_1")return false;
  for(unsigned n=0;n<6;++n){
   std::string key;
   unsigned count;
   double seconds;
   if(!(input>>key>>seconds>>count)||!(seconds>0&&seconds<=1)||count<2||count>64||
      !key.starts_with("animation.epicfight.combat.")||!key.ends_with("_mid")||parsed.contains(key))return false;
   auto& clip=parsed[key];clip.length=seconds;
   for(unsigned j=0;j<20;++j){
    std::string name;
    if(!(input>>name)||name.size()>24||clip.joints.contains(name))return false;
    for(auto& curve:clip.joints[name]){
     curve.resize(count);
     for(auto& frame:curve)for(auto& v:frame)if(!(input>>v)||!std::isfinite(v)||std::abs(v)>3600)return false;
    }
   }
  }
  if(input>>header)return false;
  clips.swap(parsed);
  return true;
 }
};
}
