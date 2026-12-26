#include "host_sword.hpp"
#include "world_sword.hpp"
#include "targeted_sword.hpp"
#include <cassert>
using namespace epic;
int main(){
 // Native replay bypass must be one-shot and scoped to the exact pair.
 int attackerToken{},targetToken{},otherAttacker{},otherTarget{};
 targetedsword::ReplayGate replay(&attackerToken,&targetToken);
 using Decision=targetedsword::ReplayDecision;
 assert(replay.claim(&otherAttacker,&targetToken)==Decision::unrelated);
 assert(replay.claim(&attackerToken,&otherTarget)==Decision::unrelated);
 assert(replay.claim(&attackerToken,&targetToken)==Decision::allow);
 assert(replay.claim(&attackerToken,&targetToken)==Decision::duplicate);
 assert(replay.claim(&otherAttacker,&targetToken)==Decision::unrelated);
 targetedsword::ReplayGate invalidReplay(nullptr,&targetToken);
 assert(invalidReplay.claim(nullptr,&targetToken)==Decision::unrelated);
 rig::Rig r;rig::Joint root;root.name="Root";root.sourceId=0;
 rig::Joint tool;tool.name="Tool_R";tool.sourceId=1;tool.parent=0;r.joints={root,tool};
 std::array<rig::BoundClip,3> clips;
 for(auto& c:clips){c.tracks.resize(2);c.tracks[1]={{0,{}},{.1,{{2,0,0},{},{1,1,1}}}};}
 host::SwordCombat host(42);
 Eligibility e{true,true,false,true,false};
 host.advance(0,e);assert(host.accept({1,42,1,Command::enter},0,e));assert(host.accept({1,42,2,Command::attack},0,e));
 auto world=[](float)->std::optional<pose::Matrix>{return pose::Matrix{};};
 unsigned calls=0,queries=0;
 auto query=[&](collision::Box box,std::span<collision::Target> out)->std::optional<std::size_t>{
  ++queries;assert(box.half.x>0&&box.half.y>0&&box.half.z>0);
  out[0]={99,{{1,0,-.35},{1,1,1}}}; // attacker
  out[1]={1,{{1,0,-.35},{1,1,1}}};
  out[2]=out[1]; // duplicate
  out[3]={2,{{1,0,-.35},{1,1,1}}};
  out[4]={3,{{100,0,0},{.1,.1,.1}}}; // out of sweep
  return 5;
 };
 auto damage=[&](std::uint64_t id){assert(id==1||id==2);++calls;return id==2;};
 host.advance(1,e);assert(host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));assert(calls==2);
 assert(!host.tickDamage(1,e,99,r,clips,1,2,world,query,damage));
 host.advance(2,e);assert(host.tickDamage(2,e,99,r,clips,1,2,world,query,damage));assert(calls==2&&queries==2);
 host.advance(8,e);assert(host.accept({1,42,3,Command::attack},8,e));
 host.advance(10,e);assert(host.tickDamage(10,e,99,r,clips,1,1,world,query,damage));assert(calls==4);
 host.advance(11,e);assert(host.tickDamage(11,e,99,r,clips,1,1,world,query,damage));assert(calls==4&&queries==3);
 host.advance(16,e);assert(host.accept({1,42,4,Command::attack},16,e));
 host.advance(18,e);auto invalid=[](float)->std::optional<pose::Matrix>{return {};};
 assert(!host.tickDamage(18,e,99,r,clips,1,1,invalid,query,damage));
 assert(!host.tickDamage(18,e,99,r,clips,1,1,world,query,damage));
 e.sleeping=true;host.advance(19,e);assert(!host.tickDamage(19,e,99,r,clips,1,1,world,query,damage));
 assert(calls==4&&!host.battle());

 // Reference world conversion: at yaw zero the source forward -Z
 // becomes world +Z; yaw 90 faces -X, and origin is at the feet.
 auto m=worldsword::modelToWorld({{10,64,20},0});assert(m);
 auto p=pose::transformPoint(*m,{0,1,-1});assert(p.x==10&&p.y==65&&p.z==21);
 m=worldsword::modelToWorld({{10,64,20},90});assert(m);
 p=pose::transformPoint(*m,{0,1,-1});assert(std::abs(p.x-9)<1e-7&&std::abs(p.z-20)<1e-7);
 auto mid=worldsword::interpolate({{0,64,0},179},{{2,64,0},-179},.5);
 assert(mid&&mid->feet.x==1&&std::abs(mid->yawDegrees-180)<1e-7);
 assert(!worldsword::interpolate({{0,0,0},0},{{10,0,0},0},.5));
 assert(!worldsword::bounds({1,0,0},{0,1,1}));
 auto b=worldsword::bounds({0,0,0},{2,2,2});assert(b&&b->half.x==1&&b->center.y==1);
 collision::StrikeLedger ledger;unsigned contacts=0;
 std::array<collision::OBB,1> boxes{collision::swordBox({})};
 auto worldQuery=[](collision::Box,std::span<collision::Target> out)->std::optional<std::size_t>{
  out[0]={99,{{0,0,0},{1,1,1}}};
  out[1]={1,{{0,0,0},{.1,.1,.1}}};
  out[2]=out[1];out[3]={2,{{100,0,0},{.1,.1,.1}}};return 4;
 };
 auto contact=[&](auto id){assert(id==1);++contacts;return true;};
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(worldsword::querySweep(boxes,99,ledger,2,worldQuery,contact));
 assert(contacts==1);

 // Host attack request is deferred to source contact time and consumed
 // once, independently of the native result. No duplicate vanilla replay.
 rig::Sample scratchForTest;sweep::Samples boxesForTest;
 targetedsword::State state;preview::Identity attacker{99,0};
 worldsword::ActorPose at{{0,0,0},0};
 auto request=[&](std::uint64_t id=1){return targetedsword::Request{attacker,id,"minecraft:iron_sword",at};};
 assert(state.begin(request()));assert(!state.begin(request(2)));
 auto contact1=state.tick(attacker,"minecraft:iron_sword",at);assert(contact1&&contact1->clip==0&&contact1->target==1);
 assert(targetedsword::touches(*contact1,r,clips[0],1,{{-.5,0,.35},{1,1,1}},scratchForTest,boxesForTest));
 assert(state.consume(*contact1));assert(!state.consume(*contact1));assert(!state.tick(attacker,"minecraft:iron_sword",at));
 for(int i=2;i<8;++i)assert(!state.tick(attacker,"minecraft:iron_sword",at));
 assert(state.begin(request(2)));assert(!state.tick(attacker,"minecraft:iron_sword",at));
 auto contact2=state.tick(attacker,"minecraft:iron_sword",at);assert(contact2&&contact2->clip==1&&contact2->target==2);
 assert(!state.consume(*contact1));
 assert(!targetedsword::touches(*contact2,r,clips[1],1,{{100,0,100},{.1,.1,.1}},scratchForTest,boxesForTest));
 assert(!state.tick(attacker,"minecraft:diamond_sword",at));
 assert(!state.consume(*contact2));
 assert(!state.pending());assert(state.begin(request(2)));
 auto newContact=state.tick(attacker,"minecraft:iron_sword",at);assert(newContact&&newContact->clip==0);
 auto finalContact=state.tick(attacker,"minecraft:iron_sword",at);assert(finalContact&&!state.pending());
 assert(!state.consume(*newContact));assert(state.consume(*finalContact));assert(!state.consume(*finalContact));
 assert(!state.tick({99,1},"minecraft:iron_sword",at));
 assert(state.begin(request(3)));
 assert(!state.tick(attacker,"minecraft:iron_sword",{{100,0,0},0}));
 assert(!state.pending());
 // The visual clock clears on any offhand change. Host requests must do
 // likewise, even when both offhand items allow a one-handed sword.
 targetedsword::State equipped;
 assert(equipped.begin({attacker,1,"minecraft:iron_sword",at,"minecraft:shield"}));
 auto held=equipped.tick(attacker,"minecraft:iron_sword",at,"minecraft:shield");
 assert(held);
 assert(!equipped.tick(attacker,"minecraft:iron_sword",at,"minecraft:air"));
 assert(!equipped.consume(*held)&&!equipped.tracking());
 assert(equipped.begin({attacker,1,"minecraft:iron_sword",at,"minecraft:shield"}));
 assert(equipped.begin({attacker,1,"minecraft:iron_sword",at,"minecraft:air"}));
 auto fresh=equipped.tick(attacker,"minecraft:iron_sword",at,"minecraft:air");
 assert(fresh&&fresh->clip==0&&equipped.consume(*fresh));
 // Independent states can issue the same target, clip and interval.
 // Neither a different attacker nor a new slot for the same identity may
 // consume an outstanding contact from another action.
 targetedsword::State aState,bState,cState;
 assert(aState.begin(request()));
 preview::Identity secondAttacker{123,0};
 assert(bState.begin({secondAttacker,1,"minecraft:iron_sword",at}));
 assert(cState.begin(request()));
 auto aContact=aState.tick(attacker,"minecraft:iron_sword",at);
 auto bContact=bState.tick(secondAttacker,"minecraft:iron_sword",at);
 auto cContact=cState.tick(attacker,"minecraft:iron_sword",at);
 assert(aContact&&bContact&&cContact);
 assert(!bState.consume(*aContact));assert(!cState.consume(*aContact));
 assert(!aState.consume(*bContact));assert(!aState.consume(*cContact));
 assert(aState.consume(*aContact)&&bState.consume(*bContact)&&cState.consume(*cContact));
 // Idle slots must become reusable even while their players stay connected.
 // A consumed strike still owns its recovery window and next combo index.
 targetedsword::Slots<2> slots;
 auto now=std::chrono::steady_clock::time_point{};
 auto* first=slots.find(attacker,true,now);assert(first&&first->state.begin(request()));
 preview::Identity other{100,0},third{101,0};
 auto* second=slots.find(other,true,now);assert(second&&second!=first);
 assert(second->state.begin({other,1,"minecraft:iron_sword",at}));
 assert(!slots.find(third,true,now));
 auto oldContact=first->state.tick(attacker,"minecraft:iron_sword",at);
 assert(oldContact&&first->state.consume(*oldContact));
 assert(!first->state.pending()&&first->state.tracking());
 assert(!slots.find(third,true,now));
 for(unsigned i=0;i<=preview::comboTimeoutTicks+1;++i)
  first->state.tick(attacker,"minecraft:iron_sword",at);
 assert(!first->state.tracking());
 auto* reused=slots.find(third,true,now);assert(reused==first);
 assert(reused->state.begin({third,1,"minecraft:iron_sword",at}));
 auto current=reused->state.tick(third,"minecraft:iron_sword",at);assert(current);
 assert(!reused->state.consume(*oldContact)&&reused->state.consume(*current));
 // Dimension changes invalidate pending attacks and allow fresh sequences.
 assert(!slots.find({100,1},false,now));
 assert(slots.find({100,1},true,now)==second);
 assert(!second->state.tracking());
}
