// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
#include "vendor/pulso/common/include/pm/dsp/radial_modes.hpp"
#include "Execution.hpp"
#include "Hembra.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/contact.hpp"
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
using Mode = pm::dsp::BoundedMembraneMode;
struct Partial {
    double hz,t60,soft,hard;
};
struct BongoResponse {
    Partial modes[10];
    double noiseSoft,noiseHard;
    double level[10];
    const HembraResponse* hembra=nullptr;
    double velocityGain(int velocity)const{
        const double position=(std::clamp(velocity,1,127)-1)/14.;
        const int lower=std::min(8,int(position));
        return gain(std::lerp(level[lower],level[lower+1],position-lower));
    }
};
// Dry open tones. Each pair is stored Macho first, then Hembra.
// Frequencies and T60 are in Hz and seconds. Soft and hard are relative
// drive coefficients for the Macho. The Hembra has its own measured
// membrane response and retains these gains for air, shell and rim noise.
inline constexpr BongoResponse cubaResponse[][2]={
    { // Set 1
    {{{371,.385,0.0649,0.0779},{843,.134,0.356,0.349},{814,.27,0.241,0.392},
      {1236,.205,0.301,0.111},{1318,.235,0.153,0.0445},{828,.085,0.506,0.491},
      {721,.31,0.0288,0.0374},{1786,.23,0.0424,0.0697},{1651,.155,0.118,0.193},
      {506,.265,0.053,0.0635}},
     0.283,0.433,{35.19,34.02,33.88,33.67,35.00,38.23,39.50,39.39,42.23,43.26}},
    {{}, 0.381,3.58,{39.53,34.06,34.07,32.97,33.18,32.29,30.97,29.57,27.98,27.44}, &hembraResponse[0]},
    },{ // Set 2
    {{{371,.355,0.0512,0.0776},{851,.082,0.044,0.044},{886,.185,0.11,0.11},
      {1275,.22,0.17,0.0802},{1360,.24,0.349,0.0235},{861,.061,1.84,1.79},
      {760,.285,0.055,0.0831},{1850,.235,0.0366,0.0366},{1651,.19,0.239,0.149},
      {852,.32,0.354,0.394}},
     1.33,1.19,{43.43,37.39,38.42,38.11,38.45,39.25,40.21,40.73,40.05,41.85}},
    {{}, 0.809,2.96,{34.35,32.14,31.10,30.56,30.38,30.86,28.91,28.08,26.10,25.71}, &hembraResponse[1]},
    }
};
inline const BongoResponse* responseFor(int profile){
    const int pair=profile%pairCount,part=profile/pairCount;
    if(pair==solDeCuba)return &cubaResponse[0][part];
    if(pair==solDeCuba2)return &cubaResponse[1][part];
    return nullptr;
}

// Surface texture follows the force change during compression and rebound.
// The difference between adjacent low-pass stages rejects DC and limits hiss.
struct SkinNoise {
    double level=0,fast=0,slow=0,attackDecay=0,skinDecay=0,pole=0;
    double stage1=0,stage2=0,stage3=0;
    void start(double rate,double gain,double attack=.002,double cutoff=2430){
        level=.001*gain*std::sqrt(rate/48000.);
        attackDecay=std::exp(-1/(attack*rate));
        skinDecay=std::exp(-1/(.036*rate));
        pole=1-std::exp(-2*pi*cutoff/rate);
        fast=slow=stage1=stage2=stage3=0;
    }
    double tick(double noise,double change,double slide){
        fast=std::max(fast*attackDecay,change);
        slow=std::max(slow*skinDecay,change);
        stage1+=pole*(noise-stage1);
        stage2+=pole*(stage1-stage2);
        stage3+=pole*(stage2-stage3);
        return (stage2-stage3)*(fast+.095*slow+.005*slide)*level;
    }
};
struct Voice {
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    strikeHand::Aim strikePoint{};
    strikeHand::Location damper{},pressPoint{};
    static constexpr int N=20;
    Mode m[N];
    duetoexec::Recipe execution;
    unsigned rng=1,code=0,count=0;
    int age=0,alive=0;
    double f0=0,tail=0,air=0,motion=0,grip=0,contact=.5,at=0,aftertouch=0;
    double envelopeStart=0,contactAge=0,outputGain=1,env=0,stretch=0,tight=0;
    const BongoResponse* reference=nullptr;
    const HembraResponse* hembra=nullptr;
    double drive[N]{},shift[16]{};
    SkinNoise texture;
    double screening=0;
    double chartXcm=20,chartYcm=20,maximumForce=0,normalImpulse=0,friction=.35;
    bool left=false,contacting=false;
    struct Pad {pm::engines::strike::Contact normal;double area=.2,share=1;};
    Pad contacts[2];
    double projection[2][N]{},gradientX[2][N]{},gradientY[2][N]{};
    double randSigned(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return double(rng)/2147483648.-1.;}
    void seed(unsigned seed,int d){rng=(seed+7919u*(d+1))*2654435761u|1u;}
    void takeover(float value){
        using namespace duetoexec;envelopeStart=grip;at=0;
        execution.set(Grip,value);execution.set(CloseOn,1);execution.set(CloseDelay,0);execution.set(CloseTime,5);execution.set(ReleaseOn,0);
    }
    double handLoss(int j,const float*)const{
        using namespace duetoexec;
        auto point=damper.face?damper:pressPoint;
        double area=execution[HandArea]*.01;
        if(j>=18)return point.face==strikeHand::shell||point.face==strikeHand::rim?(22+140*std::pow(strikeHand::wallMode(point,j-18),2))*area:8;
        if(j>=16)return 32+50*area;
        if(point.face!=strikeHand::head)return 8;
        double radial=shape(j,strikeHand::Disk(point).radius());
        double loss=strikeHand::damping(point,j,modes[j].m,radial);
        return (28+130*loss+6*modes[j].root/3.831706)*(.3+1.3*area);
    }
    void place(strikeHand::Location point,const float* p,double rate){
        damper=point;if(!alive)return;
        for(int j=0;j<N;j++)m[j].sensitivity=handLoss(j,p)/rate;
    }
    void tune(const float* p,const float* a,double rate){
        auto& d=model(p);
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
            if(hembra||(reference&&j<int(std::size(reference->modes)))){
                const double frequency=hembra?hembra->modes[j].hz:reference->modes[j].hz;
                const double t60=hembra?hembra->modes[j].t60:reference->modes[j].t60;
                hz=frequency*f0/d.open;
                if(j==2)hz*=1.+imbalance-.00088*12;
                if(j>=3)hz*=1.+.00082*(p[Rigidity]-25);
                decay=t60*tail/d.decay;
                if(hembra==&hembraResponse[0])decay*=1.04;
                if(reference==&cubaResponse[1][0])decay*=1.045;
            }
            m[j].tune(hz,decay,rate,handLoss(j,p));
        }
        m[16].tune(cavity,tail*(.17+.23*port),rate,72);
        m[17].tune(cavity*2.46,tail*.27,rate,81);
        constexpr double materialPitch[]={1,1.16,1.36,.90,.84};
        double shell=717*materialPitch[wood(p)]*7.25/diameter(p)/flare;
        m[18].tune(shell,.092+.009*wood(p),rate,13);
        m[19].tune(shell*2.69,.064,rate,17);
        air=.18+.70*port;
        for(int j=16;j<N;j++)m[j].sensitivity=handLoss(j,p)/rate;
    }
    void selectResponse(int profile){
        reference=responseFor(profile);
        hembra=reference?reference->hembra:nullptr;
    }
    void strike(const float* p,const float* a,int art,int velocity,double rate,strikeHand::Aim aim={}){
        auto q=duetoexec::preset(art);
        if(aim.point.face){q.set(duetoexec::Face,aim.point.face-1);q.set(duetoexec::X,aim.point.x);q.set(duetoexec::Y,aim.point.y);}
        strikeResolved(p,a,q,velocity,rate);
    }
    void strikeResolved(const float* p,const float* a,const duetoexec::Recipe& q,int velocity,double rate){
        using namespace duetoexec;
        execution=q;envelopeStart=grip;at=0;aftertouch=0;
        pressPoint={strikeHand::Area(1+int(q[HandFace])),uint8_t(q[HandX]),uint8_t(q[HandY])};
        contact=strikeHand::Disk(pressPoint).radius();
        for(int j=0;j<N;j++)m[j].sensitivity=handLoss(j,p)/rate;
        if(q[Action]){contacting=false;env=0;return;}
        // The wall chart wraps X around the drum circumference. Y follows height.
        chartXcm=(q[Face]?pi*diameter(p):diameter(p))*2.54;
        chartYcm=(q[Face]?height(p):diameter(p))*2.54;
        strikeHand::Aim aim;aim.point={strikeHand::Area(1+int(q[Face])),uint8_t(q[X]),uint8_t(q[Y])};
        aim.turn=int(q[duetoexec::Angle]*127/75);aim.spread=int(q[Spread]*1.27);strikePoint=aim;
        left=q[Side]?q[Side]==1:(!(count&1))!=bool(a[Lefty]);
        const int profile=int(p[Profile]);
        selectResponse(profile);
        screening=0;
        if(reference){
            const double strength=limit(velocity/127.),level=reference->velocityGain(velocity);
            std::fill(drive+16,drive+N,.04*level);
            if(hembra&&!q[Face]){
                texture.start(rate,hembra->excite(velocity,drive,shift),.002,2065);
                // A finite pad loads the fast modes later than the body.
                // Rotate the two drive components together to preserve their
                // energy. The wider Set 2 patch also responds to lateral aim.
                const double lateral=std::clamp((q[X]-64.)/5.,-1.,1.);
                const double lag=-.45+(hembra==&hembraResponse[1]?.35*lateral:0.);
                for(int j=0;j<16;j++){
                    double phase=lag*(hembra->modes[j].hz/700.-.65);
                    double cs=std::cos(phase),sn=std::sin(phase);
                    double v=drive[j],x=shift[j];
                    drive[j]=v*cs-x*sn;
                    shift[j]=v*sn+x*cs;
                }
            }else{
                std::fill_n(drive,16,.22*level);
                if(!hembra){
                    for(std::size_t j=0;j<std::size(reference->modes);++j){
                        const auto& partial=reference->modes[j];
                        drive[j]=level*std::lerp(partial.soft,partial.hard,strength);
                    }
                }
                const bool head=!hembra&&!q[Face];
                const double snap=reference==&cubaResponse[0][0]?.005:.00143;
                texture.start(rate,level*std::lerp(reference->noiseSoft,reference->noiseHard,strength),
                              head?snap:.002,head?1944:2430);
                if(head){
                    screening=std::clamp(.12+.002*(q[Palm]-20.),0.,.30);
                    for(int j=3;j<16;j++)drive[j]*=1.12;
                }
            }
        }
        f0=pitch(p);tail=model(p).decay*p[Decay]*.01;
        tail*=skin(p)==Thick?.93:skin(p)==Fibre?1.12:1.;
        tune(p,a,rate);age=0;alive=int(rate*std::clamp(1.7*tail+.6,1.,5.));
        contacting=true;contactAge=0;maximumForce=normalImpulse=0;env=stretch=0;tight=std::exp(-1./(.024*rate));
        double palm=q[Palm]*.01,firm=q[Firmness]*.01,tilt=q[duetoexec::Angle]*pi/180.,v=velocity/127.;
        friction=.45;
        for(auto& row:gradientX)std::fill(std::begin(row),std::end(row),0.);
        for(auto& row:gradientY)std::fill(std::begin(row),std::end(row),0.);
        for(int k=0;k<2;k++){
            auto& pad=contacts[k];auto& c=pad.normal;
            double share=k?palm:1-palm;pad.share=share;
                c.mass=.008+.09*share;pad.area=k?.25+.65*palm:.025+.22*q[Spread]*.01;
                c.stiffness=(2500+18000*firm)*(.3+.7*share);
                c.damping=2*std::sqrt(c.mass*c.stiffness)*(.7-.48*firm);
                c.reset(k?-.012*std::sin(tilt)*q[duetoexec::Cup]*.01:0,(.2+3.8*v)*std::cos(tilt));
            auto point=aim.point;if(!q[Face])point.y=std::clamp(point.y+(k?int(12*palm):0),0,127);
            auto local=aim;local.point=point;strikeHand::Fingers pads(local,pad.area);
            double r=!q[Face]?strikeHand::Disk(point).radius():.9;
            for(int j=0;j<N;j++){
                double w=0;
                if(j<16&&!q[Face]){
                    auto coupling=[&](double pos,double phi){
                        if(hembra){
                            // The broad fingertip patch shares a radial component
                            // across the measured partials. Retain angular nodes.
                            const double angle=j==2?std::sin(phi):std::cos(modes[j].m*phi);
                            return std::lerp(shape(j,pos)*angle,shape(1,pos),.56);
                        }
                        double angular=std::cos(modes[j].m*phi+.14*modes[j].m);
                        if(j==2)angular=std::sin(phi)*.44;
                        if(j==3)angular=.85+.12*std::cos(2*phi);
                        // The short Macho attack lobe faces the playing edge.
                        // Align it with the open stroke so normal finger scatter
                        // does not consistently boost hits away from that point.
                        if(reference&&profile<pairCount&&j==5)angular=.68*std::cos(3*(phi-.065));
                        return shape(j,pos)*angular;
                    };
                    const double base=pads.project(coupling);
                    const double blur=hembra?std::exp(-.08*pad.area*(j+1))
                                            :std::exp(-.013*pad.area*modes[j].root*modes[j].root);
                    const double fit=hembra?1.:j==0?.65:j<3?1.18:j==3?1.02*model(p).edge:.98/std::pow(modes[j].root/3.83,1.2);
                    auto shifted=local;shifted.point.x=std::min(127,int(point.x)+1);strikeHand::Fingers px(shifted,pad.area);
                    shifted=local;shifted.point.y=std::min(127,int(point.y)+1);strikeHand::Fingers py(shifted,pad.area);
                    gradientX[k][j]=share*(px.project(coupling)-base)*blur*fit;gradientY[k][j]=share*(py.project(coupling)-base)*blur*fit;
                    w=base*blur*fit;
                }else if(j==16&&!q[Face])w=air*(1-.8*r)*(.2+.6*q[duetoexec::Cup]*.01);
                else if(j==17&&!q[Face])w=.3*air*(1-.8*r);
                else if(j>=18){double edge=pm::engines::strike::edgeOverlap(1-r,.05+.15*pad.area);w=(q[Face]?1:.04*r+edge*.3)*(j==18?1:.48)*strikeHand::wallMode(point,j-18);}
                projection[k][j]=share*w*limit((rate*.485-m[j].hz)/(.10*rate));
            }
        }
        ++count;code=gestures::feedback(count,left,int(255*strikeHand::Disk(aim.point).radius()),Open,velocity);
    }
    void wake(const float* p,const float* a,double rate){
        if(alive)return;
        const int profile=int(p[Profile]);
        selectResponse(profile);
        grip=stretch=0;f0=pitch(p);tail=model(p).decay*p[Decay]*.01;contact=.5;tune(p,a,rate);alive=int(rate*std::max(.55,tail));age=int(rate);
    }
    double tick(const float*,double rate){
        if(!alive)return 0;
        using namespace duetoexec;
        at+=1/rate;grip=execution.pressure(at*1000,envelopeStart);
        double pressure=limit(grip+aftertouch),loss=pressure*std::sqrt(pressure),bend=(reference?.16:1.)*stretch+.08*pressure;
        stretch*=tight;double transient=0;
        if(contacting){
            double distance=execution[Speed]*contactAge*127,angle=execution[Direction]*pi/180;
            double dx=distance*std::cos(angle)/chartXcm,dy=distance*std::sin(angle)/chartYcm,x=execution[X]+dx,y=execution[Y]+dy;
            if(x<0||x>127||y<0||y>127||(!execution[Face]&&pm::play::Profile::radius(int(x),int(y))>1))contacting=false;
            double load=0,acc=execution[Follow]-(contactAge*1000>=execution[WithdrawAfter]?execution[Withdraw]:0);
            for(int k=0;k<2;k++){
                double force=contacts[k].normal.tick(1/rate,acc,contacting);load+=force;
                if(force==0)continue;
                for(int j=0;j<N;j++){
                    const double weight=projection[k][j]+gradientX[k][j]*dx+gradientY[k][j]*dy;
                    const double impulse=std::clamp(weight,-2.,2.)*force*(8/rate);
                    m[j].y-=impulse*(reference?drive[j]:1.);
                    if(hembra&&!execution[Face]&&j<16)m[j].x-=impulse*shift[j];
                }
            }
            maximumForce=std::max(maximumForce,load);normalImpulse+=load/rate;
            const double change=std::abs(load-env),slide=load*execution[Speed]*friction;
            transient=reference?texture.tick(randSigned(),change,slide):randSigned()*(slide*.00013+change*.00045);
            env=load;stretch=std::max(stretch,std::min(.08,load*.0002));
            contactAge+=1/rate;if(contactAge>=.12){contacting=false;env=0;}
        }

        double x=transient;radiation={transient,0,0,0};
        for(int j=0;j<N;j++){
            auto& mode=m[j];responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double part=mode.tick(loss,j<16?std::min(.35,bend):0);
            // Velocity pickup suppresses quasi-static displacement under the hand.
            if(reference&&j<16)part=-mode.y;
            x+=part;
            if(!j)radiation.port+=part;else if(j<16)radiation.body+=part;else radiation.shell+=part;
        }
        // Use strike age so moving the grip cannot replay the attack.
        if(screening&&age<.008*rate){
            double u=limit((age/rate-.001)/.007);
            double gain=1-screening*(1-u*u*(3-2*u));
            x*=gain;radiation=radiation.scaled(gain);
        }
        motion=std::max(motion*(1-32/rate),std::abs(x));
        if(!--alive){for(auto& q:m)q.x=q.y=0;motion=0;}
        ++age;
        radiation=radiation.scaled(outputGain);return x*outputGain;
    }
};
}
