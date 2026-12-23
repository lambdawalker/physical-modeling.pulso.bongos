// SPDX-License-Identifier: MIT
#include <random>
#include "DistrhoUI.hpp"
#ifdef PULSO_BROWSER_UI
#include "studio-panels.hpp"
#include "execution-editor.hpp"
#endif
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/performance.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/gestures.hpp"
#include "vendor/pulso/common/include/pm/ui/hand_surface.hpp"
#include "vendor/pulso/common/include/pm/ui/piano.hpp"
#include <vector>
#ifdef DUETO_PORTABLE_UI
#include "Art.hpp"
#include "standalone/font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
// Define pm::ui beside the shared controls, before entering the DPF namespace.
#include "vendor/pulso/common/include/pm/ui/software_surface.inc"
#else
#include "Scene.hpp"
#endif
#include <chrono>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "vendor/pulso/common/include/pm/ui/file_drag.hpp"
using MidiDrag = pm::ui::FileDrag;
#include <cstdio>
#include <sstream>
#include "ExecutionEditor.hpp"

#ifndef PULSO_BROWSER_UI
#include <pm/ui/native_workspace.hpp>
#ifdef DUETO_PORTABLE_UI
#include <pm/ui/native_software.inc>
#else
#include <pm/ui/native_cairo.hpp>
#endif
#endif

START_NAMESPACE_DISTRHO
namespace {
#include "Patterns.hpp"
#include "Panel.hpp"
using namespace dueto;
using Clock=std::chrono::steady_clock;
#ifdef DUETO_PORTABLE_UI
#include "SoftwareCanvas.hpp"
#else
Renderer renderer;
struct CairoPainter final : ui::Painter {
    cairo_t* c;
    explicit CairoPainter(cairo_t* context):c(context){}
    void color(unsigned rgb){
        cairo_set_source_rgb(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
    }
    void tint(ui::Rect r,unsigned rgb,int opacity) override {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,opacity/255.);
        cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);
    }
    void fill(ui::Rect r,unsigned rgb,int radius=0) override {
        if(r.w<=0||r.h<=0)return;
        color(rgb);
        if(radius<=0)cairo_rectangle(c,r.x,r.y,r.w,r.h);
        else{
            double rad=std::min(double(radius),.5*std::min(r.w,r.h));
            constexpr double halfPi=1.5707963267948966;
            cairo_new_sub_path(c);
            cairo_arc(c,r.x+r.w-rad,r.y+rad,rad,-halfPi,0);
            cairo_arc(c,r.x+r.w-rad,r.y+r.h-rad,rad,0,halfPi);
            cairo_arc(c,r.x+rad,r.y+r.h-rad,rad,halfPi,2*halfPi);
            cairo_arc(c,r.x+rad,r.y+rad,rad,2*halfPi,3*halfPi);
            cairo_close_path(c);
        }
        cairo_fill(c);
    }
    void line(int x,int y,int x2,int y2,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_move_to(c,x,y);cairo_line_to(c,x2,y2);cairo_stroke(c);
    }
    void arc(int x,int y,int r,double from,double to,unsigned rgb,double weight) override {
        color(rgb);cairo_set_line_width(c,weight);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
        cairo_new_sub_path(c);cairo_arc(c,x,y,r,from,to);cairo_stroke(c);
    }
    void font(ui::Type type){
        cairo_select_font_face(c,type==ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                               type==ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(c,ui::sizes[type]);
    }
    int measure(const char* s,ui::Type type) override {
        font(type);
        cairo_text_extents_t extents{};
        cairo_text_extents(c,s,&extents);
        return int(std::lround(extents.x_advance));
    }
    void text(int x,int y,const char* s,unsigned rgb,ui::Type type=ui::regular) override {
        font(type);color(rgb);cairo_move_to(c,x,y);cairo_show_text(c,s);
    }
    void backdrop(){
        auto r=ui::stage;
        double x=r.x+r.w*.49,y=r.y+r.h*.41;
        auto grad=cairo_pattern_create_radial(x,y,0,x,y,r.w*.6);
        cairo_pattern_add_color_stop_rgb(grad,0,17/255.,35/255.,42/255.);
        cairo_pattern_add_color_stop_rgb(grad,1,8/255.,13/255.,16/255.);
        cairo_set_source(c,grad);cairo_rectangle(c,r.x,r.y,r.w,r.h);
        cairo_fill(c);cairo_pattern_destroy(grad);
    }
};
#endif
class Editor final : public UI {
    Canvas view() const {return {int(getWidth()),int(getHeight())};}
#ifndef PULSO_BROWSER_UI
    pm::ui::NativeWorkspace native{{650,66,470,518},{16,84,628,42},{16,126,628,446},584,42,true};
#ifdef DUETO_PORTABLE_UI
    pm::ui::NativeSoftwareBrush nativeOutput;
#endif
    void syncNative(){
        native.setView(view(),wk.stripVisible()&&!wk.studioPanel.open);
    }
    void refreshNative(){
        native.catalog.clear();
        const int page=wk.page;
        for(wk.page=0;wk.page<8;++wk.page)for(int i:wk.shown()){
            auto k=spec(i);
            if(canonical::retired(i)||!k.name||i==ClockMode||i==Preset||i==custom)continue;
            int v=i<slotsId?variationId(wk.current,i-wk.base()):-1;
            if(wk.page==0&&i<slotsId)v=i+VTune-Tune;
            if(v>=0&&canonical::retired(v))v=-1;
            pm::ui::NativeControl c{i,v,wk.controller(i),v>=0?wk.controller(v):-1,k.name,Workshop::names[wk.page],{},wk.a[i],k.low,k.high,k.start,v>=0?wk.a[v]:0,wk.units(i)};
            if(k.choices){c.discrete=true;c.choice=k.choices[int(wk.a[i])];}
            native.add(std::move(c));
        }
        wk.page=page;
        native.filter();
    }
#endif
    Workshop wk;
    Pose& pose=wk.pose;
    bool& threeD=wk.threeD;
    bool& dirty=wk.dirty;
    int active=-1,learning=0,editing=-1;
    bool held[phraseBase+6]{},spaceHeld=false;
    Clock::time_point lastFrame{};
#ifdef DUETO_PORTABLE_UI
    SoftwareCanvas display;
#else
    Renderer::Surface viewport;
    std::vector<uint32_t> pixels;
    bool available=false;
#endif

    int studioEdit=-1;
    void endStudio(){
        if(studioEdit>=0)editParameter(studioEdit,false);
        studioEdit=-1;
    }
    void writeStudio(int i,float v){
        if(studioEdit!=i){endStudio();editParameter(i,true);studioEdit=i;}
        parameterChanged(i,v);setParameterValue(i,v);
        if(wk.studioPanel.drag<0)endStudio();
    }
    void parameterChanged(uint32_t i,float value) override {
        if(i>=duetoexec::first&&i<duetoexec::end){wk.executionData[i-duetoexec::first]=duetoexec::clean(i,value);dirty=true;repaint();return;}
        auto& model=wk.studioPanel;
        if(model.modelChange(i,value)){

            if(i<unsigned(model.options.base+pm::model::fields)||model.open){dirty=true;repaint();}
            return;
        }
        if(i>=total){
            wk.studioPanel.values.set(i-total,value,pm::dsp::studio::microphone);
            dirty=true;repaint();return;
        }
        if(i>=total)return;
        wk.feedback(i,clean(i,value+hostOffset(i)));
    }
    void finish(){
        if(editing>=0){editParameter(editing,false);editing=-1;}
    }
    void write(int i,float v){
        if(i>=duetoexec::first&&i<duetoexec::end){editParameter(i,true);parameterChanged(i,v);setParameterValue(i,duetoexec::clean(i,v));editParameter(i,false);return;}
        float value=clean(i,v);
        if(wk.a[i]==value)return;
        bool drag=wk.drag==Workshop::Parameter||wk.drag==Workshop::Timing||wk.drag==Workshop::Velocity;
        if(editing!=i){
            finish();editParameter(i,true);editing=i;
        }
        wk.feedback(i,value);setParameterValue(i,value-hostOffset(i));
#ifndef PULSO_BROWSER_UI
        drag=drag||native.dragActive();
#endif
        if(!drag)finish();
    }
    void flushContact(){
        if(wk.keyEditor.audition){
            wk.keyEditor.audition=false;auto& d=wk.keyEditor.draft;std::ostringstream out;out<<d.part<<" "<<112;
            for(double v:d.recipe.v)out<<" "<<v;setState("executionPreview",out.str().c_str());
        }
        if(!wk.sendTouch)return;
        char value[64];wk.pending.encode(value);
        setState("handContact",value);wk.sendTouch=false;
    }
    void play(int n){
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
        sendNote(0,k,velocity);sendNote(0,k,0);
    }
    void uiFocus(bool focus,CrossingMode) override {
#ifndef PULSO_BROWSER_UI
        if(!focus){finish();native.blur();}
#endif
        if(!focus){endStudio();wk.studioPanel.blur();wk.keyEditor.drag=-1;}
        if(focus)return;
        finish();wk.drag=Workshop::Idle;wk.target=-1;
        spaceHeld=false;
        std::fill_n(held,std::size(held),false);
        wk.input.cancel();dirty=true;
    }
    bool onKeyboard(const KeyboardEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const bool find=(e.mod&(kModifierControl|kModifierSuper))&&(e.key=='f'||e.key=='F');
        const bool modified=e.mod&(kModifierControl|kModifierAlt|kModifierSuper);
        if(native.routeKey(e.key,e.press,modified,find,wk.input)){repaint();return true;}
#endif
        if(e.key==' '){
            if(!e.press&&spaceHeld){spaceHeld=false;return true;}
            if(e.press&&wk.keyEditor.open()&&!wk.keyEditor.editName&&!wk.input.active()&&
               !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))){
                if(spaceHeld)return true;
                spaceHeld=true;
            }
        }
        if(e.press&&!wk.input.active()&&wk.stripVisible()&&
           !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))&&
           wk.studioPanel.key(pose,threeD,e.key==kKeyHome,
               pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
               [this](int i,float v){writeStudio(i,v);})){
            dirty=true;repaint();return true;
        }
        if((wk.input.active()||wk.keyEditor.open())&&e.press){
            if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
            wk.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),[this](int i,float v){write(i,v);});
            flushContact();
            dirty=true;repaint();return true;
        }
        if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
        int n=wk.letter(e.key);
        if(n<0)return false;
        int key=n>=phraseBase?n:10*((n/12)%2)+n%12;
        if(e.press&&!held[key])play(n);
        held[key]=e.press;return true;
    }
    void uiIdle() override {
        if(wk.studioPanel.loadIR){wk.studioPanel.loadIR=false;requestStateFile("pulsoIR");}
        if(wk.studioPanel.inspecting()){wk.studioPanel.phase+=.13;dirty=true;repaint();}
        wk.dragFile.poll();
        if(int(wk.a[ccMeter])!=learning){
            learning=int(wk.a[ccMeter]);
            wk.learnCC([&](int i,float v){write(i,v);});
        }
        if(Clock::now()-lastFrame<std::chrono::milliseconds(25))return;
        if(wk.moving()||wk.fading)dirty=true;
        if(dirty)repaint();
    }
    bool onMouse(const MouseEvent& e) override {
        pm::ui::DialModifiers modifiers(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierShift));
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(!e.press&&(native.dragActive()||native.state.handle!=pm::ui::WorkspaceInteraction::Handle::None)){finish();native.release();repaint();return true;}
        if(e.press){refreshNative();
            if(native.press(px,py,e.button==kMouseButtonRight,wk.input,[this](int id,float v){write(id,v);},[this](bool all){wk.randomizeDrums(all,[this](int id,float v){write(id,v);});})){repaint();return true;}
            native.capture(px,py);
        }
        const auto [x,y]=native.point(px,py,true);
        if(!e.press)native.release();
        if(e.press&&native.visible&&ui::tabs.contains(x,y)){native.state.all=false;native.state.search.clear();}
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        if(wk.studioPanel.mouse(wk.micStrip(),wk.stripVisible(),threeD,x,y,e.press,
                           e.button==kMouseButtonMiddle,e.mod&kModifierShift,e.mod&kModifierControl,
                           [this](int i,float v){writeStudio(i,v);})){
            if(e.press)wk.input.cancel();
            else endStudio();
            dirty=true;repaint();return true;
        }
        if(e.button==kMouseButtonMiddle&&wk.middleMouse(x,y,e.press)){dirty=true;repaint();return true;}
        if(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierControl)&&wk.editKey(x,y)){
            dirty=true;repaint();return true;
        }
        auto update=[&](int i,float v){write(i,v);};
        if(e.press){
            finish();
            bool before=threeD;
            int item=-1;
            if(threeD&&!wk.picking&&!wk.keyEditor.open()&&ui::stage.contains(x,y))item=wk.hitTest(x,y);
            play(wk.down(x,y,e.button==kMouseButtonRight,item,update));
#ifndef DUETO_PORTABLE_UI
            if(before!=threeD){if(threeD)renderer.open();else renderer.close(&viewport);}
#else
            (void)before;
#endif
        }else{
            play(wk.up(x,y,update));finish();
        }
        repaint();return true;
    }
    bool onMotion(const MotionEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(native.focusedPointer(px,py))repaint();
        if(native.move(px,py,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py,true);
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        if(wk.studioPanel.move(pose,x,y,[this](int i,float v){writeStudio(i,v);})){
            dirty=true;repaint();return true;
        }
        wk.move(x,y,[&](int i,float v){write(i,v);});
        flushContact();
        if(dirty)repaint();
        return wk.drag!=Workshop::Idle;
    }
    bool onScroll(const ScrollEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        refreshNative();
        if(native.scroll(px,py,e.delta.getY()?e.delta.getY():e.delta.getX(),e.mod&kModifierControl,e.mod&kModifierShift,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py);
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        double delta=e.delta.getY()?e.delta.getY():e.delta.getX();
        if(wk.keyEditor.scroll(x,y,delta,e.mod&kModifierControl,e.mod&kModifierShift,wk.book())){dirty=true;repaint();return true;}
        return wk.wheel(x,y,e.delta.getY()?e.delta.getY():e.delta.getX());
    }
#ifdef DUETO_PORTABLE_UI
    void onDisplay() override {
        auto canvas=view();
        if(canvas.w<2||canvas.h<2)return;
#ifndef PULSO_BROWSER_UI
        syncNative();refreshNative();
        const auto raster=native.visible?native.rasterView<Canvas>():canvas;
        wk.scene(pose);display.paint(raster,wk,pose,active,threeD);
        if(native.visible)nativeOutput.compose(native,display,wk.input);
        auto& screen=native.visible?nativeOutput.screen:display.screen;
#else
        wk.scene(pose);display.paint(canvas,wk,pose,active,threeD);
        auto& screen=display.screen;
#endif
        glClearColor(17.f/255,19.f/255,21.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
#ifndef PULSO_BROWSER_UI
        glRasterPos2f(native.visible?-1.f:-1.f+2.f*canvas.x()/canvas.w,native.visible?1.f:1.f-2.f*canvas.y()/canvas.h);
#else
        glRasterPos2f(-1.f+2.f*canvas.x()/canvas.w,1.f-2.f*canvas.y()/canvas.h);
#endif
        glPixelZoom(1,-1);
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        wk.fading=wk.moving();dirty=false;lastFrame=Clock::now();
    }
#else
    void paintLegacy(cairo_t* c,Canvas canvas){
        if(canvas.w<2||canvas.h<2)return;
        cairo_save(c);
        CairoPainter g(c);
        g.color(ui::backgroundColor);cairo_paint(c);
        cairo_translate(c,canvas.x(),canvas.y());
        cairo_scale(c,canvas.scale(),canvas.scale());
        wk.background(g,active,threeD);
        if(threeD&&!wk.picking){
            g.backdrop();
            double sx=1,sy=1;
            cairo_surface_get_device_scale(cairo_get_target(c),&sx,&sy);
            double dx=W,dy=H;
            cairo_user_to_device_distance(c,&dx,&dy);
            int width=std::max(1,int(std::lround(dx*sx)));
            int height=std::max(1,int(std::lround(dy*sy)));
            if(dirty||viewport.w!=width||viewport.h!=height){
                wk.scene(pose);
                pixels.resize(size_t(width)*height);
                available=renderer.draw(pose,pixels.data(),width,height,&viewport);
            }
            if(available){
                auto image=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(pixels.data()),
                            CAIRO_FORMAT_ARGB32,width,height,width*4);
                cairo_surface_set_device_scale(image,double(width)/W,double(height)/H);
                cairo_set_source_surface(c,image,ui::stage.x,ui::stage.y);cairo_paint(c);cairo_surface_destroy(image);
            }else g.center(ui::stage,"3D unavailable  /  Use the piano below",ui::paper);
        }
        wk.draw(g,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            auto r=ui::caption;
            cairo_save(c);cairo_rectangle(c,r.x,r.y,r.w,r.h);cairo_clip(c);cairo_push_group(c);
            wk.caption(g);
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);cairo_restore(c);
        }
        wk.fading=wk.moving();dirty=false;lastFrame=Clock::now();
        cairo_restore(c);
    }
    void onCairoDisplay(const CairoGraphicsContext& context) override {
#ifndef PULSO_BROWSER_UI
        syncNative();refreshNative();
        pm::ui::paintNativeCairo(context.handle,native,wk.input,[this](cairo_t* c,Canvas canvas){paintLegacy(c,canvas);});
#else
        paintLegacy(context.handle,view());
#endif
    }
#endif
public:
#ifdef PULSO_BROWSER_UI
#include "cc-adapter.inc"
#include "BrowserPanels.inc"
#include "WebExecution.inc"
#endif
    Editor():UI(Canvas::width,Canvas::height){
        wk.studioPanel.options.multi=DISTRHO_PLUGIN_NUM_OUTPUTS>2;
        static_assert(Canvas::width==DISTRHO_UI_DEFAULT_WIDTH&&Canvas::height==DISTRHO_UI_DEFAULT_HEIGHT);
#ifdef PULSO_BROWSER_UI
        setGeometryConstraints(Canvas::width*3/4,Canvas::height*3/4,true,false,false);
#else
        setGeometryConstraints(560,520,false,false,false);
#endif
        wk.scene(pose);
#ifndef DUETO_PORTABLE_UI
        renderer.open();
#endif
    }
#ifndef DUETO_PORTABLE_UI
    ~Editor() override {if(threeD)renderer.close(&viewport);}
#endif
};
}
UI* createUI(){return new Editor;}
END_NAMESPACE_DISTRHO

