// A focused actor may be animated on a worker. Only copy values across
// the geometry, world camera and HUD passes. Never retain engine pointers.
namespace ol=epic::outline;
static std::atomic<bool> highlightHook{};
struct OutlineStamp {
 aim::Id id{};
 unsigned gen{};
 std::int64_t time{};
 bool valid(aim::Id target,unsigned current,std::int64_t now)const{
  return id==target&&gen==current&&now>=time&&now-time<100;
 }
};
static struct OutlineFrame {
 std::mutex mutex;
 OutlineStamp view,pose;
 unsigned frame{},captured{};
 ol::Camera camera;
 std::vector<ol::Corners> boxes;
} outlineFrame;

// Keep trail depth independent of the optional red target guide.
static aim::Id geometryTarget(){
 if(auto guide=highlightTarget.load())return guide;
 return ribbons::active()?combatTarget.load():0;
}
static void ribbons::targetDepth(View const& view,std::vector<Shadow>& shadows){
 auto id=combatTarget.load();
 if(!id||!highlightHook||!inputActive)return;
 static thread_local std::vector<ol::Corners> model;
 ol::Camera camera;
 {
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(!lock)return;
  auto gen=generation.load();
  auto now=nowMillis();
  if(!f.view.valid(id,gen,now)||!f.pose.valid(id,gen,now)||
     std::abs(view.time-f.view.time)>35||std::abs(view.time-f.pose.time)>35)return;
  camera=f.camera;
  model.assign(f.boxes.begin(),f.boxes.begin()+std::min<std::size_t>(64,f.boxes.size()));
 }
 for(auto const& part:model){
  ol::Corners eye;
  if(!camera.eyeSpace(part,eye,view.sx,view.sy))continue;
  Shadow shadow;
  if(shadow.create(eye))shadows.push_back(shadow);
 }
}

static void captureOutline(aim::Id id,::DataDrivenGeometry const& geo,std::vector<::BoneOrientation> const& bones,bool body=false){
 static thread_local std::vector<ol::Corners> model;
 model.clear();
 for(auto const& part:*geo.mModelParts){
  int i=part.mBoneOrientationIndex;
  if(i<0||size_t(i)>=bones.size())continue;
  auto const& m=*bones[i].mMatrix->_m;
  if(body){
   auto name=bones[i].mName->getString();
   for(char& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
   if(name!="head"&&name!="body"&&name!="abdomen"&&name!="rightarm"&&name!="leftarm"&&
      name!="rightforearm"&&name!="leftforearm"&&name!="rightleg"&&name!="leftleg"&&
      name!="rightshin"&&name!="leftshin")continue;
  }
  for(auto const& cube:*part.mCubes){
   auto const& o=*cube.mOrigin;
   auto const& size=*cube.mSize;
   // The geometry is shared by skin and item-only passes. The latter
   // hide the skin cubes but still animate the full player hierarchy.
   if(part.mNeverRender||(!part.mVisible&&!(body&&bones.size()>=40)))continue;
   if(model.size()>=512)return;
   // ModelPart bounds include inflation in the animated joint's frame.
   // Multi-cube origins are in model space with Y pointing upwards.
   auto const& b=*part.mAABB;
   auto const& pivot=*bones[i].mPivot;
   auto& corners=model.emplace_back();
   for(unsigned n=0;n<8;++n){
    float x,y,z;
    if(part.mCubes->size()==1){
     x=(n&1)?b.max.x:b.min.x;
     y=(n&2)?b.max.y:b.min.y;
     z=(n&4)?b.max.z:b.min.z;
    }else{
     x=o.x-pivot.x+((n&1)?size.x:0);
     y=pivot.y-o.y-((n&2)?0:size.y);
     z=o.z-pivot.z+((n&4)?size.z:0);
    }
    auto row=[&](int j){return m[0][j]*x+m[1][j]*y+m[2][j]*z+m[3][j];};
    corners[n]={row(0),row(1),row(2)};
   }
   if(body)break; // omit clothing and the overlapping joint inserts
  }
 }
 ribbons::Hands wrists;
 if(body&&model.size()>6){
  for(auto const& bone:bones){
   auto name=bone.mName->getString();
   if(name.size()!=9&&name.size()!=8)continue;
   for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
   if(name!="rightitem"&&name!="leftitem")continue;
   auto const& m=*bone.mMatrix->_m;
   epic::pose::Matrix socket;
   for(int row=0;row<3;++row)for(int col=0;col<4;++col)socket.m[4*row+col]=m[col][row];
   if(epic::retarget::rotation(socket,false,true))wrists[name=="rightitem"?0:1]=socket;
  }
  static std::atomic<bool> checked{};
  if(bones.size()>20&&!checked.exchange(true))
   logger().info("EPIC_TRAIL_BODY bones={} cubes={}",bones.size(),model.size());
 }
 if(model.empty())return;
 if(body){ribbons::body(id,model,wrists);return;}
 auto& f=outlineFrame;
 std::unique_lock lock(f.mutex,std::try_to_lock);
 if(!lock)return;
 // A helmet and the body can arrive in separate geometry callbacks.
 auto gen=generation.load();
 if(f.captured!=f.frame||f.pose.id!=id||f.pose.gen!=gen){
  f.boxes.swap(model);
  f.captured=f.frame;
 }else if(f.boxes.size()+model.size()<=512)f.boxes.insert(f.boxes.end(),model.begin(),model.end());
 f.pose={id,gen,nowMillis()};
}

LL_TYPE_INSTANCE_HOOK(FocusHighlight,ll::memory::HookPriority::Normal,DataDrivenRendererV2,&DataDrivenRendererV2::generateFrame,uint,
 ::GameplayRelatedRenderData const& data){
 auto id=geometryTarget();
 ::BaseActorRenderContext* ctx=data.mContext;
 if(ctx&&enabled&&inputActive&&ribbons::active()){
  auto owner=ribbons::actorId.load();
  for(auto const& request:*mRequestedActors){
   auto* actor=request.mActor;
   if(!actor||!actor->hasRuntimeID()||actor->getRuntimeID().rawID!=owner)continue;
   ribbons::capture(*ctx,*actor);
   break;
  }
 }
 if(!id||!enabled||!inputActive||!targetEnabled||!ctx)return origin(data);
 for(auto const& request:*mRequestedActors){
  auto* actor=request.mActor;
  if(!actor||!actor->hasRuntimeID()||actor->getRuntimeID().rawID!=id)continue;
  auto& cam=ctx->mScreenContext.camera;
  auto* impl=ctx->mImpl.get();
  if(!impl||cam.projectionMatrixStack->stack->empty())break;
  auto proj=cam.getProjectionMatrix();
  auto delta=actor->getInterpolatedPosition(ctx->mFrameAlpha)-*impl->mCameraPosition;
  auto vec=[](auto const& v)->ol::Vec{return {v.x,v.y,v.z};};
  auto const& bounds=actor->getAABB();
  auto scale=ol::renderScale(actor->getTypeName(),actor->mScale,bounds.max.x-bounds.min.x,bounds.max.y-bounds.min.y);
  ol::Camera camera{vec(delta),vec(*cam.mForward),vec(*cam.mRight),vec(*cam.mUp),
   std::abs(proj[0][0]),std::abs(proj[1][1]),actor->getInterpolatedBodyRot(ctx->mFrameAlpha),scale};
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(lock){
   ++f.frame;
   f.camera=camera;
   f.view={id,generation.load(),nowMillis()};
  }
  break;
 }
 return origin(data);
}

static void drawOutline(::UIRenderContext& ui,float w,float h){
 auto id=highlightTarget.load();
 if(!id||!targetGuide||!targetEnabled||!highlightHook)return;
 static thread_local std::vector<ol::Corners> boxes;
 ol::Camera camera;
 {
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(!lock)return;
  auto now=nowMillis();
  auto gen=generation.load();
  if(!f.view.valid(id,gen,now)||!f.pose.valid(id,gen,now))return;
  camera=f.camera;boxes=f.boxes;
 }
 static thread_local ol::Mask mask;
 if(!mask.begin(int(w*2),int(h*2)))return;
 ol::Polygon poly;
 for(auto const& box:boxes)if(camera.project(box,poly))mask.add(poly);
 ::mce::Color color(1.f,0.f,0.f,1.f);
 mask.edge([&](float x0,float y0,float x1,float y1){
  ::RectangleArea r{};
  r._x0=x0*w;r._x1=x1*w;r._y0=y0*h;r._y1=y1*h;
  ui.fillRectangle(r,color,1.f);
 });
}
