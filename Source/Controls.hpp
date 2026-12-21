// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/play/execution.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "vendor/pulso/common/include/pm/dsp/performance.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/gestures.hpp"

#include "Models.hpp"
enum Stroke {Open,Thumb,Tip,Martillo,Bass,Muffled,OpenSlap,Touch,Rim,Choke,Press,Flam,MutedSlap,ShellTap,Roll,LeftOpen,strokes};
constexpr const char* strokeNames[]={"Open tone","Thumb","Fingertip","Martillo","Center","Muted finger","Open slap","Ghost","Rim","Choke","Press bend","Flam","Muted slap","Shell tap","Finger roll","Left open"};
constexpr const char* bellNames[]={"Mouth","Muted mouth","Half mouth","Body","Back","Muted body","Muted back","Dead lip","Edge","Choke","Glance","Flam","Half body","Shoulder","Roll","Side tap"};
constexpr const char* shortNames[]={"O","Th","T","M","C","F","S","g","R","X","P","Fl","MS","K","Tr","L"};
constexpr const char* bellShort[]={"O","M","H","B","K","MB","MK","D","E","X","G","Fl","HB","S","Tr","T"};
inline const char* strokeName(int d,int i){return d==Campana?bellNames[i]:strokeNames[i];}
inline const char* symbolFor(int d,int i){return d==Campana?bellShort[i]:shortNames[i];}
constexpr const char* grooves[]={"Martillo","Son 2-3","Son 3-2","Bolero","Repique","Campana"};
constexpr const char* shells[]={"Profile","Siam oak","Ash","Fiberglass","Hardwood","ABS"};
constexpr const char* skins[]={"Profile","Rawhide","Thick hide","Synthetic"};
constexpr const char* metals[]={"Profile","Bronze","Steel","Brass","Iron","Stainless"};
constexpr const char* sticks[]={"Profile","Wood","Nylon","Rubber"};
constexpr const char* hands[]={"Alternate","Left","Right"};
constexpr const char* stickHands[]={"Follow player","Left","Right"};
constexpr const char* micTypes[]={"Dynamic","Condenser","Ribbon"};
constexpr const char* states[]={"Off","On"};
constexpr const char* clocks[]={"Stopped","Internal","Host"};
constexpr const char* rooms[]={"Booth","Studio","Hall"};
constexpr int maxSlots=3,keysPerDrum=12,phraseBase=maxSlots*keysPerDrum,firstNote=36,phraseNote=30;
enum Field {
    Profile,Tune,Decay,Firm,Position,Pressure,Angle,Volume,
    VTune,VDecay,VFirm,VPosition,VPressure,VAngle,VVolume,
    Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split,
    Hand,Span,Cup,Snap,Rebound,Slide,SlapDelay,Contact,Release,Delay,FinalGrip,Curve,ReleaseVar,
    Mic,Distance,Axis,Pan,Send,Bleed,Muted,Solo,Art,
    Hit,Energy,stride
};
constexpr int baseFor(int d){return stride*d;}
enum Global {
    slotsId=stride*maxSlots,Linked=slotsId,Master,Room,RoomSize,Coupling,Temperature,Width,
    Bpm,ClockMode,Preset,Swing,Humanize,Accent,Drift,Fatigue,VelocityCurve,Seed,FactoryCC,
    custom,Lefty,GMMode,globalEnd,gridStart=globalEnd,mapStart=gridStart+32*maxSlots,ccMeter=mapStart+16,
    phraseMeter,stepMeter,Peak,pointMeter,restMeter=pointMeter+maxSlots,handMeter=restMeter+maxSlots,
    playedMeter=handMeter+maxSlots,gestureStart
};
namespace gestures = pm::engines::strike::gesture;
using Gestures = gestures::Bank<gestureStart,Campana,gestures::thumb>;
// Append per-drum performance parameters after v2 kit and host IDs.
enum AimField { StrikeX=stride, StrikeY, Strength, TurnAngle, FingerSpread };
constexpr int aimId(int d,int axis){return Gestures::total+3*d+axis;}
using Depths=pm::dsp::DepthBank<Gestures::total+3*maxSlots,maxSlots,
    Span,Cup,Snap,Rebound,Slide,SlapDelay,Contact,Delay,FinalGrip,
    StrikeX,StrikeY,Strength,TurnAngle,FingerSpread>;
constexpr int shapeId(int d){return Depths::route+d;}
using Executions=pm::play::Library<pm::play::Dueto,Depths::route+maxSlots>;
constexpr int total=Executions::end;
constexpr const char* areaShapes[]={"Ellipse","Rectangle"};
static_assert(Executions::first*128+127<=131071);
inline int variationId(int d,int field){
    if(field>=Tune&&field<=Volume)return baseFor(d)+VTune+field-Tune;
    if(field==Release)return baseFor(d)+ReleaseVar;
    return Depths::id(field,d);
}
inline int selectedAction(const float* a,int d){
    return Gestures::selected(a,d,int(a[baseFor(d)+Art]));
}
inline const char* actionName(int d,int action){
    if(Gestures::direct(action))return gestures::names[action-gestures::flat+1];
    if(action<0||action>=strokes)return "?";
    return strokeName(d,action);
}
inline const char* actionSymbol(int d,int action){
    if(Gestures::direct(action))return gestures::symbols[action-gestures::flat];
    if(action<0||action>=strokes)return "?";
    return symbolFor(d,action);
}
inline int actionKey(int d,int action){
    if(Gestures::direct(action))return action;
    if(action==Open)return 27;
    if(action==LeftOpen)return 28;
    return action<12?firstNote+12*d+action:24+action-12;
}
inline int nextAction(int d,int action,bool reverse){
    int count=strokes+(Gestures::drum(d)?Gestures::count:0);
    int index=Gestures::direct(action)?strokes+action-gestures::flat:action;
    index=(index+(reverse?count-1:1))%count;
    return index<strokes?index:gestures::flat+index-strokes;
}
struct Control {
    const char *name,*symbol,*unit;
    float low,high,start;
    const char* const* choices=nullptr;
    bool integer=false;
};
constexpr const char* curves[]={"Linear","Fast","S-curve"};
constexpr Control fields[]={
    {"Profile","profile","",0,drumCount-1,0,nullptr,true},
    {"Tuning","tune","st",-12,12,0},{"Decay","decay","%",20,200,100},
    {"Finger firmness","firm","%",0,100,57},{"Strike radius","radius","%",0,100,50},
    {"Thumb pressure","pressure","%",0,100,0},{"Hand angle","angle","deg",0,75,22},
    {"Level","level","dB",-48,6,-4},
    {"Tuning variation","tune_var","%",0,100,7},{"Decay variation","decay_var","%",0,100,9},
    {"Firmness variation","firm_var","%",0,100,18},{"Radius variation","radius_var","%",0,100,20},
    {"Pressure variation","pressure_var","%",0,100,4},{"Angle variation","angle_var","%",0,100,14},
    {"Level variation","level_var","%",0,100,8},
    {"Head diameter","diameter","%",75,125,100},{"Shell height","height","%",65,135,100},
    {"Shell flare","belly","%",78,125,100},{"Shell material","shell","",0,5,0,shells},
    {"Head material","head","",0,3,0,skins},{"Skin mass","mass","%",60,160,100},
    {"Bending stiffness","rigidity","%",0,100,25},{"Bottom opening","port","%",0,100,82},
    {"Lug imbalance","split","%",0,100,12},
    {"Hand","hand","",0,2,0,hands},{"Contact area","area","%",0,100,49},
    {"Palm cup","cup","%",0,100,45},{"Finger snap","snap","%",0,100,55},
    {"Finger rebound","bounce","%",0,100,15},{"Slide / roll speed","slide","%",0,100,50},
    {"Slap delay","slap_ms","ms",.3f,8,2.4f},
    {"Thumb position","contact","%",0,100,55},{"Thumb release","release","ms",1,800,76},
    {"Hold before release","delay","ms",0,400,12},{"Final pressure","final","%",0,100,0},
    {"Release curve","curve","",0,2,2,curves},{"Release variation","release_var","%",0,100,8},
    {"Microphone","mic","",0,2,0,micTypes},{"Mic distance","distance","cm",4,100,22},
    {"Mic angle","axis","deg",0,85,21},{"Pan","pan","%",-100,100,0},
    {"Room send","send","%",0,100,24},{"Mic bleed","bleed","%",0,100,0},
    {"Mute","mute","",0,1,0,states},{"Solo","solo","",0,1,0,states},
    {"Articulation","art","",0,strokes-1,0,strokeNames},
    {"Contact","hit","",0,16777215,0},{"Vibration","energy","",0,1,0}
};
constexpr Control globals[]={
    {"Link profiles","linked","",0,1,1,states},{"Master","master","dB",-48,6,-3},
    {"Room return","return_level","%",0,100,30},{"Space","space","",0,2,1,rooms},
    {"Bridge coupling","coupling","%",0,100,28},{"Air temperature","temp","C",0,45,22},
    {"Stereo width","width","%",0,150,100},
    {"Tempo","tempo","BPM",45,240,106},{"Clock","clock","",0,2,0,clocks},
    {"Pattern","pattern","",0,5,0,grooves},{"Swing","swing","%",0,100,0},
    {"Microtiming","humanize","ms",0,22,1.5f},{"Alternation","accent","%",0,100,15},
    {"Aim drift","drift","%",0,100,11},{"Fatigue","fatigue","%",0,100,4},
    {"Velocity curve","velocity","%",0,100,48},{"Variation seed","seed","",1,9999,139,nullptr,true},
    {"Factory CCs","ccs","",0,1,1,states},{"Use edited pattern","edited","",0,1,0,states},
    {"Left-handed","lefty","",0,1,0,states},{"GM notes on channel 10","gm","",0,1,0,states}
};
static_assert(std::size(fields)==stride&&std::size(globals)==globalEnd-slotsId);
constexpr int slots(const float*){return maxSlots;}
constexpr int grid(int d,int step){return gridStart+32*d+step;}
constexpr int slotOf(int i){return i<slotsId?i/stride:-1;}
constexpr bool meter(int i){return (i>=ccMeter&&i<gestureStart)||(i<slotsId&&i%stride>=Hit);}
constexpr int defaultPan[]={-25,28,6};
inline Control spec(int i){
    if(i>=Executions::first)return {"Execution","execution","",0,float(Executions::high(i)),0,nullptr,true};
    if(i>=Depths::route)return {"Point shape","point_shape","",0,1,0,areaShapes};
    if(Depths::depth(i))return {"Variation","depth","%",0,100,0};
    if(i>=Gestures::total){
        int axis=(i-Gestures::total)%3;
        if(axis==2)return {"Target area","target_area","",0,3,0,nullptr,true};
        return {axis?"Strike Y":"Strike X",axis?"strike_y":"strike_x","",0,127,64,nullptr,true};
    }
    if(Gestures::selector(i))return {"Hand gesture","gesture","",0,Gestures::count,0,gestures::names};
    if(i>=Gestures::end)return {"Gesture steps","gesture_steps","",0,65535,0,nullptr,true};
    if(i<slotsId){
        int b=i/stride,f=i%stride;auto k=fields[f];
        if(f==Profile){
            k.start=k.low=profileBase(b);k.high=k.low+profileCount(b)-1;
        }
        if(b==Campana){
            switch(f){
            case Firm:k.name="Stick hardness";break;
            case Position:k.name="Strike position";break;
            case Pressure:k.name="Grip";break;
            case Angle:k.name="Stick angle";break;
            case Diameter:k.name="Bell length";break;
            case Height:k.name="Mouth width";break;
            case Belly:k.name="Bell flare";break;
            case Wood:k.name="Metal";k.choices=metals;break;
            case Head:k.name="Beater";k.choices=sticks;break;
            case Mass:k.name="Wall thickness";break;
            case Rigidity:k.name="Lip stiffness";break;
            case Port:k.name="Mouth opening";break;
            case Split:k.name="Wall asymmetry";break;
            case Hand:k.name="Stick hand";k.choices=stickHands;break;
            case Span:k.name="Tip width";break;
            case Cup:k.name="Grip area";break;
            case Snap:k.name="Stick flex";break;
            case Rebound:k.name="Rebound";break;
            case Slide:k.name="Glide / roll speed";break;
            case SlapDelay:k.name="Double contact";break;
            case Contact:k.name="Grip position";break;
            case Release:k.name="Grip release";break;
            case Art:k.choices=bellNames;break;
            default:break;
            }
        }
        if(f==Pan)k.start=defaultPan[b];
        return k;
    }
    if(i<globalEnd)return globals[i-slotsId];
    if(i<mapStart)return {"Pattern cell","cell","",0,131071,0,nullptr,true};
    if(i<ccMeter)return {"CC mapping","mapping","",0,131071,0,nullptr,true};
    return {"Feedback","meter","",0,16777215,0};
}
inline bool discrete(int i){auto k=spec(i);return k.integer||k.choices;}
inline float clean(int i,float v){
    auto k=spec(i);
    if(!std::isfinite(v))return k.start;
    return std::clamp(k.choices||k.integer?std::round(v):v,k.low,k.high);
}
inline const Drum& model(const float* p){return drums[int(p[Profile])];}
inline bool isBell(const float* p){return p[Profile]>=bellBase;}
inline int wood(const float* p){return int(p[Wood])==0?int(model(p).shell):int(p[Wood])-1;}
inline int skin(const float* p){return int(p[Head])==0?int(model(p).skin):int(p[Head])-1;}
inline float diameter(const float* p){return model(p).diameter*p[Diameter]*.01f;}
inline float height(const float* p){return model(p).height*p[Height]*.01f;}
inline float pitch(const float* p){
    if(isBell(p)){
        constexpr float ratios[]={1,1.14f,.95f,.90f,1.18f};
        return model(p).open*std::exp2(p[Tune]/12.f)*std::pow(100/p[Diameter],1.52f)*
            std::pow(p[Mass]/100.f,.64f)*ratios[wood(p)]/ratios[model(p).shell];
    }
    const float load[]={1,.91f,1.065f};
    return model(p).open*std::exp2(p[Tune]/12.f)*100/p[Diameter]*std::sqrt(100/p[Mass])*load[skin(p)]/load[model(p).skin];
}
inline int noteForAction(int n){return n>=phraseBase?phraseNote+n-phraseBase:firstNote+n;}
struct Mapping {int cc,field;};
constexpr Mapping factory[]={{10,Pan},{7,Volume}};
inline bool retiredControl(int id){
 if(id<0)return true;
 if(id<slotsId){int f=id%stride,part=slotOf(id);if(part==Campana&&(f==Firm||f==Span||f==Snap))return false;
  for(int old:{Firm,Position,Pressure,Angle,VFirm,VPosition,VPressure,VAngle,Hand,Span,Cup,Snap,Rebound,Slide,SlapDelay,Contact,Release,Delay,FinalGrip,Curve,ReleaseVar,Art,Bleed,Send})if(f==old)return true;}
 if(id==Accent||id==Drift||id==Humanize||id==VelocityCurve||id==Fatigue||id==Room||id==RoomSize)return true;
 return id>=gestureStart&&id<Executions::first;
}
inline int mapTarget(int v){int i=v/128-1;return i>=0&&(i<globalEnd||Gestures::selector(i)||Depths::depth(i))&&!meter(i)&&!retiredControl(i)?i:-1;}
inline int mapped(const float* a,int ch,int cc){
    for(int j=mapStart;j<ccMeter;j++)if(a[j]&&int(a[j])%128==cc)return mapTarget(int(a[j]));
    if(!a[FactoryCC]||ch<0||ch>=slots(a))return -1;
    for(auto m:factory)if(m.cc==cc){
        int i=baseFor(ch)+m.field;
        for(int j=mapStart;j<ccMeter;j++)if(mapTarget(int(a[j]))==i)return -1;
        return i;
    }
    return -1;
}
inline float ccValue(int i,int v){
    if(Gestures::selector(i))return Gestures::fromCC(v);
    auto k=spec(i);
    return clean(i,k.choices?std::floor((k.high+1)*v/128.f):k.low+(k.high-k.low)*v/127.f);
}

