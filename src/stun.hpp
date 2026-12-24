#pragma once
#include "arsenal.hpp"
#include "armor_damage.hpp"
#include <unordered_map>

namespace epic::stun {
using std::string_view;
// Reaction clips depend on the humanoid skeleton, independently of
// which victims can be grabbed by Blade Rush.
inline constexpr bool humanoid(string_view id){
 if(id.starts_with("minecraft:"))id.remove_prefix(10);
 return id=="zombie"||id=="zombie_villager"||id=="zombie_villager_v2"||id=="husk"||id=="drowned"||id=="skeleton"||
        id=="stray"||id=="wither_skeleton";
}
enum class Kind { none, shortHit, longHit, hold, knockdown, neutralize };
struct Strike {Kind kind;float impact;};
// ProjectilePatch reads the ranged attribute modifier directly on spawn.
// Arrows and thrown tridents do not add the melee base impact.
struct RangedHit {
 Strike strike;
 int negation;
};
inline constexpr std::optional<RangedHit> rangedHit(weapons::Family family){
 using F=weapons::Family;
 if(family==F::BOW||family==F::CROSSBOW)return RangedHit{{Kind::shortHit,.5f},0};
 if(family==F::TRIDENT)return RangedHit{{Kind::shortHit,1.3f},20};
 return {};
}
struct Reaction {
 Kind kind{};
 float time{},push{};
 bool heavy()const{return kind==Kind::longHit||kind==Kind::knockdown||kind==Kind::neutralize;}
 unsigned ticks()const{
  if(kind==Kind::none)return 0;
  // HitAnimation adds the variable transition to its two 50 ms poses.
  float duration=kind==Kind::shortHit?time+.1f:kind==Kind::longHit?.83f:kind==Kind::neutralize?2.05f:2.4133f;
  return unsigned(std::ceil(duration*20.f-1.e-5f));
 }
};
inline float armorValue(string_view item){
 armor::Defense piece;
 if(!piece.add(item)||!piece.points)return 0;
 if(item=="minecraft:turtle_helmet")return .375f*piece.points;
 if(item.starts_with("minecraft:leather_"))return .25f*piece.points;
 if(item.starts_with("minecraft:golden_"))return .3f*piece.points;
 if(item.starts_with("minecraft:chainmail_"))return .4f*piece.points;
 if(item.starts_with("minecraft:iron_"))return .5f*piece.points;
 if(item.starts_with("minecraft:diamond_"))return .6f*piece.points;
 if(item.starts_with("minecraft:netherite_"))return item.ends_with("leggings")?4.5f:.75f*piece.points;
 return 0;
}
// Forge 20.15.2 weapon capability bonuses in material order.
inline float impact(string_view item,bool shield,int knockback=0){
 using F=weapons::Family;
 auto family=weapons::classify(item);
 auto name=item.substr(item.find(':')+1);
 auto tier=name.substr(0,name.find('_'));
 auto i=tier=="wooden"?0:tier=="stone"?1:tier=="golden"?2:tier=="iron"?3:
        tier=="diamond"?4:tier=="netherite"?5:-1;
 struct Row {F family;std::array<float,6> bonus;};
 static constexpr Row table[]={
  {F::AXE,{.7f,1,1.2f,1.3f,1.6f,1.9f}},
  {F::DAGGER,{.5f,.6f,.5f,.7f,.8f,.9f}},
  {F::GREATSWORD,{2.8f,3.2f,2.8f,3.6f,4,4.4f}},
  {F::HOE,{-.4f,-.3f,-.4f,-.2f,-.1f,-.1f}},
  {F::LONGSWORD,{1,1.5f,1,2,2.5f,3}},
  {F::PICKAXE,{.4f,.5f,.4f,.6f,.7f,1}},
  {F::SHOVEL,{.8f,1.2f,.8f,1.6f,2,2.4f}},
  {F::SPEAR,{1,1.3f,1,1.6f,1.9f,2.4f}},
  {F::SWORD,{.5f,.7f,.5f,.9f,1.1f,1.3f}},
  {F::TACHI,{1.1f,1.4f,1.7f,2,2.3f,2.6f}}
 };
 constexpr std::array<float,6> oneHand{1.5f,1.9f,1.5f,2.3f,2.6f,2.9f};
 float value=.5f;
 if(i>=0){
  for(auto& row:table)if(row.family==family)
   value+=family==F::SPEAR&&shield?oneHand[i]:row.bonus[i];
 }else if(item=="epicfight:glove")value+=.7f;
 else if(family==F::UCHIGATANA)value+=.6f;
 else if(family==F::TRIDENT)value+=1.3f;
 return value*(1+.12f*std::max(0,knockback));
}
inline Strike strike(unsigned clip,float base){
 using namespace arsenal;
 if(revelation(clip))return {Kind::neutralize,.5f};
 if(clip==edge)return {Kind::longHit,base*1.6f};
 if(tsunami(clip))return {Kind::knockdown,base};
 if(clip==guillotine)return {Kind::longHit,base*2};
 if(clip==spire)return {Kind::hold,4};
 if(clip==stab)return {Kind::hold,2};
 if(clip==cut)return {Kind::longHit,base};
 if(clip==heart||clip==flurry||draw(clip)||rushing(clip))return {Kind::hold,base};
 if(clip==spin)base*=1.4f;
 if(clip==dance||clip==spireFinish)base*=1.2f;
 if(clip==sharp)base*=.5f;
 if(grapple(clip))return {Kind::none,base};
 return {Kind::shortHit,base};
}
// EntityEvents' stun handler and HurtableEntityPatch.updateStunTime.
// KnockdownAnimation permits FINISHER hits without a fresh stagger.
constexpr bool finisher(string_view clip){
 return clip=="biped/combat/greatsword_dash"||clip=="biped/combat/spear_twohand_airslash"||
        clip=="biped/combat/greatsword_airslash"||clip=="iron_golem/attack2";
}
struct State {
 float armor{},reduction{};
 bool falling{};
 unsigned remaining{};
 bool heavy{},moveBlocked{},knocked{};
 bool down()const{return remaining&&knocked;}
 // PlayerPatch selects hit_on_mount before considering the incoming stun type.
 void mountedRecoil(){
  if(!remaining)return;
  remaining=12;
  knocked=false;
  heavy=false;
 }
 float baseline()const{return armor/(armor+7.5f);}
 void equip(float value){
  value=std::max(0.f,value);
  if(value!=armor){falling=value<armor;armor=value;}
 }
 void tick(){
  if(remaining)--remaining;
  if(falling){
   reduction-=.1f*(1.1f-reduction*reduction)*(1.f-baseline());
   if(reduction<0){reduction=0;falling=false;}
  }
  if(reduction<baseline())reduction=std::min(baseline(),reduction+.02f*(1.1f-reduction*reduction));
 }
 Reaction apply(Strike hit,float resistance=0.f,bool immune=false,float shield=0.f){
  Reaction out;
  resistance=std::clamp(resistance,0.f,1.f);
  float strength=hit.impact;
  if(!std::isfinite(strength)||strength<0)return {};
  if(hit.kind==Kind::neutralize)out={Kind::neutralize,0.f,0.f};
  else if(hit.kind==Kind::hold)out={Kind::shortHit,strength*.25f,0.f};
  else if(hit.kind==Kind::knockdown&&!immune)out={Kind::knockdown,2.f,std::min(strength*.05f,5.f)};
  else if(!immune&&shield<=strength){
   if(hit.kind==Kind::longHit)out={Kind::longHit,.83f,std::min(strength*.05f,5.f)};
   if(hit.kind==Kind::shortHit){
    auto time=(.25f+strength*.1f)*(1.f-reduction);
    if(time>=.075f){
     out=time>=.83f?Reaction{Kind::longHit,.83f,strength*.05f}:Reaction{Kind::shortHit,time-.1f,time};
     out.time*=1.f-resistance;
     out.push=std::min(out.push,2.f);
    }
   }
  }
  falling=true;
  if(out.kind!=Kind::none){
   reduction=std::min(1.f,reduction+std::max((1.f-reduction)*.8f,.5f));
   remaining=out.ticks();heavy=out.heavy();moveBlocked=false;knocked=out.kind==Kind::knockdown;
  }
  return out;
 }
};
}
