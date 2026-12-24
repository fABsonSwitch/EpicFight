#pragma once
#include "weapons.hpp"
#include "rig.hpp"
namespace epic::meteor {
using collision::Vec;
constexpr bool supported(weapons::Family family){
 using enum weapons::Family;
 return family==GREATSWORD||family==SPEAR||family==TACHI||family==LONGSWORD;
}
struct Plan {
 Vec delta{};
 double distance{},rate{};
 explicit operator bool()const{return distance>6.;}
 // CorrectedModelCoord replaces the first Coord and interpolates
 // the inner key by time. The last three authored keys stay intact.
 std::optional<Vec> displacement(std::span<const pose::Key> keys,double t)const{
  if(!*this||keys.size()!=5||keys[2].time<=0||!std::isfinite(t))return {};
  std::array<pose::Key,5> track;
  std::copy(keys.begin(),keys.end(),track.begin());
  double length=std::hypot(delta.x,delta.z);
  double scale=1.+5./distance;
  Vec first{0.,std::abs(delta.y)*scale,length*scale};
  track[0].value.translation=first;
  track[1].value.translation=first+(track[2].value.translation-first)*(track[1].time/track[2].time);
  auto key=source::sample(track,float(std::clamp(t,0.,.2)));
  if(!key)return {};
  auto move=first-key->translation;
  auto ratio=length>1.e-6?move.z/length:0.;
  return Vec{delta.x*ratio,-move.y,delta.z*ratio};
 }
 double descent(double planned,double actual)const{
  return std::clamp(planned-actual,-5.5,0.);
 }
 double radius(float impact)const{return *this&&impact>0?std::max(.5,std::log(distance*impact)):0.;}
};
inline Plan aim(weapons::Family family,bool ground,double pitch,Vec from,Vec block){
 if(!supported(family)||ground||!(pitch>=40&&pitch<=90)||!collision::finite(from)||!collision::finite(block))return {};
 auto d=block-from;
 auto distance=std::sqrt(collision::dot(d,d));
 if(distance<=6.||distance>52.||d.y>=0)return {};
 return {d,distance,std::sqrt(7./distance)};
}
inline double time(unsigned tick,double rate){
 // The speed modifier stops applying when the clip reaches 0.2 s.
 auto transition=unsigned(std::ceil(.25*20./rate-1.e-8));
 return std::max(0.,(std::min(tick,transition)*rate+(tick>transition?tick-transition:0))/20.-.05);
}
inline float shock(double radius,double distance){
 if(!(radius>0.)||!(distance>=0.)||distance>radius)return 0;
 return float(2.*radius*std::min(1.,1.5-distance/radius));
}
struct Landing{
 bool protectedFall{},paid{};
 double budget{};
 void start(double stamina){*this={true,false,stamina};}
 float absorb(float damage,double& stamina,bool host){
  if(!protectedFall||damage<=0)return damage;
  if(host&&!paid){budget=stamina;stamina=std::max(0.,stamina-damage);paid=true;}
  return std::max(0.f,damage-float(budget));
 }
};
}
