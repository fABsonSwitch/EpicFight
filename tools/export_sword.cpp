#include "stock_preview.hpp"
#include "first_person.hpp"
#include "arsenal.hpp"
#include "render_snapshot.hpp"
#include <iostream>
#include <set>
#include "weapons.hpp"
#include "emote.hpp"
using namespace epic;
// RenderItemBase (21.17.3.1) applies a separate Chest correction to
// each hand. The mesh already includes the hand correction. Remove
// it once so the same mesh can follow the chest during an emote.
static pose::Matrix backSocket(bool left){
 double sign=left?-1.:1.;
 pose::Matrix chest{{0,-sign*.6427876,-sign*.76604444,sign*.25711504,
                    0,-.7660444,.64278764,.30641776,
                    -sign,0,0,left?.151:.15,0,0,0,1}};
 pose::Matrix undoHand{{1,0,0,0,0,0,-1,-.13,0,1,0,0,0,0,0,1}};
 return pose::multiply(chest,undoHand);
}
int main(int argc,char** argv){
 bool joints=argc==4&&std::string_view(argv[3])=="--joints";
 if(argc!=3&&!joints)return 1;
 auto rigs=rig::load(argv[1]);
 auto lib=cache::load(argv[2]);
 auto it=std::find_if(rigs.begin(),rigs.end(),[](auto const& b){return b.name=="entity/biped";});
 if(it==rigs.end())return 2;
 auto& source=*it;
 auto tool=std::find_if(source.joints.begin(),source.joints.end(),[](auto& j){return j.name=="Tool_R";});
 if(tool==source.joints.end())return 2;
 auto toolIndex=std::size_t(tool-source.joints.begin());
 auto off=std::find_if(source.joints.begin(),source.joints.end(),[](auto& j){return j.name=="Tool_L";});
 if(off==source.joints.end())return 2;
 auto offIndex=std::size_t(off-source.joints.begin());
 auto wrist=std::find_if(source.joints.begin(),source.joints.end(),[](auto& j){return j.name=="Hand_L";});
 if(wrist==source.joints.end())return 2;
 auto wristIndex=std::size_t(wrist-source.joints.begin());
 auto arms=stockpreview::rigidArms(source);if(!arms)return 3;
 auto const& chest=source.joints[arms->chest];
 auto chestBind=source::inverseAffine(chest.inverseGlobalBind);if(!chestBind)return 3;
 const std::array backs{backSocket(false),backSocket(true)};
 constexpr auto count=stockpreview::stockEdges.size();
 std::vector<adapter::Bone> bones(count);
 hierarchy::Parents parents{};
 for(size_t i=0;i<count;++i){
  auto const& edge=stockpreview::stockEdges[i];auto& b=bones[i];b.name=edge.name;b.parent=-2;
  for(unsigned k=0;k<3;++k){b.rest[k]=edge.translation[k];b.rest[k+6]=1;}
  b.current=b.rest;
 }
 if(!stockpreview::stockParents(bones,parents))return 4;
 for(size_t i=0;i<count;++i)bones[i].parent=parents[i];
 auto profile=stockpreview::makeCompatible(bones,source);if(!profile)return 5;
 for(size_t i=0;i<count;++i)if(bones[i].name!=profile->bones[i].name)return 6;
 // The zombie and skeleton rigs attach BOTH thighs to body. Keep the
 // six child pivots fixed. projectRigidArms produces rotations only,
 // so applying it to a rest position would orbit the limb about zero.
 auto mobBones=bones;
 auto mobProfile=*profile;
 int body=-1;
 for(size_t i=1;i<count;++i){
  auto name=mobBones[i].name;
  if(name=="body")body=int(i);
  if(name=="rightleg"||name=="leftleg"){
   if(body<0)return 15;
   mobBones[i].parent=mobProfile.bones[i].parent=body;
  }else if(name!="body"&&name!="waist"&&name!="head"&&name!="rightarm"&&name!="leftarm"&&name!="rightitem"&&name!="leftitem")
   mobProfile.bones[i].source=-1;
 }
 if(joints){
  // Retain the calibrated shoulder and hip bases. Insert each lower
  // limb before the held item, then remap the original child indices.
  auto stock=bones;
  auto entries=profile->bones;
  bones.clear();profile->bones.clear();
  std::array<int,count> index{};
  for(size_t i=0;i<count;++i){
   auto b=stock[i];auto e=entries[i];
   if(b.parent>=0)b.parent=index[b.parent];
   e.parent=b.parent;
   index[i]=static_cast<int>(bones.size());
   bones.push_back(b);profile->bones.push_back(e);
   bool right=b.name=="rightarm"||b.name=="rightleg";
   bool arm=b.name=="rightarm"||b.name=="leftarm";
   if(!arm&&b.name!="rightleg"&&b.name!="leftleg")continue;
   auto lower=arm?(right?"rightforearm":"leftforearm"):(right?"rightshin":"leftshin");
   auto joint=arm?(right?"Hand_R":"Hand_L"):(right?"Leg_R":"Leg_L");
   auto found=std::find_if(source.joints.begin(),source.joints.end(),[&](auto& j){return j.name==joint;});
   if(found==source.joints.end())return 12;
   adapter::Bone bone{};bone.name=lower;bone.parent=index[i];
   bone.rest[1]=arm?-5.f:-6.f;
   bone.rest[6]=bone.rest[7]=bone.rest[8]=1.f;bone.current=bone.rest;
   index[i]=static_cast<int>(bones.size());
   profile->bones.push_back({lower,bone.parent,static_cast<int>(found->sourceId)});
   bones.push_back(bone);
  }
 }
 auto n=bones.size();
 // A shoulder rotates between the chest and upper arm in the source.
 // Fold that joint into the arm socket in the parent skin's rest frame.
 // Keep authored tool slides independent of the forearm rotation.
 struct Socket { size_t index; int parent; pose::Vec bind; };
 std::vector<Socket> sockets;
 if(joints)for(size_t i=0;i<n;++i){
  auto const& b=bones[i];
  bool pelvis=b.name=="waist"||b.name=="rightleg"||b.name=="leftleg";
  if(!pelvis&&b.name!="body"&&b.name!="rightarm"&&b.name!="leftarm"&&b.name!="rightitem"&&b.name!="leftitem")continue;
  auto child=profile->bones[i].source;
  auto parent=profile->bones[b.parent].source;
  if(child<0||(!pelvis&&parent<0))return 13;
  auto it=std::find_if(source.joints.begin(),source.joints.end(),[&](auto const& j){return int(j.sourceId)==child;});
  if(it==source.joints.end())return 13;
  auto rest=source::inverseAffine(it->inverseGlobalBind);
  if(!rest)return 13;
  // The vanilla chestplate is suspended from y=24. Project that point
  // through Chest relative to Torso instead of moving the armor down.
  sockets.push_back({i,parent,b.name=="body"?pose::Vec{0.,1.5,0.}:pose::transformPoint(*rest,{})});
 }
 if(joints&&sockets.size()!=8)return 13;
 // The outer vertices of each hinge use a separate translation in the
 // Java mesh. Measure that displacement in its upper limb's frame.
 struct Seam {size_t index; std::string_view name;};
 std::vector<Seam> seams;
 if(joints)for(size_t i=0;i<source.joints.size();++i){
  auto const& name=source.joints[i].name;
  if(name=="Elbow_R")seams.push_back({i,"rightelbow"});
  if(name=="Elbow_L")seams.push_back({i,"leftelbow"});
  if(name=="Knee_R")seams.push_back({i,"rightknee"});
  if(name=="Knee_L")seams.push_back({i,"leftknee"});
 }
 if(joints&&seams.size()!=4)return 13;
 std::set<std::string_view> names{"biped/living/walk","biped/living/run","biped/living/fall","biped/living/jump"};
 for(auto path:{"biped/living/idle","biped/living/sneak","biped/living/kneel","biped/living/swim",
                "biped/living/float","biped/living/creative_idle","biped/living/creative_fly_forward",
                "biped/living/creative_fly_backward","biped/living/climb","biped/living/fly","biped/living/mount","biped/living/sit","biped/combat/hit_on_mount","biped/combat/player_hit","biped/combat/player_hit_long","biped/living/landing","biped/living/sleep","biped/living/death",
                "biped/living/eat_mainhand","biped/living/drink_mainhand","biped/living/spyglass_mainhand",
                "biped/living/hold_map_mainhand","biped/living/hold_map_mainhand_move",
                "biped/living/hold_map_offhand","biped/living/hold_map_offhand_move",
                "biped/living/hold_map_twohand","biped/living/hold_map_twohand_move","biped/living/shield_offhand",
                "biped/living/shield_mainhand","biped/living/dig_mainhand"})names.insert(path);
 for(auto path:{"biped/combat/player_knockdown","biped/skill/knockdown_wakeup_left","biped/skill/knockdown_wakeup_right",
                "biped/combat/mob_greatsword_auto1","biped/combat/mob_greatsword_auto2","biped/combat/mob_greatsword1"})names.insert(path);
 for(auto p:{"biped/combat/mob_uchigatana1","biped/combat/mob_uchigatana2","biped/combat/mob_uchigatana3"})names.insert(p);
 for(auto p:{"biped/combat/mob_longsword1","biped/combat/mob_longsword2"})names.insert(p);
 for(auto p:{"biped/combat/mob_tachi_special"})names.insert(p);
 for(auto p:{"biped/combat/mob_spear_onehand"})names.insert(p);
 for(auto p:{"biped/combat/mob_spear_twohand1","biped/combat/mob_spear_twohand2","biped/combat/mob_spear_twohand3"})names.insert(p);
 for(auto p:{"biped/combat/mob_dagger_onehand1","biped/combat/mob_dagger_onehand2","biped/combat/mob_dagger_onehand3"})names.insert(p);
 for(auto p:{"biped/combat/mob_dagger_twohand1","biped/combat/mob_dagger_twohand2"})names.insert(p);
 for(auto p:{"biped/combat/mob_sword_dual1","biped/combat/mob_sword_dual2","biped/combat/mob_sword_dual3"})names.insert(p);
 for(auto p:{"undead/idle","undead/walk","biped/combat/mob_onehand1","biped/combat/mob_onehand2",
             "wither_skeleton/idle","wither_skeleton/walk","wither_skeleton/chase",
             "wither_skeleton/sword_attack1","wither_skeleton/sword_attack2","wither_skeleton/sword_attack3",
             "zombie/idle","zombie/walk","zombie/chase","zombie/attack1","zombie/attack2","zombie/attack3","biped/interact/neutralized","biped/interact/blade_rush_hit","biped/combat/hit_short","biped/combat/hit_long","biped/combat/knockdown"})
  names.insert(p);
 for(auto const& e:emote::clips)
  if(std::any_of(lib.clips.begin(),lib.clips.end(),[&](auto& c){return c.name==e.path;}))names.insert(e.path);
 names.insert("biped/skill/everlasting_allegiance_call");
 names.insert("biped/skill/everlasting_allegiance_catch");
 if(joints)for(auto path:{"biped/living/pov/run_greatsword","biped/living/pov/hold_crossbow",
                          "biped/combat/pov/bow_aim","biped/combat/pov/bow_shot",
                          "biped/combat/pov/crossbow_aim","biped/combat/pov/crossbow_reload",
                          "biped/combat/pov/crossbow_shot"})names.insert(path);
 names.insert("biped/living/uchigatana_scrap");
 names.insert("biped/living/liechtenauer_ready");
 // Keep views into the static registry. Each registered melee skill
 // needs a body and an eye-space track.
 for(auto const& phase:arsenal::phases)if(phase.clip.starts_with("biped/skill/"))names.insert(phase.clip);
 names.insert("biped/skill/steel_whirlwind_charging");
 for(auto path:{"biped/skill/phantom_ascent_forward","biped/skill/phantom_ascent_backward",
                "biped/skill/demolition_leap_charge","biped/skill/demolition_leap"})names.insert(path);
 for(auto path:{"biped/skill/step_forward","biped/skill/step_backward",
                "biped/skill/step_left","biped/skill/step_right",
                "biped/skill/pov/step_forward","biped/skill/pov/step_backward"})names.insert(path);
 for(auto path:{"biped/skill/roll_forward","biped/skill/roll_backward",
                "biped/skill/pov/roll_forward","biped/skill/pov/roll_backward"})names.insert(path);
 for(auto hit:{"biped/skill/guard_sword_hit","biped/skill/guard_dualsword_hit",
               "biped/skill/guard_longsword_hit","biped/skill/guard_spear_hit",
               "biped/skill/guard_greatsword_hit","biped/skill/guard_uchigatana_hit",
               "biped/skill/guard_sword_hit_active1","biped/skill/guard_sword_hit_active2","biped/skill/guard_sword_hit_active3",
               "biped/skill/guard_longsword_hit_active1","biped/skill/guard_longsword_hit_active2",
               "biped/skill/guard_break1","biped/skill/guard_break2"})names.insert(hit);
 for(auto const& c:weapons::combos){
  if(c.count){
   std::cout<<"chain "<<weapons::living(c.family,c.style,"IDLE","idle");
   for(auto path:c.basic)if(!path.empty())std::cout<<" "<<path;
   std::cout<<"\n";
  }
  for(auto path:c.basic)names.insert(path);
  names.insert(c.dash);names.insert(c.air);names.insert(c.mount);
 }
 for(auto const& m:weapons::motions)for(auto path:m.variants)names.insert(path);
 // Export the same stance names the native player can request.
 std::set<std::string> layers;
 for(auto const& m:weapons::motions){
  auto add=[&](std::string_view base){
   auto name=weapons::living(m.family,m.style,m.event,base);
   if(name.starts_with("layer."))layers.insert(name);
  };
  if(m.event=="CREATIVE_FLY"){add("creative_fly_forward");add("creative_fly_backward");}
  else if(m.event!="CHASE"){
   std::string base(m.event);
   for(auto& c:base)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
   add(base);
  }
 }
 for(auto const& layer:layers)std::cout<<"layer "<<layer<<"\n";
 for(auto path:names){
  if(path.empty())continue;
  auto sourceName=path=="biped/combat/player_knockdown"?"biped/combat/knockdown":
                  path=="biped/combat/mob_greatsword_auto1"?"biped/combat/greatsword_auto1":
                  path=="biped/combat/mob_greatsword_auto2"?"biped/combat/greatsword_auto2":
                  path=="biped/combat/player_hit_long"?"biped/combat/hit_long":
                  path=="biped/combat/player_hit"?"biped/combat/hit_short":
                  path=="biped/interact/neutralized"?"biped/skill/guard_break1":
                  path=="undead/idle"?"biped/living/idle":path=="undead/walk"?"biped/living/walk":path;
  auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& c){return c.name==weapons::asset(sourceName);});
  if(clip==lib.clips.end()){std::cerr<<"Missing "<<path<<"\n";return 7;}
  auto bound=rig::bind(source,*clip);if(!bound)return 8;
  double duration=0;
  for(auto const& track:bound->tracks)for(auto const& key:track)duration=std::max(duration,key.time);
  auto phase=std::find_if(arsenal::phases.begin(),arsenal::phases.end(),[&](auto& p){return p.clip==path;});
  bool melee=phase!=arsenal::phases.end();
  bool moving=!path.starts_with("biped/combat/")||path.find("_aim_")!=path.npos;
  bool recall=path.starts_with("biped/skill/everlasting_allegiance_");
  bool mover=path.starts_with("biped/skill/phantom_ascent_")||path.starts_with("biped/skill/demolition_leap");
  if(path.starts_with("biped/skill/knockdown_wakeup_")||path=="biped/living/death"||path=="biped/living/landing"||recall||mover||melee||path.starts_with("zombie/attack")||path.starts_with("wither_skeleton/sword_attack")||path=="biped/interact/neutralized"||
     path.ends_with("uchigatana_scrap")||path.ends_with("liechtenauer_ready")||path.find("/roll_")!=path.npos||path.find("/step_")!=path.npos||path.ends_with("_hit")||path.find("_hit_active")!=path.npos||path.starts_with("biped/skill/guard_break"))moving=false;
  duration=std::max(.05,duration);
  for(auto const& action:reference::swordActions)if(action.clip==path)duration=action.duration;
  // Attacks hand their actual endpoint to the next controller.
  // A second fade through the bind pose cuts short the follow-through.
  bool reaction=path.starts_with("undead/")||path.starts_with("wither_skeleton/")||
                path.starts_with("biped/combat/mob_")||path.starts_with("zombie/")||path=="biped/interact/neutralized"||path=="biped/interact/blade_rush_hit"||path=="biped/combat/hit_short"||
                path=="biped/combat/hit_long"||path=="biped/combat/knockdown";
  bool gesture=path.starts_with("biped/emote/");
  if(gesture)moving=path=="biped/emote/hopak";
  // Jointed actions blend directly from the previous pose. Baking a
  // second fade through rest twists the wrists during short reactions.
  bool preserve=path=="biped/living/death"||path=="biped/living/landing"||joints||gesture||mover||moving||melee||reaction||recall;
  int frames=std::max(1,int(std::round(60*duration)));
  // Evaluate quarter frames from the original joint transforms. The pack
  // builder drops redundant samples before writing the animation JSON.
  if(joints&&melee)frames*=4;
  std::cout<<"clip "<<path<<" "<<duration<<" "<<frames<<" "<<moving<<" "<<(melee?phase->blend:recall?(path.ends_with("_call")?.1:.05):0.)<<" "<<(melee?phase->recovery:recall?(path.ends_with("_call")?.55:.8):0.)<<"\n";
  rig::Sample sample;adapter::Result previous{};
  std::vector<adapter::Result> keys;
  for(int frame=0;frame<=frames;++frame){
   auto t=frame*duration/frames;
   adapter::Result pose{};
   if(!rig::evaluate(source,*bound,float(t),sample)){std::cerr<<"Sample "<<path<<" "<<t;return 9;}
   if(reaction){
    if(!stockpreview::projectRigidArms(*arms,source,sample)||
       !adapter::evaluate(mobProfile,mobBones,{sample.skin.data(),source.joints.size()},pose))return 15;
    if(!frame)previous.write=pose.write;
    adapter::maintainContinuity(pose,previous,count,mobProfile.radiansPerUnit);
    previous=pose;
    for(size_t i=1;i<count;++i)if(mobProfile.bones[i].source>=0){
     auto a=pose.rotation[i];
     auto const& name=mobBones[i].name;
     // Keep the projected arm rigid. Tool_R/L contribute their Java
     // rotation relative to it, with position owned by the hand socket.
     if((name=="rightitem"||name=="leftitem")&&!path.starts_with("biped/combat/mob_")&&
        !path.starts_with("wither_skeleton/sword_attack")&&!path.starts_with("undead/")&&
        !path.starts_with("wither_skeleton/"))continue;
     std::cout<<frame<<" "<<name<<" "<<a[0]<<" "<<a[1]<<" "<<a[2]<<"\n";
     if(name=="waist"){
      auto y=(sample.model.front().m[7]-source.joints.front().bind.m[7])*16.;
      if(!std::isfinite(y))return 15;
      std::cout<<"offset "<<frame<<" waist 0 "<<y<<" 0\n";
     }
    }
    continue;
   }
   if((gesture||path=="biped/living/climb")&&joints)for(unsigned side=0;side<2;++side){
    auto const& joint=source.joints[side?offIndex:toolIndex];
    auto back=pose::multiply(sample.model[arms->chest],backs[side]);
    sample.skin[joint.sourceId]=pose::multiply(back,joint.inverseGlobalBind);
   }
   for(auto const& s:seams){
    auto const& joint=source.joints[s.index];
    if(joint.parent<0)return 14;
    auto inv=source::inverseAffine(sample.model[joint.parent]);
    if(!inv)return 14;
    auto local=pose::transformPoint(*inv,pose::transformPoint(sample.model[s.index],{}));
    auto extension=(local.y-joint.bind.m[7])*16.;
    if(!std::isfinite(extension))return 14;
    auto w=preserve?1.:render::blendWeight(t,duration);
    std::cout<<"offset "<<frame<<" "<<s.name<<" 0 "<<-std::clamp(extension,0.,3.)*w<<" 0\n";
    std::cout<<frame<<" "<<s.name<<" 0 0 0\n";
   }
   for(auto const& s:sockets){
    auto child=profile->bones[s.index].source;
    auto world=pose::transformPoint(sample.skin[child],s.bind);
    pose::Vec offset{};
    if(s.parent<0){
     // Bedrock parents both thighs and the waist directly to root.
     // Recreate the three distinct attachment points of the pelvis.
     // The host already applies horizontal travel to the actor.
     auto travel=pose::transformPoint(sample.model.front(),{})-pose::transformPoint(source.joints.front().bind,{});
     // In the POV clip Root is a camera-relative shoulder offset.
     // Movement uses the body clip, never the eye-space translation.
     if(joints&&path.find("/pov/")!=path.npos)travel={};
     offset=(world-s.bind-pose::Vec{travel.x,0,travel.z})*16.;
    }else{
     auto inverse=source::inverseAffine(sample.skin[s.parent]);
     if(!inverse)return 14;
     offset=(pose::transformPoint(*inverse,world)-s.bind)*16.;
    }
    if(!collision::finite(offset))return 14;
    auto w=preserve?1.:render::blendWeight(t,duration);
    std::cout<<"offset "<<frame<<" "<<bones[s.index].name<<" "<<-offset.x*w<<" "<<offset.y*w<<" "<<offset.z*w<<"\n";
   }
   if(melee||recall){
    for(auto joint:{toolIndex,offIndex}){
     auto socket=sample.model[joint];
     // Some clips hide the offhand item by scaling its joint to zero.
     // Follow the forearm instead of projecting a degenerate blade.
     if(joint==offIndex){
      if(!sweep::box(socket,true))socket=sample.model[wristIndex];
      socket.m[3]+=1.02;
     }
     auto v=firstperson::project(socket,t,duration,true);
     if(!v){std::cerr<<"Missing view pose "<<path<<" "<<t;return 10;}
     std::cout<<"view "<<frame<<" "<<(joint==toolIndex?"rightarm":"leftarm")<<" "<<v->x<<" "<<v->y<<" "<<v->z<<" "<<v->pitch<<" "<<v->yaw<<" "<<v->roll<<"\n";
    }
   }
   // Scaled animation tracks can shear the tool transform. Extract a
   // right-handed rotation for the rigid visual mesh only.
   for(size_t j=0;j<source.joints.size();++j){
    auto& mat=sample.skin[j];
    if(retarget::rotation(mat,false,true))continue;
    auto unit=[](pose::Vec v){return v*(1./std::sqrt(collision::dot(v,v)));};
    auto x=unit({mat.m[0],mat.m[4],mat.m[8]});
    auto z=unit(collision::cross(x,{mat.m[1],mat.m[5],mat.m[9]}));
    auto y=collision::cross(z,x);
    if(!collision::finite(x)||!collision::finite(y)||!collision::finite(z)){std::cerr<<"Singular "<<path;return 9;}
    mat.m={x.x,y.x,z.x,0,x.y,y.y,z.y,0,x.z,y.z,z.z,0,0,0,0,1};
   }
   if(!joints&&!stockpreview::projectRigidArms(*arms,source,sample))return 9;
   if(gesture&&!joints)for(unsigned side=0;side<2;++side){
    // Stock hands are direct children of the upper arms. Cancel the
    // projected rigid arm in the stock shoulder frame, in model pixels.
    auto const& joint=source.joints[side?offIndex:toolIndex];
    auto const& arm=source.joints[arms->arm[side]];
    auto inverse=source::inverseAffine(sample.skin[arm.sourceId]);if(!inverse)return 14;
    auto back=pose::multiply(*chestBind,backs[side]);
    auto const& trunk=sample.skin[chest.sourceId];
    sample.skin[joint.sourceId]=pose::multiply(trunk,pose::multiply(back,joint.inverseGlobalBind));
    double sign=side?-1.:1.;
    auto delta=pose::transformPoint(back,{})*16.-pose::Vec{sign*5.,22.,0.};
    auto offset=pose::transformPoint(*inverse,pose::transformPoint(trunk,delta))-pose::Vec{sign,-7.,1.};
    if(!collision::finite(offset))return 14;
    std::cout<<"offset "<<frame<<(side?" leftitem ":" rightitem ")<<-offset.x<<" "<<offset.y<<" "<<offset.z<<"\n";
   }
   if(!adapter::evaluate(*profile,bones,{sample.skin.data(),source.joints.size()},pose,1.)){std::cerr<<"Map "<<path<<" "<<t;return 9;}
   // Unwrap the full pose first. Blending model-space quaternions toward
   // rest independently can flip the arm chain at the 180-degree boundary.
   if(!frame)previous.write=pose.write;
   adapter::maintainContinuity(pose,previous,n,profile->radiansPerUnit);
   keys.push_back(pose);previous=pose;
  }
  if(reaction)continue;
  auto rest=previous;rest.rotation={};
  adapter::maintainContinuity(rest,previous,n,profile->radiansPerUnit);
  for(int frame=0;frame<=frames;++frame){
   auto weight=preserve?1.:render::blendWeight(frame*duration/frames,duration);
   for(size_t i=0;i<n;++i)if(profile->bones[i].source>=0){
    auto a=keys[frame].rotation[i];
    for(unsigned axis=0;axis<3;++axis){
     auto end=frame>frames/2?rest.rotation[i][axis]:0.f;
     a[axis]=float(a[axis]*weight+end*(1.-weight));
    }
    std::cout<<frame<<" "<<bones[i].name<<" "<<a[0]<<" "<<a[1]<<" "<<a[2]<<"\n";
   }
  }
 }
}
