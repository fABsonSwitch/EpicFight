#include "collision.hpp"
#include "sword_reference.hpp"
#include <cassert>
#include <limits>
using namespace epic::collision;
int main(){
 static_assert(epic::reference::sword[0].contact==.1);
 static_assert(epic::reference::sword[2].recovery==.6);
 assert(sampleCount(1)==3);assert(sampleCount(2)==6);assert(sampleCount(.5)==3);
 assert(sampleCount(1,1)==4);assert(sampleCount(1000)==0);assert(sampleCount(std::numeric_limits<double>::quiet_NaN())==0);
 Pose p;auto box=swordBox(p);assert(intersects(box,{{0,0,-.9},{.1,.1,.1}}));assert(!intersects(box,{{2,0,0},{.1,.1,.1}}));
 p.axis={{{0,0,-1},{0,1,0},{1,0,0}}};assert(intersects(swordBox(p),{{-.9,0,0},{.1,.1,.1}}));
 // Six face projections overlap, but the edge axis (-.6,0,.8)
 // has a .10 block gap. Forge accepts this oblique tachi strike.
 OBB tachi{{},{.4,.4,.95},{{{.8,0,.6},{.36,.8,-.48},{-.48,.6,.64}}}};
 assert(intersects(tachi,{{-1.2,0,1},{.3,.9,.3}}));
 assert(!intersects(tachi,{{-1.3,0,1},{.3,.9,.3}}));
 assert(!intersects(box,{{.5,0,-.35},{.1,.1,.1}}));
 assert(intersects(box,{{.499999,0,-.35},{.1,.1,.1}}));
 auto malformed=box;malformed.axis[0]={0,0,0};assert(!intersects(malformed,{{0,0,0},{1,1,1}}));
 std::array<OBB,3> sweep{box,swordBox(Pose{{1,0,0}}),swordBox(Pose{{2,0,0}})};
 std::array<Target,4> targets{{{9,{{20,0,0},{.1,.1,.1}}},{2,{{0,0,-.9},{.1,.1,.1}}},{3,{{1,0,-.9},{.1,.1,.1}}},{4,{{2,0,-.9},{.1,.1,.1}}}}};
 StrikeLedger l;std::array<std::uint64_t,3> hits{};unsigned n=0;
 auto damage=[&](auto id){hits[n++]=id;return true;};
 strike(sweep,targets,2,l,damage);assert(n==2&&hits[0]==2&&hits[1]==3);
 strike(sweep,targets,2,l,damage);assert(n==2);
 l.reset();n=0;targets[1].bounds.center={10,0,0};strike(sweep,targets,1,l,damage);assert(n==1&&hits[0]==3);
 l.reset();unsigned attempts=0;strike(sweep,targets,1,l,[&](auto){++attempts;return false;});assert(attempts==2&&l.hits==0);
 strike(sweep,targets,1,l,[&](auto){++attempts;return true;});assert(attempts==2);
}
