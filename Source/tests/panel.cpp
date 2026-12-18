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
        if(j>=6+phraseBase)assert(action==-1);
        else assert(action>=0&&noteForAction(action)==phraseNote+j);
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
    click(ui::variationSwitch(3));assert(!p.a[VPosition]);
    click(ui::variationSwitch(3));assert(p.a[VPosition]==25);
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
    auto knob=ui::articulationDial.knob;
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
    std::puts("Picker, key range, knobs and entry, kit, CC Learn, grid, MIDI export and geometry passed");
}
