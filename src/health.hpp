#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace epic::health {
// Reserve space for the complete stack, including the second row of status
// effects and the arrow. Coordinates are in logical UI pixels.
struct Placement {float x,y,sx,sy;};
inline Placement place(float w,float h,float x,float y,float top,float sx,float sy,int icons,bool marker){
 const float left=icons>1?1.10f:icons?.80f:.5f;
 const float rows=icons?.15f*(1+(icons-1)/2):0.f;
 const float above=std::max(rows,marker?.32f:.05f),below=std::max(.08f,rows);
 float ratio=std::min({1.f,(w-8)/((left+.5f)*sx),h*.35f/((above+below)*sy),h*.32f/sy});
 sx*=ratio;sy*=ratio;
 float pad=std::clamp(h*.012f,3.f,12.f);
 y=std::clamp(std::min(y,top-pad-below*sy),4+above*sy,h-4-below*sy);
 return {std::clamp(x,4+left*sx,w-4-.5f*sx),y,sx,sy};
}
// HealthBar.EntityAttributeTracker.AttributeState restarts each change
// at the displayed value, even during the initial three-tick hold.
struct Attribute {
 float from{},value{};
 std::int64_t start{};
 int frames{};
 bool initialized{};
 float sample(std::int64_t tick,float partial=0)const{
  if(!frames)return value;
  float t=std::clamp((float(tick-start)+partial)/frames,0.f,1.f);
  return from+(value-from)*t;
 }
 void update(float current,float maximum,std::int64_t tick){
  if(!std::isfinite(current)||!std::isfinite(maximum)||maximum<=0)return;
  if(!initialized){from=value=current;initialized=true;return;}
  if(tick>=start+frames){frames=0;from=value;}
  if(value==current)return;
  from=sample(tick);value=current;start=tick+3;
  frames=value==0?4:std::max(4,int(std::min(1.e6f,std::abs(from-value)/maximum*10.f)));
 }
};
enum class Mode { none, target, combined, hurt };
struct Gold {
 float begin{},end{},loss{},scale{1};
};
struct Icon {float left,y;};
inline Icon icon(int count,int i){
 return {.65f+.30f*((count>1)-i%2),.15f*((count-1)/2)-.30f*(i/2)};
}
struct Reading {
 float hp{};
 int max{};
 bool effects{};
 float animated{};
 float shield{},maximumShield{},animatedShield{};
 std::uint64_t icons{};
 float absorption{},animatedAbsorption{};
 Gold gold()const{
  if(max<=0||!(animatedAbsorption>0))return {};
  auto total=animated+animatedAbsorption;
  auto begin=std::clamp(animated/std::max(float(max),total),0.f,1.f);
  auto end=std::clamp(total/max,0.f,1.f);
  return {begin,end,(end-begin)*(1-std::clamp(absorption/animatedAbsorption,0.f,1.f)),total>max?begin:1.f};
 }
 float shieldFill()const{return maximumShield>0?std::clamp(shield/maximumShield,0.f,1.f):0.f;}
 bool visible(Mode mode, bool focus, double distance2) const {
  if(!std::isfinite(hp)||hp<=0||max<=0||!(distance2>=0&&distance2<400))return false;
  const bool changed=hp<max||effects;
  switch(mode){
   case Mode::target:return focus;
   case Mode::combined:return focus||changed;
   case Mode::hurt:return changed;
   default:return false;
  }
 }
 float fraction() const {return max>0&&std::isfinite(hp)?std::clamp(hp/max,0.f,1.f):0.f;}
 float fill() const {return std::max(1.f/32,fraction()*gold().scale);}
};

// CommonEntityPatchProvider registers specific LivingEntityPatch types.
// GlobalMobPatch only extends HurtableEntityPatch. Like an unpatched
// entity it gets the second atlas and an opaque red damage flash.
struct Art {int sheet=1,row=0;bool fallback=false;};
inline Art faction(std::string_view name){
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 if(name=="zoglin"||name=="zombie_pigman"||name=="zombified_piglin")return {2,20};
 if(name=="wither_skeleton")return {2,10};
 if(name=="iron_golem")return {2,0};
 if(name=="piglin"||name=="piglin_brute")return {1,50};
 if(name=="vex"||name=="evoker"||name=="pillager"||name=="vindicator"||name=="evocation_illager"||name=="ravager")return {1,40};
 if(name=="enderman")return {1,30};
 if(name=="zombie"||name=="husk"||name=="drowned"||name=="skeleton"||name=="stray"||
    name=="zombie_villager"||name=="zombie_villager_v2")return {1,10};
 if(name=="player"||name=="creeper"||name=="hoglin"||name=="witch"||
    name=="spider"||name=="cave_spider")return {};
 return {2,0,true};
}
} // namespace epic::health
