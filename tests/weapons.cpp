#include "weapons.hpp"
#include "weapon_preview.hpp"
#include "render_snapshot.hpp"
#include <cassert>
using namespace epic::weapons;
int main(){
 static_assert(combos.size()==27&&motions.size()==108&&skills.size()==15);
 static_assert(classify("minecraft:diamond_sword")==Family::SWORD);
 static_assert(classify("minecraft:copper_axe")==Family::AXE);
 static_assert(classify("epicfight:diamond_dagger")==Family::DAGGER);
 static_assert(classify("tacz:diamond_sword")==Family::unknown);
 static_assert(classify("epicfight:uchigatana_sheath")==Family::unknown);
 static_assert(classify("minecraft:air")==Family::FIST);
 static_assert(style(Family::SPEAR,Family::SHIELD)==Style::ONE_HAND);
 static_assert(style(Family::SWORD,Family::SWORD)==Style::TWO_HAND);
 static_assert(combo(Family::DAGGER,Style::TWO_HAND)->count==4);
 static_assert(combo(Family::SWORD,Style::ONE_HAND)->count==3);
 static_assert(combo(Family::SPEAR,Style::MOUNT)->mount=="biped/combat/spear_mount_attack");
 static_assert(motion(Family::BOW,Style::ONE_HAND,"AIM")->count==4);
 static_assert(motion(Family::LONGSWORD,Style::TWO_HAND,"IDLE")->variants[0]=="biped/living/hold_longsword");
 for(auto const& c:combos){assert(c.count<=4);if(c.style==Style::MOUNT){assert(!c.mount.empty()&&!c.count);}else{assert(c.count&&!c.dash.empty()&&!c.air.empty());}}
 auto a=audit([](auto p){return !expectedMissing(p);});assert(a.missing==2&&a.knownMissing==2);
 auto b=audit([](auto){return false;});assert(b.missing==b.references&&b.knownMissing==2);
 // Synthetic local cache: verify source binding, sword parity, independent
 // combo state, missing-clip rejection, and non-sword render duration.
 epic::rig::Rig rig;epic::rig::Joint root;root.name="Root";root.sourceId=0;rig.joints.push_back(root);
 epic::weaponpreview::Catalog cat;
 auto make=[](std::string_view name,double duration){
  epic::cache::Clip clip;clip.name=name;epic::cache::Track track;track.name="Root";
  epic::cache::Key k;k.encoding=epic::cache::Encoding::trs;k.values[3]=1;k.values[7]=k.values[8]=k.values[9]=1;
  track.keys.push_back(k);k.seconds=duration;track.keys.push_back(k);clip.tracks.push_back(track);return clip;
 };
 for(auto const& phase:epic::reference::sword)assert(cat.add(rig,make(phase.clip,.6)));
 assert(cat.add(rig,make("biped/combat/axe_auto1",.8)));
 assert(cat.add(rig,make("biped/combat/axe_auto2",1.2)));
 auto bad=make("bad",.5);bad.tracks[0].name="Unmatched";assert(!cat.add(rig,bad));
 assert(cat.add(rig,make("biped/combat/sword_dash",.7)));
 assert(cat.add(rig,make("biped/combat/sword_airslash",.5)));
 assert(cat.add(rig,make("biped/combat/sword_mount_attack",.9)));
 assert(cat.add(rig,make("biped/living/hold_dual",0)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto1",.6)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto2",.6)));
 assert(cat.add(rig,make("biped/combat/sword_dual_auto3",.6)));
 cat.buildSequences();
 auto dual=cat.select("minecraft:iron_sword","minecraft:diamond_sword");
 assert(dual&&dual->style==Style::TWO_HAND&&dual->count==3);
 assert(cat.select("minecraft:iron_sword","tacz:iron_sword")->style==Style::ONE_HAND);
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash)==cat.find("biped/combat/sword_dash"));
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::air)==cat.find("biped/combat/sword_airslash"));
 assert(cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::mount)==cat.find("biped/combat/sword_mount_attack"));
 assert(!cat.attack(Family::AXE,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash));
 auto hold=cat.motion(Family::SWORD,Style::TWO_HAND,"IDLE");
 assert(hold&&cat.entries()[*hold].duration==0);
 assert(!cat.motion(Family::SWORD,Style::TWO_HAND,"IDLE",1));
 assert(!cat.motion(Family::SWORD,Style::ONE_HAND,"UNREGISTERED"));
 auto sword=cat.select("minecraft:iron_sword");auto axe=cat.select("minecraft:iron_axe");
 assert(sword&&axe&&!cat.select("tacz:iron_sword")&&!cat.select("minecraft:iron_hoe"));
 epic::weaponpreview::Clock clock;epic::preview::Identity id{42,0};
 assert(!clock.initial(cat));assert(clock.swing(id,sword,cat));
 auto initial=clock.initial(cat);assert(initial&&initial->clip==0&&initial->seconds==0.f);
 assert(clock.initial(cat));assert(!clock.swing(id,sword,cat));
 for(unsigned i=1;i<=8;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==0&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(!clock.initial(cat));assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==1);
 for(unsigned i=1;i<=8;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==1&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==2);
 for(unsigned i=1;i<=12;++i){auto f=clock.tick(id,sword,cat);assert(f&&f->clip==2&&std::abs(f->seconds-i/20.)<1e-6);}
 assert(clock.swing(id,sword,cat));assert(clock.initial(cat)->clip==0);
 assert(!clock.tick(id,axe,cat));assert(clock.swing(id,axe,cat));
 auto f=clock.tick(id,axe,cat);assert(f&&f->clip==3&&std::abs(f->duration-.8)<1e-6);
 assert(!clock.swing(id,axe,cat));
 for(unsigned i=1;i<16;++i)assert(clock.tick(id,axe,cat));
 assert(clock.swing(id,axe,cat));assert(clock.tick(id,axe,cat)->clip==4);
 assert(!clock.tick({42,1},axe,cat));
 auto dash=cat.attack(Family::SWORD,Style::ONE_HAND,epic::weaponpreview::Catalog::AttackEvent::dash);
 assert(dash&&clock.swing(id,sword,cat,dash));
 auto dashFrame=clock.tick(id,sword,cat);
 assert(dashFrame&&dashFrame->clip==*dash);
 assert(!clock.swing(id,sword,cat));
 for(unsigned i=1;i<14;++i)assert(clock.tick(id,sword,cat)->clip==*dash);
 assert(clock.swing(id,sword,cat));assert(clock.tick(id,sword,cat)->clip==0);
 assert(!clock.tick(id,dual,cat));assert(clock.swing(id,dual,cat));
 assert(clock.tick(id,dual,cat)->clip==dual->ids[0]);
 assert(!clock.swing(id,dual,cat,999999u));assert(!clock.active());
 epic::render::Mailbox box;epic::render::Frame frame;std::array<epic::pose::Matrix,1> skin{};
 auto now=epic::render::Time{}+std::chrono::seconds(1);
 assert(box.publish(id,1,{4,1.1f,1.2},skin,now));
 assert(box.read(id,1,now,frame));
 assert(epic::render::renderTime(frame,now));
 assert(!box.publish(id,1,{4,1.3f,1.2},skin,now));
 assert(!box.publish(id,1,{4,0,0},skin,now));
}
