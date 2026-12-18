// SPDX-License-Identifier: MIT
#pragma once
// Both hosts paint and hit-test in these logical coordinates.
struct Canvas {
    static constexpr int width=1120,height=800;
    int w,h;
    double scale()const{return std::min(double(w)/width,double(h)/height);}
    int x()const{return (w-int(std::lround(width*scale())))/2;}
    int y()const{return (h-int(std::lround(height*scale())))/2;}
    int localX(double px)const{return int(std::floor((px-x())/scale()));}
    int localY(double py)const{return int(std::floor((py-y())/scale()));}
};

namespace ui {
struct Rect {
    int x,y,w,h;
    constexpr bool contains(int px,int py)const{return px>=x&&px<x+w&&py>=y&&py<y+h;}
    constexpr int cx()const{return x+w/2;}
    constexpr int cy()const{return y+h/2;}
    constexpr Rect inset(int d)const{return {x+d,y+d,w-2*d,h-2*d};}
};

constexpr unsigned backgroundColor=0x111622,surface=0x1b2432,well=0x0b1019,raised=0x28364b,
                   edge=0x384962,ink=0x132023,paper=0xededf1,sand=0xe0cdb6,
                   teal=0x70d6fa,amber=0xffac6a,muted=0x99918a;
enum Type { regular, bold, mono, title, smallBold };
constexpr int sizes[]={12,13,13,16,12};

constexpr Rect profile{114,14,221,38},profileName{142,14,165,38};
constexpr Rect linkPair{345,14,110,38};
constexpr Rect slot(int b){return {467+b*215,9,207,48};}
constexpr Rect viewport{16,74,628,498},stage{28,129,dueto::W,dueto::H};
constexpr Rect toggle(int j){
    constexpr int pos[]={28,74,120,166,212,382,484,571,632};
    return {pos[j],88,pos[j+1]-pos[j]-5,29};
}
constexpr Rect flatPad(int i){return {29+i%4*151,135+i/4*92,145,86};}
constexpr Rect caption{stage.cx()-130,stage.y+stage.h-39,260,31};
constexpr Rect tabs{16,584,1088,42};
constexpr Rect tab(int j){return {21+j*108,589,106,32};}
constexpr Rect articulation{16,638,260,146},articulationSlider{26,716,240,45};
constexpr Rect articulationStep(int i){return {30+202*i,677,30,30};}
constexpr Rect fire{64,677,164,30};
constexpr Rect keyboard{288,638,816,146},keys=keyboard.inset(8);
constexpr Rect rail{keys.x,keys.y+keys.h-16,keys.w,16};
constexpr Rect side{660,120,444,452},mute{954,79,70,30},solo{1030,79,72,30};
constexpr Rect row(int j,int count=7){return {674,129+j*(434/count),416,434/count-1};}
constexpr Rect cell(int j,int b){return {702+24*j,200+b*53,22,48};}
constexpr Rect stepButton(int i){return {674+140*(i%3),133+(i/3)*253,136,32};}
constexpr Rect stepTrack(int j){return {674,429+45*j,416,43};}
constexpr Rect audition{675,523,200,36},exportMidi{884,523,206,36};
constexpr Rect libraryRow(int j){return {674,131+40*j,416,34};}
constexpr Rect choice(int i){return {28+i/8*538,119+i%8*55,524,49};}
struct Track {
    int left,right;
    int pixel(double fraction)const{
        return left+int(std::lround((right-left)*std::clamp(fraction,0.,1.)));
    }
    double fraction(int x)const{
        return std::clamp(double(x-left)/(right-left),0.,1.);
    }
};
constexpr Track articulationTrack{44,248};
constexpr Track valueTrack{678,942},variationTrack{978,1086},wideTrack{678,1086};
// Keep native text measurement and rasterization in the two backends. All
// alignment, colour and hit geometry belong to the shared editor.
struct Painter {
    virtual void fill(Rect r,unsigned color,int radius=0)=0;
    virtual void line(int x,int y,int x2,int y2,unsigned color,double weight=1.5)=0;
    virtual int measure(const char* s,Type type)=0;
    virtual void text(int x,int y,const char* s,unsigned color,Type type=regular)=0;
    void center(Rect r,const char* s,unsigned color,Type type=smallBold){
        text(r.cx()-measure(s,type)/2,r.cy()+(sizes[type]+1)/3,s,color,type);
    }
    void right(int x,int y,const char* s,unsigned color,Type type=mono){
        text(x-measure(s,type),y,s,color,type);
    }
    void frame(Rect r,unsigned color,int radius=8,unsigned border=edge){
        fill(r,border,radius);
        fill(r.inset(1),color,radius-1);
    }
    void button(Rect r,const char* s,bool on=false){
        frame(r,on?teal:raised,6,on?teal:edge);
        center(r,s,on?ink:paper);
    }
    void track(Track span,int y,int x,unsigned color){
        fill({span.left-6,y-3,span.right-span.left+12,6},well,3);
        fill({x-7,y-7,14,14},well,7);
        fill({x-5,y-5,10,10},color,5);
    }
protected:
    ~Painter()=default;
};
}
