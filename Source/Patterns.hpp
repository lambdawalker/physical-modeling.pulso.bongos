// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
// Two bars of sixteenths. A positive or negative offset moves one hit
// without changing the pulse. The GUI, transport and MIDI writer share this.
struct Step {
    int art=0,velocity=0,ms=0;
    int pack()const{return velocity?(art&15)+16*velocity+2048*(ms+24):0;}
};
inline Step unpack(int x){return x?Step{std::min(x%16,int(strokes-1)),x/16%128,std::clamp(x/2048-24,-24,24)}:Step{};}
inline Step factoryStep(int pattern,int d,int s,int){
    int t=s%16,bar=s/16;
    if(pattern==2){bar=1-bar;pattern=1;}
    if(pattern==5){
        // The player puts the pair down to play a son bell. Open mouth
        // strokes outline the pulse, short back and body strokes answer.
        if(d!=Campana)return {};
        if(t==0||t==8)return {Open,t?105:118};
        if(t==4||t==12)return {Martillo,t==12?97:84};
        if(t==6||t==14)return {Bass,89};
        if(t==(bar?10:2))return {Tip,77};
        if(bar&&t==15)return {Muffled,61};
        return {};
    }
    if(d==Campana)return {};
    if(pattern==3){
        if(d==Hembra)return t==12||(t==6&&bar)?Step{Open,t==12?103:82}:Step{};
        switch(t){
        case 0:return {Martillo,94};
        case 2:case 10:return {Tip,58,4};
        case 4:return {Open,93};
        case 6:return bar?Step{}:Step{Touch,45};
        case 8:return {Muffled,78};
        case 11:return {Tip,52};
        case 14:return {Thumb,59};
        default:return {};
        }
    }
    if(pattern==4&&bar){
        if(d==Hembra){
            if(t==3||t==10)return {Open,108};
            if(t==14)return {OpenSlap,96};
            return {};
        }
        switch(t){
        case 0:return {Martillo,115};case 2:return {Tip,67};
        case 4:return {Roll,89};case 7:return {OpenSlap,105};
        case 9:return {LeftOpen,95};case 11:return {Tip,70};
        case 12:return {Flam,95};case 15:return {Thumb,74};
        default:return {};
        }
    }
    if(pattern==1&&bar){
        if(t==6)return d==Hembra?Step{Open,109}:Step{};
        if(t==10)return d==Macho?Step{OpenSlap,100}:Step{};
        if(t==15)return d==Macho?Step{Tip,71}:Step{};
    }
    // R L R L R L R L. The thumb lands just before each dry accent.
    if(t==12)return d==Hembra?Step{Open,112}:Step{};
    if(d==Hembra||s%2)return {};
    constexpr Step martillo[]={{Martillo,108},{Tip,70,3},{Open,100},{Thumb,74,-3},
                               {Martillo,112},{Tip,68,3},{},{Thumb,77,-3}};
    return martillo[t/2];
}
inline Step score(const float* a,int pattern,int drum,int step){
    if(pattern<0&&a[custom]){
        Step h=unpack(int(a[grid(drum,step)]));
        if(h.velocity)h.art=Gestures::decode(a,drum,step,h.art);
        return h;
    }
    return factoryStep(pattern<0?int(a[Preset]):pattern,drum,step,slots(a));
}
inline double stepTime(const float* a,Step h,int d,int s,double bpm){
    // Positive swing delays the second eighth in each quarter.
    unsigned z=unsigned(a[Seed])*7919u+unsigned(37*d+173*s);
    z=(z^(z>>16))*0x7feb352du;z=(z^(z>>15))*0x846ca68bu;
    double jitter=(int(z%2001)-1000)*.001;
    return std::clamp(s+((s&2)?a[Swing]*.006:0.)+(h.ms+jitter*a[Humanize])*bpm/15000.,0.,31.98);
}
