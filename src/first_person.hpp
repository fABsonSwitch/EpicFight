#pragma once
#include "render_snapshot.hpp"
#include "sword_sweep.hpp"
#include "weapons.hpp"

namespace epic::firstperson {
constexpr bool tool(std::string_view item){
 using weapons::Family;
 auto f=weapons::classify(item);
 return f==Family::AXE||f==Family::PICKAXE||f==Family::SHOVEL||f==Family::HOE;
}
// Java's Tool_R correction from RenderItemBase and its sword trail endpoints.
// Transform in source model space before adapting to the first-person item pass.
struct Blade {pose::Vec grip,base,tip;};
inline std::optional<Blade> blade(pose::Matrix const& socket){
 if(!sweep::box(socket,true))return {};
 return Blade{pose::transformPoint(socket,{0,0,-.13}),
              pose::transformPoint(socket,{0,.1,-.1}),
              pose::transformPoint(socket,{0,-.05,-.95})};
}
struct Offset{float x{},y{},z{},roll{},pitch{},yaw{};};
inline std::optional<Offset> project(pose::Matrix const& socket,double seconds,double duration,bool retainPose=false){
 auto points=blade(socket);
 if(!points||!std::isfinite(seconds)||seconds<0||!std::isfinite(duration)||duration<=0)return {};
 auto weight=retainPose?1.:render::blendWeight(seconds,duration);
 auto edge=points->tip-points->base;
 auto length=std::sqrt(collision::dot(edge,edge));
 if(!std::isfinite(length)||length<1e-6)return {};
 edge=edge*(1/length);
 // A first-person item already has an equip transform. Transfer displacement
 // and blade direction into that frame; never move the projection or camera.
 auto eye=points->grip-pose::Vec{0,1.62+.05,0};
 auto bounded=[weight](double x,double limit){
  return static_cast<float>(weight*limit*std::tanh(x/limit));
 };
 return Offset{
  bounded(.58*(eye.x-.51),.68),bounded(.52*(eye.y+.52),.39),
  bounded(.32*(eye.z+.9),.28),bounded(-105*edge.x,93),
  bounded(-69*edge.y,64),bounded(54*edge.z,52)};
}
}
