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
 void fill(pm::ui::Rect,unsigned,int)override{}
 void line(int,int,int,int,unsigned,double=1)override{}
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
