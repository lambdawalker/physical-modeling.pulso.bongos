// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/piano.hpp"
#include "vendor/pulso/common/include/pm/ui/hand_surface.hpp"

using Canvas = pm::ui::Canvas<1120, 800>;
namespace ui {
using pm::ui::Rect;
using pm::ui::Track;
using pm::ui::Type;
using enum pm::ui::Type;
using pm::ui::sizes;

using namespace pm::ui::theme;
using pm::ui::profile;
using pm::ui::profileName;
using pm::ui::playDial;
using pm::ui::rowDial;
constexpr auto articulationDial=pm::ui::dockChoice();
using pm::ui::stepDial;
using Painter=pm::ui::theme::Brush;
constexpr Rect linkPair{345,14,110,38};
constexpr Rect viewport{16,74,628,498},stage{28,129,dueto::W,dueto::H};
constexpr Rect toggle(int j){
    constexpr int pos[]={28,74,120,166,212,382,484,571,632};
    return {pos[j],88,pos[j+1]-pos[j]-5,29};
}
constexpr Rect flatPad(int i){return {29+i%4*151,135+i/4*92,145,86};}
constexpr Rect caption{stage.cx()-130,stage.y+stage.h-39,260,31};
constexpr Rect tabs{16,584,1088,42};
constexpr Rect tab(int j){return {21+j*98,589,96,32};}
using pm::ui::Piano;
constexpr Rect articulation=Piano::articulation,fire=pm::ui::dockName;
constexpr Rect articulationStep(int i){return pm::ui::dockArrow(i);}
constexpr Rect keyboard=Piano::frame,keys=Piano::area,rail=Piano::rail;
constexpr Rect side{660,120,444,452};
constexpr Rect randomizeAll{side.x+side.w-46,79,46,30};
constexpr Rect randomize{randomizeAll.x-46,79,40,30};
constexpr Rect row(int j,int count=7){return {674,129+j*(434/count),416,434/count-1};}
constexpr Rect cell(int j,int b){return {702+24*j,200+b*53,22,48};}
constexpr Rect stepButton(int i){return {674+140*(i%3),133+(i/3)*253,136,32};}
constexpr Rect stepControl(int j){return {760,428+46*j,183,44};}
constexpr Rect audition{675,523,200,36},exportMidi{884,523,206,36};
// Keep existing kit action IDs while grouping both Cuba pairs together.
constexpr int libraryActions[]={0,1,2,3,4,5,6,7,8,11,9,10};
constexpr Rect libraryRow(int j){return {674,129+33*j,416,30};}
constexpr Rect choice(int i){return {28+i/9*538,116+i%9*50,524,46};}

// Display codes follow stored profile IDs, independently of menu ordering.
constexpr const char* codes[]={
    "STU II","ASP OAK","BARRIO","CLB ABS","CRL GLS","DND 9",
    "GAL ASH","HBR 5","ISL 6","MARIANO","MATADOR","MIN WD",
    "NGT GLS","PATIO","SOL 1","SPECTR","SOL 2",
};
static_assert(std::size(codes)==pairCount);
inline const char* profileCode(int id){return codes[id%pairCount];}
constexpr pm::ui::Slots strip{{467,10,637,46},maxSlots,maxSlots};
constexpr Rect slot(int i){return strip.cell(i);}
} // namespace ui

