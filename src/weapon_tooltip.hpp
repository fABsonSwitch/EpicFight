#pragma once
#include "stun.hpp"
#include "innate.hpp"
#include <charconv>
#include <string>

namespace epic::tooltip {
using weapons::Family;
using weapons::Style;
using Context=arsenal::Loadout;
struct Passives {
 std::uint64_t actor{};
 int dimension{};
 unsigned generation{};
 skills::Bonuses traits{};
 void retireActor(std::uint64_t id){if(id&&actor==id)*this={};}
 skills::Bonuses forPlayer(std::uint64_t id,int dim,unsigned gen)const{
  return id&&actor==id&&dimension==dim&&generation==gen?traits:skills::Bonuses{};
 }
};
struct Skill {
 std::string_view name,description;
};
inline Skill skill(std::string_view item,Family off,innate::TridentSkill power=innate::TridentSkill::spire){
 using enum Family;
 if(item.starts_with("minecraft:copper_"))return {};
 bool shield=off==SHIELD;
 constexpr Skill spire{"Grasping Spire","Pull targets in with the first thrust.\nThe follow-up knocks them back."};
 switch(weapons::classify(item)){
 case SWORD:
  if(arsenal::singleSword(item,off))return {"Sweeping Edge","Slash through nearby enemies."};
  if(arsenal::dualSword(item,off))return {"Dancing Edge","Cut through enemies with three strikes."};
  break;
 case DAGGER:return off==DAGGER?Skill{"Blade Rush","Stack Instability three times within five\nseconds to execute the target."}:
     Skill{"Eviscerate","Land a stab to tear the dagger free\nfor critical damage."};
 case GREATSWORD:return {"Steel Whirlwind","Charge the spinning slash to increase\nits reach and speed."};
 case TACHI:return {"Rushing Tempo","Follow a basic attack with another slash.\nStores up to three charges."};
 case LONGSWORD:return shield?Skill{"Sharp Stab","Follow up with a guard-piercing thrust."}:
     Skill{"Liechtenauer","Deflect frontal attacks while striking.\nKills extend the stance."};
 case UCHIGATANA:return {"Battojutsu","Draw and slash. Sprint to cut forward\nthrough enemies."};
 case SPEAR:return shield?Skill{"Heartpiercer","Thrust three times in quick succession."}:spire;
 case FIST:if(item=="epicfight:glove")return {"Relentless Combo","Strike repeatedly with both fists."};break;
 case AXE:return {"The Guillotine","Execute a weakened enemy with a heavy blow."};
 case TRIDENT:
  switch(power){
  case innate::TridentSkill::spire:return spire;
  case innate::TridentSkill::tsunami:return {"Tsunami","Surge forward through enemies in water."};
  case innate::TridentSkill::lightning:return {"Wrathful Lightning","Call down lightning on your target."};
  case innate::TridentSkill::allegiance:return {"Everlasting Allegiance","Recall your thrown trident."};
  default:break;
  }
  break;
 default:break;
 }
 return {};
}
inline std::string detail(Skill entry,std::string_view key,bool held){
 if(entry.name.empty()||key.empty())return {};
 if(!held)return "\n\xc2\xa7" "8Hold "+std::string(key)+" for weapon skill\xc2\xa7r";
 return "\n\xc2\xa7" "6"+std::string(entry.name)+"\n\xc2\xa7" "7"+std::string(entry.description)+"\xc2\xa7r";
}
inline std::string decimal(float value,bool fixed=false){
 char buf[32];
 auto [end,err]=std::to_chars(buf,buf+sizeof buf,value,std::chars_format::fixed,2);
 if(err!=std::errc{})return {};
 if(!fixed)while(end>buf&&end[-1]=='0')--end;
 if(end>buf&&end[-1]=='.')--end;
 return {buf,end};
}
// CapabilityItem.modifyItemTooltip shows the current style and base attributes.
// Do not include move-specific strike bonuses in an inventory comparison.
inline std::string describe(std::string_view item,Context ctx,int knockback){
 auto f=weapons::classify(item);
 if(f==Family::unknown||f==Family::SHIELD||(f==Family::FIST&&item!="epicfight:glove")||
    item.starts_with("minecraft:copper_"))return {};
 auto ranged=f==Family::BOW||f==Family::CROSSBOW;
 auto style=weapons::style(f,ctx.off,{.mounted=ctx.mounted,.sheathed=ctx.sheathed,.ochs=ctx.ochs});
 std::string out="\n\xc2\xa7r\xc2\xa7" "8";
 out+=ranged?"Ranged":style==Style::TWO_HAND?"Two Handed":style==Style::MOUNT?"Mount":
      style==Style::SHEATH?"Sheathed":style==Style::OCHS?"Guard Stance":"One Handed";
 if(ranged||item=="epicfight:bokken")return out+"\xc2\xa7r";
 bool shield=ctx.off==Family::SHIELD;
 auto negation=armor::weapon(item,shield);
 auto impact=stun::impact(item,shield,knockback);
 auto count=arsenal::baseTargets(item,ctx.off);
 out+="\n\n\xc2\xa7r\xc2\xa7" "7Epic Fight Attributes:";
 out+="\n "+decimal(float(arsenal::equippedSpeed(item,ctx)),true)+" Attack Speed";
 if(negation>0)out+="\n "+std::to_string(negation)+"% Armor Negation";
 if(impact>0)out+="\n "+decimal(impact)+" Impact";
 if(count>1||f==Family::DAGGER)out+="\n Hit "+std::to_string(count)+(count==1?" Enemy":" Enemies")+" per Swing";
 return out+"\xc2\xa7r";
}
}
