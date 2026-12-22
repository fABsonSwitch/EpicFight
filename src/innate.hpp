#pragma once
#include <algorithm>
#include <cmath>

namespace epic::innate {
enum class Action {none,attack,skill};

// ControlEngine counts held updates from zero. A release is a basic
// attack only until the long press has already claimed the gesture.
struct Gesture {
 unsigned ticks{};
 bool pending{};
 Action update(bool press,bool held,unsigned threshold=2){
  if(press&&!pending){pending=true;ticks=0;}
  if(!pending)return Action::none;
  if(!held){pending=false;return Action::attack;}
  if(ticks++>threshold){pending=false;return Action::skill;}
  return Action::none;
 }
};

struct Liechtenauer {
 static constexpr unsigned duration=240,refund=60;
 static constexpr double capacity=40.;
 double charge{};
 unsigned remaining{},ready{};
 bool active()const{return remaining!=0;}
 void tick(){
  if(remaining)--remaining;
  if(ready)--ready;
 }
 void cancel(){remaining=ready=0;}
 bool trigger(bool creative){
  if(active()){cancel();return true;}
  if(!creative&&charge<capacity)return false;
  if(!creative)charge=0.;
  remaining=duration;
  ready=6;
  return true;
 }
 void contact(double damage,double healthBefore,bool lethal){
  if(!(damage>0.)||!(healthBefore>0.)||!std::isfinite(damage)||!std::isfinite(healthBefore))return;
  if(!active())charge=std::min(capacity,charge+damage);
  else if(lethal&&damage>healthBefore)remaining=std::min(duration,remaining+refund);
 }
};
}
