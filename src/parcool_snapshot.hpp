#pragma once
#include "EpicFightParcool.h"
#include <cmath>
#include <mutex>

namespace epic::parcool {
static_assert(sizeof(EpicFightParcoolStateV1)==88);
struct Stamp {
 uint64_t actor{};
 int32_t dim{};
 uint32_t gen{};
 int64_t time{};
 bool combat{};
 bool matches(Stamp now)const noexcept{
  return actor&&actor==now.actor&&dim==now.dim&&gen==now.gen&&combat==now.combat&&
         time>=0&&time<=now.time&&now.time-time<=150;
 }
};
struct Host {
 Stamp at;
 bool inaction,creative;
 uint32_t equipped,effective;
 double stamina,maximum,baseRoll;
};
class Snapshot {
 std::mutex mutex;
 Host host{};
 Stamp movement{},estimate{};
 bool locked{};
 double weighted{};
public:
 void reset()noexcept{
  std::lock_guard lock(mutex);
  host={};movement={};estimate={};
 }
 void observeHost(Host data)noexcept{
  std::lock_guard lock(mutex);host=data;
 }
 void observeMove(Stamp at,bool value)noexcept{
  std::lock_guard lock(mutex);movement=at;locked=value;
 }
 void observeEstimate(Stamp at,double value)noexcept{
  std::lock_guard lock(mutex);estimate=at;weighted=value;
 }
 uint32_t read(Stamp now,bool available,int key,EpicFightParcoolStateV1* out)noexcept{
  if(!out||out->structSize<sizeof(*out))return 0;
  *out={};out->structSize=sizeof(*out);out->apiVersion=1;
  if(!available||key<0||key>255)return 0;
  std::lock_guard lock(mutex);
  if(!host.at.matches(now)||!movement.matches(now)||
     !std::isfinite(host.stamina)||!std::isfinite(host.maximum)||!std::isfinite(host.baseRoll)||
     host.stamina<0||host.maximum<=0||host.stamina>host.maximum||host.baseRoll<=0)return 0;
  bool known=estimate.matches(now)&&std::isfinite(weighted)&&weighted>0;
  *out={sizeof(*out),1,now.actor,now.dim,now.gen,now.combat,locked,host.inaction,key,
        host.equipped,host.effective,host.creative,known,host.stamina,host.maximum,host.baseRoll,known?weighted:0.};
  return 1;
 }
};
} // namespace epic::parcool
