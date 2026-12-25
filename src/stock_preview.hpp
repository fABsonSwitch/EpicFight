#pragma once
#include "rotation_adapter.hpp"
#include "hierarchy.hpp"
namespace epic::stockpreview {
// Stock player observed in live calibration on Bedrock 1.26.60.5.
// The source armature is corrected from Z-up to Y-up by rig.hpp.
// Source right joints have +X, Bedrock right bones have -X. Source
// front head UV occupies +Y before correction (thus -Z afterward).
// Reflection in X is the provisional model-space basis; the native
// Euler convention and resulting visual playback remain unverified.
struct Mapping{std::string_view target,source;};
inline constexpr std::array<Mapping,17> mapping{{
 // Keep the stock root (different pivot from Java pelvis); use waist/legs instead.
 {"root",""},{"waist","Torso"},{"body","Chest"},{"head","Head"},
 {"rightleg","Thigh_R"},{"leftleg","Thigh_L"},{"rightarm","Arm_R"},{"leftarm","Arm_L"},
 {"rightitem","Tool_R"},{"leftitem","Tool_L"},{"cape",""},{"jacket",""},
 {"leftpants",""},{"rightpants",""},{"leftsleeve",""},{"rightsleeve",""},{"hat",""}
}};
// Only the exact stock skeleton, all names once and validated topology.
// Registry indices are not presumed parent-first. Reject ambiguity/cycles.
inline std::optional<adapter::Profile> make(std::span<const hierarchy::Bone> target,rig::Rig const& source){
 if(target.size()!=mapping.size()||source.name!="entity/biped")return {};
 constexpr auto n=mapping.size();
 std::array<int,n> map{},ordered{},inverse{};
 inverse.fill(-1);
 for(std::size_t i=0;i<n;++i){
  auto p=target[i].parent;if(p< -1||p>=static_cast<int>(n)||p==static_cast<int>(i))return {};
  auto entry=std::find_if(mapping.begin(),mapping.end(),[&](auto const& m){return m.target==target[i].name;});
  if(entry==mapping.end())return {};
  map[i]=static_cast<int>(entry-mapping.begin());
  for(std::size_t j=0;j<i;++j)if(map[i]==map[j])return {};
  // A stock profile must have one root named root.
  if((p==-1)!=(target[i].name=="root"))return {};
 }
 // Verify the core topology before writing. Some layers differ by stock
 // render variants; they are left untouched, but their chains must be valid.
 auto namedParent=[&](std::string_view name,std::string_view parent){
  for(auto const& b:target)if(b.name==name)return b.parent>=0&&target[static_cast<std::size_t>(b.parent)].name==parent;
  return false;
 };
 // Arms attach to body, held items to the corresponding arms. If any
 // variant differs, fail closed rather than moving an unknown model.
 if(!namedParent("rightitem","rightarm")||!namedParent("leftitem","leftarm")||
    !namedParent("rightarm","body")||!namedParent("leftarm","body")||
    !namedParent("head","body")||!namedParent("waist","root"))return {};
 adapter::Profile p;p.slot=1;p.radiansPerUnit=std::numbers::pi/180.;p.anchorStockRoot=true;
 p.basis.m[0]=-1;
 for(std::size_t j=0;j<n;++j){
  int found=-1;
  for(std::size_t i=0;i<n;++i)if(inverse[i]<0&&(target[i].parent<0||inverse[static_cast<std::size_t>(target[i].parent)]>=0)){found=static_cast<int>(i);break;}
  if(found<0)return {};
  auto i=static_cast<std::size_t>(found);inverse[i]=static_cast<int>(j);ordered[j]=found;
  auto const& m=mapping[static_cast<std::size_t>(map[i])];
  int joint=-1;
  if(!m.source.empty()){
   auto it=std::find_if(source.joints.begin(),source.joints.end(),[&](auto const& s){return s.name==m.source;});
   if(it==source.joints.end()||it->sourceId>=source.joints.size())return {};
   joint=static_cast<int>(it->sourceId);
  }
  p.bones.push_back({std::string(m.target),target[i].parent<0?-1:inverse[static_cast<std::size_t>(target[i].parent)],joint});
 }
 return p;
}
// Live stock samples have 3 translation, 3 degree rotation and 3 scale
// floats. Require the expected rest rotation/scale before automatic writes;
// unknown model geometry or zero/non-finite scales remain vanilla.
// Mojang bedrock-samples resource_pack/models/entity/humanoid.custom.geo.json:
// exact names and parents, with the rest translations measured in the user's
// 1.26.60.5 stock player log. Do not infer topology for arbitrary mob rigs.
struct StockEdge{std::string_view name,parent;std::array<float,3> translation;};
inline constexpr std::array<StockEdge,17> stockEdges{{
 {"root","",{0,-24,0}},{"waist","root",{0,12,0}},{"body","waist",{0,12,0}},
 {"head","body",{0,0,0}},{"cape","body",{0,0,3}},{"hat","head",{0,0,0}},
 {"leftarm","body",{5,-2,0}},{"leftsleeve","leftarm",{0,0,0}},{"leftitem","leftarm",{1,-7,1}},
 {"rightarm","body",{-5,-2,0}},{"rightsleeve","rightarm",{0,0,0}},{"rightitem","rightarm",{-1,-7,1}},
 {"leftleg","root",{1.9f,12,0}},{"leftpants","leftleg",{0,0,0}},
 {"rightleg","root",{-1.9f,12,0}},{"rightpants","rightleg",{0,0,0}},
 {"jacket","body",{0,0,0}}
}};
// Bedrock 1.26.60.05 exposes two additional player layers. Only accept
// the measured sets and rest pivots. Clothing and armor inherit rotations.
inline constexpr std::array<StockEdge,26> layeredEdges{{
 {"root","",{0,-24,0}},{"waist","root",{0,12,0}},{"body","waist",{0,12,0}},
 {"head","body",{}},{"leftarm","body",{5,-2,0}},{"rightarm","body",{-5,-2,0}},
 {"leftitem","leftarm",{1,-7,0}},{"rightitem","rightarm",{-1,-7,0}},
 {"leftleg","root",{1.9f,12,0}},{"rightleg","root",{-1.9f,12,0}},
 {"leftboot","leftleg",{}},{"rightboot","rightleg",{}},{"helmet","head",{}},
 {"belt","body",{}},{"bodyarmor","body",{}},{"leftarmarmor","leftarm",{}},
 {"rightarmarmor","rightarm",{}},{"leftlegging","leftleg",{}},{"rightlegging","rightleg",{}},
 {"leftsock","leftleg",{}},{"rightsock","rightleg",{}},{"jacket","body",{}},
 {"leftpants","leftleg",{}},{"rightpants","rightleg",{}},{"leftsleeve","leftarm",{}},{"rightsleeve","rightarm",{}}
}};
inline constexpr auto hatEdges=[]{
 std::array<StockEdge,22> edges{};
 std::copy_n(layeredEdges.begin(),21,edges.begin());
 edges.back()={"hat","head",{}};
 return edges;
}();
template<std::size_t n>
inline bool matchEdges(std::array<StockEdge,n> const& edges,std::span<const adapter::Bone> target,hierarchy::Parents& out){
 if(target.size()!=n)return false;
 std::array<hierarchy::Bone,n> registry{},bones{};
 for(std::size_t i=0;i<n;++i){
  auto const& e=edges[i];
  int p=-1;
  if(!e.parent.empty()){
   auto it=std::find_if(edges.begin(),edges.end(),[&](auto const& x){return x.name==e.parent;});
   if(it==edges.end())return false;
   p=static_cast<int>(it-edges.begin());
  }
  registry[i]={e.name,p};
  auto const& b=target[i];bones[i]={b.name,b.parent};
  auto edge=std::find_if(edges.begin(),edges.end(),[&](auto const& x){return x.name==b.name;});
  if(edge==edges.end())return false;
  for(unsigned j=0;j<9;++j){
   float expected=j<3?edge->translation[j]:(j<6?0.f:1.f);
   if(!std::isfinite(b.rest[j])||std::abs(b.rest[j]-expected)>0.001f)return false;
  }
 }
 return hierarchy::resolve(registry,bones,out);
}
inline bool stockParents(std::span<const adapter::Bone> target,hierarchy::Parents& out){
 return matchEdges(stockEdges,target,out)||matchEdges(layeredEdges,target,out)||matchEdges(hatEdges,target,out);
}
inline bool restCompatible(std::span<const adapter::Bone> bones){
 if(bones.size()!=mapping.size())return false;
 for(auto const& b:bones){
  for(auto v:b.rest)if(!std::isfinite(v))return false;
  for(auto v:b.current)if(!std::isfinite(v))return false;
  for(unsigned i=3;i<6;++i)if(std::abs(b.rest[i])>0.001f)return false;
  for(unsigned i=6;i<9;++i)if(std::abs(b.rest[i]-1)>0.001f||std::abs(b.current[i]-1)>0.001f)return false;
 }
 return true;
}
// Animation-pack interoperability: only write the calibrated humanoid
// channels. Extra facial, cosmetic, clothing or accessory joints are
// retained as stock animation channels. Require actual resolved topology;
// no inferred parent for any unknown bone and no arbitrary joint aliases.
inline std::optional<adapter::Profile> makeCompatible(std::span<const adapter::Bone> target,rig::Rig const& source){
 auto n=target.size();
 if(n<10||n>hierarchy::maxBones||source.name!="entity/biped")return {};
 hierarchy::Parents order{},inverse{};inverse.fill(-1);
 for(std::size_t i=0;i<n;++i){
  auto const& b=target[i];
  if(b.name.empty()||b.parent< -1||b.parent>=static_cast<int>(n)||b.parent==static_cast<int>(i))return {};
  if((b.parent==-1)!=(b.name=="root"))return {};
  for(std::size_t j=0;j<i;++j)if(target[j].name==b.name)return {};
 }
 auto find=[&](std::string_view name)->int{
  for(std::size_t i=0;i<n;++i)if(target[i].name==name)return static_cast<int>(i);
  return -1;
 };
 hierarchy::Parents measured{};
 bool layered=(n==22||n==26)&&stockParents(target,measured);
 // Every mapped core channel must have the measured stock rest transform
 // and direct parent; extra joints must not interpose in these chains.
 for(auto const& m:mapping)if(!m.source.empty()||m.target=="root"){
  auto i=find(m.target);if(i<0)return {};
  auto e=std::find_if(stockEdges.begin(),stockEdges.end(),[&](auto const& v){return v.name==m.target;});
  if(e==stockEdges.end())return {};
  auto const& b=target[static_cast<std::size_t>(i)];
  auto parent=e->parent.empty()?-1:find(e->parent);
  if((!e->parent.empty()&&parent<0)||b.parent!=parent)return {};
  for(unsigned j=0;j<9;++j){
   auto expected=j<3?e->translation[j]:(j<6?0.f:1.f);
   if(layered&&j==2&&(m.target=="leftitem"||m.target=="rightitem"))expected=0;
   if(!std::isfinite(b.rest[j])||std::abs(b.rest[j]-expected)>.001f)return {};
   if(!std::isfinite(b.current[j])||(j>=6&&std::abs(b.current[j]-1)>.001f))return {};
  }
 }
 adapter::Profile p;p.slot=1;p.radiansPerUnit=std::numbers::pi/180.;p.anchorStockRoot=true;p.basis.m[0]=-1;
 for(std::size_t j=0;j<n;++j){
  int found=-1;
  for(std::size_t i=0;i<n;++i)if(inverse[i]<0&&(target[i].parent<0||inverse[static_cast<std::size_t>(target[i].parent)]>=0)){found=static_cast<int>(i);break;}
  if(found<0)return {};
  auto i=static_cast<std::size_t>(found);inverse[i]=static_cast<int>(j);order[j]=found;
  auto const& b=target[i];int joint=-1;
  auto m=std::find_if(mapping.begin(),mapping.end(),[&](auto const& v){return v.target==b.name;});
  if(m!=mapping.end()&&!m->source.empty()){
   auto it=std::find_if(source.joints.begin(),source.joints.end(),[&](auto const& v){return v.name==m->source;});
   if(it==source.joints.end()||it->sourceId>=source.joints.size())return {};
   joint=static_cast<int>(it->sourceId);
  }
  p.bones.push_back({std::string(b.name),b.parent<0?-1:inverse[static_cast<std::size_t>(b.parent)],joint});
 }
 return p;
}
inline bool compatibleRest(adapter::Profile const& p,std::span<const adapter::Bone> bones){
 if(p.bones.size()!=bones.size())return false;
 for(std::size_t i=0;i<bones.size();++i){
  auto const& b=bones[i];
  for(auto v:b.rest)if(!std::isfinite(v))return false;
  for(auto v:b.current)if(!std::isfinite(v))return false;
  if(p.bones[i].source<0&&p.bones[i].name!="root")continue;
  for(unsigned j=3;j<6;++j)if(std::abs(b.rest[j])>.001f)return false;
  for(unsigned j=6;j<9;++j)if(std::abs(b.rest[j]-1)>.001f||std::abs(b.current[j]-1)>.001f)return false;
 }
 return true;
}

// Java's source has a separate articulated forearm (Hand_R/L). The stock
// Bedrock arm is rigid. Project its model-space direction from the shoulder
// pivot (Arm_R/L) to the anatomical wrist, keeping upper-arm twist as far as
// possible. This is a visual adaptation only: never mutate collider poses.
// Retain each original tool skin matrix so parent compensation preserves
// the intended global weapon orientation rather than applying elbow twice.
inline std::optional<pose::Matrix> alignDirections(pose::Vec from,pose::Vec to){
 using namespace collision;
 auto a=std::sqrt(dot(from,from)),b=std::sqrt(dot(to,to));
 if(!std::isfinite(a)||!std::isfinite(b)||a<1e-6||b<1e-6)return {};
 from=from*(1/a);to=to*(1/b);
 auto d=std::clamp(dot(from,to),-1.,1.);
 auto axis=cross(from,to);
 if(d>1-1e-10)return pose::Matrix{};
 if(d< -1+1e-10){
  auto ref=std::abs(from.x)<.8?Vec{1,0,0}:Vec{0,1,0};
  axis=cross(from,ref);auto l=std::sqrt(dot(axis,axis));axis=axis*(1/l);
  return pose::matrix({{}, {axis.x,axis.y,axis.z,0},{1,1,1}});
 }
 return pose::matrix({{}, {axis.x,axis.y,axis.z,1+d},{1,1,1}});
}
struct RigidArms{
 std::array<std::size_t,4> arm{},tool{};
 std::array<pose::Vec,4> bindDirection{},distalLocal{};
 std::size_t pelvis{},waist{},chest{},neck{};
 pose::Vec spineDirection{};
};
inline std::optional<RigidArms> rigidArms(rig::Rig const& r,bool enderman=false){
 if(r.name!="entity/biped"&&!(enderman&&r.name=="entity/enderman"))return {};
 RigidArms out;
 auto find=[&](std::string_view name){return std::find_if(r.joints.begin(),r.joints.end(),[&](auto const& j){return j.name==name;});};
 auto pelvis=find("Root"),waist=find("Torso"),chest=find("Chest"),neck=find("Head");
 if(pelvis==r.joints.end()||waist==r.joints.end()||chest==r.joints.end()||neck==r.joints.end())return {};
 auto index=[&](auto j){return static_cast<std::size_t>(j-r.joints.begin());};
 out.pelvis=index(pelvis);out.waist=index(waist);out.chest=index(chest);out.neck=index(neck);
 if(pelvis->parent!=-1||waist->parent!=static_cast<int>(out.pelvis)||
    chest->parent!=static_cast<int>(out.waist)||neck->parent!=static_cast<int>(out.chest))return {};
 auto pb=source::inverseAffine(pelvis->inverseGlobalBind),nb=source::inverseAffine(neck->inverseGlobalBind);
 if(!pb||!nb)return {};
 out.spineDirection=pose::transformPoint(*nb,{})-pose::transformPoint(*pb,{});
 if(!collision::finite(out.spineDirection)||collision::dot(out.spineDirection,out.spineDirection)<.01)return {};
 for(unsigned side=0;side<4;++side){
  auto a=find(side==0?"Arm_R":side==1?"Arm_L":side==2?"Thigh_R":"Thigh_L"),t=find(side==0?"Hand_R":side==1?"Hand_L":side==2?"Leg_R":"Leg_L");
  if(a==r.joints.end()||t==r.joints.end()||a->sourceId>=r.joints.size()||t->sourceId>=r.joints.size())return {};
  auto ab=source::inverseAffine(a->inverseGlobalBind),tb=source::inverseAffine(t->inverseGlobalBind);
  if(!ab||!tb)return {};
  auto proximal=pose::transformPoint(*ab,{}),distal=pose::transformPoint(*tb,{});
  // Hand_R/L are elbow pivots: source bind shoulder-to-elbow is 4.8
  // model pixels. Tool_R/L sit forward of the wrist and must not aim the
  // limb. Leg_R/L are knee pivots (5.995 pixels from hip). Extrapolate
  // each equal-length lower segment along its own bind axis to the
  // anatomical wrist/ankle. Keep the independent source weapon matrix.
  auto segment=distal-proximal;
  if(t->parent!=static_cast<int>(a-r.joints.begin()))return {};
  if(!collision::finite(segment)||collision::dot(segment,segment)<.01)return {};
  distal=distal+segment;out.distalLocal[side]=pose::transformPoint(t->inverseGlobalBind,distal);
  auto d=distal-proximal;
  if(!collision::finite(d)||collision::dot(d,d)<.01)return {};
  out.arm[side]=static_cast<std::size_t>(a-r.joints.begin());out.tool[side]=static_cast<std::size_t>(t-r.joints.begin());out.bindDirection[side]=d;
 }
 return out;
}
// Models with their own elbows and knees only need the trunk fitted.
inline bool projectRigidArms(RigidArms const& map,rig::Rig const& r,rig::Sample& sample,bool limbs=true){
 std::array<pose::Matrix,4> projected{};
 for(unsigned side=0;side<4;++side){
  auto a=map.arm[side],t=map.tool[side];if(a>=r.joints.size()||t>=r.joints.size())return false;
  auto id=r.joints[a].sourceId;if(id>=r.joints.size())return false;
  auto rot=retarget::rotation(sample.skin[id],false,true);if(!rot)return false;
  auto from=pose::transformPoint(*rot,map.bindDirection[side]);
  auto to=pose::transformPoint(sample.model[t],map.distalLocal[side])-pose::transformPoint(sample.model[a],{});
  auto correction=alignDirections(from,to);
  // A folded limb has no stable direction; retain its original rotation.
  projected[side]=correction?pose::multiply(*correction,*rot):*rot;
 }
 // Bedrock's waist rotates at the hip, while its single body cube
 // hangs 12 pixels below the body pivot. Independent global rotations
 // for waist and body can move the bottom of that cube off the hips.
 // Fit a single rigid pelvis-to-neck axis, using chest rotation for
 // twist, and apply the same model-space delta to waist and body.
 // Leave the original head, arm sockets, weapon and collider data intact.
 auto n=r.joints.size();
 if(map.pelvis>=n||map.waist>=n||map.chest>=n||map.neck>=n)return false;
 auto waistId=r.joints[map.waist].sourceId,chestId=r.joints[map.chest].sourceId;
 if(waistId>=n||chestId>=n)return false;
 auto spine=retarget::rotation(sample.skin[chestId],false,true);if(!spine)return false;
 auto from=pose::transformPoint(*spine,map.spineDirection);
 auto to=pose::transformPoint(sample.model[map.neck],{})-pose::transformPoint(sample.model[map.pelvis],{});
 auto correction=alignDirections(from,to);if(!correction)return false;
 auto trunk=pose::multiply(*correction,*spine);
 if(limbs)for(unsigned side=0;side<4;++side)sample.skin[r.joints[map.arm[side]].sourceId]=projected[side];
 sample.skin[waistId]=trunk;sample.skin[chestId]=trunk;
 return true;
}
// Single-entry per-render-thread profile cache. Own names and rest data;
// never retain actor/model pointers or string_views into engine storage.
// Revalidate exact topology and bind transforms on every hit.
class ProfileCache{
 struct BoneKey{std::string name;int parent{};std::array<float,9> rest{};};
 std::vector<BoneKey> keys_;
 std::optional<adapter::Profile> profile_;
 hierarchy::Parents order_{};
 unsigned generation_{};
public:
 void clear(){keys_.clear();profile_.reset();generation_=0;}
 adapter::Profile const* get(std::span<const adapter::Bone> target,rig::Rig const& source,unsigned generation,hierarchy::Parents& order){
  if(!generation||target.empty()||target.size()>hierarchy::maxBones){clear();return nullptr;}
  bool same=generation==generation_&&keys_.size()==target.size();
  if(same)for(std::size_t i=0;i<target.size();++i){
   auto const& b=target[i];auto const& k=keys_[i];
   if(b.name!=k.name||b.parent!=k.parent||b.rest!=k.rest){same=false;break;}
  }
  if(!same){
   clear();
   auto candidate=makeCompatible(target,source);
   if(!candidate)return nullptr;
   std::array<hierarchy::Bone,hierarchy::maxBones> actual{},mapped{};
   for(std::size_t i=0;i<target.size();++i){actual[i]={target[i].name,target[i].parent};mapped[i]={candidate->bones[i].name,candidate->bones[i].parent};}
   if(!hierarchy::order({actual.data(),target.size()},{mapped.data(),target.size()},order_))return nullptr;
   keys_.reserve(target.size());
   for(auto const& b:target)keys_.push_back({std::string(b.name),b.parent,b.rest});
   profile_=std::move(candidate);generation_=generation;
  }
  if(!profile_)return nullptr;
  // Current pose is intentionally not cached, including dynamic scale.
  for(std::size_t i=0;i<target.size();++i){
   auto const& b=target[static_cast<std::size_t>(order_[i])];
   for(float v:b.current)if(!std::isfinite(v))return nullptr;
   if(profile_->bones[i].source>=0||profile_->bones[i].name=="root")for(unsigned j=6;j<9;++j)if(std::abs(b.current[j]-1)>.001f)return nullptr;
  }
  order=order_;return &*profile_;
 }
};

}
