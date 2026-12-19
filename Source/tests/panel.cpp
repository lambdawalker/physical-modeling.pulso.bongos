#include <string>
// SPDX-License-Identifier: MIT
#include <cassert>
#include <chrono>
#include "Patterns.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
struct MidiDrag {void start(const char*){}};
#include "Panel.hpp"
int main(){
    Workshop p;
    auto write=[&](int i,float f){p.feedback(i,clean(i,f));};
    auto click=[&](ui::Rect r,bool right=false){
        p.down(r.cx(),r.cy(),right,-1,write);p.up(r.cx(),r.cy(),write);
    };
    auto piano=p.keyboard();
    for(int j=0;j<piano.count;++j){
        auto k=piano.keys[j].rect;
        int action=p.pianoAt(k.cx(),k.y+k.h-8);
        if(!pm::ui::Piano::area.contains(k.cx(),k.y+k.h-8)||j<phraseNote||j>=firstNote+phraseBase)assert(action==-1);
        else assert(action>=0&&noteForAction(action)==j);
    }
    {
        using Keys=pm::ui::KeyEditor;
        auto cap=piano.configure(36);
        assert(p.down(cap.cx(),cap.cy(),false,-1,write)<0);
        assert(p.up(cap.cx(),cap.cy(),write)<0&&p.keyEditor.note==36);
        click(Keys::layout(3));
        assert(p.book().layout()==3&&p.book().route(36).index==4);
        click(Keys::footer(1));auto r=p.book().route(36);
        assert(r.index==8);
        click(Keys::footer(2));for(char c:std::string("My tap"))p.type(c,write);
        p.type(13,write);char label[24];p.book().name(r,label);assert(!std::strcmp(label,"My tap"));
        click(Keys::page(1));
        click(Keys::number(Keys::row(0,1)));p.type('8',write);p.type('1',write);p.type(13,write);
        assert(p.book().read(r)[pm::play::X]==81&&p.book().read({0,4})[pm::play::X]==64);
        // Drag on the routed head, then pan and sample the same profile again.
        struct Brush final : pm::ui::theme::Brush {
            void fill(pm::ui::Rect,unsigned,int)override{}
            void line(int,int,int,int,unsigned,double)override{}
            int measure(const char*,pm::ui::Type)override{return 0;}
            void text(int,int,const char*,unsigned,pm::ui::Type)override{}
        } g;
        p.scene(p.pose);p.draw(g,p.pose,false,true);
        auto& guide=p.keyEditor.guide;
        assert(guide.visible&&guide.part==r.part);
        int x=guide.anchorX,y=guide.anchorY;
        assert(p.down(x,y,false,-1,write)<0);
        p.move(x-12,y,write);
        assert(p.up(x-12,y,write)<0&&p.keyEditor.open()&&!p.sendTouch);
        assert(p.book().read(r)[pm::play::X]<81&&p.book().read({0,4})[pm::play::X]==64);
        p.pose.pan.x+=23;p.scene(p.pose);p.draw(g,p.pose,false,true);
        assert(guide.visible&&std::abs(guide.anchorX-(x-12+23))<3);
        p.pose.pan.x-=23;
        click(Keys::page(2));click(Keys::mode(1));assert(p.book().mode()==1);
        p.kit(1,write);click(Keys::layout(0));assert(!p.book().route(36).assigned());
        p.kit(2,write);assert(p.book().route(36).index==8&&p.book().mode()==1);
        click(Keys::mode(0));click(Keys::layout(0));click(Keys::close);
    }
    auto enter=[&](ui::Rect r,const char* value){
        click(r);assert(p.input.active());
        while(*value)p.type(*value++,write);
        p.type(13,write);assert(!p.input.active());
    };
    enter(ui::playDial(0).value,"700");
    assert(std::abs(pitch(p.values())-700)<.01);
    enter(ui::playDial(6).value,"-7.5");
    assert(p.a[Volume]==-7.5f);
    enter(ui::playDial(3,true).value,"25");
    assert(p.a[VPosition]==25);
    enter(ui::playDial(3,true).value,"0");assert(!p.a[VPosition]);
    enter(ui::playDial(3,true).value,"25");assert(p.a[VPosition]==25);
    auto badge=ui::playDial(2).cc;
    enter(badge,"43");assert(mapped(p.a,0,43)==Firm);
    click(badge);p.type(127,write);assert(mapped(p.a,0,43)<0);
    click(ui::playDial(6).value);p.type('1',write);p.type(27,write);
    assert(p.a[Volume]==-7.5f && !p.input.active());
    assert(p.letter('Q')==0&&p.letter('p')==Choke&&p.letter('m')==phraseBase+5);
    assert(p.letter('a')==12&&p.letter('z')==21&&p.letter('x')==phraseBase);
    for(int d=0;d<maxSlots;d++){
        click(ui::slot(d));
        assert(p.current==d);
        for(int j=0;j<profileCount(d);j++){
            int i=profileBase(d)+j;
            if(j)assert(std::strcmp(drums[order[i-1]].name,drums[order[i]].name)<0);
            click(ui::profileName);assert(p.picking);
            auto r=ui::choice(j);
            assert(r.x+r.w<Canvas::width&&r.y+r.h<ui::tabs.y);
            click(r);assert(p.values()[Profile]==order[i]&&!p.picking);
            if(d!=Campana)assert(p.a[stride+Profile]==pairCount+p.a[Profile]);
        }
    }
    click(ui::linkPair);click(ui::slot(0));float other=p.a[stride+Profile];
    click(ui::profileName);click(ui::choice(0));
    assert(!p.a[Linked]&&p.a[stride+Profile]==other&&p.a[Profile]+pairCount!=other);
    click(ui::linkPair);assert(p.a[Profile]+pairCount==p.a[stride+Profile]);
    click(ui::slot(2));assert(p.current==2&&p.letter('q')==24&&noteForAction(24)==60);
    assert(p.pianoPart()==Campana);
    auto& bellTarget=p.surfaces[Campana];
    for(int j:{0,2,1}){
        click(ui::bellArea(j));
        assert(bellTarget.aim.point.face==j+1&&!p.pose.focus);
    }
    enter(pm::ui::PointPad::number(0),"10");
    enter(pm::ui::PointPad::number(1),"58");
    enter(ui::articulationDial.value,"1");assert(p.a[baseFor(Campana)+Art]==1);
    enter(ui::articulationDial.value,"0");
    click(ui::tab(10));
    enter(pm::ui::HandSurface::dual(2,false).value,"122");
    click(ui::tab(0));
    click(ui::bellStrike);
    assert(p.sendTouch&&p.pending.part==Campana&&p.pending.art==Open);
    assert(p.pending.aim.point.x==10&&p.pending.aim.point.y==58&&p.pending.velocity==122);
    click(ui::bellStrike,true);
    assert(p.pending.art==Thumb&&p.pending.aim.point==bellTarget.aim.point);
    p.sendTouch=false;

    // An external performance follows the most recent part beside the
    // keyboard, while the right panel and typing bank stay put.
    click(ui::slot(Macho));
    assert(p.pianoPart()==Macho);
    p.feedback(playedMeter,7);
    assert(p.pianoPart()==Campana&&p.current==Macho&&p.letter('q')==0);
    auto dial=p.pointPad.area(false);
    p.down(dial.cx(),dial.cy(),false,-1,write);
    p.feedback(playedMeter,10);
    assert(p.pianoPart()==Campana);
    p.move(dial.cx(),dial.cy()-30,write);p.up(dial.cx(),dial.cy()-30,write);
    assert(bellTarget.aim.point.x>10&&p.surfaces[Macho].aim.point.x==64);
    assert(p.pianoPart()==Hembra&&p.current==Macho);
    click(ui::articulationStep(1));
    assert(selectedAction(p.a,Hembra)==gestures::palm&&int(p.a[Art])==Open);
    assert(p.down(ui::fire.cx(),ui::fire.cy(),false,-1,write)==12);
    p.up(ui::fire.cx(),ui::fire.cy(),write);
    p.feedback(playedMeter,15);
    assert(p.pianoPart()==Campana&&bellTarget.velocity==122);
    p.feedback(playedMeter,17);
    assert(p.pianoPart()==Macho);
    click(ui::slot(Campana));click(ui::tab(10));
    enter(pm::ui::HandSurface::dual(1,false).value,"76");
    assert(bellTarget.value(1)==76);
    click(ui::bellStrike);
    assert(p.sendTouch&&p.pending.aim.point.y==76);
    auto knob=ui::bellStroke().knob;
    p.down(knob.cx(),knob.cy(),false,-1,write);
    p.move(knob.cx(),knob.cy()-200,write);p.up(knob.cx(),knob.cy()-200,write);
    assert(int(p.values()[Art])==LeftOpen);
    click(ui::tab(8));click(ui::cell(1,2));assert(p.a[custom]&&p.selectedStep().art==LeftOpen);
    click(ui::stepButton(0));click(ui::cell(1,2));
    assert(p.step==17&&p.selectedStep().velocity==100);
    enter(ui::stepDial(ui::stepControl(0)).value,"97");
    enter(ui::stepDial(ui::stepControl(1)).value,"-6");
    assert(p.selectedStep().velocity==97 && p.selectedStep().ms==-6);
    p.saveMidi();FILE* f=std::fopen(p.file,"rb");
    char magic[4];assert(f&&std::fread(magic,1,4,f)==4&&std::memcmp(magic,"MThd",4)==0);
    std::fclose(f);
    p.kit(1,write);p.kit(6,write);assert(p.a[Lefty]);
    p.kit(8,write);assert(p.a[Profile]==14);
    p.kit(2,write);assert(!p.a[Lefty]&&p.a[custom]&&int(p.a[baseFor(2)+Art])==LeftOpen);
    p.learn=Position;p.feedback(ccMeter,49*128+112);p.learnCC(write);
    assert(mapped(p.a,0,49)==Position&&mapped(p.a,0,20)<0);
    dueto::Mesh mesh;
    for(int d=0;d<3;d++)for(int view=0;view<4;view++){
        p.select(d);
        p.pose.focus=view%2;p.pose.mode=view;p.pose.yaw+=1;
        p.loadProfile(profileBase(d)+(d==2?5:7),write);
        p.feedback(baseFor(d)+Hit,float((1<<20)|(180<<11)|(Rim<<7)|116));
        p.scene(p.pose);mesh.build(p.pose);
        assert(!mesh.triangles.empty()&&mesh.ids.size()*3==mesh.triangles.size());
        for(auto v:mesh.triangles)assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
    }
    Workshop live;
    auto set=[&](int i,float v){live.feedback(i,v);};
    auto press=[&](ui::Rect r){live.down(r.cx(),r.cy(),false,-1,set);live.up(r.cx(),r.cy(),set);};
    press(ui::tab(10));assert(live.page==10);
    using Layout=pm::ui::HandSurface;
    press(Layout::dual(0,false).value);live.type('8',set);live.type('3',set);live.type(13,set);
    press(Layout::record);
    press(Layout::fire);
    press(Layout::record);
    assert(!live.take.bpm);
    auto midi=std::fopen(live.file,"rb");
    unsigned char bytes[512]{};
    assert(midi);
    auto n=std::fread(bytes,1,sizeof bytes,midi);
    std::fclose(midi);
    assert(n>30&&!std::memcmp(bytes,"MThd",4));
    unsigned char aimX[]={0xb0,102,83};
    assert(std::search(bytes,bytes+n,aimX,aimX+3)!=bytes+n);
    unsigned char flat[]={0x90,gestures::flat,108};
    assert(std::search(bytes,bytes+n,flat,flat+3)!=bytes+n);
    assert(live.sendTouch&&live.pending.aim.point.x==83&&live.pending.velocity==108);
    live.sendTouch=false;
    press(Layout::area(0));live.pose.mics=false;
    // Find a point on the head using projected triangles, then repeat the
    // same click as a resting hand and as a drag that should only orbit.
    int x=ui::stage.cx(),y=ui::stage.cy(),part=-1;
    for(int t=ui::stage.y+10;t<ui::stage.y+ui::stage.h;t+=6){
        part=live.hitTest(x,t);
        if(part==0&&live.picked.face==1){y=t;break;}
    }
    assert(part==0&&live.picked.face==1);
    auto location=live.picked;
    live.down(x,y,false,part,set);live.up(x,y,set);
    assert(live.sendTouch&&live.pending.aim.point==location);
    live.sendTouch=false;press(Layout::place);
    live.down(x,y,false,part,set);live.up(x,y,set);
    assert(live.sendTouch&&!live.pending.velocity&&live.pending.aim.point==location);
    live.sendTouch=false;live.down(x,y,false,part,set);live.move(x+30,y,set);live.up(x+30,y,set);
    assert(!live.sendTouch);
    // A visible triangle on each bell face must be playable from the
    // corresponding camera preset. A secondary click keeps that location.
    live.select(Campana);
    for(int area=1;area<=3;area++){
        press(Layout::area(area-1));
        live.scene(live.pose);
        dueto::Mesh bell;
        bell.capture=true;
        bell.build(live.pose);
        bool found=false;
        for(const auto& p:bell.patches){
            if(p.area!=area||p.uv[0].y!=.5f)continue;
            auto t=bell.triangles.data()+p.first;
            int bx=ui::stage.cx()+std::lround((t[0].x+t[1].x+t[2].x)/3);
            int by=ui::stage.cy()-std::lround((t[0].y+t[1].y+t[2].y)/3);
            if(!ui::stage.contains(bx,by)||live.hitTest(bx,by)!=Campana||live.picked.face!=area)continue;
            live.sendTouch=false;
            live.down(bx,by,true,Campana,set);live.up(bx,by,set);
            assert(live.sendTouch&&live.pending.part==Campana&&live.pending.art==Thumb);
            assert(live.pending.aim.point==live.picked);
            found=true;break;
        }
        assert(found);
    }
    Workshop hand;
    auto apply=[&](int i,float v){hand.feedback(i,clean(i,v));};
    auto tap=[&](ui::Rect r){hand.down(r.cx(),r.cy(),false,-1,apply);hand.up(r.cx(),r.cy(),apply);};
    apply(Position,31);apply(Release,162);apply(Pressure,27);
    assert(hand.dialValue(0)==1&&hand.controller(Gestures::id(0))==110);
    hand.tap(0,false);assert(hand.pending.art==gestures::flat);
    hand.tap(0,true);assert(hand.pending.art==gestures::slap&&hand.panelAction(0)==gestures::flat);
    tap(ui::articulationStep(1));
    assert(selectedAction(hand.a,0)==gestures::palm&&int(hand.a[Art])==Open);
    tap(ui::articulationDial.value);hand.type('5',apply);hand.type(13,apply);
    hand.tap(0,false);
    assert(hand.pending.art==gestures::slap&&hand.a[Position]==31&&hand.a[Release]==162&&hand.a[Pressure]==27);
    tap(pm::ui::PointPad::number(0));hand.type('9',apply);hand.type('1',apply);hand.type(13,apply);
    assert(hand.surfaces[0].value(0)==91&&hand.a[aimId(0,0)]==91&&hand.a[aimId(0,2)]==1);
    tap(pm::ui::PointPad::expand);assert(hand.pointPad.open);
    tap(pm::ui::PointPad::shape(1,true));assert(hand.a[shapeId(0)]==1);
    tap(pm::ui::PointPad::amount(1));hand.type('3',apply);hand.type('5',apply);hand.type(13,apply);
    assert(hand.a[Depths::id(StrikeY)]==35&&hand.surfaces[0].value(1)==64);
    hand.step=31;hand.edit({gestures::slap,104,-3},apply);
    hand.learn=Gestures::id(0);hand.feedback(ccMeter,43*128+127);hand.learnCC(apply);
    assert(mapped(hand.a,0,43)==Gestures::id(0)&&mapped(hand.a,0,110)<0);
    assert(hand.dialValue(0)==Gestures::count&&hand.selectedStep().art==gestures::slap);
    hand.kit(1,apply);apply(shapeId(0),0);hand.edit({Open,97},apply);apply(Gestures::id(0),1);
    assert(hand.selectedStep().art==Open);
    hand.kit(2,apply);assert(hand.a[shapeId(0)]==1);
    assert(hand.selectedStep().art==gestures::slap&&hand.dialValue(0)==Gestures::count);
    // A v1 kit must clear the appended selector and step flags.
    auto oldKit=std::fopen(hand.file,"w");assert(oldKit);
    std::fprintf(oldKit,"DUETO 1\n");
    for(int i=0;i<ccMeter;i++)std::fprintf(oldKit,"%.9g\n",i==Art?float(Bass):spec(i).start);
    std::fclose(oldKit);hand.kit(2,apply);assert(hand.a[shapeId(0)]==0);
    assert(selectedAction(hand.a,0)==Bass&&!hand.a[Gestures::mask(0,31)]);
    std::puts("Picker, key range, knobs and entry, kit, CC Learn, grid, MIDI export and geometry passed");
}
