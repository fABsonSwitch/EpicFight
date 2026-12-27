#pragma once
#include "skills.hpp"

namespace epic::skills::editor {
inline constexpr std::array categories{Slot::dodge,Slot::passive1,Slot::guard,Slot::mover,Slot::identity};
inline constexpr std::array labels{"Dodge","Passive","Guard","Mover","Identity"};
inline constexpr int rows=6;
constexpr bool overLearn(float x,float y){return x>=54&&x<121&&y>=90&&y<111;}
inline std::string bookHint(Id id,bool applied,bool available){
 auto* e=lookup(id);
 if(!e||applied)return {};
 // SkillBookScreen.init uses the open book's translation key for replace.
 if(available)return "Following skill will be removed: "+std::string(e->title);
 if(id==Id::impact_guard||id==Id::parrying)return "You need to equip \"Guard\" first";
 return {};
}
// SlotSelectScreen centres three 48-unit buttons with a 12-unit gap.
constexpr int slotLeft(int i){return -84+60*i;}
constexpr int slotAt(float x,float y){
 if(y>=-40&&y<8)
  for(int i=0;i<int(passives.size());++i)
   if(x>=slotLeft(i)&&x<slotLeft(i)+48)return i;
 return -1;
}
// Default English font advances in GUI pixels, including character spacing.
// The book splits text at 148 and the empty editor at 140.
constexpr int advance(char c){
 if(string_view("!',.:;i|").find(c)!=string_view::npos)return 2;
 if(c=='`'||c=='l')return 3;
 if(string_view(" \"()*I[]t{}").find(c)!=string_view::npos)return 4;
 if(string_view("<>fk").find(c)!=string_view::npos)return 5;
 return c=='@'||c=='~'?7:6;
}
template<class Emit> void wrapLines(string_view value,int limit,Emit emit){
 while(!value.empty()){
  int width=0;
  std::size_t n=0,space=string_view::npos;
  for(;n<value.size()&&value[n]!='\n';++n){
   if(value[n]==' ')space=n;
   if((width+=advance(value[n]))>limit){
    n=space==string_view::npos?std::max<std::size_t>(n,1):space;
    break;
   }
  }
  emit(value.substr(0,n));
  value.remove_prefix(n);
  if(!value.empty()&&(value.front()==' '||value.front()=='\n'))value.remove_prefix(1);
 }
}
// SkillBookScreen has two independent lists. Costs use a different
// atlas row from attributes. The second list begins after a growing gap.
template<class Emit> void costs(Id id,Emit emit){
 switch(id){
  case Id::guard:case Id::impact_guard:case Id::parrying:emit(32,"Impact x guard penalty");break;
  case Id::emergency_escape:emit(42,"5.0s");break;
  case Id::endurance:emit(42,"12s");emit(32,"30% of current stamina");break;
  case Id::forbidden_strength:emit(22,"Stamina requirement");break;
  case Id::hypervitality:emit(32,"20% of weapon charge");break;
  case Id::meteor_slam:emit(32,"Fall damage");break;
  case Id::phantom_ascent:emit(42,"0.2s");break;
  default:break;
 }
}
constexpr int attributeStart(int costs){return 27+20*costs;}
constexpr bool weaponList(Id id){
 return id==Id::guard||id==Id::parrying||id==Id::impact_guard||id==Id::swordmaster||
        id==Id::meteor_slam||id==Id::emergency_escape;
}
struct Request {
 Id skill{};
 Slot slot{Slot::count};
 bool remove{};
};
struct Model {
 std::array<Slot,5> tabs{};
 std::array<Id,entries.size()> choices{};
 std::array<Id,std::size_t(Slot::count)> equipped{};
 std::array<unsigned,std::size_t(Slot::count)> remaining{};
 int count{},size{},used{};
 Slot selected{Slot::count};
 Slot location(Id id)const{
  if(id!=Id::none)for(unsigned i=0;i<equipped.size();++i)if(equipped[i]==id)return Slot(i);
  return Slot::count;
 }
 bool locked(Slot s)const{return s==Slot::count||remaining[unsigned(s)]!=0;}
 Id icon(Slot s)const{
  if(passive(s)){
   for(auto p:passives)if(equipped[unsigned(p)]!=Id::none)return equipped[unsigned(p)];
   return Id::none;
  }
  return equipped[unsigned(s)];
 }
 Request action(Id id,bool remove)const{
  if(id==Id::none||std::find(choices.begin(),choices.begin()+size,id)==choices.begin()+size)return {};
  auto slot=location(id);
  if(remove)return locked(slot)?Request{}:Request{id,slot,true};
  if(slot!=Slot::count)return {};
  if(!passive(selected))return locked(selected)?Request{}:Request{id,selected};
  if(used<int(passives.size()))for(auto s:passives)
   if(!locked(s)&&equipped[unsigned(s)]==Id::none)return {id,s};
  return {};
 }
 int last()const{return std::max(0,size-rows);}
};
inline Model snapshot(Loadout const& state,std::uint64_t tick,bool creative,unsigned hidden,Slot current){
 Model m;
 for(unsigned i=0;i<m.equipped.size();++i){
  auto s=Slot(i);
  m.equipped[i]=state.equipped(s);
  auto end=state.get(s).until;
  if(!creative&&end>tick)m.remaining[i]=unsigned(std::min<std::uint64_t>(cooldown,end-tick));
  if(passive(s)&&m.equipped[i]!=Id::none)++m.used;
 }
 for(auto s:categories){
  int start=m.size;
  for(auto& e:entries)if(e.slot==s&&(creative||(state.knows(e.id)&&!(hidden&bit(e.id)))))m.choices[m.size++]=e.id;
  bool visible=m.size>start;
  if(visible)m.tabs[m.count++]=s;
  if(visible&&s==current)m.selected=s;
  else m.size=start;
 }
 // Creative lists come from the registry, independent of acquisition order.
 if(creative)std::sort(m.choices.begin(),m.choices.begin()+m.size,[](Id a,Id b){
  return lookup(a)->name<lookup(b)->name;
 });
 return m;
}
}
