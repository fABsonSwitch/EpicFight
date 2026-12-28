#pragma once
#include "collision.hpp"
#include <algorithm>
#include <atomic>
#include <array>
#include <istream>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string_view>

namespace epic::targeting {
using Id = std::uint64_t;
// Config versions 3–8 placed the retired fade value immediately
// before the targeting options. Consume it only for those versions.
inline bool readEveryday(std::istream& in,int version,bool& everyday){
 if(version<3)return true;
 int retired;
 return (in>>everyday)&&(version>=9||(in>>retired));
}
struct Aim {
 double pitch{}, yaw{};
};

inline double delta(double degrees) { return std::remainder(degrees, 360.); }

// Item use samples the active TPS ray, independently of whether the item
// has a zoom capability. Instant throws do not start a new zoom.
constexpr bool instantThrow(std::string_view id){
 return id=="minecraft:splash_potion"||id=="minecraft:lingering_potion"||
        id=="minecraft:egg"||id=="minecraft:snowball"||id=="minecraft:ender_pearl"||
        id=="minecraft:experience_bottle"||id=="minecraft:wind_charge";
}

// MixinGui centres a 15-unit sprite with a nine-unit cross. The three
// regions must be disjoint because the material inverts the scene colour.
template<class Draw> void crosshair(int width,int height,Draw draw){
 int x=(width-15)/2+7,y=(height-15)/2+7;
 draw(x-4,y,9,1);
 draw(x,y-4,1,4);
 draw(x,y+1,1,4);
}

inline Aim angles(double x, double y, double z) {
 constexpr auto deg = 180./std::numbers::pi;
 return {-std::atan2(y, std::hypot(x,z))*deg, std::atan2(-x,z)*deg};
}

// EpicFightCameraAPI.postClientTick, default camera mode ON_AIMING.
// The rear camera sees the target above the player's head. In first
// person the crosshair follows the eyes directly.
inline Aim frame(Aim eyes,bool rear,bool aiming) {
 if(rear){
  eyes.pitch=std::clamp(eyes.pitch,-30.,30.);
  if(!aiming)eyes.pitch=30.+1.5*eyes.pitch;
 }
 return eyes;
}

// EpicFightCameraAPI advances the previous zoom before processing
// the current tick's weapon capability. Losing the capability ends
// zoom sooner than releasing a weapon that is still equipped.
struct CameraSettings {
 int mode{1},horizontal{-5},vertical{},distance{6};
 bool active(bool aiming)const{return mode==2||(mode==1&&aiming);}
 bool valid()const{
  return mode>=0&&mode<=2&&horizontal>=-10&&horizontal<=10&&vertical>=-2&&vertical<=5&&distance>=3&&distance<=10;
 }
};
// setupCamera offsets the sample rays, but measures every contact
// from the unshifted eye. At vertical pitch the yaw still defines right.
inline double cameraFraction(double x,double y,double z,double span){
 return span>.001?std::min(1.,std::sqrt(x*x+y*y+z*z)/span):1.;
}
inline collision::Vec shoulderAxis(double x,double z,double yaw){
 auto length=std::hypot(x,z);
 if(length>.001)return {-z/length,0.,x/length};
 auto angle=yaw*std::numbers::pi/180.;
 return {-std::cos(angle),0.,-std::sin(angle)};
}
struct Zoom {
 int ticks{},delay{};
 bool entering{};
 // EpicFightCameraAPI.setupCamera. Always keeps the full shoulder offset.
 // Bedrock already moves the camera four blocks back from this anchor.
 struct Offset {double side{},forward{},up{};};
 Offset offset(double alpha,CameraSettings cfg={},double clearance=1.,bool full=false)const{
  if(!cfg.active(ticks>0))return {};
  double phase=ticks?std::clamp(ticks+(entering?alpha:-alpha),0.,7.):0.;
  double blend=full||cfg.mode==2?1.:phase/7.;
  // Clip the complete TPS vector first. Only then interpolate from
  // the four-block rear camera. The native anchor is relative to it.
  double scale=std::clamp(clearance,0.,1.)*blend;
  return {-.2*cfg.horizontal*scale,4.*blend-(.5*cfg.distance-.1*phase)*scale,.2*cfg.vertical*scale};
 }
 bool update(bool capable,bool aiming){
  if(ticks>0){
   if(delay>0)--delay;
   else ticks=std::min(8,ticks+(entering?1:-1));
  }
  if(capable&&aiming){
   entering=true;
   if(!ticks)ticks=1;
  }else if(entering){
   entering=false;
   delay=capable?8:1;
  }
  return ticks>0;
 }
};

inline collision::Vec aimPoint(collision::Vec targetEye,collision::Vec center,double distanceSquared){
 return targetEye+(center-targetEye)*(.5+.5*std::clamp(distanceSquared/18.,0.,1.));
}
inline Aim trackingGoal(collision::Vec eye,collision::Vec camera,collision::Vec targetEye,
                        collision::Vec center,double distanceSquared,bool rear,bool zoomed){
 if(rear&&zoomed){
  double cameraWeight=.2+.8*std::clamp((distanceSquared-1.)/17.,0.,1.);
  eye=eye+(camera-eye)*cameraWeight;
  targetEye=aimPoint(targetEye,center,distanceSquared);
 }
 auto d=targetEye-eye;
 return frame(angles(d.x,d.y,d.z),rear,zoomed);
}

// Java turns the shooter's eyes independently from the third-person camera.
// Rebase the original shot in the new frame so multishot keeps its spread.
inline collision::Vec launch(collision::Vec shot,Aim view,Aim shooter){
 auto axes=[](Aim a){
  constexpr double rad=std::numbers::pi/180.;
  auto y=a.yaw*rad,p=a.pitch*rad;
  collision::Vec f{-std::sin(y)*std::cos(p),-std::sin(p),std::cos(y)*std::cos(p)};
  collision::Vec r{-std::cos(y),0,-std::sin(y)};
  return std::array{r,cross(r,f),f};
 };
 auto from=axes(view),to=axes(shooter);
 return to[0]*dot(from[0],shot)+to[1]*dot(from[1],shot)+to[2]*dot(from[2],shot);
}
inline Aim shooterTurn(Aim current,Aim goal){
 auto step=[](double diff){return std::clamp(delta(diff),-30.,30.);};
 return {current.pitch+step(goal.pitch-current.pitch),current.yaw+step(goal.yaw-current.yaw)};
}

inline Aim turn(Aim current, Aim goal) {
 auto step = [](double diff) {
  return std::clamp(delta(diff)*.4,-30.,30.);
 };
 return {std::clamp(current.pitch+step(goal.pitch-current.pitch),-89.9,89.9),
         current.yaw+step(goal.yaw-current.yaw)};
}

// LocalPlayer::localPlayerTurn applies vertical input with the opposite
// sign to ActorRotationComponent pitch on the following frame.
inline Aim turnInput(Aim current, Aim goal) {
 auto next=turn(current,goal);
 return {current.pitch-next.pitch,delta(next.yaw-current.yaw)};
}
// The client tick can fall either side of the 50 ms boundary. Keep the
// Java turn rate until the next sample, without a zero-motion tail frame.
struct TrackingTurn {
 Aim target{},perTick{};
 void sample(Aim current,Aim goal){
  target=goal;
  perTick=turnInput(current,goal);
 }
 Aim advance(Aim current,double seconds)const{
  auto move=[&](double rate,double left){
   if(rate*left<=0||!(seconds>0))return 0.;
   return std::copysign(std::min(std::abs(left),std::abs(rate)*seconds*20.),rate);
  };
  return {move(perTick.pitch,current.pitch-std::clamp(target.pitch,-89.9,89.9)),
          move(perTick.yaw,delta(target.yaw-current.yaw))};
 }
};

// Nearest hit on the camera ray. The caller clips its length at the
// first block outline. Combat contact always uses the separate sweep.
struct FocusRay {
 collision::Vec start,direction;
 double limit;
 Id id{};
 // EpicFightCameraAPI.postClientTick resolves the closest pick before
 // validating focus. An armour stand consumes the ray without changing
 // focus. An invisible living hit clears it instead of exposing a rear mob.
 template<class Accept>
 Id resolve(Id current,bool stand,Accept accept)const{
  if(!id||stand)return current;
  return accept(id)?id:Id{};
 }
 void offer(Id candidate,collision::Box box){
  if(!candidate||!collision::finite(start)||!collision::finite(direction)||
     !collision::finite(box.center)||!collision::finite(box.half)||
     !std::isfinite(limit)||limit<=0||collision::dot(direction,direction)<1e-10)return;
  double entryDistance=0.,exitDistance=limit;
  auto axis=[&](double offset,double half,double velocity){
   if(half<0)return false;
   if(std::abs(velocity)<1e-9)return std::abs(offset)<=half;
   double a=(offset-half)/velocity,b=(offset+half)/velocity;
   entryDistance=std::max(entryDistance,std::min(a,b));
   exitDistance=std::min(exitDistance,std::max(a,b));
   return entryDistance<=exitDistance;
  };
  auto delta=box.center-start;
  if(axis(delta.x,box.half.x,direction.x)&&axis(delta.y,box.half.y,direction.y)&&
     axis(delta.z,box.half.z,direction.z)&&entryDistance<limit){
   limit=entryDistance;id=candidate;
  }
 }
};

inline double focusThreshold(double distanceSquared) {
 return .8 + .16*std::clamp((distanceSquared-9.)/55.,0.,1.);
}

// NeoForge postClientTick measures range between entity positions,
// then tests the normalized camera-to-target direction against its cone.
inline bool retainsFocus(collision::Vec player,collision::Vec camera,collision::Vec forward,collision::Vec target){
 auto sight=target-camera,range=target-player;
 auto square=collision::dot(sight,sight),distance=collision::dot(range,range);
 if(!(square>1e-10)||!std::isfinite(square)||!std::isfinite(distance)||!collision::finite(forward))return false;
 double length=std::sqrt(square);
 return collision::dot({sight.x/length,sight.y/length,sight.z/length},forward)>=focusThreshold(distance);
}

// MathUtils.canBeSeen tests three heights, in order, against collision
// shapes. The caller uses range on switch and range squared on retention.
template<class Clear>
bool canBeSeen(collision::Vec eye,collision::Vec feet,double height,double limit,Clear clear){
 if(!(limit>0.)||!(height>0.)||!std::isfinite(limit)||!std::isfinite(height))return false;
 for(double fraction:{.15,.5,.95}){
  collision::Vec sample{feet.x,feet.y+height*fraction,feet.z};
  auto d=sample-eye;
  if(collision::dot(d,d)<limit*limit&&clear(sample))return true;
 }
 return false;
}

// AttackAnimation extends the eye-to-feet distance by half the victim's
// bounding-box diagonal. The focus indicator has a different range.
template<class Clear>
bool contactVisible(collision::Vec eye,collision::Vec feet,collision::Vec half,Clear clear){
 auto delta=feet-eye;
 double limit=std::sqrt(collision::dot(delta,delta))+std::sqrt(collision::dot(half,half));
 return canBeSeen(eye,feet,half.y*2.,limit,clear);
}

// Java rejects boxes outside the frustum and then compares just the
// projected horizontal centers. A tall mob can straddle the upper plane.
struct View {
 collision::Vec origin,forward,right,up;
 double scaleX,scaleY;
 struct Screen {double x,y;};
 std::optional<Screen> project(collision::Box const& box)const{
  if(!collision::finite(box.center)||!collision::validHalf(box.half))return {};
  auto d=box.center-origin;
  auto depth=collision::dot(d,forward);
  if(!(depth>.01)||!std::isfinite(depth)||!(scaleX>0)||!(scaleY>0))return {};
  auto x=collision::dot(d,right)*scaleX/depth,y=collision::dot(d,up)*scaleY/depth;
  if(!std::isfinite(x)||!std::isfinite(y)||std::abs(x)>1.)return {};
  if(std::abs(y)>1.){
   auto plane=forward-up*std::copysign(scaleY,y);
   auto h=box.half;
   auto radius=std::abs(plane.x)*h.x+std::abs(plane.y)*h.y+std::abs(plane.z)*h.z;
   if(collision::dot(d,plane)+radius<0.)return {};
  }
  return Screen{x,y};
 }
};

// EpicFightCameraAPI compares horizontal distance from screen center.
// The caller filters dead, invisible, occluded and non-attackable entities.
struct Pick {
 int side{};
 Id exclude{}, id{};
 double best{2.};
 void offer(Id candidate, double x, double distanceSquared, double range) {
  if(!candidate || candidate==exclude || !(distanceSquared>=0 && distanceSquared<range*range)
     || !(std::abs(x)<=1.) || (side && (side>0)!=(x>0.)))return;
  if(std::abs(x)<best){id=candidate;best=std::abs(x);}
 }
};

// EpicFightCameraAPI.turnCamera scales locked mouse rotation by .005
// instead of .15. Keep sub-count input across events on each axis.
struct LockedMouse {
 Id target{};
 int x{},y{};
 void filter(Id lock,bool freeLook,bool snapping,short& dx,short& dy){
  if(target!=lock||freeLook||!snapping){
   target=lock;
   x=y=0;
  }
  if(!lock||freeLook)return;
  if(!snapping){dx=dy=0;return;}
  auto scale=[](short& delta,int& carry){
   carry+=delta;
   delta=static_cast<short>(carry/30);
   carry%=30;
  };
  scale(dx,x);
  scale(dy,y);
 }
};

// Use relative mouse counts only. Changes in player yaw include our own
// camera correction and can make two valid targets switch indefinitely.
struct Snap {
 double sum{};
 unsigned delay{};
 int update(int mouseX) {
  if(delay)--delay;
  else sum+=mouseX*.15;
  if(std::abs(sum)>20.){
   auto direction=sum>0?1:-1;
   sum=0;delay=4;return direction;
  }
  sum*=.98;
  return 0;
 }
};

// The only intentional duplicate is tap Attack / hold Weapon skill.
inline constexpr std::size_t skillKey=9,attackKey=12;
inline constexpr bool pair(std::size_t a,std::size_t b){
 return (a==attackKey&&b==skillKey)||(a==skillKey&&b==attackKey);
}
template<std::size_t N>
bool conflict(std::array<int,N> const& keys,std::size_t slot,int code){
 if(!code)return false;
 for(std::size_t i=0;i<slot;++i)if(keys[i]==code&&!pair(i,slot))return true;
 return false;
}
template<std::size_t N>
void rebind(std::array<int,N>& keys,std::size_t slot,int code){
 if(slot>=N||code==keys[slot])return;
 int old=keys[slot];
 keys[slot]=code;
 if(!code)return;
 // Moving away from a shared key leaves its other action intact.
 // Displaced actions cannot inherit that occupied key.
 for(std::size_t i=0;i<N;++i)if(i!=slot&&pair(i,slot)&&keys[i]==old)old=0;
 for(std::size_t i=0;i<N;++i)
  if(i!=slot&&keys[i]==code&&!pair(i,slot))keys[i]=old;
}
inline bool ownsMouseAttack(bool eligible,bool weapon,bool tile,bool shared,bool primaryMouse){
 // Bedrock can skip startDestroyBlock entirely on a denied mining
 // action. Claim that press before mining, but leave tools alone.
 return shared||(eligible&&(primaryMouse?weapon&&tile:weapon||!tile));
}
// Versions 4 and 5 end after the first six bindings. Version 5 appends
// the health display mode, so never interpret that field as a key.
template<std::size_t N, class Valid>
bool readKeys(std::istream& in,int version,std::array<int,N>& keys,Valid known){
 static_assert(N>=6);
 auto used=version<6?std::size_t{6}:version==6?std::min(N,std::size_t{8}):version==7?std::min(N,std::size_t{9}):version<10?std::min(N,std::size_t{10}):version==10?std::min(N,std::size_t{11}):version==11?std::min(N,std::size_t{12}):version==12?std::min(N,std::size_t{13}):version<17?std::min(N,std::size_t{14}):N;
 auto result=keys;
 for(std::size_t i=0;i<used;++i){
  int code;
  if(!(in>>code)||code<0||(code&&(!known(code)||conflict(result,i,code))))return false;
  result[i]=code;
 }
 for(std::size_t i=used;i<N;++i)
  if(conflict(result,i,result[i]))result[i]=0;
 keys=result;
 return true;
}

// A press can begin and end between two simulation ticks. Consume the
// pending press only on the game thread, without repeating a held input.
class Button {
 static constexpr unsigned held=1, pending=2;
 std::atomic<unsigned> bits{};
public:
 void update(bool down) {
  if(!down){bits.fetch_and(~held);return;}
  unsigned old=bits.load();
  while(!(old&held)&&!bits.compare_exchange_weak(old,held|pending)){}
 }
 bool press(){return (bits.fetch_and(~pending)&pending)!=0;}
 bool pendingPress()const{return (bits.load()&pending)!=0;}
 bool down()const{return (bits.load()&held)!=0;}
 void clear(){bits=0;}
};

// MouseAction has a wheel slot at 4. Windows reserves 3 for VK_CANCEL.
constexpr int mouseKey(int button) {
 switch(button){
  case 1:case 2:case 5:case 6:return button;
  case 3:return 4;
  default:return 0;
 }
}
}
