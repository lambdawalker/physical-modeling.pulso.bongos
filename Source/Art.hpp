// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/art/include/pulso/art/bongos.hpp"

namespace dueto {
using pulso::art::W;
using pulso::art::H;
using pulso::art::Vertex;
struct Pose: pulso::art::bongos::Pose {
    // The fresh whole-kit frame includes the physical microphone capsules.
    // This is only a default/reset view, never an automatic fit during edits.
    static constexpr float kitZoom=.78f;
    Pose(){count=2;zoom=kitZoom;}
    float initialZoom()const{return focus?.85f:kitZoom;}
    bool initialView()const{return yaw==-.08f&&pitch==.575f&&pan.x==0&&pan.y==0&&zoom==initialZoom();}
    void selectView(int part){bool initial=initialView();selected=part;if(initial)zoom=initialZoom();}
    void toggleFocus(){bool initial=initialView();focus=!focus;if(initial)zoom=initialZoom();}
    void resetView(){pulso::art::bongos::Pose::resetView();zoom=initialZoom();}
};
struct Mesh: pulso::art::bongos::Mesh {
    void build(const Pose& pose){
        projectFrame(pose);
        pose.pan.apply(triangles);
    }
    void projectFrame(const Pose& pose){
        triangles.clear();
        ids.clear();
        patches.clear();
        ca=cosf(pose.yaw);sa=sinf(pose.yaw);cp=cosf(pose.pitch);sp=sinf(pose.pitch);fit=1;
        if(pose.focus){
            const int part=pose.selected;
            if(part<0||part>=2)return;
            const auto& body=pose.drums[part];
            scale=pose.zoom*std::min(216.f/(body.r+.39f),334.f/(1.34f+body.h));
            offset={0,body.h*.37f,0};
            drum(pose,part);
            return;
        }
        const int left=pose.lefty?1:0,right=1-left;
        const float height=std::max(pose.drums[0].h,pose.drums[1].h);
        const float width=2*(pose.drums[0].r+pose.drums[1].r)+.90f;
        scale=pose.zoom*std::min(535.f/width,303.f/(height+1.37f));
        float center[2];
        center[left]=-.5f*width+pose.drums[left].r+.215f;
        center[right]=.5f*width-pose.drums[right].r-.235f;
        const float level=height*.34f;
        const float bridge=.5f*(center[left]+pose.drums[left].r+center[right]-pose.drums[right].r);
        offset={bridge,level-std::min(pose.drums[0].h,pose.drums[1].h)*.44f,0};
        tag=0;
        block({0,0,0},{.57f,.19f,.235f},0x683e26);
        block({0,.16f,0},{.53f,.053f,.235f},0x936035);
        for(float dir:{-1.f,1.f})
            tube({dir*.112f,.207f,0},{dir*.112f,.231f,0},.048f,.045f,0xb4c7d1,6);
        for(int part=0;part<2;++part){
            offset={center[part],level,0};
            drum(pose,part);
        }
    }
};
using pulso::art::bongos::Instrument;
} // namespace dueto
