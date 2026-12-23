#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace epic::armor {
using std::string_view;

// Vanilla 1.20.1 Items constructors plus the tier attack bonus.
// The attacker's base attribute (one point for a player) stays separate.
constexpr std::optional<float> itemBonus(string_view name){
 if(!name.starts_with("minecraft:"))return {};
 name.remove_prefix(10);
 auto split=name.find('_');
 if(split==name.npos)return {};
 auto tier=name.substr(0,split),type=name.substr(split+1);
 float bonus=tier=="wooden"||tier=="golden"?0.f:tier=="stone"?1.f:
             tier=="iron"?2.f:tier=="diamond"?3.f:tier=="netherite"?4.f:-1.f;
 if(bonus<0.f)return {};
 if(type=="sword")return 3.f+bonus;
 if(type=="axe")return bonus==0.f?6.f:bonus==4.f?9.f:8.f;
 if(type=="pickaxe")return 1.f+bonus;
 if(type=="shovel")return 1.5f+bonus;
 if(type=="hoe")return 0.f;
 return {};
}

// Forge 20.15.2 item capabilities. Spears change their modifiers
// when the shield selects the one-handed moveset.
constexpr int weapon(string_view name,bool shield){
 if(name.starts_with("minecraft:")){
  name.remove_prefix(10);
  if(name=="stone_axe")return 10;
  if(name=="iron_axe")return 20;
  if(name=="diamond_axe")return 30;
  if(name=="netherite_axe")return 40;
  if(name=="stone_pickaxe")return 6;
  if(name=="iron_pickaxe")return 12;
  if(name=="diamond_pickaxe")return 18;
  if(name=="netherite_pickaxe")return 24;
  if(name=="netherite_sword"||name=="netherite_shovel"||name=="netherite_hoe")return 10;
 }
 if(!name.starts_with("epicfight:"))return 0;
 name.remove_prefix(10);
 if(name=="netherite_greatsword")return 20;
 if(name=="diamond_greatsword"||name=="netherite_longsword"||name=="netherite_tachi")return 10;
 if(name=="iron_dagger"||name=="golden_dagger"||name=="diamond_dagger"||name=="netherite_dagger")return 10;
 if(name=="netherite_spear")return shield?25:10;
 if(!shield)return 0;
 if(name=="wooden_spear"||name=="golden_spear")return 4;
 if(name=="stone_spear")return 8;
 if(name=="iron_spear")return 12;
 if(name=="diamond_spear")return 16;
 return 0;
}
constexpr int negation(string_view name,bool shield,string_view clip){
 auto base=weapon(name,shield);
 if(clip=="biped/skill/the_guillotine"||clip=="biped/skill/sweeping_edge")return base+20;
 if(clip=="biped/skill/eviscerate_second")return base+50;
 return base;
}

struct Defense {
 int points{},toughness{};
 // Unknown equipment retains the native calculation.
 constexpr bool add(string_view item){
  if(item.empty()||item=="minecraft:air")return true;
  if(!item.starts_with("minecraft:"))return false;
  item.remove_prefix(10);
  if(item=="turtle_helmet"){points+=2;return true;}
  auto split=item.find('_');
  if(split==item.npos)return false;
  auto slot=item.substr(split+1);
  int index=slot=="helmet"?0:slot=="chestplate"?1:slot=="leggings"?2:slot=="boots"?3:-1;
  if(index<0)return false;
  struct Material{string_view name;std::array<int,4> values;int toughness;};
  constexpr Material table[]={
   {"leather",{1,3,2,1},0},{"golden",{2,5,3,1},0},{"chainmail",{2,5,4,1},0},
   {"iron",{2,6,5,2},0},{"diamond",{3,8,6,3},2},{"netherite",{3,8,6,3},3}
  };
  for(auto& m:table)if(m.name==item.substr(0,split)){
   points+=m.values[index];toughness+=m.toughness;return true;
  }
  return false;
 }
 constexpr void natural(string_view id,int nativePoints){
  if(id.starts_with("minecraft:"))id.remove_prefix(10);
  if(id=="zombie"||id=="drowned"||id=="husk"||id=="zombie_villager"||id=="zombie_villager_v2"||
     id=="zombie_pigman"||id=="zombified_piglin")points+=2;
  else points=std::max(points,nativePoints);
  points=std::clamp(points,0,30);
 }
 // MixinLivingEntity.getDamageAfterArmorAbsorb splits the hit before
 // Minecraft 1.20.1 CombatRules.m_19272_ computes the protected portion.
 float reduce(float amount,int percent)const{
  if(!std::isfinite(amount)||amount<=0.f)return amount;
  float bypass=amount*std::clamp(percent*.01f,0.f,1.f);
  float rest=amount-bypass;
  float armor=float(std::clamp(points,0,30));
  float divisor=2.f+std::clamp(toughness,0,20)/4.f;
  float effective=std::clamp(armor-rest/divisor,armor*.2f,20.f);
  return bypass+rest*(1.f-effective/25.f);
 }
 // Bedrock passes a negative health delta through its armor and
 // enchantment stages. Positive values are outside the melee path.
 std::optional<float> healthDelta(float delta,int percent)const{
  if(!std::isfinite(delta)||delta>=0.f)return {};
  return -reduce(-delta,percent);
 }
};
}
