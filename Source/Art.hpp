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
    Pose(){zoom=kitZoom;}
    float initialZoom()const{return focus?(selected==2?.56f:.85f):kitZoom;}
    bool initialView()const{return yaw==-.08f&&pitch==.575f&&pan.x==0&&pan.y==0&&zoom==initialZoom();}
    void selectView(int part){bool initial=initialView();selected=part;if(initial)zoom=initialZoom();}
    void toggleFocus(){bool initial=initialView();focus=!focus;if(initial)zoom=initialZoom();}
    void resetView(){pulso::art::bongos::Pose::resetView();zoom=initialZoom();}
};
using pulso::art::bongos::Mesh;
using pulso::art::bongos::Instrument;
} // namespace dueto
