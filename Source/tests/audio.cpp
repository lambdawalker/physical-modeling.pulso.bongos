// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <memory>
#include <numeric>
#include <cstdio>
struct Event {unsigned frame;unsigned char data[3];unsigned size=3;};
using Samples=std::vector<float>;
static Samples render(Engine& e,int part,duetoexec::Recipe q,double rate=48000,int frames=12000){
 e.route(rate);e.execute(part,q,106,rate);Samples out(frames);
 for(auto& x:out){x=float(e.voices[part].tick(e.a+baseFor(part),rate));assert(std::isfinite(x));}
 return out;
}
static double energy(const Samples& x){return std::inner_product(x.begin(),x.end(),x.begin(),0.);}
static double difference(const Samples& x,const Samples& y){double s=0;for(size_t i=0;i<x.size();i++)s+=std::pow(x[i]-y[i],2);return s;}
static Samples note(int part,duetoexec::Recipe q,int id=-1,float value=0,double rate=48000){auto e=std::make_unique<Engine>();if(id>=0)e->setParameterValue(id,value);return render(*e,part,q,rate);}
static void hembraDynamics(){
 // Reset to the same hand placement at each velocity so a quiet step
 // caused by cancelling mode projections cannot hide in the scatter.
 auto e=std::make_unique<Engine>();
 e->studio.options.setup(pm::model::bongo,duetoexec::modelStart);
 for(int pair:{solDeCuba,solDeCuba2}){
  e->setParameterValue(baseFor(Hembra)+Profile,profileBase(Hembra)+pair);
  double previous=0;
  for(int v=1;v<=127;++v){
   e->activate();
   float left[5760],right[5760];float* out[]={left,right};
   Event hit{0,{144,36,static_cast<unsigned char>(v)}};
   e->run(nullptr,out,std::size(left),&hit,1);
   double power=0;
   for(std::size_t j=0;j<std::size(left);++j)
    power+=left[j]*left[j]+right[j]*right[j];
   // Player velocity can reach the MIDI ceiling before the last step.
   assert(std::isfinite(power)&&power>0&&power>=previous);
   if(previous)assert(power<previous*2);
   previous=power;
  }
  // Repeated open strokes should vary without losing the low head tone.
  e->activate();
  double low=1.e10,high=0;
  for(int hit=0;hit<12;++hit){
   auto audio=render(*e,Hembra,duetoexec::preset(Open,Hembra));
   const double power=energy(audio);
   low=std::min(low,power);high=std::max(high,power);
  }
  assert(low>0&&high>low&&high<4*low);
 }
}
int main(){
 hembraDynamics();
 using namespace duetoexec;
 for(int part=0;part<maxSlots;part++){
  auto q=preset(Open,part);auto baseline=note(part,q);assert(energy(baseline)>1e-5);
  for(int f:{X,Y,duetoexec::Angle,Speed,Follow,Withdraw,Grip}){auto changed=q;changed.set(f,f==X?105:f==Y?64:f==duetoexec::Angle?65:f==Speed?90:f==Follow?60:f==Withdraw?150:80);assert(difference(baseline,note(part,changed))>1e-8);}
  auto damp=q;damp.set(Grip,95);damp.set(ReleaseOn,0);auto dry=note(part,damp);assert(energy(dry)<energy(baseline));
  for(int f:{HandX,HandY,HandArea,HandFace}){auto changed=damp;changed.set(f,f==HandX?99:f==HandY?20:f==HandArea?5:2);assert(difference(dry,note(part,changed))>1e-8);}
  for(int field:{Tune,Decay,Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split}){
   int id=baseFor(part)+field;auto spec=::spec(id);auto x=note(part,q,id,spec.low),y=note(part,q,id,spec.high);if(difference(x,y)<=1e-10){std::fprintf(stderr,"inactive body part %d field %d %s\n",part,field,spec.name);std::abort();}
  }
  for(double rate:{8000.,22050.,44100.,48000.,96000.,192000.}){
   auto e=std::make_unique<Engine>();auto loud=q;loud.set(Follow,80);loud.set(Withdraw,0);loud.set(WithdrawAfter,120);loud.set(Speed,150);
   auto x=render(*e,part,loud,rate,int(rate*.2));assert(energy(x)>0);assert(e->voices[part].maximumForce<=600.00001&&e->voices[part].normalImpulse>=0);
  }
 }
 // A physical cm/s stroke reaches a rectangular chart boundary after the
 // corresponding surface distance, independent of the other dimension.
 for(int part:{Macho,Hembra})for(int direction:{0,90}){
  auto body=std::make_unique<Engine>();const float* patch=body->a+baseFor(part);
  auto moving=preset(Open,part);moving.set(Face,2);moving.set(X,120);moving.set(Y,120);moving.set(XVar,0);moving.set(YVar,0);moving.set(Speed,150);moving.set(Direction,direction);
  body->voices[part].strikeResolved(patch,body->a,moving,110,48000);
  int frames=0;while(body->voices[part].contacting&&frames<5761){body->voices[part].tick(patch,48000);frames++;}
  double centimetres=direction?height(patch):sound::pi*diameter(patch);
  double expected=(127-120)/127.*centimetres*2.54/150.;
  assert(std::abs(frames/48000.-expected)<3./48000.);
 }
 // Named MIDI recipes only configure physical inputs. No artificial repeated
 // impulse count survives; rebound emerges from the same unilateral contact.
 auto e=std::make_unique<Engine>();auto q=preset(Open);auto sound=render(*e,0,q);
 auto old=std::vector<float>(e->a,e->a+total);auto data=std::vector<float>(e->executionData,e->executionData+end-first);
 e->drafts.push({1,105,preset(Open,1)});float l[256]{},r[256]{};float* output[]={l,r};e->run(nullptr,output,256,(Event*)nullptr,0);
 assert(std::equal(old.begin(),old.begin()+ccMeter,e->a));assert(std::equal(data.begin(),data.end(),e->executionData));
 assert(e->voices[1].alive>0);
 // A choke changes the live pressure without injecting a new impact.
 auto choke=preset(Choke);e->execute(0,choke,100,48000);assert(!e->voices[0].contacting);
 for(int i=0;i<2400;i++)e->voices[0].tick(e->a,48000);assert(e->voices[0].grip>.99);
 // New profiles isolate recalled obsolete controls from their physical recipe.
 auto a=std::make_unique<Engine>(),b=std::make_unique<Engine>();
 for(int f=0;f<Fields;f++){a->setParameterValue(id(0,f),q[f]+1);b->setParameterValue(id(0,f),q[f]+1);}
 for(int f:{Position,Pressure,Snap,Rebound,Slide,SlapDelay,::Angle,::Cup})b->setParameterValue(f,::fields[f].high);
 assert(difference(render(*a,0,a->book().recipe(0)),render(*b,0,b->book().recipe(0)))==0);
 // Direct engine users receive every supplied lane cleared, including B
 // microphones when splitting is disabled or their instrument is muted.
 for(int routing:{1,2}){
  auto routed=std::make_unique<Engine>();routed->studio.options.multi=true;routed->studio.options.v[pm::model::routing]=routing;
  for(int part=0;part<maxSlots;part++)routed->a[baseFor(part)+Muted]=1;
  float guarded[2*(2*maxSlots+1)+2][256];float* lanes[2*(2*maxSlots+1)];
  for(auto& lane:guarded)std::fill_n(lane,256,.125f);for(int i=0;i<int(std::size(lanes));i++)lanes[i]=guarded[i];
  routed->run(nullptr,lanes,256,(Event*)nullptr,0,48000,0,0,false,true);
  for(int lane=0;lane<int(std::size(lanes));lane++)for(float sample:guarded[lane])assert(sample==0);
  for(int lane=int(std::size(lanes));lane<int(std::size(guarded));lane++)for(float sample:guarded[lane])assert(sample==.125f);
 }
 // Radiation is enabled in plugin/standalone configurations. Fresh bongo A
 // is head-facing; writing a saved zero retains the side pickup after reset.
 auto recorded=[](int part,bool side){
  auto engine=std::make_unique<Engine>();engine->studio.options.setup(pm::model::bongo,duetoexec::modelStart);
  assert(engine->studio.options.enabled(pm::model::sources));
  if(part<maxSlots)assert(engine->studio.slot[part][pm::dsp::studio::elA]==65);
  if(side)engine->studio.write(pm::dsp::studio::globalCount+part*pm::dsp::studio::localCount+pm::dsp::studio::elA,0);
  engine->activate();if(part<maxSlots)assert(engine->studio.slot[part][pm::dsp::studio::elA]==(side?0:65));
  Samples result;float l[256],r[256];float* out[]={l,r};Event event{0,{144,static_cast<unsigned char>(36+12*part),110}};
  for(int block=0;block<32;block++){engine->run(nullptr,out,256,&event,block?0:1,48000);result.insert(result.end(),l,l+256);}
  return result;
 };
 assert(difference(recorded(Macho,false),recorded(Macho,true))>1e-8);
 assert(difference(recorded(Hembra,false),recorded(Hembra,true))>1e-8);
 assert(energy(recorded(2,false))==0);
 // General MIDI keeps its own high/low convention on channel 10.
 for(int key:{60,61}){
  auto gm=std::make_unique<Engine>();gm->setParameterValue(GMMode,1);
  Event event{0,{0x99,static_cast<unsigned char>(key),110}};
  gm->run(nullptr,output,256,&event,1);
  assert(gm->voices[key==60?Macho:Hembra].maximumForce>0);
  assert(gm->voices[key==60?Hembra:Macho].maximumForce==0);
 }
 // Host routing and all outputs stay finite with concurrent bongo notes.
 auto mix=std::make_unique<Engine>();Event events[]={{0,{144,36,105}},{4,{144,48,117}},{8,{144,60,125}}};mix->run(nullptr,output,256,events,3);
 for(int i=0;i<256;i++)assert(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i])<=1&&std::abs(r[i])<=1);
 // Check the dry pairs through the plugin mic path. Compare both the
 // 120 ms level and the 90-150 ms ring against independent reference hits.
 struct Target {int pair,part,note;double level,late;};
 const Target targets[]={
  {solDeCuba,Macho,48,-19.65,-46.92},{solDeCuba,Hembra,36,-19.64,-38.77},
  {solDeCuba2,Macho,48,-19.55,-47.99},{solDeCuba2,Hembra,36,-22.05,-38.32}
 };
 for(auto t:targets){
  double previous=-100,anchor=-100;
  for(int velocity=1;velocity<=127;++velocity){
   auto fitted=std::make_unique<Engine>();
   fitted->studio.options.setup(pm::model::bongo,duetoexec::modelStart);
   int id=baseFor(t.part)+Profile;
   assert(fitted->a[id]==profileBase(t.part)+solDeCuba);
   fitted->setParameterValue(id,profileBase(t.part)+t.pair);
   fitted->activate();
   float left[7200]{},right[7200]{};float* stereo[]={left,right};
   Event event{0,{144,static_cast<unsigned char>(t.note),static_cast<unsigned char>(velocity)}};
   fitted->run(nullptr,stereo,std::size(left),&event,1);
   auto rms=[&](int start,int stop){
    double sum=0;
    for(int i=start;i<stop;++i)sum+=left[i]*left[i]+right[i]*right[i];
    return 10*std::log10(sum/(2*(stop-start)));
   };
   const double level=rms(0,5760);
   // The player can map adjacent inputs to the same impact velocity.
   assert(std::isfinite(level)&&level>=previous);
   if(velocity>1)assert(level-previous<3.);
   if((velocity-1)%14==0){assert(level>anchor);anchor=level;}
   previous=level;
   if(velocity==127){
    assert(std::abs(level-t.level)<1.0);
    assert(std::abs(rms(4320,7200)-t.late)<3.0);
   }
  }
 }
 std::puts("Dueto physical audio: audible controls, passive contacts, rates, routing and isolated audition passed");
}
