#pragma once
#include "weapons.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

namespace epic::skills {
using std::string_view;
enum class Slot { dodge,guard,passive1,passive2,passive3,passive4,passive5,passive6,passive7,passive8,
                  passive9,passive10,passive11,passive12,passive13,passive14,passive15,passive16,mover,identity,count };
inline constexpr std::array passives{Slot::passive1,Slot::passive2,Slot::passive3};
enum class Id { none,roll,step,guard,swordmaster,berserker,stamina_pillager,technician,parrying,impact_guard,phantom_ascent,demolition_leap,hypervitality,forbidden_strength,adrenaline_fiend,bonebreaker,vengeance,adaptive_skin,catharsis,emergency_escape,death_harvest,endurance,revelation,meteor_slam };
constexpr bool passive(Slot slot){return slot>=Slot::passive1&&slot<=Slot::passive16;}
constexpr unsigned number(Slot slot){return 1+unsigned(slot)-unsigned(Slot::passive1);}
constexpr Slot passiveSlot(string_view index){
 if(index.empty()||index.size()>2||index.front()=='0')return Slot::count;
 unsigned n=0;
 for(char c:index){
  if(c<'0'||c>'9')return Slot::count;
  n=n*10+unsigned(c-'0');
 }
 return n<=16?Slot(unsigned(Slot::passive1)+n-1):Slot::count;
}
constexpr Slot slotNamed(string_view name){
 if(name=="dodge")return Slot::dodge;
 if(name=="guard")return Slot::guard;
 if(name=="identity")return Slot::identity;
 if(name=="mover")return Slot::mover;
 return name.starts_with("passive")?passiveSlot(name.substr(7)):Slot::count;
}
constexpr unsigned bit(Id id){return 1u<<unsigned(id);}
struct Bonuses{
 unsigned mask{};
 constexpr bool has(Id id)const{return mask&bit(id);}
 constexpr double maximum()const{return 15.+2*has(Id::swordmaster)+6*has(Id::berserker)+3*has(Id::stamina_pillager)+2*has(Id::hypervitality)+4*has(Id::endurance);}
 constexpr float health()const{return 4.f*(has(Id::hypervitality)+has(Id::forbidden_strength))+3*has(Id::vengeance)+6*has(Id::adaptive_skin)+2*has(Id::endurance);}
 constexpr float attribute()const{return (has(Id::stamina_pillager)?1.1f:1.f)*(has(Id::forbidden_strength)?1.05f:1.f)*(has(Id::adrenaline_fiend)?1.075f:1.f)*(has(Id::vengeance)?1.075f:1.f)*(has(Id::catharsis)?1.1f:1.f)*(has(Id::death_harvest)?1.15f:1.f);}
 constexpr double regen()const{return 1.+.2*has(Id::swordmaster)+.4*has(Id::technician)+.15*has(Id::catharsis)+.3*has(Id::emergency_escape);}
 constexpr double onKill(double current)const{
  return has(Id::stamina_pillager)?std::clamp((maximum()-current)*.3,0.,2.):0.;
 }
 float missing(float hp,float max)const{
  if(!has(Id::berserker)||!(max>0.f)||!std::isfinite(hp)||!std::isfinite(max))return 0;
  return std::floor(std::clamp((max-hp)/max,0.f,1.f)*100.f)*.01f;
 }
 float damage(float hp,float max)const{return 1.f+.3f*missing(hp,max);}
 double speed(weapons::Family family,double base,float hp,float max)const{
  if(has(Id::adrenaline_fiend))base*=1.1;
  if(has(Id::bonebreaker))base*=1.15;
  if(has(Id::swordmaster)&&weapons::swordmasterWeapon(family))base*=1.3;
  return has(Id::berserker)?std::min(5.,base*(1.+.5*missing(hp,max))):base;
 }
};
// Forbidden Strength spends only the shortfall. The Java HEALTH
// predicate requires strictly more health than the requested cost.
struct Cost{
 double stamina{},health{};
 bool allowed{};
};
inline Cost price(double amount,double stamina,double health,Bonuses traits){
 if(!(amount>0)||!(stamina>=0)||!std::isfinite(amount)||!std::isfinite(stamina))return {};
 if(amount<=stamina)return {amount,0,true};
 auto gap=amount-stamina;
 if(traits.has(Id::forbidden_strength)&&health>gap&&std::isfinite(health))
  return {stamina,gap,true};
 return {};
}
struct Vitality{
 unsigned remaining{};
 bool active{},equipped{};
 void tick(Bonuses traits,bool sustained){
  if(!traits.has(Id::hypervitality)){*this={};return;}
  if(!equipped){remaining=120;equipped=true;return;}
  if(active&&sustained)return;
  active=false;
  if(remaining)--remaining;
 }
 Cost offer(double capacity,double stamina,double hp,Bonuses traits)const{
  if(!equipped||remaining||active||!traits.has(Id::hypervitality))return {};
  return price(.1*capacity,stamina,hp,traits);
 }
 void used(double capacity,bool sustain){
  // HyperVitalitySkill sets maxResource in seconds. Skill.updateContainer
  // adds 0.05f until it reaches that value (81 ticks for Relentless Combo).
  const float target=float(capacity)*.2f;
  remaining=0;
  for(float resource=0;resource<target;resource+=.05f)++remaining;
  active=sustain;
 }
};
enum class Exposure { none,melee,projectile,fire,magic,explosion };
struct AdaptiveSkin{
 Exposure type{};
 unsigned stacks{},age{};
 enum class Cue { silent,increase,decrease };
 void tick(){if(stacks&&++age>300)*this={};}
 float scale(Exposure incoming)const{
  return type==incoming?1.f-.15f*stacks:1.f;
 }
 Cue hit(Exposure incoming){
  if(incoming==Exposure::none)return Cue::silent;
  if(type==incoming){
   age=0;
   if(stacks>=3)return Cue::silent;
   ++stacks;return Cue::increase;
  }
  // A different protectable source erodes the old stack first. Only
  // the final layer changes type, and eroding it does not refresh age.
  if(stacks>1){--stacks;return Cue::decrease;}
  auto prior=stacks;
  type=incoming;age=0;stacks=1;
  return prior?Cue::decrease:Cue::increase;
 }
};
// RevelationSkill retains the activation window across a target
// change, but SetTargetEvent always clears the unfinished stack.
struct Revelation{
 enum class Defense{block,parry,dodge};
 std::uint64_t focus{};
 unsigned stacks{},active{};
 static constexpr unsigned threshold(string_view type){
  if(type=="epicfight:wither_skeleton_minion")return 10;
  if(!type.starts_with("minecraft:"))return 20;
  type.remove_prefix(10);
  if(type=="enderman"||type=="iron_golem"||type=="player")return 30;
  for(auto name:{"cave_spider","drowned","husk","piglin","zombie_pigman","zombified_piglin","pillager",
                 "skeleton","spider","stray","vindicator","zombie","zombie_villager","zombie_villager_v2"})
   if(name==type)return 10;
  return 20;
 }
 void select(std::uint64_t id){
  if(id!=focus){focus=id;stacks=0;}
 }
 void tick(std::uint64_t id){
  select(id);
  if(active)--active;
 }
 unsigned needed(string_view type)const{
  auto goal=threshold(type);
  return active||stacks>=goal?0:goal-stacks;
 }
 bool defend(std::uint64_t attacker,string_view type,Defense action){
  if(!focus||attacker!=focus)return false;
  stacks+=action==Defense::block?3:action==Defense::parry?6:8;
  if(stacks>=threshold(type)){stacks=0;if(!active)active=20;}
  return true;
 }
};
struct Endurance{
 unsigned remaining{},duration{};
 float shield{},maximum{};
 bool equipped{};
 void tick(Bonuses traits){
  if(!traits.has(Id::endurance)){*this={};return;}
  if(!equipped){remaining=240;equipped=true;return;}
  if(remaining)--remaining;
  if(duration&&!--duration)shield=maximum=0;
 }
 template<class Pay> bool trigger(bool winding,double stamina,Pay pay){
  if(!equipped||!winding||remaining||duration||!std::isfinite(stamina))return false;
  // EnduranceSkill spends COOLDOWN before the separate STAMINA event.
  // Forbidden Strength can pay the shortfall, but cannot refund the stack.
  remaining=240;
  float cost=std::max(1.5f,.3f*float(stamina));
  if(!pay(cost))return false;
  shield=maximum=cost;duration=160;
  return true;
 }
 float absorb(float impact){
  float prior=shield;
  shield=std::max(0.f,shield-impact);
  return prior;
 }
};
struct Escape{
 unsigned remaining{};
 bool equipped{};
 void tick(Bonuses traits){
  if(!traits.has(Id::emergency_escape)){*this={};return;}
  if(!equipped){remaining=100;equipped=true;return;}
  if(remaining)--remaining;
 }
 bool ready()const{return equipped&&!remaining;}
 bool cancel(weapons::Family weapon)const{
  using enum weapons::Family;
  return equipped&&(weapon==SWORD||weapon==DAGGER||weapon==FIST||weapon==UCHIGATANA);
 }
 bool free(bool quick,double stamina)const{return ready()&&stamina<(quick?3.:4.);}
 void spend(){remaining=100;}
};
struct Adrenaline{
 unsigned remaining{};
 void tick(){if(remaining)--remaining;}
 bool kill(Bonuses traits,double current,unsigned& elapsed){
  // AdrenalineFiendSkill checks the raw wait even if a regeneration
  // bonus already permits recovery before the last tick.
  if(!traits.has(Id::adrenaline_fiend)||current>=traits.maximum()||elapsed>=30)return false;
  remaining=elapsed=30;
  return true;
 }
};
// AttackPhaseEndEvent changes Bonebreaker targets only when the old
// target is absent from the entire set of successful hits in this phase.
struct Bonebreaker{
 std::uint64_t target{},serial{},first{},prior{};
 unsigned stacks{},phase{},priorStacks{};
 bool seen{};
 void begin(std::uint64_t attack,unsigned part){
  if(serial==attack&&part==phase)return;
  serial=attack;phase=part;first=0;seen=false;
  prior=target;priorStacks=stacks;
 }
 float scale(std::uint64_t victim)const{return prior&&victim==prior?1.f+.1f*priorStacks:1.f;}
 void hit(std::uint64_t victim){
  if(!first)first=victim;
  if(victim==prior){seen=true;target=victim;stacks=std::min(8u,priorStacks+1);}
  else if(!seen){target=first;stacks=1;}
 }
};
struct Vengeance{
 std::uint64_t mark{};
 unsigned age{},remaining{};
 void hurt(std::uint64_t enemy){
  if(enemy&&(!mark||enemy==mark||age>=80)){mark=enemy;age=0;}
 }
 void tick(){
  if(mark&&++age>=160)mark=0;
  if(remaining)--remaining;
 }
 float scale(std::uint64_t victim)const{
  if(mark&&victim==mark)return 1.3f;
  return 1.f+.3f*remaining/200.f;
 }
 bool killed(std::uint64_t victim){
  if(!mark||mark!=victim||remaining)return false;
  mark=0;remaining=200;return true;
 }
};
struct Entry{
 Id id;
 Slot slot;
 string_view name,title,book,summary;
};
inline constexpr std::array entries{
 Entry{Id::roll,Slot::dodge,"roll","Roll","epicfight:skillbook_roll","Roll in the direction of movement. Costs 4 stamina before weight adjustments."},
 Entry{Id::step,Slot::dodge,"step","Step","epicfight:skillbook_step","Dodge a short distance without resetting your combo. Costs 3 stamina before weight adjustments."},
 Entry{Id::guard,Slot::guard,"guard","Guard","epicfight:skillbook_guard","Block a frontal melee attack with a compatible weapon. Repeated blocks cost more stamina."},
 Entry{Id::swordmaster,Slot::passive1,"swordmaster","Swordmaster","epicfight:skillbook_swordmaster","Swords, longswords, tachi and uchigatana attack 30% faster. Adds 2 stamina and 20% stamina regeneration."},
 Entry{Id::berserker,Slot::passive1,"berserker","Berserker","epicfight:skillbook_berserker","Adds 6 stamina. Missing health increases attack speed by up to 50% and damage by up to 30%."},
 Entry{Id::stamina_pillager,Slot::passive1,"stamina_pillager","Stamina Pillager","epicfight:skillbook_stamina_pillager","Kills restore 30% of missing stamina, up to 2. Adds 3 stamina and 10% attack damage."},
 Entry{Id::technician,Slot::passive1,"technician","Technician","epicfight:skillbook_technician","Dodging an incoming hit refunds the dodge cost. Adds 40% stamina regeneration."},
 Entry{Id::parrying,Slot::guard,"parrying","Parrying","epicfight:skillbook_parrying","Time a sword, longsword, tachi or uchigatana guard to parry a hit in the first 8 ticks."},
 Entry{Id::impact_guard,Slot::guard,"impact_guard","Impact Guard","epicfight:skillbook_impact_guard","Guard with a greatsword, longsword, tachi or two-handed spear to reduce the cost of blocking and absorb most projectile damage."},
 Entry{Id::phantom_ascent,Slot::mover,"phantom_ascent","Phantom Ascent","epicfight:skillbook_phantom_ascent","Jump again in midair. Movement keys steer the extra jump. Prevents light fall damage."},
 Entry{Id::demolition_leap,Slot::mover,"demolition_leap","Demolition Leap","epicfight:skillbook_demolition_leap","Hold the mover key to charge. Look up for height or forward for distance. Release to leap. Halves damage on landing."},
 Entry{Id::hypervitality,Slot::passive1,"hypervitality","Hyper Vitality","epicfight:skillbook_hypervitality","Spend stamina to use an uncharged weapon skill. Costs 10% of the skill's charge requirement. Adds 4 health and 2 stamina."},
 Entry{Id::forbidden_strength,Slot::passive1,"forbidden_strength","Forbidden Strength","epicfight:skillbook_forbidden_strength","When stamina runs out, spend health to cover the difference. Adds 4 health and 5% attack damage."},
 Entry{Id::adrenaline_fiend,Slot::passive1,"adrenaline_fiend","Adrenaline Fiend","epicfight:skillbook_adrenaline_fiend","A kill ends your stamina regeneration delay. Adds 10% attack speed and 7.5% attack damage."},
 Entry{Id::bonebreaker,Slot::passive1,"bonebreaker","Bonebreaker","epicfight:skillbook_bonebreaker","Repeated hits against one enemy add 10% damage per stack, up to eight. Adds 15% attack speed."},
 Entry{Id::vengeance,Slot::passive1,"vengeance","Vengeance","epicfight:skillbook_vengeance","Deal 30% more damage against the enemy that hurt you. Kill the marked enemy for a fading ten-second bonus. Adds 3 health and 7.5% attack damage."},
 Entry{Id::adaptive_skin,Slot::passive1,"adaptive_skin","Adaptive Skin","epicfight:skillbook_adaptive_skin","Repeated hits of the same type deal 15% less damage per layer, up to 45%. Adds 6 health."},
 Entry{Id::catharsis,Slot::passive1,"catharsis","Catharsis","epicfight:skillbook_catharsis","Evade an incoming hit to charge your weapon skill. Adds 10% attack damage and 15% stamina regeneration."},
 Entry{Id::emergency_escape,Slot::passive1,"emergency_escape","Emergency Escape","epicfight:skillbook_emergency_escape","Dodge during attacks with fists, swords, daggers or uchigatana. Dodge without enough stamina once every 5 seconds. Adds 30% stamina regeneration."},
 Entry{Id::death_harvest,Slot::passive1,"death_harvest","Death Harvest","epicfight:skillbook_death_harvest","Kills with a weapon skill release an orb that charges the weapon you hold when it returns. Adds 15% attack damage."},
 Entry{Id::endurance,Slot::passive1,"endurance","Endurance","epicfight:skillbook_endurance","When struck during windup, spend 30% of your stamina (at least 1.5) on a stagger shield. Adds 2 health and 4 stamina."},
 Entry{Id::revelation,Slot::identity,"revelation","Revelation","epicfight:skillbook_revelation","Block, parry or dodge attacks from your target. When Revelation lights up, use your weapon skill within one second to counter."},
 Entry{Id::meteor_slam,Slot::identity,"meteor_slam","Meteor Slam","epicfight:skillbook_meteor_slam","Attack in midair while looking down at a block more than six blocks away. Use a greatsword, spear, tachi or longsword. Stamina absorbs landing damage."}
};
inline constexpr auto cooldown=6000ull;
constexpr Entry const* lookup(Id id){
 for(auto& e:entries)if(e.id==id)return &e;
 return nullptr;
}
constexpr Id fromBook(string_view name){
 for(auto& e:entries)if(name==e.book)return e.id;
 return Id::none;
}
constexpr Entry const* skillNamed(string_view name,Slot slot){
 if(name.starts_with("epicfight:"))name.remove_prefix(10);
 for(auto& e:entries)if(name==e.name&&(e.slot==slot||(passive(slot)&&passive(e.slot))))return &e;
 return nullptr;
}
inline std::string learned(Entry const& e){return "epicfight.learned."+std::string(e.name);}
struct Selection {Id id{};std::uint64_t until{};std::string tag;};
struct Loadout{
 std::array<Selection,std::size_t(Slot::count)> slots{};
 std::array<bool,entries.size()+1> known{};
 auto const& get(Slot slot)const{return slots[std::size_t(slot)];}
 bool knows(Id id)const{return lookup(id)&&known[std::size_t(id)];}
 void read(string_view tag){
  for(auto& e:entries){
   if(tag==learned(e)){known[std::size_t(e.id)]=true;break;}
   auto prefix="epicfight.equipped."+std::string(e.name)+".";
   if(!tag.starts_with(prefix))continue;
   auto target=e.slot;
   if(passive(target)){
    auto suffix=tag.substr(prefix.size());
    auto separator=suffix.find('.');
    if(separator==string_view::npos)return;
    target=passiveSlot(suffix.substr(0,separator));
    if(target==Slot::count)return;
    prefix.append(suffix.substr(0,separator+1));
   }
   std::uint64_t end{};
   auto last=tag.data()+tag.size();
   auto parsed=std::from_chars(tag.data()+prefix.size(),last,end);
   if(parsed.ec==std::errc{}&&parsed.ptr==last){
    auto& slot=slots[std::size_t(target)];
    if(slot.id==Id::none||end>slot.until)slot={e.id,end,std::string(tag)};
   }
   break;
  }
 }
 Id equipped(Slot slot)const{
  auto id=get(slot).id;
  return knows(id)?id:Id::none;
 }
 Bonuses bonuses()const{
  Bonuses out;
  for(unsigned i=unsigned(Slot::passive1);i<=unsigned(Slot::passive16);++i)
   if(auto id=equipped(Slot(i));id!=Id::none)out.mask|=bit(id);
  return out;
 }
 // SkillBookScreen checks the currently equipped prerequisite. A real
 // book can replace a locked skill even if it was previously learned.
 bool needsGuard(Id id)const{
  return (id==Id::parrying||id==Id::impact_guard)&&equipped(Slot::guard)!=Id::guard;
 }
 bool allowed(Id id,std::uint64_t now,bool creative,Id book,Slot target=Slot::count)const{
  auto* e=lookup(id);
  if(!e)return false;
  if(target==Slot::count)target=e->slot;
  if(target!=e->slot&&!(passive(target)&&passive(e->slot)))return false;
  if(id==equipped(target)||(passive(target)&&bonuses().has(id)))return false;
  if(book!=Id::none)return book==id&&!needsGuard(id);
  return creative||(knows(id)&&now>=get(target).until);
 }
 static std::string choice(Entry const& e,Slot target=Slot::count){
  if(target==Slot::count)target=e.slot;
  auto index=passive(target)?std::to_string(number(target))+".":"";
  return "epicfight.equipped."+std::string(e.name)+"."+index+"0";
 }
};
// PlayerSkills.copyFrom carries locks through respawn, but write/read
// only carry the selected skills. Ignore old saved deadlines after login.
struct SlotLocks{
 // A slot-only command removes the client copy until the next sync.
 unsigned hidden{};
 struct Lock{Id skill{};std::uint64_t until{};};
 std::array<Lock,std::size_t(Slot::count)> locks{};
 void replace(Slot slot,Id skill,std::uint64_t now){
  hidden&=~bit(skill);
  locks[std::size_t(slot)]={skill,now+cooldown};
 }
 void apply(Loadout& state)const{
  for(std::size_t i=0;i<locks.size();++i){
   auto& selected=state.slots[i];
   selected.until=selected.id==locks[i].skill?locks[i].until:0;
  }
 }
};
// One ordinary roll per credited mob death. The last entry alone can
// have fractional weight in the 21.17.3.1 entity tables.
inline constexpr float bookChance=.025f;
struct MobBooks {
 string_view table;
 std::array<Id,7> entries;
 float lastWeight=1.f;
 constexpr Id select(float pick)const{
  if(!(pick>=0&&pick<1))return Id::none;
  std::size_t n=0;
  while(n<entries.size()&&entries[n]!=Id::none)++n;
  if(!n)return Id::none;
  auto index=std::size_t(pick*(float(n-1)+lastWeight));
  return entries[std::min(index,n-1)];
 }
};
// Bedrock extension. Use the seven common books for mobs without a
// registered Java pool. Never infer a Java type from a custom suffix.
inline constexpr std::array commonBooks{Id::berserker,Id::stamina_pillager,Id::technician,
 Id::swordmaster,Id::guard,Id::step,Id::roll};
inline constexpr MobBooks customMobBooks{"custom_mobs",commonBooks};
inline constexpr MobBooks otherMobBooks{"other_mobs",commonBooks};
constexpr MobBooks mobBooks(string_view type){
 using enum Id;
 if(type.empty()||type.starts_with(':')||type.ends_with(':'))return {};
 if(!type.starts_with("minecraft:"))return type.find(':')==type.npos?MobBooks{}:customMobBooks;
 type.remove_prefix(10);
 if(type=="player"||type=="armor_stand"||type=="npc"||type=="wither")return {};
 if(type=="zombie"||type=="husk"||type=="drowned")
  return {"zombie",{berserker,stamina_pillager,roll,step,guard,endurance},.5f};
 if(type=="skeleton"||type=="stray")
  return {"skeleton",{swordmaster,technician,roll,step,guard,emergency_escape},.5f};
 if(type=="spider"||type=="cave_spider")return {"spider",{roll,step,guard}};
 if(type=="creeper")return {"creeper",{hypervitality,impact_guard}};
 if(type=="enderman")return {"enderman",{hypervitality,forbidden_strength,endurance,emergency_escape,parrying,impact_guard}};
 if(type=="vindicator")return {"vindicator",{hypervitality,berserker,guard,step,roll}};
 if(type=="pillager")return {"pillager",{hypervitality,stamina_pillager,guard,step,roll}};
 if(type=="witch")return {"witch",{forbidden_strength,berserker}};
 if(type=="evocation_illager"||type=="evoker")return {"evoker",{parrying,impact_guard}};
 if(type=="piglin")return {"piglin",{swordmaster,stamina_pillager,guard,step,roll}};
 if(type=="piglin_brute")return {"piglin_brute",{hypervitality,parrying,endurance,impact_guard}};
 if(type=="zombie_pigman"||type=="zombified_piglin")return {"zombified_piglin",{berserker,stamina_pillager,guard,step,roll}};
 if(type=="wither_skeleton")return {"wither_skeleton",{swordmaster,stamina_pillager,guard,step,roll,death_harvest},.75f};
 return otherMobBooks;
}
constexpr Id rareDrop(string_view actor,float chance,float pick){
 if(actor=="minecraft:wither")return Id::death_harvest;
 if((actor=="minecraft:evocation_illager"||actor=="minecraft:evoker")&&chance>=0&&chance<.1f)
  return pick<.5f?Id::death_harvest:Id::emergency_escape;
 return Id::none;
}
constexpr Id drop(string_view actor,float chance,float pick){
 return chance>=0&&chance<bookChance?mobBooks(actor).select(pick):Id::none;
}
}
