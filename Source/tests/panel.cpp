// SPDX-License-Identifier: MIT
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
 auto legacy=std::vector<float>(p.a,p.a+total),extra=std::vector<float>(p.executionData,p.executionData+end-first);
 // The old cap above each key is inert. Both native adapters call editKey
 // only for Ctrl-click, with the original key geometry preserved.
 auto keyboard=p.keyboard();auto cap=keyboard.configure(36);p.down(cap.cx(),cap.cy(),false,-1,write);p.up(cap.cx(),cap.cy(),write);assert(!p.keyEditor.open());assert(!p.editKey(cap.cx(),cap.cy()));
 auto key=keyboard.keys[36].rect;assert(p.editKey(key.cx(),key.y+key.h-6));assert(p.keyEditor.note==36&&p.keyEditor.draft.part==0);p.keyEditor.cancel();
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());auto& draft=p.keyEditor.draft;
 assert(draft.part==0&&draft.profile==0&&!draft.recipe.bell);
 draft.edit(X,112);draft.edit(Y,40);draft.edit(Grip,65);draft.copy=true;draft.name="Custom hand";
 assert(std::equal(legacy.begin(),legacy.end(),p.a)&&std::equal(extra.begin(),extra.end(),p.executionData));
 p.keyEditor.audition=true;assert(p.keyEditor.audition);p.keyEditor.cancel();
 assert(std::equal(extra.begin(),extra.end(),p.executionData));
 p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());draft.edit(X,96);draft.copy=true;draft.name="Custom hand";
 assert(draft.save(p.book(),write));auto route=p.book().route(36);assert(route.index==12&&route.part==0);
 assert(p.book().recipe(12,0)[X]==96&&p.book().recipe(12,1)[X]==96);
 // Bell recipes and user capacity have an independent physical bank.
 assert(p.book().recipe(12,2)[X]!=96);
 draft.load(p.book(),60,2);draft.copy=true;draft.name="Custom bell";draft.edit(X,110);draft.edit(HandY,100);assert(draft.save(p.book(),write));
 assert(p.book().route(60).index==12&&p.book().recipe(12,2).bell&&p.book().recipe(12,2)[X]==110);
 int affected=0;draft.copy=false;draft.affected(p.book(),[&](int,int,int part){assert(part==2);affected++;});assert(affected>0);
 // Saving a shared hand profile affects both bongos, never the bell bank.
 draft.load(p.book(),36,0);draft.copy=false;affected=0;draft.affected(p.book(),[&](int,int,int part){assert(part!=2);affected++;});assert(affected>0);
 draft.edit(Grip,42);assert(draft.save(p.book(),write));assert(p.book().recipe(12,1)[Grip]==42&&p.book().recipe(12,2)[Grip]!=42);
 auto snapshot=std::vector<float>(p.executionData,p.executionData+end-first);
 draft.copy=true;draft.name="Custom hand";assert(!draft.save(p.book(),write));assert(std::equal(snapshot.begin(),snapshot.end(),p.executionData));
 // Cross-family assignment deliberately reloads that bank. Within a family
 // moving the binding to the other bongo preserves the in-progress recipe.
 draft.copy=false;draft.edit(Grip,78);draft.assign(p.book(),1,draft.profile);assert(draft.recipe[Grip]==78);
 draft.assign(p.book(),2,draft.profile);assert(draft.recipe.bell&&draft.recipe[X]==110);
 // Disabling closing/release retains their authored values and hides input.
 draft.edit(CloseDelay,120);draft.edit(CloseOn,0);assert(!draft.recipe.enabled(CloseDelay)&&draft.recipe[CloseDelay]==120);
 draft.edit(ReleaseTime,220);draft.edit(ReleaseOn,0);assert(!draft.recipe.enabled(ReleaseTime)&&draft.recipe[ReleaseTime]==220);
 assert(!draft.recipe.enabled(Palm)&&p.book().schema(2).fields[Palm].group<0);
 assert(p.book().schema(2).fields[Velocity].selector==Fixed);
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
 // Disk projection is immediate, bell coordinates stay rectangular.
 Recipe hand;hand.set(X,127);hand.set(Y,127);hand.project();assert(pm::play::Profile::radius(int(hand[X]),int(hand[Y]))<=1.01);
 Recipe bell(true);bell.set(X,127);bell.set(Y,127);bell.project();assert(bell[X]==127&&bell[Y]==127);
 // Physical outlines never reinterpret saved coordinates or scatter.
 auto charts=p.book();using enum pm::execution::SurfaceShape;
 assert(charts.surface(0,0).shape==disk&&charts.surface(0,1).shape==annulus&&charts.surface(0,2).shape==rectangle);
 auto rim=charts.surface(0,1);assert(rim.radialDirection==-1&&rim.innerRadius>.8&&rim.innerRadius<1);
 for(int face=0;face<3;face++){
  auto shape=charts.surface(2,face);assert(shape.shape==trapezoid&&shape.rows.size()==17);
  assert(shape.rows.front().width==1&&shape.rows.back().width==shape.topWidth&&shape.topWidth<.5);
  pm::ui::SurfaceMap map{shape};for(double x:{.1,.5,.9})for(double y:{0.,.35,1.}){auto q=map.forward(x,y),r=map.inverse(q.x,q.y);assert(std::abs(r.x-x)<1e-8&&std::abs(r.y-y)<1e-8);}
 }
 auto front=charts.surface(2,0),side=charts.surface(2,2);assert(std::abs(front.topWidth-side.topWidth)>.001);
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
 for(int part=0;part<3;part++){
  p.keyEditor.choose(36+12*part,part);p.keyEditor.ensure(p.book());p.keyEditor.sceneEdit=true;p.keyEditor.audition=false;p.pose.focus=false;
  p.scene(p.pose);int draws=g.draws;p.projectExecution(g,p.pose,true,false);assert(g.draws==draws&&p.keyEditor.guide.part==part);assert(std::any_of(p.keyEditor.guide.pixels.begin(),p.keyEditor.guide.pixels.end(),[](auto pixel){return pixel.p.face>=0;}));
  auto stored=std::vector<float>(p.executionData,p.executionData+end-first);
  assert(sceneClick(part)&&p.keyEditor.audition&&p.keyEditor.draft.part==part);
  assert(std::equal(stored.begin(),stored.end(),p.executionData));p.keyEditor.audition=false;
  assert(sceneClick((part+1)%3)&&!p.keyEditor.audition);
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
 // Mic proxies use the same bell axis and center as the mesh, independent of
 // the audio radiation model. Repeated redraws cannot accumulate an offset.
 {
  namespace fx=pm::dsp::studio;auto& values=p.studioPanel.values;auto& m=values.slot[2];
  m[fx::polarA]=m[fx::polarB]=1;m[fx::cmB]=4;p.a[baseFor(2)+Distance]=4;
  for(float az:{-180.f,-90.f,0.f,90.f})for(float el:{-90.f,0.f,90.f}){
   m[fx::azA]=m[fx::azB]=az;m[fx::elA]=m[fx::elB]=el;
   p.scene(p.pose);auto first=p.pose.drums[2].pickup[0].position;p.scene(p.pose);auto& bell=p.pose.drums[2];
   assert(first.x==bell.pickup[0].position.x&&first.y==bell.pickup[0].position.y&&first.z==bell.pickup[0].position.z);
   double wide=.78*bell.r,top=std::max(.713,.56+.27*wide),bottom=-.31-.59*wide;
   for(auto& mic:bell.pickup)assert(std::abs(mic.position.x)>wide||mic.position.y>top||mic.position.y<bottom||std::abs(mic.position.z)>bell.h*.5);
  }
 }
 // Both native views consume the same physical pressure samples.
 p.keyEditor.choose(60,2);p.keyEditor.ensure(p.book());p.keyEditor.paint(g,p.input,p.book());
 p.keyEditor.sceneEdit=true;double yaw=p.pose.yaw;auto privateRecipe=p.keyEditor.draft.recipe;
 assert(p.middleMouse(ui::stage.cx(),ui::stage.cy(),true));p.move(ui::stage.cx()+30,ui::stage.cy()+20,write);assert(p.pose.yaw!=yaw);assert(p.middleMouse(ui::stage.cx()+30,ui::stage.cy()+20,false));
 assert(std::equal(std::begin(privateRecipe.v),std::end(privateRecipe.v),std::begin(p.keyEditor.draft.recipe.v)));p.keyEditor.sceneEdit=false;
 auto graph=p.book().preview(p.keyEditor.draft.recipe);assert(graph.points.size()==121&&graph.yMax==100);
 for(auto point:graph.points)assert(std::abs(point.y-p.keyEditor.draft.recipe.pressure(point.x)*100)<1e-9);
 p.current=2;p.page=2;auto shown=p.shown();assert(std::find(shown.begin(),shown.end(),BeaterMass)!=shown.end());p.page=1;shown=p.shown();assert(std::find(shown.begin(),shown.end(),baseFor(Campana)+Head)==shown.end());
 p.current=0;p.page=0;for(int i:p.shown())assert(!canonical::retired(i));
 p.kit(1,write);assert(std::string(p.message)=="Kit saved");auto saved=std::vector<float>(p.executionData,p.executionData+end-first);write(id(12,X),5);p.kit(2,write);assert(std::string(p.message)=="Kit loaded"&&std::equal(saved.begin(),saved.end(),p.executionData));
 // Malformed tail is rejected atomically, including the legacy host bank.
 {std::ofstream file(p.file,std::ios::app);file<<"corrupt\n";}
 auto before=std::vector<float>(p.a,p.a+total);p.kit(2,write);assert(std::string(p.message)=="Invalid kit"&&std::equal(before.begin(),before.end(),p.a)&&std::equal(saved.begin(),saved.end(),p.executionData));
 std::puts("Dueto profile editor: banks, draft isolation, copy/layout, migration, graph and atomic kits passed");
}
