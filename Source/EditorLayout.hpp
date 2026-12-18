// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/painter.hpp"

using Canvas = pm::ui::Canvas<1120, 800>;
namespace ui {
using pm::ui::Rect;
using pm::ui::Track;
using pm::ui::Type;
using enum pm::ui::Type;
using pm::ui::sizes;

constexpr unsigned backgroundColor=0x111622,surface=0x1b2432,well=0x0b1019,raised=0x28364b,
                   edge=0x384962,ink=0x132023,paper=0xededf1,sand=0xe0cdb6,
                   teal=0x70d6fa,amber=0xffac6a,muted=0x99918a;

constexpr Rect profile{114,14,221,38},profileName{142,14,165,38};
constexpr Rect linkPair{345,14,110,38};
constexpr Rect slot(int b){return {467+b*215,9,207,48};}
constexpr Rect viewport{16,74,628,498},stage{28,129,dueto::W,dueto::H};
constexpr Rect toggle(int j){
    constexpr int pos[]={28,74,120,166,212,382,484,571,632};
    return {pos[j],88,pos[j+1]-pos[j]-5,29};
}
constexpr Rect flatPad(int i){return {29+i%4*151,135+i/4*92,145,86};}
constexpr Rect caption{stage.cx()-130,stage.y+stage.h-39,260,31};
constexpr Rect tabs{16,584,1088,42};
constexpr Rect tab(int j){return {21+j*108,589,106,32};}
constexpr Rect articulation{16,638,260,146},articulationSlider{26,716,240,45};
constexpr Rect articulationStep(int i){return {30+202*i,677,30,30};}
constexpr Rect fire{64,677,164,30};
constexpr Rect keyboard{288,638,816,146},keys=keyboard.inset(8);
constexpr Rect rail{keys.x,keys.y+keys.h-16,keys.w,16};
constexpr Rect side{660,120,444,452},mute{954,79,70,30},solo{1030,79,72,30};
constexpr Rect row(int j,int count=7){return {674,129+j*(434/count),416,434/count-1};}
constexpr Rect cell(int j,int b){return {702+24*j,200+b*53,22,48};}
constexpr Rect stepButton(int i){return {674+140*(i%3),133+(i/3)*253,136,32};}
constexpr Rect stepTrack(int j){return {674,429+45*j,416,43};}
constexpr Rect audition{675,523,200,36},exportMidi{884,523,206,36};
constexpr Rect libraryRow(int j){return {674,131+40*j,416,34};}
constexpr Rect choice(int i){return {28+i/8*538,119+i%8*55,524,49};}
constexpr Track articulationTrack{44,248};
constexpr Track valueTrack{678,942},variationTrack{978,1086},wideTrack{678,1086};
inline constexpr pm::ui::Palette palette{well,raised,edge,ink,paper,teal};
using Painter = pm::ui::Painter<palette>;
} // namespace ui
