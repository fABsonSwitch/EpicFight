#include "targeting.hpp"
#include "health.hpp"
#include "emote.hpp"
#include "battle_hud.hpp"
#include "outline.hpp"
#include "silhouette.hpp"
#include "equipment_outline.hpp"
#include "trail_depth.hpp"
#include <cassert>
#include <sstream>
using namespace epic::targeting;

int main(){
 {
  using epic::health::place;
  auto idle=place(860,360,430,160,185,60,60,1,true);
  assert(idle.x==430&&idle.y==160);
  auto tall=place(860,360,430,160,119,60,60,1,true);
  assert(tall.y+9<119&&tall.x==430);
  auto cropped=place(860,360,17,-15,-12,600,600,4,true);
  assert(cropped.y>=.32f*cropped.sy&&cropped.x>=1.1f*cropped.sx);
 }
 {
  using namespace epic::outline;
  assert(matchesPart("bag*","bagLeft")&&matchesPart("muleEar*","muleearr"));
  assert(!matchesPart("bag*","body")&&matchesPart("*","anything"));
  std::vector<unsigned char> pixels(16*16*4);
  for(int y=0;y<16;++y)for(int x=0;x<16;++x)
   if((x>=6&&x<10)||(y>=6&&y<10))pixels[(16*y+x)*4+3]=255;
  Cutout alpha;
  assert(alpha.load(16,16,pixels));
  for(int dir:{-1,1}){
   int rects=0;
   double area=0;
   assert(alpha.trace(dir<0?1:0,0,dir,1,[&](double l,double t,double r,double b){
    assert((l>=.375&&r<=.625)||(t>=.375&&b<=.625));
    ++rects;area+=(r-l)*(b-t);
   }));
   assert(rects==3&&area==.4375);
  }
  auto p=turnCube({1,2,2},{1,1,2},{std::numbers::pi/2,0,0});
  assert(std::abs(p.z-3)<1.e-9&&std::abs(p.y-1)<1.e-9);
  Corners shell;
  for(int i=0;i<8;++i)shell[i]={i&1?6.:-6.,i&2?4.:-6.,i&4?7.:-9.};
  auto correction=fitJoint(shell,{-6,-3,-10},{6,7,6});
  assert(correction.x==0&&correction.y==3&&correction.z==-1);
  for(int i=0;i<8;++i)shell[i]={i&1?9.5:-9.5,i&2?-4.:-10.,i&4?-3.:-23.};
  auto shift=fitJoint(shell,{-9.5,0,0},{9.5,13,23},{std::numbers::pi/2,0,0});
  assert(shift.x==0&&shift.y==14&&shift.z==26);
  for(auto& corner:shell)corner=corner+shift;
  auto stable=fitJoint(shell,{-9.5,0,0},{9.5,13,23},{std::numbers::pi/2,0,0});
  assert(stable.x==0&&stable.y==0&&stable.z==0);
 }
 for(int width:{860,861,480,481})for(int height:{360,361,270,271}){
  int samples=0;
  bool seen[9][9]{};
  crosshair(width,height,[&](int x,int y,int w,int h){
   for(int i=x;i<x+w;++i)for(int j=y;j<y+h;++j){
    int dx=i-(width-1)/2,dy=j-(height-1)/2;
    assert((!dx||!dy)&&std::abs(dx)<=4&&std::abs(dy)<=4);
    assert(!seen[dx+4][dy+4]);
    seen[dx+4][dy+4]=true;
    ++samples;
   }
  });
  assert(samples==17);
 }
 {
  using namespace epic::emote;
  assert(sector(0,0)==-1&&sector(0,-10)==0&&sector(10,-5)==1&&sector(10,5)==2);
  assert(sector(0,10)==3&&sector(-10,5)==4&&sector(-10,-5)==5);
  Playback playback;
  for(int i=0;i<count;++i){
   auto const& e=clips[i];
   assert(playback.advance(true,i)==e.path);
   for(unsigned tick=1;tick<(e.ticks?e.ticks:200);++tick)assert(playback.advance(true,-1)==e.path);
   assert(playback.advance(e.ticks!=0,-1).empty());
  }
  assert(!playback.advance(true,1).empty()&&playback.advance(false,2).empty());
  assert(playback.advance(true,6).empty()&&!playback.active());
  BodyPlayback body;
  for(int i=0;i<count;++i){
   auto const& e=clips[i];
   for(unsigned tick=0;tick<(e.ticks?e.ticks:500);++tick){
    assert(body.advance(true,tick?-1:i,42)==e.path);
    assert(body.active()&&body.owns(42)&&body.owns(0)&&!body.owns(43));
   }
   for(unsigned tick=0;tick<3;++tick){
    assert(body.advance(e.ticks!=0,-1,42).empty());
    assert(!body.active()&&body.owns(42));
   }
   assert(body.advance(false,-1,42).empty()&&!body.owns(42));
  }
  assert(body.advance(true,1,42)==clips[1].path);
  assert(body.advance(false,-1,42).empty()&&body.owns(42));
  assert(body.advance(true,5,42)==clips[5].path&&body.owns(42));
  assert(body.advance(true,-1,7).empty()&&!body.owns(42)&&!body.owns(7));
  assert(body.advance(true,2,7)==clips[2].path&&body.owns(7));
  body.clear();
  assert(!body.owns(0)&&!body.active());
 }
 {
  using namespace epic::outline;
  assert(!actorPart("epicfight_grip",false)&&!actorPart("epicfight_grip",true));
  assert(!actorPart("shield",false)&&actorPart("shield",true)&&actorPart("rightarm",false));
  assert(shieldPart("geometry.shield")&&shieldPart("left_shield")&&!shieldPart("rightarm"));
  assert(wearerJoint("rightArm")&&wearerJoint("body")&&wearerJoint("head"));
  assert(!wearerJoint("epicfight_grip")&&!wearerJoint("shield")&&!wearerJoint("rightitem")&&!wearerJoint("bow"));
  assert(skeleton("minecraft:wither_skeleton")&&!skeleton("minecraft:zombie"));
  assert(guideVisible("minecraft:husk")&&guideVisible("minecraft:cow"));
  EquipmentBounds gear;
  std::istringstream sample("EF_OUTLINE_1 hand minecraft:husk sword rightitem stone_sword 0 0 0 2 0 0 0 -2 0 0 0 1");
  assert(gear.load(sample)&&gear.hand.contains("minecraft:husk")&&!gear.armor.contains("minecraft:husk"));
  std::array<std::uint8_t,16> sprite{};
  sprite[3]=sprite[11]=sprite[15]=255;
  std::vector<Corners> columns;
  gear.pieces.at("sword")[0].columns(2,2,sprite,[&](auto box){columns.push_back(box);});
  assert(columns.size()==2&&columns[0][7].y==-2&&columns[1][7].y==-1&&columns[1][0].x==1);
  std::istringstream bad("EF_OUTLINE_1 blade rightitem ../bad 0 0 0 1 0 0 0 1 0 0 0 1");
  assert(!gear.load(bad));
  assert(!guideVisible("minecraft:armor_stand"));
  for(auto type:{"minecraft:ender_dragon","minecraft:wither","minecraft:warden","minecraft:ravager","addon:monster"})
   assert(guideVisible(type));
  Camera camera{{0,0,10},{0,0,1},{-1,0,0},{0,1,0},1,1};
  Nearby nearby;
  auto actor=[&](std::uint64_t id,double z){
   auto c=camera;c.relativeFeet.z=z;
   nearby.offer(id,c);
  };
  actor(1,9);actor(2,-3);actor(0,1);actor(3,NAN);
  assert(!nearby.entries[0].id);
  actor(6,6);actor(5,4);actor(3,4);actor(5,2);actor(7,7);actor(8,1);
  assert(nearby.entries[0].id==8&&nearby.entries[1].id==3);
  assert(nearby.entries[2].id==5&&nearby.entries[3].id==6);
  Corners box{};
  for(int i=0;i<8;++i)box[i]={(i&1)?8.:-8.,(i&2)?24.:8.,(i&4)?16.:0.};
  Polygon poly{};
  assert(camera.project(box,poly));
  assert(std::abs(poly[0].x-.525)<1e-6&&std::abs(poly[0].y-.45)<1e-6);
  assert(poly[4].x>poly[0].x&&poly[1].x<.5);
  for(double lens:{1.,1.428}){
   Corners eye;
   assert(camera.eyeSpace(box,eye,lens,lens));
   assert(std::abs(.5+.5*eye[0].x*lens/eye[0].z-poly[0].x)<1e-6);
   assert(eye[4].z==9.&&eye[0].z==10.);
   epic::trail::Shadow shade;
   assert(shade.create(eye));
   for(double depth:{8.,11.}){
    epic::trail::Triangle face{};
    face[0].p={-.1,.25,depth};face[1].p={.1,.25,depth};face[2].p={0,.5,depth};
    std::vector<epic::trail::Triangle> result;
    shade.subtract(face,result);
    assert(result.size()==(depth<9.?1:0));
   }
   // This blade passes in front of the target but behind an untargeted
   // body. Both camera lenses must clip only the covered section.
   auto other=nearby.entries[1].camera;
   other.relativeFeet.x=-.5;
   assert(other.eyeSpace(box,eye,lens,lens));
   epic::trail::Shadow blocker;
   assert(blocker.create(eye));
   epic::trail::Triangle stroke{};
   stroke[0].p={-.3/lens,.5,7};stroke[1].p={.3/lens,.5,7};stroke[2].p={.3/lens,.8,7};
   std::vector<epic::trail::Triangle> front,pieces;
   shade.subtract(stroke,front);
   assert(front.size()==1);
   blocker.subtract(front.front(),pieces);
   assert(!pieces.empty());
   for(auto const& triangle:pieces)for(auto const& vertex:triangle)
    assert(vertex.p.x<=1e-8);
   for(auto& vertex:stroke)vertex.p.z=2;
   pieces.clear();blocker.subtract(stroke,pieces);
   assert(pieces.size()==1);
  }
  camera.scale=renderScale("minecraft:wither_skeleton",1.,.863998,2.412003);
  assert(std::abs(camera.scale-1.2)<1e-5&&camera.project(box,poly));
  assert(std::abs(poly[0].x-.53)<1e-6&&std::abs(poly[0].y-.44)<1e-6);
  assert(std::abs(poly[2].y-.5)<1e-6);
  assert(renderScale("minecraft:wither_skeleton",1.2,.864,2.412)>1.19999&&renderScale("minecraft:wither_skeleton",1.2,.864,2.412)<1.20001);
  assert(renderScale("minecraft:wither_skeleton",1.,.864,1.)==1.);
  assert(renderScale("minecraft:husk",.5,.864,2.412)==.5);
  assert(renderScale("minecraft:vindicator",1.,.6,1.9)==.9375);
  auto idle=arms("minecraft:vindicator",false,false,false,false);
  assert(idle.accepts("arms")&&!idle.accepts("rightforearm")&&!idle.item);
  auto swing=arms("minecraft:vindicator",true,false,false,false);
  assert(!swing.accepts("arms")&&swing.accepts("leftelbow")&&swing.item);
  assert(!arms("minecraft:vindicator",false,false,false,true).item);
  assert(arms("minecraft:evocation_illager",false,false,true,false).separate);
  assert(arms("minecraft:stray",false,false,false,false).item);
  camera.scale=1;
  camera.yaw=180;
  assert(camera.project(box,poly)&&poly[0].x<.5&&poly[4].x>poly[0].x);
  camera.relativeFeet.z=-1;
  assert(!camera.project(box,poly));
  assert(helmetAtlas("minecraft:golden_helmet")=="gold");
  assert(helmetAtlas("minecraft:chainmail_helmet")=="chain");
  assert(helmetAtlas("custom:iron_helmet").empty());
  assert(armorAtlas("minecraft:iron_chestplate","_chestplate")=="iron");
  std::vector<std::uint8_t> sleeve(64*32*4);
  assert(sleeveCoverage(64,32,sleeve)==0.);
  sleeve[4*(24*64+55)+3]=255;
  assert(sleeveCoverage(64,32,sleeve)==5./6);
  assert(sleeveCoverage(128,64,sleeve)==1.);
  std::vector<std::uint8_t> helmet(64*32*4);
  helmet[4*(8*64+8)+3]=255;
  helmet[4*(8*64+10)+3]=255;
  int faces=0;
  helmetFaces(64,32,helmet,[&](Corners const& face){
   assert(face[0].z==-5&&face[0].y==-9);
   assert(face[1].x-face[0].x==1.25);
   ++faces;
  });
  assert(faces==2);
  static Mask mask;
  auto rect=[&](double l,double t,double r,double b){
   for(int i=0;i<8;++i)poly[i]={(i&1)?r:l,(i&2)?b:t};
   mask.add(poly);
  };
  // Fullscreen 3440x1440 Java reference, straight edge at x=1638.
  // Overlapping boxes must not leave internal lines.
  for(auto [w,h]:{std::pair{3440,1440},std::pair{1920,1080},std::pair{856,480}}){
   assert(mask.begin(w,h));
   int l=w==3440?1638:w/2;
   rect(double(l)/w,.25,double(l+40)/w,.75);
   rect(double(l+15)/w,.25,double(l+60)/w,.75);
   std::array<int,8> profile{};
   int samples=0;
   mask.edge([&](Mask::Span s){
    assert(s.x>=0&&s.x<s.end&&s.end<=w&&s.y>=0&&s.y<h);
    if(s.y!=h/2)return;
    for(int x=s.x;x<s.end;++x){
     assert(s.shade.alpha==4);
     if(x<l+30)profile.at(x-l+4)=int(std::round(s.shade.red*255./125.));
     ++samples;
    }
   });
   assert(samples==12);
   assert((profile==std::array<int,8>{0,10,51,102,153,204,245,0}));
  }
  assert(mask.begin(50,50));
  rect(0,0,1,1);
  mask.edge([](Mask::Span){assert(false);}); // clamp at viewport edges
  assert(mask.begin(50,50));
  mask.edge([](Mask::Span){assert(false);});
  assert(!mask.begin(0,0));
 }
 using namespace epic::health;
 {
  using namespace epic::hud;
  Frame frame{15,20,0,true,false,false};
  Frame counter{};
  assert(!counter.passive());
  counter.counterTarget=7;
  assert(counter.passive()&&!counter.flash(7,2,true));
  counter.counterTime=20;
  assert(counter.flash(7,2,true)&&!counter.flash(7,3,true));
  assert(!counter.flash(8,2,true)&&!counter.flash(7,2,false));
  Frame tempo{};tempo.tempo=true;tempo.charge=12.5f;
  assert(tempo.skill()&&tempo.value()==50);
  tempo.stacks=3;assert(tempo.value()==100);
  Frame sharp{};sharp.sharp=true;sharp.charge=15;
  assert(sharp.skill()&&sharp.value()==50);
  assert(!frame.bar()&&frame.value()==50&&frame.progress()==.5f);
  frame.stamina=7.5f;frame.remaining=240;
  assert(frame.bar()&&frame.fill()==.5f&&frame.value()==12&&frame.progress()==1.f);
  frame.remaining=0;frame.creative=true;assert(frame.progress()==1.f);
  assert(threshold(16,0)<.01f&&threshold(31,0)==.125f&&threshold(31,31)==.375f);
  assert(threshold(0,31)==.625f&&threshold(0,0)==.875f&&threshold(15,0)>.99f);
  for(int charge=0;charge<=40;++charge){
   std::array<unsigned,1024> pixels{};
   unsigned count=0;
   for(bool fill:{false,true})slices(charge/40.f,fill,[&](int x,int y,int w,int h){
    assert(w>0&&h>0&&x>=0&&y>=0&&x+w<=32&&y+h<=32);
    for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i){
     assert((threshold(i,j)<=charge/40.f)==fill);
     ++pixels[j*32+i];
     if(fill)++count;
    }
   });
   for(auto p:pixels)assert(p==1);
   if(charge%10==0)assert(count==unsigned(charge/10)*256);
  }
 }
 {
  Reading buffed{10,20,true,10};
  buffed.animatedAbsorption=8;buffed.absorption=4;
  assert(buffed.gold().begin==.5f&&buffed.gold().end==.9f&&std::abs(buffed.gold().loss-.2f)<1.e-6f);
  assert(buffed.fill()==.5f);
  buffed.animatedAbsorption=16;
  assert(buffed.gold().end==1&&buffed.fill()==5.f/26);
  assert(icon(1,0).left==.65f&&icon(2,1).left==.65f&&icon(2,0).left>icon(2,1).left);
  assert(icon(3,0).y==.15f&&icon(3,2).y==-.15f);
 }
 Reading full{10,10,false},hurt{7,10,false},buff{10,10,true};
 assert(!hurt.shieldFill());
 Reading guarded=hurt;
 guarded.maximumShield=4;guarded.shield=3;
 assert(guarded.shieldFill()==.75f);
 guarded.shield=0;assert(!guarded.shieldFill());
 Attribute loss;
 loss.update(20,20,0);loss.update(10,20,1);
 assert(loss.frames==5&&loss.sample(4)==20&&loss.sample(6)==16&&loss.sample(9)==10);
 loss.update(9,20,6);
 assert(loss.from==16&&loss.frames==4&&loss.sample(9,.5f)==15.125f);
 loss.update(9,20,13);assert(!loss.frames&&loss.sample(13)==9);
 loss.update(0,20,14);assert(loss.frames==4&&loss.sample(21)==0);
 assert((Reading{.1f,20,false}.fill()==1.f/32));
 Reading fractional{18.8f,20,false},invalid{NAN,20,false};
 assert(std::abs(fractional.fraction()-.94f)<.00001f);
 assert(!invalid.visible(Mode::target,true,1.)&&invalid.fraction()==0.f);
 assert(!full.visible(Mode::hurt,true,0));
 assert(buff.visible(Mode::hurt,false,399.99)&&!buff.visible(Mode::hurt,false,400));
 assert(hurt.visible(Mode::hurt,false,1)&&!hurt.visible(Mode::target,false,1));
 assert(full.visible(Mode::target,true,1)&&!hurt.visible(Mode::none,true,1));
 assert(full.visible(Mode::combined,true,1)&&hurt.visible(Mode::combined,false,1));
 assert(!full.visible(Mode::combined,false,1)&&!hurt.visible(Mode::combined,true,NAN));
 assert(hurt.fraction()==.7f&&full.fraction()==1.f&&Reading{}.fraction()==0.f);
 for(auto id:{"minecraft:blaze","minecraft:bogged","minecraft:villager_v2","minecraft:cow","armor_stand"}){
  auto art=faction(id);assert(art.sheet==2&&art.row==0&&art.fallback);
 }
 assert(!faction("iron_golem").fallback&&faction("iron_golem").sheet==2);
 assert(faction("vex").row==40&&faction("evocation_illager").row==40);
 assert(faction("zoglin").sheet==2&&faction("zoglin").row==20);
 assert(faction("minecraft:zombie").row==10&&faction("witch").sheet==1);
 assert(faction("player").sheet==1&&faction("hoglin").sheet==1);
 FocusRay ray{{0,1,0},{0,0,1},20.};
 ray.offer(1,{{0,1,20.5},{.5,.5,.5}});
 ray.offer(2,{{.61,1,3},{.6,.5,.5}});
 ray.offer(3,{{0,0,2},{.5,.5,.5}});
 ray.offer(4,{{0,1,-3},{.5,.5,.5}});
 assert(!ray.id);
 ray.offer(5,{{0,1,19.99},{.5,.5,.5}});
 assert(ray.id==5&&std::abs(ray.limit-19.49)<1e-6);
 ray.offer(6,{{0,1,10},{.5,.5,.5}});
 ray.offer(7,{{0,1,11},{.5,.5,.5}});
 assert(ray.id==6&&ray.limit==9.5);
 assert(ray.resolve(7,false,[](Id id){return id==7;})==0);
 assert(ray.resolve(7,false,[](Id id){return id==6;})==6);
 assert(ray.resolve(7,true,[](Id){return true;})==7);
 assert(ray.resolve(0,true,[](Id){return true;})==0);
 FocusRay wall{{0,1,0},{0,0,1},5.};
 wall.offer(1,{{0,1,6},{.5,.5,.5}});
 assert(!wall.id);
 assert(wall.resolve(7,false,[](Id){return false;})==7);
 FocusRay diagonal{{0,0,0},{-.6,0,.8},20.};
 diagonal.offer(8,{{-6,0,8},{.6,1,.8}});
 assert(diagonal.id==8&&std::abs(diagonal.limit-9.)<1e-6);
 diagonal.offer(9,{{0,0,0},{.5,1,.5}});
 assert(diagonal.id==9&&diagonal.limit==0.);
 FocusRay badRay{{0,0,0},{0,NAN,0},20.};
 badRay.offer(1,{{0,0,0},{1,1,1}});
 assert(!badRay.id);
 // The zoom threshold is based on feet, independent of camera distance.
 assert(retainsFocus({0,0,0},{0,1.6,-4},{0,0,1},{0,0,2}));
 assert(!retainsFocus({0,0,0},{0,1.6,0},{0,0,1},{0,0,2}));
 // A ray through a nearby husk's head can acquire it, then lose
 // focus in the camera-to-feet cone check during the very same tick.
 assert(!retainsFocus({},{0,1.62,0},{0,0,-1},{0,0,-1.55}));
 assert(retainsFocus({},{0,1.62,0},{0,-.42261826,-.90630779},{0,0,-1.55}));
 assert(retainsFocus({0,0,0},{0,0,0},{0,0,1},{.6,0,.8}));
 assert(!retainsFocus({0,0,0},{0,0,0},{0,0,1},{1.8,0,2.4})); // 2.4/3 rounds below 0.8
 int probes=0;
 assert(canBeSeen({0,1.6,0},{0,0,6},2.,20.,[&](auto p){++probes;return p.y>1.8;}));
 assert(probes==3);
 probes=0;
 assert(canBeSeen({0,1.6,0},{0,0,6},2.,20.,[&](auto p){++probes;return p.y<.4;}));
 assert(probes==1);
 assert(!canBeSeen({0,1.6,0},{0,0,20},2.,20.,[](auto){return true;}));
 assert(!canBeSeen({0,1.6,0},{0,0,3},2.,20.,[](auto){return false;}));
 // A head-high obstacle alone cannot block a melee hit on exposed legs.
 assert(contactVisible({0,1.6,0},{0,0,1.5},{.3,.9,.3},[](auto p){return p.y<.4;}));
 assert(contactVisible({0,1.6,0},{0,0,1.5},{.3,.9,.3},[](auto p){return p.y>.5&&p.y<1.;}));
 assert(!contactVisible({0,1.6,0},{0,0,1.5},{.3,.9,.3},[](auto){return false;}));
 assert(!contactVisible({0,.1,0},{0,0,.1},{.3,1.5,.3},[](auto p){return p.y>2.;}));
 assert(!retainsFocus({0,0,0},{0,0,0},{0,0,1},{4,0,8}));
 assert(!retainsFocus({0,0,0},{0,0,0},{0,0,1},{0,0,0}));
 assert(!retainsFocus({0,0,0},{0,0,0},{0,0,1},{NAN,0,1}));
 View view{{0,0,0},{0,0,1},{-1,0,0},{0,1,0},1.,1.};
 auto upper=view.project({{2,11,10},{.5,1.2,.5}});
 assert(upper&&upper->x==-.2&&upper->y>1.);
 assert(view.project({{-2,-11,10},{.5,1.2,.5}}));
 assert(!view.project({{0,12,10},{.5,1.2,.5}}));
 assert(!view.project({{10.1,0,10},{.5,1.2,.5}}));
 assert(!view.project({{0,0,-1},{.5,1.2,.5}}));
 View front{{0,0,4},{0,0,-1},{1,0,0},{0,1,0},1.,1.};
 assert(front.project({{2,0,0},{.5,1,.5}})->x==.5);
 Pick crowd;
 for(int i=1;i<=400;++i)crowd.offer(i,1./i,36,20);
 assert(crowd.id==400);
 Pick center;
 center.offer(1,-.5,1,20);
 center.offer(2,.15,361,20);
 center.offer(3,.01,400,20);
 center.offer(5,NAN,3,20);
 assert(center.id==2);
 Pick left{-1,2},right{1,2};
 for(auto pick : {&left,&right}){
  pick->offer(2,.01,1,20);
  pick->offer(3,.4,1,20);
  pick->offer(4,-.3,1,20);
 }
 assert(left.id==4&&right.id==3);
 // MathUtils.getSign(0) returns -1.
 left.offer(5,0,1,20);
 right.offer(5,0,1,20);
 assert(left.id==5&&right.id==3);
 assert(angles(-1,0,0).yaw==90.);
 assert(angles(1,0,0).yaw==-90.);
 assert(angles(0,1,1).pitch<0);
 assert(std::abs(delta(-179.-179.)-2.)<1e-6);
 auto step=turn({0,179},{0,-179});
 assert(step.yaw>179&&step.yaw<181);
 assert(focusThreshold(0)==.8&&std::abs(focusThreshold(64)-.96)<1e-6);
 assert(frame({0,30},true,false).pitch==30.);
 assert(frame({10,30},true,false).pitch==45.);
 assert(frame({47,-60},true,false).pitch==75.);
 assert(frame({-60,-60},true,false).pitch==-15.);
 assert(frame({47,0},false,false).pitch==47.);
 assert(frame({7,0},true,true).pitch==7.);
 assert(frame({7,87},true,false).yaw==87.);
 {
  // Measured in Java from the camera pivot at 27.786528 degrees.
  Zoom zoom;
  auto reference=zoom.offset(0.,{2,-5,0,6});
  assert(reference.side==1.&&4.-reference.forward==3.);
  assert(std::abs(cameraFraction(.1,.1,-1.5,3.)-std::sqrt(2.27)/3.)<1e-8);
  assert(cameraFraction(0,0,6,3)==1.&&cameraFraction(0,0,0,0)==1.);
  assert(shoulderAxis(0,0,0).x==-1.&&std::abs(shoulderAxis(0,0,90).z+1.)<1e-8);
  assert(shoulderAxis(-.5,0,0).z==-1.);

  for(int n=2;n<=11;++n)assert((CameraSettings{1,0,0,n}.valid())==(n>=3&&n<=10));
  CameraSettings always{2,10,5,10};
  assert(always.valid()&&always.active(false)&&!CameraSettings{}.active(false));
  auto idle=zoom.offset(1,always);
  auto blocked=zoom.offset(1,always,.25);
  assert(std::abs(blocked.side-idle.side*.25)<1e-6);
  assert(std::abs((4.-blocked.forward)-(4.-idle.forward)*.25)<1e-6);
  Zoom midway{3,0,true};
  auto clipped=midway.offset(.5,{},.5);
  assert(std::abs(clipped.forward-(4.-2.65*.5)*.5)<1e-6&&clipped.side==.25);
  assert(idle.side==-2.&&idle.up==1.&&idle.forward==-1.);
  assert(!(CameraSettings{1,0,-3,8}.valid()));
  assert(zoom.offset(.5).forward==0.);
  assert(!zoom.update(false,true)); // food and other unrelated item use
  for(int i=1;i<=9;++i)assert(zoom.update(true,true)&&zoom.ticks==std::min(i,8));
  assert(zoom.offset(.5).side==1.&&std::abs(zoom.offset(.5).forward-1.7)<1e-6);
  assert(zoom.offset(.5,{0,-5,0,6}).side==0.);
  assert(zoom.update(true,false)&&zoom.delay==8);
  for(int i=0;i<8;++i)assert(zoom.update(true,false)&&zoom.ticks==8);
  for(int i=7;i>0;--i)assert(zoom.update(true,false)&&zoom.ticks==i);
  assert(!zoom.update(true,false));
  assert(zoom.update(true,true)&&zoom.ticks==1);
  assert(zoom.update(false,false)&&zoom.ticks==2&&zoom.delay==1);
  assert(zoom.update(false,false)&&zoom.ticks==2&&zoom.delay==0);
  assert(zoom.update(false,false)&&zoom.ticks==1);
  assert(!zoom.update(false,false)&&zoom.ticks==0);
  auto track=[](double z,bool rear,bool aiming){
   return trackingGoal({0,2,0},{0,2,-4},{0,2,z},{0,1,z},z*z,rear,aiming);
  };
  assert(track(8,false,true).pitch==0&&track(8,true,false).pitch==30);
  assert(std::abs(track(8,true,true).pitch-angles(0,-1,12).pitch)<1.e-6);
  assert(std::abs(track(1,true,true).pitch-angles(0,-19./36,1.8).pitch)<1.e-6);
 }
 Snap snap;
 {
  LockedMouse mouse;
  int horizontal=0,vertical=0;
  for(int i=0;i<60;++i){
   short x=1,y=-2;
   mouse.filter(9,false,true,x,y);
   horizontal+=x;vertical+=y;
  }
  assert(horizontal==2&&vertical==-4);
  short x=29,y=-29;
  mouse.filter(9,false,true,x,y);assert(!x&&!y);
  x=1;y=-1;mouse.filter(10,false,true,x,y);assert(!x&&!y);
  x=90;y=-90;mouse.filter(10,false,false,x,y);assert(!x&&!y);
  x=34;y=-14;mouse.filter(10,true,true,x,y);assert(x==34&&y==-14);
  mouse.filter(0,false,false,x,y);assert(x==34&&y==-14);
 }
 assert(std::abs(step.yaw-179.8)<1e-6);
 assert(turn({0,0},{50,120}).yaw==30.);
 assert(turn({0,0},{50,120}).pitch==20.);
 Aim observed{.07,-4.74},goal{-10,-47.09};
 for(int i=0;i<20;++i){
  auto input=turnInput(observed,goal);
  observed.pitch-=input.pitch;
  observed.yaw+=input.yaw;
 }
 assert(std::abs(observed.pitch-goal.pitch)<.002);
 assert(std::abs(observed.yaw-goal.yaw)<.002);
 assert(turnInput({0,0},{40,10}).pitch==-16.);
 for(int frames:{1,2,3,6,12}){
  Aim rot{0,179};
  TrackingTurn tracking;
  tracking.sample(rot,{40,-179});
  for(int i=0;i<frames;++i){
   auto step=tracking.advance(rot,.05/frames);
   assert(std::abs(step.yaw-.8/frames)<1e-6);
   rot.pitch-=step.pitch;rot.yaw+=step.yaw;
  }
  assert(std::abs(rot.pitch-16.)<1e-6&&std::abs(rot.yaw-179.8)<1e-6);
 }
 {
  TrackingTurn tracking;
  tracking.sample({0,0},{0,150});
  assert(std::abs(tracking.advance({0,0},.025).yaw-15.)<1e-6);
  assert(std::abs(tracking.advance({0,30},.010).yaw-6.)<1e-6);
  assert(tracking.advance({0,149},.016).yaw==1.);
  assert(tracking.advance({0,151},.016).yaw==0.);
  assert(tracking.advance({0,0},0.).yaw==0.);
 }
 {
  auto point=aimPoint({0,1.7,6},{0,.95,6},36);
  assert(std::abs(point.y-.95)<1e-7);
  auto eyes=shooterTurn({6.12,9.34},angles(-2,-.67,6));
  auto shot=launch({-.16133834,-.10660031,.9811146},{6.1247253,9.338593},eyes);
  assert(std::abs(6*shot.x/shot.z+2.)<.001&&std::abs(6*shot.y/shot.z+.67)<.001);
  auto side=launch({.2,0,1},{0,0},eyes);
  auto middle=launch({0,0,1},{0,0},eyes);
  assert(std::abs(dot(side,side)-1.04)<1e-7&&std::abs(dot(side,middle)-1)<1e-7);
  assert(shooterTurn({0,170},{50,-140}).yaw==200.);
  for(auto name:{"minecraft:splash_potion","minecraft:lingering_potion","minecraft:experience_bottle",
                 "minecraft:ender_pearl","minecraft:snowball","minecraft:egg","minecraft:wind_charge"})
   assert(instantThrow(name));
  assert(!instantThrow("minecraft:potion")&&!instantThrow("minecraft:bow")&&!instantThrow("custom:egg"));
  // Preserve the throw's upward angle, including near a wall.
  auto bottle=launch({0,.17,.47},{0,0},angles(-1,0,1));
  assert(std::abs(bottle.x+bottle.z)<1e-6&&std::abs(bottle.y-.17)<1e-6);
  assert(std::abs(dot(bottle,bottle)-(.17*.17+.47*.47))<1e-6);
 }
 for(int i=0;i<100;++i){
  step=turn(step,{0,double(i%2?140:-130)});
  assert(!snap.update(0));
 }
 assert(!snap.update(133));
 assert(snap.update(4)==1);
 for(int i=0;i<4;++i)assert(snap.update(-150)==0);
 assert(snap.update(-134)==-1);
 std::array<int,8> keys{4,37,39,6,2,0,5,0};
 auto known=[](int c){return c>=1&&c<200;};
 std::istringstream oldConfig("4 37 39 6 2 0 3");
 assert(readKeys(oldConfig,5,keys,known)&&keys[6]==5&&keys[7]==0);
 int mode;
 assert(oldConfig>>mode&&mode==3);
 std::istringstream occupied("4 37 39 5 2 0");
 assert(readKeys(occupied,4,keys,known)&&keys[3]==5&&keys[6]==0);
 std::istringstream current("4 37 39 6 2 0 76 77 3 1");
 assert(readKeys(current,6,keys,known)&&keys[6]==76&&keys[7]==77);
 auto keep=keys;
 for(auto invalid:{"4 37 39 6 2 0 4 0","4 37 39 6 2 0 76","4 37 39 6 2 0 76 -2","4 37 39 6 2 0 76 222"}){
  std::istringstream bad(invalid);
  assert(!readKeys(bad,6,keys,known)&&keys==keep);
 }
 std::array<int,9> extended{4,37,39,6,2,0,5,0,164};
 std::istringstream previous("4 37 39 6 2 164 5 0 3 1");
 assert(readKeys(previous,6,extended,known)&&extended[5]==164&&extended[8]==0);
 assert(previous>>mode&&mode==3);
 std::istringstream updated("4 37 39 6 2 0 5 0 164 1 0");
 assert(readKeys(updated,7,extended,known)&&extended[8]==164);
 assert(updated>>mode&&mode==1);
 std::array<int,10> innate{4,37,39,6,2,0,5,0,164,1};
 std::istringstream v7("4 37 39 6 2 1 5 0 164 3 0");
 assert(readKeys(v7,7,innate,known)&&innate[9]==0&&innate[5]==1);
 assert(v7>>mode&&mode==3);
 std::istringstream v8("4 37 39 6 2 0 5 0 164 1 3 0");
 assert(readKeys(v8,8,innate,known)&&innate[9]==1);
 std::array<int,14> wheel{};
 wheel[13]=89;
 std::istringstream preWheel("4 37 39 6 2 0 5 0 164 1 75 32 1 3 0");
 int health=-1;
 assert(readKeys(preWheel,12,wheel,known)&&wheel[13]==89&&(preWheel>>health)&&health==3);
 std::istringstream conflictY("4 37 39 6 2 89 5 0 164 1 75 32 1");
 assert(readKeys(conflictY,12,wheel,known)&&wheel[13]==0);
 std::istringstream wheelKeys("4 37 39 6 2 0 5 0 164 1 75 32 1 78");
 assert(readKeys(wheelKeys,13,wheel,known)&&wheel[13]==78);
 std::array<int,15> cameraKeys{};
 cameraKeys[14]=118;
 std::istringstream oldCamera("4 37 39 6 2 0 5 0 164 1 75 32 1 89 3");
 assert(readKeys(oldCamera,16,cameraKeys,[](int){return true;})&&cameraKeys[14]==118&&(oldCamera>>health)&&health==3);
 std::array<int,13> custom{4,37,39,6,2,0,5,0,164,1,75,32,1};
 std::istringstream legacy11("4 37 39 6 2 0 5 0 164 1 75 32 2 1");
 assert(readKeys(legacy11,11,custom,known)&&custom[attackKey]==1&&custom[skillKey]==1);
 assert(legacy11>>mode&&mode==2);
 std::istringstream shared("4 37 39 6 2 0 5 0 164 71 75 32 71 3 0");
 assert(readKeys(shared,12,custom,known)&&custom[attackKey]==71&&custom[skillKey]==71);
 auto intact=custom;
 std::istringstream duplicate("4 37 39 6 2 0 5 0 164 71 75 32 75 3 0");
 assert(!readKeys(duplicate,12,custom,known)&&custom==intact);
 rebind(custom,attackKey,75);
 assert(custom[10]==0&&custom[skillKey]==71&&custom[attackKey]==75);
 rebind(custom,attackKey,71);
 rebind(custom,1,71);
 assert(custom[attackKey]==37&&custom[skillKey]==37&&custom[1]==71);
 rebind(custom,skillKey,0);
 assert(custom[attackKey]==37&&custom[skillKey]==0);
 rebind(custom,attackKey,0);
 assert(!custom[attackKey]);
 assert(ownsMouseAttack(true,true,true,false,false));
 assert(ownsMouseAttack(true,false,false,false,false));
 assert(!ownsMouseAttack(true,false,true,false,false));
 assert(!ownsMouseAttack(false,true,false,false,false));
 assert(ownsMouseAttack(true,true,true,false,true));
 assert(!ownsMouseAttack(true,false,true,false,true));
 assert(!ownsMouseAttack(true,true,false,false,true));
 assert(!ownsMouseAttack(false,true,true,false,true));
 assert(ownsMouseAttack(true,true,true,true,true));
 std::array<int,11> expanded{};expanded[10]=75;
 std::array<int,12> controls{};controls[11]=32;
 std::istringstream legacyTen("4 37 39 6 2 0 5 0 164 1 75 3 0");
 assert(readKeys(legacyTen,10,controls,known)&&controls[11]==32);
 int saved=-1;legacyTen>>saved;assert(saved==3);
 std::istringstream now("4 37 39 6 2 0 5 0 164 1 75 71 3 0");
 assert(readKeys(now,11,controls,known)&&controls[11]==71);
 std::istringstream legacyNine("4 37 39 6 2 0 5 0 164 1 3 0");
 assert(readKeys(legacyNine,9,expanded,known)&&expanded[10]==75);
 int bar=-1;legacyNine>>bar;assert(bar==3);
 for(int version:{5,8,9}){
  std::istringstream cfg(version<9?"1 300 1 0 1 1 20 4 37 39 6 2 0 5 0 164 1 3 0":
                                  "1 1 0 1 1 20 4 37 39 6 2 0 5 0 164 1 3 0");
  bool daily=false,on=false,icon=true,guide=false,snapEnabled=false;
  int range=0;
  assert(readEveryday(cfg,version,daily)&&daily);
  assert(cfg>>on>>icon>>guide>>snapEnabled>>range);
  assert(on&&!icon&&guide&&snapEnabled&&range==20);
  assert(readKeys(cfg,version,innate,known)&&innate[0]==4&&innate[5]==0);
  if(version>=8)assert(innate[9]==1&&cfg>>mode&&mode==3);
 }
 std::istringstream truncated("1");
 bool daily=false;
 assert(!readEveryday(truncated,8,daily));
 Button button;
 assert(!button.down()&&!button.press());
 button.update(true);
 button.update(false);
 assert(!button.down()&&button.press()&&!button.press());
 button.update(true);
 assert(button.press()&&button.down());
 button.update(true);
 assert(!button.press());
 button.update(false);
 button.update(true);
 assert(button.press());
 button.update(false);
 button.update(true);
 button.clear();
 assert(!button.down()&&!button.press());
 static_assert(mouseKey(0)==0&&mouseKey(1)==1&&mouseKey(2)==2&&mouseKey(3)==4);
 static_assert(mouseKey(4)==0&&mouseKey(5)==5&&mouseKey(6)==6&&mouseKey(7)==0);
}
