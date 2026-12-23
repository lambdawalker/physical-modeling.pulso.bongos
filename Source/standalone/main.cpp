// SPDX-License-Identifier: MIT
#include <random>
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <vector>
#include <cstring>
#include <cstdio>
#include "voice.inc"
#include "../Art.hpp"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "vendor/pulso/common/include/pm/ui/file_drag.hpp"
using MidiDrag = pm::ui::FileDrag;
#include "Panel.hpp"
static Workshop wk;
#include "font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
#include "midi.hpp"
using namespace dueto;
static Dueto synth;
static SDL_AudioDeviceID device;
static MidiEvent queue[128];
static unsigned queued;
static float level;
static void audio(void*,Uint8* data,int bytes){
    float* out=(float*)data;
    int frames=bytes/sizeof(float)/2;
    for(int offset=0;offset<frames;offset+=512){
        float left[512],right[512];float* stereo[]={left,right};
        int n=std::min(512,frames-offset);
        synth.run(nullptr,stereo,n,queue,queued);queued=0;
        for(int i=0;i<n;i++){
            *out++=left[i];*out++=right[i];
            level=std::max(level,std::abs(left[i]));
        }
    }
}
#include "SoftwareCanvas.hpp"
#include <pm/ui/sdl_workspace.hpp>
#include <pm/ui/native_software.inc>
#include "../Workspace.inc"
static pm::ui::SdlWorkspace workspace{makeWorkspace()};
static pm::ui::NativeSoftwareBrush composed;
static SoftwareCanvas display;
static SDL_Window* window;
void trigger(int note,int velocity){
    SDL_LockAudioDevice(device);
    if(queued<128)queue[queued++]={0,3,{144,(uint8_t)note,(uint8_t)velocity}};
    SDL_UnlockAudioDevice(device);
}
void draw(){
    auto surface=SDL_GetWindowSurface(window);
    if(!surface||surface->w<2||surface->h<2)return;
    Canvas canvas{surface->w,surface->h};
    wk.scene(wk.pose);
    auto& native=workspace.native;
    configureWorkspace(native,wk,canvas);
    populateWorkspace(native,wk);
    display.paint(native.visible?native.rasterView<Canvas>():canvas,wk,wk.pose,-1,wk.threeD);
    if(native.visible)composed.compose(native,display,wk.input);
    auto& screen=native.visible?composed.screen:display.screen;
    SDL_Rect dst{native.visible?0:canvas.x(),native.visible?0:canvas.y(),screen.w,screen.h};
    if(screen.w!=surface->w||screen.h!=surface->h)SDL_FillRect(surface,nullptr,0);
    auto src=SDL_CreateRGBSurfaceWithFormatFrom(screen.data.data(),screen.w,screen.h,32,screen.w*4,SDL_PIXELFORMAT_RGB888);
    if(!src)return;
    SDL_BlitSurface(src,nullptr,surface,&dst);
    SDL_FreeSurface(src);
    SDL_UpdateWindowSurface(window);
}
int main(int argc,char** argv){
    bool test=argc>1&&!strcmp(argv[1],"--test");
    SDL_SetMainReady();
#ifdef _WIN32
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING,"1");
#endif
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER))return 1;
    window=SDL_CreateWindow("Dueto   /   Bongos",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,Canvas::width,Canvas::height,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if(!window)return 2;
    SDL_SetWindowMinimumSize(window,pm::ui::NativeWorkspace::minimumWidth,pm::ui::NativeWorkspace::minimumHeight);
    SDL_AudioSpec format{};format.freq=48000;format.channels=2;format.format=AUDIO_F32SYS;format.samples=256;format.callback=audio;
    synth.studio.options.setup(pm::model::bongo,total+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots)));
    synth.activate();
    device=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
    if(!device){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Audio unavailable",SDL_GetError(),window);return 3;}
    openMidi();SDL_PauseAudioDevice(device,0);
    bool running=true;
    Uint32 last=0,next=0;
    int testIndex=0;
    wk.studioPanel.standalone=true;
    auto write=[&](int i,float v){
        if(i>=duetoexec::first&&i<duetoexec::end){wk.executionData[i-duetoexec::first]=duetoexec::clean(i,v);SDL_LockAudioDevice(device);synth.setParameterValue(i,v);SDL_UnlockAudioDevice(device);wk.dirty=true;return;}
        if(wk.studioPanel.modelChange(i,v)){
            SDL_LockAudioDevice(device);
            synth.studio.options.set(i-wk.studioPanel.options.base,v);
            SDL_UnlockAudioDevice(device);
            wk.dirty=true;return;
        }
        if(i>=total){
            int field=i-total;
            wk.studioPanel.values.set(field,v,pm::dsp::studio::microphone);
            SDL_LockAudioDevice(device);synth.studio.set(field,v,pm::dsp::studio::microphone);SDL_UnlockAudioDevice(device);
            wk.dirty=true;return;
        }
        if(i==ClockMode&&v==2)v=0;
        v=clean(i,v);
        wk.feedback(i,v);
        SDL_LockAudioDevice(device);synth.setParameterValue(i,v);SDL_UnlockAudioDevice(device);
    };
    auto flushContact=[&]{
        if(wk.keyEditor.audition){wk.keyEditor.audition=false;auto& d=wk.keyEditor.draft;synth.drafts.push({d.part,112,d.recipe});}
        if(wk.sendTouch){synth.auditions.push(wk.pending);wk.sendTouch=false;}
    };
    auto play=[&](int n){
        flushContact();
        if(n<0)return;
        int k=n>=128?n-128:noteForAction(n);
        auto route=wk.book().route(k);
        if(route.silent())return;
        int part=route.assigned()?route.part:n<phraseBase?n/12:-1;
        if(part>=0){
            if(route.assigned()){wk.current=part;wk.rackSlots.reveal(part);wk.dirty=true;}
            else wk.select(part);
        }
        int velocity=part>=0?wk.surfaces[part].velocity:108;
        trigger(k,velocity);
    };
    while(running){
        pollMidi();
        if(test&&SDL_GetTicks()>=next){
            if(testIndex==5)break;
            postNote(36+testIndex++,108);next=SDL_GetTicks()+240;
        }
        SDL_Event e;
        if(wk.studioPanel.inspecting()||(wk.studioPanel.expanded&&wk.studioPanel.open&&wk.studioPanel.sectionIndex==3)){
            SDL_LockAudioDevice(device);
            for(int j=pm::model::fields;j<pm::model::count;++j)
                wk.studioPanel.options.v[j]=synth.studio.options.v[j];
            SDL_UnlockAudioDevice(device);
            wk.studioPanel.phase=.005*SDL_GetTicks();wk.dirty=true;
        }
        if(SDL_WaitEventTimeout(&e,9)){
            pm::ui::DialModifiers modifiers(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT&&(SDL_GetModState()&KMOD_SHIFT));
            if(e.type==SDL_DROPFILE){
                synth.studio.measured.load(e.drop.file,48000);
                SDL_free(e.drop.file);continue;
            }
            if(workspace.route(window,e,wk,configureWorkspace,write,
                [&](bool all){wk.randomizeDrums(all,write);},[](int){},wk.dirty))e.type=SDL_FIRSTEVENT;
            if(e.type==SDL_MOUSEBUTTONDOWN&&workspace.native.visible&&ui::tabs.contains(e.button.x,e.button.y)){
                workspace.native.state.all=false;workspace.native.state.search.clear();
            }
            if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){wk.studioPanel.blur();wk.keyEditor.drag=-1;}
            if(e.type==SDL_KEYDOWN&&!wk.input.active()&&wk.stripVisible()&&
               !(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))&&
               wk.studioPanel.key(wk.pose,wk.threeD,e.key.keysym.sym==SDLK_HOME,
                    pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write)){
                wk.dirty=true;
            }else if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&
                     wk.studioPanel.mouse(wk.micStrip(),wk.stripVisible(),wk.threeD,
                         e.button.x,e.button.y,e.type==SDL_MOUSEBUTTONDOWN,e.button.button==SDL_BUTTON_MIDDLE,
                         SDL_GetModState()&KMOD_SHIFT,SDL_GetModState()&KMOD_CTRL,write)){
                if(e.type==SDL_MOUSEBUTTONDOWN)wk.input.cancel();
                wk.dirty=true;
            }else if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.button==SDL_BUTTON_MIDDLE&&wk.middleMouse(e.button.x,e.button.y,e.type==SDL_MOUSEBUTTONDOWN)){
                wk.dirty=true;
            }else if(e.type==SDL_MOUSEMOTION&&wk.studioPanel.move(wk.pose,e.motion.x,e.motion.y,write)){
                wk.dirty=true;
            }else switch(e.type){
            case SDL_QUIT:running=false;break;
            case SDL_WINDOWEVENT:
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){wk.input.cancel();wk.drag=Workshop::Idle;wk.target=-1;wk.dirty=true;}

                if(e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED||e.window.event==SDL_WINDOWEVENT_EXPOSED||
                   e.window.event==SDL_WINDOWEVENT_DISPLAY_CHANGED)wk.dirty=true;
                break;
            case SDL_USEREVENT+1:{
                int d=e.user.code;SDL_LockAudioDevice(device);
                if(queued<128)queue[queued++]={0,3,{(uint8_t)d,(uint8_t)(d>>8),(uint8_t)(d>>16)}};
                SDL_UnlockAudioDevice(device);break;}
            case SDL_USEREVENT:trigger(e.user.code/128,e.user.code%128);break;
            case SDL_KEYDOWN:{
                if(e.key.repeat&&e.key.keysym.sym==SDLK_SPACE&&wk.keyEditor.open()&&!wk.keyEditor.editName)break;
                if(wk.input.active()||wk.keyEditor.open()){
                    if(!(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)))
                        wk.type(pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write);
                    wk.dirty=true;break;
                }
                int key=e.key.keysym.sym;
                if(key==SDLK_LEFT||key==SDLK_RIGHT)wk.loadProfile(stepProfile(int(wk.values()[Profile]),key==SDLK_LEFT?-1:1),write);
                if(key==SDLK_ESCAPE){
                    if(wk.picking){wk.picking=false;wk.dirty=true;}else running=false;
                }
                if(!e.key.repeat&&!(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI)))play(wk.letter(key));
                break;}
            case SDL_MOUSEBUTTONDOWN:{
                int x=e.button.x,y=e.button.y,tag=-1;
                if((SDL_GetModState()&KMOD_CTRL)&&e.button.button==SDL_BUTTON_LEFT&&wk.editKey(x,y))break;
                if(wk.threeD&&!wk.picking&&!wk.keyEditor.open()&&ui::stage.contains(x,y))tag=wk.hitTest(x,y);
                play(wk.down(x,y,e.button.button==3,tag,write));break;}
            case SDL_MOUSEBUTTONUP:
                play(wk.up(e.button.x,e.button.y,write));break;
            case SDL_MOUSEMOTION:
                wk.move(e.motion.x,e.motion.y,write);break;
            case SDL_MOUSEWHEEL:{
                int x=workspace.wheelX,y=workspace.wheelY;
                double delta=e.wheel.y?e.wheel.y:e.wheel.x;
                if(!wk.keyEditor.scroll(x,y,delta,SDL_GetModState()&KMOD_CTRL,SDL_GetModState()&KMOD_SHIFT,wk.book()))wk.wheel(x,y,delta);wk.dirty=true;break;}
            }
        }
        flushContact();
        wk.dragFile.poll();
        if(SDL_GetTicks()-last<25)continue;
        last=SDL_GetTicks();
        SDL_LockAudioDevice(device);
        int prev=int(wk.a[ccMeter]);
        for(int i=0;i<total;i++){
            if(i>=globalEnd&&i<ccMeter)continue;
            wk.feedback(i,synth.getParameterValue(i));
        }
        SDL_UnlockAudioDevice(device);
        if(prev!=int(wk.a[ccMeter]))wk.learnCC(write);
        if(wk.dirty||wk.moving()||wk.fading){
            draw();wk.fading=wk.moving();wk.dirty=false;
        }
    }
    closeMidi();SDL_CloseAudioDevice(device);
    if(test)SDL_SaveBMP(SDL_GetWindowSurface(window),"Dueto-test.bmp");
    SDL_DestroyWindow(window);SDL_Quit();
    if(test&&(!workspace.native.visible||!workspace.native.browsing()||workspace.native.filtered.empty())){
        SDL_Log("Native workspace did not render its control catalog");
        return 5;
    }
    return test&&(!(level>.01f&&level<=1)||testIndex!=5)?4:0;
}
