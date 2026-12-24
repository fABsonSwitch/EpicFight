namespace ribbons {
using namespace epic::trail;
struct Action {
 Motion motion;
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
};
static std::size_t targetDepth(View const&,std::vector<Shadow>&);
static std::mutex mutex;
static View camera;
static std::shared_ptr<Action const> current;
static std::atomic<std::uint64_t> actorId{};
static std::atomic<std::int64_t> until{};
static bool active(){return actorId&&nowMillis()<until.load();}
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
 if(!lock||actorId!=owner)return;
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
 action->name=name;action->lead=lead;action->rate=rate;action->link=link;
 action->gen=generation.load();action->actor=player.getRuntimeID().rawID;
 for(auto const& strip:motion)action->finish=std::max(action->finish,strip.expiry());
 action->motion=std::move(motion);
 action->start=nowMillis();
 publish(std::move(action));
}
static void view(View value){
 if(!(value.sx>0&&value.sx<10&&value.sy>0&&value.sy<10))return;
 std::unique_lock lock(mutex,std::try_to_lock);
 if(lock)camera=value;
}
static void capture(::BaseActorRenderContext& ctx,::Actor& actor){
 auto& cam=ctx.mScreenContext.camera;
 auto* impl=ctx.mImpl.get();
 if(!impl||cam.projectionMatrixStack->stack->empty())return;
 auto proj=cam.getProjectionMatrix();
 auto delta=actor.getInterpolatedPosition(ctx.mFrameAlpha)-*impl->mCameraPosition;
 auto vec=[](auto const& v)->Vec{return {v.x,v.y,v.z};};
 auto feet=vec(delta);feet.y+=actor.getFeetPos().y-actor.getPosition().y;
 view({nowMillis(),false,std::abs(proj[0][0]),std::abs(proj[1][1]),feet,vec(*cam.mForward),
       vec(*cam.mRight),vec(*cam.mUp),actor.getInterpolatedBodyRot(ctx.mFrameAlpha),vec(*impl->mCameraPosition)});
}
static void render(::MinecraftUIRenderContext& ui,float width,float height){
 if(!active()||!battle||!poses)return;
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
 struct Frame {
  Travel history;
  std::vector<Attachment> attachments;
  std::shared_ptr<Action const> source;
  std::int64_t stamp{};
  double clock{};
  bool first{};
 };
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
 auto eye=[&](Vec d)->Vec{
  return {epic::collision::dot(d,view.right),epic::collision::dot(d,view.up),epic::collision::dot(d,view.forward)};
 };
 auto transform=[&](Travel const& history,Vec p,double t)->Vec{
  if(view.first)return {p.x,p.y-1.67,-p.z};
  auto pose=history.at(t,feet);
  pose.feet=pose.feet-view.cameraPos;
  auto model=epic::worldsword::modelToWorld(pose);
  return model?eye(epic::pose::transformPoint(*model,p)):Vec{};
 };
 static thread_local std::vector<Shadow> shadows;
 shadows.clear();
 auto bodyModel=epic::worldsword::modelToWorld({view.origin,view.yaw});
 if(bodyModel)for(auto box:boxes){
  for(auto& p:box)p=eye(epic::pose::transformPoint(*bodyModel,Vec{-p.x,24.-p.y,p.z}*(1./16.)));
  Shadow shadow;
  if(shadow.create(box))shadows.push_back(shadow);
 }
 auto ownShadows=shadows.size();
 auto nearbyShadows=targetDepth(view,shadows);
 auto draw=[&](Frame& frame,Motion const& motion,double age){
  for(size_t i=0;i<motion.size();++i){
   auto const& strip=motion[i];
   if(strip.keys.empty()||age<=strip.keys.front().time-.05||age>=strip.expiry())continue;
   auto& attachment=frame.attachments[i];
   double gap=-1.;
   if(&frame==&live&&strip.hand>=0&&wrists[strip.hand])
    gap=attachment.track(strip,age,*wrists[strip.hand],view.first);
   auto attached=[&](Vec p,double time,bool tip){return transform(frame.history,attachment.adjust(p,time,tip),time);};
   static thread_local std::vector<Vertex> vertices;
   vertices.clear();
   static thread_local std::vector<epic::trail::Triangle> fragments,next;
   fragments.clear();
   ribbon(strip,age,attached,[&](Vertex a,Vertex b,Vertex c){fragments.push_back({a,b,c});});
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
   for(auto const& v:vertices){
    tess.color(skin.r/255.f,skin.g/255.f,skin.b/255.f,float(v.alpha));
    *tess.mNextUV[0]=::glm::vec2{float(v.u),float(v.v)};
    tess.vertex(float(v.p.x),float(v.p.y),0.f);
   }
   ::MeshHelpers::renderMeshImmediately(screen,tess,mat,source,::OffscreenCaptureDescription{});
   static std::int64_t reported{};
   if(&frame==&live&&reported!=action->start){
    reported=action->start;
    logger().info("EPIC_TRAIL first={} vertices={} time={} clipClock={} elapsedMs={} body={} boxes={} wristGap={} targetBoxes={} nearbyBoxes={}",
      view.first,vertices.size(),seconds,sampled,now-action->start,ownShadows,boxes.size(),gap,shadows.size()-ownShadows-nearbyShadows,nearbyShadows);
   }
  }
 };
 for(auto& old:fading)draw(old.frame,old.edges,old.time(now));
 draw(live,action->motion,seconds);
}
}
