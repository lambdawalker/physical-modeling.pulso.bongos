// SPDX-License-Identifier: MIT
// Included in Workshop. Files and MIDI drags are confined to the editor.
MidiDrag dragFile;
int slot=1,learn=-1,ccCursor=0;
const char* message="Kits and MIDI in ~/.dueto";
char file[2160]{};
bool path(const char* stem,const char* ext){
#ifdef _WIN32
    auto home=std::getenv("USERPROFILE");
#else
    auto home=std::getenv("HOME");
#endif
    if(!home||std::strlen(home)>2000){message="No home folder";return false;}
    char dir[2070];snprintf(dir,sizeof dir,"%s/.dueto",home);
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir,0700);
#endif
    snprintf(file,sizeof file,"%s/%s%d.%s",dir,stem,slot,ext);
    return true;
}
template<class Write>void kit(int j,Write write){
    if(j==0){slot=slot%8+1;return;}
    if(j==4){learn=learn==-1?-2:-1;message=learn==-1?"Learn cancelled":"Touch a parameter, then move a controller";return;}
    if(j==5){for(int i=mapStart;i<ccMeter;i++)write(i,0);learn=-1;message="Mappings cleared";return;}
    if(j==6){write(Lefty,1-a[Lefty]);return;}
    if(j==7){write(GMMode,1-a[GMMode]);return;}
    if(j==10){recordSurface();return;}
    if(j==8||j==9||j==11){
        const int pair=j==8?solDeCuba:j==11?solDeCuba2:0;
        for(int i=0;i<globalEnd;i++)if(!meter(i))write(i,spec(i,pair).start);
        for(int i=gridStart;i<mapStart;i++)write(i,0);
        for(int i=gestureStart;i<total;i++)write(i,spec(i).start);
        for(int i=duetoexec::first;i<duetoexec::end;i++)write(i,0);
        message=j==8?"Sol de Cuba 1 loaded":j==11?"Sol de Cuba 2 loaded":"Studio II loaded";
        current=0;reveal();return;
    }
    if(j==3){write(FactoryCC,1-a[FactoryCC]);return;}
    if(!path("kit","txt"))return;
    FILE* f=std::fopen(file,j==1?"w":"r");
    if(!f){message="Slot missing or unavailable";return;}
    if(j==1){
        std::fprintf(f,"DUETO 9\n");
        for(int i=0;i<ccMeter;i++)std::fprintf(f,"%.9g\n",meter(i)?0:a[i]);
        for(int i=gestureStart;i<total;i++)std::fprintf(f,"%.9g\n",a[i]);
        for(float value:executionData)std::fprintf(f,"%.9g\n",value);
        bool failed=std::ferror(f);
        message=std::fclose(f)||failed?"Could not save kit":"Kit saved";return;
    }
    std::array<float,total> data{};
    std::array<float,duetoexec::end-duetoexec::first> canonicalData{};
    int version=0;
    bool valid=std::fscanf(f,"DUETO %d",&version)==1&&(version>=7&&version<=9);
    // Older kits stored Macho first. Move per-body settings and edited
    // steps together. Explicit key overrides retain their chosen instrument.
    auto destination=[version](int i){
        if(version>=9)return i;
        auto swapBlock=[i](int start,int size){return i+(i-start<size?size:-size);};
        if(i<slotsId)return swapBlock(0,stride);
        if(i>=gridStart&&i<mapStart)return swapBlock(gridStart,32);
        if(Gestures::selector(i))return swapBlock(gestureStart,1);
        if(i>=Gestures::end&&i<Gestures::total)return swapBlock(Gestures::end,2);
        if(i>=Gestures::total&&i<Depths::first)return swapBlock(Gestures::total,3);
        if(Depths::depth(i))return swapBlock(Depths::first,Depths::size);
        if(i>=Depths::route&&i<Executions::first)return swapBlock(Depths::route,1);
        return i;
    };
    auto readField=[&](int i){
        const int id=destination(i);
        float& v=data[id];
        if(std::fscanf(f,"%f",&v)!=1||!std::isfinite(v))return false;
        if(version==7&&id==baseFor(Macho)+Profile&&v>=16)return false;
        if(version==7&&id==baseFor(Hembra)+Profile)v+=profileBase(Hembra)-16;
        if(clean(id,v)!=v)return false;
        if(version<9&&i>=mapStart&&i<ccMeter&&v>=128){
            int target=int(v)/128-1;
            v+=128*(destination(target)-target);
        }
        return true;
    };
    for(int i=0;i<ccMeter&&valid;i++)valid=readField(i);
    for(int i=gestureStart;i<total&&valid;i++)valid=readField(i);
    for(int i=duetoexec::first;i<duetoexec::end&&valid;i++)valid=std::fscanf(f,"%f",&canonicalData[i-duetoexec::first])==1&&duetoexec::clean(i,canonicalData[i-duetoexec::first])==canonicalData[i-duetoexec::first];
    if(valid&&version<9){
        auto flip=[](float& code){if(code>=2&&code<34)code+=code<18?16:-16;};
        for(int i=pm::play::Book::keys;i<pm::play::Book::profiles;i++)flip(data[Executions::first+i]);
        for(int l=5;l<13;l++)for(int n=0;n<128;n++)
            flip(canonicalData[duetoexec::layoutId(l,n)-duetoexec::first]);
    }
    char trailing;if(valid&&std::fscanf(f," %c",&trailing)==1)valid=false;
    std::fclose(f);
    if(!valid){message="Invalid kit";return;}
    for(int i=0;i<ccMeter;i++)if(!meter(i))write(i,data[i]);
    for(int i=gestureStart;i<total;i++)write(i,data[i]);
    for(int i=duetoexec::first;i<duetoexec::end;i++)write(i,canonicalData[i-duetoexec::first]);
    reveal();message="Kit loaded";
}
int controller(int i)const{
    for(int n=mapStart;n<ccMeter;++n)if(mapTarget(int(a[n]))==i)return int(a[n])%128;
    int part=slotOf(i);
    if(Gestures::selector(i))return mapped(a,i-gestureStart,gestures::cc)==i?gestures::cc:-1;
    for(auto m:factory)if(mapped(a,part<0?current:part,m.cc)==i)return m.cc;
    return -1;
}
template<class Write>void assign(int i,int cc,Write write){
    pm::ui::assignCC(a,mapStart,ccMeter,ccCursor,i,i,cc,mapTarget,write);
    learn=-1;message=cc<0?"Controller reset":"Controller assigned";
}
template<class Write>void learnCC(Write write){
    if(learn<0)return;
    int k=(int(a[ccMeter])/128)%128,i=learn;
    if(k>=120)return;
    assign(i,k,write);
    write(i,ccValue(i,int(a[ccMeter])%128));
}
void saveMidi(){
    if(!path("groove","mid"))return;
    struct Note{int tick,key,velocity;};
    std::vector<Note> notes;
    for(int b=0;b<slots(a);b++)for(int j=0;j<32;j++){
        Step h=score(a,-1,b,j);
        if(!h.velocity)continue;
        int tick=int(std::lround(120*stepTime(a,h,b,j,a[Bpm])));
        // Offset zero follows the live selector. Use the explicit open key
        // in exported grooves so a later selector change cannot alter them.
        int key=actionKey(b,h.art);
        notes.push_back({tick,key,h.velocity+128*b});notes.push_back({std::min(3840,tick+38),key,128*b});
    }
    std::stable_sort(notes.begin(),notes.end(),[](auto x,auto y){return x.tick<y.tick;});
    using Byte=unsigned char;
    int tempo=int(60000000/a[Bpm]);
    std::vector<Byte> track={0,255,81,3,Byte(tempo>>16),Byte(tempo>>8),Byte(tempo)};
    auto delta=[&](int t){if(t>=128)track.push_back(128+(t>>7));track.push_back(t&127);};
    int prev=0;
    for(auto n:notes){
        delta(n.tick-prev);prev=n.tick;
        track.push_back(144+n.velocity/128);track.push_back(n.key);track.push_back(n.velocity%128);
    }
    delta(3840-prev);track.insert(track.end(),{255,47,0});
    unsigned n=track.size();
    Byte head[]={'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k',0,0,Byte(n>>8),Byte(n)};
    message="Could not write MIDI";
    if(auto f=std::fopen(file,"wb")){
        bool ok=std::fwrite(head,1,sizeof head,f)==sizeof head&&std::fwrite(track.data(),1,n,f)==n;
        if(!std::fclose(f)&&ok){message="MIDI saved in ~/.dueto";dragFile.start(file);}
    }
}

