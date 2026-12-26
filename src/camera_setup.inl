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
 if(in>>cfg.mode>>cfg.horizontal>>cfg.vertical>>cfg.distance&&cfg.valid())assign(cfg);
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
  n=int(std::clamp<int64_t>(v,p==&horizontal?-10:p==&vertical?-2:6,p==&vertical?5:10));
 };
 api->addInt(modId,"camera_x","Horizontal position","Negative values move the camera to the right.",-10,10,read,write,&horizontal);
 api->addInt(modId,"camera_y","Vertical position","Raise or lower the view.",-2,5,read,write,&vertical);
 api->addInt(modId,"camera_z","Zoom","Lower values bring the camera closer.",6,10,read,write,&distance);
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
  case VK_PRIOR:case VK_NEXT:adjust(distance,code==VK_PRIOR?-1:1,6,10);break;
  case VK_HOME:if(down)mode=(mode.load()+1)%3;break;
  case VK_RETURN:if(down)apply=true;break;
  case VK_ESCAPE:if(down)cancel=true;break;
  default:return false;
 }
 return true;
}
static void draw(::UIRenderContext& ui,float width){
 auto text=[&](float y,std::string value){
  ui.drawDebugText(::RectangleArea{0,width,y,y+12},std::move(value),::mce::Color(1.f,1.f,1.f,1.f),1.f,
    ::ui::TextAlignment::Center,::TextMeasureData{1.f,0.f,true,false,false,::ui::TextAlignment::Center},
    ::CaretMeasureData{-1,false});
 };
 auto cfg=settings();
 text(14,"TPS Setup    X "+std::to_string(cfg.horizontal)+"    Y "+std::to_string(cfg.vertical)+"    Zoom "+std::to_string(cfg.distance));
 text(28,"Arrows  Move     Page Up / Down  Zoom");
 text(42,std::string("Home  Camera mode    ")+(cfg.mode==2?"Always":cfg.mode==1?"On Aiming":"Disabled"));
 text(56,"Enter  Save     Esc  Cancel");
 ui.flushText(0.f,std::nullopt);
}
}
