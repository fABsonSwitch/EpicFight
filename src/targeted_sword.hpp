#pragma once
#include "world_sword.hpp"
#include "arsenal.hpp"
#include "preview.hpp"
#include "innate.hpp"
#include "blade_rush.hpp"
#include "meteor.hpp"
#include <atomic>
#include <vector>
namespace epic::targetedsword {
// A native replay bypass belongs to exactly one attacker/target pair
// and one synchronous EntityAttack invocation. Other reentrant requests
// must not inherit the bypass. The addresses are only compared, never
// dereferenced or stored beyond the native call's stack scope.
enum class ReplayDecision{unrelated,allow,duplicate};
class ReplayGate{
 void const* attacker_;
 void const* target_;
 bool used_{};
public:
 ReplayGate(void const* attacker,void const* target):attacker_(attacker),target_(target){}
 ReplayGate(ReplayGate const&)=delete;
 ReplayGate& operator=(ReplayGate const&)=delete;
 ReplayDecision claim(void const* attacker,void const* target){
  if(!attacker_||!target_||attacker!=attacker_||target!=target_)return ReplayDecision::unrelated;
  if(used_)return ReplayDecision::duplicate;
  used_=true;return ReplayDecision::allow;
 }
};
// A runtime ID lookup after a native callback may resolve another actor.
// Compare addresses without dereferencing the old pointer; never transfer
// the original hit's reactions or bookkeeping to a replacement actor.
template<class Actor> Actor* originalActor(Actor* original,Actor* observed){
 return original&&original==observed?observed:nullptr;
}
// Forge AttackAnimation saves the victim's timer, clears it for one
// accepted contact, then restores the saved value even when it was zero.
// Resolve again after damage because the attack may have removed the mob.
template<class Actor,class Resolve,class Attack>
auto attackContact(Actor& victim,Resolve resolve,Attack attack){
 struct Restore {
  Actor* original;
  int ticks;
  Resolve& find;
  ~Restore(){
   if(auto* live=originalActor(original,find()))live->mInvulnerableTime=ticks;
  }
 } guard{&victim,victim.mInvulnerableTime,resolve};
 victim.mInvulnerableTime=0;
 return attack();
}
// A zero target is valid only for an accepted host swing.
struct Request{
 preview::Identity attacker{};
 std::uint64_t target{};
 std::string weapon;
 worldsword::ActorPose pose;
 bool sweepOnly{},sprint{};
 arsenal::Loadout kit{};
 // Exact item identity is optional for adapters that already bind equipment.
 std::optional<std::string> offhand{};
};
// Diagnostic history for consecutive phases on a surviving target.
struct ThrustHit {
 std::uint64_t victim{},timestamp{};
 bool matches(std::uint64_t target,std::uint64_t lastHit,int ticks)const{
  return victim&&victim==target&&timestamp==lastHit&&ticks>0&&ticks<=10;
 }
};
struct Contact{std::uint64_t target{};unsigned clip{};double from{},to{};worldsword::ActorPose before,after;std::uint64_t serial{};unsigned interval{};weapons::Family family{weapons::Family::SWORD};double speed{1};unsigned phase{},limit{1};preview::Identity attacker{};};
inline constexpr std::span<const double> starts(unsigned clip){
 switch(clip){
 case arsenal::flurry:return innate::Relentless::start;
 case arsenal::dance:return innate::DancingEdge::start;
 case arsenal::heart:return innate::Heartpiercer::start;
 case arsenal::spin:return innate::Whirlwind::start;
 default:return {};
 }
}
inline constexpr std::span<const double> ends(unsigned clip){
 switch(clip){
 case arsenal::flurry:return innate::Relentless::end;
 case arsenal::dance:return innate::DancingEdge::end;
 case arsenal::heart:return innate::Heartpiercer::end;
 case arsenal::spin:return innate::Whirlwind::end;
 default:return {};
 }
}
inline constexpr bool multiPhase(unsigned clip){return !starts(clip).empty();}
// AttackAnimation.bindPhaseState blocks skills only through contact.
// addStateRemoveOld replaces that interval, even if it ends before contact.
constexpr bool skillWindowLocked(unsigned clip,double clock){
 auto const& phase=arsenal::phases[clip];
 auto before=[&](double end){return clock+1.e-8<end;};
 if(phase.clip=="biped/combat/greatsword_auto1"||phase.clip=="biped/combat/greatsword_auto2")return before(.5);
 if(phase.clip=="biped/combat/spear_twohand_auto1")return before(.55);
 if(phase.clip=="biped/combat/dagger_dual_auto4")return before(.3);
 if(arsenal::bladeRush(clip))return before(rush::cuts[clip-arsenal::blade].chain);
 if(clip==arsenal::spin||arsenal::grapple(clip)||clip==arsenal::slam)return before(phase.recovery);
 if(multiPhase(clip)){
  auto first=starts(clip),last=ends(clip);
  for(unsigned i=0;i<last.size();++i)
   if(!i||!before(first[i])){if(before(last[i]))return true;}
  return false;
 }
 return before(phase.contact);
}
class State{
 Request req_;
 // A failed native hit leaves its victim in the tried list for this
 // phase only. Successful contacts stay in struck_ for follow-up skills.
 std::vector<std::uint64_t> missed_;
 unsigned missedPhase_{};
 std::uint64_t resolving_{};
 unsigned next_{},clip_{},age_{};
 double speed_{1.};
 unsigned chargeTicks_{},contactPhase_{};
 std::array<std::array<ThrustHit,14>,innate::Relentless::start.size()> struck_{};
 double clockAt(unsigned tick)const{
  if(clip_==arsenal::slam)return meteor::time(tick,speed_);
  return offset()+innate::attackTime(tick,speed_,arsenal::phases[clip_].blend,chargeTicks_!=0);
 }
 unsigned timeout()const{
  // PlayerPatch only counts ticks in which a basic attack is legal.
  // BasicAttack expires the combo after 16 such ticks.
  if(chargeTicks_)return 60+preview::comboTimeoutTicks;
  return unsigned(std::ceil((arsenal::phases[clip_].blend+arsenal::phases[clip_].recovery-offset())*20/speed_-1e-8))+preview::comboTimeoutTicks;
 }
 // ControlEngine.reserveKey retains one attack for up to eight ticks.
 // Keep only the latest intent. Never retain an actor pointer.
 struct Intent{std::uint64_t target;unsigned at;};
 std::optional<Intent> reserved_;
 // The authored dash crosses 5.73 blocks in the 0.70-0.75 interval.
 // Admit that displacement only along the current dash and near contact.
 bool drawStep(worldsword::ActorPose now)const{
  if(clip_!=arsenal::battoDash||clockAt(age_)<.7-1e-8||clockAt(age_)>.8+1e-8)return false;
  auto delta=now.feet-req_.pose.feet;
  auto yaw=req_.pose.yawDegrees*std::numbers::pi/180.;
  auto along=delta.z*std::cos(yaw)-delta.x*std::sin(yaw);
  return along>0&&along<=5.9&&std::abs(delta.y)<1.1&&std::abs(delta.x*std::cos(yaw)+delta.z*std::sin(yaw))<.5;
 }
 bool tracking_{},pending_{},issued_{},second_{};
 std::uint64_t serial_{},stabVictim_{};
 // Keep action tickets unique across players, replacement states and phase changes.
 static inline std::atomic<std::uint64_t> nextSerial_{0};
 static std::uint64_t ticket(){
  auto id=nextSerial_.fetch_add(1,std::memory_order_relaxed)+1;
  if(!id)id=nextSerial_.fetch_add(1,std::memory_order_relaxed)+1;
  return id;
 }
 void invalidate(){missed_.clear();resolving_=0;stabVictim_=0;reserved_.reset();serial_=ticket();issued_=false;}
public:
 std::optional<unsigned> startingClip()const{
  if(tracking_&&pending_&&age_==0)return clip_;
  return {};
 }
 // A replacement can select the same clip before the first tick. Use
 // its action ticket, rather than clip presence, to dispatch animation once.
 std::optional<std::uint64_t> startingTicket()const{
  if(startingClip())return serial_;
  return {};
 }
 bool winding(preview::Identity actor,std::string_view weapon)const{
  if(!tracking_||actor!=req_.attacker||weapon!=req_.weapon)return false;
  double at=clockAt(age_);
  auto points=starts(clip_);
  if(points.empty())return at+1.e-8<arsenal::phases[clip_].preDelay;
  for(unsigned i=0;i<points.size();++i)
   if(at+1.e-8<ends(clip_)[i])return at+1.e-8<points[i];
  return false;
 }
 bool recovering(preview::Identity actor,std::string_view weapon)const{
  return tracking_&&actor==req_.attacker&&weapon==req_.weapon&&
   clockAt(age_)+1e-8<arsenal::phases[clip_].recovery;
 }
 // Rushing Tempo replaces only CAN_BASIC_ATTACK. Locomotion still
 // uses the original recovery value.
 bool skillLocked(preview::Identity actor,std::string_view weapon)const{
  return tracking_&&actor==req_.attacker&&weapon==req_.weapon&&skillWindowLocked(clip_,clockAt(age_));
 }
 // Re-activating a running innate skill still needs its own chain rule.
 bool innateLocked(preview::Identity actor,std::string_view weapon)const{
  return skillLocked(actor,weapon)||(clip_>=arsenal::tidal&&recovering(actor,weapon));
 }
 bool basicLocked(preview::Identity actor,std::string_view weapon)const{
  if(!recovering(actor,weapon))return false;
  return !arsenal::rushing(clip_)||clockAt(age_)+1e-8<.25;
 }
 // Equipment swaps retire an aged combo in begin(). Do not reject the
 // fresh input at an earlier recovery gate. Keep tick-zero pairing intact.
 bool basicLockedForEquipment(preview::Identity actor,std::string_view weapon,std::string_view offhand)const{
  if(age_&&req_.offhand&&*req_.offhand!=offhand)return false;
  return basicLocked(actor,weapon);
 }
 bool canTempo(preview::Identity actor,std::string_view weapon)const{
  if(!tracking_||actor!=req_.attacker||weapon!=req_.weapon||!playing())return false;
  auto& phase=arsenal::phases[clip_];
  return arsenal::followUp(phase.clip).has_value()&&clockAt(age_)+1e-8>=phase.contact;
 }
 double offset()const{return arsenal::draw(clip_)&&req_.kit.sheathed?innate::Battojutsu::skip:0.;}
 bool sharpSound()const{return tracking_&&(arsenal::rushing(clip_)||arsenal::draw(clip_)||
    arsenal::phases[clip_].clip.starts_with("biped/combat/uchigatana_sheath_"));}
 bool sheathSound()const{
  return pending_&&arsenal::draw(clip_)&&!offset()&&clockAt(age_)<.05-1e-8&&clockAt(age_+1)>=.05-1e-8;
 }
 bool reserve(preview::Identity actor,std::string_view weapon,std::uint64_t target){
  if(!age_||!basicLocked(actor,weapon)||target==actor.actor)return false;
  reserved_=Intent{target,age_};return true;
 }
 bool hasReservation()const{return reserved_.has_value();}
 bool resume(preview::Identity actor,std::string_view weapon,worldsword::ActorPose now,bool sprint=false,arsenal::Loadout kit={}){
  if(!reserved_)return false;
  if(!tracking_||actor!=req_.attacker||weapon!=req_.weapon||age_-reserved_->at>8||
     !worldsword::interpolate(req_.pose,now,1)){
   reserved_.reset();return false;
  }
  if(basicLocked(actor,weapon))return false;
  auto target=reserved_->target;reserved_.reset();
  return begin({actor,target,std::string(weapon),now,target==0,sprint,kit});
 }
 // AttackAnimation levels one and two cover windup and contact.
 bool canDeflect()const{
  return tracking_&&req_.kit.ochs&&clockAt(age_)+1e-8<arsenal::phases[clip_].contact;
 }
 bool playing()const{
  return tracking_&&clockAt(age_) < std::max(arsenal::phases[clip_].recovery,arsenal::phases[clip_].duration);
 }
 // An action can release movement and allow a combo well before
 // its final pose. Never replace a stationary follow-through with idle.
 bool showFollowThrough(bool moving,bool guarding)const{
  // The host samples [age-1,age] on the dispatch tick. Visible time
  // starts at the left endpoint, even though contact has advanced.
  return tracking_&&age_&&!moving&&!guarding&&
   clockAt(age_-1)+1e-8<std::max(arsenal::phases[clip_].recovery,arsenal::phases[clip_].duration);
 }
 double rate()const{return speed_;}
 unsigned spinCharge()const{return chargeTicks_;}
 std::uint64_t target()const{return tracking_?req_.target:0;}
 bool bladeSound()const{
  return tracking_&&clip_==arsenal::execute&&(age_==2||age_==6);
 }
 bool meteorSlam(meteor::Plan const& plan){
  if(!plan||!startingClip()||!req_.kit.air||!meteor::supported(weapons::classify(req_.weapon))||
     !arsenal::phases[clip_].clip.ends_with("_airslash"))return false;
  clip_=arsenal::slam;speed_=plan.rate;next_=0;
  return true;
 }
 enum class Fracture { none, dash, meteor };
 Fracture groundEvent()const{
  if(!tracking_||!age_)return Fracture::none;
  const bool slam=clip_==arsenal::slam;
  if(!slam&&arsenal::phases[clip_].clip!="biped/combat/greatsword_dash")return Fracture::none;
  double when=slam?.25:.4;
  if(clockAt(age_-1)+1.e-8>=when||clockAt(age_)+1.e-8<when)return Fracture::none;
  return slam?Fracture::meteor:Fracture::dash;
 }
 bool fracturesGround()const{return groundEvent()!=Fracture::none;}
 bool startsSwingSound()const{
  if(clip_==arsenal::slam)return false;
  if(arsenal::grapple(clip_))return false;
  if(!tracking_||!pending_)return false;
  if(multiPhase(clip_)){
   for(double start:starts(clip_))
    if(start==0.?age_==0:clockAt(age_)<=start+1e-8&&clockAt(age_+1)>start+1e-8)return true;
   return false;
  }
  auto delay=arsenal::phases[clip_].preDelay;
  return delay==0.?age_==0:clockAt(age_)<=delay+1e-8&&clockAt(age_+1)>delay+1e-8;
 }
 bool pending()const{return pending_;}
 bool tracking()const{return tracking_;}
 bool cancelIfMainhandChanged(std::string_view mainhand){
  if(!tracking_||req_.weapon==mainhand)return false;
  clear();return true;
 }
 bool cancelIfOffhandChanged(std::string_view offhand){
  if(!tracking_||!req_.offhand||*req_.offhand==offhand)return false;
  clear();return true;
 }
 void clear(){invalidate();req_={};next_=clip_=age_=chargeTicks_=contactPhase_=0;tracking_=pending_=false;}
 bool stabHit(Contact const& c,std::uint64_t victim){
  if(!tracking_||pending_||issued_||c.attacker!=req_.attacker||c.serial!=serial_||c.interval!=age_||c.clip!=arsenal::stab||
     clip_!=arsenal::stab||stabVictim_||!victim||victim==req_.attacker.actor)return false;
  stabVictim_=victim;return true;
 }
 std::uint64_t followTarget()const{
  return stabVictim_&&!recovering(req_.attacker,req_.weapon)?stabVictim_:0;
 }
 void cancelFollow(){stabVictim_=0;}
 bool rushingTempo(Request req){
  if(!canTempo(req.attacker,req.weapon)||req.kit.air||req.kit.mounted||req.target==req.attacker.actor||
     !worldsword::modelToWorld(req.pose))return false;
  auto next=arsenal::followUp(arsenal::phases[clip_].clip);
  if(!next)return false;
  // RESET_PLAYER_COMBO_COUNTER is false. Retain next_ across this cut.
  auto speed=arsenal::equippedSpeed(req.weapon,req.kit);
  speed_=std::clamp(std::round(1000.*speed/arsenal::phases[*next].basisAttackSpeed)/1000.,.1,4.);
  clip_=*next;struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  invalidate();age_=contactPhase_=chargeTicks_=0;pending_=true;second_=false;
  return true;
 }
 bool bladeReady(preview::Identity id,std::string_view weapon)const{
  if(!innateLocked(id,weapon))return true;
  return arsenal::bladeRush(clip_)&&clockAt(age_)+1e-8>=rush::cuts[clip_-arsenal::blade].chain;
 }
 bool bladeRush(Request req,unsigned cut,collision::Vec dest,bool grapple=false){
  if(cut>=rush::cuts.size()||!req.target||weapons::classify(req.weapon)!=weapons::Family::DAGGER||
     req.kit.off!=weapons::Family::DAGGER||!rush::inRange(req.pose.feet,dest)||
     !bladeReady(req.attacker,req.weapon))return false;
  return beginSkill(std::move(req),grapple?arsenal::grab:arsenal::blade+cut);
 }
 bool resolveGrab(Contact const& c,bool caught){
  if(clip_!=arsenal::grab||!consume(c))return false;
  clip_=caught?arsenal::execute:arsenal::miss;
  age_=0;pending_=true;invalidate();return true;
 }
 bool battojutsu(Request req){
  auto clip=req.sprint?arsenal::battoDash:arsenal::batto;
  return weapons::classify(req.weapon)==weapons::Family::UCHIGATANA&&beginSkill(std::move(req),clip);
 }
 bool graspingSpire(Request req){
  // The trident moveset uses Spire with either offhand. The host checks
  // for Riptide, Channeling and Loyalty before dispatching this skill.
  auto family=weapons::classify(req.weapon);
  return (family==weapons::Family::TRIDENT||(family==weapons::Family::SPEAR&&req.kit.off!=weapons::Family::SHIELD))&&
    beginSkill(std::move(req),arsenal::spire);
 }
 struct Pull {
  std::array<std::uint64_t,3> victims{};
  unsigned count{};
 };
 // Grasping Spire transitions at the timed server event. The outgoing
 // animation pulls only entities that actually took damage.
 Pull continueSpire(preview::Identity id,std::string_view item,weapons::Family off){
  Pull pull;
  if(!tracking_||clip_!=arsenal::spire)return pull;
  if(req_.attacker!=id||req_.weapon!=item||(weapons::classify(item)==weapons::Family::SPEAR&&off==weapons::Family::SHIELD)){clear();return pull;}
  if(!age_||clockAt(age_)+1e-8<innate::Spire::follow||clockAt(age_-1)+1e-8>=innate::Spire::follow)return pull;
  for(auto const& h:std::span(struck_[0]).first(3))
   if(h.victim&&h.timestamp)pull.victims[pull.count++]=h.victim;
  if(pull.count){
   invalidate();clip_=arsenal::spireFinish;struck_={};age_=0;pending_=true;
  }
  return pull;
 }
 bool relentless(Request req){
  return req.weapon=="epicfight:glove"&&beginSkill(std::move(req),arsenal::flurry);
 }
 bool dancingEdge(Request req){
  return req.weapon.starts_with("minecraft:")&&weapons::classify(req.weapon)==weapons::Family::SWORD&&
    req.kit.off==weapons::Family::SWORD&&beginSkill(std::move(req),arsenal::dance);
 }
 bool heartpiercer(Request req){
  return weapons::classify(req.weapon)==weapons::Family::SPEAR&&req.kit.off==weapons::Family::SHIELD&&
    beginSkill(std::move(req),arsenal::heart);
 }
private:
 bool beginSkill(Request req,unsigned skill){
  if(!req.attacker.actor||req.kit.air||req.kit.mounted||req.target==req.attacker.actor||
     !worldsword::modelToWorld(req.pose)||(skill!=arsenal::grab&&!arsenal::bladeRush(skill)&&innateLocked(req.attacker,req.weapon)))return false;
  auto speed=arsenal::equippedSpeed(req.weapon,req.kit);
  clear();struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  speed_=(arsenal::revelation(skill)||arsenal::tsunami(skill)||skill==arsenal::thunder||arsenal::grapple(skill)||arsenal::bladeRush(skill)||arsenal::draw(skill))?1.:std::clamp(std::round(1000.*speed/arsenal::phases[skill].basisAttackSpeed)/1000.,.1,4.);
  clip_=skill;tracking_=pending_=true;second_=false;
  return true;
 }
public:
 bool revelation(Request req){
  if(!req.target)return false;
  using enum weapons::Family;
  auto f=weapons::classify(req.weapon);
  bool heavy=f==GREATSWORD||f==LONGSWORD||f==TACHI;
  return beginSkill(std::move(req),heavy?arsenal::counterHeavy:arsenal::counter);
 }
 bool sharpStab(Request req){
  if(!req.attacker.actor||req.kit.air||req.kit.mounted||req.target==req.attacker.actor||
     weapons::classify(req.weapon)!=weapons::Family::LONGSWORD||req.kit.off!=weapons::Family::SHIELD||
     !worldsword::modelToWorld(req.pose)||innateLocked(req.attacker,req.weapon))return false;
  clear();struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  // The Forge constructor has no BASIS_ATTACK_SPEED property. AttackAnimation
  // uses the complete clip duration, including the portion after recovery.
  clip_=arsenal::sharp;
  auto speed=arsenal::equippedSpeed(req_.weapon,req_.kit);
  speed_=std::clamp(std::round(arsenal::phases[clip_].duration*speed*1000.)/1000.,.1,4.);
  tracking_=pending_=true;second_=false;
  return true;
 }
 bool tsunami(Request req){
  return req.weapon=="minecraft:trident"&&beginSkill(std::move(req),arsenal::tidal);
 }
 bool reinforced(Request req){
  return req.weapon=="minecraft:trident"&&beginSkill(std::move(req),arsenal::tidalWet);
 }
 bool wrathfulLightning(Request req){
  return req.weapon=="minecraft:trident"&&beginSkill(std::move(req),arsenal::thunder);
 }
 // InTimeEvent at 0.35, independent of the blade hitting anything.
 bool summonsThunder()const{
  return tracking_&&clip_==arsenal::thunder&&age_&&clockAt(age_-1)+1e-8<.35&&clockAt(age_)+1e-8>=.35;
 }
 bool guillotine(Request req){
  if(!req.attacker.actor||req.kit.air||req.kit.mounted||req.target==req.attacker.actor||
     weapons::classify(req.weapon)!=weapons::Family::AXE||!worldsword::modelToWorld(req.pose)||
     innateLocked(req.attacker,req.weapon))return false;
  clear();struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  speed_=1.;clip_=arsenal::guillotine;
  tracking_=pending_=true;second_=false;
  return true;
 }
 bool sweepingEdge(Request req){
  if(!req.attacker.actor||req.kit.air||req.kit.mounted||req.target==req.attacker.actor||
     !arsenal::singleSword(req.weapon,req.kit.off)||!worldsword::modelToWorld(req.pose)||
     innateLocked(req.attacker,req.weapon))return false;
  auto move=arsenal::select(req.weapon,req.kit,0,false);
  if(!move)return false;
  clear();struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  speed_=move->speed;clip_=arsenal::edge;
  tracking_=pending_=true;second_=false;
  return true;
 }
 bool whirlwind(Request req,unsigned ticks){
  if(ticks<=innate::Whirlwind::minimum||ticks>innate::Whirlwind::full||
     !req.attacker.actor||req.kit.air||req.kit.mounted||req.target||!req.sweepOnly||
     weapons::classify(req.weapon)!=weapons::Family::GREATSWORD||
     !worldsword::modelToWorld(req.pose)||innateLocked(req.attacker,req.weapon))return false;
  clear();struck_={};req.sprint=false;req_=std::move(req);
  speed_=innate::Whirlwind::speed(ticks);clip_=arsenal::spin;chargeTicks_=ticks;
  tracking_=pending_=true;second_=false;
  return true;
 }
 bool eviscerate(Request req,bool follow=false){
  if(!req.attacker.actor||req.target==req.attacker.actor||req.kit.air||req.kit.mounted||
     weapons::classify(req.weapon)!=weapons::Family::DAGGER||req.kit.off==weapons::Family::DAGGER||
     !worldsword::modelToWorld(req.pose)||innateLocked(req.attacker,req.weapon))return false;
  if(follow&&(!followTarget()||req.target!=followTarget()||req.attacker!=req_.attacker||req.weapon!=req_.weapon))return false;
  if(!follow&&stabVictim_)return false;
  auto move=arsenal::select(req.weapon,req.kit,0,false);
  if(!move)return false;
  clear();struck_={};req.sprint=false;req.sweepOnly=!req.target;req_=std::move(req);
  speed_=move->speed;clip_=follow?arsenal::cut:arsenal::stab;
  tracking_=pending_=true;second_=false;
  return true;
 }
 bool begin(Request req){
  if(!req.attacker.actor||(!req.target)!=req.sweepOnly||req.target==req.attacker.actor||!arsenal::select(req.weapon,req.kit,0,req.sprint)||!worldsword::modelToWorld(req.pose)){clear();return false;}
  const bool offhandChanged=req_.offhand&&req.offhand&&*req_.offhand!=*req.offhand;
  // A target callback for an accepted sweep cannot become a fresh action
  // merely because equipment or dimension changed before tick one.
  if(tracking_&&!age_&&req_.sweepOnly&&req.target&&
     (req.attacker!=req_.attacker||req.weapon!=req_.weapon||offhandChanged)){clear();return false;}
  // Input may arrive before the next host tick checks equipment. Retire
  // the previous combo before a same-family offhand swap can hide it.
  if(tracking_&&(req.attacker!=req_.attacker||req.weapon!=req_.weapon||offhandChanged||age_>timeout()))clear();
  if(stabVictim_||(tracking_&&!age_&&(arsenal::revelation(clip_)||clip_==arsenal::stab||clip_==arsenal::cut||clip_==arsenal::edge||arsenal::tsunami(clip_)||clip_==arsenal::thunder||clip_==arsenal::guillotine||clip_==arsenal::sharp||arsenal::rushing(clip_)||arsenal::bladeRush(clip_)||arsenal::grapple(clip_)||arsenal::draw(clip_)||clip_==arsenal::spire||clip_==arsenal::spireFinish||multiPhase(clip_))))return false;
  // A paired target event before tick one narrows the same action.
  if(tracking_&&!age_&&req_.sweepOnly&&req.target){
   if(req.offhand&&cancelIfOffhandChanged(*req.offhand))return false;
   // The swing has already selected its clip, speed and style. The paired
   // target event can narrow the query, but cannot replace the accepted
   // equipment or motion snapshot with a later observation.
   req_.target=req.target;req_.sweepOnly=false;return true;
  }
  if(basicLocked(req.attacker,req.weapon))return false;
  // Changing stance can select a different combo array for the
  // same mainhand. Finish the old recovery before resetting the index.
  if(tracking_){
   auto family=weapons::classify(req.weapon);
   auto style=[&](arsenal::Loadout kit){return weapons::style(family,kit.off,{.sheathed=kit.sheathed,.ochs=kit.ochs});};
   if(style(req_.kit)!=style(req.kit)||req_.kit.mounted!=req.kit.mounted)next_=0;
  }
  auto move=arsenal::select(req.weapon,req.kit,next_,req.sprint);
  if(!move)return false;
  req_=std::move(req);
  chargeTicks_=contactPhase_=0;struck_={};
  clip_=move->clip;next_=move->next;speed_=move->speed;
  invalidate();age_=0;tracking_=pending_=true;second_=false;return true;
 }
 // Call once per server player tick. Consume each interval even when the
 // adapter fails; never catch up or reuse a rejected contact.
 std::optional<Contact> tick(preview::Identity id,std::string_view weapon,worldsword::ActorPose now){
  if(!tracking_)return {};
  // Native contact resolution is synchronous. If the preceding interval
  // never completed, its damage outcome is unknown; cancel the action
  // rather than allow another native hit or retain a stuck reservation.
  if(resolving_){clear();return {};}
  issued_=false;
  if(id!=req_.attacker||weapon!=req_.weapon||!worldsword::interpolate(req_.pose,now,1,drawStep(now)||clip_==arsenal::slam)){clear();return {};}
  auto old=req_.pose;req_.pose=now;
  if(age_>timeout()&&!playing()){clear();return {};}
  auto from=clockAt(age_);++age_;
  auto to=clockAt(age_);
  if(!pending_)return {};
  auto phase=arsenal::phases[clip_];
  // GrapplingTryAnimation tests just the last interval at natural end.
  // GrapplingAttackAnimation strikes only its captive at the time boundary.
  if(arsenal::grapple(clip_)){
   if(clip_==arsenal::miss){pending_=false;return {};}
   double event=clip_==arsenal::grab?phase.duration:phase.contact;
   if(clip_==arsenal::grab){
    // HostPlayerTick commits the new action after movement. Its first
    // physical interval runs on the next tick. End the try only after
    // movement has sampled the final Coord, using the actual two poses.
    if(from+1e-8<event)return {};
    from=clockAt(age_-2);
   }else if(to+1e-8<event)return {};
   pending_=false;issued_=true;
   return Contact{req_.target,clip_,from,event,old,now,serial_,age_,weapons::Family::DAGGER,1.,0,1,req_.attacker};
  }
  if(multiPhase(clip_)){
   while(contactPhase_<ends(clip_).size()&&from>=ends(clip_)[contactPhase_]-1e-8)++contactPhase_;
   if(contactPhase_>=ends(clip_).size()){pending_=false;return {};}
   phase.preDelay=starts(clip_)[contactPhase_];phase.contact=ends(clip_)[contactPhase_];
  }
  if(phase.clip=="biped/combat/dagger_dual_auto4"&&from>=.2-1e-8&&!second_){
   second_=true;invalidate();
  }
  if(second_){phase.preDelay=.2;phase.contact=.3;}
  // AttackAnimation.linkTick can already collide on a zero-windup
  // opener. Keep one hit ledger through the link and the clip.
  bool linking=phase.preDelay==0.&&to<=1e-8;
  double sampleSpeed=(to-from)*20.;
  if(linking){
   from=(age_-1)*speed_/20.;to=age_*speed_/20.;
   sampleSpeed=speed_;
  }else if(from==0.&&to>0.)sampleSpeed=speed_;
  auto lo=std::max(from,phase.preDelay),hi=std::min(to,phase.contact);
  if(!linking&&(!multiPhase(clip_)||contactPhase_+1==ends(clip_).size())&&to>=phase.contact-1e-8&&(phase.clip!="biped/combat/dagger_dual_auto4"||second_))pending_=false;
  if(hi-lo<=1e-8)return {};
  // AttackAnimation clips the animation window only. MultiCollider still
  // interpolates the entity's previous and current tick poses over [0,1].
  // The full tick displacement was checked on entry, before advancing age.
  issued_=true;
  return Contact{req_.target,clip_,lo,hi,old,now,serial_,age_,weapons::classify(req_.weapon),sampleSpeed,second_?1u:contactPhase_,arsenal::targets(req_.weapon,req_.kit.off,clip_),req_.attacker};
 }
 // A contact from an earlier tick, cancelled request, or already consumed
 // interval cannot be replayed. The last contact interval remains valid
 // even though pending_ has become false at its end.
 // A swing can touch several distinct mobs over multiple server ticks.
 // Record the last successful phase separately from the per-phase hit limit.
 bool claim(Contact const& c,std::uint64_t victim,ThrustHit& previous){
  previous={};
  // Only one native damage call may own this state's reservation at a time.
  // A reentrant claim for a different victim must not overwrite resolving_.
  if(resolving_||!tracking_||!issued_||c.attacker!=req_.attacker||c.serial!=serial_||c.interval!=age_||c.target!=req_.target||
     c.phase!=(second_?1u:contactPhase_)||c.phase>=struck_.size()||c.clip!=clip_||!victim||victim==req_.attacker.actor)return false;
  auto limit=arsenal::targets(req_.weapon,req_.kit.off,clip_);
  if(!limit||limit>struck_[0].size()||limit!=c.limit)return false;
  if(missedPhase_!=c.phase){missed_.clear();missedPhase_=c.phase;}
  if(std::find(missed_.begin(),missed_.end(),victim)!=missed_.end())return false;
  auto& list=struck_[c.phase];
  for(auto const& hit:list)if(hit.victim==victim)return false;
  for(auto& hit:std::span(list).first(limit))if(!hit.victim){
   resolving_=hit.victim=victim;
   for(unsigned i=0;i<c.phase;++i)for(auto const& h:struck_[i])
    if(h.victim==victim&&h.timestamp)previous=h;
   return true;
  }
  return false;
 }
 // Revalidation can call native code after a claim. Confirm the same
 // action still owns the reservation immediately before replaying damage.
 bool ownsClaim(Contact const& c,std::uint64_t victim)const{
  return tracking_&&issued_&&c.attacker==req_.attacker&&c.serial==serial_&&c.interval==age_&&
     c.phase==(second_?1u:contactPhase_)&&c.phase<struck_.size()&&c.clip==clip_&&
     victim&&resolving_==victim&&c.target==req_.target&&c.limit==arsenal::targets(req_.weapon,req_.kit.off,clip_);
 }
 // Reserve before calling native damage to protect against re-entry.
 // AttackResult.shouldCount is true for both successful and blocked hits.
 bool resolve(Contact const& c,std::uint64_t victim,bool counts){
  if(!ownsClaim(c,victim))return false;
  for(auto& hit:struck_[c.phase])if(hit.victim==victim){
   resolving_=0;
   if(!counts){
    missed_.push_back(victim);
    hit={};
   }else if(c.limit==1&&!multiPhase(clip_))return consume(c);
   return true;
  }
  return false;
 }
 void record(Contact const& c,std::uint64_t victim,std::uint64_t timestamp){
  if(c.phase>=(clip_==arsenal::spire?1u:starts(clip_).size())||c.attacker!=req_.attacker||c.serial!=serial_||c.interval!=age_||c.clip!=clip_)return;
  for(auto& hit:struck_[c.phase])if(hit.victim==victim)hit.timestamp=timestamp;
 }
 bool consume(Contact const& c){
  if(!tracking_||!issued_||c.attacker!=req_.attacker||c.serial!=serial_||c.interval!=age_||c.target!=req_.target||c.clip!=clip_)return false;
  if(multiPhase(clip_)||arsenal::draw(clip_)||clip_==arsenal::spire||clip_==arsenal::spireFinish||clip_==arsenal::edge||clip_==arsenal::sharp||arsenal::rushing(clip_))return false;
  if(arsenal::phases[clip_].clip=="biped/combat/dagger_dual_auto4"&&!second_){
   second_=true;invalidate();
  }else{pending_=false;issued_=false;}
  return true;
 }
};
// Fixed-capacity host table. Only active/recovering combos reserve a slot.
// A connected player who stops attacking must not exhaust the table forever.
// Callers serialize access and retain no slot pointer across unlocks.
template<std::size_t Capacity=32> class Slots {
 using Time=std::chrono::steady_clock::time_point;
public:
 struct Slot {preview::Identity identity{};State state;ThrustHit thrust;Time last{};};
private:
 std::array<Slot,Capacity> slots_{};
 static void retire(Slot& slot){
  slot.state.clear();slot.thrust={};slot.identity={};slot.last={};
 }
public:
 // Death invalidates any outstanding action for this actor, even if
 // the dead player is not the local client or has changed dimension.
 void retireActor(std::uint64_t actor){
  if(!actor)return;
  for(auto& slot:slots_)if(slot.identity.actor==actor)retire(slot);
 }
 Slot* find(preview::Identity id,bool create,Time now){
  if(!id.actor)return nullptr;
  Slot* free=nullptr;Slot* match=nullptr;
  for(auto& slot:slots_){
   if(slot.identity.actor&&(!slot.state.tracking()||
      now-slot.last>std::chrono::seconds(5)||
      (slot.identity.actor==id.actor&&slot.identity.dimension!=id.dimension))){
    // Cancel the old ticket before making the slot available again.
    retire(slot);
   }
   if(slot.identity==id)match=&slot;
   if(!slot.identity.actor&&!free)free=&slot;
  }
  if(match){match->last=now;return match;}
  if(!create||!free)return nullptr;
  free->identity=id;free->thrust={};free->last=now;return free;
 }
};
inline bool sample(Contact const& c,rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,rig::Sample& scratch,sweep::Samples& boxes){
 if(c.clip>=arsenal::phases.size()||c.to<=c.from)return false;
 auto world=[&](float,double fraction)->std::optional<pose::Matrix>{
  auto p=worldsword::interpolate(c.before,c.after,fraction,c.clip==arsenal::battoDash||c.clip==arsenal::slam);
  return p?worldsword::modelToWorld(*p):std::nullopt;
 };
 auto phase=arsenal::phases[c.clip];
 if(c.clip==arsenal::grab){phase.preDelay=c.from;phase.contact=c.to;}
 if(multiPhase(c.clip)){
  if(c.phase>=starts(c.clip).size())return false;
  phase.preDelay=starts(c.clip)[c.phase];phase.contact=ends(c.clip)[c.phase];
 }
 if(phase.clip=="biped/combat/dagger_dual_auto4"&&c.from>=.2-1e-8){phase.preDelay=.2;phase.contact=.3;}
 return sweep::collect(r,clip,tool,phase,c.from,c.to,c.speed,0,world,scratch,boxes,c.family);
}
inline bool overlaps(sweep::Samples const& boxes,collision::Box target){
 if(!collision::finite(target.center)||!collision::validHalf(target.half))return false;
 for(auto const& box:boxes.view())if(collision::intersects(box,target))return true;
 return false;
}
inline bool touches(Contact const& c,rig::Rig const& r,rig::BoundClip const& clip,std::size_t tool,collision::Box target,rig::Sample& scratch,sweep::Samples& boxes){
 return sample(c,r,clip,tool,scratch,boxes)&&overlaps(boxes,target);
}
// TRACE_TARGET_DISTANCE for a level, one-handed dash. Reduce travel
// according to the initial aim and combined widths, never extend reach.
inline double dashScale(worldsword::ActorPose actor,collision::Box target,double actorWidth,double travel,double reach=0.){
 auto delta=target.center-actor.feet;
 auto range=std::hypot(delta.x,delta.z);
 if(!std::isfinite(range)||range<1e-6||travel<=0)return 0.;
 auto yaw=actor.yawDegrees*std::numbers::pi/180.;
 auto facing=std::clamp((delta.z*std::cos(yaw)-delta.x*std::sin(yaw))/range,0.,1.);
 auto clearance=std::max(0.,range-.7*(actorWidth+2*target.half.x)-reach);
 return std::min(1.,std::lerp(1.,clearance/travel,facing));
}
// HostPlayerTick accepts an attack after movement and evaluates hit
// interval one immediately. Count that tick in both movement clocks
// when it falls entirely inside a stationary blend. Scripted routes,
// grapples and skills have their own launch and end conditions.
constexpr unsigned initialMovementAge(unsigned clip,double rate){
 if((clip>=arsenal::tidal&&!arsenal::revelation(clip))||rate<=0.)return 0;
 return rate*.05<=arsenal::phases[clip].blend+1e-8?1:0;
}
constexpr bool drawTickReady(bool host,unsigned age,unsigned hostAge){
 return host||age<hostAge;
}
// Only supply the part of this step that normal player movement has
// not already delivered. Never drag an actor back to an earlier position.
inline double forwardStep(double planned,double previous,double actual,bool finalTick,bool thrust=false,bool spin=false,bool drawDash=false){
 if(finalTick||!std::isfinite(planned)||!std::isfinite(previous)||!std::isfinite(actual))return 0.;
 // Limit late compensation on a missed motion sample. Never bank
 // travel against a wall or apply a correction on the release tick.
 // Use raw coordinates for the uchigatana. Never reapply a distance
 // that was consumed by a wall on an earlier tick.
 if(drawDash)return std::clamp(planned-std::max(previous,actual),0.,5.9);
 double remaining=planned-actual;
 double allowance=std::max(0.,planned-previous)+.14;
 // Both reference clips move 1.674514 blocks during the first 50 ms.
 // Let the physics engine resolve obstacles during this one impulse.
 return std::clamp(remaining,0.,std::min(spin?3.4:thrust?1.675:.65,allowance));
}
// Normal ground drag leaves part of a supplied impulse on the next
// simulation frame. Remove only a smaller, collinear remainder once
// physics has consumed the step. Keep new forces and vertical motion.
inline bool spentImpulse(double x,double z,double vx,double vz){
 auto step2=x*x+z*z,velocity2=vx*vx+vz*vz;
 return step2>1e-8&&velocity2<step2&&vx*x+vz*z>0.&&
        std::abs(vx*z-vz*x)<step2*1e-4;
}
// HitEntityList.DISTANCE compares entity positions, regardless of eye or box height.
inline collision::Vec sweepOffset(collision::Box box,collision::Vec feet){
 auto delta=box.center-feet;
 delta.y-=box.half.y;
 return delta;
}
template<class Actor> bool sameVehicle(Actor* actor,Actor* other){
 auto root=[](Actor* a){
  for(unsigned depth=0;depth<32;++depth){
   auto* next=a->getVehicle();
   if(!next)return a;
   a=next;
  }
  return static_cast<Actor*>(nullptr);
 };
 auto* a=root(actor);auto* b=root(other);
 return !a||!b||a==b;
}
// The retained Eviscerate victim must still satisfy the identity and
// mount rules shared with native contact. Range and visibility are tested
// at contact, not when the second animation is scheduled.
template<class Actor> bool validVictim(Actor* actor,Actor* other){
 return actor&&other&&actor!=other&&other->isAlive()&&other->hasRuntimeID()&&
        !other->isPlayer()&&other->getDimensionId()==actor->getDimensionId()&&
        !sameVehicle(actor,other);
}
struct Nearest {
 std::uint64_t id{};
 double distance{};
 void consider(std::uint64_t candidate,collision::Vec offset){
  auto d=collision::dot(offset,offset);
  if(candidate&&std::isfinite(d)&&(!id||d<distance||(d==distance&&candidate<id))){
   id=candidate;distance=d;
  }
 }
};
}
