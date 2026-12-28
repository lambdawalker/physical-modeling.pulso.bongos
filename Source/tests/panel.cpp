// SPDX-License-Identifier: MIT
#include <random>
#include <cassert>
#include <chrono>
#include <fstream>
#include <string>
#include "Patterns.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
struct MidiDrag {void start(const char*){}};
#include "Panel.hpp"
struct Brush final:pm::ui::theme::Brush {
 int draws=0;
 void fill(pm::ui::Rect,unsigned,int)override{draws++;}
 void line(int,int,int,int,unsigned,double=1)override{draws++;}
 int measure(const char*,pm::ui::Type)override{return 0;}
 void text(int,int,const char*,unsigned,pm::ui::Type)override{}
};
int main(){
 using namespace duetoexec;
 Workshop p;Brush g;
 auto write=[&](int i,float v){if(i>=first&&i<end)p.executionData[i-first]=duetoexec::clean(i,v);else p.feedback(i,::clean(i,v));};
 // Both Cuba pairs are reachable in the library and the body chooser.
 auto checkKit=[&](int pair){
  for(int part:{Macho,Hembra})assert(p.a[baseFor(part)+Profile]==profileBase(part)+pair);
 };
 checkKit(solDeCuba);
 assert(p.letter('Q')==0&&p.letter('A')==12);
 assert(p.book().route(36).part==Hembra&&p.book().route(48).part==Macho);
 assert(p.shortcut(p.letter('Q'))==0&&p.shortcut(p.letter('A'))==10);
 assert(factoryStep(0,Macho,0,2).velocity>0&&factoryStep(0,Hembra,0,2).velocity==0);
 assert(factoryStep(0,Hembra,12,2).velocity>0&&factoryStep(0,Macho,12,2).velocity==0);
 p.page=9;
 for(int row:{9,10,8}){
  auto button=ui::libraryRow(row);
  p.down(button.cx(),button.cy(),false,-1,write);
  checkKit(row==9?solDeCuba2:row==10?0:solDeCuba);
  assert(p.a[Coupling]==(row==10?28:0));
 }
 p.page=0;
 for(int i=0;i<pairCount;i++){
  auto button=ui::choice(i);
  assert(button.x>=16&&button.y>=112&&button.x+button.w<=1104&&button.y+button.h<=572);
  p.picking=true;p.down(button.cx(),button.cy(),false,-1,write);
  checkKit(order[i]);
 }
 p.kit(8,write);
 // A saved version 7 kit uses plain Hembra IDs from 16 through 31.
 p.kit(1,write);
 {
  std::ifstream file(p.file);std::string line,body;
  for(int i=-1;std::getline(file,line);i++){
   if(i==-1)line="DUETO 7";
   if(i==Profile)line="14";
   if(i==stride+Profile)line="30";
   body+=line+"\n";
  }
  file.close();std::ofstream(p.file)<<body;
 }
 p.kit(11,write);checkKit(solDeCuba2);
 p.kit(2,write);checkKit(solDeCuba);
 auto legacy=std::vector<float>(p.a,p.a+total),extra=std::vector<float>(p.executionData,p.executionData+end-first);
 // The old cap above each key is inert. Both native adapters call editKey
 // only for Ctrl-click, with the original key geometry preserved.
 auto keyboard=p.keyboard();auto cap=keyboard.configure(36);p.down(cap.cx(),cap.cy(),false,-1,write);p.up(cap.cx(),cap.cy(),write);assert(!p.keyEditor.open());assert(!p.editKey(cap.cx(),cap.cy()));
 auto key=keyboard.keys[36].rect;assert(p.editKey(key.cx(),key.y+key.h-6));assert(p.keyEditor.note==36&&p.keyEditor.draft.part==0);p.keyEditor.cancel();
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());auto& draft=p.keyEditor.draft;
 assert(draft.part==0&&draft.profile==0);
 draft.edit(X,112);draft.edit(Y,40);draft.edit(Grip,65);draft.copy=true;draft.name="Custom hand";
 assert(std::equal(legacy.begin(),legacy.end(),p.a)&&std::equal(extra.begin(),extra.end(),p.executionData));
 p.type(' ',write);assert(p.keyEditor.audition);p.keyEditor.cancel();
 p.feedback(playedMeter,float((37u<<16)|5u));
 assert(p.pianoLabel(36).lit&&!p.pianoLabel(48).lit);
 assert(std::equal(extra.begin(),extra.end(),p.executionData));
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());draft.edit(X,96);draft.copy=true;draft.name="Custom hand";
 assert(draft.save(p.book(),write));auto route=p.book().route(36);assert(route.index==12&&route.part==0);
 assert(p.book().recipe(12,0)[X]==96&&p.book().recipe(12,1)[X]==96);
 draft.load(p.book(),36,0);draft.copy=false;int affected=0;draft.affected(p.book(),[&](int,int,int part){assert(part!=2);affected++;});assert(affected>0);
 draft.edit(Grip,42);assert(draft.save(p.book(),write));assert(p.book().recipe(12,1)[Grip]==42);
 auto snapshot=std::vector<float>(p.executionData,p.executionData+end-first);
 draft.copy=true;draft.name="Custom hand";assert(!draft.save(p.book(),write));assert(std::equal(snapshot.begin(),snapshot.end(),p.executionData));
 // Cross-family assignment deliberately reloads that bank. Within a family
 // moving the binding to the other bongo preserves the in-progress recipe.
 draft.copy=false;draft.edit(Grip,78);draft.assign(p.book(),1,draft.profile);assert(draft.recipe[Grip]==78);
 // Disabling closing/release retains their authored values and hides input.
 draft.edit(CloseDelay,120);draft.edit(CloseOn,0);assert(!draft.recipe.enabled(CloseDelay)&&draft.recipe[CloseDelay]==120);
 draft.edit(ReleaseTime,220);draft.edit(ReleaseOn,0);assert(!draft.recipe.enabled(ReleaseTime)&&draft.recipe[ReleaseTime]==220);
 // Layout copy materializes all assignments. Its name and recipe validation
 // completes before the first host write.
 draft.load(p.book(),36,0);draft.copyLayout=true;draft.layoutName="My layout";assert(draft.save(p.book(),write));assert(p.book().layout()==5&&p.book().route(36).index==12);
 char name[25];p.book().layoutName(5,name);assert(std::string(name)=="My layout");
 // Names remain occupied after old authored slots are imported.
 Workshop old;auto oldWrite=[&](int i,float v){if(i>=first)old.executionData[i-first]=duetoexec::clean(i,v);else old.feedback(i,::clean(i,v));};
 old.a[Executions::first+pm::play::Book::profiles+12*pm::play::Book::words+pm::play::X]=82;
 assert(old.book().legacyAuthored(12)&&old.book().used(12));assert(old.book().recipe(12)[X]==81);
 Draft migrate;migrate.load(old.book(),36,0);migrate.copy=true;migrate.name="New hand";assert(migrate.save(old.book(),oldWrite));assert(old.book().route(36).index==13);
 // Body presets select only a body model. Imported execution controls must
 // remain unchanged, even before their first canonical save.
 Workshop body;body.a[Pressure]=37;body.a[::Angle]=61;
 for(int part=0;part<maxSlots;part++){
  body.current=part;auto before=body.book().recipe(0,part);
  body.loadProfile(profileBase(part)+1,[&](int i,float value){assert(i<slotsId&&i%stride==Profile);body.feedback(i,value);});
  auto after=body.book().recipe(0,part);assert(std::equal(std::begin(before.v),std::end(before.v),std::begin(after.v)));
 }
 // The drumhead chart projects points inside the disk.
 Recipe hand;hand.set(X,127);hand.set(Y,127);hand.project();assert(pm::play::Profile::radius(int(hand[X]),int(hand[Y]))<=1.01);
 // Physical outlines never reinterpret saved coordinates or scatter.
 auto charts=p.book();using enum pm::execution::SurfaceShape;
 assert(charts.surface(0,0).shape==disk&&charts.surface(0,1).shape==annulus&&charts.surface(0,2).shape==rectangle);
 auto rim=charts.surface(0,1);assert(rim.radialDirection==-1&&rim.innerRadius>.8&&rim.innerRadius<1);
 // A draft 3D click auditions exactly that edited part and leaves persistent
 // execution data untouched. Hits on a different instrument are ignored.
 auto sceneClick=[&](int part){
  p.scene(p.pose);dueto::Mesh mesh;mesh.capture=true;mesh.build(p.pose);
  for(auto& patch:mesh.patches){if(patch.part!=part)continue;auto first=patch.first;
   auto a=mesh.triangles[first],b=mesh.triangles[first+1],c=mesh.triangles[first+2];
   int x=ui::stage.cx()+int((a.x+b.x+c.x)/3),y=ui::stage.cy()-int((a.y+b.y+c.y)/3);
   if(!ui::stage.contains(x,y))continue;
   pm::ui::Hit hit{0,1,0,0};for(std::size_t i=0;i+2<mesh.triangles.size();i+=3)pm::ui::hitTriangle(mesh.triangles[i],mesh.triangles[i+1],mesh.triangles[i+2],float(x-ui::stage.cx()),float(ui::stage.cy()-y),i,hit);
   pulso::art::detail::ContactPoint point;if(hit.depth>=1||mesh.locate(hit.first,hit.u,hit.v,point)!=part)continue;
   p.down(x,y,false,-1,write);p.up(x,y,write);return true;
  }return false;
 };
 p.keyEditor.cancel();
 for(int part=0;part<maxSlots;part++){
  p.keyEditor.choose(36+12*part,part);p.keyEditor.ensure(p.book());p.keyEditor.sceneEdit=true;p.keyEditor.audition=false;p.pose.focus=false;
  p.scene(p.pose);int draws=g.draws;p.projectExecution(g,p.pose,true,false);assert(g.draws==draws&&p.keyEditor.guide.part==part);assert(std::any_of(p.keyEditor.guide.pixels.begin(),p.keyEditor.guide.pixels.end(),[](auto pixel){return pixel.p.face>=0;}));
  auto stored=std::vector<float>(p.executionData,p.executionData+end-first);
  assert(sceneClick(part)&&p.keyEditor.audition&&p.keyEditor.draft.part==part);
  assert(std::equal(stored.begin(),stored.end(),p.executionData));p.keyEditor.audition=false;
  assert(sceneClick((part+1)%maxSlots)&&!p.keyEditor.audition);
  auto box=ui::toggle(5);bool focus=p.pose.focus;p.down(box.cx(),box.cy(),false,-1,write);p.up(box.cx(),box.cy(),write);assert(p.pose.focus!=focus&&!p.keyEditor.audition);
  p.keyEditor.cancel();
 }
 // Local main-map scatter uses the canonical sampler without moving the
 // center or writing a profile. With zero scatter the exact aim is retained.
 p.current=0;p.surfaces[0].aim.point={pm::engines::strike::hand::head,64,64};
 p.auditionVariation[0]={};p.tap(0,false);assert(p.pending.aim.point.x==64&&p.pending.aim.point.y==64);
 p.auditionVariation[0]={40,20,65,1};bool scattered=false;
 for(int i=0;i<16;i++){p.tap(0,false);scattered|=p.pending.aim.point.x!=64||p.pending.aim.point.y!=64;assert(pm::play::Profile::radius(p.pending.aim.point.x,p.pending.aim.point.y)<=1.01);}
 assert(scattered&&p.surfaces[0].aim.point.x==64&&p.surfaces[0].aim.point.y==64);
 // Native 2D main map shares the descriptor and callback adapter with HTML.
 // Its shape switch and scatter remain local, and right-click auditions.
 p.threeD=false;p.sendTouch=false;auto mapStored=std::vector<float>(p.a,p.a+total);
 auto noWrite=[](int,float){assert(false&&"local map must not write host parameters");};
 auto press=[&](pm::ui::Rect r,bool right=false){p.down(r.cx(),r.cy(),right,-1,noWrite);p.up(r.cx(),r.cy(),noWrite);};
 p.drawContent(g,p.pose,false,false);
 auto area=p.auditionPad.plot();press({area.cx()-2,area.cy()-2,4,4});assert(!p.sendTouch);
 press({area.cx()-2,area.cy()-2,4,4},true);assert(p.sendTouch);p.sendTouch=false;
 auto scatter=p.auditionVariation[0];bool physical=p.auditionPad.physical;press(p.auditionPad.tool(3));assert(p.auditionPad.physical!=physical&&p.auditionVariation[0]==scatter);
 press(p.auditionPad.face(1));assert(p.surfaces[0].aim.point.face==pm::engines::strike::hand::rim&&p.auditionState().geometry.shape==annulus);
 press(p.auditionPad.face(2));assert(p.auditionState().geometry.shape==rectangle);press(p.auditionPad.face(0));
 {pm::ui::DialModifiers shift(true);p.down(area.cx(),area.cy(),false,-1,noWrite);p.move(area.cx()+24,area.cy()-24,noWrite);p.up(area.cx()+24,area.cy()-24,noWrite);}
 assert(p.auditionVariation[0][0]>scatter[0]&&p.auditionVariation[0][1]>scatter[1]);
 assert(std::equal(mapStored.begin(),mapStored.end(),p.a));
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());press({40,550,310,30});assert(p.threeD&&p.keyEditor.sceneEdit);p.keyEditor.cancel();
 // Fresh bongo A capsules face the heads, while recalled zero is an authored
 // side pickup. Both visual axes map the exact physical Capsule coordinates.
 {
  namespace fx=pm::dsp::studio;Workshop fresh;
  assert(fresh.studioPanel.options.enabled(pm::model::sources));
  for(int part=0;part<maxSlots;part++)assert(fresh.studioPanel.values.slot[part][fx::elA]==65);
  fresh.scene(fresh.pose);for(int part=0;part<2;part++)assert(fresh.pose.drums[part].pickup[0].position.y>fresh.pose.drums[part].h*.5);
  // A fixed fresh/reset camera frame includes every solid capsule. Later
  // distance edits preserve user zoom and pan, and Focus keeps body framing.
  auto capsulesFit=[&]{
   dueto::Mesh micMesh;micMesh.build(fresh.pose);int visibleCapsules[maxSlots]{};
   for(int id:micMesh.ids)assert(id<24||id==100||id==101);
   for(size_t j=0;j<micMesh.triangles.size();j++)if(int part=micMesh.ids[j/3]-100;part>=0&&part<maxSlots){
    auto v=micMesh.triangles[j];if((v.color>>24)==48)continue; // polar response overlay
    assert(std::abs(v.x)<dueto::W*.5-4&&std::abs(v.y)<dueto::H*.5-4);visibleCapsules[part]++;
   }
   for(int part=0;part<maxSlots;part++)assert((visibleCapsules[part]>0)==(!fresh.pose.focus||part==fresh.current));
  };capsulesFit();
  // A browser selection can be followed by Focus before any mesh is drawn.
  fresh.select(1);fresh.pose.toggleFocus();assert(fresh.pose.selected==1&&fresh.pose.zoom==.85f);
  for(int part=0;part<maxSlots;part++){fresh.select(part);fresh.scene(fresh.pose);capsulesFit();}
  fresh.pose.toggleFocus();assert(fresh.pose.zoom==dueto::Pose::kitZoom);
  fresh.pose.zoom=1.27f;fresh.pose.pan.x=.2f;fresh.pose.pan.y=-.1f;fresh.a[baseFor(0)+Distance]=100;fresh.scene(fresh.pose);
  assert(fresh.pose.zoom==1.27f&&fresh.pose.pan.x==.2f&&fresh.pose.pan.y==-.1f);
  fresh.pose.resetView();assert(fresh.pose.zoom==dueto::Pose::kitZoom&&fresh.pose.pan.x==0&&fresh.pose.pan.y==0);
  fresh.pose.focus=true;fresh.pose.resetView();assert(fresh.pose.zoom==.85f);fresh.pose.zoom=1.1f;fresh.pose.pan.x=.2f;
  fresh.pose.toggleFocus();fresh.current=0;fresh.scene(fresh.pose);assert(fresh.pose.zoom==1.1f&&fresh.pose.pan.x==.2f);
  for(int part=0;part<2;part++)for(float cm:{4.f,20.f,100.f})for(float elevation:{0.f,65.f}){
   auto& recording=fresh.studioPanel.values;auto& m=recording.slot[part];m[fx::elA]=elevation;m[fx::polarB]=1;m[fx::cmB]=cm;fresh.a[baseFor(part)+Distance]=cm;
   fresh.scene(fresh.pose);auto& drum=fresh.pose.drums[part];const float* body=fresh.a+baseFor(part);
   double r=diameter(body)*1.27,h=height(body)*2.54;pm::acoustic::Vec half{r,h*.5,r};
   for(int mic=0;mic<2;mic++){
    pm::acoustic::Capsule capsule(recording.place(part,mic),mic?m[fx::angleB]:drum.axis);
    auto expected=capsule.radial*(capsule.surface(half)+cm);auto drawn=drum.pickup[mic].position;
    assert(std::abs(drawn.x*r/drum.r-expected.x)<1e-5&&std::abs(drawn.y*h/drum.h-expected.y)<1e-5&&std::abs(drawn.z*r/drum.r-expected.z)<1e-5);
    auto axis=pm::acoustic::Vec{capsule.back.x*drum.r/r,capsule.back.y*drum.h/h,capsule.back.z*drum.r/r}.unit();auto visual=drum.pickup[mic].axis;
    assert((axis-pm::acoustic::Vec{visual.x,visual.y,visual.z}).length()<1e-6);
   }
   fresh.scene(fresh.pose);assert(recording.slot[part][fx::elA]==elevation);if(elevation==0)assert(fresh.pose.drums[part].pickup[0].position.y==0);
  }
  fresh.studioPanel.options.set(pm::model::sources,0);fresh.scene(fresh.pose);assert(!fresh.pose.drums[0].pickup[0].active); // Classic retains Art's head rig.
 }
 auto graph=p.book().preview(p.keyEditor.draft.recipe);assert(graph.points.size()==121&&graph.yMax==100);
 for(auto point:graph.points)assert(std::abs(point.y-p.keyEditor.draft.recipe.pressure(point.x)*100)<1e-9);
 p.current=0;p.page=0;for(int i:p.shown())assert(!canonical::retired(i));
 p.kit(1,write);assert(std::string(p.message)=="Kit saved");auto saved=std::vector<float>(p.executionData,p.executionData+end-first);write(id(12,X),5);p.kit(2,write);assert(std::string(p.message)=="Kit loaded"&&std::equal(saved.begin(),saved.end(),p.executionData));
 // Malformed tail is rejected atomically, including the legacy host bank.
 {std::ofstream file(p.file,std::ios::app);file<<"corrupt\n";}
 auto before=std::vector<float>(p.a,p.a+total);p.kit(2,write);assert(std::string(p.message)=="Invalid kit"&&std::equal(before.begin(),before.end(),p.a)&&std::equal(saved.begin(),saved.end(),p.executionData));
 const float oldDecay[]={p.a[Decay],p.a[baseFor(1)+Decay]};
 p.randomizeDrums(true,write);
 for(int part=0;part<maxSlots;++part){
     assert(std::abs(p.a[baseFor(part)+Decay]-oldDecay[part])<=.2f*oldDecay[part]+1e-5f);
 }
 std::puts("Dueto profile editor: banks, draft isolation, copy/layout, migration, graph and atomic kits passed");
}
