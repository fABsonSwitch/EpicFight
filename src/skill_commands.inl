// PlayerSkillCommand allows operators to edit equipment without books or XP.
// Only the local player owns the input, combat and HUD caches.
enum class Operation {add,remove,clear};
struct SkillTargets { CommandSelector<Player> targets; };
struct SkillChange { CommandSelector<Player> targets; std::string slot; CommandRawText skill; };

static bool changeSkill(Player& player,Operation op,Slot slot,Entry const* entry){
 if(!enabled||!activeWorld()||player.isClientSide())return false;
 auto& session=skillSessions[player.getUuid()];
 auto state=read(player);
 if(op==Operation::clear){
  for(auto const& tag:player.getTags()){
   if(!tag.starts_with("epicfight.learned.")&&!tag.starts_with("epicfight.equipped."))continue;
   Loadout single;
   single.read(tag);
   bool matched=std::any_of(single.known.begin(),single.known.end(),[](bool b){return b;})||
    std::any_of(single.slots.begin(),single.slots.end(),[](auto const& s){return s.id!=Id::none;});
   if(matched&&!player.removeTag(tag))return false;
  }
  session={};
 }else{
  auto const& old=state.get(slot);
  if(op==Operation::add){
   if(!entry||old.id==entry->id)return false;
   auto equip=Loadout::choice(*entry,slot);
   bool learn=!state.knows(entry->id);
   if(learn&&!player.addTag(learned(*entry)))return false;
   if(!player.addTag(equip)){
    if(learn)player.removeTag(learned(*entry));
    return false;
   }
   if(!old.tag.empty()&&!player.removeTag(old.tag)){
    player.removeTag(equip);
    if(learn)player.removeTag(learned(*entry));
    return false;
   }
   session.hidden&=~bit(entry->id);
  }else{
   if(old.id==Id::none||(entry&&entry->id!=old.id)||!player.removeTag(old.tag))return false;
   if(entry&&state.knows(old.id)&&!player.removeTag(learned(*entry))){
    player.addTag(old.tag);
    return false;
   }
   // SPRemoveSkillAndLearn hides both variants on the client. Only
   // explicit removal by name also erases the server's learned record.
   if(!entry)session.hidden|=bit(old.id);
  }
  session.locks[std::size_t(slot)].skill=op==Operation::add?entry->id:Id::none;
 }
 if(player.hasRuntimeID()&&traitOwner==std::uint64_t(player.getRuntimeID().rawID))refresh(player,read(player));
 return true;
}
static void reportChange(CommandOutput& out,Operation op,unsigned count){
 auto action=op==Operation::clear?"clear":op==Operation::remove?"remove":"add";
 logger().info("EPIC_SKILL command={} changed={}",action,count);
 if(count)out.success("Skills updated for "+std::to_string(count)+(count==1?" player.":" players."));
 else out.error("No matching player skills changed.");
}
static void registerCommands(){
 auto& cmd=ll::command::CommandRegistrar::getServerInstance().getOrCreateCommand(
   "epicfight","Epic Fight combat and skills",CommandPermissionLevel::GameDirectors);
 cmd.overload().text("skill").text("clear").execute([](CommandOrigin const& origin,CommandOutput& out){
  auto* actor=origin.getEntity();
  if(!actor||!actor->isPlayer())return out.error("Specify a player to clear.");
  reportChange(out,Operation::clear,changeSkill(static_cast<Player&>(*actor),Operation::clear,Slot::count,nullptr));
 });
 cmd.overload<SkillTargets>().text("skill").text("clear").required("targets").execute(
  [](CommandOrigin const& origin,CommandOutput& out,SkillTargets const& args){
   unsigned count=0;
   for(auto* p:args.targets.results(origin))if(p&&changeSkill(*p,Operation::clear,Slot::count,nullptr))++count;
   reportChange(out,Operation::clear,count);
  });
 auto edit=[](Operation op){
  return [op](CommandOrigin const& origin,CommandOutput& out,SkillChange const& args){
   auto slot=slotNamed(args.slot);
   if(slot==Slot::count)return out.error("Expected dodge, guard, mover, identity or passive1 through passive16.");
   auto name=string_view(args.skill.mText);
   while(!name.empty()&&name.back()==' ')name.remove_suffix(1);
   auto* entry=skillNamed(name,slot);
   if(!entry&&(op==Operation::add||!name.empty()))return out.error("Unknown skill or incompatible slot.");
   unsigned count=0;
   for(auto* p:args.targets.results(origin))if(p&&changeSkill(*p,op,slot,entry))++count;
   reportChange(out,op,count);
  };
 };
 cmd.overload<SkillChange>().text("skill").text("add").required("targets").required("slot").required("skill").execute(edit(Operation::add));
 cmd.overload<SkillChange>().text("skill").text("remove").required("targets").required("slot").optional("skill").execute(edit(Operation::remove));
 logger().info("EPIC_SKILL commands registered");
}
