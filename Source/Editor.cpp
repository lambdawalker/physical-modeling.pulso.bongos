// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include "vendor/pulso/common/include/pm/ui/controls.hpp"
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
    Workshop wk;
    Pose& pose=wk.pose;
    bool& threeD=wk.threeD;
    bool& dirty=wk.dirty;
    int active=-1,learning=0,editing=-1;
    bool held[phraseBase+6]{};
    Clock::time_point lastFrame{};
#ifdef DUETO_PORTABLE_UI
    SoftwareCanvas display;
#else
    Renderer::Surface viewport;
    std::vector<uint32_t> pixels;
    bool available=false;
#endif
    void parameterChanged(uint32_t i,float value) override {
        if(i>=total)return;
        wk.feedback(i,clean(i,value));
    }
    void finish(){
        if(editing>=0){editParameter(editing,false);editing=-1;}
    }
    void write(int i,float v){
        float value=clean(i,v);
        if(wk.a[i]==value)return;
        bool drag=wk.drag==Workshop::Parameter||wk.drag==Workshop::Timing||wk.drag==Workshop::Velocity;
        if(editing!=i){
            finish();editParameter(i,true);editing=i;
        }
        wk.feedback(i,value);setParameterValue(i,value);
        if(!drag)finish();
    }
    void play(int n){
        if(n<0)return;
        if(n<phraseBase)wk.select(n/12);
        int k=noteForAction(n);
        sendNote(0,k,108);sendNote(0,k,0);
    }
    void uiFocus(bool focus,CrossingMode) override {
        if(focus)return;
        finish();wk.drag=Workshop::Idle;wk.target=-1;
        std::fill_n(held,std::size(held),false);
        wk.input.cancel();dirty=true;
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if(wk.input.active()&&e.press){
            if(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))return false;
            wk.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),[this](int i,float v){write(i,v);});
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
        wk.dragFile.poll();
        if(int(wk.a[ccMeter])!=learning){
            learning=int(wk.a[ccMeter]);
            wk.learnCC([&](int i,float v){write(i,v);});
        }
        if(Clock::now()-lastFrame<std::chrono::milliseconds(25))return;
        if(wk.moving()||wk.fading)dirty=true;
        if(dirty)repaint();
    }
    // Pick the nearest projected triangle.
    int pick(int x,int y){
        Mesh mesh;mesh.build(pose);
        float best=1;int hit=-1;
        for(unsigned i=0;i<mesh.triangles.size();i+=3){
            auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
            float dx=x-ui::stage.cx()-a.x,dy=ui::stage.cy()-y-a.y;
            float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(fabsf(det)<.001f)continue;
            float u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det;
            float v=(dy*(b.x-a.x)-dx*(b.y-a.y))/det;
            float depth=a.z+u*(b.z-a.z)+v*(c.z-a.z);
            if(u<0||v<0||u+v>1||depth>=best)continue;
            best=depth;
            hit=mesh.articulation(i);
        }
        return hit;
    }
    bool onMouse(const MouseEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        auto update=[&](int i,float v){write(i,v);};
        if(e.press){
            finish();
            bool before=threeD;
            int item=-1;
            if(threeD&&!wk.picking&&ui::stage.contains(x,y)){wk.scene(pose);item=pick(x,y);}
            play(wk.down(x,y,e.button==3,item,update));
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
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        wk.move(x,y,[&](int i,float v){write(i,v);});
        if(dirty)repaint();
        return wk.drag!=Workshop::Idle;
    }
    bool onScroll(const ScrollEvent& e) override {
        return wk.wheel(view().localX(e.pos.getX()),view().localY(e.pos.getY()),e.delta.getY()?e.delta.getY():e.delta.getX());
    }
#ifdef DUETO_PORTABLE_UI
    void onDisplay() override {
        auto canvas=view();
        if(canvas.w<2||canvas.h<2)return;
        wk.scene(pose);display.paint(canvas,wk,pose,active,threeD);
        auto& screen=display.screen;
        glClearColor(17.f/255,19.f/255,21.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glRasterPos2f(-1.f+2.f*canvas.x()/canvas.w,1.f-2.f*canvas.y()/canvas.h);
        glPixelZoom(1,-1);
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        wk.fading=wk.moving();dirty=false;lastFrame=Clock::now();
    }
#else
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        auto c=context.handle;
        auto canvas=view();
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
#endif
public:
    Editor():UI(Canvas::width,Canvas::height){
        static_assert(Canvas::width==DISTRHO_UI_DEFAULT_WIDTH&&Canvas::height==DISTRHO_UI_DEFAULT_HEIGHT);
        setGeometryConstraints(Canvas::width*3/4,Canvas::height*3/4,true,false,false);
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
