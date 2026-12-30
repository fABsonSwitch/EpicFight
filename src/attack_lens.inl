namespace attackview {
static bool installed;
static bool options(::IOptionRegistry const& registry,float& fov){
 auto enabled=registry.getIfValid(::OptionID::FieldOfViewToggle);
 auto value=registry.getIfValid(::OptionID::FieldOfView);
 if(!enabled||!*enabled||!(*enabled)->mImpl||(*enabled)->mImpl->mOptionType!=::OptionType::Boolean||
    !value||!*value||!(*value)->mImpl||(*value)->mImpl->mOptionType!=::OptionType::Float)return false;
 fov=static_cast<::FloatOption const*>(*value)->mValue;
 return static_cast<::BoolOption const*>(*enabled)->mValue;
}
static bool speed(::LocalPlayer const& player,epic::attacklens::View& v,float& actual){
 static auto const attack=::mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff93");
 static auto const heavy=::mce::UUID::fromString("4566f2db-b97b-482a-a461-cc6fdac3ff92");
 static auto const sprint=::mce::UUID::fromString("d208fc00-42aa-4aad-9276-d5446530de43");
 // The two native movement effects are already present in the local
 // lens. Keep their actual amplified amount when stripping the attack.
 static auto const boost=::mce::UUID::fromString("91aeaa56-376b-4498-935b-2f7f68070635");
 static auto const slow=::mce::UUID::fromString("7107de5e-7ce8-4030-940e-514c1f160890");
 auto ref=player.getAttribute(::SharedAttributes::MOVEMENT_SPEED());
 auto a=ref.mPtr;
 if(!a)return false;
 actual=a->mCurrentValue;
 float base=a->mDefaultValue;
 if(!(base>.001f&&base<1.f))return false;
 float add=0,mul=1;
 bool known=true;
 for(auto const& m:*a->mModifierList){
  if(m.mOperand!=::AttributeOperands::OperandCurrent)return false;
  if(*m.mId==attack&&m.mOperation==::AttributeModifierOperation::OperationMultiplyTotal&&m.mAmount==-1.f)v.locked=true;
  else if(*m.mId==heavy&&m.mOperation==::AttributeModifierOperation::OperationAddition)add+=float(m.mAmount);
  else if(m.mOperation==::AttributeModifierOperation::OperationMultiplyTotal&&
          ((*m.mId==sprint&&m.mAmount>0.f)||(*m.mId==boost&&m.mAmount>0.f)||
           (*m.mId==slow&&m.mAmount<0.f&&m.mAmount>-1.f)))mul*=1.f+float(m.mAmount);
  else known=false;
 }
 v.movement=(base+add)*mul/base;
 return known&&epic::attacklens::Lens::matches(actual,v.locked?0.f:v.movement*base);
}
LL_TYPE_INSTANCE_HOOK(AttackFov,ll::memory::HookPriority::Normal,LevelRendererPlayer,
                      &LevelRendererPlayer::getFov,float,float alpha,bool variable){
 auto value=origin(alpha,variable);
 if(!variable)return value;
 static thread_local epic::attacklens::Lens lens;
 try{
  auto* p=mClientInstance.getLocalPlayer();
  if(!enabled||!battle||!hostSwordEnabled||!activeWorld()||!p||!p->hasRuntimeID()||!p->isAlive()||
     !p->isLocalPlayer()||p->isSpectator()||p->isSleeping()||p->getItemUseDuration()){
   lens={};return value;
  }
  auto* camera=mClientInstance.getCameraActor();
  if(!camera)camera=mClientInstance.getCameraTargetActor();
  if(camera!=p){lens={};return value;}
  epic::attacklens::View v{};
  v.tick=int(p->mTickCount);v.actor=std::uint64_t(p->getRuntimeID().rawID);
  v.generation=generation.load();v.alpha=alpha;v.last=mOFov;v.current=mFov;
  v.degrees=value;v.flying=p->isFlying();
  float measured{};
  bool dynamic=options(mClientInstance.getOptions(),v.option);
  bool measuredSpeed=speed(*p,v,measured);
  v.eligible=dynamic&&measuredSpeed;
  if((v.locked||lens.active()||lens.locked)&&
     (epic::handreplay::state().flags&PLAYBACK_STATE_REPLAY_ACTIVE)){
   lens={};return value;
  }
  auto corrected=lens.apply(v);
#ifdef EPIC_REPLAY_DIAGNOSTICS
  static thread_local unsigned reports{};
  static thread_local int prior=-1;
  if(reports<100&&prior!=v.tick&&(reports<4||v.locked||lens.active()||
     std::abs(v.current-v.last)>.0002f||v.tick%120==0)){
   ++reports;prior=v.tick;
   logger().info("EPIC_ATTACK_LENS tick={} lock={} speed={} ratio={} old={} cur={} alpha={} native={} corrected={} option={} dynamic={} measured={} gain={} fly={}",
    v.tick,v.locked,measured,v.movement,v.last,v.current,alpha,value,corrected,v.option,dynamic,measuredSpeed,lens.gain,v.flying);
  }
#endif
  return corrected;
 }catch(...){lens={};return value;}
}
}
