#pragma once
#include <algorithm>
#include <array>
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
}
