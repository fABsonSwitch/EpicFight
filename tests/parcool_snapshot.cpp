#include "parcool_snapshot.hpp"
#include "dodge.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace epic::parcool;
int main(){
 Snapshot view;
 Stamp a{101,2,7,500,true};
 EpicFightParcoolStateV1 out{};
 auto read=[&](Stamp at){return view.read(at,true,164,&out);};
 assert(!read(a)&&!out.structSize);
 out.structSize=sizeof(out);
 assert(!read(a)&&!out.actor);
 Host data{a,true,true,EPIC_PARCOOL_NONE,EPIC_PARCOOL_ROLL,4,15,epic::dodge::cost(40.)};
 view.observeHost(data);
 assert(!read(a));
 view.observeMove(a,false);
 assert(read(a)&&out.actor==101&&out.generation==7&&out.dimension==2&&out.apiVersion==1);
 assert(out.stamina==4&&out.maximum==15&&out.baseRollCost==4&&!out.weightedCostKnown);
 assert(out.inaction&&!out.movementLocked&&out.combat&&out.creative);
 assert(out.dodgeKey==164&&out.equippedDodge==0&&out.effectiveDodge==1);
 view.observeEstimate(a,epic::dodge::cost(60.));
 view.observeMove(a,true);
 assert(read(a)&&out.movementLocked&&out.weightedCostKnown&&out.weightedRollCost==6.);
 assert(!view.read(a,false,164,&out)&&!out.actor);
 assert(!view.read(a,true,256,&out));
 assert(!view.read(a,true,164,nullptr));
 assert(view.read(a,true,0,&out)&&!out.dodgeKey);
 assert(!read({0,2,7,500,true}));
 assert(!read({102,2,7,500,true}));
 assert(!read({101,1,7,500,true}));
 assert(!read({101,2,8,500,true}));
 assert(!read({101,2,7,500,false}));
 assert(!read({101,2,7,499,true}));
 assert(read({101,2,7,650,true}));
 assert(!read({101,2,7,651,true})&&!out.stamina);
 view.reset();
 assert(!read(a)&&!out.actor);
 data.at.combat=false;
 view.observeHost(data);
 view.observeMove(data.at,false);
 assert(read(data.at)&&!out.combat&&!out.weightedCostKnown);
 for(double bad:{-1.,16.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}){
  data.stamina=bad;view.observeHost(data);assert(!read(data.at));
 }
 std::puts("PASS Epic Fight actor, mode, generation, freshness, slot, costs, invalid data and reset");
}
