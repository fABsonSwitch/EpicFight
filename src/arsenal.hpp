#pragma once
#include "weapons.hpp"
#include "skills.hpp"
#include "sword_reference.hpp"
#include <algorithm>
#include <cmath>
namespace epic::arsenal {
using weapons::Family;
using weapons::Style;
// 20.15.2 Animations.java attack phases. Preserve the existing sword indices.
inline constexpr std::array phases{
 reference::swordActions[0],reference::swordActions[1],reference::swordActions[2],reference::swordActions[3],
 reference::SwordPhase{"biped/combat/axe_airslash",0.1,0.3,0.3,0.4,0.65,1.0,0},
 reference::SwordPhase{"biped/combat/axe_auto1",0.15,0.05,0.05,0.15,0.7,1.0,0},
 reference::SwordPhase{"biped/combat/axe_auto2",0.15,0.05,0.05,0.15,0.85,1.0,0},
 reference::SwordPhase{"biped/combat/axe_dash",0.25,0.08,0.4,0.46,0.9,0.8667,0},
 reference::SwordPhase{"biped/combat/dagger_airslash",0.1,0.15,0.15,0.26,0.45,0.5667,2.4},
 reference::SwordPhase{"biped/combat/dagger_auto1",0.05,0.05,0.05,0.15,0.25,0.65,2.4},
 reference::SwordPhase{"biped/combat/dagger_auto2",0.05,0.0,0.0,0.1,0.25,0.65,2.4},
 reference::SwordPhase{"biped/combat/dagger_auto3",0.05,0.2,0.2,0.25,0.4,1.1,2.4},
 reference::SwordPhase{"biped/combat/dagger_dash",0.05,0.1,0.2,0.25,0.6,1.1,2.4},
 reference::SwordPhase{"biped/combat/dagger_dual_airslash",0.1,0.15,0.15,0.26,0.4,0.6167,2.0},
 reference::SwordPhase{"biped/combat/dagger_dual_auto1",0.05,0.1,0.1,0.2,0.25,1.05,2.4},
 reference::SwordPhase{"biped/combat/dagger_dual_auto2",0.05,0.0,0.0,0.1,0.16,1.0,2.4},
 reference::SwordPhase{"biped/combat/dagger_dual_auto3",0.05,0.0,0.0,0.1,0.2,0.9833,2.4},
 reference::SwordPhase{"biped/combat/dagger_dual_auto4",0.15,0.1,0.1,0.2,0.6,1.15,2.4},
 reference::SwordPhase{"biped/combat/dagger_dual_dash",0.1,0.1,0.2,0.3,0.65,0.9,2.4},
 reference::SwordPhase{"biped/combat/fist_airslash",0.1,0.15,0.15,0.26,0.4,0.4,4.0},
 reference::SwordPhase{"biped/combat/fist_auto1",0.08,0.05,0.05,0.15,0.15,0.5,3.2},
 reference::SwordPhase{"biped/combat/fist_auto2",0.08,0.05,0.05,0.15,0.15,0.5,3.2},
 reference::SwordPhase{"biped/combat/fist_auto3",0.08,0.05,0.05,0.15,0.5,0.5,3.2},
 reference::SwordPhase{"biped/combat/fist_dash",0.06,0.05,0.15,0.3,0.7,0.9167,0},
 reference::SwordPhase{"biped/combat/greatsword_airslash",0.1,0.5,0.55,0.71,0.75,1.0,0},
 reference::SwordPhase{"biped/combat/greatsword_auto1",0.25,0.15,0.15,0.25,0.65,1.25,1.0},
 reference::SwordPhase{"biped/combat/greatsword_auto2",0.1,0.5,0.5,0.65,1.5,1.7167,1.0},
 reference::SwordPhase{"biped/combat/greatsword_dash",0.2,0.2,0.35,0.6,1.2,1.65,1.0},
 reference::SwordPhase{"biped/combat/longsword_airslash",0.1,0.3,0.3,0.41,0.5,0.7,0},
 reference::SwordPhase{"biped/combat/longsword_auto1",0.1,0.25,0.25,0.35,0.5,1.35,1.2},
 reference::SwordPhase{"biped/combat/longsword_auto2",0.15,0.2,0.2,0.3,0.45,1.35,1.2},
 reference::SwordPhase{"biped/combat/longsword_auto3",0.05,0.2,0.2,0.3,1.0,1.25,1.2},
 reference::SwordPhase{"biped/combat/longsword_dash",0.1,0.1,0.25,0.4,0.75,1.35,1.2},
 reference::SwordPhase{"biped/combat/longsword_liechtenauer_auto1",0.1,0.15,0.15,0.25,0.5,1.25,1.2},
 reference::SwordPhase{"biped/combat/longsword_liechtenauer_auto2",0.1,0.2,0.2,0.3,0.5,1.2,1.2},
 reference::SwordPhase{"biped/combat/longsword_liechtenauer_auto3",0.25,0.1,0.1,0.2,0.7,1.0833,1.2},
 reference::SwordPhase{"biped/combat/spear_dash",0.1,0.25,0.3,0.4,0.8,1.25,1.2},
 reference::SwordPhase{"biped/combat/spear_mount_attack",0.16,0.38,0.38,0.45,0.8,0.8333,0},
 reference::SwordPhase{"biped/combat/spear_onehand_airslash",0.1,0.15,0.15,0.26,0.4,0.6,0},
 reference::SwordPhase{"biped/combat/spear_onehand_auto",0.1,0.35,0.35,0.45,0.75,1.1667,1.2},
 reference::SwordPhase{"biped/combat/spear_twohand_airslash",0.1,0.25,0.25,0.36,0.6,0.7,0},
 reference::SwordPhase{"biped/combat/spear_twohand_auto1",0.1,0.2,0.2,0.3,0.45,1.0667,1.2},
 reference::SwordPhase{"biped/combat/spear_twohand_auto2",0.1,0.2,0.2,0.3,0.7,1.05,1.2},
 reference::SwordPhase{"biped/combat/sword_airslash",0.1,0.15,0.15,0.26,0.5,0.6167,0},
 reference::SwordPhase{"biped/combat/sword_auto4",0.13,0.05,0.05,0.15,0.4,0.625,0},
 reference::SwordPhase{"biped/combat/sword_dual_airslash",0.1,0.15,0.15,0.26,0.5,0.6167,0},
 reference::SwordPhase{"biped/combat/sword_dual_auto1",0.08,0.1,0.1,0.2,0.3,0.6,1.6},
 reference::SwordPhase{"biped/combat/sword_dual_auto2",0.1,0.1,0.1,0.2,0.3,0.6,1.6},
 reference::SwordPhase{"biped/combat/sword_dual_auto3",0.1,0.25,0.25,0.35,0.6,0.75,1.6},
 reference::SwordPhase{"biped/combat/sword_dual_dash",0.16,0.05,0.05,0.3,0.75,0.75,1.6},
 reference::SwordPhase{"biped/combat/sword_mount_attack",0.16,0.1,0.2,0.25,0.7,0.5667,0},
 reference::SwordPhase{"biped/combat/tachi_auto1",0.1,0.35,0.35,0.4,0.55,1.2333,1.2},
 reference::SwordPhase{"biped/combat/tachi_auto2",0.15,0.2,0.2,0.3,0.5,1.2333,1.2},
 reference::SwordPhase{"biped/combat/tachi_auto3",0.15,0.2,0.2,0.3,0.85,1.1833,1.2},
 reference::SwordPhase{"biped/combat/tachi_dash",0.1,0.3,0.3,0.4,1.0,1.4167,1.2},
 reference::SwordPhase{"biped/combat/tool_auto1",0.13,0.05,0.05,0.15,0.3,0.6,0},
 reference::SwordPhase{"biped/combat/tool_dash",0.16,0.08,0.15,0.25,0.58,0.5833,0},
 reference::SwordPhase{"biped/combat/uchigatana_airslash",0.1,0.05,0.05,0.16,0.3,0.5,0},
 reference::SwordPhase{"biped/combat/uchigatana_auto1",0.05,0.15,0.15,0.25,0.3,0.85,2.0},
 reference::SwordPhase{"biped/combat/uchigatana_auto2",0.05,0.2,0.2,0.3,0.3,0.85,2.0},
 reference::SwordPhase{"biped/combat/uchigatana_auto3",0.1,0.15,0.15,0.25,0.5,0.85,2.0},
 reference::SwordPhase{"biped/combat/uchigatana_dash",0.1,0.05,0.05,0.15,0.6,1.2167,2.0},
 reference::SwordPhase{"biped/combat/uchigatana_sheath_airslash",0.1,0.1,0.1,0.16,0.3,0.6167,2.0},
 reference::SwordPhase{"biped/combat/uchigatana_sheath_auto",0.05,0.0,0.0,0.1,0.65,0.8333,0},
 reference::SwordPhase{"biped/combat/uchigatana_sheath_dash",0.05,0.05,0.2,0.35,0.65,0.85,0},
 reference::SwordPhase{"biped/combat/trident_auto1",.3,.05,.05,.16,.45,.9,0},
 reference::SwordPhase{"biped/combat/trident_auto2",.05,.25,.25,.36,.55,.9,0},
 reference::SwordPhase{"biped/combat/trident_auto3",.2,.3,.3,.46,.9,.9,0},
 reference::SwordPhase{"biped/skill/tsunami",.2,.2,.35,1,1.8,1.5,0},
 reference::SwordPhase{"biped/skill/tsunami_reinforced",.2,.2,.35,.65,1.3,1.3833,0},
 reference::SwordPhase{"biped/skill/wrathful_lighting",.15,0,.3,.36,1,1.3333,0},
 reference::SwordPhase{"biped/skill/blade_rush_try",.1,0,.4,.4,.45,.36,0},
 reference::SwordPhase{"biped/skill/blade_rush_execute",0,0,.5,.5,1.5,1.5167,0},
 reference::SwordPhase{"biped/skill/blade_rush_failed",0,0,0,0,.85,1.05,0},
 reference::SwordPhase{"biped/skill/blade_rush_combo1",.1,0,.15,.35,.85,1,0},
 reference::SwordPhase{"biped/skill/blade_rush_combo2",.1,0,.15,.35,.85,1,0},
 reference::SwordPhase{"biped/skill/blade_rush_combo3",.1,0,.2,.35,.85,1,0},
 reference::SwordPhase{"biped/skill/battojutsu",.15,0,.75,.8,1.2,1.5,0},
 reference::SwordPhase{"biped/skill/battojutsu_dash",.15,.43,.7,.8,1.4,1.5,0},
 reference::SwordPhase{"biped/skill/grasping_spire_first",.1,.25,.3,.4,.8,1.25,1.2},
 reference::SwordPhase{"biped/skill/grasping_spire_second",.1,0,.5,.6,.95,1.35,1.2},
 reference::SwordPhase{"biped/skill/relentless_combo",.05,.016,.016,.066,1.1,1.1667,4.},
 reference::SwordPhase{"biped/skill/dancing_edge",.1,.25,.25,.4,1.15,1.25,1.6},
 reference::SwordPhase{"biped/skill/heartpiercer",.11,.3,.3,.36,1.05,1.0833,1.2},
 reference::SwordPhase{"biped/skill/rushing_tempo1",.05,0,.15,.25,.6,1.2833,1.6},
 reference::SwordPhase{"biped/skill/rushing_tempo2",.05,0,.15,.25,.6,1.2833,1.6},
 reference::SwordPhase{"biped/skill/rushing_tempo3",.05,0,.2,.25,.6,1.45,1.6},
 reference::SwordPhase{"biped/skill/sharp_stab",.15,.05,.1,.15,.7,1.2,0},
 reference::SwordPhase{"biped/skill/the_guillotine",.15,.2,.7,.75,1.1,1.1,0},
 reference::SwordPhase{"biped/skill/sweeping_edge",.1,0,.15,.3,.8,1.,1.6},
 reference::SwordPhase{"biped/skill/eviscerate_first",.08,0,.05,.15,.45,.45,2.4},
 reference::SwordPhase{"biped/skill/eviscerate_second",.15,0,.04,.05,.4,.5,2.4},
 reference::SwordPhase{"biped/skill/steel_whirlwind",.15,0,0,.2,2.55,2.5333,1.},
 reference::SwordPhase{"biped/skill/revelation_normal",.05,0,.05,.1,.35,.6667,1.},
 reference::SwordPhase{"biped/skill/revelation_twohand",.1,0,.05,.1,.35,.6667,1.},
 reference::SwordPhase{"biped/skill/greatsword_slam",.05,0,.2,.3,1.,.5833,1.},
};
inline constexpr unsigned slam=static_cast<unsigned>(phases.size()-1);
inline constexpr unsigned counter=slam-2,counterHeavy=counter+1;
constexpr bool revelation(unsigned clip){return clip==counter||clip==counterHeavy;}
inline constexpr unsigned spin=counter-1,cut=spin-1,stab=cut-1,edge=stab-1,guillotine=edge-1,sharp=guillotine-1;
inline constexpr unsigned tempo=sharp-3,heart=tempo-1,dance=heart-1,flurry=dance-1;
inline constexpr unsigned spire=flurry-2,spireFinish=spire+1;
inline constexpr unsigned batto=spire-2,battoDash=batto+1;
inline constexpr unsigned blade=batto-3,grab=blade-3,execute=grab+1,miss=grab+2;
inline constexpr unsigned thunder=grab-1,tidal=thunder-2,tidalWet=thunder-1;
inline constexpr bool tsunami(unsigned clip){return clip==tidal||clip==tidalWet;}
inline constexpr bool grapple(unsigned clip){return clip>=grab&&clip<=miss;}
inline constexpr bool bladeRush(unsigned clip){return clip>=blade&&clip<blade+3;}
inline constexpr bool draw(unsigned clip){return clip==batto||clip==battoDash;}
constexpr bool rushing(unsigned clip){return clip>=tempo&&clip<sharp;}
constexpr std::optional<unsigned> followUp(std::string_view path){
 if(path=="biped/combat/tachi_auto1")return tempo;
 if(path=="biped/combat/tachi_auto2")return tempo+1;
 if(path=="biped/combat/tachi_auto3")return tempo+2;
 return {};
}
inline bool dualSword(std::string_view name,Family off){
 return weapons::classify(name)==Family::SWORD&&off==Family::SWORD&&name.starts_with("minecraft:");
}
inline bool singleSword(std::string_view name,Family off){
 return weapons::classify(name)==Family::SWORD&&off!=Family::SWORD&&name.starts_with("minecraft:");
}
// The player's base value is one. ItemCapabilityReloadListener applies
// max_strikes as ADDITION. Sweeping Edge adds one further strike.
inline unsigned baseTargets(std::string_view name,Family off){
 switch(weapons::classify(name)){
 case Family::TRIDENT:return 4;
 case Family::GREATSWORD:return 5;
 case Family::LONGSWORD:case Family::TACHI:return 3;
 case Family::SPEAR:return off==Family::SHIELD?2:4;
 case Family::UCHIGATANA:return 2;
 case Family::SWORD:return name.starts_with("minecraft:")?2:1;
 case Family::DAGGER:return off==Family::DAGGER?2:1;
 default:return 1;
 }
}
inline unsigned targets(std::string_view name,Family off,unsigned clip){
 // TOOL_DASH adds one strike to the hoe's base allowance.
 if(clip<phases.size()&&phases[clip].clip=="biped/combat/tool_dash")return 2;
 if(clip<phases.size()&&phases[clip].clip.starts_with("biped/combat/uchigatana_sheath_"))
  return phases[clip].clip.ends_with("_airslash")?4:5;
 if(revelation(clip))return 1;
 if(tsunami(clip))return 14;
 if(bladeRush(clip)||grapple(clip))return 1;
 if(draw(clip)||clip==spireFinish)return 8;
 if(clip==dance||clip==spire)return 3;
 if(rushing(clip))return 5;
 if(clip==edge)return 3;
 if(clip==thunder||clip==guillotine||clip==stab||clip==cut)return 1;
 return baseTargets(name,off);
}
inline bool combatOnly(std::string_view item){
 auto f=weapons::classify(item);
 return f==Family::TRIDENT||f==Family::SWORD||f==Family::SPEAR||f==Family::GREATSWORD||f==Family::LONGSWORD||
  f==Family::DAGGER||f==Family::UCHIGATANA||f==Family::TACHI||item=="epicfight:glove";
}
inline double armor(std::string_view name){
 if(name=="epicfight:stray_hat")return .67;
 if(name=="epicfight:stray_robe")return 2.;
 if(name=="epicfight:stray_pants")return 1.33;
 // No turtle override in the NeoForge datapack. ArmorCapability.Builder
 // supplies 2.5 weight per vanilla defence point.
 if(name=="minecraft:turtle_helmet")return 5.;
 if(name=="minecraft:chainmail_boots")return 2.0;
 if(name=="minecraft:chainmail_chestplate")return 10.0;
 if(name=="minecraft:chainmail_helmet")return 4.0;
 if(name=="minecraft:chainmail_leggings")return 8.0;
 if(name=="minecraft:diamond_boots")return 9.0;
 if(name=="minecraft:diamond_chestplate")return 24.0;
 if(name=="minecraft:diamond_helmet")return 9.0;
 if(name=="minecraft:diamond_leggings")return 18.0;
 if(name=="minecraft:golden_boots")return 2.0;
 if(name=="minecraft:golden_chestplate")return 10.0;
 if(name=="minecraft:golden_helmet")return 4.0;
 if(name=="minecraft:golden_leggings")return 6.0;
 if(name=="minecraft:iron_boots")return 6.0;
 if(name=="minecraft:iron_chestplate")return 18.0;
 if(name=="minecraft:iron_helmet")return 6.0;
 if(name=="minecraft:iron_leggings")return 15.0;
 if(name=="minecraft:leather_boots")return 1.0;
 if(name=="minecraft:leather_chestplate")return 3.0;
 if(name=="minecraft:leather_helmet")return 1.0;
 if(name=="minecraft:leather_leggings")return 2.0;
 if(name=="minecraft:netherite_boots")return 9.0;
 if(name=="minecraft:netherite_chestplate")return 25.0;
 if(name=="minecraft:netherite_helmet")return 9.0;
 if(name=="minecraft:netherite_leggings")return 19.0;
 return 0;
}
inline constexpr double playerWeight=.6*1.8*37.037;
inline double modifiedSpeed(double speed,double weight,double penalty=100){
 return weight<=40?speed:speed-.1*(weight/40.)*std::max(speed-.8,0.)*std::clamp(penalty,0.,100.)/100.;
}
inline double baseSpeed(Family family,std::string_view id){
 switch(family){
 case Family::SPEAR:case Family::LONGSWORD:case Family::TACHI:case Family::PICKAXE:return 1.2;
 case Family::TRIDENT:return 1.1;
 case Family::DAGGER:return 2.4;
 case Family::UCHIGATANA:return 2.;
 case Family::GREATSWORD:return id.starts_with("epicfight:netherite_")?.95:id.starts_with("epicfight:diamond_")?1.:id.starts_with("epicfight:iron_")?1.05:id.starts_with("epicfight:stone_")?1.1:1.15;
 case Family::FIST:return 4.;
 case Family::AXE:return id=="minecraft:mace"?.6:id=="minecraft:iron_axe"?.9:id=="minecraft:wooden_axe"||id=="minecraft:stone_axe"?.8:1.;
 case Family::HOE:return id=="minecraft:iron_hoe"?3.:id=="minecraft:stone_hoe"?2.:id=="minecraft:diamond_hoe"||id=="minecraft:netherite_hoe"?4.:1.;
 case Family::SHOVEL:return 1.;
 default:return 1.6;
 }
}
struct Loadout {
 Family off{};bool air{};double weight{playerWeight};bool mounted{},ochs{},sheathed{};skills::Bonuses traits{};float hp{},maxHp{};
 bool traceurGloves{};
 void addArmor(std::string_view name,bool torso){
  weight+=armor(name);
  if(torso)traceurGloves=name=="parcool:traceur_gloves";
 }
};
inline double equippedSpeed(std::string_view item,Loadout const& kit){
 auto family=weapons::classify(item);
 // ParCool 4.0.2.0 modifies ATTACK_SPEED on the chest only. The weapon
 // attribute is read before ModifyAttackSpeedEvent and the weight penalty.
 auto attribute=baseSpeed(family,item)*(kit.traceurGloves?1.1:1.);
 return modifiedSpeed(kit.traits.speed(family,attribute,kit.hp,kit.maxHp),kit.weight);
}
struct Move {unsigned clip{},next{};double speed{1};};
inline std::optional<Move> select(std::string_view item,Loadout kit,unsigned next,bool sprint){
 auto family=weapons::classify(item);
 if(family==Family::LONGSWORD&&kit.ochs)sprint=false;
 auto combo=weapons::combo(family,weapons::style(family,kit.off,{.sheathed=kit.sheathed,.ochs=kit.ochs}));
 if(!combo||!combo->count)return {};
 auto path=kit.air?combo->air:sprint?combo->dash:combo->basic[next%combo->count];
 if(kit.mounted){
  auto mount=weapons::combo(family,Style::MOUNT);
  if(!mount)return {};
  path=mount->mount;
 }
 for(unsigned i=0;i<phases.size();++i){
  auto& phase=phases[i];if(phase.clip!=path)continue;
  auto speed=equippedSpeed(item,kit);
  auto basis=phase.basisAttackSpeed;
  if(!basis&&!kit.air&&!sprint&&!kit.mounted)basis=std::round(100./phase.duration)/100.;
  auto rate=basis?speed/basis:phase.duration*speed;
  rate=std::round(rate*1000.)/1000.;
  // MountAttackAnimation uses AttackAnimation speed even while the mount sprints.
  if(!kit.mounted&&(kit.air||sprint))rate=1.+(rate-1.)*.5;
  // FIST_DASH overrides the normal dash modifier with CONSTANT_ONE.
  if(path=="biped/combat/fist_dash")rate=1.;
  return Move{i,kit.air||sprint||kit.mounted?0u:unsigned((next+1)%combo->count),std::clamp(rate,.1,4.)};
 }
 return {};
}
}
