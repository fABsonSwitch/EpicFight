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
enum class MapGrip { none, single, both };

// RenderFilledMap scales the same 128-pixel sheet and four-pixel border
// twice when both hands are free to carry it. The tool bind is shared
// with the block renderer.
inline Matrix sheetDisplay(double k,double y,double z){
 constexpr double bind=-5.2738879894829935*3.141592653589793/180.;
 double c=std::cos(bind),s=std::sin(bind);
 double distance=.13+y/16.;
 return Matrix{{k,0,0,0, 0,-s*k,c*k,c*z/16.-s*distance, 0,-c*k,-s*k,-s*z/16.-c*distance, 0,0,0,1}};
}
inline Matrix mapDisplay(MapGrip grip){
 return sheetDisplay(.38*136./128.*(grip==MapGrip::both?2.:1.),0,0);
}
inline bool stockSprite(Matrix const& display,bool mainHand){
 // Bedrock uses different starting offsets on the two stock hands.
 auto close=[](double a,double b){return std::abs(a-b)<.001;};
 return close(display.m[3],mainHand?5./16:3.5/16)&&
        close(display.m[7],mainHand?3./16:2./16)&&
        close(display.m[11],mainHand?-3./16:-4./16);
}

// Bedrock's raw extruded sprite spans sixteen model pixels in X and Z.
// Texture rows advance along +Z, so the top edge must map to positive sheet Y.
inline Matrix rawSprite(Matrix const& sheet){
 constexpr Matrix pixels{{1./16,0,0,-.5, 0,0,-1./16,.5, 0,1./16,0,-.5/16, 0,0,0,1}};
 return pose::multiply(sheet,pixels);
}

// PWitchRenderer uses the ordinary generated-item display on Tool_R.
// The model's hand matrix is in pixels, the actor frame in blocks.
inline std::optional<Matrix> drinkBottle(Matrix const& actor,Matrix wrist){
 if(!pose::rigidSocket(wrist))return {};
 for(int i:{3,7,11})wrist.m[i]/=16.;
 auto result=pose::multiply(pose::multiply(actor,wrist),rawSprite(sheetDisplay(.55,3,1)));
 for(auto v:result.m)if(!std::isfinite(v))return {};
 return result;
}

inline std::optional<Matrix> rebase(Matrix const& actor,Matrix const& item,
                                   Matrix stock,Matrix wrist,bool block,MapGrip map=MapGrip::none,
                                   bool generated=false,bool mainHand=true,bool* raw=nullptr){
 if(raw)*raw=false;
 // Bone matrices use model pixels and the render stack uses blocks.
 for(int i:{3,7,11}){
  stock.m[i]/=16;
  wrist.m[i]/=16;
 }
 auto inv=inverse(pose::multiply(actor,stock));
 if(!inv||!pose::rigidSocket(wrist))return {};
 auto display=pose::multiply(*inv,item);
 bool useSprite=map!=MapGrip::none||(generated&&stockSprite(display,mainHand));
 // Java item/generated thirdperson_righthand and thirdperson_lefthand.
 if(useSprite)display=rawSprite(map==MapGrip::none?sheetDisplay(.55,3,1):mapDisplay(map));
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
 if(raw)*raw=useSprite;
 return result;
}
}
