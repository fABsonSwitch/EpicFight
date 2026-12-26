// The active entity can change model, texture and visible bones independently.
// Resolve the current controller on the render thread. Queue texture decoding
// on the client, sharing only alpha values across the two threads.
namespace surface {
struct Cache {
 std::mutex mutex;
 unsigned generation{};
 std::vector<std::string> pending;
 std::unordered_map<std::string,std::shared_ptr<ol::Cutout const>> images;
 size_t bytes{};
} cache;
static auto request(std::string const& path){
 std::lock_guard lock(cache.mutex);
 auto& image=cache.images[path];
 if(!image&&cache.pending.size()<16&&std::find(cache.pending.begin(),cache.pending.end(),path)==cache.pending.end())
  cache.pending.push_back(path);
 return image;
}
static void prepare(unsigned gen){
 std::string path;
 {
  std::lock_guard lock(cache.mutex);
  if(cache.generation!=gen||cache.bytes>32*1024*1024||cache.images.size()>128){
   cache.generation=gen;cache.images.clear();cache.pending.clear();cache.bytes=0;
  }
  if(cache.pending.empty())return;
  path=cache.pending.back();cache.pending.pop_back();
 }
 auto cutout=std::make_shared<ol::Cutout>();
 try{
  if(auto client=ll::service::getClientInstance()){
   auto image=client->getResourcePackManager().loadTexture(::ResourceLocation{::Core::PathView(path)});
   if(image.imageFormat==mce::ImageFormat::RGBA8Unorm)
    cutout->load(image.mWidth,image.mHeight,{image.mImageBytes.data(),image.mImageBytes.size()});
  }
 }catch(...){}
 std::lock_guard lock(cache.mutex);
 if(cache.generation==gen){
  cache.bytes+=cutout->bits.size();
  cache.images[path]=std::move(cutout);
 }
}
static float scalar(::ExpressionNode const& node,::RenderParams& params,float fallback){
 if(auto p=std::get_if<float>(&*node.mImpl))return *p;
 if(!std::get<0>(*node.mImpl))return fallback;
 auto const& value=node.evalGeneric(params);
 if(value.mType!=::MolangScriptArgType::Float)return fallback;
 float f=value.mPOD.mFloat;
 return std::isfinite(f)?f:fallback;
}
static std::string texture(::RenderController const& rc,::ActorResourceDefinition const& def,::RenderParams& params){
 auto const& map=*def.mTextureMap;
 if(map.empty())return {};
 auto entry=map.find("default");
 if(map.size()==1)entry=map.begin();
 else if(!rc.mTextures->empty()){
  auto const& tex=rc.mTextures->front();
  if(tex.mImpl->index()==0&&std::get<0>(*tex.mImpl)){
   auto const& arg=tex.evalGeneric(params);
   if(arg.mType==::MolangScriptArgType::Variant)
    if(auto set=std::get_if<::MolangClientTextureSet>(&arg.mData)){
     auto name=set->mName->getString();
     if(name.starts_with("texture."))name.erase(0,8);
     if(auto found=map.find(name);found!=map.end())entry=found;
    }
  }
 }
 if(entry==map.end())return {};
 return entry->second.mResourceLocations->mColorLocation->mPath->value;
}
static void append(std::vector<ol::Corners>& out,::DataDrivenGeometry const& geo,std::vector<::BoneOrientation> const& bones,
                   ::RenderController const& rc,::RenderParams& params,ol::Cutout const* alpha,ol::Vec scale,bool shield){
 std::vector<std::pair<std::string_view,bool>> rules;
 for(auto const& [name,v]:*rc.mPartVisibility)rules.emplace_back(name,scalar(v,params,1)!=0);
 for(auto const& part:*geo.mModelParts){
  int i=part.mBoneOrientationIndex;
  if(i<0||size_t(i)>=bones.size()||part.mNeverRender)continue;
  auto const& joint=bones[i].mName->getString();
  if(!ol::actorPart(joint,shield))continue;
  bool visible=part.mVisible;
  for(auto const& [pattern,show]:rules)if(ol::matchesPart(pattern,joint))visible=show;
  if(!visible)continue;
  auto const& m=*bones[i].mMatrix->_m;
  auto const& pivot=*bones[i].mPivot;
  for(auto const& cube:*part.mCubes){
   if(out.size()>=2048)return;
   auto const& o=*cube.mOrigin;auto const& size=*cube.mSize;
   auto const& cp=*cube.mCubePivot;auto const& r=*cube.mRotation;
   ol::Vec origin{cp.x-pivot.x,pivot.y-cp.y,cp.z-pivot.z};
   ol::Corners corners;
   for(int n=0;n<8;++n){
    ol::Vec p{o.x-pivot.x+((n&1)?size.x:0),pivot.y-o.y-((n&2)?0:size.y),o.z-pivot.z+((n&4)?size.z:0)};
    corners[n]=ol::turnCube(p,origin,{r.x,r.y,r.z});
   }
   auto const& bounds=*part.mAABB;
   auto adjust=ol::fitJoint(corners,{bounds.min.x,bounds.min.y,bounds.min.z},
                                    {bounds.max.x,bounds.max.y,bounds.max.z},{r.x,r.y,r.z});
   for(int n=0;n<8;++n){
    auto p=corners[n]+adjust;
    auto row=[&](int j){return m[0][j]*p.x+m[1][j]*p.y+m[2][j]*p.z+m[3][j];};
    corners[n]={row(0)*scale.x,24+(row(1)-24)*scale.y,row(2)*scale.z};
   }
   auto const& dims=*part.mTexSize;
   bool clipped=false;
   if(alpha&&alpha->width&&dims.x>0&&dims.y>0){
    for(unsigned side=0;side<6;++side){
     auto const& f=(*cube.mFaceData)[side];
     if(!f.mFaceValid)continue;
     clipped|=alpha->trace(f.mUV->x/dims.x,f.mUV->y/dims.y,f.mUVSize->x/dims.x,f.mUVSize->y/dims.y,
        [&](double u,double v,double u1,double v1){
         if(out.size()<2048)out.push_back(ol::faceRect(corners,side,unsigned(f.mUvRotation),u,v,u1,v1));
        });
    }
   }
   if(!clipped)out.push_back(corners);
  }
 }
}
static bool collect(aim::Id id,::Actor& actor,::Model const& model,std::vector<ol::Corners>& out,bool detail=true){
 auto* a=actor.mAnimationComponent.get();if(!a)return false;
 auto& params=*a->mRenderParams;
 auto dd=params.mModel.lock();
 if(!dd||dd.get()!=&model||params.mActor!=&actor)return false;
 auto def=dd->mResourceDefinition.lock();
 if(!def||model.mRenderControllers->empty())return false;
 auto const& rigs=*a->mBoneOrientations;
 double scale=1;
 ol::Vec axes{1,1,1};
 for(auto const& [key,expr]:*def->mActorScripts){
  auto const& name=key.getString();
  if(name=="scale")scale=scalar(expr,params,1);
  if(name=="scalex")axes.x=scalar(expr,params,1);
  if(name=="scaley")axes.y=scalar(expr,params,1);
  if(name=="scalez")axes.z=scalar(expr,params,1);
 }
 if(!(scale>0&&scale<128))return false;
 bool hasShield=actor.getOffhandSlot().getTypeName()=="minecraft:shield"||actor.getCarriedItem().getTypeName()=="minecraft:shield";
 bool gear=false;
 for(auto const& [rc,condition]:*model.mRenderControllers){
  if(!rc||scalar(condition,params,1)==0)continue;
  auto geo=rc->getGeometry(params);
  if(!geo)continue;
  auto const& expected=*geo->mDefaultBoneOrientations;
  auto rig=rigs.find(geo->mSkeletalHierarchyIndex);
  auto matches=[&](auto const& entry){
   auto const& bones=entry.second;
   return bones.size()==expected.size()&&std::equal(bones.begin(),bones.end(),expected.begin(),
     [](auto const& x,auto const& y){return x.mName->getString()==y.mName->getString();});
  };
  if(rig==rigs.end()||!matches(*rig))rig=std::find_if(rigs.begin(),rigs.end(),matches);
  if(rig==rigs.end()||rig->second.empty())continue;
  auto const& bones=rig->second;
  // Split player rigs already have their own held item and armour capture.
  if(bones.size()>=40&&std::any_of(bones.begin(),bones.end(),[](auto const& b){
    return b.mName->getString().starts_with("epicfight_grip");}))return false;
  std::string path=detail?texture(*rc,*def,params):std::string{};
  auto alpha=path.empty()?nullptr:request(path);
  double factor=scale;
  if(actor.isBaby()&&geo->mGeoName->getString()=="baby"&&scale>1)factor=1;
  append(out,*geo,bones,*rc,params,alpha.get(),axes*factor,hasShield);
  if(detail&&!gear&&std::any_of(bones.begin(),bones.end(),[](auto const& b){
    auto const& n=b.mName->getString();return n=="rightItem"||n=="rightitem";})){
   appendFocusGear(id,bones,out,{});gear=true;
  }
 }
 return !out.empty();
}
}
