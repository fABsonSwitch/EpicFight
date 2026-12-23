#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <optional>
namespace epic::collision {
struct Vec {
 double x{},y{},z{};
 constexpr Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
 constexpr Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
 constexpr Vec operator*(double s)const{return {x*s,y*s,z*s};}
};
constexpr double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
constexpr Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline bool finite(Vec v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
struct Box{Vec center,half;};
struct Pose{Vec position; std::array<Vec,3> axis{{{1,0,0},{0,1,0},{0,0,1}}};};
struct OBB{Vec center,half;std::array<Vec,3> axis;};
// ColliderPreset.SWORD: MultiOBBCollider(3,.4,.4,.7,0,0,-.35).
// These are source-space values. The caller must provide an already verified
// world-space Tool_R pose with matching basis/units; never use a guessed socket.
inline constexpr Vec swordHalf{.4,.4,.7},swordOffset{0,0,-.35};
inline OBB swordBox(Pose p){return {p.position+p.axis[2]*swordOffset.z,swordHalf,p.axis};}
inline bool validHalf(Vec v){return finite(v)&&v.x>=0&&v.y>=0&&v.z>=0;}
inline bool valid(OBB a){
 if(!finite(a.center)||!validHalf(a.half))return false;
 for(auto v:a.axis)if(!finite(v)||std::abs(dot(v,v)-1)>1e-5)return false;
 return std::abs(dot(a.axis[0],a.axis[1]))<1e-5&&std::abs(dot(a.axis[0],a.axis[2]))<1e-5&&std::abs(dot(a.axis[1],a.axis[2]))<1e-5;
}
// Source animation products contain small nonorthogonality from rounded
// exporter matrices and accumulated nonuniform scales. Only accept a
// near-orthogonal normalized frame, not arbitrary shear. Preserve handedness
// (including a reflected source-to-target basis). Never use for raw target
// geometry or generic collision validation.
inline constexpr double sourceAxisDriftLimit=.002;
inline std::optional<std::array<Vec,3>> repairSourceAxes(std::array<Vec,3> a){
 for(auto v:a)if(!finite(v)||std::abs(dot(v,v)-1)>1e-5)return {};
 for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)
  if(std::abs(dot(a[i],a[j]))>sourceAxisDriftLimit)return {};
 auto det=dot(cross(a[0],a[1]),a[2]);
 if(!std::isfinite(det)||std::abs(std::abs(det)-1)>1e-5)return {};
 auto x=a[0];auto y=a[1]-x*dot(x,a[1]);
 auto len=std::sqrt(dot(y,y));if(!std::isfinite(len)||len<1e-8)return {};
 y=y*(1/len);auto z=cross(x,y)*(det<0?-1.:1.);
 if(!valid({{}, {1,1,1},{x,y,z}}))return {};
 return std::array<Vec,3>{x,y,z};
}
// Full separating-axis test: 3 world axes, 3 weapon axes, 9 cross products.
// Geometrical primitive, not a claim of exact Java collision predicate parity.
inline bool intersects(OBB a,Box b){
 if(!valid(a)||!finite(b.center)||!validHalf(b.half))return false;
 constexpr std::array<Vec,3> world{{{1,0,0},{0,1,0},{0,0,1}}};
 Vec delta=b.center-a.center;
 auto separated=[&](Vec n){
  if(dot(n,n)<1e-18)return false;
  double ar=a.half.x*std::abs(dot(n,a.axis[0]))+a.half.y*std::abs(dot(n,a.axis[1]))+a.half.z*std::abs(dot(n,a.axis[2]));
  double br=b.half.x*std::abs(n.x)+b.half.y*std::abs(n.y)+b.half.z*std::abs(n.z);
  return std::abs(dot(delta,n))>ar+br+1e-9;
 };
 for(auto n:world)if(separated(n))return false;
 for(auto n:a.axis)if(separated(n))return false;
 for(auto n:a.axis)for(auto m:world)if(separated(cross(n,m)))return false;
 return true;
}
// Source MultiCollider count formula. Bound extreme inputs as a safety policy;
// a limit error must reject the sweep, rather than silently undersample.
// Forge MultiCollider rounds (preset count + EXTRA_COLLIDERS) * speed
// as a float, then clamps it to the number of shapes in the preset.
inline unsigned sampleCount(double speed,int extra=0,unsigned base=3){
 if(!std::isfinite(speed)||speed<=0||extra<0||base<2||base>128||unsigned(extra)>128-base)return 0;
 float n=float(base+unsigned(extra))*float(speed);
 if(!std::isfinite(n)||n>=128.5f)return 0;
 return std::max(base,static_cast<unsigned>(std::floor(double(n)+.5)));
}
struct Target{std::uint64_t id{};Box bounds;};
struct StrikeLedger{
 static constexpr std::size_t capacity=128;
 std::array<std::uint64_t,capacity> tried{};std::size_t count{},hits{};
 void reset(){count=hits=0;}
 bool has(std::uint64_t id)const{for(std::size_t i=0;i<count;++i)if(tried[i]==id)return true;return false;}
 bool record(std::uint64_t id){if(!id||count==capacity||has(id))return false;tried[count++]=id;return true;}
};
// The caller samples the authoritative animation at the source timestamps,
// queries current eligible targets in the original target order, and supplies
// native damage callback. No heap allocation; no crosshair or range fallback.
// Hit limit and attempted-vs-successful distinction are explicit.
template<class Damage> void strike(std::span<const OBB> samples,std::span<const Target> orderedTargets,
                                  unsigned limit,StrikeLedger& ledger,Damage&& damage){
 if(samples.empty()||samples.size()>128||!limit||limit>StrikeLedger::capacity)return;
 for(auto const& t:orderedTargets){
  if(ledger.hits>=limit||ledger.count>=ledger.capacity)break;
  if(!t.id||ledger.has(t.id))continue;
  bool contact=false;for(auto const& s:samples)if(intersects(s,t.bounds)){contact=true;break;}
  if(contact&&ledger.record(t.id)&&damage(t.id))++ledger.hits;
 }
}
}
