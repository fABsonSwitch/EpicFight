#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace epic::armor {
using std::string_view;

// Bedrock's category flags can omit the Java mob type on data-driven mobs.
constexpr bool undead(string_view name){
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 return name=="husk"||name=="zombie"||name=="zombie_villager"||name=="zombie_villager_v2"||
        name=="drowned"||name=="zombie_pigman"||name=="zombified_piglin"||name=="zombie_horse"||
        name=="skeleton"||name=="skeleton_horse"||name=="wither_skeleton"||name=="stray"||
        name=="phantom"||name=="wither"||name=="zoglin"||name=="bogged";
}
constexpr bool arthropod(string_view name){
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 return name=="spider"||name=="cave_spider"||name=="bee"||name=="silverfish"||name=="endermite";
}
// The 1.21.1 sensitive_to_impaling tag includes turtles and
// guardians, excluding drowned and other targets standing in water.
constexpr float impalingBonus(string_view name,int level){
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 bool water=name=="turtle"||name=="axolotl"||name=="guardian"||name=="elder_guardian"||
  name=="cod"||name=="salmon"||name=="pufferfish"||name=="tropicalfish"||name=="tropical_fish"||
  name=="squid"||name=="glow_squid"||name=="dolphin"||name=="tadpole";
 return water?2.5f*std::max(0,level):0.f;
}
constexpr float tridentDamage(string_view name,int level){
 return 8.f+impalingBonus(name,level);
}
// Only replace recognizable vanilla rolls. Preserve external damage
// modifiers and partial damage from the target's hurt cooldown.
constexpr float thrownDelta(float delta,string_view name,int level){
 if(level<1||level>5)return delta;
 if(delta!=-8.f&&delta!=-(8.f+2.5f*level))return delta;
 return -tridentDamage(name,level);
}
// Java ItemStack.hurtAndBreak removes the item at the limit, even if
// Bedrock retained it at exactly max damage. Unbreaking may prevent wear.
constexpr bool spent(int before,int after,int maximum){
 return maximum>0&&after>before&&after>=maximum;
}
constexpr bool swordWear(string_view item){
 if(!item.starts_with("epicfight:"))return false;
 item.remove_prefix(10);
 if(item=="uchigatana"||item=="bokken"||item=="glove")return true;
 auto split=item.find('_');
 if(split==item.npos)return false;
 auto tier=item.substr(0,split),family=item.substr(split+1);
 if(tier!="wooden"&&tier!="stone"&&tier!="golden"&&tier!="iron"&&tier!="diamond"&&tier!="netherite")return false;
 return family=="dagger"||family=="spear"||family=="longsword"||family=="greatsword"||family=="tachi";
}

// Minecraft 1.21.1 damage enchantment data and CombatRules.getDamageAfterMagicAbsorb.
constexpr float enchantedBonus(int sharpness,int smite,int bane,bool undead,bool arthropod){
 float damage=sharpness>0?1.f+.5f*(sharpness-1):0.f;
 if(undead)damage+=2.5f*std::max(0,smite);
 if(arthropod)damage+=2.5f*std::max(0,bane);
 return damage;
}
constexpr float protectedDelta(float delta,int protection){
 return delta<0.f?delta*(1.f-std::clamp(protection,0,20)/25.f):delta;
}

// Explicit InteractionHand values in Animations. A two-handed collider
// can track both tools without changing the damage hand.
constexpr bool leftStrike(string_view clip,unsigned phase){
 if(clip=="biped/skill/relentless_combo")return phase<8&&phase%2==0;
 if(clip=="biped/skill/dancing_edge")return phase==1;
 if(phase!=0)return false;
 return clip=="biped/combat/fist_auto1"||clip=="biped/combat/fist_auto3"||
        clip=="biped/combat/dagger_dual_auto2"||clip=="biped/combat/dagger_dual_auto4"||
        clip=="biped/combat/sword_dual_auto2";
}
constexpr bool pairedWeapon(string_view main,string_view off){
 if(main.starts_with("minecraft:")&&main.ends_with("_sword"))
  return off.starts_with("minecraft:")&&off.ends_with("_sword");
 if(main.ends_with("_dagger")&&swordWear(main))return off.ends_with("_dagger")&&swordWear(off);
 return main=="epicfight:glove"&&off==main;
}

// Vanilla 1.20.1 Items constructors plus the tier attack bonus.
// The attacker's base attribute (one point for a player) stays separate.
constexpr std::optional<float> itemBonus(string_view name){
 if(name=="minecraft:trident")return 8.f;
 if(name=="minecraft:mace")return 5.f;
 if(name=="epicfight:glove")return 2.f;
 if(name.ends_with("_dagger")&&swordWear(name)){
  name.remove_prefix(10);
  auto tier=name.substr(0,name.find('_'));
  return 1.f+(tier=="netherite"?4.f:tier=="diamond"?3.f:tier=="iron"?2.f:tier=="stone"?1.f:0.f);
 }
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

// NeoForge 21.17.3.1 item capabilities. Spears change their modifiers
// when the shield selects the one-handed moveset.
constexpr int weapon(string_view name,bool shield){
 if(name.starts_with("minecraft:")){
  name.remove_prefix(10);
  if(name=="mace")return 50;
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
 if(clip.starts_with("biped/skill/tsunami"))return base+100;
 if(clip=="biped/skill/heartpiercer")return base+10;
 if(clip=="biped/skill/the_guillotine"||clip=="biped/skill/sweeping_edge")return base+20;
 if(clip.starts_with("biped/combat/uchigatana_sheath_"))return base+30;
 if(clip.starts_with("biped/skill/battojutsu")||clip=="biped/skill/eviscerate_second"||clip.starts_with("biped/skill/rushing_tempo"))return base+50;
 return base;
}

// StrayPatch equips cloth on join. Bedrock draws those layers on the
// entity skin. Actual equipment replaces the corresponding cloth slot.
constexpr string_view strayCloth(string_view actor,int slot){
 if(actor!="minecraft:stray"&&actor!="stray")return {};
 return slot==0?"epicfight:stray_hat":slot==1?"epicfight:stray_robe":
        slot==2?"epicfight:stray_pants":"";
}

struct Defense {
 int points{},toughness{};
 // Unknown equipment retains the native calculation.
 constexpr bool add(string_view item){
  if(item.empty()||item=="minecraft:air")return true;
  if(item=="epicfight:stray_hat"){++points;return true;}
  if(item=="epicfight:stray_robe"){points+=3;return true;}
  if(item=="epicfight:stray_pants"){points+=2;return true;}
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
  else if(id=="wither")points+=4;
  else points=std::max(points,nativePoints);
  points=std::clamp(points,0,30);
 }
 // MixinLivingEntity.getDamageAfterArmorAbsorb splits the hit before
 // Minecraft 1.21.1 CombatRules.getDamageAfterAbsorb computes the protected portion.
 float reduce(float amount,int percent,int breach=0)const{
  if(!std::isfinite(amount)||amount<=0.f)return amount;
  float bypass=amount*std::clamp(percent*.01f,0.f,1.f);
  float rest=amount-bypass;
  float armor=float(std::clamp(points,0,30));
  float divisor=2.f+std::clamp(toughness,0,20)/4.f;
  float effective=std::clamp(armor-rest/divisor,armor*.2f,20.f);
  // CombatRules calls modifyArmorEffectiveness on the reduction
  // fraction. Breach subtracts 0.15 per level, after toughness.
  auto fraction=std::clamp(effective/25.f-.15f*std::max(breach,0),0.f,1.f);
  return bypass+rest*(1.f-fraction);
 }
 // Bedrock passes a negative health delta through its armor and
 // enchantment stages. Positive values are outside the melee path.
 std::optional<float> healthDelta(float delta,int percent,int breach=0)const{
  if(!std::isfinite(delta)||delta>=0.f)return {};
  return -reduce(-delta,percent,breach);
 }
};
}
