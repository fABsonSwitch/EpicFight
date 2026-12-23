#pragma once
#include "rotation_adapter.hpp"

namespace epic::jointlink {
using Data=std::array<float,9>;
// BoneOrientation stores the translation, Euler angles (degrees) and
// scale. Blend orientations in rotation space, including equivalent
// Euler branches and full rotations at the end of a combo.
inline Data interpolate(Data const& a,Data const& b,double progress){
 if(progress>=1.)return b;
 if(progress<=0.)return a;
 constexpr double rad=std::numbers::pi/180.;
 auto rotation=[](Data const& v){
  return source::decompose(adapter::euler({v[3]*rad,v[4]*rad,v[5]*rad}));
 };
 auto x=rotation(a),y=rotation(b);
 if(!x||!y)return b;
 auto mix=pose::interpolate(*x,*y,progress);
 if(!mix)return b;
 auto matrix=source::sourceMatrix(*mix);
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
