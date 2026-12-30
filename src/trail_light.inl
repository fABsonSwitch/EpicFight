namespace particlelight {
using namespace epic::trail::light;
using Grid=std::array<std::array<::mce::Color,16>,16>;
struct Snapshot {
 ::ParticleSystemEngine const* engine{};
 Grid grid;
 unsigned epoch{};
 Tint operator()(unsigned i,unsigned j)const{
  auto const& c=grid[i][j];return {c.r,c.g,c.b};
 }
};
static std::atomic<std::shared_ptr<Snapshot const>> latest;
static Levels atEye(::Actor const& owner) {
 auto eye=owner.getEyePos();
 if(!std::isfinite(eye.x)||!std::isfinite(eye.y)||!std::isfinite(eye.z))return {};
 auto& world=owner.getDimension().getBlockSourceFromMainChunkSource();
 if(eye.y<world.getMinHeight()||eye.y>=world.getMaxHeight())return {};
 ::BlockPos p{int(std::floor(eye.x)),int(std::floor(eye.y)),int(std::floor(eye.z))};
 if(!world.hasChunksAt(p,0,false))return {};
 auto pair=world.getBrightnessPair(p);
 auto const& block=world.getBlock(p);
 auto const& name=block.getTypeName();
 bool full=name=="minecraft:magma"||name=="minecraft:magma_block";
 if(name=="minecraft:sculk_sensor"||name=="minecraft:calibrated_sculk_sensor"){
  auto const& properties=block.mSerializationId->mTags;
  auto states=properties.find("states");
  if(states!=properties.end()&&states->second.hold(::Tag::Compound)){
   auto const& fields=states->second.get<::CompoundTag>().mTags;
   auto state=fields.find("sculk_sensor_phase");
   if(state!=fields.end()&&state->second.hold(::Tag::Int))
    full=state->second.get<::IntTag>().data==int(::SculkSensorPhase::Active);
  }
 }
 return {pair.sky->mValue,pair.block->mValue,block.mCachedComponentData->mEmissiveBrightness->mValue,true,full};
}
static std::shared_ptr<Snapshot const> capture(::BaseActorRenderContext& context){
 auto snap=latest.load();
 if(!snap||snap->epoch!=generation.load()||snap->engine!=context.mParticleSystemEngine)return {};
 return snap;
}
}
