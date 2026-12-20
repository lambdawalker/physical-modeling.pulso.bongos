// Shared drawing for the plug-in and the standalone.
void background(ui::Painter& g,int,bool)const{
    using namespace ui;
    g.fill({0,0,1120,800},backgroundColor);
    g.frame(viewport,well,12);
}
pm::ui::PianoLabel pianoLabel(int j)const{
    const auto p=keyboard();
    int n=p.action(j);
    if(n<0)return {j,0,nullptr,false,true};
    bool phrase=n>=phraseBase,unused=!phrase&&n/12>=slots(a);
    bool lit=phrase?int(a[phraseMeter])==n-phraseBase+1:age(played[n])<.19;
    int k=shortcut(n);
    char key=unused?'+':k>=0?letters[k]:n%12==0?char('1'+n/12):0;
    const char* stroke=nullptr;
    if(!unused&&!phrase){
        int art=n%12?n%12:panelAction(n/12);
        stroke=actionSymbol(n/12,art);
    }
    return {noteForAction(n),key,stroke,phrase,unused,lit,!phrase&&n/12==current,phrase?-1:n/12};
}
void piano(ui::Painter& g)const{
    using namespace ui;
    const auto p=keyboard();
    p.paint(g,[&](int j){return pianoLabel(j);},book(),keyEditor.note,current);
    int part=pianoPart();
    bool bell=part==bellPart;
    g.frame(articulation,surface,10);
    if(bell){
        for(int j=0;j<3;++j)g.button(bellArea(j),surfaces[part].areaName(j,true),surfaces[part].aim.point.face==j+1);
        g.button(bellStrike,"Strike");
        int id=baseFor(part)+Art;
        g.center(pm::ui::dockLabel(0),"Stroke",sand);
        articulationDial.paint(g,input,id,a[id],0,strokes-1,{},controller(id));
    }else {
        g.button(articulationStep(0),"<");g.button(articulationStep(1),">");
        char label[60];
        snprintf(label,sizeof label,"%s · %s",parts[part],actionName(part,panelAction(part)));
        g.center(fire,label,paper,bold);
        int id=Gestures::id(part);
        g.center(pm::ui::dockLabel(0),"Gesture",sand);
        articulationDial.paint(g,input,id,dialValue(part),1,Gestures::count,{},controller(id));
    }
    pointPad.paint(g,input,pointData(part));
    int i=baseFor(part)+Pressure,v=baseFor(part)+VPressure;
    g.center(pm::ui::dockLabel(3),bell?"Grip":"Pressure",sand);
    pm::ui::dockDial(3).paint(g,input,i,a[i],0,100,{"%"});
    pm::ui::dockDial(3,true).paint(g,input,v,a[v],0,100,{"%"});
}
void toolbar(ui::Painter& g)const{
    using namespace ui;
    constexpr const char* modes[]={"Natural","Impact","Modes","Slow motion"};
    const char* labels[]={"","","","",modes[pose.mode],pose.focus?"Show all":"Focus","Reset","Choke"};
    const bool enabled[]={threeD,pose.vibrate,pose.hands,pose.mics,false,pose.focus,false,false};
    for(int j=0;j<8;j++){
        auto r=toggle(j);int x=r.cx(),y=r.cy();
        if(j>3){g.button(r,labels[j],enabled[j]);continue;}
        g.button(r,"",enabled[j]);unsigned col=enabled[j]?ink:paper;
        auto line=[&](int a,int b,int c,int d){g.line(x+a,y+b,x+c,y+d,col,1.7);};
        if(j==0){
            for(int k:{-1,1}){
                line(0,-9,8*k,-5);line(8*k,-5,0,-1);line(8*k,-5,8*k,5);line(8*k,5,0,9);
            }
            line(0,-1,0,9);
        }else if(j==1){
            int h[]={2,6,3,9,4,6,2};
            for(int i=0;i<7;i++)line(3*i-9,-h[i],3*i-9,h[i]);
        }else if(j==2){
            for(int i=0;i<4;i++)line(-4+i*3,-7-2*(i==1)+2*(i==3),-4+i*3,1);
            g.fill({x-5,y,12,8},col,3);line(-9,-1,-4,5);
        }else{
            g.fill({x-3,y-9,7,11},col,3);
            for(int k:{-1,1}){line(k*6,-2,k*6,2);line(k*6,2,k*3,5);line(k*3,5,0,5);}
            line(0,5,0,9);line(-4,9,4,9);
        }
    }
    if(!threeD)for(int i=0;i<strokes;i++){
        auto r=flatPad(i);
        bool lit=(i==gestures::actionOf(int(values()[Hit])))&&age(hits[current])<.17;
        g.frame(r,lit?amber:surface,9,selectedAction(a,current)==i?teal:edge);
        g.center({r.x,r.y+11,r.w,30},symbolFor(current,i),lit?ink:teal,title);
        g.center({r.x,r.y+44,r.w,26},strokeName(current,i),lit?ink:paper);
    }
    char s[96];
    if(threeD&&keyEditor.open()){
        keyEditor.legend(g,book(),532);
        g.text(32,555,"Drag to position   /   MMB orbit   /   Shift + MMB pan   /   Wheel zoom",sand);
        return;
    }
    if(threeD&&hover<0&&panelAction(current)==gestures::press){
        g.text(32,532,"Press needs a ringing head and hand pressure",sand,bold);
    }else if(threeD&&page==surfacePage&&hover<0){
        auto& target=surfaces[current];
        auto point=target.aim.point;
        snprintf(s,sizeof s,"%s   /   X %d    Y %d   /   Velocity %d",
            target.areaName(point.face-1,current==bellPart),point.x,point.y,target.velocity);
        g.text(32,532,s,sand,bold);
    }else if(hover>=0){
        if(hover>=phraseBase)snprintf(s,sizeof s,"%s    /    Two bars    /    MIDI %d",grooves[hover-phraseBase],noteForAction(hover));
        else{
            int b=hover/12;
            int art=hover%12?hover%12:panelAction(b);
            snprintf(s,sizeof s,"%s   /   %s   /   MIDI %d",parts[b],actionName(b,art),noteForAction(hover));
        }
        g.text(32,532,s,amber,bold);
    }else{
        g.text(32,532,threeD?"MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom":"Play a pad or press the letters on the keyboard",sand);
    }
    auto p=values();auto& d=model(p);
    snprintf(s,sizeof s,"%s   /   %.4g in   /   %.0f Hz",d.name,diameter(p),pitch(p));
    g.text(32,555,s,teal,mono);
    snprintf(s,sizeof s,"%s   %s",parts[current],actionName(current,panelAction(current)));g.right(628,555,s,paper);
    if(a[phraseMeter])g.right(628,532,grooves[int(a[phraseMeter])-1],teal);
}
void steps(ui::Painter& g)const{
    using namespace ui;
    g.button(stepButton(0),bar?"Bar   2 / 2":"Bar   1 / 2");
    g.button(stepButton(1),grooves[int(a[Preset])]);
    g.button(stepButton(2),a[custom]?"Edited":"Factory",a[custom]);
    for(int j=0;j<16;j+=4){
        char beat[6];snprintf(beat,sizeof beat,"%d",1+j/4);
        g.text(cell(j,0).x+6,189,beat,sand,mono);
    }
    for(int b=0;b<maxSlots;b++){
        g.text(679,cell(0,b).cy()+4,b==0?"M":b==1?"H":"C",b==current?amber:muted,mono);
        for(int j=0;j<16;j++){
            int i=bar*16+j;
            auto r=cell(j,b);
            Step h=score(a,-1,b,i);
            bool on=b<slots(a)&&h.velocity;
            bool here=b==current&&step==i;
            g.frame(r,here?amber:on?teal:j%4?well:raised,4,a[stepMeter]==i+1?paper:edge);
            if(on){g.center(r,actionSymbol(b,h.art),ink);g.fill({r.x+2,r.y+r.h-5,18*h.velocity/127,3},ink,1);}
        }
    }
    g.text(677,374,parts[current],amber,mono);
    g.right(1086,374,"Click to add   /   Right-click to clear",sand,regular);
    auto h=selectedStep();g.button(stepButton(3),h.velocity?actionName(current,h.art):"Add hit");
    g.button(stepButton(4),"Clear hit");g.button(stepButton(5),"Copy factory");
    for(int j=0;j<2;++j){
        auto r=stepControl(j);
        g.text(679,r.cy()+5,j?"Timing":"Velocity",paper,bold);
        stepDial(r).paint(g,input,total+j,j?h.ms:h.velocity,j?-24:1,j?24:127,{j?"ms":""});
    }
    g.button(audition,a[ClockMode]?"Stop":"Play loop",a[ClockMode]);
    g.button(exportMidi,"Drag or save MIDI");
}
void draw(ui::Painter& g,dueto::Pose& camera,bool activeNote,bool modelView){
    if(keyEditor.open()&&modelView&&!picking){
        keyEditor.project(g,ui::stage,book(),[&](auto& guide,pm::play::Kind kind){
            dueto::Mesh mesh;
            mesh.capture=true;
            mesh.build(camera);
            guide.patches(mesh,kind);
        });
    }else keyEditor.guide.clear();
    drawContent(g,camera,activeNote,modelView);
    if(stripVisible())studioPanel.paint(g,micStrip());
}
void drawContent(ui::Painter& g,dueto::Pose&,bool,bool){
    using namespace ui;
    char s[120];
    auto p=values();
    pm::ui::brand(g,"DUETO",model(p).name);
    g.button(linkPair,a[Linked]?"Pair linked":"Unlinked",a[Linked]);
    rackSlots.arrows(g);
    for(int j=rackSlots.first;j<rackSlots.first+rackSlots.visible;++j){
        auto v=a+baseFor(j);
        int id=int(v[Profile]);
        rackSlots.draw(g,j,current,slots(a),codes[id<bellBase?id%pairCount:pairCount+id-bellBase],v[Energy],parts[j]);
    }
    piano(g);
    g.frame(tabs,well);
    for(int j=0;j<=surfacePage;j++){
        g.fill(tab(j),page==j?teal:surface,5);
        g.center(tab(j),names[j],page==j?ink:paper);
    }
    if(picking){
        g.frame({16,74,1088,498},well,12);
        bool metal=current==Campana;
        g.text(32,103,metal?"CAMPANAS":a[Linked]?"BONGO PAIRS":current==Macho?"MACHO":"HEMBRA",teal,bold);
        g.right(1086,103,"Click outside to close",sand);
        for(int i=0;i<profileCount(current);i++){
            int id=order[profileBase(current)+i];auto& d=drums[id];bool on=p[Profile]==id;
            auto r=choice(i);
            g.frame(r,on?raised:surface,7,on?teal:edge);
            g.fill({r.x+10,r.y+8,5,33},d.color,2);
            g.text(r.x+26,r.y+20,d.name,paper,bold);
            if(metal)snprintf(s,sizeof s,"%s   /   %.4g in",metals[d.shell+1],d.diameter);
            else snprintf(s,sizeof s,"%s   /   %.4g + %.4g in",shells[d.shell+1],pairs[id%pairCount].high,pairs[id%pairCount].low);
            g.text(r.x+26,r.y+38,s,sand);
            if(metal)snprintf(s,sizeof s,"%.0f Hz",d.open);
            else snprintf(s,sizeof s,"%.0f / %.0f Hz",pairs[id%pairCount].macho.hz,pairs[id%pairCount].hembra.hz);
            g.right(r.x+r.w-13,r.y+29,s,teal);
        }
        if(metal){
            g.text(50,489,"A separate bell for the louder section",amber,title);
            g.text(50,517,"Strike the lip for a ringing accent. Move toward the back for a short, bright answer.",sand);
        }
        return;
    }
    toolbar(g);
    if(keyEditor.open()){keyEditor.paint(g,input,book());return;}
    if(pointPad.open){pointPad.paint(g,input,pointData(pianoPart()),true);return;}
    snprintf(s,sizeof s,"%s    /    %s    /    CH %d",names[page],parts[current],current+1);
    g.text(665,99,s,sand,bold);
    g.button(mute,"Mute",p[Muted]);g.button(solo,"Solo",p[Solo]);
    g.frame(side,surface,11);
    if(page==surfacePage){
        auto depths=surfaceDepths();
        surfaces[current].paint(g,input,firstDial,base()+Pressure,values()[Pressure],current==bellPart,take,a,depths.data());
        if(current==Campana){
            auto dial=bellStroke();
            g.center({dial.knob.cx()-50,dial.knob.y-19,100,20},"Stroke",paper,smallBold);
            dial.paint(g,input,base()+Art,p[Art],0,strokes-1,{},controller(base()+Art));
        }
        return;
    }
    if(page==8){steps(g);return;}
    if(page==9){
        snprintf(s,sizeof s,"Kit slot   %d / 8",slot);
        const char* labels[]={s,"Save kit","Load kit",a[FactoryCC]?"Factory controllers   /   On":"Factory controllers   /   Off",
            learn==-1?"MIDI Learn":"Cancel MIDI Learn","Clear MIDI assignments",a[Lefty]?"Left-handed   /   On":"Left-handed   /   Off",
            a[GMMode]?"GM notes on channel 10   /   On":"GM notes on channel 10   /   Off","Sol de Cuba","Reset to Studio II"};
        for(int j=0;j<10;j++)g.button(libraryRow(j),labels[j],j==4&&learn!=-1);
        g.text(679,549,message,teal);return;
    }
    if(!page)pm::ui::playGrid(g,input,learn!=-1?"MIDI Learn active":nullptr);
    for(int j=0;j<rows();++j){
        int i=id(j);auto k=spec(i);auto r=row(j,rows());
        if(k.choices){
            snprintf(s,sizeof s,"%s    /    %s    >",k.name,k.choices[int(a[i])]);
            g.button({r.x,r.y+4,r.w-82,r.h-8},s,a[i]&&(i==ClockMode||i==custom));
            input.badge(g,{r.x+r.w-68,r.cy()-11,63,22},i,controller(i));
            continue;
        }
        if(!page){
            int var=i+VTune-Tune;
            pm::ui::pairTitle(g,j,k.name);
            playDial(j,true).paint(g,input,var,a[var],0,100,{"%"},controller(var),teal);
        }else g.text(r.x,r.cy()+5,k.name,paper,bold);
        int depth=page&&i<slotsId?variationId(current,i-base()):-1;
        if(depth>=0)pm::ui::pairedRow(r,true).paint(g,input,depth,a[depth],0,100,{"%"},controller(depth));
        auto dial=depth>=0?pm::ui::pairedRow(r,false):page?rowDial(r):playDial(j);
        dial.paint(g,input,i,a[i],k.low,k.high,units(i),controller(i),i==base()+ReleaseVar?teal:amber);
    }
}
