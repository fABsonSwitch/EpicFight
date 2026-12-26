#pragma once
#include <array>
#include <string>
#include <string_view>
#include <span>
#include <cstddef>
#include <optional>
namespace epic::weapons {
// Reference metadata from Epic Fight 20.15.2 WeaponCapabilityPresets.java
// and Animations.java, pinned upstream 5c7f6e796a9ee239ffc59b812e15368a1038c34c.
// Clip paths are identifiers only; no animation assets redistributed.
enum class Family { unknown, AXE, HOE, PICKAXE, SHOVEL, SWORD, SPEAR, GREATSWORD, UCHIGATANA, TACHI, LONGSWORD, DAGGER, FIST, BOW, CROSSBOW, TRIDENT, SHIELD };
// A crossbow stays aimed while charged. Releasing an unfinished pull
// is a cancellation. Only a spawned projectile begins the shot clip.
struct RangedPose {
 Family firing=Family::unknown;
 int slot=-1;
 unsigned remaining{},variant{};
 std::string_view advance(Family held,int selected,bool usingItem,bool charged,
                          Family projectile,unsigned pitch){
  if(projectile!=Family::unknown&&
     (held==projectile||(held==Family::FIST&&projectile==Family::TRIDENT))){
   firing=projectile;slot=selected;variant=pitch;
   // Java clips are 0.15, 0.3333 and 0.5833 s, rounded up at 20 Hz.
   remaining=firing==Family::BOW?3:firing==Family::CROSSBOW?7:12;
  }
  if(remaining&&slot==selected&&(held==firing||(held==Family::FIST&&firing==Family::TRIDENT))){
   --remaining;
   return "SHOT";
  }
  *this={};
  variant=pitch;
  if(held==Family::CROSSBOW){
   if(charged)return "AIM";
   if(usingItem)return "RELOAD";
  }else if(usingItem&&(held==Family::BOW||held==Family::TRIDENT))return "AIM";
  return {};
 }
};
enum class Style { ONE_HAND, TWO_HAND, MOUNT, SHEATH, OCHS, COMMON };
struct Combo {Family family;Style style;std::array<std::string_view,4> basic;std::size_t count;std::string_view dash,air,mount;};
inline constexpr std::array<Combo,29> combos{{
 {Family::TRIDENT,Style::ONE_HAND,{"biped/combat/trident_auto1","biped/combat/trident_auto2","biped/combat/trident_auto3"},3,"biped/combat/spear_dash","biped/combat/spear_onehand_airslash",""},
 {Family::TRIDENT,Style::MOUNT,{},0,"","","biped/combat/spear_mount_attack"},
 {Family::AXE,Style::ONE_HAND,{"biped/combat/axe_auto1","biped/combat/axe_auto2"},2,"biped/combat/axe_dash","biped/combat/axe_airslash",""},
 {Family::AXE,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::HOE,Style::ONE_HAND,{"biped/combat/tool_auto1","biped/combat/sword_auto4"},2,"biped/combat/tool_dash","biped/combat/sword_airslash",""},
 {Family::HOE,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::PICKAXE,Style::ONE_HAND,{"biped/combat/axe_auto1","biped/combat/axe_auto2"},2,"biped/combat/axe_dash","biped/combat/axe_airslash",""},
 {Family::PICKAXE,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::SHOVEL,Style::ONE_HAND,{"biped/combat/axe_auto1","biped/combat/axe_auto2"},2,"biped/combat/axe_dash","biped/combat/axe_airslash",""},
 {Family::SHOVEL,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::SWORD,Style::ONE_HAND,{"biped/combat/sword_auto1","biped/combat/sword_auto2","biped/combat/sword_auto3"},3,"biped/combat/sword_dash","biped/combat/sword_airslash",""},
 {Family::SWORD,Style::TWO_HAND,{"biped/combat/sword_dual_auto1","biped/combat/sword_dual_auto2","biped/combat/sword_dual_auto3"},3,"biped/combat/sword_dual_dash","biped/combat/sword_dual_airslash",""},
 {Family::SWORD,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::SPEAR,Style::ONE_HAND,{"biped/combat/spear_onehand_auto"},1,"biped/combat/spear_dash","biped/combat/spear_onehand_airslash",""},
 {Family::SPEAR,Style::TWO_HAND,{"biped/combat/spear_twohand_auto1","biped/combat/spear_twohand_auto2"},2,"biped/combat/spear_dash","biped/combat/spear_twohand_airslash",""},
 {Family::SPEAR,Style::MOUNT,{},0,"","","biped/combat/spear_mount_attack"},
 {Family::GREATSWORD,Style::TWO_HAND,{"biped/combat/greatsword_auto1","biped/combat/greatsword_auto2"},2,"biped/combat/greatsword_dash","biped/combat/greatsword_airslash",""},
 {Family::UCHIGATANA,Style::SHEATH,{"biped/combat/uchigatana_sheath_auto"},1,"biped/combat/uchigatana_sheath_dash","biped/combat/uchigatana_sheath_airslash",""},
 {Family::UCHIGATANA,Style::TWO_HAND,{"biped/combat/uchigatana_auto1","biped/combat/uchigatana_auto2","biped/combat/uchigatana_auto3"},3,"biped/combat/uchigatana_dash","biped/combat/uchigatana_airslash",""},
 {Family::UCHIGATANA,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::TACHI,Style::TWO_HAND,{"biped/combat/tachi_auto1","biped/combat/tachi_auto2","biped/combat/tachi_auto3"},3,"biped/combat/tachi_dash","biped/combat/longsword_airslash",""},
 {Family::TACHI,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::LONGSWORD,Style::ONE_HAND,{"biped/combat/longsword_auto1","biped/combat/longsword_auto2","biped/combat/longsword_auto3"},3,"biped/combat/longsword_dash","biped/combat/longsword_airslash",""},
 {Family::LONGSWORD,Style::TWO_HAND,{"biped/combat/longsword_auto1","biped/combat/longsword_auto2","biped/combat/longsword_auto3"},3,"biped/combat/longsword_dash","biped/combat/longsword_airslash",""},
 {Family::LONGSWORD,Style::OCHS,{"biped/combat/longsword_liechtenauer_auto1","biped/combat/longsword_liechtenauer_auto2","biped/combat/longsword_liechtenauer_auto3"},3,"biped/combat/longsword_dash","biped/combat/longsword_airslash",""},
 {Family::DAGGER,Style::ONE_HAND,{"biped/combat/dagger_auto1","biped/combat/dagger_auto2","biped/combat/dagger_auto3"},3,"biped/combat/dagger_dash","biped/combat/dagger_airslash",""},
 {Family::DAGGER,Style::TWO_HAND,{"biped/combat/dagger_dual_auto1","biped/combat/dagger_dual_auto2","biped/combat/dagger_dual_auto3","biped/combat/dagger_dual_auto4"},4,"biped/combat/dagger_dual_dash","biped/combat/dagger_dual_airslash",""},
 {Family::DAGGER,Style::MOUNT,{},0,"","","biped/combat/sword_mount_attack"},
 {Family::FIST,Style::ONE_HAND,{"biped/combat/fist_auto1","biped/combat/fist_auto2","biped/combat/fist_auto3"},3,"biped/combat/fist_dash","biped/combat/fist_airslash",""}
}};
struct Motion {Family family;Style style;std::string_view event;std::array<std::string_view,4> variants;std::size_t count;};
inline constexpr std::array<Motion,108> motions{{
 {Family::AXE,Style::ONE_HAND,"BLOCK",{"biped/skill/guard_sword"},1},
 {Family::SWORD,Style::ONE_HAND,"BLOCK",{"biped/skill/guard_sword"},1},
 {Family::SWORD,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_dualsword"},1},
 {Family::SWORD,Style::TWO_HAND,"IDLE",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"KNEEL",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"WALK",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"CHASE",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"RUN",{"biped/living/run_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"SNEAK",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"SWIM",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"FLOAT",{"biped/living/hold_dual"},1},
 {Family::SWORD,Style::TWO_HAND,"FALL",{"biped/living/hold_dual"},1},
 {Family::SPEAR,Style::ONE_HAND,"RUN",{"biped/living/run_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"IDLE",{"biped/living/hold_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"WALK",{"biped/living/walk_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"CHASE",{"biped/living/walk_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"RUN",{"biped/living/run_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"SWIM",{"biped/living/hold_spear"},1},
 {Family::SPEAR,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_spear"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"IDLE",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"WALK",{"biped/living/walk_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"CHASE",{"biped/living/walk_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"RUN",{"biped/living/run_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"JUMP",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"KNEEL",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"SNEAK",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"SWIM",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"FLY",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"CREATIVE_FLY",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"CREATIVE_IDLE",{"biped/living/hold_greatsword"},1},
 {Family::GREATSWORD,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_greatsword"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"IDLE",{"biped/living/hold_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"KNEEL",{"biped/living/hold_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"WALK",{"biped/living/walk_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"CHASE",{"biped/living/walk_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"RUN",{"biped/living/run_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"SNEAK",{"biped/living/walk_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"SWIM",{"biped/living/hold_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"FLOAT",{"biped/living/hold_uchigatana"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"FALL",{"biped/living/hold_uchigatana"},1},
 {Family::UCHIGATANA,Style::SHEATH,"IDLE",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"KNEEL",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"WALK",{"biped/living/walk_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"CHASE",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"RUN",{"biped/living/run_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"SNEAK",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"SWIM",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"FLOAT",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::SHEATH,"FALL",{"biped/living/hold_uchigatana_sheath"},1},
 {Family::UCHIGATANA,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_uchigatana"},1},
 {Family::TACHI,Style::TWO_HAND,"IDLE",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"KNEEL",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"WALK",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"CHASE",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"RUN",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"SNEAK",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"SWIM",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"FLOAT",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"FALL",{"biped/living/hold_tachi"},1},
 {Family::TACHI,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"IDLE",{"biped/living/hold_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"WALK",{"biped/living/walk_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"CHASE",{"biped/living/walk_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"RUN",{"biped/living/run_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"SNEAK",{"biped/living/hold_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"KNEEL",{"biped/living/hold_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"JUMP",{"biped/living/hold_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"SWIM",{"biped/living/hold_longsword"},1},
 {Family::LONGSWORD,Style::COMMON,"BLOCK",{"biped/skill/guard_longsword"},1},
 {Family::LONGSWORD,Style::OCHS,"IDLE",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"WALK",{"biped/living/walk_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"CHASE",{"biped/living/walk_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"RUN",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"SNEAK",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"KNEEL",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"JUMP",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::OCHS,"SWIM",{"biped/living/hold_liechtenauer"},1},
 {Family::LONGSWORD,Style::ONE_HAND,"BLOCK",{"biped/skill/guard_sword"},1},
 {Family::LONGSWORD,Style::TWO_HAND,"BLOCK",{"biped/skill/guard_longsword"},1},
 {Family::LONGSWORD,Style::OCHS,"BLOCK",{"biped/skill/guard_longsword"},1},
 {Family::DAGGER,Style::TWO_HAND,"IDLE",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"KNEEL",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"WALK",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"CHASE",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"RUN",{"biped/living/run_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"SNEAK",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"SWIM",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"FLOAT",{"biped/living/hold_dual"},1},
 {Family::DAGGER,Style::TWO_HAND,"FALL",{"biped/living/hold_dual"},1},
 {Family::BOW,Style::COMMON,"IDLE",{"biped/living/idle"},1},
 {Family::BOW,Style::COMMON,"WALK",{"biped/living/walk"},1},
 {Family::BOW,Style::COMMON,"AIM",{"biped/combat/bow_aim_mid","biped/combat/bow_aim_up","biped/combat/bow_aim_down","biped/combat/bow_aim_lying"},4},
 {Family::BOW,Style::COMMON,"SHOT",{"biped/combat/bow_shot_mid","biped/combat/bow_shot_up","biped/combat/bow_shot_down","biped/combat/bow_shot_lying"},4},
 {Family::CROSSBOW,Style::COMMON,"IDLE",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"KNEEL",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"WALK",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"RUN",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"SNEAK",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"SWIM",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"FLOAT",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"FALL",{"biped/living/hold_crossbow"},1},
 {Family::CROSSBOW,Style::COMMON,"RELOAD",{"biped/combat/crossbow_reload"},1},
 {Family::CROSSBOW,Style::COMMON,"AIM",{"biped/combat/crossbow_aim_mid","biped/combat/crossbow_aim_up","biped/combat/crossbow_aim_down","biped/combat/crossbow_aim_lying"},4},
 {Family::CROSSBOW,Style::COMMON,"SHOT",{"biped/combat/crossbow_shot_mid","biped/combat/crossbow_shot_up","biped/combat/crossbow_shot_down","biped/combat/crossbow_shot_lying"},4},
 {Family::TRIDENT,Style::COMMON,"IDLE",{"biped/living/idle"},1},
 {Family::TRIDENT,Style::COMMON,"WALK",{"biped/living/walk"},1},
 {Family::TRIDENT,Style::COMMON,"AIM",{"biped/combat/javelin_aim_mid","biped/combat/javelin_aim_up","biped/combat/javelin_aim_down","biped/combat/javelin_aim_lying"},4},
 {Family::TRIDENT,Style::COMMON,"SHOT",{"biped/combat/javelin_throw_mid","biped/combat/javelin_throw_up","biped/combat/javelin_throw_down","biped/combat/javelin_throw_lying"},4}
}};
struct Skill {Family family;Style style;std::string_view name;};
inline constexpr std::array<Skill,15> skills{{
 {Family::AXE,Style::ONE_HAND,"GUILLOTINE_AXE"},
 {Family::SWORD,Style::ONE_HAND,"SWEEPING_EDGE"},
 {Family::SWORD,Style::TWO_HAND,"DANCING_EDGE"},
 {Family::SPEAR,Style::ONE_HAND,"HEARTPIERCER"},
 {Family::SPEAR,Style::TWO_HAND,"GRASPING_SPIRE"},
 {Family::GREATSWORD,Style::TWO_HAND,"STEEL_WHIRLWIND"},
 {Family::UCHIGATANA,Style::SHEATH,"BATTOJUTSU"},
 {Family::UCHIGATANA,Style::TWO_HAND,"BATTOJUTSU"},
 {Family::TACHI,Style::TWO_HAND,"RUSHING_TEMPO"},
 {Family::LONGSWORD,Style::ONE_HAND,"SHARP_STAB"},
 {Family::LONGSWORD,Style::TWO_HAND,"LIECHTENAUER"},
 {Family::LONGSWORD,Style::OCHS,"LIECHTENAUER"},
 {Family::DAGGER,Style::ONE_HAND,"EVISCERATE"},
 {Family::DAGGER,Style::TWO_HAND,"BLADE_RUSH"},
 {Family::FIST,Style::ONE_HAND,"RELENTLESS_COMBO"}
}};
inline constexpr Combo const* combo(Family f,Style s){
 for(auto const& c:combos)if(c.family==f&&c.style==s)return &c;
 return nullptr;
}
inline constexpr Motion const* motion(Family f,Style s,std::string_view event){
 for(auto const& m:motions)if(m.family==f&&m.style==s&&m.event==event)return &m;
 if(s!=Style::COMMON)for(auto const& m:motions)if(m.family==f&&m.style==Style::COMMON&&m.event==event)return &m;
 return nullptr;
}
// A Java hold pose supplies the arms. The lower body must keep the
// current stride, even if the source pose is longer than the stride.
inline std::string living(Family family,Style style,std::string_view event,std::string_view base){
 auto const* m=motion(family,style,event);
 auto path=m&&m->count?m->variants[0]:std::string_view{};
 constexpr std::string_view hold="biped/living/hold_";
 if(path.empty())return "biped/living/"+std::string(base);
 if(event=="SNEAK"&&path=="biped/living/walk_uchigatana")return "layer.uchigatana.sneak";
 if(event=="IDLE"||!path.starts_with(hold))return std::string(path);
 return "layer."+std::string(path.substr(hold.size()))+"."+std::string(base);
}
// Exact namespace, exact original item names. No suffix-only matches for TACZ
// or arbitrary add-on items. Custom item registration is separate.
// PlayerRideableJumping distinguishes the horse pose from seated travel.
// Llamas inherit AbstractHorse even though they do not take saddles.
constexpr bool jumpingMount(std::string_view type){
 return type=="minecraft:horse"||type=="minecraft:donkey"||type=="minecraft:mule"||
        type=="minecraft:skeleton_horse"||type=="minecraft:zombie_horse"||
        type=="minecraft:llama"||type=="minecraft:trader_llama"||type=="minecraft:camel";
}
constexpr bool mountedStrike(std::string_view type,bool saddled,Family family){
 return jumpingMount(type)&&saddled&&combo(family,Style::MOUNT)!=nullptr;
}
constexpr bool mountStows(std::string_view type,Family family){
 return jumpingMount(type)&&combo(family,Style::MOUNT)==nullptr&&
        (family==Family::GREATSWORD||family==Family::LONGSWORD);
}
// Ordinary items inherit the player gait without acquiring a melee combo.
constexpr bool everydayPose(Family family,std::string_view item){
 return family==Family::unknown||family==Family::SHIELD||
        (family==Family::FIST&&(item.empty()||item=="minecraft:air"));
}
inline constexpr Family classify(std::string_view id){
 if(id.empty()||id=="minecraft:air")return Family::FIST;
 if(id=="minecraft:bow")return Family::BOW;
 if(id=="minecraft:crossbow")return Family::CROSSBOW;
 if(id=="minecraft:trident")return Family::TRIDENT;
 if(id=="minecraft:mace")return Family::AXE;
 if(id=="minecraft:shield")return Family::SHIELD;
 if(id=="epicfight:glove")return Family::FIST;
 if(id=="epicfight:bokken")return Family::SWORD;
 if(id=="epicfight:uchigatana")return Family::UCHIGATANA;
 auto pos=id.find(':');if(pos==std::string_view::npos)return Family::unknown;
 auto ns=id.substr(0,pos);auto item=id.substr(pos+1);
 auto sep=item.find('_');if(sep==std::string_view::npos)return Family::unknown;
 auto tier=item.substr(0,sep),kind=item.substr(sep+1);
 bool original=tier=="wooden"||tier=="stone"||tier=="iron"||tier=="golden"||tier=="diamond"||tier=="netherite";
 if(ns=="minecraft"&&(original||tier=="copper")){
  if(kind=="sword")return Family::SWORD;
  if(kind=="axe")return Family::AXE;
  if(kind=="hoe")return Family::HOE;
  if(kind=="pickaxe")return Family::PICKAXE;
  if(kind=="shovel")return Family::SHOVEL;
 }
 if(ns=="epicfight"&&original){
  if(kind=="spear")return Family::SPEAR;
  if(kind=="greatsword")return Family::GREATSWORD;
  if(kind=="tachi")return Family::TACHI;
  if(kind=="longsword")return Family::LONGSWORD;
  if(kind=="dagger")return Family::DAGGER;
 }
 return Family::unknown;
}

constexpr bool swordmasterWeapon(Family family){
 using enum Family;
 return family==SWORD||family==UCHIGATANA||family==LONGSWORD||family==TACHI;
}
// Phase properties override the weapon's sound, including Swordmaster's
// replacement for the ordinary swing. Tridents use the default swing.
constexpr std::string_view swingSound(Family family,bool sharp,bool master){
 if(sharp)return "epicfight.sword.sharp";
 if(master&&swordmasterWeapon(family))return "epicfight.sword.swordmaster";
 if(family==Family::DAGGER)return "epicfight.sword.small";
 if(family==Family::GREATSWORD)return "epicfight.sword.hard";
 if(family==Family::SPEAR)return "epicfight.sword.rod";
 return "epicfight.sword.swing";
}
constexpr bool bluntHit(std::string_view item){
 auto family=classify(item);
 if(family==Family::FIST||family==Family::SHOVEL||item=="epicfight:bokken")return true;
 if(item=="minecraft:wooden_sword")return true;
 return item.starts_with("epicfight:wooden_")&&
  (family==Family::DAGGER||family==Family::TACHI||family==Family::GREATSWORD||
   family==Family::SPEAR||family==Family::LONGSWORD);
}
struct StyleContext {bool mounted{},sheathed{},ochs{},oneHandLongsword{};};
inline constexpr Style style(Family main,Family off,StyleContext ctx={}){
 if(ctx.mounted)return Style::MOUNT;
 if(main==Family::SWORD||main==Family::DAGGER)return off==main?Style::TWO_HAND:Style::ONE_HAND;
 if(main==Family::SPEAR)return off==Family::SHIELD?Style::ONE_HAND:Style::TWO_HAND;
 if(main==Family::UCHIGATANA)return ctx.sheathed?Style::SHEATH:Style::TWO_HAND;
 if(main==Family::LONGSWORD)return off==Family::SHIELD||ctx.oneHandLongsword?Style::ONE_HAND:ctx.ochs?Style::OCHS:Style::TWO_HAND;
 if(main==Family::GREATSWORD||main==Family::TACHI)return Style::TWO_HAND;
 return Style::ONE_HAND;
}
// Explicit setResourceLocation aliases in Animations.java.
inline constexpr std::string_view asset(std::string_view path){
 if(path=="biped/skill/grasping_spire_first")return "biped/combat/spear_dash";
 if(path=="biped/combat/tool_auto1")return "biped/combat/sword_auto1";
 if(path=="biped/combat/dagger_dual_airslash")return "biped/combat/sword_dual_airslash";
 return path;
}
struct Audit {unsigned references{},missing{},knownMissing{};};
inline constexpr bool expectedMissing(std::string_view s){return s=="biped/combat/tool_auto1"||s=="biped/combat/dagger_dual_airslash";}
template<class Exists> Audit audit(Exists exists){
 Audit a;auto check=[&](std::string_view p){if(p.empty())return;++a.references;if(!exists(asset(p))){++a.missing;if(expectedMissing(p))++a.knownMissing;}};
 for(auto const& c:combos){for(auto p:c.basic)check(p);check(c.dash);check(c.air);check(c.mount);}
 for(auto const& m:motions)for(auto p:m.variants)check(p);
 return a;
}
}
