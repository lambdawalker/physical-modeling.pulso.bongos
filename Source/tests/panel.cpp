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
    p.down(44,730,false,-1,write);p.move(248,730,write);p.up(248,730,write);
    assert(int(p.values()[Art])==LeftOpen);
    click(ui::tab(8));click(ui::cell(1,2));assert(p.a[custom]&&p.selectedStep().art==LeftOpen);
    click(ui::stepButton(0));click(ui::cell(1,2));
    assert(p.step==17&&p.selectedStep().velocity==100);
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
    std::puts("Picker, key range, slider, kit, CC Learn, grid, MIDI export and geometry passed");
}
