#pragma once
#include "joint_link.hpp"
#include <istream>
#include <string>
#include <unordered_map>
#include <vector>

namespace epic::aimpose {
using jointlink::Data;
using Curve=std::vector<Data>;
// Animation channels contain offsets, but BoneOrientation holds the full
// parent-relative position. Interpolate deltas and preserve the joint origin.
inline Data relativeTo(Data value,Data const& rest){
 for(unsigned i=0;i<3;++i)value[i]-=rest[i];
 return value;
}
inline Data onSkeleton(Data value,Data const& rest){
 for(unsigned i=0;i<3;++i)value[i]+=rest[i];
 return value;
}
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
// Java runs the POV player in seconds. A world animation may wrap
// several times during a single first-person breathing cycle.
struct CameraClock {
 double last{},elapsed{};
 void reset(double time){last=elapsed=time;}
 double advance(double time,double period){
  if(!std::isfinite(time)||time<0||!(period>0))return elapsed;
  double delta=time-last;
  if(delta < -period*.5)delta+=period;
  if(delta>0){
   elapsed+=delta;
   last=time;
  }
  return elapsed;
 }
};
inline Data cameraOrigin(Data value,std::string_view name){
 // FirstPersonRenderer lowers the ordinary body by 0.05 blocks.
 // Dedicated camera-space poses use standing eye height without it.
 if(name=="waist")value[1]+=.8f;
 return value;
}
struct CameraClip {
 double length{};
 std::unordered_map<std::string,Curve> joints;
 Data sample(Data fallback,std::string const& joint,double seconds,bool loop)const{
  auto it=joints.find(joint);
  if(it==joints.end()||it->second.empty()||!(length>0)||!std::isfinite(seconds))return fallback;
  auto const& keys=it->second;
  double phase=std::max(0.,seconds)/length;
  phase=loop?phase-std::floor(phase):std::min(1.,phase);
  double frame=phase*(keys.size()-1);
  auto i=std::min(std::size_t(frame),keys.size()-1);
  if(i+1==keys.size())return keys[i];
  jointlink::Arc arc;
  return jointlink::interpolate(keys[i],keys[i+1],frame-i,arc);
 }
};
struct CameraLibrary {
 std::unordered_map<std::string,CameraClip> clips;
 bool load(std::istream& in){
  decltype(clips) next;
  std::string name;
  if(!(in>>name)||name!="EF_RANGED_1")return false;
  for(auto expected:{"hold_crossbow","crossbow_reload","crossbow_aim","crossbow_shot","bow_aim","bow_shot"}){
   double length;unsigned count;
   if(!(in>>name>>length>>count)||name!=expected||!(length>0&&length<=6)||
      count!=1+std::lround(length*60)||count<2)return false;
   auto& clip=next[name];clip.length=length;
   for(auto bone:{"waist","body","leftarm","leftforearm","leftitem","leftelbow",
                  "rightarm","rightforearm","rightitem","rightelbow"}){
    if(!(in>>name)||name!=bone)return false;
    auto& keys=clip.joints[name];keys.resize(count);
    for(auto& frame:keys)for(auto& v:frame)
     if(!(in>>v)||!std::isfinite(v)||std::abs(v)>3600)return false;
   }
  }
  if(in>>name)return false;
  clips.swap(next);
  return true;
 }
 CameraClip const* find(std::string_view key)const{
  if(!key.starts_with("animation.epicfight."))return nullptr;
  key.remove_prefix(sizeof("animation.epicfight.")-1);
  if(key.starts_with("layer.crossbow.")||key=="living.hold_crossbow")key="hold_crossbow";
  else if(key.starts_with("combat.")){
   key.remove_prefix(7);
   for(std::string_view suffix:{"_mid","_up","_down","_lying"})
    if(key.ends_with(suffix)){key.remove_suffix(suffix.size());break;}
  }else return nullptr;
  auto it=clips.find(std::string(key));
  return it==clips.end()?nullptr:&it->second;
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
