#pragma once
#include "parcool_snapshot.hpp"
#include <atomic>
#include <string_view>

namespace epic::parcool {
// The caller selects a direction, never a resource name or a skill.
class FlipQueue {
 std::mutex mutex;
 Stamp at{};
 std::atomic_uint direction{};
public:
 void reset() noexcept {
  std::lock_guard lock(mutex);
  at={};direction=0;
 }
 bool offer(Stamp now,unsigned value,EpicFightParcoolStateV1 const& view) noexcept {
  if((value!=1&&value!=2)||!now.actor||!now.combat||!view.combat||view.movementLocked||
     view.actor!=now.actor||view.dimension!=now.dim||view.generation!=now.gen)return false;
  std::lock_guard lock(mutex);
  if(direction&&at.matches(now))return false;
  at=now;direction=value;
  return true;
 }
 bool waiting()const noexcept{return direction!=0;}
 std::string_view take(Stamp now,bool allowed) noexcept {
  std::lock_guard lock(mutex);
  auto value=direction.exchange(0);
  if(!value||!allowed||!now.combat||!at.matches(now))return {};
  return value==1?"biped/skill/phantom_ascent_forward":"biped/skill/phantom_ascent_backward";
 }
};
}
