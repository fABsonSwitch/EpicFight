#pragma once
#include "skills.hpp"

namespace epic::loot {
using skills::Id;
using std::string_view;
// Add books alongside the entity's own loot. Boss and bonus rolls are
// independent of the fallback table and never replace an existing drop.
template<class Random,class Emit>
void generateMob(string_view type,bool playerKill,bool mobLoot,Random& rng,Emit emit){
 if(!playerKill||!mobLoot)return;
 if(type=="minecraft:wither"){
  emit(Id::death_harvest);
  return;
 }
 auto books=skills::mobBooks(type);
 if(books.table.empty())return;
 if(rng.nextFloat()<skills::bookChance)emit(books.select(rng.nextFloat()));
 if(books.table=="evoker"){
  auto chance=rng.nextFloat();
  if(chance<.1f)emit(skills::rareDrop(type,chance,rng.nextFloat()));
 }
}
// Forge EpicFightLootTables adds ten independent pools. Extra selections
// use an equal-weight SetSkillFunction after a per-roll chance test.
struct Pool {
 string_view table;
 int rolls;
 bool phantom{},rare{},katana{};
 constexpr float chance(int modifier=0)const{
  return (100+std::clamp(modifier,-100,100))*.005f*(katana?1.f:.3f);
 }
 constexpr int count()const{return 7+int(phantom)+2*int(rare);}
 constexpr Id select(int index)const{
  constexpr std::array common{Id::berserker,Id::stamina_pillager,Id::technician,Id::swordmaster,Id::guard,Id::step,Id::roll};
  if(index<0||index>=count())return Id::none;
  if(rare){
   if(index==4)return Id::hypervitality;
   if(index==5)return Id::forbidden_strength;
   if(index>=6)index-=2;
  }
  return index==7?Id::phantom_ascent:common[std::size_t(index)];
 }
};
inline constexpr std::array tables{
 Pool{"desert_pyramid",2,true,false,true},Pool{"jungle_temple",2,true,false,true},
 Pool{"simple_dungeon",3},Pool{"abandoned_mineshaft",3},Pool{"pillager_outpost",3},
 Pool{"underwater_ruin_big",3,true},Pool{"shipwreck",2},
 Pool{"stronghold_library",5,true,true},Pool{"woodland_mansion",5,true,true},
 Pool{"bastion_other",4,true,true}
};
constexpr Pool const* pool(string_view dir){
 if(dir.starts_with("minecraft:"))dir.remove_prefix(10);
 if(dir.starts_with("loot_tables/"))dir.remove_prefix(12);
 if(!dir.starts_with("chests/"))return nullptr;
 dir.remove_prefix(7);
 if(dir.ends_with(".json"))dir.remove_suffix(5);
 for(auto& p:tables)if(dir==p.table)return &p;
 return nullptr;
}
template<class Random,class Emit> void generate(Pool const& p,Random& rng,Emit emit,int modifier=0,bool books=true){
 int n=books?1+rng.nextInt(p.rolls):0;
 for(int i=0;i<n;++i){
  if(rng.nextFloat()>=p.chance(modifier))continue;
  auto* e=skills::lookup(p.select(int(rng.nextFloat()*p.count())));
  if(e)emit(e->book);
 }
 if(p.katana&&rng.nextFloat()<.25f)emit("epicfight:uchigatana");
}
}
