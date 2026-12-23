#pragma once
#include "rotation_adapter.hpp"

namespace epic::jointlink {
using Data=std::array<float,9>;
// A newly visible hand pass can miss the outgoing idle animation.
// Only the ordinary standing idle is shared here. Never borrow an aim,
// dodge, sprint or weapon-specific camera transform from the world pass.
constexpr bool shareIdle(std::string_view prior,bool samePlayer,double lead){
 return samePlayer&&lead>0.&&prior=="animation.epicfight.living.idle";
}
// BoneOrientation stores the translation, Euler angles (degrees) and
// scale. Blend orientations in rotation space, including equivalent
// Euler branches and full rotations at the end of a combo.
// A moving target can cross 180 degrees while the link is in progress.
// Select the shortest arc once, then follow the sign of the previous key.
struct Arc {
 std::optional<pose::Quaternion> previous;
 std::optional<pose::Quaternion> blend(pose::Quaternion start,pose::Quaternion end,double t){
  if(pose::dot(previous.value_or(start),end)<0)end={-end.x,-end.y,-end.z,-end.w};
  previous=end;
  return pose::normalize({std::lerp(start.x,end.x,t),std::lerp(start.y,end.y,t),
                          std::lerp(start.z,end.z,t),std::lerp(start.w,end.w,t)});
 }
};
inline Data interpolate(Data const& a,Data const& b,double progress,Arc& arc){
 if(progress>=1.)return b;
 if(progress<0.)return a;
 constexpr double rad=std::numbers::pi/180.;
 auto rotation=[](Data const& v){
  return source::decompose(adapter::euler({v[3]*rad,v[4]*rad,v[5]*rad}));
 };
 auto x=rotation(a),y=rotation(b);
 if(!x||!y)return b;
 auto mixed=arc.blend(x->rotation,y->rotation,progress);
 if(progress==0.)return a;
 if(!mixed)return b;
 auto matrix=source::sourceMatrix({{},*mixed});
 if(!matrix)return b;
 auto angles=adapter::angles(*matrix);
 if(!angles)return b;
 auto value=adapter::continuousAngles(*angles,pose::Vec{a[3],a[4],a[5]}*rad)*(1./rad);
 Data out=b;
 for(int i:{0,1,2,6,7,8})out[i]=float(std::lerp(double(a[i]),double(b[i]),progress));
 out[3]=float(value.x);out[4]=float(value.y);out[5]=float(value.z);
 return out;
}
}
