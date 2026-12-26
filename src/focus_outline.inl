// A focused actor may be animated on a worker. Only copy values across
// the geometry, world camera and HUD passes. Never retain engine pointers.
namespace ol=epic::outline;
namespace moblink {static bool shown(std::uint64_t id);}
// Bound equipment has a local pivot. Resolve its sections once per gear
// change on the client, then use the animated wearer matrices on the worker.
struct FocusGear {
 aim::Id id{};
 unsigned gen{};
 std::array<std::string,6> slots;
 struct Part{std::string joint;ol::Corners box;};
 std::vector<Part> parts;
 bool helmet{};
};
static ol::EquipmentBounds gearBounds;
static std::atomic<std::shared_ptr<FocusGear const>> focusGear;
static void loadFocusGear(std::filesystem::path const& path){
 focusGear.store(nullptr);
 std::ifstream input(path);
 gearBounds={};
 if(!gearBounds.load(input))gearBounds={};
}
static void prepareFocusGear(::Actor const& actor,aim::Id id,unsigned gen){
 auto const& type=actor.getTypeName();
 std::array<std::string,6> slots;
 if(gearBounds.armor.contains(type))
  for(int i=0;i<=3;++i)slots[i]=actor.getArmor(static_cast<::SharedTypes::Legacy::ArmorSlot>(i)).getTypeName();
 if(gearBounds.hand.contains(type)){
  slots[4]=actor.getCarriedItem().getTypeName();
  slots[5]=actor.getOffhandSlot().getTypeName();
 }
 auto last=focusGear.load();
 if(last&&last->id==id&&last->gen==gen&&last->slots==slots)return;
 auto gear=std::make_shared<FocusGear>();
 gear->id=id;gear->gen=gen;gear->slots=slots;
 if(type=="minecraft:stray"){
  auto coat=gearBounds.pieces.find("layer:stray");
  if(coat!=gearBounds.pieces.end())try{
   if(auto client=ll::service::getClientInstance()){
    auto image=client->getResourcePackManager().loadTexture(::ResourceLocation{::Core::PathView("textures/entity/skeleton/stray_overlay")});
    for(auto const& p:coat->second){
     if(gear->parts.size()>=384)break;
     double coverage=1;
     bool forearm=p.joint.ends_with("forearm"),shin=p.joint.ends_with("shin");
     if((forearm||shin)&&image.imageFormat==mce::ImageFormat::RGBA8Unorm){
      // The joint split leaves the bottom quarter-pixel of inflation.
      double rows=std::abs(p.y.y)-.25;
      coverage=ol::panelCoverage(image.mWidth,image.mHeight,{image.mImageBytes.data(),image.mImageBytes.size()},
                                 forearm?40:0,32-rows,rows);
     }
     if(coverage>0)gear->parts.push_back({p.joint,p.corners(0,1,1-coverage,1)});
    }
   }
  }catch(...){/* Preserve the skeleton when the clothing texture is unavailable. */}
 }
 double sleeve=1;
 auto material=ol::armorAtlas(slots[1],"_chestplate");
 if(!material.empty())try{
  if(auto client=ll::service::getClientInstance()){
   std::string path="textures/models/armor/"+std::string(material)+"_1";
   auto image=client->getResourcePackManager().loadTexture(::ResourceLocation{::Core::PathView(path)});
   if(image.imageFormat==mce::ImageFormat::RGBA8Unorm)
    sleeve=ol::sleeveCoverage(image.mWidth,image.mHeight,{image.mImageBytes.data(),image.mImageBytes.size()});
  }
 }catch(...){/* Keep the whole panel when the atlas isn't available. */}
 for(unsigned i=1;i<slots.size();++i){
  auto found=gearBounds.pieces.find(slots[i]);
  if(found==gearBounds.pieces.end())continue;
  for(auto const& p:found->second){
   if((i>=4)!=(p.joint=="rightitem"))continue;
   auto emit=[&](ol::Corners box){
    if(gear->parts.size()<384)gear->parts.push_back({i==5?"leftitem":p.joint,box});
   };
   if(i==1&&(p.joint=="rightarm"||p.joint=="leftarm")){
    if(sleeve>0)emit(p.corners(0,1,1-sleeve,1));
    continue;
   }
   if(p.texture=="-"){emit(p.corners());continue;}
   auto client=ll::service::getClientInstance();
   if(!client)continue;
   try{
    auto const& manager=client->getResourcePackManager();
    std::string path="textures/items/"+p.texture;
    auto image=manager.loadTexture(::ResourceLocation{::Core::PathView(path)});
    if(image.imageFormat==mce::ImageFormat::RGBA8Unorm)
     p.columns(image.mWidth,image.mHeight,{image.mImageBytes.data(),image.mImageBytes.size()},emit);
   }catch(...){/* Keep the actor outline when the item asset is unavailable. */}
  }
 }
 // Piglins and villagers use their own head shapes and UVs.
 if(ol::skeleton(type)||type=="minecraft:zombie"||type=="minecraft:husk"||type=="minecraft:drowned"){
  auto atlas=ol::helmetAtlas(slots[0]);
  if(!atlas.empty())try{
   auto client=ll::service::getClientInstance();
   if(client){
    auto const& manager=client->getResourcePackManager();
    std::string path="textures/models/armor/"+std::string(atlas)+"_1";
    auto image=manager.loadTexture(::ResourceLocation{::Core::PathView(path)});
    if(image.imageFormat==mce::ImageFormat::RGBA8Unorm){
     auto start=gear->parts.size();
     ol::helmetFaces(image.mWidth,image.mHeight,{image.mImageBytes.data(),image.mImageBytes.size()},
      [&](ol::Corners box){if(gear->parts.size()<384)gear->parts.push_back({"head",box});});
     if(gear->parts.size()>=384)gear->parts.resize(start);
     gear->helmet=gear->parts.size()>start;
     if(gear->helmet){
      ol::BoundPiece skull{"head","-",{-4,-8,-4},{8,0,0},{0,8,0},{0,0,8}};
      gear->parts.push_back({"head",skull.corners()});
     }
    }
   }
  }catch(...){/* Keep the native head bounds if this pack lacks the atlas. */}
 }
 if(mobCapture)logger().info("EPIC_GEAR id={} main={} sections={}",id,slots[4],gear->parts.size());
 focusGear.store(std::move(gear));
}
static void appendFocusGear(aim::Id id,std::vector<::BoneOrientation> const& bones,std::vector<ol::Corners>& model,ol::ArmVisibility visible){
 auto gear=focusGear.load();
 if(!gear||gear->id!=id||gear->gen!=generation.load()||gear->parts.empty())return;
 for(auto const& bone:bones){
  auto name=bone.mName->getString();
  for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  if(!visible.accepts(name)||(!visible.item&&name=="rightitem"))continue;
  for(auto const& p:gear->parts)if(p.joint==name){
   if(model.size()>=512)return;
   auto const& m=*bone.mMatrix->_m;
   auto& box=model.emplace_back();
   for(unsigned i=0;i<8;++i){
    auto v=p.box[i];
    auto row=[&](int j){return m[0][j]*v.x+m[1][j]*v.y+m[2][j]*v.z+m[3][j];};
    box[i]={row(0),row(1),row(2)};
   }
  }
 }
}
static std::atomic<bool> highlightHook{};
struct OutlineStamp {
 aim::Id id{};
 unsigned gen{};
 std::int64_t time{};
 bool valid(aim::Id target,unsigned current,std::int64_t now)const{
  return id==target&&gen==current&&now>=time&&now-time<100;
 }
};
struct OutlineActor {
 OutlineStamp view,pose;
 unsigned frame{},captured{};
 ol::Camera camera;
 std::vector<ol::Corners> boxes;
 void update(aim::Id id,ol::Camera const& value,unsigned gen,std::int64_t now){
  ++frame;
  camera=value;
  view={id,gen,now};
 }
 void capture(aim::Id id,unsigned gen,std::int64_t now,std::vector<ol::Corners>& model){
  // Armour and body can arrive in separate geometry callbacks.
  if(captured!=frame||pose.id!=id||pose.gen!=gen){
   boxes.swap(model);captured=frame;
  }else if(boxes.size()+model.size()<=512)boxes.insert(boxes.end(),model.begin(),model.end());
  pose={id,gen,now};
 }
};
static struct OutlineFrame:OutlineActor {
 std::mutex mutex;
 std::array<OutlineActor,4> nearby;
} outlineFrame;

static bool depthActor(aim::Id id){
 if(!ribbons::visible()||!id||ribbons::watches(id))return false;
 auto& f=outlineFrame;
 std::unique_lock lock(f.mutex,std::try_to_lock);
 if(!lock)return false;
 for(auto const& other:f.nearby)
  if(other.view.id==id&&other.view.valid(id,generation.load(),nowMillis()))return true;
 return false;
}

// Keep trail depth independent of the optional red target guide.
static aim::Id geometryTarget(){
 if(auto guide=highlightTarget.load())return guide;
 return ribbons::visible()?combatTarget.load():0;
}
static std::size_t ribbons::targetDepth(View const& view,std::vector<Shadow>& shadows){
 if(!highlightHook||!inputActive)return 0;
 auto id=combatTarget.load();
 struct Part{ol::Camera camera;ol::Corners box;};
 static thread_local std::vector<Part> parts;
 parts.clear();
 std::size_t focused{};
 {
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(!lock)return 0;
  auto gen=generation.load();
  auto now=nowMillis();
  auto append=[&](OutlineActor const& actor,aim::Id key,std::size_t limit){
   if(!key||!actor.view.valid(key,gen,now)||!actor.pose.valid(key,gen,now)||
      std::abs(view.time-actor.view.time)>35||std::abs(view.time-actor.pose.time)>35)return;
   for(std::size_t i=0;i<std::min(limit,actor.boxes.size());++i)
    parts.push_back({actor.camera,actor.boxes[i]});
  };
  append(f,id,64);
  focused=parts.size();
  for(auto const& other:f.nearby)if(other.view.id!=id)append(other,other.view.id,16);
 }
 std::size_t bystanders{};
 for(std::size_t i=0;i<parts.size();++i){
  ol::Corners eye;
  if(!parts[i].camera.eyeSpace(parts[i].box,eye,view.sx,view.sy))continue;
  Shadow shadow;
  if(shadow.create(eye)){
   shadows.push_back(shadow);
   bystanders+=i>=focused;
  }
 }
 return bystanders;
}

static void captureOutline(aim::Id id,::DataDrivenGeometry const& geo,std::vector<::BoneOrientation> const& bones,bool body=false,::Actor const* actor=nullptr){
 static thread_local std::vector<ol::Corners> model;
 model.clear();
 bool const skeletal=actor&&ol::skeleton(actor->getTypeName());
 bool const shield=actor&&(actor->getOffhandSlot().getTypeName()=="minecraft:shield"||
                            actor->getCarriedItem().getTypeName()=="minecraft:shield");
 auto const& geometry=geo.mGeoName->getString();
 if(actor&&!shield&&ol::shieldPart(geometry))return;
 if(actor&&(!actor->getCarriedItem().isNull()||!actor->getOffhandSlot().isNull())&&
    std::none_of(bones.begin(),bones.end(),[](auto const& b){return ol::wearerJoint(b.mName->getString());}))return;
 bool trace=false;
 if(actor&&mobCapture.load()&&id==geometryTarget()&&!bones.empty()&&
    ol::actorPart(bones.front().mName->getString(),shield)){
  static thread_local std::vector<std::pair<aim::Id,std::string>> seen;
  if(seen.size()<48&&std::none_of(seen.begin(),seen.end(),[&](auto const& e){return e.first==id&&e.second==geometry;})){
   seen.emplace_back(id,geometry);trace=true;
   logger().info("EPIC_CONTOUR id={} type={} geometry={} main={} off={}",id,actor->getTypeName(),geometry,
                 actor->getCarriedItem().getTypeName(),actor->getOffhandSlot().getTypeName());
  }
 }
 auto gear=actor&&id==highlightTarget.load()?focusGear.load():nullptr;
 bool helmet=gear&&gear->id==id&&gear->gen==generation.load()&&gear->helmet;
 ol::ArmVisibility visible;
 if(actor){
  auto const& type=actor->getTypeName();
  if(type=="minecraft:vindicator"||type=="minecraft:evocation_illager"||type=="minecraft:evoker"||type=="minecraft:witch")
   visible=ol::arms(type,moblink::shown(id),actor->getStatusFlag(::ActorFlags::Angry),
                    actor->getStatusFlag(::ActorFlags::Casting),actor->getStatusFlag(::ActorFlags::Celebrating));
 }
 for(auto const& part:*geo.mModelParts){
  int i=part.mBoneOrientationIndex;
  if(i<0||size_t(i)>=bones.size())continue;
  auto const& m=*bones[i].mMatrix->_m;
  auto const& joint=bones[i].mName->getString();
  if(actor&&(!ol::actorPart(joint,shield)||!visible.accepts(joint)))continue;
  if(helmet&&(joint=="hat"||joint=="head"))continue;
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
   if(trace)logger().info("EPIC_CUBE id={} bone={} size={},{},{} bounds={},{},{} pivot={},{},{}",id,
    bones[i].mName->getString(),size.x,size.y,size.z,b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z,pivot.x,pivot.y,pivot.z);
   auto& corners=model.emplace_back();
   for(unsigned n=0;n<8;++n){
    float x,y,z;
    // Skeleton limbs use two-pixel shafts. A part bound may also
    // enclose attachment space outside the visible limb.
    if(part.mCubes->size()==1&&!(skeletal&&size.x==2.f&&size.z==2.f&&size.y>=10.f)){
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
 if(actor&&id==highlightTarget.load()&&std::any_of(bones.begin(),bones.end(),[](auto const& b){
  auto const& n=b.mName->getString();return n=="rightItem"||n=="rightitem";}))
  appendFocusGear(id,bones,model,visible);
 // Guardians use the legacy actor pass. Their poses arrive here without
 // a V2 render request. Pair them with the world camera for that frame.
 std::optional<indicators::Camera> world;
 if(actor&&id==highlightTarget.load()){
  std::lock_guard lock(indicators::mutex);
  world=indicators::camera;
 }
 auto& f=outlineFrame;
 std::unique_lock lock(f.mutex,std::try_to_lock);
 if(!lock)return;
 auto gen=generation.load();
 auto now=nowMillis();
 if(id==geometryTarget()){
  if(world&&world->gen==gen&&now-world->time<75&&
     (f.view.id!=id||f.view.gen!=gen||f.view.time<world->time)){
   auto vec=[](auto const& v)->ol::Vec{return {v.x,v.y,v.z};};
   auto const& box=actor->getAABB();
   auto scale=ol::renderScale(actor->getTypeName(),actor->mScale,box.max.x-box.min.x,box.max.y-box.min.y);
   f.update(id,{vec(actor->getInterpolatedPosition(world->alpha)-world->eye),vec(world->forward),
             vec(world->right),vec(world->up),world->sx,world->sy,
             actor->getInterpolatedBodyRot(world->alpha),scale},gen,world->time);
  }
  f.capture(id,gen,now,model);
 }
 else for(auto& other:f.nearby)if(other.view.valid(id,gen,now)){
  other.capture(id,gen,now,model);break;
 }
}

// Single-mesh actors can skip the per-geometry accessor entirely. Resolve
// their submitted model at frame time, using the same skeleton as the draw.
static bool outlineModelHook{};
static thread_local struct SubmittedModel {
 aim::Id id{};
 unsigned gen{};
 std::weak_ptr<::Model> model;
} submittedModel;
LL_TYPE_INSTANCE_HOOK(OutlineModel,ll::memory::HookPriority::Normal,DataDrivenRendererV2,&DataDrivenRendererV2::tryAddActor,bool,
 ::Actor& actor,std::shared_ptr<::ActorRenderer> const& renderer,::ShadowContext shadow){
 auto ok=origin(actor,renderer,shadow);
 auto id=geometryTarget();
 if(ok&&id&&renderer&&actor.hasRuntimeID()&&actor.getRuntimeID().rawID==id&&renderer->mModel.get())
  submittedModel={id,generation.load(),renderer->mModel};
 return ok;
}
#include "target_surface.inl"
static void captureSubmitted(aim::Id id,::Actor& actor,bool missing){
 auto* a=actor.mAnimationComponent.get();
 if(!a)return;
 std::shared_ptr<::Model> model;
 if(submittedModel.id==id&&submittedModel.gen==generation.load())model=submittedModel.model.lock();
 if(!model)model=a->mRenderParams->mModel.lock();
 if(!model)return;
 if(id==highlightTarget.load()){
  static thread_local std::vector<ol::Corners> active;
  active.clear();
  try{
   if(surface::collect(id,actor,*model,active)){
    auto& f=outlineFrame;
    std::unique_lock lock(f.mutex,std::try_to_lock);
    if(lock&&f.view.id==id&&id==highlightTarget.load()){
     f.boxes.swap(active);f.captured=f.frame;
     f.pose={id,generation.load(),nowMillis()};
     f.camera.scale=actor.mScale;
    }
    return;
   }
  }catch(...){/* An unavailable model can still use the legacy geometry path. */}
 }
 if(!missing)return;
 auto const& sets=*a->mBoneOrientations;
 for(auto const& geo:*model->mGeometries){
  if(!geo)continue;
  auto it=sets.find(geo->mSkeletalHierarchyIndex);
  // Some baked models use a local geometry index. Resolve by the
  // complete ordered bone list when the global hierarchy key differs.
  if(it==sets.end()){
   auto const& expected=*geo->mDefaultBoneOrientations;
   it=std::find_if(sets.begin(),sets.end(),[&](auto const& entry){
    auto const& rig=entry.second;
    return rig.size()==expected.size()&&std::equal(rig.begin(),rig.end(),expected.begin(),
     [](auto const& left,auto const& right){return left.mName->getString()==right.mName->getString();});
   });
  }
  if(it==sets.end()||it->second.empty())continue;
  captureOutline(id,*geo,it->second,false,&actor);
  return;
 }
}

LL_TYPE_INSTANCE_HOOK(FocusHighlight,ll::memory::HookPriority::Normal,DataDrivenRendererV2,&DataDrivenRendererV2::generateFrame,uint,
 ::GameplayRelatedRenderData const& data){
 auto id=geometryTarget();
 ::BaseActorRenderContext* ctx=data.mContext;
 bool trails=ribbons::visible();
 bool mobTrails=ribbons::mobsActive();
 bool labels=indicators::visible.load()||indicators::captureShoulder.load();
 if(!ctx||!enabled||!inputActive||(!labels&&!trails&&(!id||!targetEnabled)))return origin(data);
 auto& cam=ctx->mScreenContext.camera;
 auto* impl=ctx->mImpl.get();
 if(!impl||cam.projectionMatrixStack->stack->empty())return origin(data);
 auto proj=cam.getProjectionMatrix();
 static thread_local std::vector<std::uint64_t> labelIds;
 labelIds.clear();
 if(labels||id){
  std::lock_guard lock(indicators::mutex);
  auto point=[](auto const& v){return ::Vec3(float(v.x),float(v.y),float(v.z));};
  indicators::camera=indicators::Camera{generation.load(),nowMillis(),point(*impl->mCameraPosition),
                      point(*cam.mForward),point(*cam.mRight),point(*cam.mUp),
                      std::abs(proj[0][0]),std::abs(proj[1][1]),float(ctx->mFrameAlpha)};
  if(labels)for(auto const& label:indicators::frame.labels)labelIds.push_back(label.id);
 }
 if(!trails&&(!id||!targetEnabled)&&labelIds.empty())return origin(data);
 auto vec=[](auto const& v)->ol::Vec{return {v.x,v.y,v.z};};
 ol::Nearby nearby;
 std::optional<ol::Camera> focus;
 ::Actor* focusedActor=nullptr;
 struct Caption {aim::Id key;::Actor* actor;ol::Camera camera;};
 static thread_local std::vector<Caption> captions;
 captions.clear();
 for(auto const& request:*mRequestedActors){
  auto* actor=request.mActor;
  if(!actor||!actor->hasRuntimeID())continue;
  auto key=aim::Id(actor->getRuntimeID().rawID);
  if(trails&&ribbons::watches(key)){ribbons::capture(*ctx,*actor);continue;}
  bool label=std::find(labelIds.begin(),labelIds.end(),key)!=labelIds.end();
  if(!label&&key!=id&&(!trails||!actor->hasCategory(::ActorCategory::Mob)||actor->isPlayer()||
               !actor->isAlive()||actor->isInvisible()))continue;
  auto delta=vec(actor->getInterpolatedPosition(ctx->mFrameAlpha)-*impl->mCameraPosition);
  auto const& bounds=actor->getAABB();
  auto scale=ol::renderScale(actor->getTypeName(),actor->mScale,bounds.max.x-bounds.min.x,bounds.max.y-bounds.min.y);
  if(mobTrails)ribbons::captureMob(*ctx,*actor,key,scale);
  if(!label&&key!=id&&epic::collision::dot(delta,delta)>=81.)continue;
  ol::Camera camera{delta,vec(*cam.mForward),vec(*cam.mRight),vec(*cam.mUp),
   std::abs(proj[0][0]),std::abs(proj[1][1]),actor->getInterpolatedBodyRot(ctx->mFrameAlpha),scale};
  if(label)captions.push_back({key,actor,camera});
  if(key==id){focus=camera;focusedActor=actor;if(!trails&&labelIds.empty())break;}
  else if(trails)nearby.offer(key,camera);
 }
 if(focus||nearby.entries[0].id){
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(lock){
   auto now=nowMillis();
   auto gen=generation.load();
   if(focus)f.update(id,*focus,gen,now);
   if(nearby.entries[0].id)for(std::size_t i=0;i<f.nearby.size();++i){
    auto const& e=nearby.entries[i];
    f.nearby[i].update(e.id,e.camera,gen,now);
   }
  }
 }
 auto result=origin(data);
 if(focusedActor&&id==geometryTarget()){
  auto& f=outlineFrame;
  std::unique_lock lock(f.mutex,std::try_to_lock);
  if(lock&&f.view.id==id){
   bool missing=f.captured!=f.frame||f.pose.id!=id;
   lock.unlock();
   captureSubmitted(id,*focusedActor,missing);
  }
 }
 // Project the top of the posed mesh instead of assuming that collision
 // height includes ears, horns, raised arms or the near side of a large mob.
 if(!labelIds.empty()){
  static thread_local std::vector<indicators::Roof> tops;
  static thread_local std::vector<ol::Corners> parts;
  tops.clear();
  for(auto const& cap:captions){
   auto camera=cap.camera;
   parts.clear();
   if(cap.key==id){
    auto& f=outlineFrame;
    std::unique_lock lock(f.mutex,std::try_to_lock);
    if(lock&&f.pose.valid(id,generation.load(),nowMillis())){
     parts=f.boxes;camera=f.camera;
    }
   }
   if(parts.empty()){
    auto* anim=cap.actor->mAnimationComponent.get();
    auto model=anim?anim->mRenderParams->mModel.lock():nullptr;
    if(!model)continue;
    try{
     if(!surface::collect(cap.key,*cap.actor,*model,parts,false))continue;
    }catch(...){continue;}
    camera.scale=cap.actor->mScale;
   }
   double top=1.;
   for(auto const& box:parts){
    ol::Polygon poly;
    if(camera.project(box,poly))for(auto const& p:poly)top=std::min(top,p.y);
   }
   if(top<1.)tops.push_back({cap.key,float(top)});
  }
  std::lock_guard lock(indicators::mutex);
  indicators::roofs.swap(tops);indicators::roofTime=nowMillis();indicators::roofGen=generation.load();
 }
 return result;
}

static void drawOutline(::MinecraftUIRenderContext& ui,float w,float h,int width,int height){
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
 if(!mask.begin(width,height))return;
 ol::Polygon poly;
 for(auto const& box:boxes)if(camera.project(box,poly))mask.add(poly);
 ::ScreenContext& screen=ui.mScreenContext;
 ::Tessellator& tess=screen.tessellator;
 if(tess.mTessellating)return;
 // Batch the gradient instead of issuing a draw call per boundary pixel.
 static thread_local std::vector<ol::Mask::Span> spans;
 spans.clear();
 mask.edge([&](ol::Mask::Span span){spans.push_back(span);});
 if(spans.empty())return;
 ::mce::MaterialPtr mat(::mce::RenderMaterialGroup::common(),::HashedString("ui_fill_gradient"));
 float sx=w/width,sy=h/height;
 constexpr std::size_t batch=8192;
 for(std::size_t i=0;i<spans.size();i+=batch){
  auto end=std::min(spans.size(),i+batch);
  tess.begin({},::mce::PrimitiveMode::TriangleList,int((end-i)*6),false);
  for(auto j=i;j<end;++j){
   auto const& span=spans[j];
   float x=span.x*sx,r=span.end*sx,y=span.y*sy,b=(span.y+1)*sy;
   tess.color(std::min(1.f,.42f+span.shade.red/125.f),.025f,.015f,span.shade.alpha/4.f);
   tess.vertex(x,y,0.f);tess.vertex(x,b,0.f);tess.vertex(r,b,0.f);
   tess.vertex(x,y,0.f);tess.vertex(r,b,0.f);tess.vertex(r,y,0.f);
  }
  ::MeshHelpers::renderMeshImmediately(screen,tess,mat,::OffscreenCaptureDescription{});
 }
}
