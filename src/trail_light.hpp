#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
namespace epic::trail::light {
struct Levels {
 unsigned sky{},block{},emission{};
 bool loaded{},emissive{};
};
struct Coordinates {
 unsigned sky{},block{};
 constexpr bool operator==(Coordinates const&) const=default;
};
// AbstractTrailParticle#getLightColor. The perk raises the trail's
// minimum block-light level, never the ambient level of the cell.
inline constexpr Coordinates resolve(Levels sample,unsigned minimumBlock){
 if(!sample.loaded)return {};
 if(sample.emissive)return {15,15};
 return {std::min(15u,sample.sky),std::min(15u,std::max({sample.block,sample.emission,minimumBlock}))};
}
struct Tint {
 float r{},g{},b{};
 bool valid()const{
  return std::isfinite(r)&&std::isfinite(g)&&std::isfinite(b)&&r>=0.f&&g>=0.f&&b>=0.f;
 }
 constexpr bool operator==(Tint const&)const=default;
};
// Bedrock 1.26.60.5 stores the particle light texture as [sky][block].
// CPU particle colors can be zero when ambient shading happens on the GPU.
// The client version check must be revisited before admitting other layouts.
template<class Grid> inline std::optional<Tint> lookup(Grid const& grid,Coordinates p){
 if(p.sky>=16||p.block>=16)return {};
 auto value=grid(p.sky,p.block);
 if(!value.valid())return {};
 return value;
}
}
