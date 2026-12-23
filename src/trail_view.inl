namespace ribbons {
using namespace epic::trail;
struct Action {
 Motion motion;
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
};
static std::mutex mutex;
static View camera;
static std::shared_ptr<Action const> current;
static std::atomic<std::uint64_t> actorId{};
static std::atomic<std::int64_t> until{};
static bool active(){return actorId&&nowMillis()<until.load();}
static void start(::ServerPlayer& player,std::string_view path,double link,double rate,bool quick){
 auto assets=renderAssets.load();
 if(!assets||assets->trails.windows.empty())return;
 auto motion=build(assets->trails,assets->rig,assets->catalog,path,player.getCarriedItem().getTypeName(),
                   player.getOffhandSlot().getTypeName(),link,rate,quick?.65:0.);
 auto action=std::make_shared<Action>();
 action->gen=generation.load();action->actor=player.getRuntimeID().rawID;
 for(auto const& strip:motion)action->finish=std::max(action->finish,strip.expiry());
 action->motion=std::move(motion);
 action->start=nowMillis();
 std::lock_guard lock(mutex);
 actorId=action->motion.empty()?0:action->actor;
 until=action->start+std::int64_t(1000.*action->finish);
 current=std::move(action);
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
       vec(*cam.mRight),vec(*cam.mUp),actor.getInterpolatedBodyRot(ctx.mFrameAlpha)});
}
static void render(::MinecraftUIRenderContext& ui,float width,float height){
 if(!active()||!battle||!poses)return;
 View view;
 std::shared_ptr<Action const> action;
 {
  std::unique_lock lock(mutex,std::try_to_lock);
  if(!lock||!current||generation!=current->gen)return;
  action=current;view=camera;
 }
 auto now=nowMillis();
 if(now-view.time>100||view.time<action->start)return;
 auto seconds=.001*double(now-action->start);
 auto model=epic::worldsword::modelToWorld({view.origin,view.yaw});
 if(!model)return;
 auto transform=[&](Vec p,double)->Vec{
  if(view.first)return {p.x,p.y-1.67,-p.z};
  Vec d=epic::pose::transformPoint(*model,p);
  return {epic::collision::dot(d,view.right),epic::collision::dot(d,view.up),epic::collision::dot(d,view.forward)};
 };
 for(auto const& strip:action->motion){
  static thread_local std::vector<Vertex> vertices;
  vertices.clear();
  ribbon(strip,seconds,transform,[&](Vertex a,Vertex b,Vertex c){
   for(auto* v:{&a,&b,&c}){
    v->p={.5*width*(1.+v->p.x*view.sx/v->p.z),.5*height*(1.-v->p.y*view.sy/v->p.z),0};
    if(!epic::collision::finite(v->p))return;
   }
   if(std::max({a.p.x,b.p.x,c.p.x})<0||std::min({a.p.x,b.p.x,c.p.x})>width||
      std::max({a.p.y,b.p.y,c.p.y})<0||std::min({a.p.y,b.p.y,c.p.y})>height)return;
   if(epic::collision::cross(b.p-a.p,c.p-a.p).z>0)std::swap(b,c);
   vertices.insert(vertices.end(),{a,b,c});
  });
  if(vertices.empty())continue;
  auto const& skin=strip.skin;
  ::ScreenContext& screen=ui.mScreenContext;
  ::Tessellator& tess=screen.tessellator;
  if(tess.mTessellating)continue;
  auto texture=ui.getTexture(::ResourceLocation{skin.texture?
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
  if(reported!=action->start){
   reported=action->start;
   auto const& a=vertices.front().p;
   logger().info("EPIC_TRAIL first={} vertices={} projection={} {} time={} origin={} {} {} screen={} {} point={} {}",
     view.first,vertices.size(),view.sx,view.sy,seconds,view.origin.x,view.origin.y,view.origin.z,width,height,a.x,a.y);
  }
 }
}
}
