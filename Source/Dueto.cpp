// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "vendor/pulso/common/include/pm/vst3/identity.hpp"
#include "Engine.hpp"
#include <sstream>
#include "vendor/pulso/common/include/pm/midi/order.hpp"
START_NAMESPACE_DISTRHO
class Dueto final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::microphone;
    static constexpr unsigned fxStart=total;
    static constexpr unsigned modelStart=total+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots));
    Engine engine;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Dueto():Plugin(duetoexec::end,0,1) {
        engine.studio.options.setup(pm::model::bongo,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    // Transient DPF editor messages. There are no new persistent state keys.
    void setState(const char* key,const char* value) override{
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(!std::strcmp(key,"executionPreview")){
            duetoexec::Audition d;std::istringstream in(value);in>>d.part>>d.velocity;
            if(d.part<0||d.part>=maxSlots||d.velocity<1||d.velocity>127)return;
            d.recipe.bell=d.part==Campana;
            for(int f=0;f<duetoexec::Fields;f++){double x;if(!(in>>x)||!std::isfinite(x)||x<duetoexec::specs[f].lo||x>duetoexec::specs[f].hi)return;d.recipe.set(f,x);}
            std::string trailing;if(in>>trailing)return;engine.drafts.push(d);return;
        }
        strikeHand::Touch t;
        if(!std::strcmp(key,"handContact")&&t.decode(value,maxSlots,gestures::flat+Gestures::count)
           &&(t.art<strokes||(Gestures::drum(t.part)&&Gestures::direct(t.art))))
            engine.auditions.push(t);
    }
    const char* getLabel() const override{return "Dueto";}
    const char* getMaker() const override{return "Dueto";}
    const char* getLicense() const override{return "MIT";}
#ifdef DISTRHO_PLUGIN_TARGET_VST3
    const char* getName() const override {
        static const auto name = pm::vst3::display(DISTRHO_PLUGIN_NAME, getVersion());
        return name.data();
    }
    int64_t getUniqueId() const override {
        return pm::vst3::id(getVersion(), DISTRHO_PLUGIN_NUM_OUTPUTS > 2);
    }
#endif
    uint32_t getVersion() const override{return d_version(1,3,0);}
#ifdef DUETO_MULTI
    void initPortGroup(uint32_t i,PortGroup& g) override{
        const char* names[]={"Macho","Hembra","Campana","Room","Mic_B_1","Mic_B_2","Mic_B_3"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool,uint32_t i,AudioPort& p) override{
        char name[32];snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i,Parameter& a) override{
        if(i>=duetoexec::beaterFirst){auto s=duetoexec::beaterSpec(i);a.name=s.name;a.symbol=s.symbol;a.unit=s.unit;a.hints=kParameterIsAutomatable;a.ranges.min=s.low;a.ranges.max=s.high;a.ranges.def=s.start;return;}
        if(i>=duetoexec::first){
            char name[80],symbol[80];std::snprintf(name,sizeof name,"Execution data %u",i-duetoexec::first);std::snprintf(symbol,sizeof symbol,"execution_data_%u",i-duetoexec::first);
            a.name=name;a.symbol=symbol;a.hints=kParameterIsHidden;a.ranges.min=a.ranges.def=0;a.ranges.max=duetoexec::clean(i,16777215);return;
        }
        if(i>=modelStart){
            auto& control=a;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(i>=fxStart){
            auto& control=a;
            unsigned field=i-fxStart;
            [&]{
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            }();
            constexpr unsigned localStart=fxCount+pm::dsp::studio::globalCount;
            if(field>=localStart&&(field-localStart)/pm::dsp::studio::localCount<2&&
               (field-localStart)%pm::dsp::studio::localCount==pm::dsp::studio::elA)
                control.ranges.def=dueto::microphones::defaultElevation;
            return;
        }
        auto& executionParam=a;
#include "vendor/pulso/common/include/pm/play/parameter.inc"
        auto k=spec(i);
        char name[80],symbol[80];
        if(i>=Depths::route){
            int part=int(i)-Depths::route+1;
            snprintf(name,sizeof name,"Drum %d point shape",part);
            snprintf(symbol,sizeof symbol,"drum%d_point_shape",part);
        }else if(Depths::depth(i)){
            const char* extra[]={"Strike X","Strike Y","Velocity","Rotation","Spread"};
            int field=Depths::source(i),part=Depths::part(i)+1;
            snprintf(name,sizeof name,"Drum %d %s variation",part,field<stride?fields[field].name:extra[field-stride]);
            snprintf(symbol,sizeof symbol,"drum%d_depth_%d",part,field);
        }else if(i>=Gestures::total){
            int part=(i-Gestures::total)/3+1;
            snprintf(name,sizeof name,"Drum %d %s",part,k.name);
            snprintf(symbol,sizeof symbol,"drum%d_%s",part,k.symbol);
        }else if(Gestures::selector(i)){
            int drum=int(i)-gestureStart+1;
            snprintf(name,sizeof name,"%s Hand gesture",parts[drum-1]);
            snprintf(symbol,sizeof symbol,"drum%d_gesture",drum);
        }else if(i<slotsId){
            snprintf(name,sizeof name,"%s %s",parts[slotOf(i)],k.name);
            snprintf(symbol,sizeof symbol,"drum%d_%s",slotOf(i)+1,k.symbol);
        }else{
            snprintf(name,sizeof name,"%s",k.name);
            snprintf(symbol,sizeof symbol,"%s_%u",k.symbol,i);
        }
        a.name=name;a.symbol=symbol;a.unit=k.unit;
        a.hints=meter(i)?kParameterIsOutput|kParameterIsHidden:kParameterIsAutomatable;
        if((i>=globalEnd&&i<Gestures::total&&!Gestures::selector(i))||
           (i<slotsId&&i%stride==Art&&Gestures::drum(slotOf(i))))a.hints|=kParameterIsHidden;
        if(canonical::retired(i))a.hints=kParameterIsHidden;
        if(discrete(i))a.hints|=kParameterIsInteger;
        a.ranges.min=k.low;a.ranges.max=k.high;a.ranges.def=k.start;
        bool profile=i<slotsId&&i%stride==Profile;
        if(k.choices||profile){
            int n=int(k.high-k.low)+1;
            a.enumValues.count=n;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[n];a.enumValues.values=items;
            for(int j=0;j<n;j++){
                items[j].value=j+k.low;items[j].label=profile?drums[j+int(k.low)].name:k.choices[j];
            }
        }
    }
    float getParameterValue(uint32_t i) const override{
        if(i>=duetoexec::first)return engine.getParameterValue(i);
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.getParameterValue(i);}
    void setParameterValue(uint32_t i,float v) override{
        if(i>=duetoexec::first){engine.setParameterValue(i,v);return;}
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.setParameterValue(i,v);}
    void activate() override{engine.activate();}
    void run(const float** in,float** out,uint32_t n,const MidiEvent* events,uint32_t count) override{
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],n,0.f);
        auto& pos=getTimePosition();auto& b=pos.bbt;
        bool valid=b.valid&&b.ticksPerBeat>0;
        engine.run(in,out,n,midi.prepare(events,count),count,getSampleRate(),valid?b.beatsPerMinute:0,
            valid?(b.bar-1)*b.beatsPerBar+b.beat-1+b.tick/b.ticksPerBeat:0,pos.playing,engine.studio.options.grouped());
        if(engine.changes.any())for(int i=0;i<total;i++)
            if(engine.changes[i])requestParameterValueChange(i,engine.a[i]);
    }
};
Plugin* createPlugin(){return new Dueto;}
END_NAMESPACE_DISTRHO

