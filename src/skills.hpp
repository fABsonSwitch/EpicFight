#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

namespace epic::skills {
using std::string_view;
enum class Slot { dodge,guard };
enum class Id { none,roll,step,guard };
struct Entry{
 Id id;
 Slot slot;
 string_view name,title,book,summary;
};
inline constexpr std::array entries{
 Entry{Id::roll,Slot::dodge,"roll","Roll","epicfight:skillbook_roll","Roll in the direction of movement. Costs 4 stamina before weight adjustments."},
 Entry{Id::step,Slot::dodge,"step","Step","epicfight:skillbook_step","Dodge a short distance without resetting your combo. Costs 3 stamina before weight adjustments."},
 Entry{Id::guard,Slot::guard,"guard","Guard","epicfight:skillbook_guard","Block a frontal melee attack with a compatible weapon. Repeated blocks cost more stamina."}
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
inline std::string learned(Entry const& e){return "epicfight.learned."+std::string(e.name);}
struct Selection {Id id{};std::uint64_t until{};std::string tag;};
struct Loadout{
 std::array<Selection,2> slots{};
 std::array<bool,entries.size()+1> known{};
 auto const& get(Slot slot)const{return slots[std::size_t(slot)];}
 bool knows(Id id)const{return lookup(id)&&known[std::size_t(id)];}
 void read(string_view tag){
  for(auto& e:entries){
   if(tag==learned(e)){known[std::size_t(e.id)]=true;break;}
   auto prefix="epicfight.equipped."+std::string(e.name)+".";
   if(!tag.starts_with(prefix))continue;
   std::uint64_t end{};
   auto last=tag.data()+tag.size();
   auto parsed=std::from_chars(tag.data()+prefix.size(),last,end);
   if(parsed.ec==std::errc{}&&parsed.ptr==last){
    auto& slot=slots[std::size_t(e.slot)];
    if(slot.id==Id::none||end>slot.until)slot={e.id,end,std::string(tag)};
   }
   break;
  }
 }
 Id equipped(Slot slot)const{
  auto id=get(slot).id;
  return knows(id)?id:Id::none;
 }
 // CPChangeSkill permits a new book during the replacement cooldown.
 // Creative bypasses book consumption and replacement restrictions.
 bool allowed(Id id,std::uint64_t now,bool creative,Id book)const{
  auto* e=lookup(id);
  if(!e||id==equipped(e->slot))return false;
  if(creative)return true;
  if(book==id&&!knows(id))return true;
  return knows(id)&&now>=get(e->slot).until;
 }
 static std::string choice(Entry const& e,std::uint64_t tick){
  return "epicfight.equipped."+std::string(e.name)+"."+std::to_string(tick+cooldown);
 }
};
// Keep the probability mass of other Forge drops separate. Adding a
// skill to the catalog must not increase an existing book's drop rate.
constexpr Id drop(string_view actor,float chance,float pick){
 if(!(chance>=0&&chance<.025f&&pick>=0&&pick<1.f))return Id::none;
 if(actor.starts_with("minecraft:"))actor.remove_prefix(10);else return Id::none;
 if(actor=="spider"||actor=="cave_spider")return pick<1.f/3?Id::roll:pick<2.f/3?Id::step:Id::guard;
 if(actor=="zombie"||actor=="husk"||actor=="drowned"||actor=="skeleton"||actor=="stray"){
  auto v=pick*5.5f;
  return v<2?Id::none:v<3?Id::roll:v<4?Id::step:v<5?Id::guard:Id::none;
 }
 if(actor=="wither_skeleton"||actor=="vindicator"||actor=="pillager"||actor=="piglin"||actor=="zombie_pigman"){
  auto v=pick*(actor=="wither_skeleton"?5.75f:5.f);
  return v<2?Id::none:v<3?Id::guard:v<4?Id::step:v<5?Id::roll:Id::none;
 }
 return Id::none;
}
}
