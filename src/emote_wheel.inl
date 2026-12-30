// The input thread owns pointer movement. The renderer reads the current
// sector, and only the local integrated host can accept a selection.
namespace wheel {
using namespace epic::emote;
static std::atomic<bool> available{},held{};
static std::atomic<std::int64_t> opened{};
static std::atomic<int> dx{},dy{},request{-1};
static std::atomic<int> slots[count]{0,1,2,3,4,5};
static BodyPlayback playback; // previewMutex
// A short tap may arrive entirely between two host ticks. Keep the
// down edge even if the next MoveInputComponent is already neutral.
static std::atomic<bool> interrupted{};
static std::array<std::atomic<unsigned char>,256> motionKeys{};
static std::atomic<unsigned> taps{};
static void readMovement(::IOptionRegistry const& options){
 auto remap=options.getCurrentKeyboardRemapping();
 std::array<unsigned char,256> keys{};
 unsigned found=0;
 if(remap)for(auto const& mapping:*remap->mKeymappings){
  std::string_view action=*mapping.mAction;
  auto mask=action=="key.jump"?16u:epic::dodge::tap(action);
  if(!mask)continue;
  ++found;
  for(auto k:*mapping.mKeys)if(k>0&&k<256)keys[k]|=static_cast<unsigned char>(mask);
 }
 for(unsigned i=0;i<keys.size();++i)motionKeys[i]=keys[i];
 static unsigned last=~0u;
 if(last!=found){last=found;logger().info("EPIC_EMOTE movementMappings={}",found);}
}
static int hover(){return sector(dx.load(),dy.load());}
static void reset(){
 opened=0;held=false;request=-1;interrupted=false;taps=0;
}
static void finish(int slot){
 if(opened.exchange(0))request=valid(slot)?slots[slot].load():-1;
}
static bool input(int code,bool down){
 if(!enabled||!poses||!inputActive)return false;
 unsigned motion=down&&code>0&&code<256?motionKeys[code].load():0;
 if(motion&&battle)taps.fetch_or(motion);
 if(!available)return false;
 if(code&&code==bindings[13].key){
  if(held.exchange(down)==down)return true;
  if(down){
   if(opened){finish(-1);return true;}
   dx=0;dy=0;opened=nowMillis();
  }else if(auto start=opened.load()){
   auto choice=hover();
   // A quick tap with no pointer movement leaves the wheel open
   // for keyboard selection. A held key commits on release.
   if(valid(choice)||nowMillis()-start>=250)finish(choice);
  }
  return true;
 }
 if(motion){
  interrupted=true;
  if(opened)finish(-1);
  return false;
 }
 if(!opened||!down)return false;
 if(code>='1'&&code<='6'){finish(code-'1');return true;}
 if(code==VK_RETURN||code==VK_LBUTTON){finish(hover());return true;}
 if(code==VK_ESCAPE||code==VK_RBUTTON){finish(-1);return true;}
 return false;
}
static void render(::UIRenderContext& ui,float w,float h){
 auto start=opened.load();
 if(!start)return;
 auto selected=hover();
 auto f=std::clamp(float(nowMillis()-start)/300.f,0.f,1.f);
 auto scale=std::min({1.f,w/230.f,h/180.f})*(1.f-.25f*(1.f-f)*(1.f-f));
 auto label=[&](float x,float y,std::string name,bool chosen){
  ::RectangleArea box{x-38*scale,x+38*scale,y-9*scale,y+9*scale};
  auto bg=chosen?::mce::Color(.05f,.42f,.43f,.98f) : ::mce::Color(.035f,.045f,.07f,.88f);
  ui.fillRectangle(box,bg,1.f);
  box._y0+=4.5f*scale;
  ui.drawDebugText(box,std::move(name),::mce::Color(1.f,1.f,1.f,1.f),1.f,
   ::ui::TextAlignment::Center,::TextMeasureData{scale,0.f,true,false,false,::ui::TextAlignment::Center},
   ::CaretMeasureData{-1,false});
 };
 for(int i=0;i<count;++i){
  float r=2.f*std::numbers::pi_v<float>*i/count;
  label(w/2+std::sin(r)*78*scale,h/2-std::cos(r)*68*scale,
   std::to_string(i+1)+" "+clips[slots[i].load()].title,i==selected);
 }
 label(w/2,h/2,"Emotes",false);
 ui.flushText(0.f,std::nullopt);
}
}
