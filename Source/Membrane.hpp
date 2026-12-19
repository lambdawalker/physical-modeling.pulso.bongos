// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
#include "vendor/pulso/common/include/pm/dsp/radial_modes.hpp"
#include "Controls.hpp"
#include <optional>
#include "vendor/pulso/common/include/pm/engines/strike/hand.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/excitation.hpp"
namespace strikeHand = pm::engines::strike::hand;
#include "vendor/pulso/common/include/pm/dsp/variation.hpp"

namespace sound {
using pm::dsp::modes;
constexpr double pi=3.141592653589793;
inline double limit(double v){return std::clamp(v,0.,1.);}
inline double gain(double db){return std::exp(db*.11512925464970229);}
inline double shape(int j,double r){
    double x=std::clamp(r*64.,0.,63.999999);
    auto a=modes[j].shape;int k=int(x);
    return a[k]+(a[k+1]-a[k])*(x-k);
}
// Normalized contact location, footprint, impulse, remaining contact,
// surface noise, membrane drive and edge emphasis.
struct Strike {double r,area,power,hold,noise,tone,bright;};
constexpr Strike techniques[]={
    {.655,.22,1,0,.43,1.34,.90},   // open pads near the edge
    {.32,.63,.78,.76,.24,.83,.33}, // thumb rolls onto the skin
    {.67,.10,.65,.46,.34,.78,.88}, // tip as the thumb comes off
    {.74,.13,1,.80,.68,.89,1.74},   // planted thumb, accented right fingers
    {.065,.78,1,0,.22,1.21,.28},
    {.62,.22,.81,.94,.34,.95,.75},
    {.79,.085,1,0,.75,.96,1.78},
    {.62,.11,.31,.33,.26,.75,.70},
    {.94,.08,.95,.17,.57,.68,1.76},
    {.5,1,0,1,0,0,0},
    {.52,.24,1,.075,.39,1.13,.85},
    {.63,.22,.88,0,.38,1.12,1.02},
    {.77,.13,.93,.98,.71,.62,1.82},
    {.995,.09,.91,.08,.28,.045,1.55},
    {.72,.10,.78,.08,.40,1.04,1.21},
    {.595,.275,.98,0,.39,1.32,.74}
};
// Bell uses distance along the taper, 0 at the closed end and 1 on the lip.
constexpr Strike mallets[]={
    {.89,.20,1,0,.42,1.04,1.08},{.91,.24,.99,.93,.45,.91,.78},
    {.87,.23,1,.45,.40,1,.90},{.51,.25,1,0,.45,1.09,1.18},
    {.19,.25,1,.02,.41,1.15,1.26},{.53,.25,.99,.90,.46,1,.86},
    {.18,.25,1,.87,.36,1.12,.94},{.83,.51,.89,1,.55,.50,.61},
    {.985,.09,1,0,.63,.95,1.68},{.44,.9,0,1,0,0,0},
    {.91,.12,.69,.09,.75,.78,1.26},{.84,.17,.91,0,.38,.96,1.07},
    {.52,.27,1,.44,.45,1,1.1},{.69,.62,.98,.15,.48,.95,.79},
    {.74,.18,.69,.02,.47,.93,1.15},{.38,.24,.95,.03,.40,1.04,1.13}
};
static_assert(std::size(techniques)==strokes&&std::size(mallets)==strokes);
using Mode = pm::dsp::BoundedMembraneMode;
struct Voice {
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    double slideOffset=0;
    strikeHand::Aim strikePoint{};
    strikeHand::Location damper{},pressPoint{};
    void place(strikeHand::Location point,const float* p,double rate){
        damper=point;
        if(!alive||metal)return;
        // Update only the loss weights, including while a previous hit rings.
        for(int j=0;j<16;j++)m[j].sensitivity=handLoss(j,p)/rate;
    }
    double handLoss(int j,const float* p)const{
        double r=modes[j].root/3.831706;
        double near=shape(j,contact);
        auto point=damper.face?damper:pressPoint;
        if(point.face){
            double radial=shape(j,strikeHand::Disk(point).radius());
            double loss=strikeHand::damping(point,j,modes[j].m,radial);
            return (42.+170*loss+6*r)*(.42+.011*p[Span]);
        }
        return (42.+170*near*near+6*r)*(.42+.011*p[Span]);
    }
    static constexpr int N=20;
    Mode m[N];
    struct Impulse {int frame=0;double tap=0,weight[N]{};};
    Impulse contacts[4];
    unsigned rng=1,code=0,count=0;
    int brush=0;
    double phase=0,rubAmp=0;
    int age=0,alive=0,lastArt=0,next=0,nContacts=0,repeat=0;
    double f0=0,tail=0,drift=0,env=0,high=0,bite=0,air=0;
    double from=0,to=0,held=0,at=0,wait=0,length=0,aftertouch=0;
    double curve=0,grip=0,contact=0,stretch=0,tight=0,burst=0,hiPass=0,loPass=0;
    double motion=0;
    bool left=false,metal=false;
    double randSigned(){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return double(rng)/2147483648.-1.;
    }
    void seed(unsigned seed,int d){rng=(seed+7919u*(d+1))*2654435761u|1u;}
    void takeover(float value){
        from=grip;to=.01*value;at=0;wait=0;length=.005;curve=2;
    }
    void tuneBell(const float* p,double rate){
        constexpr double ratios[]={1,1,1,1.29,2.39,2.86,3.03,3.39,3.77,4.23,
                                    4.57,5.36,5.88,6.48,7.10,7.72,8.41,9.07,10.38,11.8};
        auto& d=model(p);
        constexpr double sustain[]={1.,.94,.78,.70,1.16};
        double taper=p[Belly]*.01*d.belly/1.2,unbalance=.00084*p[Split];
        for(int j=0;j<N;j++){
            double r=j==1?d.companion/d.open:j==2?d.body/d.open:ratios[j];
            if(j>0)r*=std::pow(100./p[Height],j%2?.51:.19)*std::pow(taper,j%2?.35:-.34);
            if(j>2)r*=1+unbalance*std::sin(3.7*j)+.00012*(p[Rigidity]-25)*r;
            double decay=tail*sustain[wood(p)]*(.64+.0044*p[Port])/(1.+.115*j);
            double finger=std::sin((1.+j%6)*pi*(.12+.83*contact));
            m[j].tune(f0*r,decay,rate,(65+132*finger*finger)*(.46+.012*p[Cup]));
        }
    }
    void tune(const float* p,const float* a,double rate){
        auto& d=model(p);
        metal=isBell(p);
        if(metal){tuneBell(p,rate);return;}
        double port=.01*p[Port],flare=p[Belly]*.01*d.belly;
        double speed=(331+.6*a[Temperature])/344.2;
        // The first axisymmetric mode, split near-rim pair and a strong
        // second family are fitted. Higher modes follow membrane roots.
        double scale=std::sqrt(6.8/height(p))*speed*1.04/flare;
        double cavity=181*scale*std::sqrt(.16+.88*port)*std::sqrt(7.25/diameter(p));
        double imbalance=.00088*p[Split];
        for(int j=0;j<16;j++){
            double r=modes[j].root/3.831706;
            double hz=f0*r*std::sqrt(1.+p[Rigidity]*.00086*(r*r-1));
            if(j==0)hz=f0*d.body/d.open*(.85+.12*port+.052*scale);
            if(j==2)hz*=1+imbalance;
            if(j==3)hz=d.companion*f0/d.open*(1.+.00082*(p[Rigidity]-25));
            if(j>3)hz*=1+imbalance*.29*std::sin(double(j)*2.7);
            double decay=tail*(j==0?.64*(.65+.43*port):j==1?1.05:j==2?.74:j==3?.90:.64/std::pow(r,1.19));
            m[j].tune(hz,decay,rate,handLoss(j,p));
        }
        m[16].tune(cavity,tail*(.17+.23*port),rate,72);
        m[17].tune(cavity*2.46,tail*.27,rate,81);
        constexpr double materialPitch[]={1,1.16,1.36,.90,.84};
        double shell=717*materialPitch[wood(p)]*7.25/diameter(p)/flare;
        m[18].tune(shell,.092+.009*wood(p),rate,13);
        m[19].tune(shell*2.69,.064,rate,17);
        air=.18+.70*port;
    }
    // A tip or a stick can touch several times. Each contact has a signed
    // projection at its own position and an exact frame in the audio stream.
    // Lateral participation of each campana mode. At a seam both
    // surfaces evaluate the identical endpoint. The rounded strip turns
    // the normal from the side into the front across its full width.
    static double bellMode(strikeHand::Location point,int j){
        double x=point.x/127.;
        auto front=[&](double u){return .8+.28*std::cos((1+j%4)*pi*u+.47*j);};
        auto side=[&](double u){
            return (j%2?-1.:1.)*(.64+.32*std::sin((1+j%3)*pi*u+.68*j));
        };
        if(point.face==strikeHand::head)return front(x);
        if(point.face==strikeHand::shell)return side(x);
        if(!point.x)return side(1);
        if(point.x==127)return front(0);
        return side(1)*std::cos(.5*pi*x)+front(0)*std::sin(.5*pi*x);
    }
    void project(Impulse& hit,const float* p,const Strike& h,int art,double r,double angle,
                 double area,double firm,double power,double side,double rate,
                 const std::optional<strikeHand::Fingers>& pads,double shift){
        double tilt=std::sin(angle);
        double tone=power*h.tone*(1-.23*grip)*(.98-.21*tilt);
        double phi=side*(.39+.41*angle),cup=p[Cup]*.01;
        auto point=strikePoint.point;
        double edge=pads?pm::engines::strike::edgeOverlap(1-r,.06+.17*area):0;
        if(!metal&&point.face&&!pads)phi=strikeHand::tau*(point.x/127.-.5);
        for(int j=0;j<N;j++){
            double weight;
            if(metal){
                double node=std::sin((.46+j%5*.52)*pi*(.137+.86*r)+j*.56);
                if(j==1)node=.32-.98*r;
                double face=point.face?bellMode(point,j):(art==LeftOpen&&j%2)?-1.:1.;
                double dist=j==0?.44+.66*r:j==1?model(p).edge*(1.29-.32*r):
                    j==2?.96-.54*r:1.26*h.bright/(1.+.47*j);
                double hardness=firm+(skin(p)==Thick?.16:skin(p)==Fibre?-.24:0);
                double roll=std::exp(-.22*area*j*(1.52-hardness));
                weight=tone*face*dist*roll*node*(1.-.17*cup);
            }else if(j<16){
                auto& mode=modes[j];
                auto angular=[&](double a){
                    return j==2?std::sin(a)*.44:j==3?.85+.12*std::cos(2*a):
                        std::cos(mode.m*a+.14*mode.m);
                };
                // A wider fingertip averages over positive and negative lobes.
                double roll=std::exp(-.014*area*mode.root*mode.root*(1.34-.64*firm));
                double dist=j==0?(.43+.51*cup):j<3?1.18:
                    j==3?1.02*model(p).edge*h.bright:
                    (.44+firm)*h.bright*.98/std::pow(mode.root/3.83,1.2);
                if(art==Martillo&&j==3)dist*=1.38;
                if(pads){
                    double contactWeight=pads->project([&](double pos,double azimuth){
                        return shape(j,pos+shift)*angular(azimuth);
                    });
                    weight=tone*contactWeight*roll*dist;
                }else weight=tone*shape(j,r)*angular(phi)*roll*dist;
            }else if(j<18){
                weight=tone*air*(.29+.58*cup)*(1-.87*r)*(j==16?.76:.25);
            }else{
                constexpr double color[]={1,1.13,1.34,.85,.68};
                weight=power*color[wood(p)]*(j==18?1:.53)*(art==ShellTap?1.28:art==Rim?.83:.073*r);
                if(point.face==strikeHand::shell||point.face==strikeHand::rim)
                    weight*=strikeHand::wallMode(point,j-18);
                weight+=edge*power*(j==18?.34:.24);
            }
            double guard=(!metal&&(art==Press||brush)&&j<16)?1.31:1.054;
            double band=limit((rate*.485-m[j].hz*guard)/(.10*rate));
            hit.weight[j]=weight*band;
        }
    }
    void strike(const float* p,const float* a,int art,int velocity,double rate,strikeHand::Aim aim={}){
        auto point=aim.point;
        strikePoint=art==Choke?strikeHand::Aim{}:aim;
        ++count;
        const int action=art;
        const bool gesture=Gestures::direct(action);
        pressPoint={};
        if(art==Choke){
            for(auto& q:m)q.loss=std::min(q.loss,std::exp(-870/rate));
            brush=nContacts=next=0;env=0;alive=std::min(alive,int(rate*.024));lastArt=Choke;
            code=gestures::feedback(count,false,0,Choke,velocity);return;
        }
        metal=isBell(p);
        constexpr int source[]={Open,Bass,Thumb,Tip,OpenSlap,Press,Tip,Thumb};
        if(gesture)art=source[action-gestures::flat];
        if(!metal&&point.face){
            if(point.face==strikeHand::shell)art=ShellTap;
            else if(point.face==strikeHand::rim)art=Rim;
            else if(art==ShellTap||art==Rim)art=Open;
        }
        auto h=metal?mallets[art]:techniques[art];
        if(gesture){
            auto hand=techniques[source[action-gestures::flat]];
            // The heel has a wider patch than a thumb. A rubbing finger
            // uses a small, quiet contact followed by stick-slip impulses.
            if(action==gestures::heel)hand={0,.71,.86,0,.19,.91,.42};
            if(action==gestures::rub)hand={0,.07,.74,0,.17,.53,1.12};
            h=gestures::contact(hand,h,techniques[Open].r,art==Rim||art==ShellTap);
        }
        bool slap=gesture?action==gestures::slap:metal?art==Rim||art==ShellTap:art==Martillo||art==OpenSlap||art==MutedSlap;
        if(age>rate*.4||!alive)repeat=0;
        bool weak=art==Thumb||art==Tip||art==LeftOpen||art==Touch;
        left=p[Hand]?p[Hand]==1:gesture?(!(count&1))!=bool(a[Lefty]):
            metal?bool(a[Lefty]):(weak||(!slap&&art==Open&&!(count&1)))!=bool(a[Lefty]);
        drift=drift*.65+randSigned()*.35;
        repeat=std::min(26,repeat+1);
        double fatigue=std::min(1.,(repeat-1)/17.);
        double v=velocity/127.,side=left?-1:1;
        auto vary=[&](int field,int depth){
            const auto& k=fields[field];
            return pm::dsp::varied(p[field],k.low,k.high,p[depth],randSigned());
        };
        // Apply level to the impulse mix, keeping membrane stretch independent of fader gain.
        const double level=gain(vary(Volume,VVolume)-p[Volume]);
        double force=std::pow(v,.38+.013*a[VelocityCurve])*(1+side*a[Accent]*.0025)
                    *(1-fatigue*a[Fatigue]*.004);
        double r=std::clamp(h.r+(vary(Position,VPosition)-50)*.0085
                   +.002*a[Drift]*drift+.00042*side*a[Accent],.018,.989);
        if(point.face)r=metal?1.-point.y/127.:point.face==strikeHand::head?
            .987*strikeHand::Disk(point).radius():.875+.108*point.y/127.;
        if(action==gestures::press){
            // Reapply the user's pressure envelope to the ringing head.
            // Do not excite the air, shell or a neighboring drum.
            pressPoint=point.face==strikeHand::head?point:strikeHand::Location{};
            contact=r;
            if(alive)for(int j=0;j<16;j++)m[j].sensitivity=handLoss(j,p)/rate;
            held=at=0;
            grip=from=.01*p[Pressure];to=.01*p[FinalGrip];
            wait=.001*p[Delay];length=.001*p[Release];curve=p[Curve];
            code=gestures::feedback(count,left,int(r*255),action,velocity);
            return;
        }
        double angle=std::clamp(vary(Angle,VAngle)*pi/180.,0.,1.48);
        double firm=limit(.01*vary(Firm,VFirm)+.29*(v-.6));
        double area=h.area*(.35+.013*p[Span])*(1.13-.49*std::sin(angle));
        double snap=.01*p[Snap];
        // The editor displays tuning in Hz. The +/-12 st limits are half and twice the reference.
        const double nominal=pitch(p),reference=nominal*std::exp2(-p[Tune]/12.);
        f0=pm::dsp::varied(nominal,.5*reference,2*reference,p[VTune],randSigned());
        tail=model(p).decay*.01*vary(Decay,VDecay);
        if(!metal)tail*=skin(p)==Thick?.93:skin(p)==Fibre?1.12:1.;
        contact=p[Contact]*.01;
        tune(p,a,rate);
        grip=from=.01*vary(Pressure,VPressure);
        held=h.hold;to=p[FinalGrip]*.01;
        wait=.001*p[Delay];length=.001*vary(Release,ReleaseVar);
        curve=p[Curve];at=0;
        stretch=(metal?.0018:.004+.026*v*v)*force/(.7+area);
        tight=std::exp(-1./((metal?.008:.016)*rate));
        age=0;alive=int(rate*std::clamp(1.5*tail+.47,.68,4.));lastArt=art;
        double brightness=(.31+.9*firm)*(.59+.7*v)*(.8+.45*std::sin(angle));
        if(metal)brightness*=skin(p)==Thick?1.25:skin(p)==Fibre?.52:1.;
        if(metal&&point.face){
            double x=point.x/127.;
            double fold=point.face==strikeHand::rim?4*x*(1-x):0;
            double lip=pm::engines::strike::edgeOverlap(1-r,.06+.17*area);
            brightness*=.86+.32*fold+.46*lip;
        }
        high=1-std::exp(-2*pi*std::min(rate*.42,1950+brightness*6550)/rate);
        bite=1-std::exp(-2*pi*(slap?1830:745)/rate);
        double noise=h.noise*model(p).tap*(.34+brightness)*(slap?.68+.64*snap:1);
        burst=std::exp(-1./(rate*(metal&&art==Press?.014:.0029+(slap?.002:.0009)+.0021*area)));
        if(!metal&&(art==Open||art==LeftOpen||art==Flam)){
            burst=std::exp(-1./(rate*(.0064+.0022*area)));
            noise*=1.53;
        }
        // Reuse one footprint across the delayed contacts of a roll or flam.
        // A stick on the bell and classic strokes need no finger projection.
        std::optional<strikeHand::Fingers> pads;
        if(!metal&&point.face==strikeHand::head)pads.emplace(aim,area);
        slideOffset=0;
        brush=action==gestures::rub?int(rate*(.28-.0015*p[Slide])):0;
        next=0;nContacts=art==Roll?4:2;
        for(int i=0;i<nContacts;i++){
            auto& k=contacts[i];
            double power=force*h.power*level;
            double pos=r,hand=side;
            if(art==Roll){
                pos=limit(r+(i-1.5)*.062);
                k.frame=int(rate*.001*i*(65-.49*p[Slide]));
                power*=.78+.09*i;
            }else if(!i){
                k.frame=0;
                if(slap)power*=.67;
            }else{
                double gap=art==Flam?18+21*(1.-p[Rebound]*.01):slap?
                    p[SlapDelay]*(1.23-.4*v):7+.21*p[Rebound];
                k.frame=std::max(1,int(rate*.001*gap));
                power*=art==Flam?1.08:slap?.42+.52*snap:p[Rebound]*.0026;
                pos=limit(r+(slap?-.123:.06));
                if(art==Flam)hand=-hand;
            }
            k.tap=noise*power;
            project(k,p,h,art,pos,angle,area,firm,power,hand,rate,pads,pos-r);
        }
        rubAmp=contacts[0].tap;
        code=gestures::feedback(count,left,int(r*255),gesture?action:art,velocity);
    }
    void wake(const float* p,const float* a,double rate){
        if(alive)return;
        held=grip=length=stretch=0;lastArt=Open;f0=pitch(p);tail=model(p).decay*p[Decay]*.01;
        contact=.01*p[Contact];tune(p,a,rate);alive=int(rate*std::max(.55,tail));age=int(rate);
    }
    double tick(const float* p,double rate){
        if(!alive)return 0;
        if(next<nContacts&&contacts[next].frame==age){
            auto& k=contacts[next++];
            for(int j=0;j<N;j++)m[j].y-=k.weight[j];
            env+=k.tap;
        }
        at+=1./rate;
        if(at>=wait&&length>0){
            double u=limit((at-wait)/length);
            if(curve==1)u=1-(1-u)*(1-u)*(1-u);
            if(curve==2)u=u*u*(3-2*u);
            grip=from+(to-from)*u;
            if(u>=1)length=0;
        }
        double slide=std::clamp(p[Slide]+slideOffset,0.,100.);
        double t=age/rate;
        double clamp=held;
        if(!metal&&(lastArt==Thumb||lastArt==Tip||lastArt==Touch))clamp*=std::max(0.,1-t*7);
        double pressure=limit(grip+clamp+aftertouch);
        double loss=pressure*std::sqrt(pressure);
        double bend=stretch;
        if(!metal){
            bend+=.04*grip;
            if(lastArt==Press)bend+=(.105+.0017*slide)*std::min(1.,t*(4+.08*slide));
        }
        stretch*=tight;
        if(brush>0)bend+=gestures::friction(brush,phase,rate,slide,rubAmp,m[1].y,env);
        double transient=0;
        if(env>.000001){
            double white=randSigned();
            loPass+=high*(white-loPass);hiPass+=bite*(loPass-hiPass);
            transient=(loPass-hiPass)*env;env*=burst;
            if(metal&&lastArt==Press)
                transient*=.74+.26*std::sin(t*(430+19*p[Slide]));
        }
        double x=transient;
        radiation={transient,0,0,0};
        for(int j=0;j<N;j++){
            auto& mode=m[j];
            responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double part=mode.tick(loss,j<16?bend:0.);
            x+=part;
            if(!j)radiation.port+=part;
            else if(j<16)radiation.body+=part;
            else radiation.shell+=part;
        }
        motion=std::max(motion*(1.-32/rate),std::abs(x));
        if(!--alive){for(auto& q:m)q.x=q.y=0;motion=env=0;}
        ++age;
        return x;
    }
};
}
