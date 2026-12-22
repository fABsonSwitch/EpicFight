#include "stock_preview.hpp"
#include <cassert>
using namespace epic;
int main(){
 using H=hierarchy::Bone;
 std::array<H,17> b{{{"rightitem",6},{"head",5},{"root",-1},{"waist",2},{"leftleg",3},{"body",3},{"rightarm",5},{"leftarm",5},{"leftitem",7},{"rightleg",3},{"cape",5},{"jacket",5},{"leftpants",4},{"rightpants",9},{"leftsleeve",7},{"rightsleeve",6},{"hat",1}}};
 rig::Rig r;r.name="entity/biped";
 for(auto const& m:stockpreview::mapping)if(!m.source.empty()){rig::Joint j;j.name=m.source;j.sourceId=static_cast<unsigned>(r.joints.size());r.joints.push_back(j);}
 auto verifyLayer=[&](auto const& edges){
  std::vector<adapter::Bone> layer(edges.size());
  for(size_t i=0;i<edges.size();++i){
   auto& bone=layer[i];bone.name=edges[i].name;bone.parent=-2;
   for(unsigned j=0;j<3;++j){bone.rest[j]=edges[i].translation[j];bone.rest[j+6]=1;}
   bone.current=bone.rest;
  }
  hierarchy::Parents parents{};
  assert(stockpreview::stockParents(layer,parents));
  for(size_t i=0;i<edges.size();++i)layer[i].parent=parents[i];
  assert(stockpreview::makeCompatible(layer,r));
  layer[6].rest[2]=.5f;
  assert(!stockpreview::stockParents(layer,parents));
  assert(!stockpreview::makeCompatible(layer,r));
 };
 verifyLayer(stockpreview::layeredEdges);verifyLayer(stockpreview::hatEdges);
 auto p=stockpreview::make(b,r);assert(p&&p->bones.size()==17&&p->slot==1&&p->basis.m[0]==-1&&p->anchorStockRoot&&p->bones[0].name=="root"&&p->bones[0].source<0);
 std::array<hierarchy::Bone,17> names{};
 for(std::size_t i=0;i<17;++i)names[i]={p->bones[i].name,p->bones[i].parent};
 hierarchy::Parents order{};assert(hierarchy::order(b,names,order));
 std::array<adapter::Bone,17> input{};
 for(std::size_t i=0;i<17;++i){input[i].name=names[i].name;input[i].parent=names[i].parent;input[i].current[6]=input[i].current[7]=input[i].current[8]=1;input[i].rest=input[i].current;}
 assert(stockpreview::restCompatible(input));
 std::array<pose::Matrix,10> skin{};
 auto arm=std::find_if(r.joints.begin(),r.joints.end(),[](auto const& j){return j.name=="Arm_R";});
 assert(arm!=r.joints.end());skin[arm->sourceId]=adapter::euler({.4,0,0});
 adapter::Result out;assert(adapter::evaluate(*p,input,skin,out));
 assert(!out.write[0]);
 bool moved=false;for(std::size_t i=0;i<17;++i)if(names[i].name=="rightarm"){assert(out.write[i]);moved=std::abs(out.rotation[i][0])>1;}
 assert(moved);
 // Regression: actual source sword weapon socket drift exceeded 1e-5
 // on every sampled pose. Synthetic near-rigid matrix models that failure.
 auto tool=std::find_if(r.joints.begin(),r.joints.end(),[](auto const& j){return j.name=="Tool_R";});
 assert(tool!=r.joints.end());
 auto& toolSkin=skin[tool->sourceId];toolSkin.m[1]=.000685;
 assert(!retarget::rotation(toolSkin));
 assert(adapter::evaluate(*p,input,skin,out));
 toolSkin.m[1]=.02;assert(!adapter::evaluate(*p,input,skin,out));
 toolSkin=pose::Matrix{};

 input[0].current[6]=0;assert(!stockpreview::restCompatible(input));
 b[0].parent=-2;assert(!stockpreview::make(b,r));b[0].parent=7;assert(!stockpreview::make(b,r));b[0].parent=6;
 b[1].name="custom";assert(!stockpreview::make(b,r));
 // All live parent indices unresolved: recover only exact measured stock rig.
 std::array<adapter::Bone,17> live{};
 for(std::size_t i=0;i<17;++i){
  auto const& e=stockpreview::stockEdges[16-i];live[i].name=e.name;live[i].parent=-2;
  for(unsigned j=0;j<3;++j)live[i].rest[j]=e.translation[j];
  live[i].rest[6]=live[i].rest[7]=live[i].rest[8]=1;
 }
 hierarchy::Parents recovered{};assert(stockpreview::stockParents(live,recovered));
 for(std::size_t i=0;i<17;++i){
  auto const& e=stockpreview::stockEdges[16-i];
  assert(e.parent.empty()?recovered[i]==-1:live[static_cast<std::size_t>(recovered[i])].name==e.parent);
 }
 live[0].rest[0]+=1;assert(!stockpreview::stockParents(live,recovered));
 live[0].rest[0]-=1;live[0].parent=-1;assert(!stockpreview::stockParents(live,recovered));

 // A resource pack may add facial, cloth or accessory joints without
 // changing the calibrated combat skeleton. Their rotation must survive.
 live[0].parent=-2;assert(stockpreview::stockParents(live,recovered));
 std::array<adapter::Bone,20> extended{};
 for(std::size_t i=0;i<17;++i){extended[i]=live[i];extended[i].parent=recovered[i];extended[i].current=extended[i].rest;}
 auto index=[&](std::string_view name){for(int i=0;i<17;++i)if(extended[i].name==name)return i;return -1;};
 extended[17]={"facial_blink",index("head"),{0,0,0,12,0,0,1,1,1},{0,0,0,0,0,0,1,1,1}};
 extended[18]={"cosmetic_tail",index("body"),{0,0,0,0,32,0,1,1,1},{0,0,0,0,0,0,1,1,1}};
 extended[19]={"extra_cloth",18,{0,0,0,0,0,20,.8f,1,1},{0,0,0,0,0,0,1,1,1}};
 auto pack=stockpreview::makeCompatible(extended,r);assert(pack&&pack->bones.size()==20);
 std::array<adapter::Bone,20> ordered{};
 for(std::size_t i=0;i<20;++i){
  auto const& e=pack->bones[i];auto j=std::find_if(extended.begin(),extended.end(),[&](auto const& v){return v.name==e.name;});
  assert(j!=extended.end());ordered[i]=*j;ordered[i].parent=e.parent;
 }
 assert(stockpreview::compatibleRest(*pack,ordered));
 assert(adapter::evaluate(*pack,ordered,skin,out));
 for(std::size_t i=0;i<20;++i){
  if(pack->bones[i].source<0)assert(!out.write[i]);else assert(out.write[i]);
 }
 auto saved=extended[17];extended[17].parent=-2;assert(!stockpreview::makeCompatible(extended,r));
 extended[17]=saved;extended[17].parent=19;extended[19].parent=17;assert(!stockpreview::makeCompatible(extended,r));
 extended[17]=saved;extended[19].parent=18;
 auto right=index("rightarm");extended[right].parent=17;assert(!stockpreview::makeCompatible(extended,r));
 extended[right].parent=index("body");extended[right].rest[0]+=.5f;assert(!stockpreview::makeCompatible(extended,r));

 // Rigid projection rotates the complete arm direction, including an
 // opposite endpoint, without modifying source collider samples.
 auto align=stockpreview::alignDirections({0,-1,0},{1,0,0});assert(align);
 auto end=pose::transformPoint(*align,{0,-1,0});assert(std::abs(end.x-1)<1e-6&&std::abs(end.y)<1e-6);
 auto opposite=stockpreview::alignDirections({0,-1,0},{0,1,0});assert(opposite);
 assert(std::abs(pose::transformPoint(*opposite,{0,-1,0}).y-1)<1e-6);
 assert(!stockpreview::alignDirections({},{1,0,0}));
 // Anatomical wrist projection must not depend on the weapon socket.
 // Construct the actual parent relationship (upper arm -> elbow -> tool)
 // and equivalent legs, with equal-length upper/lower segments.
 rig::Rig anatomy;anatomy.name="entity/biped";
 auto addJoint=[&](std::string name,int parent,pose::Vec offset){
  rig::Joint joint;joint.name=std::move(name);joint.parent=parent;joint.sourceId=static_cast<unsigned>(anatomy.joints.size());
  joint.bind=*pose::matrix({offset,{},{1,1,1}});
  auto global=joint.bind;
  if(parent>=0)global=pose::multiply(*source::inverseAffine(anatomy.joints[static_cast<std::size_t>(parent)].inverseGlobalBind),joint.bind);
  joint.inverseGlobalBind=*source::inverseAffine(global);
  anatomy.joints.push_back(joint);return static_cast<int>(joint.sourceId);
 };
 auto root=addJoint("Root",-1,{0,0,0});
 auto waistJoint=addJoint("Torso",root,{0,.05,0});
 auto chestJoint=addJoint("Chest",waistJoint,{0,.3,0});
 auto neckJoint=addJoint("Head",chestJoint,{0,.4,0});
 for(auto side:{"R","L"}){
  auto upper=addJoint(std::string("Arm_")+side,root,{0,0,0});
  auto elbow=addJoint(std::string("Hand_")+side,upper,{0,-.3,0});
  addJoint(std::string("Tool_")+side,elbow,{0,-.27,.03});
  auto thigh=addJoint(std::string("Thigh_")+side,root,{0,0,0});
  addJoint(std::string("Leg_")+side,thigh,{0,-.375,0});
 }
 auto rigid=stockpreview::rigidArms(anatomy);assert(rigid);
 rig::BoundClip empty;empty.tracks.resize(anatomy.joints.size());rig::Sample anatomical;
 assert(rig::evaluate(anatomy,empty,0,anatomical));
 auto other=anatomical;
 for(std::size_t i=0;i<anatomy.joints.size();++i)if(anatomy.joints[i].name.starts_with("Tool_")){
  other.model[i].m[3]+=.4;other.model[i].m[7]+=.2;other.skin[anatomy.joints[i].sourceId]=adapter::euler({1,0,0});
 }
 assert(stockpreview::projectRigidArms(*rigid,anatomy,anatomical));
 assert(stockpreview::projectRigidArms(*rigid,anatomy,other));
 for(auto index:rigid->arm)assert(anatomical.skin[anatomy.joints[index].sourceId].m==other.skin[anatomy.joints[index].sourceId].m);
 for(std::size_t i=0;i<anatomy.joints.size();++i)if(anatomy.joints[i].name.starts_with("Tool_"))assert(other.skin[anatomy.joints[i].sourceId].m==adapter::euler({1,0,0}).m);
 // Articulated spine: the target 12-pixel waist->body chain must
 // remain connected to the bottom of its rigid torso cube.
 auto bent=empty;
 bent.tracks[static_cast<std::size_t>(waistJoint)]={{0,{{},{0,0,std::sin(.2),std::cos(.2)},{1,1,1}}}};
 bent.tracks[static_cast<std::size_t>(chestJoint)]={{0,{{},{0,0,std::sin(-.1),std::cos(-.1)},{1,1,1}}}};
 rig::Sample flex;assert(rig::evaluate(anatomy,bent,0,flex));
 auto headBefore=flex.skin[static_cast<std::size_t>(neckJoint)];
 auto rawModel=flex.model;
 auto axis=pose::transformPoint(flex.model[static_cast<std::size_t>(neckJoint)],{})-pose::transformPoint(flex.model[static_cast<std::size_t>(root)],{});
 auto length=[](pose::Vec v){return std::sqrt(collision::dot(v,v));};
 assert(stockpreview::projectRigidArms(*rigid,anatomy,flex));
 auto const& w=flex.skin[static_cast<std::size_t>(waistJoint)];auto const& c=flex.skin[static_cast<std::size_t>(chestJoint)];
 assert(w.m==c.m&&flex.skin[static_cast<std::size_t>(neckJoint)].m==headBefore.m);
 auto direction=pose::transformPoint(c,rigid->spineDirection);
 assert(length(direction*(1/length(direction))-axis*(1/length(axis)))<1e-6);
 auto seam=pose::transformPoint(w,{0,12,0})-pose::transformPoint(c,{0,12,0});
 assert(length(seam)<1e-8);
 for(std::size_t i=0;i<anatomy.joints.size();++i)assert(flex.model[i].m==rawModel[i].m);
 // Cache owns its keys, validates rest changes, and never reuses stale
 // mappings when the world/mod generation or current pose changes.
 extended[right].rest[0]-=.5f;
 stockpreview::ProfileCache cache;hierarchy::Parents cachedOrder{};
 auto first=cache.get(extended,r,1,cachedOrder);assert(first);
 extended[17].current[3]+=2;
 assert(cache.get(extended,r,1,cachedOrder)==first);
 // Root is not written, but it anchors mapped children: cached and cold
 // lookups must both reject non-unit root scale.
 auto rootIndex=index("root");assert(rootIndex>=0);
 extended[rootIndex].current[6]=.5f;
 assert(!stockpreview::makeCompatible(extended,r));
 assert(!cache.get(extended,r,1,cachedOrder));
 extended[rootIndex].current[6]=1;
 assert(cache.get(extended,r,1,cachedOrder)==first);
 extended[right].current[6]=0;
 assert(!cache.get(extended,r,1,cachedOrder));
 extended[right].current[6]=1;
 assert(cache.get(extended,r,1,cachedOrder));
 extended[right].rest[0]+=.25f;
 assert(!cache.get(extended,r,1,cachedOrder));
 extended[right].rest[0]-=.25f;
 assert(cache.get(extended,r,2,cachedOrder));
 assert(!cache.get(extended,r,0,cachedOrder));
}
