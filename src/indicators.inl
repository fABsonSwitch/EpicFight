// EntityUI is drawn after world lighting. Project with the same camera as
// the silhouette. Only value copies cross the client and renderer threads.
namespace indicators {
struct Label {
 ::Vec3 last,position;
 std::uint64_t id{};
 epic::health::Reading hp{};
 epic::health::Art art{};
 bool marker{},flash{},damage{},goldLoss{},shieldLoss{};
};
struct Frame {
 unsigned gen{};
 std::int64_t time{};
 std::vector<Label> labels;
};
struct Camera {
 unsigned gen{};
 std::int64_t time{};
 ::Vec3 eye,forward,right,up;
 float sx{},sy{},alpha{};
};
static std::mutex mutex;
static Camera camera;
static std::atomic<bool> captureShoulder{};
static Frame frame;
struct Roof {std::uint64_t id;float y;};
static std::vector<Roof> roofs;
static std::int64_t roofTime{};
static unsigned roofGen{};
static std::atomic<bool> visible{};
static void publish(Frame&& next){
 std::lock_guard lock(mutex);
 frame=std::move(next);
 visible=!frame.labels.empty();
}
static Label attach(::Actor& actor,::Vec3 position){
 auto delta=actor.getInterpolatedPosition(0.f)-actor.getInterpolatedPosition(1.f);
 return {position+delta,position,actor.getRuntimeID().rawID};
}
static void render(::UIRenderContext& ui,float w,float h){
 if(!visible)return;
 Camera cam;
 static thread_local Frame scene;
 static thread_local std::vector<Roof> tops;
 {
  std::lock_guard lock(mutex);
  auto now=nowMillis();
  if(camera.gen!=generation.load()||frame.gen!=camera.gen||
     now-camera.time>150||now-frame.time>200)return;
  cam=camera;scene=frame;
  tops.clear();
  if(roofGen==cam.gen&&now-roofTime<100)tops=roofs;
 }
 auto dot=[](::Vec3 a,::Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;};
 auto location=[&](Label const& item){return item.last+(item.position-item.last)*cam.alpha-cam.eye;};
 std::sort(scene.labels.begin(),scene.labels.end(),[&](auto const& a,auto const& b){
  return dot(location(a),cam.forward)>dot(location(b),cam.forward);
 });
 static const ::HashedString material("ui_textured_and_glcolor");
 const ::mce::Color white(1.f,1.f,1.f,1.f);
 auto marker=std::find_if(scene.labels.begin(),scene.labels.end(),[](auto const& l){return l.marker;});
 for(auto const& label:scene.labels){
  auto d=location(label);
  auto depth=dot(d,cam.forward);
  if(!(depth>.1f))continue;
  float sx=w*.5f*cam.sx/depth,sy=h*.5f*cam.sy/depth;
  float x=w*.5f+sx*dot(d,cam.right),y=h*.5f-sy*dot(d,cam.up);
  if(!(sx>0&&sy>0&&std::isfinite(x+y+sx+sy)&&x>=-.5f*sx&&x<=w+.5f*sx&&y<=h+.5f*sy))continue;
  auto roof=std::find_if(tops.begin(),tops.end(),[&](auto const& roof){return roof.id==label.id;});
  float top=roof!=tops.end()?h*roof->y:h;
  if(y < -4*sy&&roof==tops.end())continue;
  bool targeted=marker!=scene.labels.end()&&marker->id==label.id;
  int count=std::popcount(label.hp.icons);
  if(label.marker)for(auto const& other:scene.labels)if(!other.marker&&label.id==other.id)count=std::popcount(other.hp.icons);
  auto pos=epic::health::place(w,h,x,y,top,sx,sy,count,targeted);
  x=pos.x;y=pos.y;sx=pos.sx;sy=pos.sy;
  if(label.marker)y-=.22f*sy;
  auto image=[&](std::string const& path,float left,float top,float width,float height,
                 float u,float v,float du,float dv,float size){
   if(!(width>0&&height>0&&du>0&&dv>0))return;
   auto tex=ui.getTexture(::ResourceLocation{::Core::PathView(path)},false);
   auto* data=tex.mClientTexture.get();
   // Async texture requests may return the placeholder on first use.
   // Metadata can arrive independently of the image itself.
   if(!data||data->mIsMissingTexture==::IsMissingTexture::Yes||
      !(static_cast<unsigned>(data->mTextureLoadState)&static_cast<unsigned>(::TextureLoadState::LoadedBit)))return;
   // The world bloom pass may be disabled. Keep this halo in HUD space
   // and sample the same atlas region so transparent icon corners stay clear.
   float halo=std::clamp(sy*.012f,.45f,1.4f);
   for(float radius:{2.f*halo,halo}){
    ui.drawImage(*data->mClientTexture,{x+left*sx-radius,y+top*sy-radius},
                 {sx*width+radius*2,sy*height+radius*2},{u/size,v/size},{du/size,dv/size},false);
    ui.flushImages(white,radius==halo?.23f:.10f,material);
   }
   ui.drawImage(*data->mClientTexture,{x+left*sx,y+top*sy},{sx*width,sy*height},
                {u/size,v/size},{du/size,dv/size},false);
   ui.flushImages(white,1.f,material);
  };
  auto solid=[&](float left,float top,float width,float height,::mce::Color tint){
   ::RectangleArea rect{x+left*sx,x+(left+width)*sx,y+top*sy,y+(top+height)*sy};
   ui.fillRectangle(rect,tint,1.f);
  };
  static const std::string battleAtlas="textures/particle/epicfight_battle";
  if(label.marker){
   if(label.flash)image(battleAtlas,-.1f,-.1f,.2f,.2f,132,0,35,36,256);
   else image(battleAtlas,-.1f,-.1f,.2f,.2f,97,2,31,31,256);
   continue;
  }
  auto const& r=label.hp;
  auto art=label.art;
  static const std::string first="textures/particle/epicfight_health1",second="textures/particle/epicfight_health2";
  auto const& atlas=art.sheet==1?first:second;
  float fill=r.fill();
  constexpr float half=.048828125f,loss=3.75f/128;
  image(atlas,-.5f,-half,fill,2*half,0,float(art.row+5),64*fill,5,64);
  image(atlas,fill-.5f,-half,1-fill,2*half,64*fill,float(art.row),64*(1-fill),5,64);
  auto band=r.gold();
  if(band.end>band.begin){
   float span=band.end-band.begin;
   image(second,band.begin-.5f,-half,span,2*half,64*band.begin,59,64*span,5,64);
   if(label.goldLoss&&band.loss>0)solid(band.end-band.loss-.5f,-loss,band.loss,2*loss,{1.f,18.f/255,0.f,100.f/255});
  }
  float end=std::min(31.f/32,r.animated/r.max);
  if(label.damage&&end>fill)solid(fill-.5f,-loss,end-fill,2*loss,
     {1.f,art.sheet==1&&art.row==0?1.f:0.f,0.f,art.fallback?1.f:100.f/255});
  if(float current=r.shieldFill();current>0){
   constexpr float height=.08f-half;
   image(battleAtlas,-.5f,half,current,height,1,5,std::floor(62*current)-1,5,256);
   image(battleAtlas,current-.5f,half,1-current,height,1+62*current,0,62*(1-current),5,256);
   auto old=std::clamp(r.animatedShield/r.maximumShield,0.f,1.f);
   if(label.shieldLoss&&old>current)solid(current-.5f,half,old-current,height,{1.f,18.f/255,0.f,136.f/255});
  }
  int index=0;
  for(auto bits=r.icons;bits;bits&=bits-1){
   unsigned i=std::countr_zero(bits);
   auto p=epic::health::icon(std::popcount(r.icons),index++);
   static constexpr std::string_view names[]={"-", "speed", "slowness", "haste", "mining_fatigue", "strength", "-", "-", "jump_boost", "nausea", "regeneration", "resistance", "fire_resistance", "water_breathing", "invisibility", "blindness", "night_vision", "hunger", "weakness", "poison", "wither", "health_boost", "absorption", "-", "levitation", "poison", "conduit_power", "slow_falling", "bad_omen", "village_hero", "darkness", "trial_omen", "wind_charged", "weaving", "oozing", "infested", "raid_omen", "breath_of_the_nautilus", "frozen", "stun_immunity", "instability1", "instability2", "instability3"};
   if(i>=std::size(names)||names[i]=="-")continue;
   auto path=i>=39?"textures/particle/epicfight_status_"+std::to_string(i):
                    "textures/ui/"+std::string(names[i])+"_effect";
   image(path,-p.left-.15f,-p.y-.15f,.3f,.3f,0,0,1,1,1);
  }
 }
}
}
