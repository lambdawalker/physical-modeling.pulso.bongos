// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/recording.hpp"

namespace dueto::microphones {
constexpr float defaultElevation=65;
// Constructor defaults only. Explicit host and preset values, including zero,
// always replace these; Campana retains its existing front-facing pickup.
inline void defaults(pm::dsp::studio::Recording& recording){
    for(int part=0;part<2;part++)recording.slot[part][pm::dsp::studio::elA]=defaultElevation;
}
// Common prepares raw centimetre capsules; these adapters rotate/scale that
// coordinate frame into Art without changing the acoustic placement.
template<class Instrument,class Transform>
void project(Instrument& drum,Transform delta,pm::acoustic::Vec origin={}){
    for(auto& proxy:drum.pickup)if(proxy.active){
        auto from=[](auto p){return pm::acoustic::Vec{p.x,p.y,p.z};};
        auto convert=[](pm::acoustic::Vec p){return decltype(proxy.axis){float(p.x),float(p.y),float(p.z)};};
        proxy.position=convert(delta(from(proxy.position))+origin);
        proxy.axis=convert(delta(from(proxy.axis)).unit());proxy.across=convert(delta(from(proxy.across)).unit());
    }
}
template<class Instrument>
void projectBongo(Instrument& drum,double radiusCm,double heightCm){
    // Art uses diameter/7.55 and height/3.78, then subtracts half the rendered
    // height from the body-centred pickup. Retain both exact scales.
    const double radial=drum.r/radiusCm,vertical=drum.h/heightCm;
    project(drum,[&](pm::acoustic::Vec p){return pm::acoustic::Vec{p.x*radial,p.y*vertical,p.z*radial};});
}
template<class Instrument>
void projectBell(Instrument& bell,pm::acoustic::Vec half){
    // Acoustic Y runs lip(-1) to crown(.81), Z faces the sheet. Art runs
    // u=0(crown)..1(lip) along Z and slopes its center from Y=.56 to -.31.
    const double wide=.78*bell.r,span=1.81*half.y;
    project(bell,[&](pm::acoustic::Vec p){return pm::acoustic::Vec{
        p.x*wide/half.x,p.y*.87/span+p.z*.59*wide/half.z,-p.y*bell.h/span};},
        {0,.56-.87*.81/1.81,(.81/1.81-.5)*bell.h});
}
} // namespace dueto::microphones
