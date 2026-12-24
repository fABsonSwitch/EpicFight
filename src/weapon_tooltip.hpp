#pragma once
#include "stun.hpp"
#include <charconv>
#include <string>

namespace epic::tooltip {
using weapons::Family;
using weapons::Style;
struct Context {
 Family off{};
 bool mounted{},sheathed{},ochs{};
};
inline std::string decimal(float value){
 char buf[32];
 auto [end,err]=std::to_chars(buf,buf+sizeof buf,value,std::chars_format::fixed,2);
 if(err!=std::errc{})return {};
 while(end>buf&&end[-1]=='0')--end;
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
 if(negation>0)out+="\n "+std::to_string(negation)+"% Armor Negation";
 if(impact>0)out+="\n "+decimal(impact)+" Impact";
 if(count>1||f==Family::DAGGER)out+="\n Hit "+std::to_string(count)+(count==1?" Enemy":" Enemies")+" per Swing";
 return out+"\xc2\xa7r";
}
}
