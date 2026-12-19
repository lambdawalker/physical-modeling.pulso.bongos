// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <bitset>
#include "Patterns.hpp"
#include "Membrane.hpp"

#include "vendor/pulso/common/include/pm/dsp/room.hpp"
#include "vendor/pulso/common/include/pm/audio/event_queue.hpp"
struct Engine {
    pm::dsp::studio::Rack<maxSlots> studio{.82,.79,1.02};
    pm::audio::EventQueue<strikeHand::Touch,64> auditions;
    strikeHand::Aim aims[16]{};
    // Strike coordinates follow the note channel. A resting hand belongs
    // to a physical drum, like its existing live pressure controller.
    void place(int d,strikeHand::Location p,double rate){
        if(d>=0&&d<slots(a)&&d!=Campana)voices[d].place(p,a+baseFor(d),rate);
    }
    bool spatialCC(int ch,int cc,int v,double rate){
        auto& aim=aims[ch];
        if(cc==121){displacement.receive(book().mode(),ch,cc,v);aim={};place(ch,{},rate);return true;}
        displacement.receive(book().mode(),ch,cc,v);
        if(!a[FactoryCC])return false;
        if(cc==20){aim.point={};if(ch<maxSlots){a[aimId(ch,2)]=0;changes.set(aimId(ch,2));}return false;}
        if(cc>=102&&cc<=104){aim.position(cc-102,v);return true;}
        if(cc==108){aim.turn=v;return true;}
        if(cc==109){aim.spread=v;return true;}
        if((cc==106||cc==107)&&ch<slots(a)){
            auto point=voices[ch].damper;
            point.face=strikeHand::head;
            if(cc==106)point.x=v;else point.y=v;
            place(ch,point,rate);return true;
        }
        return false;
    }
    pm::play::Controls displacement;
    pm::play::Book book()const{return Executions::book(a,slots(a));}
    float a[total]{};
    pm::dsp::Performance human[maxSlots];
    std::bitset<total> changes;
    sound::Voice voices[maxSlots];
    pm::dsp::Room space;
    double phase=0,groove=0;
    bool hostPhrase=false;
    int previousClock=0;
    float phraseVelocity=1;
    double lastRate=0;
    struct Channel {double l,r,send,gain,bleed;};
    Channel mix[maxSlots]{};
    double master=0,room=0,bridgeSin=0,bridgeCos=1;
    int nextStep[maxSlots]{};
    double due[maxSlots]{};
    Step next[maxSlots]{};
    Engine(){
        for(int i=0;i<total;i++)a[i]=spec(i).start;
        activate();
    }
    void stopPhrase(){a[phraseMeter]=0;hostPhrase=false;groove=0;a[stepMeter]=0;}
    void resetVoice(int b){
        human[b].seed(unsigned(a[Seed]),b);
        studio.reset(b);
        voices[b]=sound::Voice{};voices[b].seed(unsigned(a[Seed]),b);
    }
    void activate(){
        studio.clear();
        displacement.reset();
        for(auto& aim:aims)aim={};
        for(int b=0;b<maxSlots;b++)resetVoice(b);
        space={};phase=0;lastRate=0;previousClock=0;
        stopPhrase();a[Peak]=a[ccMeter]=a[playedMeter]=0;
    }
    float getParameterValue(int i)const{
        if(i<slotsId&&i%stride==Hit)return float(voices[slotOf(i)].code);
        if(i<slotsId&&i%stride==Energy)return float(std::min(1.,voices[slotOf(i)].motion));
        if(i>=total)return 0;
        if(i>=gestureStart)return a[i];
        if(i==playedMeter)return a[playedMeter];
        if(i>=handMeter){
            auto& hit=voices[i-handMeter].strikePoint;
            return float(hit.turn+128*hit.spread);
        }
        if(i>=restMeter)return float(voices[i-restMeter].damper.pack());
        if(i>=pointMeter)return float(voices[i-pointMeter].strikePoint.point.pack());
        return a[i];
    }
    void setParameterValue(int i,float value){
        if(i<0||i>=total||meter(i))return;
        float v=clean(i,value);
        if(v==a[i])return;
        if(i<slotsId&&i%stride==Pressure)voices[slotOf(i)].takeover(v);
        if(i==FactoryCC&&!v){
            for(auto& aim:aims)aim={};
            for(int b=0;b<maxSlots;b++)place(b,{},lastRate?lastRate:48000.);
        }
        if(i==Seed)for(int b=0;b<maxSlots;b++)voices[b].seed(unsigned(v),b);
        a[i]=v;
    }
    void route(double rate){
        studio.begin(rate);
        space.setup(rate,int(a[RoomSize]));
        master=sound::gain(a[Master])*.39;
        room=a[Room]*.006;
        double speed=double(studio.options.linked())*a[Coupling]*1.42/rate;
        bridgeSin=std::sin(speed);bridgeCos=std::cos(speed);
        bool solo=false;
        for(int d=0;d<slots(a);d++)solo|=bool(a[baseFor(d)+Solo]);
        for(int d=0;d<slots(a);d++){
            auto p=a+baseFor(d);
            auto& q=mix[d];
            double pan=std::clamp(p[Pan]*a[Width]*.0001*(a[Lefty]&&d!=Campana?-1.:1.),-1.,1.);
            q.l=std::sqrt(.5-.5*pan);q.r=std::sqrt(.5+.5*pan);
            double axis=std::cos(p[Axis]*sound::pi/180);
            double distance=p[Distance];
            q.gain=(p[Muted]||(solo&&!p[Solo]))?0:sound::gain(p[Volume])*(studio.physical(d)?1:(.68+.32*axis)*41/(distance+20));
            voices[d].responseModel.update(studio.options,d,rate);
            studio.prepare(d,int(p[Mic])+1,distance,p[Axis]);
            if(!studio.field.input[d].scene.half.x)radiate(d,p,{});
            q.send=.01*p[Send];q.bleed=.0025*p[Bleed];
        }
    }
    void radiate(int b,const float* p,strikeHand::Aim aim){
        auto q=aim.point;
        double x=q.face?q.x/127.:.5,y=q.face?q.y/127.:.5-.5*p[Position]*.01;
        if(b==Campana){
            studio.emit(b,pm::acoustic::bell({height(p)*1.27,diameter(p)*1.27,height(p)*.68},q.face,x,y));
            return;
        }
        studio.emit(b,pm::acoustic::drum(diameter(p)*1.27,height(p)*2.54,q.face,x,y));
    }
    void hit(int b,int art,int velocity,double rate,strikeHand::Aim aim={},const pm::play::Profile* execution=nullptr){
        if(b<0||b>=slots(a)||!velocity)return;
        if(art>=strokes&&(!Gestures::drum(b)||!Gestures::direct(art)))return;
        // Sample transient controls on a private copy. Host automation,
        // the player's aim and the other hand stay at their nominal values.
        auto& rng=human[b];
        float patch[stride];std::copy_n(a+baseFor(b),stride,patch);
        auto depth=[&](int field){return a[Depths::id(field,b)];};
        for(int field:Depths::fields)if(field<stride){
            auto k=fields[field];
            patch[field]=float(rng.apply(patch[field],k.low,k.high,depth(field)));
        }
        if(!aim.point.face&&art!=Choke&&(a[aimId(b,2)]||depth(StrikeX)||depth(StrikeY))){
            aim.point.face=strikeHand::Area(std::max(1,int(a[aimId(b,2)])));
            aim.point.x=int(a[aimId(b,0)]);aim.point.y=int(a[aimId(b,1)]);
        }
        if(execution){
            namespace ep=pm::play;
            aim.point.face=strikeHand::Area(1+(*execution)[ep::Face]);
            aim.point.x=(*execution)[ep::X];aim.point.y=(*execution)[ep::Y];
            patch[Pressure]=(*execution)[ep::Pressure];patch[VPressure]=0;
            patch[Release]=std::max(1,(*execution)[ep::Release]);patch[ReleaseVar]=0;
            patch[FinalGrip]=0;
        }else if(aim.point.face){
            rng.point(aim.point.x,aim.point.y,depth(StrikeX),depth(StrikeY),int(a[shapeId(b)]));
            aim.turn=rng.midi(aim.turn,depth(TurnAngle));
            aim.spread=rng.midi(aim.spread,depth(FingerSpread));
        }
        velocity=rng.midi(velocity,depth(Strength),1);
        if(art!=Choke&&art!=gestures::press&&studio.options.kind!=pm::model::legacy){
            auto g=studio.perform(b);
            auto& voice=voices[b];
            voice.responseModel=studio.emitters[b].response;
            auto& m=voice.responseModel;
            if(m.restart){
                for(auto& mode:voice.m)mode.x=mode.y=0;
                voice.env=0;
            }
            g.power*=m.drive;
            velocity=g.velocity(velocity);
            if(aim.point.face){
                aim.point.x=g.shift(aim.point.x,g.dx);aim.point.y=g.shift(aim.point.y,g.dy);
            }else patch[Position]=float(std::clamp(patch[Position]+g.dy,0.,100.));
            patch[Contact]=float(std::clamp(patch[Contact]+m.soft*48.,0.,100.));
            aim.turn=g.shift(aim.turn,g.tilt*40);
        }
        voices[b].strike(patch,a,art,velocity,rate,aim);
        if(art!=Choke&&art!=gestures::press)radiate(b,patch,aim);
        if(art!=gestures::press&&art!=Choke)voices[b].slideOffset=patch[Slide]-a[baseFor(b)+Slide];
        // Per-voice meters arrive in slot order, even for interleaved hits.
        // Preserve actual playing order and distinguish repeated hits after
        // a manual selection. Low bits 1..3 identify the part, zero is idle.
        if(art!=Choke){
            int serial=(int(a[playedMeter])/4+1)%65536;
            a[playedMeter]=float(4*serial+1+b);
        }
        if(b!=Campana&&art!=Choke&&art!=gestures::press&&studio.options.linked()&&a[Coupling]>0)
            voices[1-b].wake(a+baseFor(1-b),a,rate);
    }
    void bridge(){
        // Symmetric transfer through the joined shells, before microphone
        // bleed. Rotate displacement and velocity in opposite pairs. This
        // operation conserves the sum of squared quadrature amplitudes.
        if(!bridgeSin||!voices[0].alive||!voices[1].alive)return;
        auto rotate=[this](double& x,double& y){
            double next=bridgeCos*x-bridgeSin*y;
            y=bridgeSin*x+bridgeCos*y;x=next;
        };
        for(int j:{0,1,18}){
            auto& l=voices[0].m[j];auto& r=voices[1].m[j];
            rotate(l.x,r.y);rotate(r.x,l.y);
        }
    }
    void schedule(int d,double time,int preset,double bpm){
        int s=std::max(0,int(time)-1);
        for(;s<32;s++){
            auto h=score(a,preset,d,s);
            if(!h.velocity)continue;
            double t=stepTime(a,h,d,s,bpm);
            if(t<time-1.e-8)continue;
            due[d]=t;next[d]=h;nextStep[d]=s;
            return;
        }
        due[d]=33;
    }
    void scheduleAll(double time,int preset,double bpm){
        for(int d=0;d<slots(a);d++)schedule(d,time,preset,bpm);
    }
    static float protect(double x){return float(x/std::sqrt(1.+x*x));}
    template<class Event>void run(const float**,float** out,unsigned frames,const Event* ev,unsigned count,
            double rate=48000,double hostBpm=0,double beat=0,bool playing=true,bool multi=false){
        changes.reset();
        if(lastRate&&lastRate!=rate)activate();
        lastRate=rate;
        if(multi)for(int i=0;i<8;i++)std::fill_n(out[i],frames,0.f);
        if(hostPhrase&&!playing)stopPhrase();
        double bpm=0,inc=0;
        bool running=false;
        auto update=[&](int frame){
            studio.bpm=hostBpm>0?hostBpm:a[Bpm];route(rate);
            bool sync=a[ClockMode]==2&&hostBpm>0;
            running=a[ClockMode]==1||(sync&&playing);
            bpm=(sync||(a[phraseMeter]&&hostBpm>0&&a[ClockMode]!=1))?std::clamp(hostBpm,20.,400.):a[Bpm];
            inc=bpm/(rate*15.);
            if(sync&&playing){
                double t=4*beat+frame*inc;
                t-=32*std::floor(t/32);
                if(previousClock!=2||std::abs(t-phase)>.015)phase=t;
            }else if(!running)phase=0;
            previousClock=running?int(a[ClockMode]):0;
            if(!running&&!a[phraseMeter])a[stepMeter]=0;
            if(a[phraseMeter]||running)scheduleAll(a[phraseMeter]?groove:phase,int(a[phraseMeter])-1,bpm);
        };
        update(0);
        if(frames)auditions.drain([&](const strikeHand::Touch& t){
            if(t.velocity)hit(t.part,t.art,t.velocity,rate,t.aim);
            else place(t.part,t.aim.point,rate);
        });
        double peak=0;
        unsigned e=0;
        for(unsigned t=0;t<frames;t++){
            while(e<count&&ev[e].frame<=t){
                const auto& msg=ev[e++];auto bytes=msg.data;
                if(msg.size<2)continue;
                int s=bytes[0]&240,ch=bytes[0]&15,k=bytes[1]&127,v=msg.size>=3?bytes[2]&127:0;
                if(s==176&&msg.size>=3){
                    if(k==123||k==120){
                        stopPhrase();
                        for(int d=0;d<slots(a);d++)if(voices[d].alive)hit(d,Choke,100,rate);
                        if(k==120){space={};studio.clear();route(rate);}
                        update(t);continue;
                    }
                    if(k==121){spatialCC(ch,k,v,rate);continue;}
                    if(k>=120)continue;
                    a[ccMeter]=float(((int(a[ccMeter])/16384+1)%1024)*16384+k*128+v);
                    int id=mapped(a,ch,k);
                    if((id<0||(k==20&&id==baseFor(ch)+Position))&&spatialCC(ch,k,v,rate))continue;
                    if(id>=0){
                        float value=ccValue(id,v);
                        if(id<slotsId&&id%stride==Pressure&&a[id]==value)voices[slotOf(id)].takeover(value);
                        // An explicit legacy selection wins even if CC26 repeats its value.
                        if(id<slotsId&&id%stride==Art&&Gestures::drum(slotOf(id))){
                            int g=Gestures::id(slotOf(id));
                            setParameterValue(g,0);changes.set(g);
                        }
                        setParameterValue(id,value);changes.set(id);
                        update(t);
                    }else if(k==64&&ch<maxSlots)voices[ch].aftertouch=v/127.;
                }else if(s==208&&ch<maxSlots)voices[ch].aftertouch=k/127.;
                else if(s==160){
                    auto r=book().route(k);
                    if(r.assigned())voices[r.part].aftertouch=v/127.;
                    else if(!r.silent()&&k>=firstNote&&k<firstNote+phraseBase)voices[(k-firstNote)/12].aftertouch=v/127.;
                }
                else if(s==144&&v){
                    auto r=book().route(k);
                    if(r.silent())continue;
                    if(r.assigned()){
                        auto p=displacement.strike(book(),r,ch,human[r.part]);
                        int art=p[pm::play::Gesture]+(Gestures::drum(r.part)?int(gestures::flat):0);
                        hit(r.part,art,v,rate,aims[ch],&p);
                        continue;
                    }
                    if(ch==9&&a[GMMode]&&(k==60||k==61||k==56)){
                        hit(k==56?Campana:k-60,Open,v,rate,aims[ch]);
                    }else if(k>=phraseNote&&k<firstNote){
                        a[phraseMeter]=k-phraseNote+1;groove=0;phraseVelocity=v/110.f;
                        hostPhrase=playing&&hostBpm>0&&a[ClockMode]!=1;
                        update(t);
                    }else if(k>=firstNote&&k<firstNote+phraseBase){
                        int d=(k-firstNote)/12,art=(k-firstNote)%12;
                        hit(d,art?art:selectedAction(a,d),v,rate,aims[ch]);
                    }else if(Gestures::drum(ch)&&Gestures::direct(k)){
                        hit(ch,k,v,rate,aims[ch]);
                    }else if(k>=24&&k<=28&&ch<maxSlots)hit(ch,k==27?Open:k==28?LeftOpen:MutedSlap+k-24,v,rate,aims[ch]);
                }
            }
            if(running||a[phraseMeter]){
                bool one=a[phraseMeter]>0;
                double now=one?groove:phase;
                int preset=int(a[phraseMeter])-1;
                a[stepMeter]=1+int(now);
                for(int d=0;d<slots(a);d++)if(now+1.e-8>=due[d]){
                    Step h=next[d];
                    hit(d,h.art,std::clamp(int(h.velocity*(one?phraseVelocity:1)+.5),1,127),rate);
                    schedule(d,due[d]+.00001,preset,bpm);
                }
                if(running){phase+=inc;if(phase>=32){phase-=32;if(!one)scheduleAll(0,-1,bpm);}}
                if(one&&(groove+=inc)>=32){
                    stopPhrase();update(t+1);
                }
            }
            bridge();
            double dry[maxSlots]{},sum=0,l=0,r=0,send=0;
            int n=slots(a);
            for(int d=0;d<n;d++){
                auto& q=mix[d];auto& voice=voices[d];
                // Let the mic and compressor settle silently after a choke.
                if(!voice.alive&&!studio.physical(d)){studio.process(d,0);continue;}
                double value=voice.alive?voice.tick(a+baseFor(d),rate):0;
                sum+=dry[d]=q.gain*studio.process(d,value,voice.alive?voice.radiation:pm::model::Emission{});
            }
            for(int d=0;d<n;d++){
                auto& q=mix[d];
                if(!q.gain)continue;
                double x=master*(dry[d]+q.bleed*(sum-dry[d]));
                send+=x*q.send;
                if(multi&&studio.options.split()){
                    auto write=[&](int lane,double sample){
                        double u=master*q.gain*sample*q.l,v=master*q.gain*sample*q.r;
                        studio.limit(u,v,lane);out[2*lane][t]=protect(u);out[2*lane+1][t]=protect(v);
                    };
                    write(d,studio.capsuleA[d]);write(maxSlots+1+d,studio.capsuleB[d]);
                }else if(multi){double u=x*q.l,v=x*q.r;studio.limit(u,v,d);out[2*d][t]=protect(u);out[2*d+1][t]=protect(v);}
                l+=x*q.l;r+=x*q.r;
            }
            double wl=0,wr=0;space.tick(float(send),wl,wr,rate);
            wl*=room;wr*=room;
            studio.returns(.5*(l+r),wl,wr);
            studio.monitor(.5*(l+r+wl+wr));
            if(multi)studio.limit(wl,wr);
            else {l+=wl;r+=wr;studio.limit(l,r);wl=wr=0;}
            if(multi){out[6][t]=protect(wl);out[7][t]=protect(wr);}
            else {out[0][t]=protect(l+wl);out[1][t]=protect(r+wr);}
            peak=std::max({peak,std::abs(l+wl),std::abs(r+wr)});
        }
        a[Peak]=protect(peak);
    }
};
