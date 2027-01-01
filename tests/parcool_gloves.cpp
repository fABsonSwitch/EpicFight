#include "arsenal.hpp"
#include "weapon_tooltip.hpp"
#include <cstdio>
#include <cstdlib>

using namespace epic;
int main(){
 int checks{};
 auto check=[&](bool ok){if(!ok){std::fprintf(stderr,"check %d failed\n",checks+1);std::exit(1);}++checks;};
 auto near=[&](double a,double b){check(std::abs(a-b)<1.e-6);};
 constexpr auto sword="minecraft:iron_sword";
 constexpr auto gloves="parcool:traceur_gloves";
 for(bool worn:{false,true})for(bool extra:{false,true})for(bool skill:{false,true})
 for(double weight:{40.,60.,100.}){
  arsenal::Loadout kit{.weight=weight};
  if(skill)kit.traits.mask=skills::bit(skills::Id::swordmaster);
  kit.addArmor(worn?gloves:"",true);
  if(extra)kit.addArmor(gloves,false);
  double speed=1.6*(worn?1.1:1.)*(skill?1.3:1.);
  if(weight>40)speed-=.1*(weight/40.)*(speed-.8);
  near(arsenal::equippedSpeed(sword,kit),speed);
  auto expected=tooltip::decimal(float(speed),true)+" Attack Speed";
  check(tooltip::describe(sword,kit,0).find(expected)!=std::string::npos);
  auto move=arsenal::select(sword,kit,0,false);
  check(bool(move));
  auto basis=arsenal::phases[move->clip].basisAttackSpeed;
  near(move->speed,std::round(1000.*speed/basis)/1000.);
  kit.addArmor("",true);
  check(!kit.traceurGloves);
 }
 arsenal::Loadout kit;
 kit.addArmor(gloves,true);
 near(arsenal::equippedSpeed("epicfight:iron_dagger",kit),2.64);
 near(arsenal::equippedSpeed("epicfight:glove",kit),4.4);
 kit.traits.mask=skills::bit(skills::Id::berserker);
 kit.hp=1;kit.maxHp=20;
 near(arsenal::equippedSpeed("epicfight:glove",kit),5.);
 auto dash=arsenal::select("epicfight:glove",kit,0,true);
 check(dash&&dash->speed==1.);
 kit.addArmor("other:traceur_gloves",true);
 check(!kit.traceurGloves);
 std::printf("%d glove checks passed\n",checks);
}
