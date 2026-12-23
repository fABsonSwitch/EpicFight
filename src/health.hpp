#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>

namespace epic::health {
enum class Mode { none, target, combined, hurt };
struct Reading {
 float hp{};
 int max{};
 bool effects{};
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
};

struct Art {int sheet=1,row=0;};
inline Art faction(std::string_view name){
 if(name.starts_with("minecraft:"))name.remove_prefix(10);
 if(name=="zombie_pigman"||name=="zombified_piglin")return {2,20};
 if(name=="wither_skeleton")return {2,10};
 if(name=="villager"||name=="villager_v2"||name=="wandering_trader"||name=="iron_golem")return {2,0};
 if(name=="piglin"||name=="piglin_brute")return {1,50};
 if(name=="pillager"||name=="vindicator"||name=="evocation_illager"||name=="ravager")return {1,40};
 if(name=="enderman")return {1,30};
 if(name=="blaze")return {1,20};
 if(name=="zombie"||name=="husk"||name=="drowned"||name=="skeleton"||name=="stray"||
    name=="bogged"||name=="zombie_villager"||name=="zombie_villager_v2")return {1,10};
 return {};
}
} // namespace epic::health
