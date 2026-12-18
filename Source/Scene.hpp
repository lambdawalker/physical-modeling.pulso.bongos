// SPDX-License-Identifier: MIT
#pragma once
#include <bgfx/bgfx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <mutex>
#include "Shaders.h"

namespace dueto {
constexpr int W=604,H=376;
struct Vertex {float x,y,z;uint32_t color;};
struct Instrument {
    float r=1,h=5,belly=1.15,force=0,time=10,pos=.6,tilt=.25,dist=20,axis=20;
    float hz=249,decay=.62,pressure=0,cup=.45,span=.5;
    unsigned rgb=0xdf8836;
    int lugs=4,art=0,wood=0,skin=0,mic=0;
    bool left=false;
};
struct Pose {
    Instrument drums[3];
    bool lefty=false;
    int count=3,selected=0,mode=0;
    float yaw=-.08f,pitch=.575f,zoom=1;
    bool vibrate=true,focus=false,hands=true,mics=true;
    void resetView(){yaw=-.08f;pitch=.575f;zoom=1;}
};
struct Mesh {
    std::vector<Vertex> triangles;
    std::vector<signed char> ids;
    int articulation(unsigned i)const{return ids[i/3];}
    struct V {
        float x,y,z;
        V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
        V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
        V operator*(float t)const{return {x*t,y*t,z*t};}
        V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
        V unit()const{return *this*(1/sqrtf(x*x+y*y+z*z+1e-12f));}
    };
    static constexpr float tau=6.2831853f;
    static V polar(float r,float a,float y){return {r*cosf(a),y,r*sinf(a)};}
    int tag=0;
    float ca,sa,cp,sp,scale,fit;
    V offset;
    static unsigned color(unsigned rgb,float l,float shine=0){
        auto channel=[&](unsigned v){return unsigned(std::clamp((v&255)*l+shine,0.f,255.f));};
        return 0xff000000u|channel(rgb>>16)|(channel(rgb>>8)<<8)|(channel(rgb)<<16);
    }
    Vertex point(V p,unsigned rgb){
        p=p+offset;
        float u=ca*p.x+sa*p.z,v=ca*p.z-sa*p.x;
        float y=p.y*cp-v*sp,z=p.y*sp+v*cp;
        float s=scale/(1-.037f*z*fit);
        return {u*s,(y-.10f)*s,.5f-.081f*z*fit,rgb};
    }
    void quad(Vertex a,Vertex b,Vertex c,Vertex d){
        triangles.insert(triangles.end(),{a,b,c,a,c,d});ids.push_back(tag);ids.push_back(tag);
    }
    float light(float angle){return .56f+.32f*sinf(angle-1.f*atan2f(sa,ca)-.59f)+.16f*cosf(3*angle+.4f);}
    float shine(float angle){return powf(std::max(0.f,sinf(angle-.38f)),26);}
    void band(float y,float end,float r,float top,unsigned rgb,float bright=1,int slices=48){
        auto node=[&](int i,float radius,float h,float l){
            float a=tau*i/slices;
            return point(polar(radius,a,h),color(rgb,l*light(a),bright*(35+96*shine(a)+39*sinf(6*a))));
        };
        for(int i=0;i<slices;i++)
            quad(node(i,r,y,.59),node(i+1,r,y,.59),node(i+1,top,end,1.17),node(i,top,end,1.17));
    }
    void tube(V a,V b,float r,float r2,unsigned rgb,int n=8,float glint=1){
        V dir=(b-a).unit();
        V u=dir.cross(fabsf(dir.y)<.85f?V{0,1,0}:V{1,0,0}).unit(),v=dir.cross(u);
        auto end=[&](V p,float radius,float t){
            V normal=u*cosf(t)+v*sinf(t);
            float l=.68f+.28f*normal.y-.21f*normal.x+.22f*normal.z;
            return point(p+normal*radius,color(rgb,l,glint*std::max(0.f,l-.9f)*245));
        };
        for(int i=0;i<n;i++){
            float x=tau*i/n,y=tau*(i+1)/n;
            quad(end(a,r,x),end(a,r,y),end(b,r2,y),end(b,r2,x));
        }
    }
    void hand(const Instrument& d,V impact,float t){
        // A palm with four independently flexing fingers and an opposed thumb.
        float side=d.left?-1:1,swipe=d.art==14?.25f*sinf(t*32):0;
        float length=d.art==9?.38f:d.art==5?.29f:.14f;
        float lift=t<.029f?.57f*(1-t/.029f):std::min(1.f,std::max(0.f,(t-length*.47f)*6));
        float bend=d.cup*.14f+lift*.16f;
        V dir{.72f*side,.05f+d.tilt*.35f,.69f},across{.69f,0,-.72f*side};
        V tip=impact+V{swipe,.066f+lift*.61f,0},knuckle=tip+dir*.49f+V{0,bend,0};
        float width=.165f+.08f*d.span;
        unsigned skin=0xc98258;
        V palm=knuckle+dir*.39f;
        tube(knuckle,palm,width,width*.89f,skin,12,.09f);
        tube(palm,palm+dir*.19f,width*.89f,.14f,skin,12,.07f);
        tube(palm+dir*.19f,palm+dir*.43f,.144f,.171f,0x47352e,12,.2f);
        tube(palm+dir*.43f,palm+dir*.45f,.171f,.001f,0x372722,12,.1f);
        for(int j=0;j<4;j++){
            float x=(j-1.5f)*width*.47f,reach=j==0?.085f:j==3?.062f:0;
            V a=knuckle+across*x,b=tip+across*(1.12f*x)+dir*reach;
            V mid=(a+b)*.5f+V{0,.031f+d.cup*.06f,0};
            tube(a,mid,.068f,.057f,skin,8,.08f);tube(mid,b,.057f,.047f,skin,8,.08f);
            tube(b,b-dir*.05f,.047f,.012f,0xd79469,8,.05f);
        }
        V thumb=palm-across*(width*.79f*side);
        V kn=thumb-dir*.22f-across*(.14f*side);
        tube(thumb,kn,.089f,.08f,skin,8,.08f);tube(kn,kn-dir*.21f,.08f,.045f,skin,8,.08f);
    }
    void block(V center,V half,unsigned rgb){
        auto face=[&](V p,V u,V v,float light){
            unsigned shade=color(rgb,light);
            quad(point(p-u-v,shade),point(p+u-v,shade),point(p+u+v,shade),point(p-u+v,shade));
        };
        V x{half.x,0,0},y{0,half.y,0},z{0,0,half.z};
        for(float side:{-1.f,1.f}){
            face(center+x*side,y,z,.68);face(center+y*side,x,z,side>0?1.2f:.4f);
            face(center+z*side,x,y,.88);
        }
    }
    void mic(const Instrument& d,int index,V foot,V aim){
        tag=100+index;
        float tilt=d.axis*.0174533f;
        V head=aim+V{0,.12f+.013f*d.dist,-.006f*d.dist};
        V top=head+V{0,.46f*cosf(tilt),-.46f*sinf(tilt)};
        V axis=top-head;
        tube(foot,top,.024f,.025f,0xc3c6c8);
        tube(foot,foot+V{0,.13f,0},.08f,.075f,0x1a252a);
        tube(top,head,.069f,.09f,0x242933,12,.16f);
        tube(head,head-axis*.35f,.10f,.095f,d.mic==1?0xd3a668:0x8a939b,16,.42f);
        tube(head-axis*.35f,head-axis*.42f,.095f,.003f,0x202427);
        tube(top,top+axis*.06f,.07f,.004f,0x111820);
        tube(top-axis*.6f,top-axis*.64f,.089f,.089f,0x57b3dc,12,.2f);
    }
    void drum(const Pose& view,int index){
        auto& d=view.drums[index];
        bool chosen=index==view.selected;
        constexpr int n=64;
        unsigned chrome=0xb9ced8,brass=0xe2ac65;
        unsigned body=view.mode==2?0x226575:d.rgb;
        float r=d.r,h=d.h;
        float t=d.time*(view.mode==3?.34f:1);
        float age=std::max(0.f,t-.026f);
        float damping=5.2f/std::max(.20f,d.decay)+d.pressure*17;
        if(d.art==3||d.art==5||d.art==12)damping+=19;
        float strike=t<.026f||d.art==9?0:d.force*expf(-age*damping);
        float travel=age*std::clamp(5.4f*sqrtf(d.hz/530),2.5f,9.f);
        tag=index*12+8;
        // Stave shell with a slight waist, rolled bearing edge, two hoops
        // and full-height tension hooks. The lower end is open.
        float foot=r*std::clamp(1.89f-d.belly,.6f,1.075f);
        auto radius=[&](float u){
            return foot+(r-foot)*u+.042f*r*sinf(3.14159f*u);
        };
        for(int i=0;i<n;i++){
            float a=tau*i/n,b=tau*(i+1)/n;
            float grain=d.wood==2||d.wood==4?1.f:1.f+.105f*sinf((i/4)*5.71f)+.018f*cosf(i*6.f);
            auto wall=[&](float angle,int j){
                float u=j/10.f;
                float strip=grain*(.85f+.16f*u)*(.33f+light(angle));
                return point(polar(radius(u),angle,(u-1)*h),color(body,strip,
                    (.45f+u*.45f)*(47*shine(angle)+18*shine(angle-1.6f))));
            };
            for(int j=0;j<10;j++)quad(wall(a,j),wall(b,j),wall(b,j+1),wall(a,j+1));
            auto inner=[&](float k,float u){return point(polar(radius(u)-.07f,k,(u-1)*h),color(body,.28));};
            quad(inner(a,0),inner(b,0),inner(b,1),inner(a,1));
        }
        for(float u:{.15f,.76f}){
            float y=(u-1)*h;
            band(y,y+.024f,radius(u)+.012f,radius(u)+.012f,0x321f19,.08,n);
            band(y+.03f,y+.044f,radius(u)+.014f,radius(u)+.014f,brass,.1,n);
        }
        band(-h-.04f,-h,foot-.067f,foot+.095f,chrome,.79,n);
        band(-h,-h+.135f,foot+.095f,foot+.095f,chrome,.98,n);
        band(-h+.135f,-h+.15f,foot+.095f,foot,chrome,1.21,n);
        band(-.207f,-.111f,r+.057f,r+.071f,chrome,1,n);
        band(-.111f,-.036f,r+.071f,r+.031f,chrome,1.35f,n);
        band(-.036f,-.004f,r+.031f,r-.019f,chosen?0xfbbd71:0xbecdd1,.52f,n);
        band(-.013f,.009f,r-.005f,r,0xe6be8a,.55f,n);
        for(int j=0;j<d.lugs;j++){
            float theta=tau*(j+.5f)/d.lugs;
            V a=polar(r+.125f,theta,-.135f),b=polar(foot+.139f,theta,-h+.075f);
            tube(a,b,.027f,.029f,chrome);
            tube(polar(r,theta,-.128f),a,.077f,.065f,chrome);
            tube(a,a+V{0,-.25f,0},.05f,.041f,chrome);
            tube(b,polar(foot-.068f,theta,-h+.075f),.085f,.12f,0x8d9fba);
            tube(b,b+V{0,-.15f,0},.068f,.071f,chrome,6);
            tube(b+V{0,-.15f,0},b+V{0,-.182f,0},.071f,.001f,brass,6);
            tube(b,b+V{0,.21f,0},.074f,.045f,chrome,8);
        }
        // Maker's plate with two studs and a pair of contrasting inlays.
        float z=radius(.53f)+.019f;
        block({0,-h*.47f,z},{.185f,.103f,.02f},0xb3884a);
        block({0,-h*.47f,z+.027f},{.163f,.081f,.009f},0x282529);
        for(float side:{-1.f,1.f}){
            block({side*.036f,-h*.465f,z+.042f},{.015f,.043f+.009f*side,.008f},0xf3be71);
            tube({side*.133f,-h*.47f,z+.03f},{side*.133f,-h*.47f,z+.05f},.017f,.01f,brass);
        }
        // Thin tensioned head, hit-dependent travel and damped radial motion.
        float dx=d.pos*(d.left?-.45f:.45f),dz=d.pos*.89f;
        int rings=strike>.004f?21:14;
        auto head=[&](int j,int i){
            float u=float(j)/rings,angle=tau*i/n;
            float x=u*cosf(angle),z=u*sinf(angle),dist=std::hypot(x-dx,z-dz);
            float wave=std::sin(19*dist-travel*16)*expf(-5*fabsf(dist-travel));
            float ripple=view.vibrate?strike*(1-u*u)*(.23f*wave+.05f*sinf(33*t)*cosf(5*u)):0;
            float texture=.019f*sinf(31*x+55*z+3*cosf(8*x))+.014f*sinf(51*x-39*z)
                +.02f*sinf(9*x+3*z)*cosf(11*z)-.047f*expf(-6*(x*x+z*z));
            float shade=1.f-u*u*.17f-.06f*x+texture;
            float glow=strike*std::max(0.f,1-7*dist);
            unsigned base=d.skin==2?0xece7d9:d.skin==1?0xc79260:0xf2ce96;
            if(view.mode==2){base=0x4ecac8;shade=.46f+.3f*std::cos(7*u)+.33f*glow;}
            if(view.mode==1&&dist<.18f&&chosen)base=0xf78c36;
            return point({x*r,.009f+ripple,z*r},color(base,shade,95*glow+wave*strike*68));
        };
        std::array<Vertex,n+1> prev{},row{};
        for(int j=0;j<=rings;j++){
            tag=index*12+(j<=rings*.38?4:j>=rings*.91?8:0);
            for(int i=0;i<=n;i++){
                row[i]=head(j,i);
                if(j&&i)quad(prev[i-1],prev[i],row[i],row[i-1]);
            }
            prev=row;
        }
        tag=index*12;
        V impact{r*dx,.036f,r*dz};
        if(strike>.025f||chosen){
            float rad=(.12f+.07f*d.span+.47f*strike)*r;
            impact.y+=.082f*strike;
            for(int j=0;j<24;j++){
                auto dot=[&](int k,float radius){return point(impact+polar(radius,tau*k/24,0),
                    color(strike>.025f?0xfff4ba:0x7d4725,1));};
                quad(dot(j,rad),dot(j+1,rad),dot(j+1,rad+.042f),dot(j,rad+.042f));
            }
        }
        if(view.mics)mic(d,index,polar(r+.04f,-1.23f,-.15f),{.26f*r,.04f,-.45f*r});
        if(view.hands&&t<.26f&&d.force>0){tag=index*12;hand(d,impact,t);}
    }
    void bell(const Pose& view){
        auto& d=view.drums[2];
        float t=d.time*(view.mode==3?.34f:1);
        float age=std::max(0.f,t-.022f);
        float hit=t<.022f||d.art==9?0:d.force*expf(-age*(4.8f/std::max(.13f,d.decay)+d.pressure*14));
        float len=d.h,wide=d.r*.78f;
        auto center=[&](float u){return V{0,.56f-.87f*u,(u-.5f)*len};};
        auto depth=[&](float u){return wide*(.27f+.32f*u);};
        auto wall=[&](float u,float a,float inner){
            float x=cosf(a),y=sinf(a);
            auto rect=[](float v){return std::copysign(powf(std::abs(v),.42f),v);};
            float w=wide*(.46f+.54f*powf(u,d.belly));
            float oscillation=view.vibrate?.038f*hit*u*u*sinf(35*age)*cosf(2*a):0;
            return center(u)+V{(w-inner+oscillation)*rect(x),(depth(u)-inner+oscillation)*rect(y),0};
        };
        constexpr int count=48;
        unsigned body=view.mode==2?0x2c7485:d.rgb;
        for(int j=0;j<16;j++){
            float u=j/16.f,v=(j+1)/16.f;
            tag=24+(j<5?4:j<12?3:j==15?8:0);
            for(int k=0;k<count;k++){
                float a=tau*k/count,b=tau*(k+1)/count;
                for(float inside:{0.f,.041f}){
                    auto node=[&](float pos,float ang){
                        float shade=inside?.048f+.24f*pos*pos*pos:.70f+.19f*sinf(ang)+.22f*cosf(ang);
                        if(!inside){
                            shade+=.12f*cosf(6*ang+.36f*pos)-.13f*cosf(10*ang);
                            shade+=.035f*sinf(65*pos+24*ang);
                            if(j==1||j==14)shade*=.79f;
                        }
                        float shine=inside?0:63*powf(std::abs(cosf(ang-.55f)),14);
                        return point(wall(pos,ang,inside),color(body,shade,shine+18*hit));
                    };
                    quad(node(u,a),node(u,b),node(v,b),node(v,a));
                }
                if(j==15){
                    auto edge=[&](float theta,float inner){return point(wall(1,theta,inner),color(0xe7ca92,.95f));};
                    quad(edge(a,0),edge(b,0),edge(b,.041f),edge(a,.041f));
                }
                if(j==0)quad(point(wall(0,a,0),color(body,.4f)),point(wall(0,b,0),color(body,.5f)),
                            point(center(0),color(body,.2f)),point(center(0),color(body,.2f)));
            }
        }
        // A soldered seam down each side and a rolled metal lip.
        for(int side:{-1,1}){
            float angle=side>0?0:tau*.5f;
            for(int j=0;j<8;j++)
                tube(wall(j/8.f,angle,0),wall((j+1)/8.f,angle,0),.015f,.015f,0x6d4b38,6,.55f);
        }
        tag=32;
        for(int j=0;j<count;j++)
            tube(wall(1,tau*j/count,0),wall(1,tau*(j+1)/count,0),.019f,.019f,0xb5935e,6,.45f);
        tag=28;
        for(int j=0;j<20;j++){
            auto loop=[&](int i){float a=tau*i/20;return center(0)+V{.18f*cosf(a),.12f,-.10f+.17f*sinf(a)};};
            tube(loop(j),loop(j+1),.033f,.033f,body,8,.5f);
        }
        V contact=center(d.pos)+V{0,depth(d.pos)+.034f,0};
        tag=24;
        if(hit>.02f||view.selected==2){
            for(int j=0;j<24;j++){
                auto ring=[&](int n,float r){
                    V v=polar(r,tau*n/24,0);v.y=-v.z*.31f;
                    return point(contact+v,color(hit>.02f?0xffd399:0x443323,1));};
                float radius=.095f+.26f*hit;
                quad(ring(j,radius),ring(j+1,radius),ring(j+1,radius+.028f),ring(j,radius+.028f));
            }
        }
        if(view.hands&&t<.32f&&d.force>0&&d.art!=9){
            float lift=std::min(1.f,std::abs(t-.022f)*7);
            V tip=contact+V{0,.072f+.7f*lift,0},dir{d.left?-.5f:.5f,.37f+.33f*d.tilt,.81f};
            tube(tip,tip+dir*1.7f,.055f,.082f,0xb77842);
            tube(tip+dir*1.45f,tip+dir*1.85f,.084f,.084f,0x4b2b23);
            tube(tip-dir*.071f,tip+dir*.09f,.028f,.071f,0xf6bf73);
        }
        if(view.mics)mic(d,2,{wide*.52f,.21f,-.60f},{wide*.55f,.58f,-.15f});
    }
    void build(const Pose& p){
        triangles.clear();ids.clear();
        ca=cosf(p.yaw);sa=sinf(p.yaw);cp=cosf(p.pitch);sp=sinf(p.pitch);fit=1;
        offset={0,0,0};
        float height=std::max(p.drums[0].h,p.drums[1].h);
        float width=0;
        for(int j=0;j<3;j++)width+=2*p.drums[j].r+(j==2?.42f:.45f);
        if(p.focus){
            int i=p.selected;auto& d=p.drums[i];
            scale=p.zoom*std::min(216.f/(d.r+.39f),334.f/(1.34f+d.h));
            offset={0,i==2?0.f:d.h*.37f,0};
            if(i==2)bell(p);else drum(p,i);
            return;
        }
        scale=p.zoom*std::min(535.f/width,303.f/(height+1.37f));
        float at=-width*.5f;
        float center[3];
        for(int i=0;i<3;i++){
            int d=i==2?2:p.lefty?1-i:i;
            center[d]=at+p.drums[d].r+.215f;
            at+=2*p.drums[d].r+.45f;
        }
        float level=height*.34f;
        int l=p.lefty?1:0;
        float bridge=(center[l]+p.drums[l].r+center[1-l]-p.drums[1-l].r)*.5f;
        offset={bridge,level-std::min(p.drums[0].h,p.drums[1].h)*.44f,0};
        tag=0;
        block({0,0,0},{.57f,.19f,.235f},0x683e26);
        block({0,.16f,0},{.53f,.053f,.235f},0x936035);
        for(float dir:{-1.f,1.f})
            tube({dir*.112f,.207f,0},{dir*.112f,.231f,0},.048f,.045f,0xb4c7d1,6);
        for(int i=0;i<2;i++){offset={center[i],level,0};drum(p,i);}
        offset={center[2]+.055f,-.15f,.05f};
        bell(p);
    }
};
// One offscreen context per loaded plugin library. All calls run on the UI side.
class Renderer {
    std::mutex guard;
    int clients=0;
    bool initialized=false,ready=false;
public:
    // Each editor owns its targets. Differently sized windows can share
    // the renderer without reallocating textures on every frame.
    struct Surface {
        bgfx::FrameBufferHandle target=BGFX_INVALID_HANDLE;
        bgfx::TextureHandle staging=BGFX_INVALID_HANDLE;
        int w=0,h=0;
        void release(){
            if(bgfx::isValid(target))bgfx::destroy(target);
            if(bgfx::isValid(staging))bgfx::destroy(staging);
            *this=Surface{};
        }
        bool resize(int width,int height){
            if(w==width&&h==height)return true;
            release();
            auto limit=bgfx::getCaps()->limits.maxTextureSize;
            if(width<1||height<1||unsigned(width)>limit||unsigned(height)>limit)return false;
            using F=bgfx::TextureFormat;
            bgfx::TextureHandle attachments[]={
                bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_RT),
                bgfx::createTexture2D(width,height,false,1,F::D24S8,BGFX_TEXTURE_RT)};
            if(bgfx::isValid(attachments[0])&&bgfx::isValid(attachments[1]))
                target=bgfx::createFrameBuffer(2,attachments,true);
            if(!bgfx::isValid(target)){
                for(auto handle:attachments)if(bgfx::isValid(handle))bgfx::destroy(handle);
                return false;
            }
            staging=bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_BLIT_DST|BGFX_TEXTURE_READ_BACK);
            if(!bgfx::isValid(staging)){release();return false;}
            w=width;h=height;return true;
        }
    };
private:
    Surface fallback;
    bgfx::ProgramHandle program=BGFX_INVALID_HANDLE;
    bgfx::VertexLayout layout;
    Mesh mesh;
public:
    const char* backend="Unavailable";
    void open(){
        std::lock_guard<std::mutex> lock(guard);
        if(clients++)return;
        bgfx::Init init;
        init.type=bgfx::RendererType::Vulkan;
        init.swapChain.width=init.swapChain.height=0;
        init.limits.maxEncoders=1;
        init.limits.minTransientVbSize=4096*1024;
        init.limits.minTransientIbSize=16384;
        init.limits.numDrawCalls=64;
        if(!bgfx::init(init))return;
        initialized=true;
        auto api=bgfx::getRendererType();
        bool vk=api==bgfx::RendererType::Vulkan;
        if(!vk && api!=bgfx::RendererType::OpenGL)return;
        layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
        auto shader=[](const auto& bytes){return bgfx::createShader(bgfx::copy(bytes,sizeof(bytes)));};
        program=bgfx::createProgram(vk?shader(spirv_vs):shader(glsl_vs),
                                     vk?shader(spirv_fs):shader(glsl_fs),true);
        ready=bgfx::isValid(program);
        if(ready)backend=bgfx::getRendererName(api);
    }
    void close(Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(surface)surface->release();
        if(--clients || !initialized)return;
        if(bgfx::isValid(program))bgfx::destroy(program);
        fallback.release();
        program=BGFX_INVALID_HANDLE;
        bgfx::shutdown();
        initialized=ready=false;backend="Unavailable";
    }
    bool draw(Pose pose,uint32_t* pixels,int width=W,int height=H,Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(!ready)return false;
        Surface& frame=surface?*surface:fallback;
        if(!frame.resize(width,height))return false;
        auto target=frame.target;
        auto staging=frame.staging;
        mesh.build(pose);
        auto count=uint32_t(mesh.triangles.size());
        if(bgfx::getAvailTransientVertexBuffer(count,layout)<count)return false;
        bgfx::TransientVertexBuffer buffer;
        bgfx::allocTransientVertexBuffer(&buffer,count,layout);
        auto dst=reinterpret_cast<Vertex*>(buffer.data);
        for(auto v:mesh.triangles){
            v.x*=2.f/W; v.y*=2.f/H;
            *dst++=v;
        }
        bgfx::setViewFrameBuffer(0,target);
        bgfx::setViewRect(0,0,0,width,height);
        bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0u,1.f);
        bgfx::setVertexBuffer(0,&buffer);
        bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS);
        bgfx::submit(0,program);
        bgfx::blit(1,{.handle=staging},{.handle=bgfx::getTexture(target)});
        bgfx::frame();
        auto done=bgfx::read({.handle=staging},pixels);
        while(int32_t(bgfx::frame()-done)<0){}
        if(bgfx::getCaps()->originBottomLeft)
            for(int y=0;y<height/2;y++)std::swap_ranges(pixels+y*width,pixels+(y+1)*width,pixels+(height-1-y)*width);
        return true;
    }
};
}
