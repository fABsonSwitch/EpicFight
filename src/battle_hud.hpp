#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>

namespace epic::hud {
struct Frame {
 float stamina{},charge{};
 unsigned remaining{};
 bool longsword{},creative{},executable{},dagger{};
 bool greatsword{},charging{};
 unsigned held{};
 bool sword{},axe{},sharp{};
 bool tempo{},heart{},flurry{},dance{},spire{},batto{};
 unsigned stacks{};
 bool rush{},lightning{},tidal{};
 unsigned warning{};
 bool allegiance{};
 float maximum=15.f;
 unsigned counterNeeded{},counterTime{},enduranceTime{},layers{},element{},escapeCooldown{},boneStacks{},vengeance{},hyperCooldown{},leapAmount{};
 bool marked{},leaping{};
 std::uint64_t counterTarget{};
 bool flash(std::uint64_t target,unsigned tick,bool patched)const{
  return patched&&counterTime&&counterTarget&&counterTarget==target&&tick%2==0;
 }
 bool passive()const{return counterTarget||enduranceTime||layers||escapeCooldown||marked||vengeance||boneStacks||hyperCooldown;}
 bool skill()const{return allegiance||tidal||lightning||rush||batto||spire||flurry||dance||heart||tempo||sword||axe||sharp||longsword||greatsword||dagger;}
 bool bar()const{return std::isfinite(stamina)&&stamina>=0&&maximum>0&&stamina<maximum;}
 float fill()const{return maximum>0?std::clamp(stamina/maximum,0.f,1.f):0.f;}
 float progress()const{
  if(remaining||creative||(tempo&&stacks>=3)||(rush&&stacks>=4))return 1.f;
  return std::isfinite(charge)?std::clamp(charge/((tidal||lightning)?50.f:flurry?20.f:(batto||dance||sharp)?30.f:(sword||axe)?24.f:greatsword?60.f:(dagger||tempo||rush)?25.f:40.f),0.f,1.f):0.f;
 }
 int value()const{
  return remaining?int(std::round(remaining/20.f)):int(progress()*100.f);
 }
};
// WeaponInnateSkill traverses the perimeter of the square clockwise
// starting at the top center. Evaluate at the center of each texel.
constexpr float threshold(int x,int y){
 int dx=2*x-31,dy=2*y-31;
 int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
 if(ax>ay)return dx>0?.25f+dy/(8.f*ax):.75f-dy/(8.f*ax);
 if(dy>0)return .5f-dx/(8.f*ay);
 return (dx<0?1.f:0.f)+dx/(8.f*ay);
}
template<class Draw> void slices(float progress,bool filled,Draw draw){
 if(progress<=0||progress>=1){
  if((progress>=1)==filled)draw(0,0,32,32);
  return;
 }
 for(int y=0;y<32;++y){
  int start=-1;
  for(int x=0;x<=32;++x){
   bool match=x!=32&&((threshold(x,y)<=progress)==filled);
   if(match&&start<0)start=x;
   if(!match&&start>=0){draw(start,y,x-start,1);start=-1;}
  }
 }
}
}
