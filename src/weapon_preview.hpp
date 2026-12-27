#pragma once
#include "weapons.hpp"
#include "rig.hpp"
#include "preview.hpp"
namespace epic::weaponpreview {
struct Entry {std::string name;rig::BoundClip pose;double duration{},recovery{};};
struct Sequence {weapons::Family family;weapons::Style style;std::array<unsigned,4> ids{};unsigned count{};};
class Catalog {
 std::vector<Entry> entries_;
 std::vector<Sequence> sequences_;
public:
 unsigned rejected{};
 auto const& entries()const{return entries_;}
 auto const& sequences()const{return sequences_;}
 std::optional<unsigned> find(std::string_view name)const{
  name=weapons::asset(name);
  for(unsigned i=0;i<entries_.size();++i)if(entries_[i].name==name)return i;
  return {};
 }
 bool add(rig::Rig const& r,cache::Clip const& clip){
  if(find(clip.name))return true;
  auto bound=rig::bind(r,clip);if(!bound){++rejected;return false;}
  double duration=0;
  for(auto const& track:bound->tracks)for(auto const& key:track)duration=std::max(duration,key.time);
  for(auto const& key:bound->coord)duration=std::max(duration,key.time);
  double recovery=duration;
  for(auto const& s:reference::swordActions)if(s.clip==clip.name){duration=s.duration;recovery=s.recovery;}
  // The Java ghost standby track is 69.7167s. It is used only by the
  // Wither controller, never by the 60s player snapshot timeline.
  double limit=r.name=="entity/wither"&&clip.name=="wither/ghost_stand"?70.:60.;
  if(!std::isfinite(duration)||duration>limit||entries_.size()>=cache::maxClips){++rejected;return false;}
  // Static hold poses are valid assets; not eligible as timed attacks.
  rig::Sample scratch;
  for(unsigned i=0;i<=12;++i)if(!rig::evaluate(r,*bound,static_cast<float>(duration*i/12.),scratch)){++rejected;return false;}
  entries_.push_back({clip.name,std::move(*bound),duration,recovery});return true;
 }
 void buildSequences(){
  sequences_.clear();
  for(auto const& c:weapons::combos){
   if(!c.count)continue;
   Sequence s{c.family,c.style,{},static_cast<unsigned>(c.count)};
   bool ok=true;
   for(unsigned i=0;i<s.count;++i){
    auto id=find(c.basic[i]);if(!id||entries_[*id].duration<=0){ok=false;break;}s.ids[i]=*id;
   }
   if(ok)sequences_.push_back(s);
  }
 }
 Sequence const* select(weapons::Family family,weapons::Style style)const{
  for(auto const& s:sequences_)if(s.family==family&&s.style==style)return &s;
  return nullptr;
 }
 Sequence const* select(std::string_view item,std::string_view offhand={},weapons::StyleContext context={})const{
  auto f=weapons::classify(item);
  return select(f,weapons::style(f,weapons::classify(offhand),context));
 }
 enum class AttackEvent {dash,air,mount};
 std::optional<unsigned> attack(weapons::Family family,weapons::Style style,AttackEvent event)const{
  auto c=weapons::combo(family,event==AttackEvent::mount?weapons::Style::MOUNT:style);
  if(!c)return {};
  auto path=event==AttackEvent::dash?c->dash:event==AttackEvent::air?c->air:c->mount;
  if(path.empty())return {};
  auto id=find(path);if(!id||entries_[*id].duration<=0)return {};
  return id;
 }
 // Only exact registered event and variant. Missing data stays vanilla.
 std::optional<unsigned> motion(weapons::Family family,weapons::Style style,std::string_view event,unsigned variant=0)const{
  auto m=weapons::motion(family,style,event);
  if(!m||variant>=m->count)return {};
  return find(m->variants[variant]);
 }
};
class Clock {
 preview::Identity id_{};Sequence const* sequence_{};unsigned current_{},next_{},age_{};
 static unsigned timeout(Entry const& e){return std::max(preview::comboTimeoutTicks,static_cast<unsigned>(std::ceil(e.duration*20.-1e-5))+4);}
public:
 bool active()const{return sequence_!=nullptr;}
 bool recovering(preview::Identity id)const{
  return active()&&id==id_&&current_<reference::swordActions.size()&&
   static_cast<double>(age_)/20.+1e-6<reference::swordActions[current_].recovery;
 }
 bool startAction(preview::Identity id,Sequence const* seq,unsigned clip){
  if(!seq||!seq->count)return false;
  id_=id;sequence_=seq;current_=clip;age_=0;next_=0;return true;
 }
 // Align an integrated-host acceptance, including reserved attacks,
 // without replaying vanilla input or advancing the damage clock.
 bool align(preview::Identity id,Sequence const* seq,unsigned clip,bool force){
  if(!seq||seq->count!=3||clip>=reference::swordActions.size())return false;
  if(!force&&sequence_==seq&&id==id_&&current_==clip&&age_<=2)return false;
  id_=id;sequence_=seq;current_=clip;age_=0;
  next_=clip==reference::dash?0:(clip+1)%3;
  return true;
 }
 // Publish the first pose synchronously at accepted swing time without
 // advancing the tick-based recovery or contact clock.
 std::optional<preview::Frame> initial(Catalog const& cat)const{
  if(!active()||age_!=0||current_>=cat.entries().size())return {};
  return preview::Frame{current_,0.f,cat.entries()[current_].duration};
 }
 void clear(){id_={};sequence_=nullptr;current_=next_=age_=0;}
 bool swing(preview::Identity id,Sequence const* seq,Catalog const& cat,std::optional<unsigned> special={}){
  if(!id.actor||!seq||!seq->count||seq->count>seq->ids.size()){clear();return false;}
  if(id!=id_||seq!=sequence_)clear();
  auto const& entries=cat.entries();
  for(unsigned i=0;i<seq->count;++i)if(seq->ids[i]>=entries.size()){clear();return false;}
  if(special&&(*special>=entries.size()||entries[*special].duration<=0)){clear();return false;}
  if(active()&&age_>timeout(entries[current_]))clear();
  if(active()&&static_cast<double>(age_)/20.+1e-6<entries[current_].recovery)return false;
  id_=id;sequence_=seq;
  if(special){current_=*special;next_=0;}else{current_=seq->ids[next_];next_=(next_+1)%seq->count;}
  age_=0;return true;
 }
 std::optional<preview::Frame> tick(preview::Identity id,Sequence const* seq,Catalog const& cat){
  if(!active()||!id.actor||id!=id_||seq!=sequence_){clear();return {};}
  auto const& entries=cat.entries();if(current_>=entries.size()){clear();return {};}
  auto const& e=entries[current_];if(age_>timeout(e)){clear();return {};}
  // The accepted swing already publishes sample zero. Complete the first
  // tick at .05 seconds so the fallback sweep covers [0,.05].
  double seconds=static_cast<double>(++age_)/20.;
  if(seconds>e.duration+1e-6)return {};
  return preview::Frame{current_,static_cast<float>(seconds),e.duration};
 }
};
}
