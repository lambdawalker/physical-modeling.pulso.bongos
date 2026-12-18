// SPDX-License-Identifier: MIT
// Render stereo 48 kHz interleaved float32 to stdout. Stdin rows are
// sample offset, status byte, note/controller, velocity/value (decimal).
#include "Engine.hpp"
#include <memory>
#include <cstdlib>
struct Event {unsigned frame;unsigned char data[3];unsigned size=3;};
int main(int argc,char** argv){
    auto engine=std::make_unique<Engine>();
    int frames=argc>1?std::atoi(argv[1]):48000;
    if(argc>2){
        int id=std::clamp(std::atoi(argv[2]),0,pairCount-1);
        engine->setParameterValue(Profile,id);
        engine->setParameterValue(stride+Profile,id+pairCount);
        if(argc>4)engine->setParameterValue(2*stride+Profile,bellBase+std::atoi(argv[4]));
    }
    if(argc>3){
        for(int b=0;b<maxSlots;b++){
            for(int i=VTune;i<=VVolume;i++)engine->setParameterValue(baseFor(b)+i,0);
            engine->setParameterValue(baseFor(b)+Pan,0);
            engine->setParameterValue(baseFor(b)+ReleaseVar,0);
        }
        for(int i:{int(Coupling),int(Accent),int(Drift),int(Fatigue),int(Room),int(ReleaseVar)})engine->setParameterValue(i,0);

    }
    engine->activate();
    std::vector<Event> events;
    unsigned t,s,k,v;
    while(std::scanf("%u%u%u%u",&t,&s,&k,&v)==4)events.push_back({t,{(unsigned char)s,(unsigned char)k,(unsigned char)v}});
    unsigned j=0;
    for(int f=0;f<frames;f+=256){
        float l[256],r[256],stereo[512];float* out[]={l,r};
        unsigned end=j,n=std::min(256,frames-f);
        while(end<events.size()&&events[end].frame<f+n)events[end++].frame-=f;
        engine->run(nullptr,out,n,j==end?nullptr:&events[j],end-j);
        for(unsigned i=0;i<n;i++){stereo[2*i]=l[i];stereo[2*i+1]=r[i];}
        std::fwrite(stereo,sizeof(float),2*n,stdout);
        j=end;
    }
}
