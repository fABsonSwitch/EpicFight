#include "preview.hpp"
#include <cassert>
using namespace epic::preview;
int main(){
 assert(sword("minecraft:iron_sword"));assert(!sword("tacz:sword_gun"));
 assert(!sword("minecraft:bow"));assert(!sword(""));
 assert(movementEligible(false,false,false,false,false));
 for(unsigned mask=1;mask<32;++mask)
  assert(!movementEligible(mask&1,mask&2,mask&4,mask&8,mask&16));
 Clock c;Identity id{42,0};assert(!c.tick(id,true));assert(c.swing(id,true));
 auto a=c.tick(id,true);assert(a&&a->clip==0&&a->seconds==0);
 auto b=c.tick(id,true);assert(b&&b->seconds==.05f);
 assert(!c.swing(id,true)); // recovery still locked
 for(unsigned i=2;i<8;++i)assert(c.tick(id,true)->clip==0);
 assert(c.swing(id,true)); // .4 seconds
 for(unsigned i=0;i<8;++i)assert(c.tick(id,true)->clip==1);
 assert(c.swing(id,true));
 for(unsigned i=0;i<11;++i)assert(c.tick(id,true)->clip==2);
 assert(!c.swing(id,true)); // third swing recovers at .6
 assert(c.tick(id,true)->clip==2);assert(c.swing(id,true));
 assert(c.tick(id,true)->clip==0);
 assert(!c.tick(id,false));assert(!c.active());
 // Clip duration and combo retention are independent.
 assert(c.swing(id,true));for(unsigned i=0;i<=12;++i)assert(c.tick(id,true)->clip==0);
 assert(!c.tick(id,true)&&c.active());
 assert(c.swing(id,true));assert(c.tick(id,true)->clip==1);
 for(unsigned i=1;i<=12;++i)assert(c.tick(id,true));
 for(unsigned i=13;i<=16;++i)assert(!c.tick(id,true));
 assert(c.swing(id,true));assert(c.tick(id,true)->clip==0); // age >16
 assert(!c.tick({42,1},true));assert(c.swing(id,true));assert(!c.tick({43,0},true));
 assert(c.swing(id,true));assert(!c.swing({},true));assert(!c.swing(id,false));
}
