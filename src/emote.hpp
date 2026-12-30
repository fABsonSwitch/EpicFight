#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <numbers>
#include <string_view>

namespace epic::emote {
// NeoForge 21.17.3.1 PlayerEmoteSlots, Animations and StaticAnimation.
// Duration includes the link, rounded up to a host tick. Hopak repeats.
struct Clip {std::string_view path;char const* title;unsigned ticks;float link;};
inline constexpr std::array<Clip,6> clips{{
 {"biped/emote/frustrated","Frustrated",30,.10f},
 {"biped/emote/hopak","Hopak",0,.20f},
 {"biped/emote/laugh","Laugh",45,.10f},
 {"biped/emote/salute","Salute",27,.15f},
 {"biped/emote/slit_throat","Slit Throat",39,.15f},
 {"biped/emote/wave_hand","Wave Hand",23,.15f}
}};
constexpr int count=int(clips.size());
constexpr bool valid(int index){return index>=0&&index<count;}
inline int sector(int x,int y){
 if(double(x)*x+double(y)*y<64)return -1;
 auto angle=std::atan2(double(x),-double(y));
 return (count+int(std::round(angle*count/(2.*std::numbers::pi))))%count;
}
struct Playback {
 int index=-1;
 unsigned remaining{};
 bool active()const{return valid(index);}
 std::string_view advance(bool allowed,int selection){
  if(!allowed){*this={};return {};}
  if(valid(selection)){
   index=selection;
   remaining=clips[index].ticks;
  }else if(remaining&&!--remaining)index=-1;
  return active()?clips[index].path:std::string_view{};
 }
};

// The local host advances the clip under previewMutex. The render and
// input threads only need the actor that currently owns the body.
class BodyPlayback {
 Playback clip;
 unsigned release{};
 std::atomic<std::uint64_t> owner{};
public:
 bool active()const{return clip.active();}
 bool owns(std::uint64_t actor)const noexcept{
  auto id=owner.load(std::memory_order_relaxed);
  return id&&(!actor||actor==id);
 }
 void clear(){
  clip={};
  release=0;
  owner.store(0,std::memory_order_relaxed);
 }
 std::string_view advance(bool allowed,int selection,std::uint64_t actor){
  if(!actor){clear();return {};}
  auto id=owner.load(std::memory_order_relaxed);
  if(id&&actor!=id)clear();
  auto path=clip.advance(allowed,selection);
  if(!path.empty()){
   // The animation controller blends back to its default over 0.15 s.
   release=3;
   if(id!=actor)owner.store(actor,std::memory_order_relaxed);
  }else if(release)--release;
  else if(id)owner.store(0,std::memory_order_relaxed);
  return path;
 }
};
}
