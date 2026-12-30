#pragma once
#include "weapon_preview.hpp"
#include "sword_reference.hpp"
#include <istream>

namespace epic::trail {
using collision::Vec;
struct Skin {
 int texture=-1,life{},steps{},r=-1,g=-1,b=-1;
 bool endpoints{};
 Vec base,tip;
 bool read(std::istream& in){
  auto point=[](Vec p){return collision::finite(p)&&collision::dot(p,p)<=100;};
  return (in>>texture>>life>>steps>>r>>g>>b>>endpoints
          >>base.x>>base.y>>base.z>>tip.x>>tip.y>>tip.z)&&
         texture>=-1&&texture<=1&&life>=0&&life<=32&&steps>=0&&steps<=16&&
         r>=-1&&g>=-1&&b>=-1&&r<=255&&g<=255&&b<=255&&point(base)&&point(tip);
 }
 bool complete()const{return texture>=0&&life>0&&steps>0&&r>=0&&g>=0&&b>=0&&endpoints;}
 Skin apply(Skin const& change)const{
  auto result=*this;
  if(change.texture>=0)result.texture=change.texture;
  if(change.life)result.life=change.life;
  if(change.steps)result.steps=change.steps;
  if(change.r>=0){result.r=change.r;result.g=change.g;result.b=change.b;}
  if(change.endpoints){result.endpoints=true;result.base=change.base;result.tip=change.tip;}
  return result;
 }
};
struct Window {
 std::string path,joint;
 double start{},end{},fade{};
 Skin patch;
};
struct Item {std::string name;Skin skin;};
struct Registry {
 std::vector<Item> items;
 std::vector<Window> windows;
 // Bedrock addition. The Vindicator has no Java particle metadata. Keep
 // its own contact timing, with the six-tick life of mob_onehand1/2.
 void addVindicatorAxes(std::span<reference::SwordPhase const> phases){
  Skin axe;
  axe.life=6;
  for(auto const& phase:phases)
   windows.push_back({std::string(phase.clip),"Tool_R",phase.preDelay,phase.contact,-1.,axe});
 }
 bool load(std::istream& in){
  int count,clips;
  if(!(in>>count>>clips)||count!=44||clips!=89)return false;
  Registry next;
  next.items.resize(count);next.windows.resize(clips);
  for(auto& i:next.items)
   if(!(in>>i.name)||!i.skin.read(in)||!i.skin.complete())return false;
  for(auto& w:next.windows){
   if(!(in>>w.path>>w.joint>>w.start>>w.end>>w.fade)||!w.patch.read(in)||
      (w.joint!="Tool_L"&&w.joint!="Tool_R"&&w.joint!="Root")||
      !(w.start>=0&&w.start<w.end&&w.end<10&&w.fade>=-1&&w.fade<10))return false;
  }
  std::string extra;
  if(in>>extra)return false;
  *this=std::move(next);return true;
 }
 Skin skin(std::string_view item)const{
  for(auto const& i:items)if(i.name==item)return i.skin;
  return {};
 }
};
struct Edge {double time;Vec base,tip;};
struct Strip {
 Skin skin;
 bool fixedFade{};
 std::vector<Edge> keys;
 int hand=-1;
 Vec localBase{},localTip{};
 // Particle edges trace a cubic spline. The weapon itself follows the
 // armature. Use that separate path to measure retargeting error.
 std::vector<Edge> sockets;
 weapons::Family blade=weapons::Family::unknown;
 unsigned minimumBlock{};
 double expiry()const{return keys.back().time+skin.life*.05;}
};
using Motion=std::vector<Strip>;
// A new animation stops emission. Already drawn edges continue to age
// for their own trailLifetime, including a partial final segment.
inline bool stopEmission(Strip& strip,double time){
 auto& keys=strip.keys;
 if(!std::isfinite(time)||keys.size()<2||time<=keys.front().time||time>=strip.expiry())return false;
 if(time>=keys.back().time)return true;
 auto end=std::lower_bound(keys.begin()+1,keys.end(),time,[](Edge const& e,double t){return e.time<t;});
 auto const& a=*(end-1);
 auto u=(time-a.time)/(end->time-a.time);
 *end={time,a.base+(end->base-a.base)*u,a.tip+(end->tip-a.tip)*u};
 keys.erase(end+1,keys.end());
 return true;
}
// AnimationTrailParticle appends segments 1 and 2 of a four-point
// cubic spline. Solve the three control pairs once per edge and tick.
struct Curve {
 Vec first,mid,last,a,b,c,d;
 Curve(Vec prev,Vec start,Vec middle,Vec end):first(start),mid(middle),last(end){
  auto rhs=(start*4.+middle*2.-(prev+start*2.)*.5)*(1./3.5);
  c=(middle*8.+end-rhs*2.)*(1./(7.-2./3.5));
  a=rhs-c*(1./3.5);
  b=middle*2.-c;
  d=(c+end)*.5;
 }
 Vec at(double u)const{
  auto segment=[](Vec p,Vec q,Vec r,Vec s,double t){
   double v=1.-t;
   return p*(v*v*v)+q*(3.*t*v*v)+r*(3.*t*t*v)+s*(t*t*t);
  };
  return u<=.5?segment(first,a,b,mid,2.*u):segment(mid,c,d,last,2.*u-1.);
 }
};
// Sample both outer edges from the same source joint and animation clock.
// The host already moves the player, so exclude root travel from the socket.
inline Motion build(Registry const& registry,rig::Rig const& rig,weaponpreview::Catalog const& catalog,
 std::string_view path,std::string_view main,std::string_view off,double link,double rate,double offset=0,bool swordmaster=false){
 Motion result;
 auto index=catalog.find(path);
 if(!index||!(rate>.01&&rate<=32)||!(link>=0&&link<=5)||!(offset>=0&&offset<10))return result;
 auto const& entry=catalog.entries()[*index];
 // The player exporter removes horizontal root travel even when the clip
 // also has a Coord track. Mob rigs and root-bound effects keep their own basis.
 bool const anchored=path.starts_with("biped/skill/")||
                     (path.starts_with("biped/combat/")&&!path.starts_with("biped/combat/mob_"));
 for(auto const& w:registry.windows){
  if(w.path!=weapons::asset(path)||w.end<=offset)continue;
  if(path.starts_with("illager/swing_axe")&&weapons::classify(main)!=weapons::Family::AXE)continue;
  auto item=w.joint=="Tool_L"?off:main;
  auto skin=registry.skin(item).apply(w.patch);
  if(!skin.complete())continue;
  // Both Java versions extend the resolved particle by two ticks.
  // A phase-specific katana texture survives the passive modifier.
  bool enhanced=swordmaster&&weapons::swordmasterWeapon(weapons::classify(item));
  if(enhanced){
   skin.life+=2;
   if(skin.texture==0)skin.texture=2;
  }
  auto joint=std::find_if(rig.joints.begin(),rig.joints.end(),[&](auto const& j){return j.name==w.joint;});
  if(joint==rig.joints.end())continue;
  auto id=std::size_t(joint-rig.joints.begin());
  auto start=std::max(offset,w.start);
  auto elapsed=[&](double t){return link+(t-offset)/rate;};
  // The clock advances in game ticks, irrespective of attack speed.
  // Keep the true boundary when a window starts between tick samples.
  double begin=elapsed(start),end=elapsed(w.end);
  double tick=link+.05*std::floor((begin-link)*20.+1.e-6);
  tick=std::min(tick,begin);
  if(end<=begin||end-tick>10.)continue;
  Strip strip{skin,w.fade>=0,{}};
  if(enhanced)strip.minimumBlock=10;
  if(w.joint!="Root"){
   auto bind=source::inverseAffine(joint->inverseGlobalBind);
   if(!bind)continue;
   strip.hand=w.joint=="Tool_L"?1:0;
   if(!strip.hand&&item!="epicfight:bokken")strip.blade=weapons::classify(item);
   // The rendered item already includes the skin rotation. Its local
   // axis still needs the tool's rest rotation, around the grip pivot.
   auto point=[&](Vec p){
    auto v=pose::transformPoint(*bind,p)-pose::transformPoint(*bind,{});
    return Vec{-v.x,-v.y,v.z}*16.;
   };
   strip.localBase=point(skin.base);strip.localTip=point(skin.tip);
  }
  strip.keys.reserve(size_t(std::ceil((end-tick)*20.))*2*skin.steps+2);
  static thread_local epic::rig::Sample sample;
  auto edge=[&](double time,Edge& e){
   double t=std::clamp(offset+(time-link)*rate,offset,w.end);
   if(!epic::rig::evaluate(rig,entry.pose,float(t),sample))return false;
   auto const& matrix=sample.model[id];
   // The exported player rig subtracts horizontal root motion from its
   // waist and legs. Keep tool trails in the same frame, including skills
   // whose source clips still retain travel after pose evaluation.
   Vec travel{};
   if(strip.hand>=0&&anchored){
    travel=pose::transformPoint(sample.model.front(),{})-pose::transformPoint(rig.joints.front().bind,{});
    travel.y=0.;
   }
   e={time,pose::transformPoint(matrix,skin.base)-travel,pose::transformPoint(matrix,skin.tip)-travel};
   return collision::finite(e.base)&&collision::finite(e.tip);
  };
  Edge prev,first,mid,last;
  if(!edge(tick-.025,prev)||!edge(tick,first))continue;
  for(;tick<end-1.e-8;tick=last.time){
   double stop=std::min(tick+.05,end);
   if(!edge((tick+stop)*.5,mid)||!edge(stop,last))break;
   Curve inner(prev.base,first.base,mid.base,last.base);
   Curve outer(prev.tip,first.tip,mid.tip,last.tip);
   auto append=[&](double time){
    double u=std::clamp((time-tick)/(stop-tick),0.,1.);
    strip.keys.push_back({time,inner.at(u),outer.at(u)});
   };
   if(strip.keys.empty())append(begin);
   for(int i=1;i<=2*skin.steps;++i){
    double time=std::lerp(tick,stop,double(i)/(2*skin.steps));
    if(time>strip.keys.back().time+1.e-8)append(time);
   }
   // Java reuses the edge half an interpolation group behind the head.
   double back=1.-double(skin.steps/2)/(2*skin.steps);
   prev={0,inner.at(back),outer.at(back)};
   first=last;
  }
  if(tick<end-1.e-8||strip.keys.size()<2)continue;
  if(strip.hand>=0){
   // Resolve fast cuts between particle samples, even for a short
   // partial tick. Do this once per action, outside the render hook.
   int intervals=std::clamp(int(std::ceil((end-begin)*rate*240.)),1,2400);
   strip.sockets.reserve(intervals+1);
   for(int i=0;i<=intervals;++i){
    Edge socket;
    if(!edge(std::lerp(begin,end,double(i)/intervals),socket)){
     strip.sockets.clear();break;
    }
    strip.sockets.push_back(socket);
   }
  }
  result.push_back(std::move(strip));
 }
 return result;
}
struct Vertex {Vec p;double u,v,alpha;};
inline Vertex mix(Vertex a,Vertex b,double t){
 return {a.p+(b.p-a.p)*t,std::lerp(a.u,b.u,t),std::lerp(a.v,b.v,t),std::lerp(a.alpha,b.alpha,t)};
}
// Work in eye space (+Z forward). Clip the ribbon at the near plane
// before perspective division, including partially visible sweeps.
template<class Emit> void clip(std::array<Vertex,4> const& quad,Emit emit){
 constexpr double nearPlane=.05;
 std::array<Vertex,8> polygon{};
 unsigned n=0;
 auto a=quad.back();
 for(auto b:quad){
  if((a.p.z>=nearPlane)!=(b.p.z>=nearPlane))
   polygon[n++]=mix(a,b,(nearPlane-a.p.z)/(b.p.z-a.p.z));
  if(b.p.z>=nearPlane)polygon[n++]=b;
  a=b;
 }
 for(unsigned i=2;i<n;++i)emit(polygon[0],polygon[i-1],polygon[i]);
}
template<class Transform,class Emit> void ribbon(Strip const& strip,double time,Transform transform,Emit emit,
                                                 std::optional<Edge> const& measured={}){
 if(strip.keys.empty()||time<=strip.keys.front().time||time>=strip.expiry())return;
 auto life=strip.skin.life*.05;
 // Java normalizes U across the live edges. V runs from the tip
 // (0) to the grip (1). A fade_time marker freezes the emitted curve.
 auto end=strip.keys.back().time;
 auto tail=std::max(strip.keys.front().time,(strip.fixedFade?std::min(end,time):time)-life);
 auto head=std::min(time,end);
 if(head<=tail)return;
 auto remaining=std::clamp((strip.expiry()-time)/life,0.,1.);
 double fade=strip.fixedFade?std::ceil(remaining*strip.skin.life)/strip.skin.life:remaining;
 auto vertex=[&](Edge const& e,bool tip){
  double u=(e.time-tail)/(head-tail);
  return Vertex{transform(tip?e.tip:e.base,e.time,tip),u,tip?0.:1.,u*fade};
 };
 for(size_t i=1;i<strip.keys.size();++i){
  auto const& a=strip.keys[i-1];auto const& b=strip.keys[i];
  if(a.time>=time)break;
  if(b.time<=tail)continue;
  auto p=vertex(a,false),q=vertex(a,true),r=vertex(b,true),s=vertex(b,false);
  auto lo=std::max(0.,(tail-a.time)/(b.time-a.time));
  auto hi=std::min(1.,(head-a.time)/(b.time-a.time));
  auto at=[](Vertex a,Vertex b,double t){
   auto v=mix(a,b,t);
   v.u=std::clamp(v.u,0.,1.);
   v.alpha=std::clamp(v.alpha,0.,1.);
   return v;
  };
  auto tip=at(q,r,hi),base=at(p,s,hi);
  if(measured&&head>a.time&&head<=b.time&&std::abs(measured->time-head)<1.e-6){
   tip.p=measured->tip;
   base.p=measured->base;
  }
  clip({at(p,s,lo),at(q,r,lo),tip,base},emit);
 }
}
}
