#pragma once
#include "arsenal.hpp"
#include "armor_damage.hpp"
#include <unordered_map>

namespace epic::stun {
using std::string_view;
// Reaction clips depend on the humanoid skeleton, independently of
// which victims can be grabbed by Blade Rush.
inline constexpr bool humanoid(string_view id){
 if(id.starts_with("minecraft:"))id.remove_prefix(10);
 return id=="zombie"||id=="zombie_villager"||id=="zombie_villager_v2"||id=="husk"||id=="drowned"||id=="skeleton"||
        id=="stray"||id=="wither_skeleton"||id=="piglin"||id=="piglin_brute"||id=="zombie_pigman"||
        id=="zombified_piglin"||id=="vindicator"||id=="pillager"||id=="evocation_illager"||id=="evoker"||id=="witch";
}
constexpr string_view plain(string_view id){
 if(id.starts_with("minecraft:"))id.remove_prefix(10);
 return id;
}
// Everything with a getHitAnimation in Java. A ravager returns none.
inline constexpr bool reacts(string_view id){
 auto n=plain(id);
 return humanoid(id)||n=="enderman"||n=="spider"||n=="cave_spider"||n=="vex"||n=="creeper";
}
inline constexpr bool fighter(string_view id){return reacts(id)||plain(id)=="ravager"||plain(id)=="iron_golem"||plain(id)=="hoglin"||plain(id)=="zoglin";}
// IronGolem.doHurtTarget and HoglinBase.throwTarget run after the hurt
// event. Adult hoglins use one point of ATTACK_KNOCKBACK. Vec3.yRot
// takes the sampled integer directly as radians, not degrees.
struct Toss {float x{},y{},z{};};
inline Toss heavyImpulse(bool golem,float resistance,float dx,float dz,int angle,float power,float lift){
 float remaining=std::max(0.f,1.f-resistance);
 if(golem)return {0,.4f*remaining,0};
 auto length=std::hypot(dx,dz);
 float scale=length<1.e-4f?0.f:remaining*(.2f+.5f*power)/length;
 float c=std::cos(float(angle)),s=std::sin(float(angle));
 return {scale*(dx*c+dz*s),.5f*remaining*lift,scale*(dz*c-dx*s)};
}
// Attribute baselines from the 1.21.1 entity builders and ArmorMaterials.
inline constexpr float resistanceFloor(string_view id,unsigned netherite){
 auto n=plain(id);
 float base=n=="iron_golem"?1.f:n=="ravager"?.75f:n=="hoglin"||n=="zoglin"?.6f:0.f;
 return std::min(1.f,base+.1f*std::min(netherite,4u));
}
// VanillaEntityEventHooks scales the impulse by weight first, then
// HurtableEntityPatch.knockBackEntity applies resistance once.
inline float impulse(float push,double weight,float resistance){
 if(!(push>0.f&&weight>0.)||!std::isfinite(weight)||!std::isfinite(push))return 0;
 return push*(40.f/float(weight))*(1.f-std::clamp(resistance,0.f,1.f));
}
// Attributes that initAttributes gives a species before equipment.
inline constexpr float baseArmor(string_view id){
 auto n=plain(id);
 return n=="enderman"||n=="piglin_brute"?8.f:n=="wither_skeleton"?6.f:n=="creeper"?1.f:0.f;
}
inline constexpr float baseImpact(string_view id){
 auto n=plain(id);
 return n=="ravager"||n=="iron_golem"?6.f:n=="hoglin"||n=="zoglin"?5.f:n=="piglin_brute"?3.f:n=="enderman"?1.8f:
        n=="zombie"||n=="piglin"||n=="vindicator"?1.f:.5f;
}
// Width times height of the source hitbox.
inline constexpr double bulk(string_view id){
 auto n=plain(id);
 return n=="iron_golem"?1.4*2.7:n=="hoglin"||n=="zoglin"?1.3964844*1.4:
        n=="ravager"?1.95*2.2:n=="wither_skeleton"?.7*2.4:n=="skeleton"||n=="stray"?.6*1.99:n=="enderman"?.6*2.9:
        n=="spider"?1.4*.9:n=="cave_spider"?.7*.5:n=="vex"?.4*.8:n=="creeper"?.6*1.7:.6*1.95;
}
// LivingEntityPatch.onJoinWorld reads both dimensions at standing
// scale. Equipment is added afterwards and keeps its full weight.
inline constexpr double bodyWeight(string_view id,bool baby){
 return bulk(id)*37.037*(baby?.25:1.);
}
enum class Kind { none, shortHit, longHit, hold, knockdown, neutralize };
struct Strike {Kind kind;float impact;};
// Clip for each species, and the ticks of a stagger with a fixed length.
struct Clip {string_view path;float link;unsigned ticks;};
// onAttackBlocked: a Vex is always neutralized. A Ravager can only
// enter groggy if its own stun timer is already running.
inline constexpr Clip onBlock(string_view id,bool stunned){
 auto n=plain(id);
 if(n=="vex")return {"vex/neutralized",.1f,28};
 if(n=="ravager"&&stunned)return {"ravager/groggy",.16f,60};
 return {};
}
inline constexpr Clip reaction(string_view id,Kind kind){
 auto n=plain(id);
 if(n=="ravager"||n=="iron_golem"||n=="hoglin"||n=="zoglin"||(kind==Kind::none&&n!="creeper"&&n!="vex"))return {};
 bool small=kind==Kind::shortHit||kind==Kind::hold,heavy=kind==Kind::knockdown||kind==Kind::neutralize;
 if(n=="enderman")return heavy?Clip{"enderman/neutralized",.18f,44}:small?Clip{"enderman/hit_short",.05f,0}:Clip{"enderman/hit_long",.08f,0};
 if(n=="spider"||n=="cave_spider")return heavy?Clip{"spider/neutralized",.08f,49}:Clip{"spider/hit",.08f,small?0u:5u};
 if(n=="vex")return {"vex/hit",.048f,small?0u:2u};
 if(n=="creeper")return kind==Kind::longHit?Clip{"creeper/hit_long",.08f,0}:Clip{"creeper/hit_short",.05f,small?0u:2u};
 if(kind==Kind::neutralize)return {"biped/interact/neutralized",.05f,0};
 if(kind==Kind::knockdown)return {"biped/combat/knockdown",.08f,0};
 return small?Clip{"biped/combat/hit_short",.05f,0}:Clip{"biped/combat/hit_long",.08f,0};
}
// ProjectilePatch reads the ranged attribute modifier directly on spawn.
// Arrows and thrown tridents do not add the melee base impact.
struct RangedHit {
 Strike strike;
 int negation;
};
inline constexpr std::optional<RangedHit> rangedHit(weapons::Family family){
 using F=weapons::Family;
 if(family==F::BOW||family==F::CROSSBOW)return RangedHit{{Kind::shortHit,.5f},0};
 if(family==F::TRIDENT)return RangedHit{{Kind::shortHit,1.3f},20};
 return {};
}
struct Reaction {
 Kind kind{};
 float time{},push{};
 bool heavy()const{return kind==Kind::longHit||kind==Kind::knockdown||kind==Kind::neutralize;}
 unsigned ticks()const{
  if(kind==Kind::none)return 0;
  // HitAnimation adds the variable transition to its two 50 ms poses.
  float duration=kind==Kind::shortHit?time+.1f:kind==Kind::longHit?.83f:kind==Kind::neutralize?2.05f:2.4133f;
  return unsigned(std::ceil(duration*20.f-1.e-5f));
 }
};
// HitAnimation.setLinkAnimation adds the variable part of SHORT to the
// transition. The animation that follows has its own length for each rig.
inline unsigned mobTicks(Clip clip,Reaction hit){
 if(clip.path.empty())return 0;
 if(clip.ticks)return clip.ticks;
 if(hit.kind!=Kind::shortHit)return hit.ticks();
 float length=clip.path=="spider/hit"?.1667f:clip.path=="enderman/hit_short"?.125f:.05f;
 return unsigned(std::ceil((hit.time+clip.link+length)*20.f-1.e-5f));
}
inline float armorValue(string_view item){
 if(item=="epicfight:stray_hat")return .2f;
 if(item=="epicfight:stray_robe")return .6f;
 if(item=="epicfight:stray_pants")return .4f;
 armor::Defense piece;
 if(!piece.add(item)||!piece.points)return 0;
 if(item=="minecraft:turtle_helmet")return .375f*piece.points;
 if(item.starts_with("minecraft:leather_"))return .25f*piece.points;
 if(item.starts_with("minecraft:golden_"))return .3f*piece.points;
 if(item.starts_with("minecraft:chainmail_"))return .4f*piece.points;
 if(item.starts_with("minecraft:iron_"))return .5f*piece.points;
 if(item.starts_with("minecraft:diamond_"))return .6f*piece.points;
 if(item.starts_with("minecraft:netherite_"))return item.ends_with("leggings")?4.5f:.75f*piece.points;
 return 0;
}
// 21.17.3.1 weapon capability bonuses in material order.
inline float impact(string_view item,bool shield,int knockback=0,float base=.5f){
 using F=weapons::Family;
 auto family=weapons::classify(item);
 auto name=item.substr(item.find(':')+1);
 auto tier=name.substr(0,name.find('_'));
 auto i=tier=="wooden"?0:tier=="stone"?1:tier=="golden"?2:tier=="iron"?3:
        tier=="diamond"?4:tier=="netherite"?5:-1;
 struct Row {F family;std::array<float,6> bonus;};
 static constexpr Row table[]={
  {F::AXE,{.7f,1,1.2f,1.3f,1.6f,1.9f}},
  {F::DAGGER,{.5f,.6f,.5f,.7f,.8f,.9f}},
  {F::GREATSWORD,{2.8f,3.2f,2.8f,3.6f,4,4.4f}},
  {F::HOE,{-.4f,-.3f,-.4f,-.2f,-.1f,-.1f}},
  {F::LONGSWORD,{1,1.5f,1,2,2.5f,3}},
  {F::PICKAXE,{.4f,.5f,.4f,.6f,.7f,1}},
  {F::SHOVEL,{.8f,1.2f,.8f,1.6f,2,2.4f}},
  {F::SPEAR,{1,1.3f,1,1.6f,1.9f,2.4f}},
  {F::SWORD,{.5f,.7f,.5f,.9f,1.1f,1.3f}},
  {F::TACHI,{1.1f,1.4f,1.7f,2,2.3f,2.6f}}
 };
 constexpr std::array<float,6> oneHand{1.5f,1.9f,1.5f,2.3f,2.6f,2.9f};
 float value=base;
 if(i>=0){
  for(auto& row:table)if(row.family==family)
   value+=family==F::SPEAR&&shield?oneHand[i]:row.bonus[i];
 }else if(item=="epicfight:glove")value+=.7f;
 else if(family==F::UCHIGATANA)value+=.6f;
 else if(item=="minecraft:mace")value+=3.5f;
 else if(family==F::TRIDENT)value+=1.3f;
 return value*(1+.12f*std::max(0,knockback));
}
inline Strike strike(unsigned clip,float base){
 using namespace arsenal;
 if(revelation(clip))return {Kind::neutralize,.5f};
 if(clip==edge)return {Kind::longHit,base*1.6f};
 if(tsunami(clip))return {Kind::knockdown,base};
 if(clip==guillotine)return {Kind::longHit,base*2};
 if(clip==spire)return {Kind::hold,4};
 if(clip==stab)return {Kind::hold,2};
 if(clip==cut)return {Kind::longHit,base};
 if(clip==heart||clip==flurry||draw(clip)||rushing(clip))return {Kind::hold,base};
 if(clip==spin)base*=1.4f;
 if(clip==dance||clip==spireFinish)base*=1.2f;
 if(clip==sharp)base*=.5f;
 if(grapple(clip))return {Kind::none,base};
 return {Kind::shortHit,base};
}
// EntityEvents' stun handler and HurtableEntityPatch.updateStunTime.
// KnockdownAnimation permits FINISHER hits without a fresh stagger.
constexpr bool finisher(string_view clip){
 return clip=="biped/combat/greatsword_dash"||clip=="biped/combat/spear_twohand_airslash"||
        clip=="biped/combat/greatsword_airslash"||clip=="iron_golem/attack2";
}
// KnockdownAnimation blocks an entity source except for explosions,
// magic, bypass damage and a tagged finisher. A block consumes a strike.
template<class Cause>
constexpr bool blocksProne(Cause cause,bool attacker,bool finisherHit){
 if(!attacker||finisherHit)return false;
 switch(cause){
 case Cause::EntityExplosion:case Cause::BlockExplosion:case Cause::Fireworks:
 case Cause::Magic:case Cause::Void:case Cause::Override:return false;
 default:return true;
 }
}
struct State {
 float armor{},reduction{};
 bool falling{};
 unsigned remaining{};
 bool heavy{},moveBlocked{},knocked{};
 bool down()const{return remaining&&knocked;}
 // PlayerPatch selects hit_on_mount before considering the incoming stun type.
 void mountedRecoil(){
  if(!remaining)return;
  remaining=12;
  knocked=false;
  heavy=false;
 }
 float baseline()const{return armor/(armor+7.5f);}
 void equip(float value){
  value=std::max(0.f,value);
  if(value!=armor){falling=value<armor;armor=value;}
 }
 void tick(){
  if(remaining)--remaining;
  if(falling){
   reduction-=.1f*(1.1f-reduction*reduction)*(1.f-baseline());
   if(reduction<0){reduction=0;falling=false;}
  }else if(reduction<baseline())reduction=std::min(baseline(),reduction+.02f*(1.1f-reduction*reduction));
 }
 Reaction apply(Strike hit,float resistance=0.f,bool immune=false,float shield=0.f){
  Reaction out;
  resistance=std::clamp(resistance,0.f,1.f);
  float strength=hit.impact;
  if(!std::isfinite(strength)||strength<0)return {};
  if(hit.kind==Kind::neutralize)out={Kind::neutralize,0.f,0.f};
  else if(hit.kind==Kind::hold)out={Kind::shortHit,strength*.25f,0.f};
  else if(hit.kind==Kind::knockdown)out={immune?Kind::none:Kind::knockdown,2.f,std::min(strength*.05f,5.f)};
  else if(shield<=strength){
   if(hit.kind==Kind::longHit)out={immune?Kind::none:Kind::longHit,.83f,std::min(strength*.05f,5.f)};
   if(!immune&&hit.kind==Kind::shortHit){
    auto time=(.25f+strength*.1f)*(1.f-reduction);
    if(time>=.075f){
     out=time>=.83f?Reaction{Kind::longHit,.83f,strength*.05f}:Reaction{Kind::shortHit,time-.1f,time};
     out.time*=1.f-resistance;
     out.push=std::min(out.push,2.f);
    }
   }
  }
  falling=true;
  if(out.kind!=Kind::none){
   reduction=std::min(1.f,reduction+std::max((1.f-reduction)*.8f,.5f));
   remaining=out.ticks();heavy=out.heavy();moveBlocked=false;knocked=out.kind==Kind::knockdown;
  }
  return out;
 }
};
// Innate stun armour slows decay from spawn. HurtableEntityPatch's
// recovery target starts at zero until the first equipment change.
struct MobState:State {
 bool observed{},configured{};
 // EndermanPatch.preTickServer applies the effect once on entry. A
 // persistent low health value must not renew it every tick.
 unsigned immunity{};
 bool endermanRage(bool active,int age,float health,float maximum,bool noAi){
  bool low=maximum>0.f&&health/maximum<.33f;
  if(!low){immunity=0;return false;}
  if(active)return true;
  if(age<=5)return false;
  remaining=0;
  knocked=heavy=moveBlocked=false;
  immunity=noAi?0u:120000u;
  return true;
 }
 void observe(float innate,float worn,bool equipped){
  observed=true;
  if(equipped||worn>0)configured=true;
  equip(innate+worn);
 }
 void advance(){
  if(immunity)--immunity;
  if(configured||falling)tick();
  else if(remaining)--remaining;
 }
 struct Response {Reaction result;Clip clip;unsigned ticks;};
 Response receive(string_view name,Strike strike,float resistance=0){
  // Even when getHitAnimation returns null the impact updates reduction
  // and velocity. Do not cancel a previous action (e.g. Ravager groggy).
  State next=*this;
  auto hit=next.apply(strike,resistance,immunity>0);
  reduction=next.reduction;
  falling=next.falling;
  auto clip=reaction(name,hit.kind);
  auto ticks=mobTicks(clip,hit);
  if(ticks){
   remaining=ticks;
   knocked=humanoid(name)&&hit.kind==Kind::knockdown;
   heavy=hit.heavy();
   moveBlocked=false;
  }
  return {hit,clip,ticks};
 }
};
}
