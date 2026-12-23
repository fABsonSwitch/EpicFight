namespace jointplay {
using epic::jointlink::Data;
static std::atomic<bool> ready{};
static std::atomic<std::uint64_t> owner{};
static std::mutex lock;
static std::string clip;
static unsigned serial{},world{};
static double duration{},lead{};
static void start(std::uint64_t id,std::string_view name,double seconds,double hold){
 std::lock_guard guard(lock);
 world=generation.load();
 owner=id;
 clip=name;
 duration=seconds;
 lead=hold;
 ++serial;
}
struct Track {
 int hierarchy=-1;
 unsigned gen{},sequence{};
 std::int64_t started{},updated{};
 std::vector<Data> start,last;
 std::vector<epic::jointlink::Arc> arcs;
 std::vector<unsigned> ids;
};
// First-person hands and the player in the world can both be evaluated
// during one render frame. Each skeleton needs its own outgoing pose.
static std::array<Track,2> players;
static void apply(std::string_view name,std::string_view friendly,float clock,BoneMap& map){
 std::lock_guard guard(lock);
 if((name!=clip&&friendly!=clip)||world!=generation.load()||!std::isfinite(clock))return;
 auto now=nowMillis();
 for(auto& [key,bones]:map){
  if(bones.size()<40||bones.size()>128)continue;
  auto& track=players[firstDepth!=0];
  auto id=static_cast<int>(key);
  if(track.hierarchy!=id||track.gen!=world||track.last.size()!=bones.size()){
   Track next;
   bool articulated=false;
   for(unsigned i=0;i<bones.size();++i){
    auto n=bones[i].mName->getString();
    for(auto& c:n)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    if(n=="rightforearm")articulated=true;
    if(n=="waist"||n=="body"||n=="head"||n=="rightarm"||n=="leftarm"||
       n=="rightforearm"||n=="leftforearm"||n=="rightitem"||n=="leftitem"||
       n=="rightleg"||n=="leftleg"||n=="rightshin"||n=="leftshin"||
       n=="rightelbow"||n=="leftelbow"||n=="rightknee"||n=="leftknee"||
       n=="rightkneefront"||n=="leftkneefront"||n=="rightkneefrontpants"||n=="leftkneefrontpants")
     next.ids.push_back(i);
   }
   if(!articulated||next.ids.size()<13)continue;
   next.hierarchy=id;next.gen=world;next.last.resize(bones.size());next.sequence=serial;
   track=std::move(next);
  }
  if(track.sequence!=serial){
   track.sequence=serial;
   track.started=now;
   track.arcs.assign(bones.size(),{});
   if(now-track.updated<250&&duration>0)track.start=track.last;
   else track.start.clear();
  }
  // A strike's authored lead tracks the clip's own speed. Locomotion
  // can loop before its blend finishes, so use elapsed time there.
  double t=track.start.empty()?1.:lead>0?clock/lead:double(now-track.started)/1000./duration;
  if(t>=1.)track.start.clear();
  static_assert(sizeof(::BoneOrientationTransform)==sizeof(Data));
  for(auto i:track.ids){
   auto& bone=*bones[i].mTransform;
   Data incoming;
   std::memcpy(incoming.data(),std::addressof(bone),sizeof(Data));
   if(track.start.empty())track.last[i]=incoming;
   else{
    auto& value=track.last[i];
    value=epic::jointlink::interpolate(track.start[i],incoming,t,track.arcs[i]);
    std::memcpy(std::addressof(bone),value.data(),sizeof(Data));
   }
  }
  if(!track.start.empty()&&now==track.started&&now!=track.updated){
   static unsigned traces{};
   if(traces<12){++traces;logger().info("EPIC_JOINT_LINK clip={} bones={} clock={} duration={}",clip,track.ids.size(),clock,duration);}
  }
  track.updated=now;
  break;
 }
}
}
