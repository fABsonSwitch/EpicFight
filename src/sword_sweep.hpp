#pragma once
#include "rig.hpp"
#include "weapons.hpp"
#include "sword_reference.hpp"
#include <array>
#include <optional>
namespace epic::sweep {
struct Samples{
 std::array<collision::OBB,128> boxes{};
 unsigned count{};
 std::span<const collision::OBB> view()const{return {boxes.data(),count};}
};
// Animations.java overrides the equipped item collider for a few attacks.
inline std::string_view socket(std::string_view path,double time){
 if(path=="biped/combat/fist_auto1"||path=="biped/combat/fist_auto3"||
    path=="biped/combat/sword_dual_auto2"||path=="biped/combat/dagger_dual_auto2"||
    (path=="biped/combat/dagger_dual_auto4"&&time<.2))return "Tool_L";
 if(path=="biped/skill/dancing_edge"&&time>=.4&&time<.5)return "Tool_L";
 if(path.starts_with("biped/skill/blade_rush_")||path.starts_with("biped/skill/tsunami"))return "Root";
 if(path=="biped/skill/relentless_combo"||path=="biped/skill/steel_whirlwind")return "Root";
 if((path=="biped/combat/mob_sword_dual1"||path=="biped/combat/mob_sword_dual2")&&time<.55)return "Tool_L";
 if(path=="biped/combat/mob_dagger_twohand1"&&time>=.29999&&time<.5)return "Tool_L";
 if(path=="wither/rush"||path=="dragon/attack4")return "Root";
 if(path=="wither/swirl"||path=="wither/backflip")return "Torso";
 if(path.starts_with("dragon/attack"))return path=="dragon/attack3"?"Leg_Front_L3":"Leg_Front_R3";
 if(path=="iron_golem/attack1"||path=="hoglin/attack")return "Head";
 if(path.starts_with("iron_golem/"))return path=="iron_golem/attack3"?"RA4":"LA4";
 if(path.starts_with("spider/")||path.starts_with("ravager/"))return "Head";
 if(path=="vex/charge")return "Root";
 if(path.starts_with("enderman/")&&path!="enderman/grasp")
  return path=="enderman/rush_kick"||(path=="enderman/kick_twice"&&time>=.6)?"Leg_L":"Leg_R";
 if(path=="zombie/attack2")return "Tool_L";
 if(path=="zombie/attack3")return "Head";
 if(path=="biped/skill/revelation_normal")return "Leg_R";
 if(path=="biped/skill/revelation_twohand")return "Root";
 if(path=="biped/combat/fist_dash")return "Shoulder_R";
 if(path.ends_with("_dual_airslash"))return "Torso";
 if(path.starts_with("biped/skill/battojutsu")||path=="biped/combat/uchigatana_sheath_auto"||path=="biped/combat/uchigatana_sheath_dash")return "Root";
 return "Tool_R";
}
inline bool paired(std::string_view path){
 return path=="biped/combat/sword_dual_auto3"||path.ends_with("_dual_dash");
}
// Transform the original OBB through an orthogonal affine socket. Preserve
// column scales and local collider offset. Reject sheared or singular inputs
// rather than approximating them as a larger hitbox.
inline std::optional<collision::OBB> box(pose::Matrix const& m,bool sourceRepair=false,weapons::Family family=weapons::Family::SWORD,
 std::string_view path={},bool finalSample=false){
 if(!source::affine(m))return {};
 collision::OBB out{};
 auto half=collision::swordHalf,offset=collision::swordOffset;
 using F=weapons::Family;
 // Animations assigns these presets even when a different weapon triggers the skill.
 if(path=="biped/skill/greatsword_slam")family=F::GREATSWORD;
 if(path=="biped/skill/sharp_stab")family=F::LONGSWORD;
 switch(family){
 case F::GREATSWORD:half={.3,.5,1};offset.z=-1.2;break;
 case F::TRIDENT:case F::SPEAR:half={.6,.6,1};offset.z=-1;break;
 case F::DAGGER:half.z=.6;offset.z=-.1;break;
 case F::FIST:half.z=.4;offset.z=0;break;
 case F::LONGSWORD:half={.2,.4,.85};offset.z=-.85;break;
 case F::TACHI:half={.2,.4,1.05};offset.z=-1.05;break;
 case F::UCHIGATANA:offset.z=-.7;break;
 case F::AXE:case F::HOE:case F::PICKAXE:case F::SHOVEL:half.z=.55;offset.z=-.25;break;
 default:break;
 }
 if(path=="biped/combat/sword_dual_airslash"){half={.8,.4,1};offset={0,.5,-.5};}
 if(path=="biped/combat/dagger_dual_airslash"){half={.8,.4,.75};offset={0,.5,-.5};}
 if(path=="biped/combat/uchigatana_sheath_auto"||path=="biped/skill/battojutsu"){half={3,.4,1.5};offset={0,1.2,-1};}
 if(path=="biped/combat/uchigatana_sheath_dash"||path=="biped/skill/battojutsu_dash"){half={finalSample?1.5:.7,.7,1};offset={0,1,-1};}
 if(path=="biped/skill/steel_whirlwind"){half={1.8,.6,1.5};offset={0,1,-.5};}
 if(path.starts_with("biped/skill/blade_rush_")||path.starts_with("biped/skill/tsunami")){half={.8,.5,1};offset={0,1,-.6};}
 if(path.starts_with("zombie/attack")){half={.4,.4,.4};offset={0,0,path=="zombie/attack3"?-.3:0.};}
 if(path=="biped/skill/revelation_normal"){half={.4,.4,.4};offset={};}
 if(path=="biped/skill/revelation_twohand"||path=="biped/skill/relentless_combo"){half={.4,.4,.5};offset={0,1.25,-.85};}
 if(path=="iron_golem/attack1"){half={.4,.4,.4};offset={0,0,-.3};}
 else if(path=="iron_golem/attack2"){half={.75,.5,.5};offset={.6,.5,0};}
 else if(path.starts_with("iron_golem/")||path=="hoglin/attack"){half={.6,.9,.6};offset={};}
 if(path.starts_with("spider/")){half={.8,.8,.8};offset={0,0,-.4};}
 if(path.starts_with("ravager/")){half={.8,.8,.8};offset={0,0,-.3};}
 if(path.starts_with("enderman/")){half={.4,path=="enderman/knee"?.4:.8,.4};offset={};}
 if(path=="vex/charge"){half={.4,.4,.95};offset={0,.2,-.85};}
 if(path.starts_with("wither/")){half={.7,.9,.7};offset={0,1,-.35};}
 else if(path=="dragon/attack4"){half={2,1.5,4};offset={0,1.5,-.5};}
 else if(path.starts_with("dragon/attack")){half={.8,1.6,.8};offset={0,-.6,.7};}
 out.center=pose::transformPoint(m,offset);
 std::array<double,3> scale{};
 for(unsigned i=0;i<3;++i){
  collision::Vec c{m.m[i],m.m[4+i],m.m[8+i]};
  scale[i]=std::sqrt(collision::dot(c,c));
  if(!std::isfinite(scale[i])||scale[i]<1e-8)return {};
  out.axis[i]=c*(1/scale[i]);
 }
 out.half={half.x*scale[0],half.y*scale[1],half.z*scale[2]};
 if(sourceRepair&&path.starts_with("illager/swing_axe")){
  // Preserve the authored blade axis under nonuniform arm scale, as
  // in the resource exporter. Reject degenerate and reflected bases.
  auto z=out.axis[2],y=collision::cross(z,out.axis[0]);
  double length=std::sqrt(collision::dot(y,y));
  if(length<.99||collision::dot(y,out.axis[1])<.99)return {};
  y=y*(1./length);out.axis={collision::cross(y,z),y,z};
 }
 if(sourceRepair){
  auto fixed=collision::repairSourceAxes(out.axis);if(!fixed)return {};
  out.axis=*fixed;
 }
 if(!collision::valid(out))return {};
 return out;
}
inline std::optional<std::size_t> toolIndex(rig::Rig const& r){
 auto it=std::find_if(r.joints.begin(),r.joints.end(),[](auto const& j){return j.name=="Tool_R";});
 if(it==r.joints.end())return {};
 return static_cast<std::size_t>(it-r.joints.begin());
}
// An OBBCollider samples the contact endpoint once. MultiOBBCollider
// uses its own base count, independent of the animation's extra samples.
inline unsigned sampleTotal(std::string_view path,weapons::Family family,double speed,int extra=0){
 if(!(speed>0)||!std::isfinite(speed)||extra<0)return 0;
 if(path.starts_with("spider/")||path.starts_with("ravager/")||
    (path.starts_with("enderman/")&&path!="enderman/knee"))return 1;
 if(path=="dragon/attack4"||path=="iron_golem/attack1"||path=="zombie/attack3"||path=="biped/skill/revelation_twohand"||
    path=="biped/skill/relentless_combo"||path.ends_with("_dual_airslash")||
    path=="biped/skill/battojutsu"||path=="biped/combat/uchigatana_sheath_auto")return 1;
 unsigned base=family==weapons::Family::UCHIGATANA||path.starts_with("wither/")?5:3;
 if(path=="iron_golem/attack3"||path=="iron_golem/attack4"||path=="hoglin/attack")base=2;
 int added=0;
 if(path=="biped/skill/steel_whirlwind"){base=4;added=4;}
 else if(path.starts_with("biped/skill/blade_rush_")||path.starts_with("biped/skill/tsunami"))base=2;
 else if(path=="biped/skill/battojutsu_dash"||path=="biped/combat/uchigatana_sheath_dash")base=5;
 else if(path=="biped/skill/revelation_normal"||path=="biped/skill/greatsword_slam"||path=="biped/skill/sharp_stab")base=3;
 else if(path=="biped/combat/tachi_auto1")added=3;
 else if(path.starts_with("biped/skill/rushing_tempo"))added=2;
 else if(path=="biped/skill/sweeping_edge")added=1;
 if(extra>128-added)return 0;
 return collision::sampleCount(speed,extra+added,base);
}
// Call only with the host's actual clip-time interval and verified world
// transform provider. The preview uses identity, yielding MODEL-space samples.
// The caller supplies the phase, speed and host motion interval.
// Empty contact interval is a successful empty sample, not a hit.
// No partial result is visible when any pose/transform is rejected.
template<class ModelToWorld>
bool collect(rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,
             reference::SwordPhase phase,double from,double to,double speed,int extra,
             ModelToWorld&& worldAt,rig::Sample& scratch,Samples& out,weapons::Family family=weapons::Family::SWORD){
 out.count=0;
 if(tool>=r.joints.size()||(r.joints[tool].name!="Tool_R"&&socket(phase.clip,from)=="Tool_R")||
    !std::isfinite(from)||!std::isfinite(to)||from>to||from<0||
    !std::isfinite(phase.preDelay)||!std::isfinite(phase.contact)||phase.preDelay<0||phase.contact<phase.preDelay)return false;
 auto count=sampleTotal(phase.clip,family,speed,extra);
 if(!count)return false;
 auto a=std::max(from,phase.preDelay),b=std::min(to,phase.contact);
 if(a>b||to==from)return true;
 auto find=[&](std::string_view joint){
  if(joint=="Tool_R")return tool;
  auto it=std::find_if(r.joints.begin(),r.joints.end(),[&](auto const& j){return j.name==joint;});
  return static_cast<std::size_t>(it-r.joints.begin());
 };
 auto primary=find(socket(phase.clip,a));
 auto secondary=paired(phase.clip)?find("Tool_L"):primary;
 unsigned hands=paired(phase.clip)?2:1;
 if(primary>=r.joints.size()||secondary>=r.joints.size()||hands*count>out.boxes.size())return false;
 for(unsigned i=0;i<count;++i){
  auto t=count==1?b:a+(b-a)*static_cast<double>(i)/(count-1);
  auto time=static_cast<float>(t);
  if(!rig::evaluate(r,clip,time,scratch))return false;
  // Use an independent movement fraction when the provider accepts it.
  // A single Collider uses the current actor transform even on a short window.
  auto world=[&]{
   if constexpr(requires{worldAt(time,1.);})
    return worldAt(time,count==1?1.:double(i)/(count-1));
   else return worldAt(time);
  }();
  if(!world||!source::affine(*world))return false;
  for(unsigned h=0;h<hands;++h){
   auto joint=h?secondary:primary;
   // Collider and MultiCollider use an empty root pose with the bind
   // translation removed. Torso animation must not tip a body collider.
   auto socketPose=scratch.model[joint];
   if(r.joints[joint].name=="Root"){
    socketPose=r.joints[joint].bind;
    socketPose.m[3]=socketPose.m[7]=socketPose.m[11]=0.;
   }
   auto obb=box(pose::multiply(*world,socketPose),true,family,phase.clip,i+1==count);
   if(!obb)return false;
   out.boxes[i*hands+h]=*obb;
  }
 }
 out.count=count*hands;return true;
}
}
