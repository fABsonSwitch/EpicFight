#pragma once
#include "sword_reference.hpp"
#include <cstdint>
#include <optional>
#include <string_view>
namespace epic::preview {
// Only known vanilla swords are admitted. Unknown/custom items are not
// treated as swords merely because their identifier contains "sword".
constexpr bool sword(std::string_view item){
 return item=="minecraft:wooden_sword"||item=="minecraft:stone_sword"||
 item=="minecraft:iron_sword"||item=="minecraft:golden_sword"||
 item=="minecraft:diamond_sword"||item=="minecraft:netherite_sword"||
 item=="minecraft:copper_sword";
}
// The fallback attack pose must not take ownership in unsupported movement.
// Mounted attacks have a separate runtime style and are checked by its caller.
constexpr bool movementEligible(bool swimming,bool gliding,bool inWater,bool flying,bool spectator){
 return !swimming&&!gliding&&!inWater&&!flying&&!spectator;
}
struct Identity{std::uint64_t actor{};int dimension{};friend bool operator==(Identity const&,Identity const&)=default;};
struct Frame{unsigned clip{};float seconds{};double duration{};};
// Grounded basic sword sequence from upstream BasicAttack and
// BasicAttackAnimation: recovery gates another basic attack; increment modulo
// three on accepted action; expire the counter after >16 ticks since action.
// Preview time remains normalized (1x clip speed); vanilla swing callbacks
// are not authoritative attack requests. No dash/air/mount, link animation,
// input buffering, movement, event modifiers or actual damage replacement.
inline constexpr unsigned comboTimeoutTicks=16;
class Clock{
 Identity id_{};unsigned clip_{},next_{},age_{};bool tracking_{};
public:
 // Keep ticking the combo counter during the gap after a clip ends.
 bool active()const noexcept{return tracking_;}
 void clear(){id_={};clip_=next_=age_=0;tracking_=false;}
 bool swing(Identity id,bool eligible){
  if(!eligible||!id.actor){clear();return false;}
  if(id!=id_)clear();
  if(tracking_&&age_>comboTimeoutTicks)clear();
  if(tracking_&&static_cast<double>(age_)/20.+1e-9<reference::sword[clip_].recovery)return false;
  id_=id;clip_=next_;next_=(next_+1)%static_cast<unsigned>(reference::sword.size());age_=0;tracking_=true;return true;
 }
 std::optional<Frame> tick(Identity id,bool eligible){
  if(!eligible||!id.actor||id!=id_){clear();return {};}
  if(!tracking_)return {};
  if(age_>comboTimeoutTicks){clear();return {};}
  double seconds=static_cast<double>(age_++)/20.;
  if(seconds>reference::sword[clip_].duration)return {};
  return Frame{clip_,static_cast<float>(seconds)};
 }
};
}
