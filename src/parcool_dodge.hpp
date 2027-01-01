#pragma once
#include "EpicParcoolDodge.h"
#include "parcool_snapshot.hpp"
#include <atomic>
#include <string_view>

namespace epic::parcool {
static_assert(sizeof(EpicParcoolDodgeV1)==48);
inline constexpr std::string_view combatRoll(float forward,float left) noexcept {
 if(left<-.5f)return "parcool.epic.roll_right";
 if(left>.5f)return "parcool.epic.roll_left";
 return forward<-.5f?"parcool.epic.roll_backward":"parcool.epic.roll_forward";
}
inline bool mayStart(EpicParcoolDodgeV1 const& q,int nativeKey,bool equipped,bool creative,double stamina,double cost) noexcept {
 return q.key>0&&q.key<=255&&nativeKey==q.nativeKey&&nativeKey>=0&&nativeKey<=255&&
        !(equipped&&q.key==nativeKey)&&std::isfinite(cost)&&cost>0.&&std::isfinite(stamina)&&stamina>=0.&&
        (creative||stamina>=cost);
}

// No game pointers, callbacks, motion or skill state are shared with the caller.
// The host runs settle under its own combat lock after native input arbitration.
class DodgeQueue {
 std::mutex mutex;
 std::atomic_bool pending{};
 EpicParcoolDodgeV1 request{};
 Stamp offered{};
 uint32_t reply{};
 bool same(EpicParcoolDodgeV1 const& q)const noexcept {
  return request.actor==q.actor&&request.generation==q.generation&&request.dimension==q.dimension;
 }
public:
 void reset()noexcept {
  std::lock_guard lock(mutex);
  reply=EPC_DENIED; pending=false;
 }
 uint32_t exchange(uint32_t op,EpicParcoolDodgeV1 const& q,Stamp now,EpicFightParcoolStateV1 const* sample)noexcept {
  if(q.structSize!=sizeof(q)||q.apiVersion!=1||!q.sequence||!q.actor||q.actor!=now.actor||
     q.dimension!=now.dim||q.generation!=now.gen)return EPC_DENIED;
  std::lock_guard lock(mutex);
  if(op==EPC_OFFER){
   if(!now.combat||!sample||!sample->combat||sample->movementLocked||sample->inaction||
      sample->generation!=now.gen||sample->actor!=now.actor||sample->dimension!=now.dim||
      !(std::abs(q.forward)<=1.f&&std::abs(q.left)<=1.f)||(q.forward==0.f&&q.left==0.f)||
      (same(q)&&q.sequence<=request.sequence)||(reply!=EPC_DENIED&&offered.matches(now))||
      !mayStart(q,sample->dodgeKey,sample->equippedDodge!=0,sample->creative!=0,sample->stamina,sample->baseRollCost))return EPC_DENIED;
   request=q;offered=now;reply=EPC_PENDING;pending=true;
   return reply;
  }
  if(!same(q)||request.sequence!=q.sequence)return EPC_DENIED;
  if(op==EPC_CANCEL||!offered.matches(now)){
   reply=EPC_DENIED; pending=false; return reply;
  }
  if(op!=EPC_POLL)return EPC_DENIED;
  auto result=reply;
  if(result==EPC_ACCEPTED)reply=EPC_DENIED;
  return result;
 }
 bool waiting()const noexcept{return pending.load();}
 // The normal input path also queues a keypress with an empty slot. Creative
 // supplies a fallback Roll there. It must not steal a shared ParCool press.
 bool sharesEmptySlot(Stamp now,int key,bool equipped)noexcept {
  if(equipped||!waiting())return false;
  std::lock_guard lock(mutex);
  return pending&&offered.matches(now)&&request.key==key&&request.nativeKey==key;
 }
 std::string_view settle(Stamp now,bool eligible,int key,bool equipped,bool creative,double& stamina,double rawCost)noexcept {
  if(!waiting())return {};
  std::lock_guard lock(mutex);
  if(!pending||now.actor!=request.actor)return {};
  pending=false;reply=EPC_DENIED;
  if(!eligible||!offered.matches(now)||!mayStart(request,key,equipped,creative,stamina,rawCost))return {};
  if(!creative)stamina-=rawCost;
  reply=EPC_ACCEPTED;
  // A poll can arrive one simulation tick after host acceptance.
  offered.time=now.time;
  return combatRoll(request.forward,request.left);
 }
};
} // namespace epic::parcool
