#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace epic::attacklens {
struct View {
 std::uint64_t actor{};
 int tick{};
 unsigned generation{};
 float last{},current{},alpha{},degrees{},option{};
 // Speed without the single EF attack modifier, in normal walking units.
 float movement{};
 bool locked{},eligible{},flying{};
};
struct Lens {
 std::uint64_t actor{};
 unsigned generation{};
 int tick{-1};
 float last{},current{},gain{},movement{},oldError{},error{};
 bool flying{},locked{};
 bool active()const{return error>0||oldError>0;}
 static bool matches(float a,float b){return std::abs(a-b)<.0001f;}
 // With a slow or occluded display, a render may miss one or two client
 // ticks. Replay just those missing halvings if the movement amount was
 // stable and the resulting endpoint agrees with Bedrock's observation.
 float priorError(View const& v)const{
  int missed=tick<0?0:v.tick-tick-1;
  if(missed>0&&missed<=2&&gain>0&&matches(movement,v.movement)&&(locked||v.locked||active())){
   float delta=gain*v.movement;
   unsigned choices=(locked||v.locked)?1u<<missed:1u;
   for(unsigned mask=0;mask<choices;++mask){
    float raw=current,missing=error;
    for(int i=0;i<missed;++i){
     bool stopped=(mask&(1u<<i))!=0;
     raw=.5f*(raw+.5f+(stopped?0.f:delta));
     missing=.5f*(missing+(stopped?delta:0.f));
    }
    if(matches(raw,v.last))return missing;
   }
  }
  return tick>=0&&matches(current,v.last)?error:0.f;
 }
 // Bedrock smooths the movement lens by one half each tick. Read its
 // target from adjacent values. Remove only the delta due to EF's zero
 // speed modifier and let that delta decay through native recovery.
 // Neither the renderer, the player, nor either attribute is modified.
 float apply(View const& v){
  if(!v.actor||v.tick<0||!v.eligible||!(v.alpha>=0&&v.alpha<=1)||
     !(v.movement>.05f&&v.movement<3.f)||!(v.last>.30f&&v.last<2.f)||
     !(v.current>.30f&&v.current<2.f)||!(v.option>=1&&v.option<=179)||
     !(v.degrees>0&&v.degrees<179)){
   *this={};return v.degrees;
  }
  auto target=2*v.current-v.last;
  auto raw=std::lerp(v.last,v.current,v.alpha);
  // An independent replacement lens, spectator, fixed or zoom view owns
  // its result. Do not reinterpret another provider's camera as movement.
  if(std::abs(v.degrees-v.option*raw)>.12f){*this={};return v.degrees;}
  if(actor!=v.actor||generation!=v.generation||v.tick<tick||std::int64_t(v.tick)-tick>3||v.flying!=flying){
   *this={};actor=v.actor;generation=v.generation;flying=v.flying;
  }
  bool changed=last!=v.last||current!=v.current;
  if(changed){
   oldError=priorError(v);
   bool stopped=matches(target,.5f)&&(v.locked||locked);
   if(stopped&&gain>0)error=.5f*(oldError+gain*v.movement);
   else{
    // A new sprint, weight change, or normal camera movement remains
    // native. Only remove the lingering half-life of our previous lock.
    error=.5f*oldError;
    if(error<.00005f)error=0;
    if(!v.locked&&!locked&&target>.61f&&target<1.7f){
     auto measured=(target-.5f)/v.movement;
     gain=measured>=.39f&&measured<=.71f?measured:0;
    }
   }
   last=v.last;current=v.current;
  }
  tick=v.tick;locked=v.locked;movement=v.movement;
  if(!active())return v.degrees;
  auto corrected=v.degrees+v.option*std::lerp(oldError,error,v.alpha);
  return corrected>0&&corrected<179?corrected:v.degrees;
 }
};
}
