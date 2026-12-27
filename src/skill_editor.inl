// Client input and rendering share only a snapshot with the integrated host.
namespace skillpanel {
using namespace epic::skills;
using namespace epic::skills::editor;
static std::atomic<bool> opened{};
// Input can close the panel before the next client tick. Keep its click
// independent of the page lifetime and out of the world sound channel.
static std::atomic<unsigned> clicks{};
static void click(){clicks.fetch_add(1,std::memory_order_relaxed);}
static void playClicks(LocalPlayer& player){
 auto count=clicks.exchange(0,std::memory_order_relaxed);
 if(!count)return;
 try{
  auto engine=player.getLevel().getSoundPlayer();
  for(unsigned i=0;i<count;++i)engine->playUI("random.click",.25f,1.f);
 }catch(...){logger().warn("Skill menu audio unavailable");}
}
static std::mutex mutex;
struct Description {std::string body;std::vector<std::string> stats;};
static std::array<Description,entries.size()+1> descriptions;
static void load(std::filesystem::path const& path){
 std::ifstream file(path);
 std::string line;
 descriptions={};
 while(std::getline(file,line)){
  std::istringstream fields(line);
  std::string name,stat;
  if(!std::getline(fields,name,'\t'))continue;
  for(auto& e:entries)if(e.name==name){
   auto& page=descriptions[unsigned(e.id)];
   std::getline(fields,page.body,'\t');
   for(auto pos=page.body.find("\\n");pos!=std::string::npos;pos=page.body.find("\\n",pos+1))
    page.body.replace(pos,2,"\n");
   while(std::getline(fields,stat,'\t'))page.stats.push_back(stat);
  }
 }
}
struct Screen {
 epic::skills::editor::Model model;
 Request pending;
 Slot category{Slot::count};
 Id detail{};
 int book{-1},destination{};
 bool available{},selecting{};
 void learn(){
  auto* e=lookup(detail);
  if(book<0||!available||!e||pending.skill!=Id::none)return;
  click();
  if(passive(e->slot)&&!selecting){destination=0;selecting=true;return;}
  pending={detail,selecting?passives[destination]:e->slot};
 }
 unsigned gen{};
 std::uint64_t actor{};
 int first{},tab{-1},row{-1};
 bool mouse{},drag{};
 float x{},y{},scale{1};
 void focus(int index){
  if(!model.size)return;
  row=std::clamp(index,0,model.size-1);
  first=std::clamp(first,std::max(0,row-rows+1),row);
 }
 void choose(int index,bool pressed=false){
  if(index<0||index>=model.count)return;
  auto s=model.tabs[index];
  if(!passive(s)&&model.locked(s))return;
  if(pressed)click();
  tab=index;category=s;first=0;row=-1;
  model.size=0;
 }
 void activate(bool details,bool remove){
  if(row<0||row>=model.size)return;
  auto id=model.choices[row];
  if(details){click();detail=id;return;}
  if(pending.skill!=Id::none)return;
  pending=model.action(id,remove);
  if(pending.skill!=Id::none)click();
 }
 int hoverTab()const{
  if(x< -96||x>=-78||y< -82)return -1;
  int i=int((y+82)/18);
  return i<model.count?i:-1;
 }
 int hoverRow()const{
  if(x< -69||x>=78||y< -78||y>=78)return -1;
  int i=int((y+78)/26);
  return y+78-i*26<24&&first+i<model.size?first+i:-1;
 }
 bool overX()const{
  float dy=y+78-(row-first)*26;
  return x>=66&&x<75&&dy>=3&&dy<12;
 }
 void scroll(){first=int(std::clamp((y+72.5f)/140.f,0.f,1.f)*model.last()+.5f);}
};
static Screen page;
static void close(){
 if(opened){std::lock_guard lock(mutex);opened=false;page={};}
}
static bool key(int k,bool down){
 if(!opened)return false;
 std::lock_guard lock(mutex);
 auto& s=page;
 if(!down)return k==VK_ESCAPE||k==bindings[10].key;
 if(k==VK_ESCAPE||k==bindings[10].key){
  if(s.selecting)s.selecting=false;
  else if(s.detail!=Id::none&&s.book<0)s.detail=Id::none;
  else opened=false;
  return true;
 }
 if(s.detail!=Id::none){
  if(k==VK_RETURN)s.learn();
  else if(s.selecting){
   if(k==VK_LEFT||k==VK_RIGHT||(k>=49&&k<=51))s.mouse=false;
   if(k==VK_LEFT||k==VK_RIGHT)s.destination=(s.destination+(k==VK_RIGHT?1:2))%3;
   if(k>=49&&k<=51)s.destination=k-49;
  }
  return true;
 }
 s.mouse=false;
 if(k==VK_LEFT)s.row=-1;
 if(k==VK_UP||k==VK_DOWN){
  int d=k==VK_DOWN?1:-1;
  if(s.row>=0)s.focus(s.row+d);
  else if(s.model.count)s.choose(s.tab<0?0:(s.tab+d+s.model.count)%s.model.count);
 }else if(k==VK_RIGHT||k==VK_RETURN){
  if(s.row>=0)s.activate(k==VK_RIGHT,false);
  else if(s.tab<0)s.choose(0,true);
  else s.focus(0);
 }else if(k==VK_DELETE)s.activate(false,true);
 else if(k>=49&&k<=53)s.choose(k-49,true);
 return true;
}
static bool pointer(int action,int data,int dx,int dy){
 if(!opened)return false;
 std::lock_guard lock(mutex);
 auto& s=page;
 if(action==0||action==7){
  if(!dx&&!dy)return true;
  s.mouse=true;
  float a=s.detail==Id::none?111.f:192.f,b=s.detail==Id::none?105.f:140.f;
  s.x=std::clamp(s.x+dx*.25f/s.scale,-a,a);
  s.y=std::clamp(s.y+dy*.25f/s.scale,-b,b);
  if(s.drag)s.scroll();
 }else if(s.detail!=Id::none){
  if(action==2&&data&&s.book<0)s.detail=Id::none;
  if(action==1&&data&&s.book>=0){
   if(s.selecting){
    int i=slotAt(s.x,s.y);
    if(i>=0){s.destination=i;s.learn();}
   }else if(overLearn(s.x,s.y))s.learn();
  }
  return true;
 }else if(action==4&&data)s.first=std::clamp(s.first+(data>0?-1:1),0,s.model.last());
 else if(action==1&&!data)s.drag=false;
 else if((action==1||action==2)&&data){
  s.mouse=true;
  if(action==1&&s.x>=80&&s.x<92&&s.y>=-80&&s.y<75&&s.model.last()){
   s.drag=true;s.scroll();
  }else if(s.hoverTab()>=0){if(action==1)s.choose(s.hoverTab(),true);}
  else{
   s.row=s.hoverRow();
   bool equipped=s.row>=0&&s.model.location(s.model.choices[s.row])!=Slot::count;
   s.activate(action==2,equipped&&s.overX());
  }
 }
 return true;
}
static std::string title(Slot slot){
 for(unsigned i=0;i<categories.size();++i)if(categories[i]==slot)return labels[i];
 return "Passive";
}
static void render(::UIRenderContext& ui,float w,float h){
 Screen s;
 {
  std::lock_guard lock(mutex);
  page.scale=std::min({1.f,w/390.f,h/284.f});
  if(page.detail==Id::none)page.scale=std::min({1.f,w/222.f,h/212.f});
  s=page;
 }
 float z=s.scale,cx=std::floor(w/2),cy=std::floor(h/2);
 auto white=::mce::Color(1.f,1.f,1.f,1.f),black=::mce::Color(0.f,0.f,0.f,1.f);
 static const ::HashedString material("ui_textured_and_glcolor");
 auto box=[&](float x,float y,float a,float b){return ::RectangleArea{cx+x*z,cx+(x+a)*z,cy+y*z,cy+(y+b)*z};};
 auto fill=[&](float x,float y,float a,float b,::mce::Color color){
  auto rect=box(x,y,a,b);ui.fillRectangle(rect,color,1.f);
 };
 auto image=[&](std::string_view name,float x,float y,float a,float b,float u=0,float v=0,float du=256,float dv=256){
  std::string path=name.starts_with("items/")?"textures/"+std::string(name):"textures/epicfight/editor/"+std::string(name);
  auto tex=ui.getTexture(::ResourceLocation{::Core::PathView(path)},false);
  auto* data=tex.mClientTexture.get();
  if(!data||data->mIsMissingTexture==::IsMissingTexture::Yes||
     !(unsigned(data->mTextureLoadState)&unsigned(::TextureLoadState::LoadedBit)))return;
  ui.drawImage(*data->mClientTexture,{cx+x*z,cy+y*z},{a*z,b*z},{u/256,v/256},{du/256,dv/256},false);
  ui.flushImages(white,1.f,material);
 };
 auto text=[&](float x,float y,float a,std::string value,::mce::Color color,bool center=false){
  // Bedrock's debug font adds a one-unit top bearing.
  auto rect=box(x,y-1,a,11);
  auto align=center?::ui::TextAlignment::Center: ::ui::TextAlignment::Left;
  ui.drawDebugText(rect,std::move(value),color,1.f,align,::TextMeasureData{z,0.f,false,false,false,align},::CaretMeasureData{-1,false});
 };
 auto wrap=[&](float x,float y,std::string_view value,int width,int step){
  wrapLines(value,width,[&](std::string_view line){
   if(!line.empty()){
    bool italic=(s.detail==Id::meteor_slam||s.detail==Id::revelation)&&y< -78;
    text(x,y,float(width),italic?"\xC2\xA7o"+std::string(line)+"\xC2\xA7r":std::string(line),black);
   }
   y+=step;
  });
 };
 ::RectangleArea screen{0.f,w,0.f,h};
 ui.fillRectangle(screen,black,.62f);
 auto& m=s.model;
 if(auto* e=lookup(s.detail)){
  image("skillbook",-192,-140,384,279,0,0,256,186);
  float u=e->slot==Slot::dodge?115:e->slot==Slot::guard?124:e->slot==Slot::identity?133:e->slot==Slot::mover?142:151;
  image("skillbook",-160,-73,12,12,u,211,9,9);
  image("skillbook",-28,-73,12,12,u+9,211,-9,9);
  image(e->name,-122,-99,68,68);
  // Java centers with integer division. The native Center alignment
  // shifts odd-width headings half a GUI pixel left at larger scales.
  auto heading=[&](int y,std::string value){
   int width=0;
   for(char c:value)width+=advance(c);
   text(float(-86-width/2),float(y),144,value,black);
  };
  heading(-8,std::string(e->title));
  heading(7,"("+title(e->slot)+")");
  auto& info=descriptions[unsigned(e->id)];
  wrap(16,-96,info.body.empty()?e->summary:std::string_view(info.body),148,9);
  float line=27;
  int countCosts=0;
  costs(e->id,[&](int icon,std::string_view label){
   image("skillbook",-158,line-2,13,13,float(icon),205,10,10);
   text(-142,line,130,std::string(label),black);
   line+=16;++countCosts;
  });
  line=float(attributeStart(countCosts));
  for(auto& stat:info.stats){
   bool cost=stat.find('+')==std::string::npos;
   float column=stat.starts_with("Max Health")?22:stat.starts_with("Attack Damage")?52:
    stat.starts_with("Stamina Regen")?62:stat.starts_with("Attack Speed")?72:cost?32:42;
   image("skillbook",-158,line-2,13,13,column,cost?205:195,10,10);
   auto split=stat.find("  ");
   auto label=stat.substr(0,split);
   auto value=split==std::string::npos?std::string{}:stat.substr(split+2);
   if(cost&&value.find('.')==std::string::npos)value+=".0";
   if(!cost&&label=="Stamina")label="Max Stamina";
   if(e->id==Id::demolition_leap&&cost)label="per second";
   text(-142,line,130,value+" "+label,black);line+=16;
  }
  if(weaponList(e->id)){
   text(21,50,140,"Available Weapon Types",black);
   image("skillbook",20,60,130,22,0,223,104,17);
   int count=0;
   auto item=[&](std::string_view texture,std::string_view label){
    float x=std::floor(24+21.25f*count++);
    image(texture,x,63,16,16);
    if(s.mouse&&s.x>=x&&s.x<x+19&&s.y>=61&&s.y<=81){
     fill(x,44,6*label.size()+7,15,::mce::Color(.07f,.025f,.1f,1.f));
     text(x+3,47,90,std::string(label),white);
    }
   };
   auto tachi=[&]{item("items/epicfight/iron_tachi_gui","Tachi");};
   auto longsword=[&]{item("items/epicfight/iron_longsword_gui","Longsword");};
   if(e->id==Id::emergency_escape){
    item("items/epicfight/uchigatana_gui","Uchigatana");item("items/iron_sword","Sword");
    item("items/epicfight/iron_dagger","Dagger");
   }else if(e->id==Id::impact_guard||e->id==Id::meteor_slam){
    longsword();tachi();item("items/epicfight/iron_spear_gui","Spear");
   }else{
    tachi();item("items/epicfight/uchigatana_gui","Uchigatana");
    if(e->id==Id::guard)item("items/iron_axe","Axe");
    longsword();item("items/iron_sword","Sword");
   }
   if(e->id==Id::guard||e->id==Id::impact_guard||e->id==Id::meteor_slam)item("items/epicfight/iron_greatsword_gui","Greatsword");
   if(count==6){
    fill(20,83,130,4,::mce::Color(227.f/255,214.f/255,182.f/255,1.f));
    fill(21,84,128,2,::mce::Color(194.f/255,183.f/255,156.f/255,1.f));
   }
  }
  if(s.book>=0){
   bool applied=m.location(e->id)!=Slot::count;
   bool hover=s.mouse&&!s.selecting&&overLearn(s.x,s.y);
   bool enabled=s.available&&!applied;
   fill(54,90,67,21,hover&&enabled?white:black);
   fill(55,91,65,19,enabled?::mce::Color(.48f,.48f,.48f,1.f): ::mce::Color(.2f,.2f,.2f,1.f));
   text(54,96,67,applied?"Applied":enabled?"Learn":"Unusable",
        enabled?white: ::mce::Color(.63f,.63f,.63f,1.f),true);
   if(hover){
    auto hint=bookHint(e->id,applied,enabled);
    std::vector<std::string_view> lines;
    int width=0;
    wrapLines(hint,170,[&](std::string_view l){
     int pixels=0;
     for(char c:l)pixels+=advance(c);
     width=std::max(width,pixels);
     lines.push_back(l);
    });
    if(!lines.empty()){
     ui.flushText(0.f,std::nullopt);
     float height=10.f*lines.size()-2+(lines.size()>1?2:0);
     float x=s.x+12,y=s.y-12;
     if(x+width+4>cx/z)x=s.x-12-width;
     y=std::min(y,cy/z-height-6);
     fill(x-4,y-4,width+8,height+8,::mce::Color(.06f,0.f,.12f,.94f));
     for(std::size_t i=0;i<lines.size();++i){
      text(x,y,width+1,std::string(lines[i]),white);
      y+=i==0?12:10;
     }
    }
   }
   if(s.selecting){
    ui.flushText(0.f,std::nullopt);
    ui.fillRectangle(screen,black,.62f);
    auto grey=[](int n){float g=n/255.f;return ::mce::Color(g,g,g,1.f);};
    fill(-96,-80,192,160,grey(160));
    fill(-95,-79,190,158,::mce::Color(0.f,0.f,1.f/255,1.f));
    text(-88,-70,176,"Choose a slot to replace the skill",grey(232));
    int hot=s.mouse?slotAt(s.x,s.y):s.destination;
    for(int i=0;i<int(passives.size());++i){
     float x=float(slotLeft(i));
     auto* old=lookup(m.equipped[unsigned(passives[i])]);
     fill(x,-40,48,48,i==hot?white:black);
     fill(x+1,-39,46,46,grey(i==hot?87:82));
     fill(x+1,-39,45,45,grey(i==hot?175:170));
     fill(x+2,-38,44,44,grey(i==hot?117:111));
     image(old?old->name:"empty",x+2,-38,44,44);
    }
    if(hot>=0){
     auto* old=lookup(m.equipped[unsigned(passives[hot])]);
     auto label="passive"+std::to_string(hot+1)+": "+(old?std::string(old->title):"Empty");
     float width=0;
     for(auto c:label)width+=advance(c);
     float anchor=s.mouse?s.x:float(slotLeft(hot)+24);
     float x=anchor+12,y=s.mouse?s.y-12:16;
     if(x+width+4>w/(2*z))x=anchor-16-width;
     fill(x-4,y-4,width+8,16,::mce::Color(.06f,0.f,.12f,.94f));
     text(x,y,width+1,label,white);
    }
   }
  }
 }else{
  image("skill_edit",-104,-100,208,200,0,0,208,200);
  if(!m.count)wrap(-65,-72,"You have not learned any skills yet! You can learn skills by acquiring skill books from looting mobs and chests.",140,10);
  int hover=s.mouse?s.hoverTab():(s.row<0?s.tab:-1);
  for(int i=0;i<m.count;++i){
   float y=-82.f+i*18;
   auto slot=m.tabs[i];
   bool locked=!passive(slot)&&m.locked(slot);
   image("skill_edit",-96,y,18,18,237,!locked&&(hover==i||s.category==slot)?35:17,18,18);
   auto* e=lookup(m.icon(slot));
   image(e?e->name:"empty",-95,y+1,16,16);
   if(locked){
    auto a=16.f*m.remaining[unsigned(slot)]/cooldown;
    auto rect=box(-95,y+17-a,16,a);
    ui.fillRectangle(rect,black,.47f);
   }
  }
  if(m.last())image("skill_edit",80,-80+int(140.f*s.first/m.last()),12,15,231,2,12,15);
  for(int i=s.first;i<std::min(s.first+rows,m.size);++i){
   float y=-78.f+26*(i-s.first);
   auto id=m.choices[i];auto* e=lookup(id);if(!e)continue;
   bool hot=(s.mouse?s.hoverRow():s.row)==i;
   auto slot=m.location(id);
   bool active=slot==Slot::count;
   image("skill_edit",-69,y,147,24,0,hot&&active?224:200,147,24);
   image(e->name,-64,y+4,16,16);
   text(-43,y+2,110,std::string(e->title),white);
   if(!active){
    std::string name=passive(slot)?"passive"+std::to_string(number(slot)):slot==Slot::mover?"mover":title(slot);
    name[0]=char(std::tolower(name[0]));
    text(-43,y+12,108,name,::mce::Color(1.f,.38f,.38f,1.f));
    if(hot){
     fill(66,y+3,9,9,s.mouse&&s.overX()?::mce::Color(1.f,.33f,.33f,1.f): ::mce::Color(0.f,0.f,0.f,.55f));
     for(int j=-2;j<=2;++j){fill(70+j,y+7+j,1,1,white);fill(70+j,y+7-j,1,1,white);}
    }
   }
  }
  if(hover>=0&&hover<m.count){
   auto slot=m.tabs[hover];
   std::string label=title(slot);
   if(passive(slot))label+=" ("+std::to_string(m.used)+"/3)";
   else if(m.locked(slot))label+=" "+std::to_string(m.remaining[unsigned(slot)]/20)+"s";
   float y=-94.f+hover*18;
   float x=std::max(-cx/z+2,-100.f-6*label.size());
   float width=6.f*label.size()+6;
   if(x+width> -97)x=-74;
   fill(x,y,width,15,::mce::Color(.07f,.025f,.1f,.97f));text(x+3,y+3,width,label,white);
  }
 }
 ui.flushText(0.f,std::nullopt);
 if(s.mouse){
  for(int i=0;i<8;++i){fill(s.x,s.y+i,2+i*.65f,1,black);if(i>0&&i<7)fill(s.x+1,s.y+i,i*.65f,1,white);}
 }
}
}
