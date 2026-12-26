#pragma once
#include <numbers>
#include "source_matrix.hpp"
#include <algorithm>
#include <array>
#include <string>
#include <vector>
namespace epic::rig {
constexpr std::size_t maxJoints=128;
struct Joint{
 std::string name;unsigned sourceId{};int parent{-1};
 pose::Matrix bind,inverseGlobalBind;
 source::MatrixResolver resolver;
};
struct Rig{std::string name;std::vector<Joint> joints;};
inline std::vector<Rig> decode(std::span<const std::byte> bytes){
 if(bytes.size()>8*1024*1024)throw std::runtime_error("rig file too large");
 cache::Reader r(bytes);
 for(unsigned char c:std::array<unsigned char,8>{'E','F','R','G',1,0,0,0})if(r.u8()!=c)throw std::runtime_error("invalid EFRG header");
 auto n=r.u32();if(n>128)throw std::runtime_error("too many armatures");
 std::vector<Rig> rigs;rigs.reserve(n);
 for(unsigned i=0;i<n;++i){
  Rig rig;rig.name=r.string();if(rig.name.empty())throw std::runtime_error("empty rig name");
  for(auto const& existing:rigs)if(existing.name==rig.name)throw std::runtime_error("duplicate rig");
  auto count=r.u32();if(!count||count>maxJoints)throw std::runtime_error("invalid joint count");
  rig.joints.reserve(count);std::array<bool,maxJoints> ids{};std::array<pose::Matrix,maxJoints> global{};
  for(unsigned j=0;j<count;++j){
   Joint joint;joint.name=r.string();joint.sourceId=r.u32();auto parent=std::bit_cast<std::int32_t>(r.u32());
   if(joint.name.empty()||joint.sourceId>=count||ids[joint.sourceId]||(j==0?parent!=-1:parent<0||static_cast<unsigned>(parent)>=j))throw std::runtime_error("invalid joint identity/parent");
   for(auto const& existing:rig.joints)if(existing.name==joint.name)throw std::runtime_error("duplicate joint");
   ids[joint.sourceId]=true;joint.parent=parent;
   std::array<double,16> raw{};for(auto& x:raw)x=r.number();
   auto b=source::localBind(raw,j==0);auto rs=source::resolver(raw,j==0);
   if(!b||!rs)throw std::runtime_error("invalid bind transform");
   joint.bind=*b;joint.resolver=*rs;
   global[j]=parent<0?*b:pose::multiply(global[static_cast<unsigned>(parent)],*b);
   auto inv=source::inverseAffine(global[j]);if(!inv)throw std::runtime_error("invalid global bind");
   joint.inverseGlobalBind=*inv;rig.joints.push_back(std::move(joint));
  }
  rigs.push_back(std::move(rig));
 }
 if(!r.done())throw std::runtime_error("trailing rig data");
 return rigs;
}
inline std::vector<Rig> load(std::filesystem::path const& path){
 std::ifstream file(path,std::ios::binary|std::ios::ate);if(!file)throw std::runtime_error("cannot open EFRG");
 auto length=file.tellg();if(length<0||static_cast<std::uintmax_t>(length)>8*1024*1024)throw std::runtime_error("invalid EFRG size");
 std::vector<std::byte> bytes(static_cast<std::size_t>(length));file.seekg(0);
 if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))throw std::runtime_error("cannot read EFRG");
 return decode(bytes);
}
struct BoundClip{
 std::vector<std::vector<pose::Key>> tracks;std::vector<pose::Key> coord;
 bool dashRoot{},separateTravel{},tidal{},vexCharge{},spiderJump{},dragonTravel{},witherTravel{};
};
// Resolve against the selected source rig once. Never substitute a wrong
// joint or armature. Absent tracks use the source's empty JointTransform.
inline std::optional<BoundClip> bind(Rig const& rig,cache::Clip const& clip){
 BoundClip out;out.dashRoot=clip.name=="biped/combat/sword_dash";out.tracks.resize(rig.joints.size());
 for(auto const& track:clip.tracks){
  if(track.name=="Coord"){
   auto t=source::decodeTrack(track,source::coordResolver);if(!t||!out.coord.empty())return {};out.coord=std::move(*t);continue;
  }
  auto j=std::find_if(rig.joints.begin(),rig.joints.end(),[&](auto const& v){return v.name==track.name;});
  // Blender handles in Blade Rush 1 are outside the exported armature.
  // JsonAssetLoader skips these without consuming the root-space flag.
  if(j==rig.joints.end()&&(track.name=="IK_left"||track.name=="IK_right"))continue;
  if(j==rig.joints.end())return {};
  auto i=static_cast<std::size_t>(j-rig.joints.begin());
  // JsonAssetLoader consumes the Z-up correction on Coord when it
  // precedes Root. The following root keys are already Y-up.
  auto resolver=j->resolver;
  if(!out.coord.empty())resolver.root=false;
  auto t=source::decodeTrack(track,resolver);if(!t||!out.tracks[i].empty())return {};out.tracks[i]=std::move(*t);
 }
 bool melee=clip.name.starts_with("biped/combat/") &&
  (clip.name.find("_auto")!=std::string::npos||clip.name.ends_with("_dash")||clip.name.starts_with("biped/combat/mob_"));
 bool quick=clip.name.starts_with("biped/skill/step_")||clip.name.starts_with("biped/skill/pov/step_");
 bool roll=quick||clip.name.starts_with("biped/skill/knockdown_wakeup_")||clip.name.starts_with("biped/skill/roll_")||clip.name.starts_with("biped/skill/pov/roll_");
 out.vexCharge=clip.name=="vex/charge";
 out.spiderJump=clip.name=="spider/jump_attack";
 out.tidal=clip.name.starts_with("biped/skill/tsunami");
 out.witherTravel=clip.name=="wither/rush"||clip.name=="wither/swirl"||clip.name=="wither/backflip";
 out.dragonTravel=clip.name.starts_with("dragon/attack")||clip.name=="dragon/backjump_move";
 out.separateTravel=out.coord.empty()&&(out.tidal||melee||out.dragonTravel||out.witherTravel||
  clip.name=="spider/jump_attack"||clip.name.starts_with("enderman/")||clip.name=="vex/charge"||clip.name.starts_with("zombie/attack")||clip.name.starts_with("wither_skeleton/sword_attack")||roll||clip.name=="biped/skill/blade_rush_failed"||clip.name.starts_with("biped/skill/battojutsu"));
 return out;
}
// Basic source pose: parent * local bind * animation transform. Output
// model-space joint matrices in hierarchy order and skin matrices by source ID.
// Caller owns fixed scratch buffers; no allocation or name lookup per sample.
// Dash travel belongs to the actor. ActionAnimation.correctRootJoint leaves
// the vertical component on the model and removes horizontal translation.
inline std::optional<double> dashDistance(Rig const& rig,BoundClip const& clip,float seconds){
 if(!clip.dashRoot||rig.joints.empty()||rig.joints.front().name!="Root"||
    clip.tracks.empty()||clip.tracks.front().empty()||!std::isfinite(seconds))return {};
 auto z=[&](float time)->std::optional<double>{
  auto key=source::sample(clip.tracks.front(),time);if(!key)return {};
  auto m=source::sourceMatrix(*key);if(!m)return {};
  return pose::multiply(rig.joints.front().bind,*m).m[11];
 };
 auto start=z(0),current=z(seconds);
 if(!start||!current)return {};
 auto travel=*start-*current;
 if(!std::isfinite(travel)||travel<-.001||travel>1.5)return {};
 return std::max(0.,travel);
}
// Coord is already in the engine's Y-up basis. Use a relative height
// so a nonzero first key never moves the player when entering a clip.
// AirSlashAnimation uses the Root track when Coord is absent.
inline std::optional<float> airDelta(Rig const& rig,BoundClip const& clip,float from,float to){
 if(rig.joints.empty()||clip.tracks.empty()||rig.joints.front().name!="Root")return {};
 auto const& keys=clip.coord.empty()?clip.tracks.front():clip.coord;
 auto a=source::sample(keys,from),b=source::sample(keys,to);
 if(!a||!b)return {};
 auto v=b->translation-a->translation;
 auto const& m=rig.joints.front().bind.m;
 double y=m[4]*v.x+m[5]*v.y+m[6]*v.z;
 if(!std::isfinite(y)||std::abs(y)>.5)return {};
 return float(y);
}
inline std::optional<double> attackHeight(BoundClip const& clip,float seconds){
 if(clip.coord.empty()||!std::isfinite(seconds))return {};
 auto current=source::sample(clip.coord,seconds);
 auto first=source::sample(clip.coord,0.f);
 if(!first||!current)return {};
 auto height=current->translation.y-first->translation.y;
 if(!std::isfinite(height)||std::abs(height)>2.)return {};
 return height;
}
// Delta along the attack facing. With a Coord channel the model root
// stays on the mesh. Older attacks store travel on the root itself.
inline std::optional<double> attackTravel(Rig const& rig,BoundClip const& clip,float seconds){
 if(clip.dashRoot)return dashDistance(rig,clip,seconds);
 if(rig.joints.empty()||clip.tracks.empty()||!std::isfinite(seconds))return {};
 if(clip.coord.empty()&&!clip.separateTravel)return 0.;
 auto& keys=clip.coord.empty()?clip.tracks.front():clip.coord;
 if(keys.empty())return 0.;
 auto first=source::sample(keys,0),current=source::sample(keys,seconds);
 if(!first||!current)return {};
 auto v=first->translation-current->translation;
 auto& root=rig.joints.front().bind.m;
 double distance=root[8]*v.x+root[9]*v.y+root[10]*v.z;
 if(!std::isfinite(distance)||std::abs(distance)>((clip.vexCharge||clip.dragonTravel||clip.witherTravel)?24.:clip.tidal?18.:8.))return {};
 return distance;
}
// Tsunami stores its movement in Root. RAW_COORD_WITH_X_ROT rotates
// the authored translation once using the pitch at activation.
struct WaterStep {double forward,up;};
inline std::optional<WaterStep> waterStep(Rig const& rig,BoundClip const& clip,float from,float to,double pitch){
 if(!clip.tidal||rig.joints.empty()||clip.tracks.empty()||!std::isfinite(pitch)||std::abs(pitch)>90.)return {};
 auto a=source::sample(clip.tracks.front(),from),b=source::sample(clip.tracks.front(),to);
 if(!a||!b)return {};
 auto delta=b->translation-a->translation;
 auto& m=rig.joints.front().bind.m;
 auto up=m[4]*delta.x+m[5]*delta.y+m[6]*delta.z;
 auto forward=-(m[8]*delta.x+m[9]*delta.y+m[10]*delta.z);
 if(!(std::hypot(up,forward)<3.))return {};
 auto rad=pitch*std::numbers::pi/180.;
 return WaterStep{forward*std::cos(rad)+up*std::sin(rad),up*std::cos(rad)-forward*std::sin(rad)};
}
// Pure sidesteps use the lateral axis of the Root track. The player
// keeps facing the enemy while the movement basis turns by 90 degrees.
inline std::optional<double> sideTravel(Rig const& rig,BoundClip const& clip,float time){
 if(!clip.separateTravel||rig.joints.empty()||clip.tracks.empty()||!std::isfinite(time))return {};
 auto a=source::sample(clip.tracks.front(),0),b=source::sample(clip.tracks.front(),time);
 if(!a||!b)return {};
 auto delta=b->translation-a->translation;
 auto& root=rig.joints.front().bind.m;
 auto length=std::abs(root[0]*delta.x+root[1]*delta.y+root[2]*delta.z);
 if(!(length<=3.))return {};
 return length;
}
struct Sample{std::array<pose::Matrix,maxJoints> model,skin;};
inline bool evaluate(Rig const& rig,BoundClip const& clip,float seconds,Sample& out){
 auto n=rig.joints.size();if(!n||n>maxJoints||clip.tracks.size()!=n||!std::isfinite(seconds))return false;
 for(std::size_t i=0;i<n;++i){
  auto const& j=rig.joints[i];if(j.sourceId>=n||(i==0?j.parent!=-1:j.parent<0||static_cast<std::size_t>(j.parent)>=i))return false;
  pose::Matrix local=j.bind;
  if(!clip.tracks[i].empty()){
   auto t=source::sample(clip.tracks[i],seconds);if(!t)return false;
   auto m=source::sourceMatrix(*t);if(!m)return false;local=pose::multiply(local,*m);
   if(i==0&&(clip.dashRoot||clip.separateTravel)){local.m[3]=j.bind.m[3];local.m[11]=j.bind.m[11];}
   // ActionAnimation.correctRootJoint leaves negative crouch offsets on
   // the mesh but transfers positive MOVE_VERTICAL lift to the actor.
   if(i==0&&(clip.tidal||(clip.spiderJump&&local.m[7]>j.bind.m[7])))local.m[7]=j.bind.m[7];
  }
  out.model[i]=j.parent<0?local:pose::multiply(out.model[static_cast<std::size_t>(j.parent)],local);
  out.skin[j.sourceId]=pose::multiply(out.model[i],j.inverseGlobalBind);
  if(!source::affine(out.model[i])||!source::affine(out.skin[j.sourceId]))return false;
 }
 return true;
}
}
