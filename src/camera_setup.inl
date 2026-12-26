namespace skillpanel {static void click();}
namespace tps {
static std::atomic<bool> editing{},apply{},cancel{},showCrosshair{};
static void crosshair(::MinecraftUIRenderContext& ui,float width,float height){
 if(!showCrosshair||editing||ui.mClient.getOptions().getPlayerViewPerspective()!=1)return;
 ::ScreenContext& screen=ui.mScreenContext;
 ::Tessellator& tess=screen.tessellator;
 if(tess.mTessellating)return;
 ::mce::MaterialPtr material(::mce::RenderMaterialGroup::common(),::HashedString("ui_invert_overlay"));
 tess.begin({},::mce::PrimitiveMode::TriangleList,18,false);
 aim::crosshair(int(width),int(height),[&](float x,float y,float w,float h){
  tess.vertex(x,y,0.f);tess.vertex(x,y+h,0.f);tess.vertex(x+w,y+h,0.f);
  tess.vertex(x,y,0.f);tess.vertex(x+w,y+h,0.f);tess.vertex(x+w,y,0.f);
 });
 ::MeshHelpers::renderMeshImmediately(screen,tess,material,::OffscreenCaptureDescription{});
}
static std::atomic<int> mode{1},horizontal{-5},vertical{},distance{6};
static aim::CameraSettings settings(){return {mode.load(),horizontal.load(),vertical.load(),distance.load()};}
static void assign(aim::CameraSettings value){
 mode=value.mode;horizontal=value.horizontal;vertical=value.vertical;distance=value.distance;
}
static void load(std::istream& in){
 aim::CameraSettings cfg;
 if(in>>cfg.mode>>cfg.horizontal>>cfg.vertical>>cfg.distance&&cfg.valid()){
  assign(cfg);
  logger().info("TPS settings loaded mode={} x={} y={} zoom={}",cfg.mode,cfg.horizontal,cfg.vertical,cfg.distance);
 }
}
static void save(std::ostream& out){
 auto cfg=settings();
 out<<' '<<cfg.mode<<' '<<cfg.horizontal<<' '<<cfg.vertical<<' '<<cfg.distance;
}
static void registerMenu(ModMenuApi const* api){
 api->addCategory(modId,"camera","TPS Setup");
 api->addEnum(modId,"camera_mode","Third-person camera","Choose when the rear view moves over your shoulder.",
  "Disabled\0On Aiming\0Always\0",[](void*)->int64_t{return mode.load();},
  [](void*,int64_t v){if(v>=0&&v<=2)mode=int(v);},nullptr);
 auto read=[](void* p)->int64_t{return static_cast<std::atomic<int>*>(p)->load();};
 auto write=[](void* p,int64_t v){
  auto& n=*static_cast<std::atomic<int>*>(p);
  n=int(std::clamp<int64_t>(v,p==&horizontal?-10:p==&vertical?-2:3,p==&vertical?5:10));
 };
 api->addInt(modId,"camera_x","Horizontal position","Negative values move the camera to the right.",-10,10,read,write,&horizontal);
 api->addInt(modId,"camera_y","Vertical position","Raise or lower the view.",-2,5,read,write,&vertical);
 api->addInt(modId,"camera_z","Zoom","Lower values bring the camera closer.",3,10,read,write,&distance);
 api->addButton(modId,"camera_reset","Reset camera","Restore On Aiming and the original offsets.",[](void*){assign({});},nullptr);
}
static bool key(int code,bool down){
 if(!editing)return false;
 auto adjust=[&](std::atomic<int>& n,int change,int min,int max){
  if(down)n=std::clamp(n.load()+change,min,max);
 };
 switch(code){
  case VK_LEFT:case VK_RIGHT:adjust(horizontal,code==VK_LEFT?1:-1,-10,10);break;
  case VK_UP:case VK_DOWN:adjust(vertical,code==VK_UP?1:-1,-2,5);break;
  case VK_PRIOR:case VK_NEXT:adjust(distance,code==VK_PRIOR?-1:1,3,10);break;
  case VK_HOME:if(down)mode=(mode.load()+1)%3;break;
  case VK_RETURN:if(down)apply=true;break;
  case VK_ESCAPE:if(down)apply=true;break;
  default:return down;
 }
 return true;
}
// TPSSettingScreen uses 14-unit hit targets and rotates 16-unit sprites.
struct Cursor {
 int w{},h{};
 float x{},y{},scale{1};
 bool dragging{};
 int cx()const{return w/2;}
 int cy()const{return h/2;}
 int left(int i)const{return i==0?w/5-7:i==2?w-w/5-7:cx()-7;}
 int top(int i)const{return i==1?h/5-7:i==3?h-h/5-7:cy()-7;}
 bool hover(int i)const{return x>=left(i)&&x<left(i)+14&&y>=top(i)&&y<top(i)+14;}
 bool exit()const{return x>w-24&&y<16;}
 bool track()const{return x>=cx()+24&&x<cx()+36&&y>=cy()-26&&y<cy()+38;}
 void slide()const{
  if(x>=cx()+27&&x<=cx()+33&&y>=cy()-25&&y<cy()+37)
   distance=3+std::clamp(int((y-cy()+27)/6),0,7);
 }
};
static std::mutex cursorMutex;
static Cursor cursor;
static bool active(int i){
 return i==0?horizontal<10:i==1?vertical<5:i==2?horizontal> -10:vertical> -2;
}
static void open(){
 std::lock_guard lock(cursorMutex);
 cursor={};apply=false;cancel=false;editing=true;
}
static bool pointer(int action,int data,int x,int y){
 if(!editing)return false;
 std::lock_guard lock(cursorMutex);
 auto& c=cursor;
 if(!c.w)return true;
 // Feed normal pointer movement through to Bedrock. It stores the last
 // position for the next button event, including when GUI scale changes.
 if(action==0||action==1||action==2){
  c.x=x/c.scale;
  c.y=y/c.scale;
 }
 if(action==0||action==7){
  if(c.dragging&&action==0)c.slide();
  return false;
 }else if(action==4&&data){
  distance=std::clamp(distance.load()+(data>0?-1:1),3,10);
 }else if(action==1&&!data)c.dragging=false;
 else if((action==1||action==2)&&data&&c.exit())apply=true;
 else if(action==1&&data){
  constexpr int keys[]{VK_LEFT,VK_UP,VK_RIGHT,VK_DOWN};
  for(int i=0;i<4;++i)if(c.hover(i)&&active(i)){
   key(keys[i],true);skillpanel::click();return true;
  }
  if(c.track()){c.dragging=true;c.slide();skillpanel::click();}
 }
 return true;
}
// Use a transparent Bedrock screen so pointer ownership, GUI scaling and
// focus transitions follow the game rather than the captured HUD.
static std::atomic<AbstractScene*> dialog{};
static std::atomic<bool> closing{};
static bool behindHook{},exitHook{};
static auto stack(IClientInstance& client){
 return client.getSceneFactory().mUseClientInstanceStack?client.getClientSceneStack():client.getMainSceneStack();
}
static bool top(IClientInstance& client){
 auto* scene=dialog.load();
 return scene&&stack(client)->getTopScene()==scene;
}
LL_TYPE_INSTANCE_HOOK(PreviewWorld,ll::memory::HookPriority::Normal,UIScene,&UIScene::$renderGameBehind,bool){
 return static_cast<AbstractScene*>(this)==dialog.load()||origin();
}
LL_TYPE_INSTANCE_HOOK(PreviewExit,ll::memory::HookPriority::Normal,UIScene,&UIScene::$onScreenExit,
 void,bool pop,bool transition,std::shared_ptr<AbstractScene> next){
 auto* me=static_cast<AbstractScene*>(this);
 if(pop&&dialog.compare_exchange_strong(me,nullptr))apply=true;
 origin(pop,transition,std::move(next));
}
static bool begin(IClientInstance& client){
 if(dialog.load()||!behindHook||!exitHook)return false;
 auto page=client.getSceneFactory().createCommonDialogInfoScreen("TPS settings","");
 if(!page)return false;
 closing=false;dialog=page.get();
 open();
 stack(client)->pushScreen(page,false);
 return true;
}
static void requestClose(IClientInstance& client){
 if(top(client)&&!closing.exchange(true))stack(client)->schedulePopScreen(1);
}
static void draw(::UIRenderContext& ui,float width,float height,float inverseScale,glm::vec2 location){
 Cursor c;
 {
  std::lock_guard lock(cursorMutex);
  if(cursor.w!=int(width)||cursor.h!=int(height)){
   cursor.w=int(width);cursor.h=int(height);
   cursor.x=float(cursor.cx());cursor.y=float(cursor.cy());cursor.dragging=false;
  }
  if(inverseScale>0)cursor.scale=1.f/inverseScale;
  cursor.x=location.x;cursor.y=location.y;
  if(cursor.dragging)cursor.slide();
  c=cursor;
 }
 static const ::HashedString material("ui_textured_and_glcolor");
 ::mce::Color white(1.f,1.f,1.f,1.f);
 auto tex=ui.getTexture(::ResourceLocation{::Core::PathView("textures/epicfight/editor/tps")},false);
 auto* data=tex.mClientTexture.get();
 if(data&&data->mIsMissingTexture!=::IsMissingTexture::Yes&&
    (unsigned(data->mTextureLoadState)&unsigned(::TextureLoadState::LoadedBit))){
  auto image=[&](float x,float y,float w,float h,float u,float v,float a,float b){
   ui.drawImage(*data->mClientTexture,{x,y},{w,h},{u/64,v/64},{a/64,b/64},false);
  };
  image(0,0,width,height,61,0,2,64);
  for(int i=0;i<4;++i)
   image(float(c.left(i)),float(c.top(i)),16,16,!active(i)?32.f:c.hover(i)?16.f:0.f,float(i*16),16,16);
  image(float(c.cx()+24),float(c.cy()-26),12,52,48,0,12,52);
  ui.flushImages(white,1.f,material);
 }
 auto fill=[&](float x,float y,float w,float h,::mce::Color color){
  ::RectangleArea rect{x,x+w,y,y+h};ui.fillRectangle(rect,color,1.f);
 };
 fill(float(c.cx()+27),float(c.cy()-23+6*(distance.load()-3)),6,4,white);
 auto text=[&](float x,std::string value,::mce::Color color){
  auto align=::ui::TextAlignment::Left;
  ui.drawDebugText(::RectangleArea{x,width,5,16},std::move(value),color,1.f,
   align,::TextMeasureData{1.f,0.f,true,false,false,align},::CaretMeasureData{-1,false});
 };
 text(6,"TPS settings",white);
 text(float(c.w-24),"Exit",c.exit()?::mce::Color(.439f,.439f,.439f,1.f):white);
 ui.flushText(0.f,std::nullopt);
}
}
