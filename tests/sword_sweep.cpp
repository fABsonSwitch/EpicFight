#include "sword_sweep.hpp"
#include <cassert>
using namespace epic;
bool near(double a,double b){return std::abs(a-b)<1e-6;}
int main(){
 using F=epic::weapons::Family;
 using epic::sweep::sampleTotal;
 auto checkBlade=[](F family,std::string_view clip,double width,double height,double length,double z){
  auto b=sweep::box(pose::Matrix{},false,family,clip);
  assert(b&&near(b->half.x,width)&&near(b->half.y,height)&&near(b->half.z,length)&&near(b->center.z,z));
  assert(intersects(*b,{{0,0,z-length},{.01,.01,.01}}));
  assert(!intersects(*b,{{0,0,z-length-.02},{.01,.01,.01}}));
  assert(!intersects(*b,{{width+.02,0,z},{.01,.01,.01}}));
  assert(sampleTotal(clip,family,1)==3);
 };
 checkBlade(F::GREATSWORD,"biped/combat/greatsword_dash",.3,.5,1,-1.2);
 checkBlade(F::LONGSWORD,"biped/combat/longsword_auto1",.2,.4,.85,-.85);
 checkBlade(F::TACHI,"biped/combat/tachi_auto2",.2,.4,1.05,-1.05);
 checkBlade(F::SPEAR,"biped/skill/greatsword_slam",.3,.5,1,-1.2);
 checkBlade(F::UCHIGATANA,"biped/skill/sharp_stab",.2,.4,.85,-.85);
 assert(sampleTotal("biped/combat/tachi_auto1",F::TACHI,1)==6);
 assert(sampleTotal("biped/combat/tachi_auto1",F::TACHI,1.25)==8);
 assert(sampleTotal("biped/combat/tachi_auto2",F::TACHI,1)==3);
 assert(sampleTotal("biped/combat/uchigatana_auto1",F::UCHIGATANA,.5)==5);
 assert(sampleTotal("biped/skill/battojutsu",F::UCHIGATANA,2)==1);
 assert(sampleTotal("biped/skill/battojutsu_dash",F::UCHIGATANA,.75)==5);
 assert(sampleTotal("biped/skill/steel_whirlwind",F::GREATSWORD,.25)==4);
 assert(sampleTotal("biped/skill/relentless_combo",F::FIST,2)==1);
 assert(sampleTotal("biped/combat/dagger_dual_airslash",F::DAGGER,1)==1);
 assert(sampleTotal("biped/skill/tsunami",F::TRIDENT,1.75)==4);

 rig::Rig r;r.name="synthetic";
 rig::Joint root;root.name="Root";root.sourceId=0;
 rig::Joint tool;tool.name="Tool_R";tool.sourceId=1;tool.parent=0;
 r.joints={root,tool};rig::BoundClip clip;clip.tracks.resize(2);
 clip.tracks[1]={{0,{}},{.1,{{2,0,0},{},{1,1,1}}}};
 auto index=sweep::toolIndex(r);assert(index&&*index==1);
 auto phase=reference::sword[0];rig::Sample scratch;sweep::Samples out;
 auto world=[](float)->std::optional<pose::Matrix>{pose::Matrix m;m.m[3]=10;return m;};
 assert(sweep::collect(r,clip,*index,phase,0,.1,1,0,world,scratch,out));
 assert(out.count==3&&near(out.boxes[0].center.x,10)&&near(out.boxes[1].center.x,11)&&near(out.boxes[2].center.x,12));
 assert(near(out.boxes[0].center.z,-.35));
 collision::StrikeLedger ledger;
 std::array<collision::Target,2> targets{{{1,{{11,0,-.35},{.01,.01,.01}}},{2,{{15,0,-.35},{.01,.01,.01}}}}};
 unsigned hits=0;collision::strike(out.view(),targets,2,ledger,[&](auto id){assert(id==1);++hits;return true;});
 assert(hits==1);collision::strike(out.view(),targets,2,ledger,[&](auto){++hits;return true;});assert(hits==1);
 assert(sweep::collect(r,clip,*index,phase,.2,.3,1,0,world,scratch,out)&&out.count==0);
 assert(sweep::collect(r,clip,*index,phase,.05,.2,2,0,world,scratch,out)&&out.count==6);
 assert(near(out.boxes[0].center.x,11)&&near(out.boxes[5].center.x,12));
 auto invalid=[](float t)->std::optional<pose::Matrix>{if(t>.01f)return {};return pose::Matrix{};};
 assert(!sweep::collect(r,clip,*index,phase,0,.1,1,0,invalid,scratch,out)&&out.count==0);
 assert(!sweep::collect(r,clip,0,phase,0,.1,1,0,world,scratch,out)&&out.count==0);
 pose::Matrix scaled;scaled.m[0]=2;scaled.m[10]=3;
 auto b=sweep::box(scaled);assert(b&&near(b->half.x,.8)&&near(b->half.z,2.1)&&near(b->center.z,-1.05));
 scaled.m[1]=.5;assert(!sweep::box(scaled));assert(!sweep::box(scaled,true));
 pose::Matrix drift;drift.m[1]=.000685;
 assert(!sweep::box(drift));
 auto corrected=sweep::box(drift,true);assert(corrected&&collision::valid(*corrected));
 drift.m[0]=-1;corrected=sweep::box(drift,true);
 assert(corrected&&collision::valid(*corrected)&&collision::dot(collision::cross(corrected->axis[0],corrected->axis[1]),corrected->axis[2])<0);
 drift.m[1]=.02;assert(!sweep::box(drift,true));
}
