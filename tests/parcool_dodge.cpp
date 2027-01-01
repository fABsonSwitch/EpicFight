#include "parcool_dodge.hpp"
#include <cassert>
#include <limits>
#include <cstdio>

using namespace epic::parcool;
int main(){
 int cases=0;
 for(bool shared:{false,true})for(bool equipped:{false,true})for(bool creative:{false,true})
 for(double pool:{0.,3.999,4.,15.})for(float x:{-1.f,-.5f,0.f,.5f,1.f})for(float z:{-1.f,-.5f,0.f,.5f,1.f}){
  DodgeQueue q;
  Stamp now{5,-1,33,99,true};
  EpicParcoolDodgeV1 r{sizeof(r),1,5,1,-1,33,82,shared?82:75,z,x};
  EpicFightParcoolStateV1 sample{sizeof(sample),1,5,-1,33,1,0,0,r.nativeKey,equipped,1,creative,1,pool,15.,4.,11.};
  auto expected=(x||z)&&!(shared&&equipped)&&(creative||pool>=4.);
  assert(q.exchange(EPC_OFFER,r,now,&sample)==uint32_t(expected?EPC_PENDING:EPC_DENIED));
  assert(q.sharesEmptySlot(now,r.nativeKey,equipped)==(expected&&shared&&!equipped));
  assert(!q.sharesEmptySlot(now,r.nativeKey,true));
  assert(!q.sharesEmptySlot(now,81,false));
  auto later=now;later.time+=151;
  assert(!q.sharesEmptySlot(later,r.nativeKey,false));
  assert(q.exchange(EPC_OFFER,r,now,&sample)==EPC_DENIED);
  double stamina=pool;
  auto token=q.settle(now,true,r.nativeKey,equipped,creative,stamina,4.);
  if(expected)assert(token==(x<-.5?"parcool.epic.roll_right":x>.5?"parcool.epic.roll_left":
                            z<-.5?"parcool.epic.roll_backward":"parcool.epic.roll_forward"));
  else assert(token.empty());
  assert(q.settle(now,true,r.nativeKey,equipped,creative,stamina,4.).empty());
  assert(!q.sharesEmptySlot(now,r.nativeKey,false));
  assert(q.exchange(EPC_POLL,r,now,nullptr)==uint32_t(expected?EPC_ACCEPTED:EPC_DENIED));
  assert(q.exchange(EPC_POLL,r,now,nullptr)==EPC_DENIED);
  assert(q.exchange(EPC_OFFER,r,now,&sample)==EPC_DENIED);
  assert(stamina==(expected&&!creative?pool-4.:pool));
  ++cases;
 }
 for(int i=0;i<13;i++){
  DodgeQueue q;
  Stamp now{5,-1,33,99,true};
  EpicParcoolDodgeV1 r{sizeof(r),1,5,7,-1,33,82,82,1.f,0.f};
  EpicFightParcoolStateV1 sample{sizeof(sample),1,5,-1,33,1,0,0,82,0,1,0,1,9.,15.,4.,6.};
  assert(q.exchange(EPC_OFFER,r,now,&sample)==EPC_PENDING);
  if(i==0) now.time+=151;
  if(i==1) now.dim=1;
  if(i==2) ++now.gen;
  if(i==3) now.combat=false;
  if(i==4) q.exchange(EPC_CANCEL,r,now,nullptr);
  if(i==5) q.reset();
  if(i==6) ++now.actor;
  double const before=i==7?3.99:9.;
  double stamina=before;
  assert(q.settle(now,i!=8,i==9?83:82,i==10,false,stamina,
                  i==11?std::numeric_limits<double>::infinity():i==12?0.:4.).empty());
  assert(stamina==before);
  ++cases;
 }
 std::printf("PASS %d host Dodge cases\n",cases);
}
