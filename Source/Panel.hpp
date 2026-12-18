// SPDX-License-Identifier: MIT
#pragma once
#include "EditorLayout.hpp"
struct Workshop {
    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{},played[phraseBase]{};
    int current=0,page=0,last=-1,hover=-1,bar=0,step=0;
    bool threeD=true,picking=false,dirty=true,fading=false;
    float a[total]{};
    float recall[maxSlots][7]{};
    dueto::Pose pose;
    static constexpr const char* names[]={"Play","Body","Hands","Release","Mix","Space","Player","Groove","Steps","Library"};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBNM";
    static constexpr int list[][9]={
        {Tune,Decay,Firm,Position,Pressure,Angle,Volume},
        {Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split},
        {Hand,Span,Cup,Snap,Rebound,Slide,SlapDelay},
        {Contact,Release,Delay,FinalGrip,Curve,ReleaseVar,Pressure},
        {Mic,Distance,Axis,Pan,Send,Bleed,Volume},
        {Master,Room,RoomSize,Coupling,Temperature,Width,Send},
        {Accent,Drift,Fatigue,VelocityCurve,Seed,Hand,Rebound},
        {ClockMode,Bpm,Preset,custom,Swing,Humanize,Master}
    };
    int rows()const{return page==1?9:7;}
    int base()const{return baseFor(current);}
    const float* values()const{return a+base();}
    int bank()const{return current==Campana?Campana:Macho;}
    template<class Write>void loadProfile(int id,Write write){
        write(base()+Profile,id);
        if(a[Linked]&&current!=Campana)
            write(baseFor(1-current)+Profile,profileBase(1-current)+(id%pairCount));
    }
    Workshop(){for(int i=0;i<total;i++)a[i]=spec(i).start;}
#include "Session.hpp"
    int letter(unsigned key)const{
        if(key>='a'&&key<='z')key-=32;
        for(int i=0;i<26;i++)if(letters[i]==int(key)){
            if(i>=20)return phraseBase+i-20;
            int b=i<10?bank():Hembra;return 12*b+i%10;
        }
        return -1;
    }
    int shortcut(int n)const{
        if(n>=phraseBase)return 20+n-phraseBase;
        if(n%12>=10)return -1;
        return n/12==bank()?n%12:n/12==Hembra?10+n%12:-1;
    }
    void feedback(int id,float v){
        if(v==a[id])return;
        a[id]=v;dirty=true;
        if(id<slotsId&&id%stride==Hit&&v){
            last=slotOf(id);
            int art=(int(v)>>7)&15;
            hits[last]=Time::now();
            if(art<12)played[last*12+art]=hits[last];
            if(art==a[baseFor(last)+Art])played[last*12]=hits[last];
        }
    }
    static float age(Time::time_point from){return std::chrono::duration<float>(Time::now()-from).count();}
    float opacity()const{return picking||last<0||last>=slots(a)?0:std::clamp((.95f-age(hits[last]))*2,0.f,1.f);}
    bool moving()const{return last>=0&&age(hits[last])<(pose.mode==3?1.9f:1.f);}
    void caption(ui::Painter& g)const{
        int v=int(a[baseFor(last)+Hit]);char txt[80];
        int art=(v>>7)&15;
        snprintf(txt,sizeof txt,"%s   /   %s   /   %s",parts[last],strokeName(last,art),v&(1<<19)?"L":"R");
        g.frame(ui::caption,ui::well,6);g.center(ui::caption,txt,ui::amber,ui::bold);
    }
    void scene(dueto::Pose& camera){
        camera.count=slots(a);camera.selected=current;camera.lefty=a[Lefty];
        for(int b=0;b<camera.count;b++){
            auto& x=camera.drums[b];auto p=a+baseFor(b);
            x.r=b==Campana?height(p)/5.45f:diameter(p)/7.55f;
            x.h=b==Campana?diameter(p)/3.52f:height(p)/3.78f;
            x.lugs=model(p).lugs;
            x.belly=model(p).belly*p[Belly]*.01f;
            x.rgb=model(p).color;x.skin=skin(p);x.wood=wood(p);
            x.tilt=p[Angle]*.01745f;x.axis=p[Axis];x.dist=p[Distance];x.mic=int(p[Mic]);
            x.hz=pitch(p);x.decay=model(p).decay*p[Decay]*.01f;
            x.cup=p[Cup]*.01f;x.span=p[Span]*.01f;x.pressure=p[Pressure]*.01f;
            int code=int(p[Hit]);x.time=age(hits[b]);x.left=(code&(1<<19));
            x.art=(code>>7)&15;x.force=(code&127)/127.f;
            x.pos=x.time<.78f?((code>>11)&255)/255.f:std::clamp((b==Campana?.89f:.655f)+(p[Position]-50)*.0085f,.02f,.98f);
        }
    }
    // Short octave blocks reserve the six lowest notes for phrases.
    struct Piano {
        struct Key {ui::Rect r;bool black;};
        Key keys[phraseBase+6];int count,offset,limit;
        static int action(int j){return j<6?phraseBase+j:j-6;}
        Piano(int slots,int scroll){
            count=6+12*slots;
            constexpr bool raised[]={false,true,false,true,false,false,true,false,true,false,true,false};
            int whites=(count-6)/12*7+3;
            int width=int(std::lround(whites*33.0))+8;
            limit=std::max(0,width-ui::keys.w);offset=std::clamp(scroll,0,limit);
            int start=ui::keys.x-offset,k=0;
            auto edge=[&](int j){return start+8+int(std::lround(j*33.0));};
            int height=ui::keys.h-(limit?18:0);
            for(int j=0;j<count;j++){
                bool black=raised[(phraseNote+j)%12];
                int x=black?edge(k)-10:edge(k);
                if(j==1)x=start;
                int right=black?edge(k)+10:edge(k+1);
                keys[j]={{x,ui::keys.y,right-x,black?height*61/100:height},black};
                if(!black)++k;
            }
        }
        ui::Rect thumb()const{
            auto r=ui::rail;int w=r.w*r.w/(r.w+limit);
            return {r.x+(limit?offset*(r.w-w)/limit:0),r.y,w,r.h};
        }
    };
    int shift=0;
    Piano keyboard()const{return Piano(slots(a),shift);}
    int pianoAt(int x,int y)const{
        if(!ui::keys.contains(x,y))return -1;
        auto p=keyboard();
        for(bool black:{true,false})for(int j=0;j<p.count;j++)
            if(p.keys[j].black==black&&p.keys[j].r.contains(x,y))return Piano::action(j);
        return -1;
    }
    void reveal(){
        current=std::clamp(current,0,slots(a)-1);
        auto p=keyboard();
        int j=6+current*12;
        auto l=p.keys[j].r,r=p.keys[j+11].r;
        shift=p.offset+std::min(0,l.x-ui::keys.x)+std::max(0,r.x+r.w-ui::keys.x-ui::keys.w);
        if(current==0)shift=0;
    }
    void select(int b){current=b;reveal();dirty=true;}
    int id(int row)const{int i=list[page][row];return i<stride?base()+i:i;}
    ui::Track track(int i)const{
        if(i<slotsId&&i%stride==Art)return ui::articulationTrack;
        if(page)return ui::wideTrack;
        return i%stride>=VTune?ui::variationTrack:ui::valueTrack;
    }
    int rowAt(int x,int y)const{
        if(page>=8)return -1;
        for(int j=0;j<rows();j++)if(ui::row(j,rows()).contains(x,y))return j;
        return -1;
    }
    int at(int x,int y)const{
        if(ui::articulationSlider.contains(x,y))return base()+Art;
        int j=rowAt(x,y);
        if(j<0)return -1;
        return page||x<960?id(j):id(j)+VTune-Tune;
    }
    float slider(int i,int x)const{
        Control c=spec(i);return clean(i,c.low+(c.high-c.low)*track(i).fraction(x));
    }
    ui::Rect variation(int j)const{auto r=ui::row(j);return {972,r.y+9,28,13};}
    bool wheel(int x,int y,double v){
        if(picking)return false;
        if(ui::keyboard.contains(x,y)){
            auto p=keyboard();shift=std::clamp(p.offset-int(std::lround(v*51)),0,p.limit);
        }else if(threeD&&ui::stage.contains(x,y))pose.zoom=std::clamp(pose.zoom+float(.08*v),.45f,2.1f);
        else return false;
        dirty=true;return true;
    }
    enum Drag {Idle,Tap,Scroll,Rail,Rotate,Microphone,Parameter,Velocity,Timing};
    Drag drag=Idle;
    int downX=0,downY=0,origin=0,target=-1,pick=-1;
    bool moved=false,right=false;
    Step selectedStep()const{return score(a,-1,current,step);}
    template<class Write>void edit(Step h,Write write){
        if(!a[custom]){
            for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)
                write(grid(b,s),factoryStep(int(a[Preset]),b,s,slots(a)).pack());
            write(custom,1);
        }
        write(grid(current,step),h.pack());
    }
    template<class Write>void move(int x,int y,Write write){
        if(drag==Idle){
            int n=pianoAt(x,y);
            if(hover!=n){hover=n;dirty=true;}
            return;
        }
        int dx=x-downX,dy=y-downY;
        if(std::abs(dx)+std::abs(dy)>=5)moved=true;
        dirty=true;
        if(drag==Parameter)write(target,slider(target,x));
        if(drag==Velocity||drag==Timing){
            auto h=selectedStep();
            if(!h.velocity)h={Open,98};
            if(drag==Velocity)h.velocity=1+int(std::lround(ui::wideTrack.fraction(x)*126));
            else h.ms=int(std::lround(ui::wideTrack.fraction(x)*48))-24;
            edit(h,write);
        }
        if(drag==Tap&&std::abs(dx)>=5)drag=Scroll;
        if(drag==Scroll||drag==Rail){
            auto p=keyboard();
            if(drag==Rail&&p.limit)dx=-int(std::lround(double(dx)*p.limit/(ui::rail.w-p.thumb().w)));
            shift=std::clamp(origin-dx,0,p.limit);
        }
        if((drag==Rotate||drag==Microphone)&&moved){
            if(drag==Rotate){
                pose.yaw+=dx*.012f;pose.pitch=std::clamp(pose.pitch+dy*.008f,-.86f,1.48f);
            }else{
                write(base()+Distance,clean(base()+Distance,values()[Distance]-dy*.52f));
                write(base()+Axis,clean(base()+Axis,values()[Axis]+dx*.43f));
            }
            downX=x;downY=y;
        }
    }
    template<class Write>int noteAt(int x,int y,Write write){
        int n=pianoAt(x,y);
        (void)write;
        return n;
    }
    template<class Write>int up(int x,int y,Write write){
        int n=-1;
        if(drag==Rail||drag==Tap||drag==Scroll)move(x,y,write);
        if(drag==Tap&&!moved&&ui::keys.contains(x,y))n=noteAt(downX,downY,write);
        if(drag==Rotate&&!moved&&pick>=0&&pick<phraseBase){
            n=pick;if(right)n=n/12==Campana?24+(n%12==0?1:5):n/12*12+(n%12==4?5:6);
        }
        drag=Idle;target=-1;dirty=true;
        return n;
    }
    template<class Write>int down(int x,int y,bool reverse,int contact,Write write){
        using namespace ui;
        downX=x;downY=y;right=reverse;pick=contact;moved=false;drag=Idle;target=-1;
        dirty=true;
        auto in=[&](Rect r){return r.contains(x,y);};
        auto cycle=[&](int i,int dir=1){
            if(learn==-2){learn=i;message="Move a controller";return;}
            Control k=spec(i);int range=int(k.high-k.low+1);
            write(i,k.low+(int(a[i]-k.low)+(reverse?-dir:dir)+range)%range);
        };
        if(picking){
            for(int j=0;j<profileCount(current);j++)if(in(choice(j)))loadProfile(order[profileBase(current)+j],write);
            picking=false;return -1;
        }
        if(in(profileName)){picking=true;return -1;}
        if(in(profile)){loadProfile(stepProfile(int(values()[Profile]),x<profileName.x?-1:1),write);return -1;}
        if(in(linkPair)){
            write(Linked,1-a[Linked]);
            if(a[Linked]){
                int first=current==Hembra?Hembra:Macho;
                write(baseFor(1-first)+Profile,profileBase(1-first)+(int(a[baseFor(first)+Profile])%pairCount));
            }
            return -1;
        }
        for(int j=0;j<maxSlots;j++)if(in(ui::slot(j))){
            select(j);return -1;
        }
        for(int j=0;j<10;j++)if(in(tab(j))){page=j;return -1;}
        if(in(mute)||in(solo)){cycle(base()+(in(mute)?Muted:Solo));return -1;}
        if(in(articulationStep(0))||in(articulationStep(1))){cycle(base()+Art,in(articulationStep(0))?-1:1);return -1;}
        if(in(fire))return current*12;
        int i=at(x,y);
        if(i>=0){
            if(learn==-2){learn=i;message="Move a controller";return -1;}
            if(!page&&i!=base()+Art&&in(variation(rowAt(x,y)).inset(-3))){
                float& old=recall[current][rowAt(x,y)];
                if(a[i]>0){old=a[i];write(i,0);}else write(i,old?old:20);
            }else if(spec(i).choices&&i!=base()+Art)cycle(i);
            else{drag=Parameter;target=i;move(x,y,write);}
            return -1;
        }
        if(in(ui::keyboard)){
            auto p=keyboard();
            if(!p.limit)return noteAt(x,y,write);
            origin=p.offset;drag=Tap;
            if(in(rail)){
                drag=Rail;auto r=p.thumb();
                if(!in(r)){downX=r.cx();move(x,y,write);}
            }
            return -1;
        }
        for(int j=0;j<8;j++)if(in(toggle(j))){
            switch(j){
                case 0:threeD=!threeD;break;
                case 1:pose.vibrate=!pose.vibrate;break;
                case 2:pose.hands=!pose.hands;break;
                case 3:pose.mics=!pose.mics;break;
                case 4:pose.mode=(pose.mode+1)%4;break;
                case 5:pose.focus=!pose.focus;break;
                case 6:pose.resetView();break;
                case 7:return current*12+Choke;
            }
            return -1;
        }
        if(in(stage)){
            if(!threeD){
                for(int j=0;j<strokes;j++)if(in(flatPad(j))){
                    if(j==0||j>=12){write(base()+Art,j);return current*12;}
                    return current*12+j;
                }
            }else if(contact>=100){
                select(contact-100);page=4;drag=Microphone;
            }else drag=Rotate;
            return -1;
        }
        if(page==9){
            for(int j=0;j<10;j++)if(in(libraryRow(j)))kit(j,write);
        }
        if(page==8){
            if(in(stepButton(0))){bar=1-bar;step=step%16+16*bar;}
            if(in(stepButton(1)))cycle(Preset);
            if(in(stepButton(2)))cycle(custom);
            for(int b=0;b<slots(a);b++)for(int j=0;j<16;j++)if(in(cell(j,b))){
                select(b);step=bar*16+j;
                auto h=selectedStep();
                if(reverse)edit({},write);
                else if(!h.velocity)edit({int(values()[Art]),100},write);
            }
            if(in(stepButton(3))){
                auto h=selectedStep();h.art=(h.art+(reverse?strokes-1:1))%strokes;
                if(!h.velocity)h.velocity=98;
                edit(h,write);
            }
            if(in(stepButton(4)))edit({},write);
            if(in(stepButton(5))){
                for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)write(grid(b,s),factoryStep(int(a[Preset]),b,s,slots(a)).pack());
                write(custom,1);
            }
            for(int j=0;j<2;j++)if(in(stepTrack(j))){drag=j?Timing:Velocity;move(x,y,write);}
            if(in(audition))write(ClockMode,a[ClockMode]?0:1);
            if(in(exportMidi))saveMidi();
        }
        return -1;
    }
#include "Draw.hpp"
};
