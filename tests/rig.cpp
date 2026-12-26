#include "first_person.hpp"
#include "held_item.hpp"
#include "dodge.hpp"
#include "joint_link.hpp"
#include "aim_pose.hpp"
#include "trail_depth.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>
#include "undead.hpp"
#include "targeted_sword.hpp"
#include "weapon_preview.hpp"
#include "rig.hpp"
#include <cassert>
#include <iostream>
using namespace epic;
bool near(double a,double b){return std::abs(a-b)<1e-5;}
int main(int argc,char** argv){
 {
  dodge::Indicator mark;
  assert(!mark.live(0));
  mark.begin({2,3,4},{{2,3.9,4},{.3,.9,.3}});
  assert(near(mark.box.center.x,2.5)&&near(mark.box.center.z,4.5));
  assert(near(mark.box.half.x,.8)&&near(mark.box.half.y,.9)&&near(mark.box.half.z,.8));
  assert(!mark.live(6)&&dodge::evades(6,.7333));
  assert(mark.consume(5)&&!mark.consume(5));
  static_assert(dodge::refund(skills::Id::roll,40)==4.);
  static_assert(dodge::refund(skills::Id::step,60)==4.5);
  static_assert(dodge::refund(skills::Id::none,40)==0.);
 }
 assert(near(dodge::facing(0,-90,0),0));
 assert(near(dodge::facing(0,-90,1),-45));
 assert(near(dodge::facing(0,90,2),90));
 assert(near(dodge::facing(170,-170,1),180));
 {
  constexpr double rad=std::numbers::pi/180.;
  auto rotation=[](jointlink::Data const& p){return adapter::euler({-p[3]*rad,p[4]*rad,-p[5]*rad});};
  jointlink::Data grip{1,2,3,-42,18,9,1,1,1};
  std::array<jointlink::Data,4> chain{grip,grip,grip,grip};
  aimpose::TridentLink draw;
  draw.begin(grip,1000,.15);
  assert(draw.apply(grip,chain,0,1000)==grip);
  // Restart a 150 ms leg blend several times with the throw held.
  for(int frame=0;frame<20;++frame){
   chain[0][4]=frame*5.f;chain[2][3]=-frame*9.f;chain[3][5]=frame*3.f;
   for(int pitch=-90;pitch<=90;pitch+=5){
    auto raw=grip;
    raw[3]+=float(frame%4)*28;
    auto item=draw.apply(raw,chain,float(pitch),1150+frame*50);
    assert(item==aimpose::tridentSocket(raw,chain,float(pitch)));
    for(int i:{0,1,2,6,7,8})assert(item[i]==grip[i]);
    auto m=pose::multiply(rotation(item),adapter::euler({-95.273887989483*rad,0,0}));
    for(int i=3;i>=0;--i)m=pose::multiply(rotation(chain[i]),m);
    auto tip=pose::transformPoint(m,{0,1,0});
    assert(std::abs(tip.x)<1e-5&&std::abs(tip.y+std::sin(pitch*rad))<1e-5&&
           std::abs(tip.z+std::cos(pitch*rad))<1e-5);
   }
  }
 }
 {
  jointlink::Data arm{0,0,0,0,0,0,1,1,1};
  assert(aimpose::mapArm(arm,{},{},50,true)==arm);
  assert(aimpose::mapArm(arm,{},{},90,true)==arm);
  auto up=aimpose::mapArm(arm,{},{},-30,true);
  assert(up==aimpose::mapArm(arm,{},{},0,true));
  assert(near(up[3],-50)&&near(up[4],0)&&near(up[5],0));
  auto mid=aimpose::mapArm(arm,{},{},25,true);
  assert(near(mid[3],-25)&&mid[1]>.8&&mid[2]<-.8);
  jointlink::Data chest=arm;
  chest[4]=90;
  auto yaw=aimpose::mapArm(arm,{},chest,0,true);
  assert(near(yaw[5],-50)&&near(yaw[3],0));
  // First two-handed idle key. Compare the folded arm shift against
  // the unfurled Shoulder_R -> Arm_R chain in both Java armatures.
  jointlink::Data root{0,0,0,1.8088f,31.2556f,1.4057f,1,1,1};
  chest={0,0,0,1.1018f,-.0118f,1.2268f,1,1,1};
  arm={2.7736f,.3146f,-5.1676f,-84.3997f,-26.1838f,54.6251f,1,1,1};
  auto rotation=[](auto const& a){
   constexpr auto rad=std::numbers::pi/180.;
   return adapter::euler({-a[3]*rad,a[4]*rad,-a[5]*rad});
  };
  auto parent=pose::multiply(rotation(root),rotation(chest));
  auto point=[&](float pitch,bool right){
   auto result=aimpose::mapArm(arm,root,chest,pitch,right);
   auto bind=right?pose::Vec{-5.323,22.410,-3.146}:pose::Vec{5.116,22.209,-3.884};
   return bind+pose::transformPoint(parent,
    {result[0]-arm[0],result[1]-arm[1],result[2]-arm[2]});
  };
  auto check=[](pose::Vec actual,pose::Vec target){
   auto d=actual-target;
   assert(collision::dot(d,d)<.002*.002);
  };
  check(point(0,true),{-6.128,26.574,-4.930});
  check(point(25,true),{-5.725,24.455,-4.329});
  arm={.0831f,.3262f,-.3833f,-24.5347f,-15.6284f,-57.1445f,1,1,1};
  check(point(0,false),{4.311,27.011,-5.559});
  check(point(25,false),{4.714,24.586,-5.084});
 }
 {
  // EF Check: same stone from a cold start and after a build-mode turn.
  pose::Matrix actor{{0,0,-.9375,-1.5,0,-.9375,0,.3136,-.9375,0,0,-2.1,0,0,0,1}};
  pose::Matrix stock{{0,-1,0,-6,1,0,0,9,0,0,1,-1,0,0,0,1}};
  pose::Matrix wrist{{1,0,0,-6,0,0,-1,11,0,1,0,1,0,0,0,1}};
  pose::Matrix display{{-.2652,0,-.2651,0,.0907,-.3524,-.0907,3./16,-.2492,-.1283,.2492,-5./16,0,0,0,1}};
  auto frame=stock;
  for(int i:{3,7,11})frame.m[i]/=16;
  auto item=pose::multiply(actor,display);
  auto cold=held::rebase(actor,item,{},wrist,true);
  auto warm=held::rebase(actor,pose::multiply(actor,pose::multiply(frame,display)),stock,wrist,true);
  assert(cold&&warm);
  for(int i=0;i<16;++i)assert(near(cold->m[i],warm->m[i]));
  auto inv=held::inverse(actor);
  assert(inv);
  auto hand=pose::multiply(*inv,*warm);
  assert(near(hand.m[3],-6./16)&&near(hand.m[7],11./16+.285038)&&near(hand.m[11],1./16+.026311));
  auto flat=held::rebase(actor,item,{},wrist,false);
  assert(flat&&near(pose::multiply(*inv,*flat).m[7],1));
  auto single=held::mapDisplay(held::MapGrip::single);
  auto two=held::mapDisplay(held::MapGrip::both);
  assert(near(single.m[0],.40375)&&near(two.m[0],.8075));
  for(int row=0;row<3;++row){
   assert(near(single.m[4*row+3],two.m[4*row+3]));
   for(int col=0;col<3;++col)assert(near(two.m[4*row+col],2*single.m[4*row+col]));
  }
  auto left=wrist;
  left.m[3]=6;
  auto sprite=pose::multiply(actor,pose::multiply(frame,display));
  auto off=held::rebase(actor,sprite,stock,left,false);
  auto map=held::rebase(actor,sprite,stock,left,false,held::MapGrip::single);
  assert(off&&map);
  assert(near(pose::multiply(*inv,*off).m[3],6./16));
  auto centre=[](pose::Matrix const& m,int row){
   auto a=m.m.data()+4*row;
   return 8*a[0]+.5*a[1]+8*a[2]+a[3];
  };
  assert(near(centre(pose::multiply(*inv,*map),0),6./16));
  // The Witch's potion follows both the lift and tilt of Tool_R.
  auto low=held::drinkBottle(actor,wrist);
  auto raised=wrist;
  raised.m[7]-=8;
  auto high=held::drinkBottle(actor,raised);
  auto tilted=held::drinkBottle(actor,stock);
  assert(low&&high&&tilted);
  assert(near(centre(*high,1)-centre(*low,1),.9375/2));
  assert(near(centre(pose::multiply(*inv,*high),0),-6./16));
  assert(near(low->m[8],-.9375*.55/16)&&near(tilted->m[8],0));
  raised.m[0]=0;
  assert(!held::drinkBottle(actor,raised));
  for(auto const& sheet:{single,two}){
   auto raw=held::rawSprite(sheet);
   for(int r=0;r<3;++r){
    assert(near(centre(raw,r),sheet.m[4*r+3]));
    assert(near(16*raw.m[4*r],sheet.m[4*r]));
    assert(near(-16*raw.m[4*r+2],sheet.m[4*r+1]));
   }
  }
  for(bool main:{false,true}){
   auto vanilla=display;
   vanilla.m[3]=(main?5.:3.5)/16;
   vanilla.m[7]=(main?3.:2.)/16;
   vanilla.m[11]=(main?-3.:-4.)/16;
   auto input=pose::multiply(actor,pose::multiply(frame,vanilla));
   bool raw=false;
   auto regular=held::rebase(actor,input,stock,wrist,false,held::MapGrip::none,true,main,&raw);
   assert(raw&&regular);
   auto local=pose::multiply(*inv,*regular);
   assert(near(centre(local,0),-6./16));
   assert(near(local.m[0]*16,.55));
   // A torch runs from the bottom row to the flame along the tool, not across the palm.
   auto grip=held::rawSprite(held::sheetDisplay(.55,3,1));
   auto tip=pose::transformPoint(grip,{8,.5,6});
   auto base=pose::transformPoint(grip,{8,.5,16});
   assert(near(tip.x,0)&&near(base.x,0)&&tip.z<base.z-.33);
   auto custom=held::rebase(actor,input,stock,wrist,false,held::MapGrip::none,false,main,&raw);
   assert(custom&&!raw);
  }
  wrist.m[0]=0;
  assert(!held::rebase(actor,item,{},wrist,true));
 }
 {
  using namespace epic::trail;
  using jointlink::shareIdle;
  static_assert(shareIdle("animation.epicfight.living.idle",true,.08));
  static_assert(!shareIdle("animation.epicfight.living.idle",false,.08));
  static_assert(!shareIdle("animation.epicfight.living.idle",true,0.));
  static_assert(!shareIdle("animation.epicfight.living.run_greatsword",true,.08));
  // The tachi opener and its idle pose use opposite Euler branches.
  jointlink::Data end{0,1,0,190,180,180,1,1,1},rest{0,3,0,10,0,0,1,1,1};
  jointlink::Arc arc;
  for(int n=1;n<20;++n){
   auto p=jointlink::interpolate(end,rest,n*.05,arc);
   assert(near(p[1],1+n*.1)&&near(p[3],190)&&near(p[4],180)&&near(p[5],180));
  }
  end[3]=179;end[4]=end[5]=0;rest[3]=-179;
  arc={};
  assert(near(jointlink::interpolate(end,rest,.5,arc)[3],180));
  // Re-evaluating the shortest arc every frame flips the elbow about
  // 160 degrees when the incoming roll passes the opposite orientation.
  end[3]=0;
  for(float sign:{1.f,-1.f}){
   arc={};
   float last=0;
   for(int frame=0;frame<=12;++frame){
    rest[3]=sign*(130+frame*8);
    auto v=jointlink::interpolate(end,rest,frame/12.,arc);
    float delta=std::remainder(v[3]-last,360.f)*sign;
    assert(delta>=0&&delta<36);
    last=v[3];
   }
  }
  aimpose::Clip aim;aim.length=1.;
  jointlink::Data base{0,0,0,0,0,0,1,1,1};
  for(int axis=0;axis<3;++axis){
   auto key=base;
   key[3]=axis==0?-90.f:axis==1?90.f:30.f;
   key[0]=2;
   aim.joints["arm"][axis]={base,key};
  }
  for(float p:{-90.f,-45.f,0.f,45.f,90.f}){
   auto v=aim.sample(base,"arm",aimpose::select(p,false,false),1.);
   assert(near(v[3],p)&&near(v[0],std::abs(p)/45.));
   assert(aim.sample(base,"arm",aimpose::select(p,true,true),1.)==base);
   assert(near(aim.sample(base,"arm",aimpose::select(p,false,true),.5)[3],15));
  }
  aimpose::CameraClock breathing;
  breathing.reset(.4);
  assert(near(breathing.advance(.4,.4333),.4));
  assert(near(breathing.advance(.02,.4333),.4533));
  assert(near(breathing.advance(.019,.4333),.4533));
  assert(near(breathing.advance(.05,.4333),.4833));
  for(int i=0;i<12;++i){
   breathing.advance(.42,.4333);
   breathing.advance(.05,.4333);
  }
  assert(near(breathing.elapsed,13*.4333+.05));
  assert(near(aimpose::cameraOrigin(base,"waist")[1],base[1]+.8));
  assert(aimpose::cameraOrigin(base,"leftarm")==base);
  for(auto item:{"minecraft:stone","minecraft:zombie_spawn_egg","minecraft:bread","minecraft:potion",
                 "minecraft:bucket","minecraft:torch","minecraft:filled_map","minecraft:shield","addon:marble"})
   assert(weapons::everydayPose(weapons::classify(item),item));
  for(auto item:{"epicfight:glove","minecraft:iron_sword","minecraft:diamond_pickaxe","minecraft:bow"})
   assert(!weapons::everydayPose(weapons::classify(item),item));
  using aimpose::Overlay;
  for(auto clip:{"animation.epicfight.living.eat_mainhand","animation.epicfight.living.drink_mainhand"}){
   auto mask=aimpose::overlay(clip,false);
   assert(mask==Overlay::rightBody);
   for(auto bone:{"leftarm","leftitem","leftelbow","leftforearm","rightleg","leftshin","rightkneefrontpants","waist"})
    assert(aimpose::gaitJoint(mask,bone));
   for(auto bone:{"rightarm","rightitem","rightelbow","rightforearm","body","head"})
    assert(!aimpose::gaitJoint(mask,bone));
  }
  assert(aimpose::overlay("animation.epicfight.living.spyglass_mainhand",false)==Overlay::upper);
  for(auto stance:{"sword","longsword","dualsword","spear","greatsword","uchigatana"}){
   auto clip=std::string("animation.epicfight.skill.guard_")+stance;
   assert(aimpose::overlay(clip,false)==Overlay::upper);
   assert(aimpose::overlay(clip+"_hit",false)==Overlay::none);
  }
  assert(aimpose::overlay("animation.epicfight.skill.guard_break1",false)==Overlay::none);
  assert(!aimpose::gaitJoint(Overlay::upper,"leftarm")&&aimpose::gaitJoint(Overlay::upper,"leftleg"));
  assert(aimpose::gaitJoint(Overlay::arms,"body")&&!aimpose::gaitJoint(Overlay::arms,"leftitem"));
  aimpose::Gaits gaits;
  std::istringstream partialGait("EF_GAIT_3 walk 0.7833 48 waist 0");
  assert(!gaits.load(partialGait));
  for(auto& gait:gaits.clips)gait.length=1.;
  aimpose::GaitClock stride;
  assert(stride.advance(.05,1,false,false,gaits)&&stride.index==0);
  assert(stride.advance(.05,1,false,true,gaits)&&stride.index==1&&near(stride.phase,.1));
  assert(stride.advance(.05,.25f,true,false,gaits)&&stride.index==2);
  assert(stride.advance(.05,0,true,false,gaits)&&stride.index==3);
  assert(stride.advance(.05,0,false,false,gaits)&&stride.index==4);
  using aimpose::Motion;
  for(auto move:{"bow_aim_mid","bow_shot_mid","javelin_aim_mid","javelin_throw_mid",
                 "crossbow_aim_mid","crossbow_shot_mid","crossbow_reload"}){
   auto clip=std::string("animation.epicfight.combat.")+move;
   bool aim=std::string_view(move)!="crossbow_reload";
   assert(aimpose::rangedLayer(aim,clip));
   for(auto motion:{Motion::mount,Motion::sit,Motion::jump,Motion::fall,Motion::swim,Motion::glide,
                    Motion::floating,Motion::hover,Motion::forward,Motion::backward}){
    auto mask=aimpose::itemMask(clip,motion,aimpose::overlay(clip,aim));
    assert(aimpose::gaitJoint(mask,"rightleg")&&aimpose::gaitJoint(mask,"leftshin"));
    assert(!aimpose::gaitJoint(mask,"leftitem")&&aimpose::gaitJoint(mask,"body")==!aim);
    stride.advance(.05,.5f,false,false,gaits,motion);
    assert(stride.index==unsigned(motion));
   }
  }
  assert(!aimpose::rangedLayer(false,"animation.epicfight.skill.guard_sword"));
  auto digging="animation.epicfight.living.dig_mainhand";
  auto diggingMask=aimpose::overlay(digging,false);
  assert(diggingMask==Overlay::upper);
  for(auto motion:{Motion::swim,Motion::glide})
   assert(aimpose::itemMask(digging,motion,diggingMask)==Overlay::arms);
  for(auto motion:{Motion::ground,Motion::jump,Motion::fall,Motion::hover})
   assert(aimpose::itemMask(digging,motion,diggingMask)==Overlay::upper);
  assert(aimpose::itemMask("animation.epicfight.living.spyglass_mainhand",Motion::swim,Overlay::upper)==Overlay::rightBody);
  for(int i=0;i<30;++i)stride.advance(.05,0,false,false,gaits,Motion::jump);
  assert(!stride.looping()&&stride.phase==1.);
  assert(stride.advance(.05,0,false,false,gaits,Motion::fall)&&near(stride.phase,.05));
  assert(stride.looping()&&stride.advance(.05,.5f,false,false,gaits,Motion::swim)&&near(stride.phase,.025));
  assert(stride.advance(.05,1,false,false,gaits)&&stride.index==0);
  auto torso=base,root=base,walking=base;
  torso[3]=torso[5]=root[3]=root[5]=walking[3]=walking[5]=0;
  torso[4]=15;root[4]=30;walking[4]=5;
  assert(near(aimpose::rebaseTorso(torso,root,walking)[4],40));
  aimpose::CameraLibrary cameras;
  std::istringstream missingFrames("EF_RANGED_1 hold_crossbow 2.6667 161 waist 1");
  assert(!cameras.load(missingFrames));
  auto& camera=cameras.clips["crossbow_aim"];
  camera.length=5.3333;
  auto targetFrame=base;targetFrame[0]=16;
  camera.joints["leftitem"]={base,targetFrame};
  assert(cameras.find("animation.epicfight.combat.crossbow_aim_mid")==&camera);
  assert(cameras.find("animation.epicfight.combat.javelin_aim_mid")==nullptr);
  assert(camera.sample(base,"rightleg",1.,true)==base);
  assert(near(camera.sample(base,"leftitem",camera.length*1.5,true)[0],(base[0]+16)*.5));
  assert(camera.sample(base,"leftitem",camera.length*1.5,false)==targetFrame);
  jointlink::Data shoulder{5,-2,1,0,0,0,1,1,1};
  auto delta=aimpose::relativeTo(shoulder,shoulder);
  assert(delta[0]==0&&delta[1]==0&&delta[2]==0&&delta[6]==1);
  auto held=aimpose::onSkeleton(camera.sample(delta,"leftitem",camera.length,false),shoulder);
  assert(held[0]==21&&held[1]==targetFrame[1]-2&&held[2]==targetFrame[2]+1);
  assert(aimpose::onSkeleton(camera.sample(delta,"leftleg",1.,true),shoulder)==shoulder);
  aimpose::Library samples;
  std::istringstream partialAim("EF_AIM_1 animation.epicfight.combat.bow_aim_mid 0.4333 27");
  assert(!samples.load(partialAim)&&samples.clips.empty());
  Registry registry;
  std::istringstream bad("44 89 bad");
  assert(!registry.load(bad)&&registry.items.empty());
  // Values from NeoForge 21.17.3.1 CubicBezierCurve, range [1,3].
  trail::Curve curve({0,0,0},{1,2,3},{2,-1,4},{3,4,-2});
  double y[]={2,1.284375,.275,-.621875,-1,-.559375,.575,2.171875,4};
  double z[]={3,3.678125,4.175,4.334375,4,3.06875,1.65,-.09375,-2};
  for(int n=0;n<=8;++n){
   auto v=curve.at(n/8.);
   assert(near(v.x,1.+n*.25)&&near(v.y,y[n])&&near(v.z,z[n]));
  }
  Strip s{};
  s.skin.life=4;
  s.keys={{0,{-1,0,-1},{-1,1,1}},{.1,{1,0,-1},{1,1,1}}};
  int triangles=0;
  auto frame=[&](double t){
   ribbon(s,t,[](auto p,double,bool){return p;},[&](Vertex a,Vertex b,Vertex c){
    for(auto v:{a,b,c})assert(v.p.z>.04999&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);
    ++triangles;
   });
  };
  frame(0);frame(.31);assert(!triangles);
  frame(.05);assert(triangles==2);
  auto partial=s;
  assert(!stopEmission(partial,0)&&!stopEmission(partial,.31));
  assert(stopEmission(partial,.025)&&near(partial.keys.back().tip.x,-.5));
  assert(near(partial.expiry(),.225));
  partial.keys.push_back({.05,{0,0,0},{0,0,1}});
  assert(stopEmission(partial,.025)&&partial.keys.size()==2);
  for(bool fixed:{true,false}){
   partial.fixedFade=fixed;
   for(auto t:{.125,.226}){
    int count=0;
    ribbon(partial,t,[](auto p,double,bool){return p;},[&](Vertex a,Vertex b,Vertex c){
     ++count;
     for(auto v:{a,b,c})assert(v.p.x<=-.5&&v.alpha>=0&&v.alpha<=.50001);
    });
    assert(count==(t<.225?2:0));
   }
  }
  auto lens=handLens(.5625,1.,0.,0.);
  assert(near(lens[1],1.428148)&&near(lens[0]/lens[1],.5625));
  assert(near(handLens(.5,1.,.625,1.25)[0],.625));
  assert(near(handLens(.5,1.,.5,1.)[1],lens[1]));
  SkinBounds skin;
  std::istringstream incomplete("EF_BODY_1 head -4 -8 -4 4 0 4");
  assert(!skin.load(incomplete));
  std::ostringstream lines;
  lines<<"EF_BODY_1 ";
  for(int i=0;i<11;++i)lines<<"bone"<<i<<" -1 0 -2 2 5 2 ";
  std::istringstream complete(lines.str());
  assert(skin.load(complete));
  pose::Matrix bend;
  bend.m[0]=bend.m[5]=0;bend.m[1]=-1;bend.m[4]=1;bend.m[3]=8;
  auto armBox=SkinBounds::transform(skin.parts[0],bend);
  assert(near(armBox[0].x,8)&&near(armBox[0].y,-1)&&near(armBox[7].x,3)&&near(armBox[7].z,2));
  Attachment attachment;
  Strip hand{};
  hand.keys={{0,{0,1,0},{0,1,-1}},{.1,{0,1,0},{0,1,-1}}};
  hand.hand=0;hand.localTip={0,0,-16};
  pose::Matrix socket;
  socket.m[7]=8;socket.m[3]=-1.6;
  assert(near(attachment.track(hand,0,socket,false),.1));
  socket.m[3]=-3.2;
  assert(near(attachment.track(hand,.1,socket,false),.2));
  assert(near(attachment.adjust({0,1,-1},.05,true).x,.15));
  attachment.reset();
  socket.m[0]=socket.m[10]=-1;socket.m[7]=8.8;socket.m[3]=1.6;
  assert(near(attachment.track(hand,0,socket,true),.1));
  assert(near(attachment.adjust({0,1,-1},0,true).z,-1.));
  socket.m[3]=160;
  assert(attachment.track(hand,.1,socket,true)>1&&near(attachment.adjust({},.1,false).x,0));
  // A perfect wrist can still be far from a curved particle segment.
  // The correction must preserve that curvature.
  hand.sockets=hand.keys;
  hand.sockets.insert(hand.sockets.begin()+1,{.05,{.3,1,0},{.3,1,-1}});
  attachment.reset();
  socket.m[3]=4.8;
  assert(near(attachment.track(hand,.05,socket,true),0));
  assert(near(attachment.adjust({0,1,-1},.05,true).x,0));
  Travel travel;
  travel.push(.10,{{0,0,0},179});
  travel.push(.15,{{1,0,0},-179});
  auto middle=travel.at(.125,{});
  assert(near(middle.feet.x,.5)&&near(middle.yawDegrees,180));
  travel.push(.16,{{15,0,0},0});
  assert(near(travel.at(.10,{}).feet.x,15)); // never streak across a teleport
  trail::Box box;
  for(int i=0;i<8;++i)box[i]={i&1?.5:-.5,i&2?.5:-.5,i&4?3.:2.};
  Shadow shade;
  assert(shade.create(box)&&shade.count==5);
  Triangle triangle{Vertex{{0,0,4},0,0,1},Vertex{{.5,0,4},1,0,1},Vertex{{0,.5,4},0,1,1}};
  std::vector<Triangle> visible;
  shade.subtract(triangle,visible);
  assert(visible.empty());
  triangle[1].p.x=2;
  shade.subtract(triangle,visible);
  assert(visible.size()==1);
  for(auto v:visible.front())assert(v.p.x>=1.-1.e-6&&near(v.u,v.p.x*.5));
  visible.clear();
  for(auto& v:triangle)v.p.z=1.;
  shade.subtract(triangle,visible);
  assert(visible.size()==1);
 }

 if(argc<2){std::array<std::byte,8> empty{};bool rejected=false;try{rig::decode(empty);}catch(std::runtime_error const&){rejected=true;}assert(rejected);return 0;}
 auto rigs=rig::load(argv[1]);
 if(argc>=3){
  assert(rigs.size()==14);std::size_t total=0;for(auto const& r:rigs)total+=r.joints.size();assert(total==250);
  auto lib=cache::load(argv[2]);auto b=std::find_if(rigs.begin(),rigs.end(),[](auto const& r){return r.name=="entity/biped";});assert(b!=rigs.end());
  auto tool=std::find_if(b->joints.begin(),b->joints.end(),[](auto const& j){return j.name=="Tool_R";});assert(tool!=b->joints.end());
  for(auto side:{"left","right"}){
   auto path=std::string("biped/skill/knockdown_wakeup_")+side;
   auto c=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& x){return x.name==path;});
   assert(c!=lib.clips.end());
   auto bound=rig::bind(*b,*c);assert(bound&&bound->separateTravel);
   double last=0.;
   for(int tick=0;tick<=12;++tick){
    auto d=rig::sideTravel(*b,*bound,tick*.05f);
    assert(d&&std::abs(*d-last)<.75);
    last=*d;
   }
   assert(near(last,path.ends_with("left")?2.491051:2.500757));
  }
  for(auto key:{"forward","backward","left","right"}){
   auto path=std::string("biped/skill/step_")+key;
   auto c=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& x){return x.name==path;});
   assert(c!=lib.clips.end());
   auto bound=rig::bind(*b,*c);assert(bound&&bound->separateTravel);
   double last=0.;
   for(int tick=0;tick<=7;++tick){
    float at=tick*.05f;
    bool side=path.ends_with("left")||path.ends_with("right");
    auto d=side?rig::sideTravel(*b,*bound,at):rig::attackTravel(*b,*bound,at);
    assert(d&&std::abs(*d-last)<1.);
    last=*d;
   }
   double expected=path.ends_with("left")?1.518147:path.ends_with("right")?1.437085:
                   path.ends_with("backward")?-1.344226:1.342043;
   assert(near(last,expected));
  }
  for(bool backward:{false,true}){
   auto path=backward?"biped/skill/roll_backward":"biped/skill/roll_forward";
   auto c=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& x){return x.name==path;});
   assert(c!=lib.clips.end());
   auto bound=rig::bind(*b,*c);assert(bound&&bound->separateTravel);
   // Forge Layer.update skips DynamicAnimation.tick once AnimationPlayer
   // marks the clip ended. The 0.6333 s roll last moves at 0.60 s.
   double travel=0.;
   constexpr double recovery=.6333+dodge::link;
   for(unsigned tick=0;dodge::moving(tick,recovery);++tick){
    auto from=rig::attackTravel(*b,*bound,float(dodge::sampleTime(tick,recovery)));
    auto to=rig::attackTravel(*b,*bound,float(dodge::sampleTime(tick+1,recovery)));
    assert(from&&to);
    travel+=dodge::step(*from,*to,travel,backward,!dodge::moving(tick+1,recovery));
   }
   assert(near(travel,backward?-3.486076:3.514200));
   double last=0;
   for(int i=0;i<=13;++i){
    auto d=rig::attackTravel(*b,*bound,i/20.f);assert(d);
    assert(backward?*d<=last+1e-5:*d>=last-1e-5);
    rig::Sample sample;assert(rig::evaluate(*b,*bound,i/20.f,sample));
    assert(near(sample.model[0].m[11],b->joints[0].bind.m[11]));
    last=*d;
   }
   std::cout<<path<<" travel "<<last<<" blocks"<<std::endl;
   assert(std::abs(last-(backward?-3.499568:3.519203))<.001);
  }
  for(auto const& phase:std::array<std::string_view,4>{"biped/combat/sword_auto1","biped/combat/sword_auto2","biped/combat/sword_auto3","biped/combat/sword_dash"}){
   auto c=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& x){return x.name==phase;});assert(c!=lib.clips.end());auto bound=rig::bind(*b,*c);assert(bound);
   rig::Sample sample;for(unsigned frame=0;frame<=12;++frame)assert(rig::evaluate(*b,*bound,frame/20.f,sample));
   if(bound->dashRoot){
    double last=0;
    for(int i=0;i<=12;++i){
     auto d=rig::dashDistance(*b,*bound,i/20.f);assert(d&&*d>=last-.00001);
     assert(rig::evaluate(*b,*bound,i/20.f,sample));
     assert(near(sample.model[0].m[11],b->joints[0].bind.m[11]));
     last=*d;
    }
    std::cout<<"Dash distance "<<last<<" blocks\n";
    assert(last>1.47&&last<1.49);
    for(int angle:{0,90,180,-90}){
     auto rad=angle*std::numbers::pi/180.;
     collision::Vec forward{-std::sin(rad),0,std::cos(rad)};
     auto actor=[&](float t){return worldsword::ActorPose{forward*rig::dashDistance(*b,*bound,t).value(),double(angle)};};
     std::array<bool,12> hits{};
     for(unsigned tick:{4u,5u}){
      auto a=(tick-1)/20.f,z=tick/20.f;
      targetedsword::Contact contact{0,reference::dash,a,z,actor(a),actor(z)};
      sweep::Samples sweep;
      assert(targetedsword::sample(contact,*b,*bound,tool-b->joints.begin(),sample,sweep));
      for(int i=0;i<12;i++){
       auto center=forward*(i*.5)+collision::Vec{0,.9,0};
       hits[i]=hits[i]||targetedsword::overlaps(sweep,{center,{.3,.9,.3}});
      }
     }
     std::cout<<"Dash hit grid at "<<angle<<" degrees: ";
     for(bool x:hits)std::cout<<x;
     std::cout<<"\n";
     for(int i=0;i<12;++i)assert(hits[i]==(i>=2&&i<=8));
    }
   }
   for(unsigned tick=0;tick<=144;++tick){
    auto t=tick/240.f;assert(rig::evaluate(*b,*bound,t,sample));
    auto view=firstperson::project(sample.model[tool-b->joints.begin()],t,.6);
    assert(view&&std::abs(view->x)<=.681&&std::abs(view->roll)<=93.01);
    if(!tick||tick==144)assert(view->x==0&&view->yaw==0);
   }
   std::cout<<phase<<" sampled with "<<b->joints.size()<<" source joints\n";
  }
  weaponpreview::Catalog catalog;
  for(auto const& clip:lib.clips)if((clip.name.starts_with("biped/")||clip.name.starts_with("wither_skeleton/"))&&!catalog.add(*b,clip))
   std::cout<<"Unbound "<<clip.name<<std::endl;
  catalog.buildSequences();
  if(argc==4){
   trail::Registry registry;
   std::ifstream config(argv[3]);
   assert(registry.load(config));
   auto sample=[&](std::string_view path,std::string_view main,std::string_view off="",double rate=1.){
    return trail::build(registry,*b,catalog,path,main,off,.10,rate);
   };
   // 21 mob attacks plus two shared greatsword swings. The paired strikes
   // and the first longsword attack each emit two independent strips.
   auto swings=[&](auto const& chain,std::string_view item,std::string_view off,std::initializer_list<unsigned> counts){
    assert(chain.size()==counts.size());
    unsigned i=0;
    for(auto count:counts){
     auto const& p=chain[i++];
     auto shared=p.clip.starts_with("biped/combat/greatsword_auto");
     double rate=shared?1.:std::round(p.duration*1000.)/1000.;
     auto strips=trail::build(registry,*b,catalog,p.clip,item,off,p.blend/rate,rate);
     assert(strips.size()==count);
     unsigned window=0;
     for(auto const& w:registry.windows){
      if(w.path!=weapons::asset(p.clip))continue;
      assert(window<strips.size());
      auto const& strip=strips[window++];
      assert(strip.keys.size()>1&&strip.keys.back().time>strip.keys.front().time);
      assert(strip.hand==(w.joint=="Tool_L"?1:0));
      assert(near(strip.keys.front().time,(p.blend+w.start)/rate));
      assert(near(strip.keys.back().time,(p.blend+w.end)/rate));
      assert(!strip.sockets.empty());
     }
     assert(window==count);
     if(count==2){
      // Interrupt after the first window starts but before the second one.
      auto first=strips[0].keys.front().time,second=strips[1].keys.front().time;
      if(first<second){
       double cut=(first+second)*.5;
       assert(trail::stopEmission(strips[0],cut));
       assert(!trail::stopEmission(strips[1],cut));
      }
     }
    }
   };
   swings(undead::skeleton,"minecraft:stone_sword","",{1,1,1});
   swings(undead::oneHand,"minecraft:iron_sword","",{1,1});
   swings(undead::oneHand,"minecraft:golden_axe","",{1,1});
   swings(undead::dagger,"epicfight:iron_dagger","",{1,1,1});
   swings(undead::knives,"epicfight:iron_dagger","epicfight:iron_dagger",{0,2});
   swings(undead::paired,"minecraft:iron_sword","minecraft:iron_sword",{2,2,2});
   swings(undead::katana,"epicfight:uchigatana","",{1,1,1});
   swings(undead::tachi,"epicfight:iron_tachi","",{2,1,1});
   swings(undead::greatsword,"epicfight:iron_greatsword","",{1,1,1});
   swings(undead::polearm,"epicfight:iron_spear","",{1,1,0});
   swings(undead::spear,"epicfight:iron_spear","minecraft:shield",{0});
   swings(undead::axes,"minecraft:iron_axe","",{0,0,0});
   auto folder=std::filesystem::path(argv[3]).parent_path();
   if(std::filesystem::exists(folder/"mob.efrg")){
    auto models=rig::load(folder/"mob.efrg");
    auto clips=cache::load(folder/"mob.efac");
    auto model=std::find_if(models.begin(),models.end(),[](auto& m){return m.name=="entity/biped";});
    assert(model!=models.end());
    weaponpreview::Catalog axes;
    registry.addVindicatorAxes(undead::axes);
    for(auto const& phase:undead::axes){
     auto c=std::find_if(clips.clips.begin(),clips.clips.end(),[&](auto& v){return v.name==phase.clip;});
     assert(c!=clips.clips.end()&&axes.add(*model,*c));
     double rate=std::round(phase.duration*1000.)/1000.;
     auto run=[&](std::string_view item){
      return trail::build(registry,*model,axes,phase.clip,item,"",phase.blend/rate,rate);
     };
     assert(run("minecraft:iron_sword").empty());
     auto strips=run("minecraft:iron_axe");
     assert(strips.size()==1&&strips[0].hand==0&&strips[0].skin.life==6);
     assert(strips[0].skin.r==216&&strips[0].skin.b==216);
     assert(near(strips[0].keys.front().time,(phase.blend+phase.preDelay)/rate));
     assert(near(strips[0].keys.back().time,(phase.blend+phase.contact)/rate));
    }
   }
   auto tachi=sample("biped/combat/tachi_auto1","epicfight:iron_tachi");
   assert(tachi.size()==1&&tachi.front().sockets.size()>=25);
   // At 459 ms the Java spline leads the actual tachi by 0.283 blocks.
   auto tipAt=[](auto const& path,double time){
    auto it=std::lower_bound(path.begin()+1,path.end(),time,[](auto const& e,double t){return e.time<t;});
    auto a=it-1;
    return a->tip+(it->tip-a->tip)*((time-a->time)/(it->time-a->time));
   };
   auto const& entry=catalog.entries()[*catalog.find("biped/combat/tachi_auto1")];
   rig::Sample atCut;
   assert(rig::evaluate(*b,entry.pose,.359f,atCut));
   auto realTip=pose::transformPoint(atCut.model[tool-b->joints.begin()],tachi.front().skin.tip);
   auto gap=[&](auto const& path){
    auto d=realTip-tipAt(path,.459);
    return std::sqrt(collision::dot(d,d));
   };
   assert(std::abs(gap(tachi.front().keys)-.28267)<.001);
   assert(gap(tachi.front().sockets)<.01);
   for(auto const& w:registry.windows){
    assert(w.path!="biped/combat/spear_onehand_auto");
    assert(!w.path.ends_with("_airslash"));
   }
   auto shieldThrust=sample("biped/combat/spear_onehand_auto","epicfight:iron_spear","minecraft:shield");
   assert(shieldThrust.empty()); // Neither reference declares a trail for this thrust.
   auto spear=sample("biped/combat/spear_twohand_auto1","epicfight:iron_spear");
   assert(spear.size()==1&&spear[0].skin.life==6&&spear[0].keys.size()==17);
   assert(near(spear[0].keys.front().time,.3)&&near(spear[0].keys.back().time,.4));
   auto sword=sample("biped/combat/sword_auto1","minecraft:iron_sword","",2.);
   assert(sword.size()==1&&near(sword[0].keys.back().time,.15));
   auto enhanced=[&](std::string_view path,std::string_view item,double rate=1.){
    return trail::build(registry,*b,catalog,path,item,"",.1,rate,0.,true);
   };
   auto slash=enhanced("biped/combat/sword_auto1","minecraft:iron_sword",2.);
   assert(slash.size()==1&&slash[0].skin.texture==2&&sword[0].skin.texture==0);
   assert(near(slash[0].expiry()-sword[0].expiry(),.1)&&slash[0].keys.size()==sword[0].keys.size());
   auto tempo=enhanced("biped/skill/rushing_tempo1","epicfight:iron_tachi");
   assert(tempo.size()==1&&tempo[0].skin.texture==1&&tempo[0].skin.life==tachi[0].skin.life+2);
   auto thrust=enhanced("biped/combat/spear_twohand_auto1","epicfight:iron_spear");
   assert(thrust.size()==1&&thrust[0].skin.life==spear[0].skin.life&&thrust[0].skin.texture==spear[0].skin.texture);
   assert(sample("biped/combat/dagger_auto1","epicfight:iron_dagger").empty());
   auto paired=sample("biped/combat/dagger_dual_auto4","epicfight:diamond_dagger","epicfight:iron_dagger");
   assert(paired.size()==2&&paired[0].skin.r==216&&paired[1].skin.r==51);
   assert(spear[0].keys[12].tip.z < -2.7&&spear[0].keys[12].tip.z > -2.8);
   assert(spear[0].keys[12].tip.x > .34&&spear[0].keys[12].tip.x < .37);
   double opacity=0;
   int count=0;
   auto draw=[&](double time){
    trail::ribbon(spear[0],time,[](auto p,double,bool){return collision::Vec{p.x,p.y-1.67,-p.z};},
     [&](auto a,auto d,auto e){
      ++count;
      for(auto v:{a,d,e}){
       assert(v.p.z>.0499&&v.u>=0&&v.u<=1&&v.alpha>=0&&v.alpha<=1);
       opacity=std::max(opacity,v.alpha);
      }
     });
   };
   draw(.29);draw(.71);assert(!count);draw(.36);assert(count&&near(opacity,1.));
   opacity=0;draw(.55);assert(near(opacity,.5));
   std::cout<<"Spear, sword, dual dagger and trail projection checks passed\n";
   return 0;
  }
  auto audit=weapons::audit([&](std::string_view path){return catalog.find(path).has_value();});
  std::cout<<audit.missing<<" missing runtime weapon references of "<<audit.references<<std::endl;
  assert(!audit.missing);
  assert(!undead::canStart({0,0,1.81},1.62));
  assert(!undead::canStart({0,1.7,0},1.62));
  assert(undead::canStart({0,0,1.7},1.62));
  using undead::select;
  using undead::Pattern;
  assert(select("minecraft:skeleton","minecraft:bow").pattern==Pattern::archer);
  assert(select("minecraft:drowned","minecraft:trident").pattern==Pattern::spear);
  assert(select("minecraft:stray","minecraft:iron_sword").pattern==Pattern::bones);
  assert(select("minecraft:husk","minecraft:iron_hoe").pattern==Pattern::tool);
  assert(select("minecraft:drowned","minecraft:iron_pickaxe").pattern==Pattern::tool);
  for(auto style:{undead::rider("minecraft:skeleton","minecraft:iron_sword","","minecraft:skeleton_horse"),
                  select("minecraft:zombie","epicfight:iron_tachi"),
                  select("minecraft:zombie_villager_v2","epicfight:iron_longsword"),
                  select("minecraft:husk","epicfight:uchigatana"),
                  select("minecraft:zombie","epicfight:diamond_spear","minecraft:shield"),
                  select("minecraft:drowned","epicfight:iron_spear"),
                  select("minecraft:husk","epicfight:iron_dagger"),
                  select("minecraft:husk","epicfight:iron_dagger","epicfight:iron_dagger"),
                  select("minecraft:zombie","minecraft:iron_sword","minecraft:iron_sword")}){
   assert(style.pattern!=Pattern::native);
   for(unsigned i=0;i<style.phases().size();++i){
    auto phase=style.phases()[i];
    auto source=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto& c){return c.name==phase.clip;});
    assert(source!=lib.clips.end());
    auto bound=rig::bind(*b,*source);assert(bound);
    auto travel=rig::attackTravel(*b,*bound,float(phase.recovery));assert(travel);
    undead::Series series;series.equip(style);series.next=i;series.begin({{},0},1.);
    unsigned swings=0,hits=0;
    rig::Sample scratch;sweep::Samples boxes;
    while(series.attacking()){
     swings+=series.swing();
     auto z=rig::attackTravel(*b,*bound,float(series.at(series.age+1))).value();
     hits+=series.sample(*b,*bound,tool-b->joints.begin(),{{0,0,z},0},{{0,1,1},{10,10,10}},scratch,boxes);
    }
    unsigned expected=style.pattern==Pattern::knives&&!i?3:
     ((style.pattern==Pattern::longblade||style.pattern==Pattern::tachi)&&!i)||(style.pattern==Pattern::paired&&i<2)?2:1;
    std::cout<<phase.clip<<" swings "<<swings<<" contacts "<<hits<<std::endl;
    assert(swings==expected&&hits==expected);
   }
  }
  for(auto style:{select("minecraft:husk","epicfight:netherite_greatsword"),select("minecraft:husk",""),select("minecraft:zombie","minecraft:iron_sword"),
                  select("minecraft:drowned","minecraft:iron_shovel"),select("minecraft:husk","minecraft:iron_axe"),
                  select("minecraft:skeleton","minecraft:stone_sword"),select("minecraft:wither_skeleton","minecraft:stone_sword")}){
   assert(!style.phases().empty());
   assert(!undead::canStart({0,0,style.range()},1.62,style.range()));
   for(double range:{1.,1.5,style.range()-.01,4.,5.}){
   undead::Series series;
   series.equip(style);
   for(auto phase:style.phases()){
    auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& c){return c.name==phase.clip;});
    assert(clip!=lib.clips.end());
    auto pose=rig::bind(*b,*clip);assert(pose&&pose->separateTravel);
    rig::Sample scratch;sweep::Samples boxes;
    collision::Box target{{0,.9,range},{.3,.9,.3}};
    auto distance=rig::attackTravel(*b,*pose,float(phase.recovery));
    assert(distance&&*distance>0);
    series.begin({{},0},targetedsword::dashScale({{},0},target,.6,*distance));
    assert(series.phase().clip==phase.clip);
    unsigned hits=0,swings=0;
    while(series.attacking()){
     swings+=series.swing();
     auto at=series.at(series.age+1);
     auto z=rig::attackTravel(*b,*pose,float(at)).value()*series.scale;
     if(series.sample(*b,*pose,tool-b->joints.begin(),{{0,0,z},0},target,scratch,boxes)){
      // A final fractional tick ends after contact. Only the
      // intersection of this tick and the strike window is swept.
      ++hits;
      auto previous=series.at(series.age-1);
      assert(at>phase.preDelay&&previous<phase.contact);
      assert(std::min(at,phase.contact)>std::max(previous,phase.preDelay));
      assert(boxes.count==(phase.clip=="zombie/attack3"?1:3));
      if(style.pattern==Pattern::bones){
       auto expected=collision::swordHalf.z*(style.wither?1.2:1.);
       assert(std::abs(boxes.boxes[0].half.z-expected)<.001);
      }
     }
    }
    std::cout<<"Undead "<<phase.clip<<" range="<<range<<" hits="<<hits<<std::endl;
    // The second sweep and slam reach targets that retreat after the
    // start check. This does not allow starting the action at four.
    bool extended=range==4.&&style.pattern==Pattern::great&&phase.clip!="biped/combat/greatsword_auto1";
    assert(swings==1&&hits==(range<style.range()||extended));
   }
   assert(!series.next);
   series.begin({{},0},1);
   series.equip({});
   assert(!series.attacking()&&!series.next);
   }
  }
  unsigned checked=0,variants=0,grapples=0;
  for(auto phase:arsenal::phases){
   auto name=weapons::asset(phase.clip);
   auto clip=std::find_if(lib.clips.begin(),lib.clips.end(),[&](auto const& c){return c.name==name;});
   assert(clip!=lib.clips.end());
   auto bound=rig::bind(*b,*clip);assert(bound);
   auto identity=[](float)->std::optional<pose::Matrix>{return pose::Matrix{};};
   rig::Sample sample;sweep::Samples boxes;
   if(name=="biped/skill/blade_rush_try"||name=="biped/skill/blade_rush_execute"||name=="biped/skill/blade_rush_failed"){
    for(int i=0;i<=20;++i)assert(rig::evaluate(*b,*bound,float(phase.duration*i/20.),sample));
    if(name=="biped/skill/blade_rush_try"){
     auto world=[&](float at){
      auto feet=rush::location(bound->coord,rush::approach,{},{0,0,4.5},at);
      assert(feet);return worldsword::modelToWorld({*feet,0});
     };
     auto end=world(.36f);
     assert(end&&near(end->m[11],4.000041));
     auto part=phase;part.preDelay=.35;part.contact=.36;
     assert(sweep::collect(*b,*bound,tool-b->joints.begin(),part,.35,.36,1.,0,world,sample,boxes,weapons::Family::DAGGER));
     assert(targetedsword::overlaps(boxes,{{0,.975,4.5},{.3,.975,.3}}));
     assert(!targetedsword::overlaps(boxes,{{0,.975,7},{.3,.975,.3}}));
    }else if(name=="biped/skill/blade_rush_execute"){
     auto start=rush::attached(bound->coord,{0,0,4.5},180,0.);
     auto end=rush::attached(bound->coord,{0,0,4.5},180,phase.duration);
     assert(start&&end&&std::abs(start->z-4.01)<.001&&std::abs(end->z-8.47)<.001);
    }else assert(bound->separateTravel&&rig::attackTravel(*b,*bound,.85f));
    ++grapples;continue;
   }
   for(int i=0;i<=20;i++){
    auto t=float(phase.recovery*i*.05);
    if(name.ends_with("_airslash")){
     auto dy=rig::airDelta(*b,*bound,t,t+.05f);
     assert(dy&&std::isfinite(*dy));
     assert(rig::airDelta(*b,*bound,t,t).value()==0);
     if(name=="biped/combat/greatsword_airslash"&&i==0)assert(*dy>0);
    }
    if(name.starts_with("biped/skill/blade_rush_combo")){
     auto cut=unsigned(name.back()-'1');
     auto window=rush::cuts[cut];
     auto route=rush::Route{12,{0,0,5},window};
     auto prev=rush::location(bound->coord,window,{},{0,0,5},t);
     assert(prev);
     auto step=route.step(bound->coord,{},*prev,t,t+.05);
     assert(step&&collision::finite(*step));
     auto rotated=rush::location(bound->coord,window,{},{-5,0,0},t);
     assert(rotated&&near(rotated->x,-prev->z)&&near(rotated->z,prev->x));
    }else if(name=="biped/skill/greatsword_slam"){
     auto route=meteor::aim(weapons::Family::TACHI,false,90,{0,12,0},{});
     auto at=route.displacement(bound->coord,t);
     assert(at&&collision::finite(*at)&&at->y<=.001&&std::abs(at->z)<1e-6);
    }else assert(rig::attackTravel(*b,*bound,t));
   }
   if(name=="biped/combat/tachi_auto1"){
    assert(rig::evaluate(*b,*bound,0,sample));
    assert(near(sample.model[0].m[7],.688773));
    assert(sample.model[0].m[5]>.99);
    auto travel=rig::attackTravel(*b,*bound,.55f);
    assert(travel&&*travel>1.2&&*travel<1.3);
    std::cout<<"Tachi opener height "<<sample.model[0].m[7]<<" travel "<<*travel<<std::endl;
   }
   bool covered=false;
   for(auto const& combo:weapons::combos){
    bool innate=phase.clip.starts_with("biped/skill/eviscerate_")&&combo.family==weapons::Family::DAGGER&&combo.style==weapons::Style::ONE_HAND;
    if(phase.clip=="biped/skill/the_guillotine"&&combo.family==weapons::Family::AXE&&combo.style==weapons::Style::ONE_HAND){
     innate=true;
     assert(bound->coord.size()==6);
     assert(near(rig::attackTravel(*b,*bound,1.1f).value(),2.230474));
     assert(near(rig::attackHeight(*bound,.2667f).value(),.718599));
     assert(near(rig::attackHeight(*bound,.6167f).value(),.827413));
     assert(near(rig::attackHeight(*bound,1.1f).value(),-.023896));
    }
    if(phase.clip=="biped/skill/sharp_stab"&&combo.family==weapons::Family::LONGSWORD&&combo.style==weapons::Style::ONE_HAND){
     innate=true;
     assert(bound->coord.size()==4);
    }
    bool glove=phase.clip=="biped/skill/relentless_combo";
    if((glove&&combo.family==weapons::Family::FIST)||
       (phase.clip=="biped/skill/dancing_edge"&&combo.family==weapons::Family::SWORD&&combo.style==weapons::Style::TWO_HAND)){
     innate=true;
     auto skillIndex=glove?arsenal::flurry:arsenal::dance;
     for(unsigned i=0;i<targetedsword::starts(skillIndex).size();++i){
      auto part=phase;
      part.preDelay=targetedsword::starts(skillIndex)[i];part.contact=targetedsword::ends(skillIndex)[i];
      assert(sweep::socket(phase.clip,part.preDelay)==(glove?"Root":i==1?"Tool_L":"Tool_R"));
      assert(sweep::collect(*b,*bound,tool-b->joints.begin(),part,part.preDelay,part.contact,1.,0,identity,sample,boxes,combo.family));
      for(auto const& box:boxes.view())assert(collision::valid(box));
     }
    }
    bool rushCombo=phase.clip.starts_with("biped/skill/blade_rush_combo");
    if(rushCombo&&combo.family==weapons::Family::DAGGER&&combo.style==weapons::Style::TWO_HAND){
     innate=true;
     auto cut=unsigned(phase.clip.back()-'1');
     auto window=rush::cuts[cut];
     auto start=rush::location(bound->coord,window,{0,0,0},{0,0,5},0.);
     auto end=rush::location(bound->coord,window,{0,0,0},{0,0,5},1.);
     assert(start&&end&&near(start->z,0.));
     std::cout<<"Rush "<<cut<<" end "<<end->x<<" "<<end->y<<" "<<end->z<<std::endl;
     assert(end->z>9.&&end->z<11.);
     for(double angle:{0.,90.,180.,-90.}){
      double a=angle*std::numbers::pi/180.;
      collision::Vec goal{-4.5*std::sin(a),0,4.5*std::cos(a)};
      auto world=[&](float t){
       auto p=rush::location(bound->coord,window,{},goal,t);
       assert(p);return worldsword::modelToWorld({*p,angle});
      };
      bool hit=false;
      for(double t=phase.preDelay;t<phase.contact-1e-7;t+=.05){
       assert(sweep::collect(*b,*bound,tool-b->joints.begin(),phase,t,t+.05,1.,0,world,sample,boxes,combo.family));
       hit|=targetedsword::overlaps(boxes,{goal+collision::Vec{0,.975,0},{.3,.975,.3}});
      }
      assert(hit);
     }
    }
    if(phase.clip.starts_with("biped/skill/battojutsu")&&combo.family==weapons::Family::UCHIGATANA&&
       combo.style==weapons::Style::TWO_HAND)innate=true;
    if(phase.clip.starts_with("biped/skill/grasping_spire_")&&combo.family==weapons::Family::SPEAR&&
       combo.style==weapons::Style::TWO_HAND)innate=true;
    bool tidal=phase.clip.starts_with("biped/skill/tsunami");
    if(tidal&&combo.family==weapons::Family::TRIDENT&&combo.style==weapons::Style::ONE_HAND){
     assert(bound->tidal&&bound->separateTravel&&sweep::socket(phase.clip,.4)=="Root");
     double total=0.;
     for(int i=0;i<30;++i){
      auto flat=rig::waterStep(*b,*bound,i*.05f,(i+1)*.05f,0);
      auto up=rig::waterStep(*b,*bound,i*.05f,(i+1)*.05f,-90);
      assert(flat&&up&&near(flat->forward,up->up)&&near(-flat->up,up->forward));
      total+=flat->forward;
     }
     assert(std::abs(total-(phase.clip.ends_with("reinforced")?17.21:9.21))<.02);
     assert(near(total,rig::attackTravel(*b,*bound,1.5f).value()));
    }
    if((tidal||phase.clip=="biped/skill/wrathful_lighting")&&combo.family==weapons::Family::TRIDENT&&
       combo.style==weapons::Style::ONE_HAND)innate=true;
    bool tempo=phase.clip.starts_with("biped/skill/rushing_tempo");
    if(phase.clip=="biped/skill/heartpiercer"&&combo.family==weapons::Family::SPEAR&&combo.style==weapons::Style::ONE_HAND){
     innate=true;
     for(unsigned i=0;i<3;++i){
      auto thrust=phase;
      thrust.preDelay=epic::innate::Heartpiercer::start[i];thrust.contact=epic::innate::Heartpiercer::end[i];
      assert(sweep::collect(*b,*bound,tool-b->joints.begin(),thrust,thrust.preDelay,thrust.contact,1.,0,identity,sample,boxes,combo.family));
      assert(boxes.count==3);
      for(auto const& box:boxes.view())assert(collision::valid(box));
     }
    }
    if(tempo&&combo.family==weapons::Family::TACHI&&combo.style==weapons::Style::TWO_HAND)innate=true;
    if(phase.clip=="biped/skill/greatsword_slam"&&meteor::supported(combo.family)){
     innate=true;
     auto plan=meteor::aim(combo.family,false,75,{0,10,0},{0,0,3});
     auto begin=plan.displacement(bound->coord,0),end=plan.displacement(bound->coord,.2);
     assert(begin&&end&&std::abs(begin->y)<1e-5&&end->y<-10&&end->z>3);
     // Long drops from the gameplay trace, plus a near-limit vertical cast.
     for(auto [length,drop]:std::array<std::pair<double,double>,4>{{
        {32.8603,24.2522},{36.3633,24.2492},{29.9369,24.1768},{47.,47.}}}){
      auto run=meteor::aim(combo.family,false, std::asin(drop/length)*57.295779513,
                          {0,drop,0},{0,0,std::sqrt(length*length-drop*drop)});
      assert(run);
      double actual=0;
      for(unsigned age=0;age<24&&actual>-drop;++age){
       auto t=meteor::time(age+2,run.rate);
       auto key=run.displacement(bound->coord,t);
       assert(key);
       auto dy=run.descent(key->y,actual);
       assert(dy>=-5.5&&dy<=0);
       // Simulate partial native integration on the early ticks.
       actual=std::max(-drop,actual+std::max(dy,-2.5));
      }
      assert(actual==-drop);
     }
    }
    bool counter=phase.clip=="biped/skill/revelation_normal";
    bool heavyCounter=phase.clip=="biped/skill/revelation_twohand";
    if((counter&&combo.family==weapons::Family::SWORD&&combo.style==weapons::Style::ONE_HAND)||
       (heavyCounter&&combo.family==weapons::Family::GREATSWORD))innate=true;
    bool edge=phase.clip=="biped/skill/sweeping_edge";
    if(edge&&combo.family==weapons::Family::SWORD&&combo.style==weapons::Style::ONE_HAND)innate=true;
    bool spinning=phase.clip=="biped/skill/steel_whirlwind";
    if(spinning&&combo.family==weapons::Family::GREATSWORD)innate=true;
    if(!innate&&std::find(combo.basic.begin(),combo.basic.end(),phase.clip)==combo.basic.end()&&
       combo.dash!=phase.clip&&combo.air!=phase.clip&&combo.mount!=phase.clip)continue;
    bool one=heavyCounter||glove||phase.clip.ends_with("_dual_airslash")||
     phase.clip=="biped/combat/uchigatana_sheath_auto"||phase.clip=="biped/skill/battojutsu";
    unsigned expected=one?1u:(rushCombo||tidal)?2u:spinning?8u:
     phase.clip=="biped/combat/tachi_auto1"?6u:tempo||combo.family==weapons::Family::UCHIGATANA?5u:edge?4u:3u;
    assert(sweep::collect(*b,*bound,tool-b->joints.begin(),phase,phase.preDelay,phase.contact,1.,0,identity,sample,boxes,combo.family));
    assert(boxes.count==(sweep::paired(phase.clip)?2:1)*expected);
    if(combo.family==weapons::Family::SPEAR&&phase.clip.ends_with("_airslash")){
     // Sample both styles on the same synthetic jump arc. Shield use changes
     // the selected track, the attack rate and the first contact frame.
     bool shield=phase.clip=="biped/combat/spear_onehand_airslash";
     targetedsword::State attack;
     preview::Identity actor{99,0};
     worldsword::ActorPose pose{{0,0,0},0};
     std::string item="epicfight:iron_spear";
     auto off=shield?weapons::Family::SHIELD:weapons::Family::unknown;
     assert(attack.begin({actor,0,item,pose,true,false,{.off=off,.air=true,.weight=89}}));
     assert(arsenal::phases[*attack.startingClip()].clip==phase.clip);
     unsigned first=0,last=0,tall=0,low=0;
     for(unsigned tick=1;tick<=32;++tick){
      double t=double(tick)-5.;
      pose.feet.y=std::max(0.,1.25-.045*t*t);
      auto hit=attack.tick(actor,item,pose);
      if(!hit)continue;
      if(!first)first=tick;
      last=tick;
      assert(targetedsword::sample(*hit,*b,*bound,tool-b->joints.begin(),sample,boxes));
      if(!tall&&targetedsword::overlaps(boxes,{{0,.975,2},{.3,.975,.3}}))tall=tick;
      if(!low&&targetedsword::overlaps(boxes,{{0,.7,2},{.45,.7,.45}}))low=tick;
      assert(!targetedsword::overlaps(boxes,{{0,.975,4},{.3,.975,.3}}));
     }
     assert(first==(shield?6:8)&&last==(shield?9:11));
     assert(tall==(shield?7:9)&&low==(shield?6:9));
    }
    if(phase.clip=="biped/combat/greatsword_dash"){
     // EF Check loadout. Sweep the installed Tool_R track through the actual
     // root displacement and check both tall and short targets.
     targetedsword::State attack;
     preview::Identity actor{99,0};
     worldsword::ActorPose pose{{0,0,0},0};
     std::string item="epicfight:diamond_greatsword";
     assert(attack.begin({actor,0,item,pose,true,true,{.weight=89}}));
     unsigned close=0,low=0,events=0;
     for(unsigned tick=1;tick<=34;++tick){
      double time=std::max(0.,tick*attack.rate()*.05-phase.blend);
      pose.feet.z=rig::attackTravel(*b,*bound,float(time)).value();
      auto hit=attack.tick(actor,item,pose);
      if(attack.fracturesGround()){assert(tick==13);++events;}
      if(!hit)continue;
      assert(targetedsword::sample(*hit,*b,*bound,tool-b->joints.begin(),sample,boxes));
      if(!close&&targetedsword::overlaps(boxes,{{0,.975,2},{.3,.975,.3}}))close=tick;
      if(!low&&targetedsword::overlaps(boxes,{{0,.7,3},{.45,.7,.45}}))low=tick;
      assert(!targetedsword::overlaps(boxes,{{0,.975,4.5},{.3,.975,.3}}));
     }
     assert(events==1&&close==13&&low==13);
    }
    if(tempo||one){
     // Compare moving and fixed poses over a partially active tick.
     // MultiCollider spans both feet positions. A lone Collider samples the end.
     sweep::Samples fixed,traveling;
     auto start=std::max(0.,phase.preDelay-.01),end=phase.preDelay+.02;
     auto moving=[&](float time,double fraction){
      auto matrix=identity(time);matrix->m[3]+=fraction*.45;return matrix;
     };
     assert(sweep::collect(*b,*bound,tool-b->joints.begin(),phase,start,end,1.,0,identity,sample,fixed,combo.family));
     assert(sweep::collect(*b,*bound,tool-b->joints.begin(),phase,start,end,1.,0,moving,sample,traveling,combo.family));
     assert(fixed.count==expected&&traveling.count==expected);
     for(unsigned k=0;k<expected;++k)
      assert(near(traveling.boxes[k].center.x-fixed.boxes[k].center.x,.45*(one?1.:double(k)/(expected-1))));
    }
    if(spinning){
     assert(sweep::socket(phase.clip,0.)=="Root"&&bound->coord.size()==8);
     auto turn=rig::attackTravel(*b,*bound,1.f).value();
     auto end=rig::attackTravel(*b,*bound,2.5333f).value();
     std::cout<<"Whirlwind travel "<<turn<<" "<<end<<std::endl;
     assert(near(turn,1.618385)&&near(end,2.675813));
     assert(near(epic::innate::Whirlwind::travel(30,end,turn),1.618385*6.6666+1.057428));
    }
    for(auto const& box:boxes.view()){
     assert(collision::valid(box));
     assert(targetedsword::overlaps(boxes,{box.center,{.01,.01,.01}}));
    }
    assert(!targetedsword::overlaps(boxes,{{0,100,0},{.3,.9,.3}}));
    // Scan a standing target a quarter block at a time along the
    // attacker's facing. Report gaps and compare all four headings.
    std::uint64_t baseline=0;
    for(int angle:{0,90,180,-90}){
     auto radians=angle*std::numbers::pi/180.;
     collision::Vec forward{-std::sin(radians),0,std::cos(radians)};
     std::uint64_t mask=0;
     for(double t=phase.preDelay;t<phase.contact-1e-7;t+=.05){
      double end=std::min(t+.05,phase.contact);
      auto world=[&](float at){
       // The vertical slam is already on the floor during contact.
       double distance=(rushCombo||name=="biped/skill/greatsword_slam")?0.:rig::attackTravel(*b,*bound,at).value();
       return worldsword::modelToWorld({forward*distance,double(angle)});
      };
      assert(sweep::collect(*b,*bound,tool-b->joints.begin(),phase,t,end,1.,0,world,sample,boxes,combo.family));
      for(unsigned i=2;i<=48;++i){
       auto center=forward*(i*(tidal?.5:.25))+collision::Vec{0,.9,0};
       if(targetedsword::overlaps(boxes,{center,{.3,.9,.3}}))mask|=std::uint64_t{1}<<i;
      }
     }
     if(!angle)baseline=mask;
     assert(mask==baseline);
    }
    assert(baseline!=0);
    if(phase.clip=="biped/skill/battojutsu_dash"){
     auto distance=rig::attackTravel(*b,*bound,.8f).value();
     assert(near(distance,7.820061));
     // 7.82 blocks of travel plus a two-block body box and 0.3
     // target half-width. The last quarter-block sample is 10.0.
     assert(baseline==(std::uint64_t{1}<<41)-4);
    }else if(phase.clip=="biped/combat/tachi_auto1"){
     // The three extra samples reach the forward part of the arc.
     // The 0.6 x 1.8 dummy overlaps from 0.75 through 4 blocks.
     assert(baseline==(std::uint64_t{1}<<17)-8);
    }else if(tidal){
     // Half-block resolution for the long Riptide sweeps. The trailing
     // edge is bounded by the last active Root sample and the body box.
     double last=rig::attackTravel(*b,*bound,float(phase.contact)).value();
     assert(baseline>>(unsigned(last*2)));
     assert(!(baseline>>(unsigned((last+2.)*2)+1)));
    }else assert(!(baseline>>28));
    std::cout<<"Grid "<<phase.clip<<" "<<int(combo.family)<<" ";
    for(unsigned i=2;i<=48;++i)std::cout<<((baseline>>i)&1u);
    std::cout<<std::endl;
    covered=true;++variants;
   }
   if(covered)++checked;else std::cerr<<"Uncovered "<<phase.clip<<std::endl;
  }
  std::cout<<variants<<" weapon and attack combinations tested"<<std::endl;
  std::cout<<checked<<" valid melee sweeps and "<<grapples<<" grapple clips of "<<arsenal::phases.size()<<std::endl;
  assert(grapples==3&&checked+grapples==arsenal::phases.size());
  return 0;
 }
 assert(rigs.size()==1);auto const& r=rigs[0];assert(r.joints.size()==3&&r.joints[1].sourceId==2&&r.joints[2].sourceId==1);
 cache::Clip c;rig::Sample s;auto bound=rig::bind(r,c);assert(bound&&rig::evaluate(r,*bound,0,s));
 assert(near(s.model[2].m[3],3));for(unsigned i=0;i<3;++i){for(unsigned j=0;j<16;++j)assert(near(s.skin[i].m[j],pose::Matrix{}.m[j]));}
 cache::Track track;track.name="Arm_R";cache::Key key;key.encoding=cache::Encoding::trs;key.values={1,0,0,1,0,0,0,1,1,1};track.keys.push_back(key);c.tracks.push_back(track);
 bound=rig::bind(r,c);assert(bound&&rig::evaluate(r,*bound,0,s));assert(near(s.model[2].m[3],4));assert(near(s.skin[1].m[3],1));
 c.tracks[0].name="unknown";assert(!rig::bind(r,c));
}
