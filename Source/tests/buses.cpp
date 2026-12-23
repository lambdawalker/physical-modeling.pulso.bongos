// SPDX-License-Identifier: MIT
// Native Linux host. Pass the module file followed by its expected bus count.
#include <cassert>
#include <algorithm>
#include <string>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <dlfcn.h>
#include "travesty/factory.h"
#include "travesty/component.h"
#include "travesty/audio_processor.h"
#include "travesty/events.h"
#include "travesty/edit_controller.h"
static v3_param_id inputId;
static double inputValue;
static int pitch;
int main(int argc,char** argv){
    auto dll=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!dll){puts(dlerror());return 1;}
    assert(((bool(*)(void*))dlsym(dll,"ModuleEntry"))(dll));
    auto factory=((v3_plugin_factory_cpp**(*)())dlsym(dll,"GetPluginFactory"))();
    v3_class_info info{};
    assert((*factory)->v1.get_class_info(factory,0,&info)==0);
    v3_component_cpp** c=nullptr;
    assert((*factory)->v1.create_instance(factory,info.class_id,v3_component_iid,(void**)&c)==0);
    assert((*c)->base.initialize(c,nullptr)==0);
    auto& comp=(*c)->comp;
    int count=comp.get_bus_count(c,V3_AUDIO,V3_OUTPUT);
    printf("%s: %d buses\n",info.name,count);
    assert(count==atoi(argv[2]));
    v3_audio_processor_cpp** audio=nullptr;
    assert((*c)->query_interface(c,v3_audio_processor_iid,(void**)&audio)==0);
    auto& proc=(*audio)->proc;
    float buf[10][256]={};
    float* chans[10];
    for(int i=0;i<10;i++)chans[i]=buf[i];
    v3_audio_bus_buffers buses[5]={};
    for(int b=0;b<count;b++){
        v3_bus_info bus;
        assert(comp.get_bus_info(c,V3_AUDIO,V3_OUTPUT,b,&bus)==0&&bus.channel_count==2);
        assert(comp.activate_bus(c,V3_AUDIO,V3_OUTPUT,b,1)==0);
        buses[b].num_channels=2;buses[b].channel_buffers_32=&chans[b*2];
    }
    assert(comp.activate_bus(c,V3_EVENT,V3_INPUT,0,1)==0);
    v3_process_setup setup{0,0,256,48000};
    assert(proc.setup_processing(audio,&setup)==0);
    assert(comp.set_active(c,1)==0);
    assert(proc.set_processing(audio,1)==0);
    v3_event_list_cpp queue{};
    queue.list.get_event_count=[](void*)->uint32_t{return pitch?1:0;};
    queue.list.get_event=[](void*,int32_t,v3_event* e)->v3_result{
        *e={};e->type=V3_EVENT_NOTE_ON;e->note_on.pitch=pitch;e->note_on.velocity=.89f;
        e->note_on.note_id=-1;e->sample_offset=13;return 0;
    };
    v3_event_list_cpp* ptr=&queue;
    v3_process_context context{};context.sample_rate=48000;
    v3_process_data data{};data.nframes=256;data.outputs=buses;data.num_output_buses=count;data.input_events=(v3_event_list**)&ptr;data.ctx=&context;
    static v3_param_value_queue_cpp values{};
    static v3_param_value_queue_cpp* q=&values;
    values.queue.add_point=[](void*,int32_t,double x,int32_t* idx)->v3_result{
        assert(std::isfinite(x));if(idx)*idx=0;return 0;
    };
    v3_param_changes_cpp output{};
    v3_param_changes_cpp* op=&output;
    output.changes.add_param_data=[](void*,const v3_param_id*,int32_t* idx){
        if(idx)*idx=0;
        return (v3_param_value_queue**)&q;
    };
    data.output_params=(v3_param_changes**)&op;
    for(int d=0;d<2;d++){
        double en[5]={},peak=0;
        for(int j=0;j<510;j++){
            pitch=j?0:36+d*12;
            for(auto& channel:buf)std::fill_n(channel,256,.125f);
            assert(proc.process(audio,&data)==0);
            for(int b=0;b<count;b++)for(int f=0;f<256;f++)for(int side=0;side<2;side++){
                float x=buf[2*b+side][f];
                assert(std::isfinite(x)&&abs(x)<1.0001);
                if(!d&&!j&&f<13)assert(x==0);
                en[b]+=x*x;
                if(!b)peak=std::max(peak,double(std::abs(x)));
            }
        }
        printf("Drum %d energy",d+1);
        for(int b=0;b<count;b++)printf(" %.6g",en[b]);
        puts("");
        // Bounded physical contacts have a lower level than the retired recipes.
        // Require audible output as well as nonzero energy, independent of tail length.
        assert(en[0]>.05&&peak>.01);
        for(int b=1;b<count;b++)assert(en[b]==0); // One mix by default
    }
    if(count>1){
        // Exercise real host automation: disabled split outputs and muted mic
        // lanes must overwrite a dirty host buffer, not depend on zero fill.
        v3_tuid controllerId{};assert(comp.get_controller_class_id(c,controllerId)==0);
        v3_edit_controller_cpp** controller=nullptr;
        bool separate=(*c)->query_interface(c,v3_edit_controller_iid,(void**)&controller)!=0;
        if(separate){assert((*factory)->v1.create_instance(factory,controllerId,v3_edit_controller_iid,(void**)&controller)==0);assert((*controller)->base.initialize(controller,nullptr)==0);}
        int defaults=0,profiles=0;
        for(int i=0;i<(*controller)->ctrl.get_parameter_count(controller);i++){
            v3_param_info parameter{};assert((*controller)->ctrl.get_parameter_info(controller,i,&parameter)==0);
            std::string title;for(auto letter:parameter.title){if(!letter)break;title+=char(letter);}
            if(title=="Macho Profile"||title=="Hembra Profile"){
                const double base=title=="Macho Profile"?0:16;
                auto plain=[&](double normalized){return (*controller)->ctrl.normalised_parameter_to_plain(controller,parameter.param_id,normalized);};
                assert(plain(0)==base&&plain(1)==base+16);
                assert(plain(parameter.default_normalised_value)==base+14);
                profiles++;
            }
            if(title=="Pickup 1 Elevation"||title=="Pickup 2 Elevation"){
                double value=(*controller)->ctrl.normalised_parameter_to_plain(controller,parameter.param_id,parameter.default_normalised_value);
                assert(std::abs(value-65)<1e-5);defaults++;
            }
        }assert(defaults==2&&profiles==2);
        v3_param_value_queue_cpp incoming{};v3_param_value_queue_cpp* iq=&incoming;
        incoming.queue.get_param_id=[](void*){return inputId;};
        incoming.queue.get_point_count=[](void*){return int32_t(1);};
        incoming.queue.get_point=[](void*,int32_t,int32_t* frame,double* value)->v3_result{*frame=0;*value=inputValue;return 0;};
        static v3_param_value_queue_cpp** activeQueue;activeQueue=&iq;
        v3_param_changes_cpp changes{};v3_param_changes_cpp* changePointer=&changes;
        changes.changes.get_param_count=[](void*){return int32_t(1);};
        changes.changes.get_param_data=[](void*,int32_t){return (v3_param_value_queue**)activeQueue;};
        auto set=[&](const char* name,double plain){
            bool found=false;v3_param_info parameter{};
            for(int i=0;i<(*controller)->ctrl.get_parameter_count(controller);i++){
                assert((*controller)->ctrl.get_parameter_info(controller,i,&parameter)==0);
                std::string title;for(auto letter:parameter.title){if(!letter)break;title+=char(letter);}
                if(title==name){inputId=parameter.param_id;found=true;break;}
            }
            assert(found);inputValue=(*controller)->ctrl.plain_parameter_to_normalised(controller,inputId,plain);
            data.input_params=(v3_param_changes**)&changePointer;pitch=0;
            for(auto& channel:buf)std::fill_n(channel,256,.125f);
            assert(proc.process(audio,&data)==0);data.input_params=nullptr;
        };
        // Select the second pair by host values, then play both open tones.
        set("Macho Profile",16);set("Hembra Profile",32);
        for(int part=0;part<2;++part){
            double energy=0;
            for(int j=0;j<100;++j){
                pitch=j?0:36+part*12;
                assert(proc.process(audio,&data)==0);
                for(int side=0;side<2;++side)for(float x:buf[side])energy+=x*x;
            }
            assert(std::isfinite(energy)&&energy>1);
        }
        for(const char* name:{"Macho Mute","Hembra Mute"})set(name,1);
        for(int routing:{0,2}){
            set("Pulso Routing",routing);
            for(int b:{0,1,3,4})for(int side=0;side<2;side++)for(float sample:buf[2*b+side])assert(sample==0);
        }
        if(separate)assert((*controller)->base.terminate(controller)==0);(*controller)->unref(controller);
        std::puts("Dirty host buffers: split-off and muted mic lanes overwritten");
    }
    assert(proc.set_processing(audio,0)==0);
    assert(comp.set_active(c,0)==0);
    (*audio)->unref(audio);
    assert((*c)->base.terminate(c)==0);
    (*c)->unref(c);
    (*factory)->unref(factory);
    assert(((bool(*)())dlsym(dll,"ModuleExit"))());
    dlclose(dll);
}

