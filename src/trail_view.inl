namespace ribbons {
using namespace epic::trail;
struct Action {
 Motion motion;
 light::Levels ambient;
 std::string name;
 double lead{},link{},rate{};
 std::int64_t start{};
 double finish{};
 unsigned gen{};
 std::uint64_t actor{};
};
struct View {
 std::int64_t time{};
 bool first{};
 double sx{},sy{};
 Vec origin,forward,right,up;
 double yaw{};
 Vec cameraPos;
 double scale=1.;
 std::uint64_t firstActor{};
 std::optional<HandSpace> hand;
 bool pairedLift{};
 std::shared_ptr<particlelight::Snapshot const> light;
};
static std::size_t targetDepth(View const&,std::vector<Shadow>&);
static std::mutex mutex;
static View camera;
static std::shared_ptr<Action const> current;
static std::atomic<std::uint64_t> actorId{};
static std::atomic<std::int64_t> until{};
static bool active(){return actorId&&nowMillis()<until.load();}
// One entry for each swing of a mob. An older swing can still be fading.
struct MobTrail {
 unsigned serial{};
 std::shared_ptr<Action const> action;
 View view;
 double playback{};
 std::int64_t poseTime{};
 bool cut{};
 double clock(std::int64_t now)const{
  return poseTime?playback+.001*double(now-poseTime):.001*double(now-action->start);
 }
};
static std::vector<MobTrail> mobs;
static std::atomic<std::int64_t> mobUntil{};
static std::atomic<std::uint64_t> viewer{};
static bool mobsActive(){return nowMillis()<mobUntil.load();}
static bool visible(){return active()||mobsActive();}
// The body that can stand between the camera and a trail.
static bool watches(std::uint64_t id){return (active()&&id==actorId)||(mobsActive()&&id==viewer);}
static std::vector<epic::trail::Box> bodyBoxes;
static std::int64_t poseTime{},shapeTime{};
using Hands=std::array<std::optional<epic::pose::Matrix>,2>;
static Hands hands;
static SkinBounds fallbackSkin,classicSkin,slimSkin;
static std::atomic<int> armWidth{-1};
static bool dynamicWidth{};
static bool hasSkin{};
static void loadSkin(std::filesystem::path const& file){
 std::ifstream input(file);
 hasSkin=fallbackSkin.load(input);
 armWidth.store(-1);
 std::ifstream classic(file.parent_path()/L"classic.bounds"),slim(file.parent_path()/L"slim.bounds");
 dynamicWidth=hasSkin&&classicSkin.load(classic)&&slimSkin.load(slim);
}
static double playback{};
static void sample(std::string_view name,std::string_view friendly,float time){
 if(!std::isfinite(time)||time<0)return;
 std::unique_lock lock(mutex,std::try_to_lock);
 if(!lock||!current||current->motion.empty())return;
 if(current->name!=name&&current->name!=friendly){
  static std::int64_t checked{};
  if(current->start!=checked&&(name.starts_with("animation.epicfight.")||friendly.starts_with("animation.epicfight."))&&
     nowMillis()-current->start>=100&&!poseTime){
   checked=current->start;
   logger().info("EPIC_TRAIL_TRACK name={} friendly={} expected={}",name,friendly,current->name);
  }
  return;
 }
 auto const& a=*current;
 // The Bedrock asset holds the opening pose for the authored lead.
 // The link clock rounds to host ticks, while the clip advances at rate.
 playback=a.link+(double(time)-a.lead)/a.rate;
 poseTime=nowMillis();
}
static void body(std::uint64_t owner,std::vector<epic::trail::Box> const& boxes,Hands const& wrists){
 if(boxes.size()<4||boxes.size()>16)return;
 std::unique_lock lock(mutex,std::try_to_lock);
 if(!lock||!watches(owner))return;
 // The armour pass can follow the articulated body in the same frame.
 // Do not replace that pose with the six rigid armour sections.
 if(shapeTime&&nowMillis()-shapeTime<40&&bodyBoxes.size()>boxes.size())return;
 bodyBoxes=boxes;
 hands=wrists;
 shapeTime=nowMillis();
}
// An equipment draw can request only the rigid armour model. The player
// animation component also holds the skin hierarchy. Copy the live
// matrices here and use the dimensions of the active skin.
static bool articulated(std::uint64_t id,std::vector<::BoneOrientation> const& bones){
 if(!hasSkin||bones.size()<40||bones.size()>128)return false;
 auto width=armWidth.load();
 auto const& skin=width==1?slimSkin:width==0?classicSkin:fallbackSkin;
 static thread_local std::vector<epic::trail::Box> boxes;
 boxes.clear();
 Hands sockets;
 unsigned seen=0;
 for(auto const& bone:bones){
  auto name=bone.mName->getString();
  if(name.size()>12)continue;
  for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  int hand=name=="rightitem"?0:name=="leftitem"?1:-1;
  auto part=std::find_if(skin.parts.begin(),skin.parts.end(),[&](auto const& p){return p.name==name;});
  if(part==skin.parts.end()&&hand<0)continue;
  auto const& m=*bone.mMatrix->_m;
  epic::pose::Matrix joint;
  for(int row=0;row<3;++row)for(int col=0;col<4;++col)joint.m[4*row+col]=m[col][row];
  if(!epic::retarget::rotation(joint,false,true))return false;
  auto point=epic::pose::transformPoint(joint,{});
  if(!epic::collision::finite(point)||epic::collision::dot(point,point)>16384)return false;
  if(hand>=0)sockets[hand]=joint;
  else{
   seen|=1u<<(part-skin.parts.begin());
   boxes.push_back(SkinBounds::transform(*part,joint));
  }
 }
 if(seen!=2047||boxes.size()!=skin.parts.size()||!sockets[0]||!sockets[1])return false;
 auto d=epic::pose::transformPoint(*sockets[0],{})-epic::pose::transformPoint(*sockets[1],{});
 if(epic::collision::dot(d,d)<.01)return false;
 body(id,boxes,sockets);
 return true;
}
static void publish(std::shared_ptr<Action> action){
 std::lock_guard lock(mutex);
 auto now=action->start;
 bool carry=current&&current->actor==action->actor&&current->gen==action->gen&&now<until.load();
 // The registry caps a trail at 32 ticks plus two from Swordmaster. A recovery or a new strike
 // must keep the render hooks alive until the last old edge expires.
 auto end=carry?std::min<std::int64_t>(until.load(),now+1700):now;
 if(!action->motion.empty())end=std::max(end,now+std::int64_t(1000.*action->finish)+250);
 actorId=end>now?action->actor:0;
 poseTime=shapeTime=0;
 until=end;
 current=std::move(action);
}
static void stop(std::uint64_t actor){
 if(!active()||actorId!=actor)return;
 auto action=std::make_shared<Action>();
 action->gen=generation.load();action->actor=actor;action->start=nowMillis();
 publish(std::move(action));
}
static void start(::ServerPlayer& player,std::string_view path,std::string_view name,double lead,double link,double rate,bool quick){
 auto assets=renderAssets.load();
 if(!assets||assets->trails.windows.empty())return;
 auto motion=build(assets->trails,assets->rig,assets->catalog,path,player.getCarriedItem().getTypeName(),
                   player.getOffhandSlot().getTypeName(),link,rate,quick?.65:0.,traitsOf(player).has(epic::skills::Id::swordmaster));
 auto action=std::make_shared<Action>();
 if(!motion.empty())action->ambient=particlelight::atEye(player);
 action->name=name;action->lead=lead;action->rate=rate;action->link=link;
 action->gen=generation.load();action->actor=player.getRuntimeID().rawID;
 for(auto const& strip:motion)action->finish=std::max(action->finish,strip.expiry());
 action->motion=std::move(motion);
 action->start=nowMillis();
 publish(std::move(action));
}
static void cut(std::uint64_t actor,std::int64_t now){
 for(auto& entry:mobs){
  if(entry.action->actor!=actor||entry.cut)continue;
  entry.cut=true;
  auto clock=entry.clock(now);
  auto action=std::make_shared<Action>(*entry.action);
  action->finish=0;
  for(auto& strip:action->motion){
   if(strip.keys.empty())continue;
   if(stopEmission(strip,clock))action->finish=std::max(action->finish,strip.expiry());
   else strip.keys.clear();
  }
  entry.action=std::move(action);
 }
}
static void stopMob(std::uint64_t actor){
 std::lock_guard lock(mutex);
 cut(actor,nowMillis());
}
static bool startMob(::Player& player,::Mob& mob,std::string_view path,std::string name,double link,double rate){
 auto id=std::uint64_t(mob.getRuntimeID().rawID);
 auto now=nowMillis();
 auto assets=renderAssets.load();
 Motion motion;
 if(assets&&!assets->trails.windows.empty()){
  // Illager animations are bound in the mob library, not the shared
  // humanoid catalog used by Piglin Brutes and other tool wielders.
  bool axe=path.starts_with("illager/swing_axe");
  auto const& rig=axe?assets->mobRigs[0].rig:assets->rig;
  auto const& catalog=axe?assets->mobRigs[0].catalog:assets->catalog;
  motion=build(assets->trails,rig,catalog,path,mob.getCarriedItem().getTypeName(),
               mob.getOffhandSlot().getTypeName(),link,rate);
 }
 std::lock_guard lock(mutex);
 cut(id,now);
 std::erase_if(mobs,[&](auto const& e){return e.action->gen!=generation||.001*double(now-e.action->start)>e.action->finish+.5;});
 if(motion.empty()||mobs.size()>=24)return false;
 auto action=std::make_shared<Action>();
 action->name=std::move(name);action->link=link;action->rate=rate;action->start=now;
 action->gen=generation.load();action->actor=id;
 for(auto const& strip:motion)action->finish=std::max(action->finish,strip.expiry());
 action->motion=std::move(motion);
 viewer=player.getRuntimeID().rawID;
 mobUntil=std::max(mobUntil.load(),now+std::int64_t(1000.*action->finish)+250);
 static unsigned serial{};
 mobs.push_back({++serial,std::move(action),{},0.,0});
 return true;
}
// Mob clips carry the link and the play speed, so their clock is real time.
static void sampleMob(std::uint64_t id,std::string_view name,std::string_view friendly,float time){
 std::unique_lock lock(mutex,std::try_to_lock);
 if(!lock||!std::isfinite(time)||time<0)return;
 auto it=std::find_if(mobs.rbegin(),mobs.rend(),[&](auto const& e){return e.action->actor==id;});
 if(it==mobs.rend()||it->cut||(it->action->name!=name&&it->action->name!=friendly))return;
 auto now=nowMillis();
 // The previous swing can use the same clip until the packet arrives.
 if(std::abs(double(time)-.001*double(now-it->action->start))>.25)return;
 it->playback=time;it->poseTime=now;
}
static void view(View value){
 if(!(value.sx>0&&value.sx<10&&value.sy>0&&value.sy<10))return;
 std::unique_lock lock(mutex,std::try_to_lock);
 if(lock)camera=value;
}
static std::optional<View> look(::BaseActorRenderContext& ctx,::Actor& actor){
 auto& cam=ctx.mScreenContext.camera;
 auto* impl=ctx.mImpl.get();
 if(!impl||cam.projectionMatrixStack->stack->empty())return {};
 auto proj=cam.getProjectionMatrix();
 auto delta=actor.getInterpolatedPosition(ctx.mFrameAlpha)-*impl->mCameraPosition;
 auto vec=[](auto const& v)->Vec{return {v.x,v.y,v.z};};
 auto feet=vec(delta);feet.y+=actor.getFeetPos().y-actor.getPosition().y;
 return View{nowMillis(),false,std::abs(proj[0][0]),std::abs(proj[1][1]),feet,vec(*cam.mForward),
       vec(*cam.mRight),vec(*cam.mUp),actor.getInterpolatedBodyRot(ctx.mFrameAlpha),vec(*impl->mCameraPosition)};
}
static void capture(::BaseActorRenderContext& ctx,::Actor& actor){
 if(auto value=look(ctx,actor))view(*value);
}
static void captureMob(::BaseActorRenderContext& ctx,::Actor& actor,std::uint64_t id,double scale){
 std::unique_lock lock(mutex,std::try_to_lock);
 if(!lock||std::none_of(mobs.begin(),mobs.end(),[&](auto const& e){return e.action->actor==id;}))return;
 auto value=look(ctx,actor);
 if(!value||!(value->sx>0&&value->sx<10&&value->sy>0&&value->sy<10))return;
 value->scale=scale;
 for(auto& e:mobs)if(e.action->actor==id)e.view=*value;
}
struct Frame {
 std::shared_ptr<particlelight::Snapshot const> light;
 Travel history;
 std::vector<Attachment> attachments;
 std::vector<HandTrail> handHistory;
 std::shared_ptr<Action const> source;
 std::int64_t stamp{};
 unsigned emitted{};
 double clock{};
 bool first{};
};
static Vec eyeSpace(View const& view,Vec d){
 return {epic::collision::dot(d,view.right),epic::collision::dot(d,view.up),epic::collision::dot(d,view.forward)};
}
static void bodyShadows(View const& view,std::vector<epic::trail::Box> const& boxes,std::vector<Shadow>& shadows){
 auto model=epic::worldsword::modelToWorld({view.origin,view.yaw});
 if(model)for(auto box:boxes){
  for(auto& p:box)p=eyeSpace(view,epic::pose::transformPoint(*model,Vec{-p.x,24.-p.y,p.z}*(1./16.)));
  Shadow shadow;
  if(shadow.create(box))shadows.push_back(shadow);
 }
}
struct Painted {size_t vertices{};double gap=-1.;unsigned strips{};};
static Painted paint(::MinecraftUIRenderContext& ui,float width,float height,View const& view,std::vector<Shadow> const& shadows,
 Frame& frame,Motion const& motion,double age,Hands const* wrists=nullptr){
 Painted result;
 if(view.first&&view.light&&frame.source&&view.firstActor==frame.source->actor)frame.light=view.light;
 epic::worldsword::ActorPose feet{view.origin+view.cameraPos,view.yaw};
 auto transform=[&](Vec p,double t)->Vec{
  if(view.first)return {p.x,p.y-1.67,-p.z};
  auto pose=frame.history.at(t,feet);
  pose.feet=pose.feet-view.cameraPos;
  auto model=epic::worldsword::modelToWorld(pose);
  return model?eyeSpace(view,epic::pose::transformPoint(*model,p*view.scale)):Vec{};
 };
 for(size_t i=0;i<motion.size();++i){
   auto const& strip=motion[i];
   if(strip.keys.empty()||age<=strip.keys.front().time-.05||age>=strip.expiry())continue;
   auto& attachment=frame.attachments[i];
   bool lifted=view.first&&view.pairedLift&&view.firstActor&&frame.source&&
     frame.source->actor==view.firstActor&&
     (frame.source->name=="animation.epicfight.combat.greatsword_auto1"||
      frame.source->name=="animation.epicfight.combat.greatsword_auto2"||
      frame.source->name=="animation.epicfight.sword_1"||
      frame.source->name=="animation.epicfight.sword_2"||
      frame.source->name=="animation.epicfight.sword_3");
   double gap=-1.;
   if(wrists&&strip.hand>=0&&strip.hand<2&&(*wrists)[strip.hand])
    gap=attachment.track(strip,age,*(*wrists)[strip.hand],view.first,lifted);
   HandTrail* history=nullptr;
   if(view.first&&view.firstActor&&frame.source&&frame.source->actor==view.firstActor&&
      strip.hand>=0&&strip.hand<2){
    // An old edge already owns its measured pose. It may finish fading
    // after the hands have returned to Punchy, without sampling a new rig.
    auto end=strip.keys.back().time;
    if(age>end||(!wrists&&age==end)){
     if(frame.handHistory.size()==motion.size()&&!frame.handHistory[i].empty())history=&frame.handHistory[i];
    }else if(view.hand&&wrists&&(*wrists)[strip.hand]){
     if(frame.handHistory.size()!=motion.size())frame.handHistory.resize(motion.size());
     auto& past=frame.handHistory[i];
     auto space=*view.hand;space.lifted=lifted;
     if(past.push(strip,age,space,*(*wrists)[strip.hand],gap))history=&past;
    }
   }
   auto attached=[&](Vec p,double time,bool tip){
    if(history)return history->at(strip,p,time,tip);
    return transform(attachment.adjust(p,time,tip),time);
   };
   static thread_local std::vector<Vertex> vertices;
   vertices.clear();
   static thread_local std::vector<epic::trail::Triangle> fragments,next;
   fragments.clear();
   auto lead=history?history->lead(std::min(age,strip.keys.back().time)):std::nullopt;
   ribbon(strip,age,attached,[&](Vertex a,Vertex b,Vertex c){fragments.push_back({a,b,c});},lead);
   for(auto const& shadow:shadows){
    next.clear();
    for(auto const& face:fragments){
     shadow.subtract(face,next);
     if(next.size()>4096)break;
    }
    if(next.size()>4096)break;
    fragments.swap(next);
    if(fragments.empty())break;
   }
   auto project=[&](Vertex a,Vertex b,Vertex c){
    for(auto* v:{&a,&b,&c}){
     v->p={.5*width*(1.+v->p.x*view.sx/v->p.z),.5*height*(1.-v->p.y*view.sy/v->p.z),0};
     if(!epic::collision::finite(v->p))return;
    }
    if(std::max({a.p.x,b.p.x,c.p.x})<0||std::min({a.p.x,b.p.x,c.p.x})>width||
       std::max({a.p.y,b.p.y,c.p.y})<0||std::min({a.p.y,b.p.y,c.p.y})>height)return;
    if(epic::collision::cross(b.p-a.p,c.p-a.p).z>0)std::swap(b,c);
    vertices.insert(vertices.end(),{a,b,c});
   };
   for(auto const& f:fragments)project(f[0],f[1],f[2]);
   // Only a newly matched right-hand joint owns this live contact.
   // Never clip an interrupted trail against a later weapon or stale pose.
   if(!vertices.empty()&&lead&&view.hand&&age<=strip.keys.back().time&&strip.hand==0&&wrists&&(*wrists)[0]){
    if(auto mask=bladeMask(strip.blade,*view.hand,*(*wrists)[0],width,height,view.sx,view.sy))
     protectBlade(vertices,*mask);
   }
   if(vertices.empty())continue;
   auto const& skin=strip.skin;
   ::ScreenContext& screen=ui.mScreenContext;
   ::Tessellator& tess=screen.tessellator;
   if(tess.mTessellating)continue;
   auto texture=ui.getTexture(::ResourceLocation{skin.texture==2?
     ::Core::PathView("textures/epicfight/swordmaster_trail") : skin.texture==1?
     ::Core::PathView("textures/epicfight/katana_trail") : ::Core::PathView("textures/epicfight/swing_trail")},false);
   auto* data=texture.mClientTexture.get();
   if(!data||data->mIsMissingTexture==::IsMissingTexture::Yes)continue;
   ::mce::MaterialPtr mat(::mce::RenderMaterialGroup::common(),::HashedString("ui_textured_and_glcolor"));
   ::std::variant<::std::monostate,::mce::TexturePtr,::mce::ClientTexture,::mce::ServerTexture> source(*data->mClientTexture);
   tess.begin({},::mce::PrimitiveMode::TriangleList,int(vertices.size()),false);
   light::Tint rgb{1,1,1};
   if(view.first&&frame.light&&view.firstActor&&frame.source&&view.firstActor==frame.source->actor){
    auto levels=light::resolve(frame.source->ambient,strip.minimumBlock);
    auto tint=light::lookup(*frame.light,levels);
    if(tint)rgb=*tint;
   }
   for(auto const& v:vertices){
    tess.color(rgb.r*(skin.r/255.f),rgb.g*(skin.g/255.f),rgb.b*(skin.b/255.f),float(v.alpha));
    *tess.mNextUV[0]=::glm::vec2{float(v.u),float(v.v)};
    tess.vertex(float(v.p.x),float(v.p.y),0.f);
   }
   ::MeshHelpers::renderMeshImmediately(screen,tess,mat,source,::OffscreenCaptureDescription{});
   result.vertices+=vertices.size();
   if(i<32)result.strips|=1u<<i;
   if(gap>=0)result.gap=gap;
 }
 return result;
}
static void renderMobs(::MinecraftUIRenderContext& ui,float width,float height){
 if(!mobsActive())return;
 static thread_local std::vector<MobTrail> live;
 static thread_local std::vector<std::pair<unsigned,Frame>> frames;
 static thread_local std::vector<epic::trail::Box> boxes;
 static thread_local std::vector<Shadow> shadows;
 auto now=nowMillis();
 View self;
 live.clear();boxes.clear();shadows.clear();
 {
  std::unique_lock lock(mutex,std::try_to_lock);
  if(!lock)return;
  for(auto const& e:mobs)
   // AnimationTrailParticle only creates curves on the matching animation.
   // A queued server attack is not proof that the client has played it.
   if(e.poseTime&&e.action->gen==generation&&now-e.view.time<100&&e.view.time>=e.action->start&&e.clock(now)<e.action->finish)live.push_back(e);
  if(!camera.first&&now-camera.time<60&&now-shapeTime<60){self=camera;boxes=bodyBoxes;}
 }
 std::erase_if(frames,[&](auto const& f){return std::none_of(live.begin(),live.end(),[&](auto const& e){return e.serial==f.first;});});
 if(live.empty())return;
 if(!boxes.empty())bodyShadows(self,boxes,shadows);
 targetDepth(live.front().view,shadows);
 for(auto const& e:live){
  auto it=std::find_if(frames.begin(),frames.end(),[&](auto const& f){return f.first==e.serial;});
  bool fresh=it==frames.end();
  if(fresh){it=frames.insert(frames.end(),{e.serial,Frame{}});it->second.attachments.resize(e.action->motion.size());}
  auto& frame=it->second;
  // A late first sample can step the clock back a little.
  auto seconds=fresh?e.clock(now):std::max(frame.clock,e.clock(now));
  frame.clock=seconds;
  frame.history.push(seconds,{e.view.origin+e.view.cameraPos,e.view.yaw});
  auto painted=paint(ui,width,height,e.view,shadows,frame,e.action->motion,seconds);
  if(mobDiagnostics&&(painted.strips&~frame.emitted)){
   for(size_t i=0;i<e.action->motion.size()&&i<32;++i){
    if(!(painted.strips&~frame.emitted&(1u<<i)))continue;
    logger().info("EPIC_MOB_TRAIL id={} clip={} vertices={} time={} clipClock={} scale={} shadows={} swing={} strip={} hand={}",
                  e.action->actor,e.action->name,painted.vertices,seconds,e.poseTime!=0,e.view.scale,shadows.size(),
                  e.serial,i,e.action->motion[i].hand);
   }
   frame.emitted|=painted.strips;
  }
 }
}
static void render(::MinecraftUIRenderContext& ui,float width,float height){
 if(!battle||!poses)return;
 renderMobs(ui,width,height);
 if(!active())return;
 View view;
 auto now=nowMillis();
 static thread_local std::vector<epic::trail::Box> boxes;
 boxes.clear();
 Hands wrists;
 double seconds;
 bool sampled;
 std::shared_ptr<Action const> action;
 {
  std::unique_lock lock(mutex,std::try_to_lock);
  if(!lock||!current||generation!=current->gen)return;
  action=current;view=camera;
  sampled=poseTime>=action->start&&now-poseTime<80;
  seconds=sampled?playback:.001*double(now-action->start);
  if(shapeTime>=action->start&&now-shapeTime<60){
   if(!view.first)boxes=bodyBoxes;
   if(sampled&&now-shapeTime<35)wrists=hands;
  }
 }
 if(now-view.time>100||view.time<action->start)return;
 struct Afterimage {
  Frame frame;
  Motion edges;
  double expiry{};
  double time(std::int64_t now)const{return frame.clock+.001*double(now-frame.stamp);}
 };
 static thread_local Frame live;
 static thread_local std::vector<Afterimage> fading;
 bool reset=!live.source||live.source->gen!=action->gen||live.source->actor!=action->actor||
            live.first!=view.first||now-live.stamp>100;
 if(reset)fading.clear();
 if(reset||live.source!=action){
  if(!reset&&!live.source->motion.empty()){
   Afterimage old;
   old.edges=live.source->motion;
   for(auto& strip:old.edges){
    if(stopEmission(strip,live.clock))old.expiry=std::max(old.expiry,strip.expiry());
    else strip.keys.clear();
   }
   if(old.expiry>live.clock){
    old.frame=std::move(live);
    fading.push_back(std::move(old));
   }
  }
  live={};
  live.source=action;live.first=view.first;
  live.attachments.resize(action->motion.size());
 }
 live.stamp=now;live.clock=seconds;
 std::erase_if(fading,[&](auto const& old){return old.time(now)>=old.expiry;});
 epic::worldsword::ActorPose feet{view.origin+view.cameraPos,view.yaw};
 if(!view.first)live.history.push(seconds,feet);
 static thread_local std::vector<Shadow> shadows;
 shadows.clear();
 bodyShadows(view,boxes,shadows);
 auto ownShadows=shadows.size();
 auto nearbyShadows=targetDepth(view,shadows);
 for(auto& old:fading)paint(ui,width,height,view,shadows,old.frame,old.edges,old.time(now));
 auto painted=paint(ui,width,height,view,shadows,live,action->motion,seconds,&wrists);
 static std::int64_t reported{};
 if(painted.vertices&&reported!=action->start){
  reported=action->start;
  logger().info("EPIC_TRAIL first={} vertices={} time={} clipClock={} elapsedMs={} body={} boxes={} wristGap={} targetBoxes={} nearbyBoxes={}",
    view.first,painted.vertices,seconds,sampled,now-action->start,ownShadows,boxes.size(),painted.gap,shadows.size()-ownShadows-nearbyShadows,nearbyShadows);
 }
}
}
