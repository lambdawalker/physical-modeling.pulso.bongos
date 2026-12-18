// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/controls.hpp"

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
using pm::ui::variationSwitch;
using pm::ui::rowDial;
using pm::ui::articulationDial;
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
constexpr Rect tab(int j){return {21+j*108,589,106,32};}
constexpr Rect articulation{16,638,260,146};
constexpr Rect articulationStep(int i){return {30+202*i,677,30,30};}
constexpr Rect fire{64,677,164,30};
constexpr Rect keyboard{288,638,816,146},keys=keyboard.inset(8);
constexpr Rect rail{keys.x,keys.y+keys.h-16,keys.w,16};
constexpr Rect side{660,120,444,452},mute{954,79,70,30},solo{1030,79,72,30};
constexpr Rect row(int j,int count=7){return {674,129+j*(434/count),416,434/count-1};}
constexpr Rect cell(int j,int b){return {702+24*j,200+b*53,22,48};}
constexpr Rect stepButton(int i){return {674+140*(i%3),133+(i/3)*253,136,32};}
constexpr Rect stepControl(int j){return {760,428+46*j,183,44};}
constexpr Rect audition{675,523,200,36},exportMidi{884,523,206,36};
constexpr Rect libraryRow(int j){return {674,131+40*j,416,34};}
constexpr Rect choice(int i){return {28+i/8*538,119+i%8*55,524,49};}

// Display codes follow stored profile IDs, independently of menu ordering.
constexpr const char* codes[]={
    "STU II","ASP OAK","BARRIO","CLB ABS","CRL GLS","DND 9",
    "GAL ASH","HBR 5","ISL 6","MARIANO","MATADOR","MIN WD",
    "NGT GLS","PATIO","SOL CUB","SPECTR","BRZ SON","BLK STL",
    "BRT CHI","DP CAL","OLD BRS","SLV CLR",
};
static_assert(std::size(codes)==pairCount+bellCount);
constexpr pm::ui::Slots strip{{467,10,637,46},maxSlots,3};
constexpr Rect slot(int i){return strip.cell(i);}
} // namespace ui
