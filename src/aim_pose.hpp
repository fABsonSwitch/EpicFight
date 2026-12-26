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
// The right_arms_body mask leaves the opposite arm and pelvis on their
// own gait clock. The arms mask also keeps the moving chest.
enum class Overlay { none, upper, arms, rightBody };
inline Overlay overlay(std::string_view clip,bool aiming){
 if(clip=="animation.epicfight.combat.crossbow_reload")return Overlay::arms;
 if(clip=="animation.epicfight.living.eat_mainhand"||clip=="animation.epicfight.living.drink_mainhand")
  return Overlay::rightBody;
 // Keep the guard pose continuous as ground movement starts and stops.
 if(clip.starts_with("animation.epicfight.skill.guard_")&&
    clip.find("_hit")==clip.npos&&clip.find("_break")==clip.npos)return Overlay::upper;
 if(aiming||clip=="animation.epicfight.living.spyglass_mainhand"||
    clip=="animation.epicfight.living.shield_mainhand"||clip=="animation.epicfight.living.shield_offhand"||
    clip=="animation.epicfight.living.dig_mainhand")return Overlay::upper;
 return Overlay::none;
}
inline bool gaitJoint(Overlay mask,std::string_view name){
 if(mask==Overlay::none)return false;
 if(name=="body")return mask==Overlay::arms;
 if(name=="leftarm"||name=="leftforearm"||name=="leftelbow"||name=="leftitem")
  return mask==Overlay::rightBody;
 return name=="waist"||name.ends_with("leg")||name.ends_with("shin")||name.find("knee")!=name.npos;
}
enum class Motion : unsigned { ground=4, jump, fall, floating, swim, glide, hover, forward, backward, mount, sit };
// The seven ranged masks apply to ALL living motions. Only the
// crossbow reload uses the narrower arms mask.
inline bool rangedLayer(bool aiming,std::string_view clip){
 return aiming||clip=="animation.epicfight.combat.crossbow_reload";
}
inline Overlay itemMask(std::string_view clip,Motion motion,Overlay mask){
 if(clip=="animation.epicfight.living.dig_mainhand"&&(motion==Motion::swim||motion==Motion::glide))
  return Overlay::arms;
 if(clip=="animation.epicfight.living.spyglass_mainhand"&&motion==Motion::swim)return Overlay::rightBody;
 return mask;
}
struct Gaits {
 std::array<CameraClip,15> clips;
 bool load(std::istream& in){
  std::string name;
  if(!(in>>name)||name!="EF_GAIT_3")return false;
  decltype(clips) next;
  unsigned index=0;
  for(auto expected:{"walk","run","living.sneak","living.kneel","living.idle",
                     "living.jump","living.fall","living.float","living.swim","living.fly",
                     "living.creative_idle","living.creative_fly_forward","living.creative_fly_backward",
                     "living.mount","living.sit"}){
   auto& clip=next[index++];
   unsigned count;
   if(!(in>>name>>clip.length>>count)||name!=expected||!(clip.length>0&&clip.length<=9)||
      count!=1+std::lround(clip.length*60)||count<2)return false;
   for(auto part:{"waist","body","leftleg","rightleg","leftshin","rightshin","leftknee","rightknee",
                  "leftkneefront","rightkneefront","leftkneefrontpants","rightkneefrontpants",
                  "leftarm","leftforearm","leftelbow","leftitem"}){
    if(!(in>>name)||name!=part)return false;
    auto& keys=clip.joints[name];keys.resize(count);
    for(auto& frame:keys)for(auto& v:frame)
     if(!(in>>v)||!std::isfinite(v)||std::abs(v)>3600)return false;
   }
  }
  if(in>>name)return false;
  clips.swap(next);return true;
 }
};
struct GaitClock {
 unsigned index=4;
 double phase{};
 bool looping()const{return index!=static_cast<unsigned>(Motion::jump);}
 bool advance(double dt,float speed,bool crouch,bool sprint,Gaits const& gaits,Motion motion=Motion::ground){
  bool moving=speed>(index<3?.025f:.065f);
  unsigned next=crouch?(moving?2u:3u):moving?(sprint?1u:0u):4u;
  if(motion!=Motion::ground){
   next=static_cast<unsigned>(motion);
   moving=motion==Motion::swim;
  }
  bool changed=index!=next;
  if(changed&&(index>=3||next>=3))phase=0.;
  index=next;
  double period=gaits.clips[index].length;
  if(period>0&&dt>0&&dt<.25){
   phase+=dt*(moving?speed:1.)/period;
   phase=looping()?std::fmod(phase,1.):std::min(phase,1.);
  }
  return changed;
 }
};
// Preserve the world rotation of the aiming torso when replacing its parent
// with the locomotion root. Thighs inherit the walking root unchanged.
inline Data rebaseTorso(Data body,Data const& aim,Data const& gait){
 constexpr double rad=std::numbers::pi/180.;
 auto rotation=[](Data const& d){return adapter::euler({d[3]*rad,d[4]*rad,d[5]*rad});};
 auto delta=pose::multiply(retarget::transposeRotation(rotation(gait)),rotation(aim));
 if(auto a=adapter::angles(pose::multiply(delta,rotation(body)))){
  body[3]=float(a->x/rad);body[4]=float(a->y/rad);body[5]=float(a->z/rad);
 }
 return body;
}
// MAP_ARMS_CORRECTION operates on the Java clavicle before it is folded
// into the upper arm. Rotate about the shoulder, preserving its translated
// origin, then return to the local frame of the moving chest.
inline Data mapArm(Data arm,Data const& waist,Data const& chest,float pitch,bool right){
 if(!std::isfinite(pitch)||pitch>=50)return arm;
 constexpr double rad=std::numbers::pi/180.;
 auto angles=[](Data const& d){return pose::Vec{-d[3]*rad,d[4]*rad,-d[5]*rad};};
 auto parent=pose::multiply(adapter::euler(angles(waist)),adapter::euler(angles(chest)));
 double degrees=std::clamp(50.-pitch,0.,50.);
 auto world=adapter::euler({degrees*rad,0,0});
 auto turn=pose::multiply(retarget::transposeRotation(parent),pose::multiply(world,parent));
 auto input=angles(arm);
 auto out=adapter::angles(pose::multiply(turn,adapter::euler(input)));
 if(!out)return arm;
 auto a=adapter::continuousAngles(*out,input);
 // Biped Arm_L and Arm_R share bind Y = -0.305743 * 0.39386.
 constexpr double bindY=-.305743*.39386*16;
 double bindX=right?-6.:6.;
 auto translated=pose::transformPoint(turn,{arm[0]+bindX,arm[1]+bindY,arm[2]});
 double shift=degrees*16./500.;
 arm[0]=float(translated.x-bindX);arm[1]=float(translated.y-bindY+shift);arm[2]=float(translated.z-shift);
 arm[3]=float(-a.x/rad);arm[4]=float(a.y/rad);arm[5]=float(-a.z/rad);
 return arm;
}
// The trident mesh points along local +Y with a 95.274 degree bind.
// Solve the socket after gait, pitch and transition blending so the
// prongs face model -Z at level aim. Preserve the authored wrist origin.
inline Data tridentSocket(Data socket,std::array<Data,4> const& parents,float pitch){
 if(!std::isfinite(pitch))return socket;
 constexpr double rad=std::numbers::pi/180.;
 auto local=adapter::euler({(5.273887989483-std::clamp(double(pitch),-90.,90.))*rad,0,0});
 for(auto const& p:parents){
  auto parent=adapter::euler({-p[3]*rad,p[4]*rad,-p[5]*rad});
  local=pose::multiply(retarget::transposeRotation(parent),local);
 }
 if(auto a=adapter::angles(local)){
  socket[3]=float(-a->x/rad);socket[4]=float(a->y/rad);socket[5]=float(-a->z/rad);
 }
 return socket;
}
// A stride change restarts the leg transition while the same draw
// continues. Keep a separate outgoing socket and clock for that draw.
struct TridentLink {
 Data from{};
 jointlink::Arc arc;
 std::int64_t started{};
 double seconds{};
 void begin(Data const& outgoing,std::int64_t now,double duration){
  from=outgoing;started=now;seconds=duration;arc={};
 }
 Data apply(Data grip,std::array<Data,4> const& chain,float pitch,std::int64_t now){
  auto target=tridentSocket(grip,chain,pitch);
  if(seconds<=0||now-started>=seconds*1000.)return target;
  auto mixed=jointlink::interpolate(from,target,(now-started)/(seconds*1000.),arc);
  // The skeleton already blended the wrist translation and scale.
  for(int j=3;j<=5;++j)grip[j]=mixed[j];
  return grip;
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
