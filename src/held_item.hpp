#pragma once
#include "pose.hpp"

namespace epic::held {
using pose::Matrix;

// Actor matrices can include the skin scale. Invert their orthogonal
// columns individually so the camera and player scale are applied once.
inline std::optional<Matrix> inverse(Matrix const& a){
 Matrix result;
 for(int i=0;i<3;++i){
  double n=0;
  for(int k=0;k<3;++k)n+=a.m[4*k+i]*a.m[4*k+i];
  if(!std::isfinite(n)||n<1e-8)return {};
  for(int k=0;k<3;++k){
   double entry=a.m[4*k+i]/n;
   result.m[4*i+k]=entry;
   result.m[4*i+3]-=entry*a.m[4*k+3];
  }
 }
 return result;
}
inline std::optional<Matrix> rebase(Matrix const& actor,Matrix const& item,
                                   Matrix stock,Matrix wrist,bool block){
 // Bone matrices use model pixels and the render stack uses blocks.
 for(int i:{3,7,11}){
  stock.m[i]/=16;
  wrist.m[i]/=16;
 }
 auto inv=inverse(pose::multiply(actor,stock));
 if(!inv||!pose::rigidSocket(wrist))return {};
 auto display=pose::multiply(*inv,item);
 // The stock cube transform is centred 3 pixels below the skin socket
 // and 5 pixels in front. Preserve special and data-driven block poses.
 auto close=[](double a,double b){return std::abs(a-b)<.001;};
 if(block&&close(display.m[3],0)&&close(display.m[7],3./16)&&close(display.m[11],-5./16)){
  // RenderItemBase Tool_R and block/block thirdperson_righthand.
  constexpr double bind=-5.2738879894829935*3.141592653589793/180.;
  constexpr double distance=.13+2.5/16.;
  display.m[7]=-std::sin(bind)*distance;
  display.m[11]=-std::cos(bind)*distance;
 }
 auto result=pose::multiply(pose::multiply(actor,wrist),display);
 for(double value:result.m)if(!std::isfinite(value))return {};
 return result;
}
}
