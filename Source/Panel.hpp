// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "EditorLayout.hpp"
#include "Canonical.hpp"
#include "ExecutionEditor.hpp"
struct Workshop {
    pm::ui::StudioPanel studioPanel{total,ui::stage,false,.45f,2.1f,pm::model::bongo,total+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots))};
    bool stripVisible()const{return !picking&&!pointPad.open&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        int i=base()+Mic,j=base()+Distance,k=base()+Axis;
        return {current,i,j,k,a[i],a[j],a[k],1,4,100,85};
    }

    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{},played[128]{};
    int current=0,page=0,last=-1,hover=-1,bar=0,step=0;
    bool threeD=true,picking=false,dirty=true,fading=false;
    float a[total]{};
    dueto::Pose pose;
    static constexpr const char* names[]={"Play","Body","Hands","Release","Mix","Space","Player","Groove","Steps","Library","Surface"};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBN";
    static constexpr int list[][9]={
        {Tune,Decay,Firm,Position,Pressure,Angle,Volume},
        {Diameter,Height,Belly,Wood,Head,Mass,Rigidity,Port,Split},
        {Hand,Span,Cup,Snap,Rebound,Slide,SlapDelay},
        {Contact,Release,Delay,FinalGrip,Curve,Pressure},
        {Mic,Distance,Axis,Pan,Send,Bleed,Volume},
        {Master,Room,RoomSize,Coupling,Temperature,Width,Send},
        {Accent,Drift,Fatigue,VelocityCurve,Seed,Hand,Rebound},
        {ClockMode,Bpm,Preset,custom,Swing,Humanize,Master}
    };
    static constexpr int surfacePage=10,firstDial=duetoexec::end+2;
    static constexpr int firstDock=firstDial+8;
    int dockPart=0;
    // Incoming notes follow the player beside the piano. Leave the editor,
    // shortcut bank and camera on the part the user is working on.
    int playedPart=-1;
    int pianoPart()const{
        if(drag==PointDrag)return pointPad.part;
        // Finish typing or dragging on the control where the edit began.
        int id=input.active()?input.id:drag==SurfaceDial||drag==Parameter?target:-1;
        if(id>=firstDock)return dockPart;
        if(Depths::depth(id))return Depths::part(id);
        if(id>=Gestures::total&&id<Depths::first)return (id-Gestures::total)/3;
        if(Gestures::selector(id))return id-gestureStart;
        if(id>=0&&id<slotsId&&id%stride==Art)return slotOf(id);
        return playedPart<0?current:playedPart;
    }
    pm::ui::HandSurface surfaces[maxSlots];
    std::array<float,4> auditionVariation[maxSlots]{}; // X%, Y%, angle, distribution; local only.
    pm::dsp::Performance auditionRandom;
    pm::ui::SurfacePad dockPad{{22,644,248,134}};
    pm::ui::SurfacePad auditionPad{ui::stage};
    pm::ui::SurfacePad::State auditionState()const{
        auto p=surfaces[current].aim.point;auto& v=auditionVariation[current];
        return {book().surface(current,std::max(0,int(p.face)-1)),std::max(0,int(p.face)-1),3,double(p.x),double(p.y),v[0],v[1],v[2],v[3]!=0};
    }
    void auditionEdit(pm::ui::SurfacePad::Event event,double value,double other){
        using Pad=pm::ui::SurfacePad;auto& v=auditionVariation[current];
        switch(event){
        case Pad::Position:{duetoexec::Recipe p;p.set(duetoexec::Face,int(surfaces[current].aim.point.face)-1);p.set(duetoexec::X,value);p.set(duetoexec::Y,other);p.project();surfaces[current].aim.point.x=uint8_t(p[duetoexec::X]);surfaces[current].aim.point.y=uint8_t(p[duetoexec::Y]);break;}
        case Pad::Face:surfaces[current].aim.point.face=pm::engines::strike::hand::Area(1+std::clamp(int(value),0,2));break;
        case Pad::Variation:v[0]=std::clamp(value,0.,100.);v[1]=std::clamp(other,0.,100.);break;
        case Pad::Rotation:v[2]=std::clamp(value,0.,179.);break;
        case Pad::Shape:v[3]=value!=0;break;
        case Pad::Audition:tap(current,false);break;
        }dirty=true;
    }

    pm::ui::PointPad pointPad;
    pm::ui::PointPad::Data pointData(int d)const{
        auto axis=[&](int j){
            int v=Depths::id(StrikeX+j,d);
            return pm::ui::PointPad::Axis{firstDock+j,v,float(surfaces[d].value(j)),a[v],102+j,controller(v)};
        };
        return {d,shapeId(d),int(a[shapeId(d)]),axis(0),axis(1)};
    }
    template<class Write>bool editPoint(int d,int x,int y,bool start,Write write){
        auto update=[&](int i,float v){
            if(i<total)write(i,v);
            else{
                surfaces[d].set(i-firstDock,v);
                commitTarget(d,write);
            }
        };
        auto data=pointData(d);
        bool used=start?pointPad.down(x,y,right,data,input,update):pointPad.move(x,y,data,update);
        if(used){
            dirty=true;
            if(pointPad.drag>=0)drag=PointDrag;
            dockPart=d;
        }
        return used;
    }
    pm::engines::strike::hand::Location picked{};
    pm::engines::strike::hand::Touch pending{};
    bool sendTouch=false;
    pm::ui::HandTake take;
    bool recordSurface(){
        if(take.bpm){
            bool saved=take.finish(path("surface","mid")?file:nullptr);
            message=saved?"Surface MIDI saved":"Could not save surface MIDI";
#ifndef PULSO_BROWSER_UI
            if(saved)dragFile.start(file);
#endif
            return saved;
        }else{
            take.begin(a[Bpm]);message="Recording surface MIDI";
            for(int d=0;d<slots(a);++d){
                take.pressure(d,a[baseFor(d)+Pressure]);
                if(surfaces[d].rest.face)take.add({{surfaces[d].rest},d,0,0},0);
            }
        }
        return false;
    }
    void restHand(int b){
        pending={{surfaces[b].rest},b,0,0};sendTouch=true;
        take.add(pending,0);
    }
    void setDial(int id,float v){
        if(id>=firstDock)surfaces[dockPart].set(id-firstDock,v);
        else{
            int i=id-firstDial;
            surfaces[current].set(i,v);
            if(i==4||i==5)restHand(current);
        }
        dirty=true;
    }
    void chooseArea(int part,int j,bool focus){
        auto& surface=surfaces[part];
        surface.aim.point.face=pm::engines::strike::hand::Area(j+1);
        surface.placing=false;
        select(part);
        threeD=true;
        if(focus)pose.focus=true;
        pose.pitch=j==0?1.14f:j==1?.53f:.18f;
        pose.yaw=0.f;
        pose.zoom=1;pose.pan={};
    }
    int hitTest(int x,int y){
        scene(pose);
        dueto::Mesh mesh;
        return pm::ui::HandSurface::pick(mesh,pose,x-ui::stage.cx(),ui::stage.cy()-y,-1,picked);
    }
    // On an untouched drum the dial displays Flat fingers. Capture that
    // exact contact for new edits, including rim and shell. Legacy MIDI and
    // v1 steps still go through their original surface-specific strokes.
    std::array<int,8> surfaceDepths()const{
        return {Depths::id(StrikeX,current),Depths::id(StrikeY,current),Depths::id(Strength,current),
            Depths::id(TurnAngle,current),-1,-1,Depths::id(FingerSpread,current),base()+VPressure};
    }
    int panelAction(int d)const{
        int action=selectedAction(a,d);
        return Gestures::drum(d)&&action==Open?int(gestures::flat):action;
    }
    void tap(int part,bool alternate){
        auto& surface=surfaces[part];
        int art=alternate?int(gestures::slap):panelAction(part);
        auto aim=surface.aim;auto& variation=auditionVariation[part];
        duetoexec::Recipe position;
        position.set(duetoexec::Face,int(aim.point.face)-1);position.set(duetoexec::X,aim.point.x);position.set(duetoexec::Y,aim.point.y);
        position.set(duetoexec::XVar,variation[0]);position.set(duetoexec::YVar,variation[1]);position.set(duetoexec::Rotation,variation[2]);position.set(duetoexec::Shape,variation[3]);position.samplePosition(auditionRandom);
        aim.point.x=uint8_t(position[duetoexec::X]);aim.point.y=uint8_t(position[duetoexec::Y]);
        pending={aim,part,art,surface.velocity};
        sendTouch=true;
        int key=actionKey(part,art);
        take.add(pending,key);
        select(part);
    }
    template<class Write>void commitTarget(int d,Write write){
        auto p=surfaces[d].aim.point;
        write(aimId(d,0),p.x);write(aimId(d,1),p.y);write(aimId(d,2),p.face);
    }
    int dialValue(int d)const{
        int action=panelAction(d);
        return Gestures::direct(action)?action-gestures::flat+1:0;
    }
    std::vector<int> shown()const{
        std::vector<int> ids;if(page>=8)return ids;int n=page==1?9:page==3?6:7;
        for(int j=0;j<n;j++){int i=list[page][j];i=i<stride?base()+i:i;if(!canonical::retired(i)&&!(page==0&&i==base()+Firm))ids.push_back(i);}return ids;
    }
    int rows()const{return int(shown().size());}
    Control control(int i)const{return spec(i);}
    float value(int i)const{return i>=duetoexec::first&&i<duetoexec::end?executionData[i-duetoexec::first]:a[i];}
    int base()const{return baseFor(current);}
    const float* values()const{return a+base();}
    int bank()const{return Macho;}
    template<class Write>void loadProfile(int id,Write write){
        write(base()+Profile,id);
        if(a[Linked])
            write(baseFor(1-current)+Profile,profileBase(1-current)+(id%pairCount));
    }
    Workshop(){for(int i=0;i<total;i++)a[i]=spec(i).start;studioPanel.options.instrumentOwned=true;dueto::microphones::defaults(studioPanel.values);}
#include "Session.hpp"
    template<class Write>void randomizeDrums(bool all,Write write){
        static thread_local std::mt19937 random(std::random_device{}());
        struct Range { int field; float low,high; };
        constexpr Range ranges[]={
            {Tune,-3,3},{Decay,80,125},{Diameter,94,106},{Height,90,110},
            {Belly,92,108},{Mass,85,115},{Rigidity,18,42},{Port,65,98},{Split,6,20}
        };
        const int first=all?0:current;
        const int end=all?slots(a):current+1;
        for(int part=first;part<end;++part){
            for(auto range:ranges){
                const int id=baseFor(part)+range.field;
                float low=range.low,high=range.high;
                if(all){
                    const auto control=spec(id);
                    const float radius=.2f*std::abs(a[id]);
                    low=std::max(control.low,a[id]-radius);
                    high=std::min(control.high,a[id]+radius);
                }
                write(id,std::uniform_real_distribution<float>{low,high}(random));
            }
        }
    }
    int letter(unsigned key)const{
        if(key>='a'&&key<='z')key-=32;
        for(int i=0;i<25;i++)if(letters[i]==int(key)){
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
        if(id>=gestureStart){
            a[id]=v;dirty=true;
            if(id>=Gestures::total&&id<Depths::first){
                int d=(id-Gestures::total)/3,j=(id-Gestures::total)%3;
                if(j<2)surfaces[d].set(j,v);
                else surfaces[d].aim.point.face=pm::engines::strike::hand::Area(v?int(v):1);
            }
            return;
        }
        if(id<slotsId&&id%stride==Pressure)take.pressure(slotOf(id),v);
        if(id==playedMeter){
            const unsigned event=unsigned(v);
            playedPart=int(event&3)-1;
            const int note=int(event>>16)-1;
            if(note>=0&&note<128)played[note]=Time::now();
        }else if(id>=handMeter){
            auto& surface=surfaces[id-handMeter];
            surface.playedTurn=int(v+.5f)%128;surface.playedSpread=int(v+.5f)/128;
        }else if(id>=pointMeter){
            auto point=pm::engines::strike::hand::Location::unpack(unsigned(v+.5f));
            if(id>=restMeter)surfaces[id-restMeter].rest=point;
            else surfaces[id-pointMeter].last=point;
        }
        a[id]=v;dirty=true;
        if(id<slotsId&&id%stride==Hit&&v){
            last=slotOf(id);
            hits[last]=Time::now();
        }
    }
    static float age(Time::time_point from){return std::chrono::duration<float>(Time::now()-from).count();}
    float opacity()const{return picking||last<0||last>=slots(a)?0:std::clamp((.95f-age(hits[last]))*2,0.f,1.f);}
    bool moving()const{return last>=0&&age(hits[last])<(pose.mode==3?1.9f:1.f);}
    void caption(ui::Painter& g)const{
        int v=int(a[baseFor(last)+Hit]);char txt[80];
        int art=gestures::actionOf(v);
        snprintf(txt,sizeof txt,"%s   /   %s   /   %s",parts[last],actionName(last,art),v&(1<<19)?"L":"R");
        g.frame(ui::caption,ui::well,6);g.center(ui::caption,txt,ui::amber,ui::bold);
    }
    void scene(dueto::Pose& camera){
        camera.idleTarget=!keyEditor.open();
        camera.count=slots(a);camera.selectView(keyEditor.open()?keyEditor.selection(book()).part:current);camera.lefty=a[Lefty];
        for(int b=0;b<camera.count;b++){
            auto& x=camera.drums[b];auto p=a+baseFor(b);
            x.r=diameter(p)/7.55f;
            x.h=height(p)/3.78f;
            x.lugs=model(p).lugs;
            x.belly=model(p).belly*p[Belly]*.01f;
            x.rgb=model(p).color;x.skin=skin(p);x.wood=wood(p);
            x.tilt=p[Angle]*.01745f;x.axis=p[Axis];x.dist=p[Distance];x.mic=int(p[Mic]);
            double radius=diameter(p)*1.27,heightCm=height(p)*2.54;
            studioPanel.placePhysical(x,b,x.axis,x.dist,x.mic+1,{radius,heightCm*.5,radius},1);
            dueto::microphones::projectBongo(x,radius,heightCm);
            x.hz=pitch(p);x.decay=model(p).decay*p[Decay]*.01f;
            x.cup=p[Cup]*.01f;x.span=p[Span]*.01f;x.pressure=p[Pressure]*.01f;
            int code=int(p[Hit]);x.time=age(hits[b]);x.left=(code&(1<<19));
            x.art=gestures::actionOf(code);
            // Use the renderer's non-impact contact and sliding hand poses.
            if(x.art==gestures::press)x.art=Choke;
            if(x.art==gestures::rub)x.art=14;
            x.force=(code&127)/127.f;
            bool preview=b==current&&page==surfacePage;
            surfaces[b].pose(x,!keyEditor.open()&&preview,false);
            x.pos=x.time<.78f?((code>>11)&255)/255.f:std::clamp(.655f+(p[Position]-50)*.0085f,.02f,.98f);
        }
    }
    duetoexec::Editor keyEditor;
    float executionData[duetoexec::end-duetoexec::first]{};
    duetoexec::Book book()const{return duetoexec::book(a,executionData,slots(a));}
    int shift=pm::ui::Piano::home(phraseNote);
    pm::ui::RackPiano keyboard()const{
        return {phraseNote,phraseBase,slots(a),keysPerDrum,shift};
    }
    int pianoAt(int x,int y)const{
        const int action=keyboard().actionAt(x,y);
        return action<phraseBase+int(std::size(grooves))?action:-1;
    }
    bool editKey(int x,int y){
        if(!ui::keyboard.contains(x,y))return false;
        int index=keyboard().indexAt(x,y);if(index<0||(pianoLabel(index).unused&&!book().route(index).assigned()))return false;
        keyEditor.choose(pianoLabel(index).midi,current);keyEditor.ensure(book());dirty=true;return true;
    }
    void reveal(){
        playedPart=-1;
        current=std::clamp(current,0,slots(a)-1);
        rackSlots.reveal(current);
        int j=firstNote+current*keysPerDrum;
        shift=current?keyboard().reveal(j,j+keysPerDrum-1):pm::ui::Piano::home(phraseNote);
    }
    void select(int b){current=b;if(!keyEditor.open())pose.selectView(b);reveal();dirty=true;}
    int id(int row)const{return shown()[row];}
    pm::ui::Entry input;
    pm::ui::Turn turn;
    pm::ui::Slots rackSlots=ui::strip;
    pm::ui::Scale units(int i)const{
        auto k=control(i);auto p=values();
        if(i==base()+Tune)return {"Hz",1,pitch(p)/std::exp2(p[Tune]/12.),true};
        if(i==base()+Diameter)return {"in",2,model(p).diameter*.01};
        if(i==base()+Height)return {"in",2,model(p).height*.01};
        if(i==base()+Decay)return {"s",2,model(p).decay*.01};
        if(i==base()+Art||Gestures::selector(i))return {};
        return {k.unit,(k.high<=10||i==Master||i==base()+Volume||i==Humanize)?1:0};
    }
    template<class Write>void type(unsigned key,Write write){
        if(key==' '&&keyEditor.open()&&!keyEditor.editName&&!input.active()){
            keyEditor.ensure(book());
            keyEditor.audition=true;
            dirty=true;
            return;
        }
        if(keyEditor.type(key,input,book(),write)){dirty=true;return;}
        input.key(key,[&](int i,float v){
            if(i>=firstDial){
                setDial(i,v);
                int j=i>=firstDock?i-firstDock:i-firstDial;
                if(j<2)commitTarget(i>=firstDock?dockPart:current,write);
            }
            else if(i<total)write(i,clean(i,Gestures::selector(i)?std::max(1.f,v):v));
            else changeStep(i-total,v,write);
        },[&](int i,int cc){assign(i,cc,write);});
        dirty=true;
    }
    template<class Write>void changeStep(int field,float v,Write write){
        auto h=selectedStep();
        if(!h.velocity)h={panelAction(current),98};
        if(field)h.ms=int(std::round(std::clamp(v,-24.f,24.f)));
        else h.velocity=int(std::round(std::clamp(v,1.f,127.f)));
        edit(h,write);
    }
    bool wheel(int x,int y,double v){
        if(picking)return false;
        if(!keyEditor.open()&&dockPad.scroll(x,y,v,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);})){dirty=true;return true;}
        if(!threeD&&!keyEditor.open()&&auditionPad.scroll(x,y,v,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);})){dirty=true;return true;}
        if(rackSlots.scroll(x,y,v)){dirty=true;return true;}
        if(ui::keyboard.contains(x,y)){
            shift=keyboard().wheel(v);
        }else if(threeD&&ui::stage.contains(x,y))pose.zoom=std::clamp(pose.zoom+float(.08*v),.45f,2.1f);
        else return false;
        dirty=true;return true;
    }
    enum Drag {Idle,Tap,Scroll,Rail,Rotate,Microphone,Parameter,Velocity,Timing,SurfaceDial,PointDrag};
    Drag drag=Idle;
    int downX=0,downY=0,origin=0,target=-1,pick=-1;
    bool moved=false,right=false,cameraDrag=false;
    bool middleMouse(int x,int y,bool press){
        if(press){if(!threeD||!ui::stage.contains(x,y))return false;input.cancel();cameraDrag=true;drag=Rotate;downX=x;downY=y;pick=-1;moved=false;}
        else {if(!cameraDrag)return false;cameraDrag=false;drag=Idle;}
        dirty=true;return true;
    }
    Step selectedStep()const{return score(a,-1,current,step);}
    template<class Write>void edit(Step h,Write write){
        if(!a[custom]){
            for(int i=Gestures::end;i<Gestures::total;i++)write(i,0);
            for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)
                write(grid(b,s),factoryStep(int(a[Preset]),b,s,slots(a)).pack());
            write(custom,1);
        }
        Gestures::mark(a,current,step,h.art,write);
        write(grid(current,step),h.pack());
    }
    template<class Write>void move(int x,int y,Write write){
        if(keyEditor.open()&&keyEditor.sceneEdit&&keyEditor.drag==102){
            if(hitTest(x,y)==keyEditor.draft.part&&picked.face&&int(picked.face)-1==keyEditor.dragFace){keyEditor.draft.place(picked.x,picked.y);}dirty=true;return;
        }
        if(!cameraDrag&&keyEditor.move(x,y,book(),write)){dirty=true;return;}
        if(!keyEditor.open()&&dockPad.move(x,y,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);})){dirty=true;return;}
        if(!threeD&&!keyEditor.open()&&auditionPad.move(x,y,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);})){dirty=true;return;}
        if(drag==PointDrag){editPoint(pointPad.part,x,y,false,write);return;}
        if(drag==Idle){
            int n=pianoAt(x,y);
            if(hover!=n){hover=n;dirty=true;}
            return;
        }
        int dx=x-downX,dy=y-downY;
        if(std::abs(dx)+std::abs(dy)>=5)moved=true;
        dirty=true;
        if(drag==SurfaceDial){
            int i=target-(target>=firstDock?firstDock:firstDial);
            setDial(target,turn.value(y,pm::ui::HandSurface::low(i),pm::ui::HandSurface::high(i)));
            if(i<2)commitTarget(target>=firstDock?dockPart:current,write);
        }
        if(drag==Parameter){
            auto k=control(target);
            write(target,turn.value(y,Gestures::selector(target)?1.f:k.low,k.high));
        }
        if(drag==Velocity)changeStep(0,turn.value(y,1,127),write);
        if(drag==Timing)changeStep(1,turn.value(y,-24,24),write);
        if(drag==Tap&&std::abs(dx)>=5)drag=Scroll;
        if(drag==Scroll||drag==Rail)shift=keyboard().drag(origin,dx,drag==Rail);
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
        int midi=keyboard().indexAt(x,y);
        auto r=book().route(midi);
        if(r.silent())return -1;
        if(r.assigned())return 128+midi;
        int n=pianoAt(x,y);
        (void)write;
        return n;
    }
    template<class Write>int up(int x,int y,Write write){
        keyEditor.drag=-1;auditionPad.up();dockPad.up();
        int n=-1;
        if(drag==Rail||drag==Tap||drag==Scroll)move(x,y,write);
        if(drag==Tap&&!moved&&ui::keys.contains(x,y))n=noteAt(downX,downY,write);
        if(drag==Rotate&&!moved&&pick>=0&&pick<slots(a)&&picked.face){
            auto& surface=surfaces[pick];
            if(page==surfacePage&&surfaces[current].placing){
                if(picked.face==pm::engines::strike::hand::head){
                    surface.rest=picked;restHand(pick);select(pick);
                }
            }else{
                surface.aim.point=picked;commitTarget(pick,write);
                tap(pick,right);
            }
        }
        drag=Idle;target=-1;dirty=true;
        return n;
    }
    template<class Write>int down(int x,int y,bool reverse,int contact,Write write){
        using namespace ui;
        int part=pianoPart();
        input.cancel();
        downX=x;downY=y;right=reverse;pick=contact;moved=false;drag=Idle;target=-1;
        dirty=true;
        auto in=[&](Rect r){return r.contains(x,y);};
        auto cycle=[&](int i,int dir=1){
            if(learn==-2){learn=i;message="Move a controller";return;}
            Control k=control(i);int range=int(k.high-k.low+1);
            write(i,k.low+(int(value(i)-k.low)+(reverse?-dir:dir)+range)%range);
        };
        if(picking){
            for(int j=0;j<profileCount(current);j++)if(in(choice(j)))loadProfile(order[profileBase(current)+j],write);
            picking=false;return -1;
        }
        bool viewControl=false;
        for(int j=0;j<7;++j)viewControl|=in(toggle(j));
        if(keyEditor.open()&&keyEditor.sceneEdit&&ui::stage.contains(x,y)){
            if(reverse)keyEditor.audition=true;
            else if(hitTest(x,y)==keyEditor.draft.part&&picked.face){keyEditor.draft.edit(duetoexec::Face,int(picked.face)-1);keyEditor.draft.place(picked.x,picked.y);keyEditor.audition=true;keyEditor.drag=102;keyEditor.dragFace=int(picked.face)-1;}return -1;
        }
        if(keyEditor.down(x,y,reverse,input,book(),write,viewControl)){if(keyEditor.sceneEdit)threeD=true;return -1;}
        if(!keyEditor.open()&&dockPad.down(x,y,reverse,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);},pm::ui::shiftDialDrag))return -1;
        if(!threeD&&!keyEditor.open()&&auditionPad.down(x,y,reverse,auditionState(),[&](auto event,double value,double other){auditionEdit(event,value,other);},pm::ui::shiftDialDrag))return -1;
        if(pointPad.open&&editPoint(part,x,y,true,write))return -1;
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
        if(int j=rackSlots.hit(x,y);j!=-1){
            if(j<0)return -1;
            select(j);return -1;
        }
        for(int j=0;j<=surfacePage;j++)if(in(tab(j))){pointPad.open=false;if(j==2||j==3||j==surfacePage){keyEditor.choose(firstNote+current*12,current);keyEditor.ensure(book());keyEditor.page=j==2?1:j==3?4:0;}else page=j;return -1;}
        if(in(randomize)||in(randomizeAll)){randomizeDrums(in(randomizeAll),write);return -1;}
        auto positionDial=[&](pm::ui::Dial dial,int first,int j,int part){
            if(!dial.contains(x,y))return false;
            int id=first+j;
            if(dial.start(input,id,x,y))return true;
            if(reverse)setDial(id,pm::ui::HandSurface{}.value(j));
            else {drag=SurfaceDial;target=id;turn={y,float(surfaces[part].value(j))};}
            return true;
        };
        auto press=[&](pm::ui::Dial dial,int i){
            if(!dial.contains(x,y))return false;
            if(learn==-2){learn=i;message="Move a controller";return true;}
            if(dial.start(input,i,x,y,units(i)))return true;
            if(reverse)write(i,Gestures::selector(i)?1.f:control(i).start);
            else {drag=Parameter;target=i;turn={y,Gestures::selector(i)?float(dialValue(part)):value(i)};}
            return true;
        };
        if(page==surfacePage&&in(ui::side)){
            using Layout=pm::ui::HandSurface;
            auto& surface=surfaces[current];
            for(int j=0;j<3;j++)if(in(Layout::area(j))){chooseArea(current,j,true);commitTarget(current,write);}
            if(in(Layout::place)){
                if(reverse){surface.rest={};restHand(current);surface.placing=false;}
                else surface.placing=!surface.placing;
            }
            if(in(Layout::record))recordSurface();
            if(in(Layout::fire))tap(current,reverse);
            for(int j=0;j<8;j++){
                int var=surfaceDepths()[j];
                if(var>=0&&press(Layout::dual(j,true),var))break;
                auto dial=var>=0?Layout::dual(j,false):Layout::dial(j);
                if(!dial.contains(x,y))continue;
                if(j==7){press(dial,base()+Pressure);break;}
                positionDial(dial,firstDial,j,current);
                break;
            }
            return -1;
        }
        if(page<8)for(int j=0;j<rows();++j){
            int i=id(j);
            if(page){
                auto r=row(j,rows());
                if(!in(r))continue;
                if(control(i).choices){
                    if(in({r.x+r.w-68,r.cy()-11,63,22}))input.begin(i,pm::ui::Entry::Controller);
                    else cycle(i);
                }else{
                    int var=i<slotsId?variationId(current,i-base()):-1;if(var>=0&&canonical::retired(var))var=-1;
                    if(var>=0){
                        if(!press(pm::ui::pairedRow(r,true),var))press(pm::ui::pairedRow(r,false),i);
                    }else press(rowDial(r),i);
                }
                return -1;
            }
            int var=i+VTune-Tune;
            if(press(playDial(j),i)||(var>=0&&!canonical::retired(var)&&press(playDial(j,true),var)))return -1;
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
                case 5:pose.toggleFocus();break;
                case 6:pose.resetView();break;
                case 7:return current*12+Choke;
            }
            return -1;
        }
        if(in(stage)){
            if(!threeD)return -1;
            else if(contact>=100){
                select(contact-100);page=4;drag=Microphone;
            }else drag=Rotate;
            return -1;
        }
        if(page==9){
            for(int j=0;j<int(std::size(libraryActions));j++)if(in(libraryRow(j)))kit(libraryActions[j],write);
        }
        if(page==8){
            if(in(stepButton(0))){bar=1-bar;step=step%16+16*bar;}
            if(in(stepButton(1)))cycle(Preset);
            if(in(stepButton(2)))cycle(custom);
            for(int b=0;b<slots(a);b++)for(int j=0;j<16;j++)if(in(cell(j,b))){
                select(b);step=bar*16+j;
                auto h=selectedStep();
                if(reverse)edit({},write);
                else if(!h.velocity)edit({panelAction(current),100},write);
            }
            if(in(stepButton(3))){
                auto h=selectedStep();h.art=nextAction(current,h.art,reverse);
                if(!h.velocity)h.velocity=98;
                edit(h,write);
            }
            if(in(stepButton(4)))edit({},write);
            if(in(stepButton(5))){
                for(int i=Gestures::end;i<Gestures::total;i++)write(i,0);
                for(int b=0;b<maxSlots;b++)for(int s=0;s<32;s++)write(grid(b,s),factoryStep(int(a[Preset]),b,s,slots(a)).pack());
                write(custom,1);
            }
            for(int j=0;j<2;++j){
                auto dial=stepDial(stepControl(j));
                if(!dial.contains(x,y))continue;
                auto h=selectedStep();
                if(!dial.start(input,total+j,x,y)){
                    drag=j?Timing:Velocity;
                    turn={y,float(j?h.ms:h.velocity)};
                }
                return -1;
            }
            if(in(audition))write(ClockMode,a[ClockMode]?0:1);
            if(in(exportMidi))saveMidi();
        }
        return -1;
    }
#include "Draw.hpp"
};
