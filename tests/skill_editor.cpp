#include "skill_editor.hpp"
#include <cassert>
#include <vector>
using namespace epic::skills;
using namespace epic::skills::editor;
int main(){
 std::vector<string_view> lines;
 auto collect=[&](string_view line){lines.push_back(line);};
 wrapLines("Right-click to guard against frontal attacks. Continued guarding will consume more stamina.",148,collect);
 assert((lines==std::vector<string_view>{"Right-click to guard against","frontal attacks. Continued","guarding will consume more","stamina."}));
 lines.clear();
 wrapLines("ii WW\n\nabc",12,collect);
 assert((lines==std::vector<string_view>{"ii","WW","","ab","c"}));
 std::vector<string_view> costsShown;
 costs(Id::endurance,[&](int,string_view label){costsShown.push_back(label);});
 assert((costsShown==std::vector<string_view>{"12s","30% of current stamina"}));
 assert(attributeStart(0)==27&&attributeStart(1)==47&&attributeStart(2)==67);
 assert(weaponList(Id::emergency_escape)&&weaponList(Id::meteor_slam)&&!weaponList(Id::step));
 for(int i=0;i<3;++i){
  assert(slotAt(slotLeft(i),-40)==i);
  assert(slotAt(slotLeft(i)+47.9f,7.9f)==i);
  assert(slotAt(slotLeft(i)+48,-10)==-1);
  assert(slotAt(slotLeft(i),8)==-1);
 }
 assert(slotAt(-85,0)==-1&&slotAt(0,-41)==-1);
 assert(overLearn(54,90)&&overLearn(120.9f,110.9f));
 assert(!overLearn(53,90)&&!overLearn(54,89)&&!overLearn(121,90)&&!overLearn(54,111));
 for(auto id:{Id::parrying,Id::impact_guard}){
  assert(bookHint(id,false,false)=="You need to equip \"Guard\" first");
  assert(bookHint(id,true,false).empty());
 }
 for(auto& entry:entries){
  assert(bookHint(entry.id,false,true)=="Following skill will be removed: "+std::string(entry.title));
  assert(bookHint(entry.id,true,false).empty());
 }
 Loadout s;
 auto view=[&](Slot slot,bool creative=true){return snapshot(s,12,creative,0,slot);};
 assert(view(Slot::guard,false).count==0);
 int total=0;
 for(auto slot:categories){
  auto m=view(slot);
  assert(m.count==5);
  for(int i=0;i<m.size;++i)assert(m.action(m.choices[i],false).slot==slot);
  total+=m.size;
 }
 assert(total==23);
 auto guard=view(Slot::guard);
 assert(guard.choices[0]==Id::guard&&guard.choices[1]==Id::impact_guard&&guard.choices[2]==Id::parrying);
 auto list=view(Slot::passive1);
 assert(list.choices[0]==Id::adaptive_skin&&list.choices[5]==Id::death_harvest);
 auto learn=[&](Id id,Slot slot){
  s.read(learned(*lookup(id)));s.read(Loadout::choice(*lookup(id),slot));
 };
 learn(Id::guard,Slot::guard);
 assert(view(Slot::guard,false).size==1);
 assert(snapshot(s,12,false,bit(Id::guard),Slot::guard).size==0);
 assert(view(Slot::guard).action(Id::guard,false).skill==Id::none);
 assert(view(Slot::guard).action(Id::guard,true).slot==Slot::guard);
 assert(view(Slot::guard).action(Id::step,false).skill==Id::none);
 SlotLocks locks;
 locks.replace(Slot::guard,Id::guard,11);locks.apply(s);
 assert(view(Slot::guard,false).action(Id::guard,true).skill==Id::none);
 assert(view(Slot::guard).action(Id::parrying,false).slot==Slot::guard);
 learn(Id::technician,Slot::passive2);
 auto p=[&]{return view(Slot::passive1);};
 assert(p().size==14&&p().last()==8&&p().icon(Slot::passive1)==Id::technician);
 assert(p().action(Id::technician,true).slot==Slot::passive2);
 assert(p().action(Id::endurance,false).slot==Slot::passive1);
 learn(Id::berserker,Slot::passive1);learn(Id::vengeance,Slot::passive3);
 assert(p().action(Id::endurance,false).skill==Id::none);
 s.slots[unsigned(Slot::passive1)]={};
 locks.replace(Slot::passive1,Id::none,11);locks.apply(s);
 s.read(learned(*lookup(Id::endurance)));
 assert(view(Slot::passive1,false).action(Id::endurance,false).skill==Id::none);
 assert(snapshot(s,6011,false,0,Slot::passive1).action(Id::endurance,false).slot==Slot::passive1);
}
