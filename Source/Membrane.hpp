// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
#include "vendor/pulso/common/include/pm/dsp/radial_modes.hpp"
#include "Execution.hpp"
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
    double chartXcm=20,chartYcm=20,maximumForce=0,normalImpulse=0,friction=.35;
    bool left=false,metal=false,contacting=false;
    struct Pad {pm::engines::strike::Contact normal;double area=.2,share=1;};
    Pad contacts[2];int contactCount=2;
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
        if(metal){double w=bellShape(point,j);return (25+190*w*w)*( .25+1.5*area);}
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
            m[j].tune(f0*r,decay,rate,handLoss(j,p));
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
        for(int j=16;j<N;j++)m[j].sensitivity=handLoss(j,p)/rate;
    }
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
    static double bellShape(strikeHand::Location point,int j){
        double r=1-point.y/127.;
        double node=std::sin((.46+j%5*.52)*pi*(.137+.86*r)+j*.56);
        if(j==1)node=.32-.98*r;
        return node*bellMode(point,j);
    }
    void strike(const float* p,const float* a,int art,int velocity,double rate,strikeHand::Aim aim={}){
        auto q=duetoexec::preset(art,isBell(p)?Campana:0);
        if(aim.point.face){q.set(duetoexec::Face,aim.point.face-1);q.set(duetoexec::X,aim.point.x);q.set(duetoexec::Y,aim.point.y);}
        strikeResolved(p,a,q,velocity,rate);
    }
    void strikeResolved(const float* p,const float* a,const duetoexec::Recipe& q,int velocity,double rate,duetoexec::Beater beater={}){
        using namespace duetoexec;
        execution=q;metal=isBell(p);execution.bell=metal;envelopeStart=grip;at=0;aftertouch=0;
        pressPoint={strikeHand::Area(1+int(q[HandFace])),uint8_t(q[HandX]),uint8_t(q[HandY])};
        contact=metal?1-q[HandY]/127.:strikeHand::Disk(pressPoint).radius();
        for(int j=0;j<N;j++)m[j].sensitivity=handLoss(j,p)/rate;
        if(q[Action]){contacting=false;env=0;return;}
        // Bell legacy Diameter is shell length, Height is mouth width. The
        // wall chart wraps X around a drum; Y runs along its actual height.
        chartXcm=(metal?height(p):q[Face]?pi*diameter(p):diameter(p))*2.54;
        chartYcm=(metal?diameter(p):q[Face]?height(p):diameter(p))*2.54;
        strikeHand::Aim aim;aim.point={strikeHand::Area(1+int(q[Face])),uint8_t(q[X]),uint8_t(q[Y])};
        aim.turn=int(q[duetoexec::Angle]*127/75);aim.spread=int(q[Spread]*1.27);strikePoint=aim;
        left=q[Side]?q[Side]==1:(!(count&1))!=bool(a[Lefty]);
        f0=pitch(p);tail=model(p).decay*p[Decay]*.01;
        if(!metal)tail*=skin(p)==Thick?.93:skin(p)==Fibre?1.12:1.;
        tune(p,a,rate);age=0;alive=int(rate*std::clamp(1.7*tail+.6,1.,5.));
        contacting=true;contactAge=0;maximumForce=normalImpulse=0;env=stretch=0;tight=std::exp(-1./(.024*rate));
        double palm=q[Palm]*.01,firm=q[Firmness]*.01,tilt=q[duetoexec::Angle]*pi/180.,v=velocity/127.;
        friction=metal?beater.friction*.01:.45;contactCount=metal?1:2;
        for(auto& row:gradientX)std::fill(std::begin(row),std::end(row),0.);
        for(auto& row:gradientY)std::fill(std::begin(row),std::end(row),0.);
        for(int k=0;k<contactCount;k++){
            auto& pad=contacts[k];auto& c=pad.normal;
            double share=metal?1:k?palm:1-palm;pad.share=share;
            if(metal){
                double hard=std::clamp(p[::Firm]*.01,0.,1.),flex=std::clamp(p[Snap]*.01,0.,1.);
                constexpr double stiffness[]={90000,135000,15000};
                c.mass=beater.mass*.00025;
                c.stiffness=stiffness[skin(p)]*(.35+.65*hard)*std::pow(25/beater.length,3)/(1+4*flex*flex);
                c.damping=2*std::sqrt(c.mass*c.stiffness)*(.55-.38*hard);
                pad.area=.025+.30*p[Span]*.01;c.reset(0,(.2+3.8*v)*std::cos(tilt));
            }else{
                c.mass=.008+.09*share;pad.area=k?.25+.65*palm:.025+.22*q[Spread]*.01;
                c.stiffness=(2500+18000*firm)*(.3+.7*share);
                c.damping=2*std::sqrt(c.mass*c.stiffness)*(.7-.48*firm);
                c.reset(k?-.012*std::sin(tilt)*q[duetoexec::Cup]*.01:0,(.2+3.8*v)*std::cos(tilt));
            }
            auto point=aim.point;if(!metal&&!q[Face])point.y=std::clamp(point.y+(k?int(12*palm):0),0,127);
            auto local=aim;local.point=point;strikeHand::Fingers pads(local,pad.area);
            double r=metal?1-point.y/127.:!q[Face]?strikeHand::Disk(point).radius():.9;
            for(int j=0;j<N;j++){
                double w=0;
                if(metal){
                    auto coupling=[&](strikeHand::Location at){double radius=1-at.y/127.;double dist=j==0?.44+.66*radius:j==1?model(p).edge*(1.29-.32*radius):j==2?.96-.54*radius:1.26/(1+.47*j);return bellShape(at,j)*dist;};
                    double blur=std::exp(-.22*pad.area*j);
                    w=coupling(point)*blur;auto offset=point;offset.x=std::min(127,int(point.x)+1);gradientX[k][j]=(coupling(offset)-coupling(point))*blur;
                    offset=point;offset.y=std::min(127,int(point.y)+1);gradientY[k][j]=(coupling(offset)-coupling(point))*blur;
                }else if(j<16&&!q[Face]){
                    auto coupling=[&](double pos,double phi){return shape(j,pos)*(j==2?std::sin(phi)*.44:j==3?.85+.12*std::cos(2*phi):std::cos(modes[j].m*phi+.14*modes[j].m));};
                    double base=pads.project(coupling),blur=std::exp(-.013*pad.area*modes[j].root*modes[j].root);
                    double fit=j==0?.65:j<3?1.18:j==3?1.02*model(p).edge:.98/std::pow(modes[j].root/3.83,1.2);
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
        ++count;code=gestures::feedback(count,left,int(255*(metal?1-aim.point.y/127.:strikeHand::Disk(aim.point).radius())),Open,velocity);
    }
    void wake(const float* p,const float* a,double rate){
        if(alive)return;
        grip=stretch=0;f0=pitch(p);tail=model(p).decay*p[Decay]*.01;contact=.5;tune(p,a,rate);alive=int(rate*std::max(.55,tail));age=int(rate);
    }
    double tick(const float*,double rate){
        if(!alive)return 0;
        using namespace duetoexec;
        at+=1/rate;grip=execution.pressure(at*1000,envelopeStart);
        double pressure=limit(grip+aftertouch),loss=pressure*std::sqrt(pressure),bend=metal?stretch:stretch+.08*pressure;
        stretch*=tight;double transient=0;
        if(contacting){
            double distance=execution[Speed]*contactAge*127,angle=execution[Direction]*pi/180;
            double dx=distance*std::cos(angle)/chartXcm,dy=distance*std::sin(angle)/chartYcm,x=execution[X]+dx,y=execution[Y]+dy;
            if(x<0||x>127||y<0||y>127||(!metal&&!execution[Face]&&pm::play::Profile::radius(int(x),int(y))>1))contacting=false;
            double load=0,acc=execution[Follow]-(contactAge*1000>=execution[WithdrawAfter]?execution[Withdraw]:0);
            for(int k=0;k<contactCount;k++){
                double force=contacts[k].normal.tick(1/rate,acc,contacting);load+=force;
                for(int j=0;j<N;j++)m[j].y-=std::clamp(projection[k][j]+gradientX[k][j]*dx+gradientY[k][j]*dy,-2.,2.)*force*(8/rate);
            }
            maximumForce=std::max(maximumForce,load);normalImpulse+=load/rate;
            transient=randSigned()*(load*execution[Speed]*friction*.00013+std::abs(load-env)*.00045*modelNoise());
            env=load;stretch=std::max(stretch,std::min(metal?.003:.08,load*(metal?.00001:.0002)));
            contactAge+=1/rate;if(contactAge>=.12){contacting=false;env=0;}
        }
        double x=transient;radiation={transient,0,0,0};
        for(int j=0;j<N;j++){
            auto& mode=m[j];responseModel.rotate(mode.x,mode.y,j,-mode.s);
            double part=mode.tick(loss,metal||j<16?std::min(.35,bend):0);x+=part;
            if(!j)radiation.port+=part;else if(j<16)radiation.body+=part;else radiation.shell+=part;
        }
        motion=std::max(motion*(1-32/rate),std::abs(x));
        if(!--alive){for(auto& q:m)q.x=q.y=0;motion=0;}
        ++age;radiation=radiation.scaled(outputGain);return x*outputGain;
    }
    double modelNoise()const{return metal?.85:1.;}
};
}
