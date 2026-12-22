#include "render_snapshot.hpp"
#include <cassert>
using namespace epic;
int main(){
 assert(render::blendWeight(0,.6)==0&&render::blendWeight(.6,.6)==0);
 assert(render::blendWeight(.2,.6)==1);
 assert(std::abs(render::blendWeight(.0375,.6)-.5)<1e-8);
 assert(std::abs(render::blendWeight(.54,.6)-.5)<1e-8);
 assert(render::blendWeight(0,0)==0);
 render::Mailbox mail;render::Frame frame;preview::Identity id{7,0};
 // Alternating geometry requests must not reapply an earlier hierarchy.
 render::GeometryPasses passes;
 render::Frame f;f.id=id;f.generation=1;f.clip={0,0};
 assert(passes.claim(f,12,3));
 assert(passes.claim(f,12,8));
 assert(!passes.claim(f,12,3));
 assert(!passes.claim(f,12,8));
 assert(passes.claim(f,13,3));
 assert(!passes.claim(f,13,3));
 f.clip.clip=1;assert(passes.claim(f,13,3));
 f.started=render::Time{};assert(passes.claim(f,13,3));
 ++f.generation;assert(passes.claim(f,13,3));
 f.id.dimension=1;assert(passes.claim(f,13,3));
 for(int i=4;i<67;++i)assert(passes.claim(f,13,i));
 assert(!passes.claim(f,13,67)); // capacity exceeded: fail closed
 assert(!passes.claim(f,13,3));
 assert(passes.claim(f,14,67));
 auto now=render::Time{}+std::chrono::seconds(1);
 auto rot=*pose::matrix({{}, {0,0,std::sqrt(.5),std::sqrt(.5)}, {1,1,1}});
 std::array<pose::Matrix,1> skin{rot};
 assert(!mail.read(id,1,now,frame));
 assert(mail.publish(id,1,{0,.05f},skin,now));
 assert(mail.read(id,1,now+std::chrono::milliseconds(50),frame));
 assert(frame.count==1&&frame.clip.clip==0&&frame.skin[0].m==rot.m);
 assert(!mail.read({8,0},1,now,frame));assert(!mail.read({7,1},1,now,frame));
 assert(!mail.read(id,2,now,frame));assert(!mail.read(id,1,now-std::chrono::milliseconds(1),frame));
 assert(!mail.read(id,1,now+std::chrono::milliseconds(101),frame));
 std::array<retarget::BoneMapping,1> map{{{-1,0,rightArm,{}}}};
 std::array<pose::Matrix,1> stock{};retarget::Output output;
 Context c{};c.runtimeReady=c.living=c.worldReady=c.melee=c.battle=true;c.action=Action::attack;c.verifiedMask=rightArm;
 assert(render::retargetFrame(frame,map,stock,{},c,output));
 assert(std::abs(output.local[0].m[4]-1)<1e-7);
 c.sleeping=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 c.sleeping=false;c.firearm=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 c.firearm=false;c.menu=true;assert(!render::retargetFrame(frame,map,stock,{},c,output));
 // Interpolate from source joint keys rather than matrix elements.
 rig::Rig rig;rig::Joint joint;joint.name="Root";joint.sourceId=0;rig.joints.push_back(joint);
 rig::BoundClip clip;clip.tracks.resize(1);
 clip.tracks[0]={{0,{}},{.1,{{1,0,0},{},{1,1,1}}}};
 rig::Sample scratch;
 frame.clip={0,0};frame.published=now;frame.started.reset();frame.count=1;
 auto half=now+std::chrono::milliseconds(25);
 assert(render::sampleFrame(frame,half,rig,clip,scratch));
 assert(std::abs(scratch.skin[0].m[3]-.25)<1e-6);
 assert(render::sampleFrame(frame,now+std::chrono::milliseconds(75),rig,clip,scratch));
 assert(std::abs(scratch.skin[0].m[3]-.5)<1e-6);
 frame.clip.seconds=.59f;
 assert(std::abs(*render::renderTime(frame,half)-.6f)<1e-6);
 assert(!render::sampleFrame(frame,now+std::chrono::milliseconds(101),rig,clip,scratch));
 frame.clip.clip=3;assert(!render::renderTime(frame,half));
 mail.clear();assert(!mail.read(id,1,now,frame));
 assert(mail.publish(id,1,{0,0},skin,now));
 assert(!mail.publish(id,1,{3,0},skin,now));assert(!mail.read(id,1,now,frame));
 // Reproduce a swing followed by a first tick publishing zero again.
 assert(mail.publish(id,1,{0,0},skin,now));
 auto t20=now+std::chrono::milliseconds(20),t25=now+std::chrono::milliseconds(25);
 assert(mail.read(id,1,t20,frame));auto prior=*render::renderTime(frame,t20);
 assert(mail.publish(id,1,{0,0},skin,t25));
 assert(mail.read(id,1,t25,frame));assert(*render::renderTime(frame,t25)>=prior);
 assert(std::abs(*render::renderTime(frame,t25)-.025f)<1e-6);
 auto t60=now+std::chrono::milliseconds(60);
 assert(mail.publish(id,1,{0,.05f},skin,t60));
 assert(mail.read(id,1,t60,frame));assert(std::abs(*render::renderTime(frame,t60)-.06f)<1e-6);
 mail.clear();assert(mail.publish(id,1,{0,0},skin,t60));
 assert(mail.read(id,1,t60,frame));assert(*render::renderTime(frame,t60)==0);
 assert(mail.stillActive(frame));
 auto observed=frame;
 assert(mail.publish(id,1,{0,.05f},skin,t60+std::chrono::milliseconds(50)));
 assert(mail.stillActive(observed));
 mail.clear();assert(!mail.stillActive(observed));
 assert(mail.publish(id,1,{0,0},skin,t60+std::chrono::milliseconds(60)));
 assert(!mail.stillActive(observed));
 assert(mail.read(id,1,t60+std::chrono::milliseconds(60),frame));
 assert(mail.stillActive(frame));
 // Starting the next attack during recovery preserves the outgoing
 // source pose, but explicitly resets the new attack's time anchor.
 // The preceding publication was at t60+60ms. A transition at
 // t60+40ms is stale, not a valid new attack. Test both cases explicitly.
 auto stale=t60+std::chrono::milliseconds(40);
 assert(mail.publish(id,1,{1,0},skin,stale,true)==false);
 assert(mail.read(id,1,t60+std::chrono::milliseconds(60),frame));
 assert(frame.clip.clip==0&&!frame.outgoing);
 auto t100=t60+std::chrono::milliseconds(100);
 assert(mail.publish(id,1,{1,0},skin,t100,true));
 assert(mail.read(id,1,t100,frame)&&frame.outgoing);
 assert(frame.outgoing->clip.clip==0&&std::abs(frame.outgoing->clip.seconds-.04f)<1e-6);
 assert(*render::renderTime(frame,t100)==0);
 assert(mail.publish(id,1,{1,.05f},skin,t100+std::chrono::milliseconds(50)));
 assert(mail.read(id,1,t100+std::chrono::milliseconds(50),frame)&&frame.outgoing&&frame.outgoing->clip.clip==0);
 assert(mail.publish({8,0},1,{0,0},skin,t100+std::chrono::milliseconds(55),true));
 assert(mail.read({8,0},1,t100+std::chrono::milliseconds(55),frame)&&!frame.outgoing);
}
