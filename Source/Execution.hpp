// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/play/execution_model.hpp"
#include <string>
#include <cctype>
namespace duetoexec {
constexpr int modelStart=total+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots));
constexpr int first=modelStart+pm::model::count;
enum Field { X,Y,XVar,YVar,Rotation,Shape,Face,Velocity,VelocityVar,Fixed,
    Palm,Firmness,Angle,Spread,Cup,Speed,Direction,Follow,Withdraw,WithdrawAfter,
    Grip,GripVar,HandX,HandY,HandArea,CloseOn,CloseDelay,CloseTime,CloseCurve,
    ReleaseOn,ReleaseDelay,ReleaseTime,Remaining,ReleaseCurve,Action,HandFace,Side,Fields };
using Spec=pm::execution::Spec;
inline constexpr Spec specs[]={
 {"X","",0,127,64,0},{"Y","",0,127,16,0},{"X variation","%",0,100,8,0},{"Y variation","%",0,100,3,0},{"Area angle","deg",0,179,0,0},{"Variation shape","",0,1,0,0},{"Surface","",0,2,0,0},
 {"Velocity","",1,127,110,1},{"Velocity variation","%",0,100,0,1},{"Fixed velocity","",0,1,0,1},
 {"Palm contact","%",0,100,20,1},{"Finger firmness","%",0,100,57,1},{"Hand angle","deg",0,75,22,1},{"Finger spread","%",0,100,49,1},{"Palm cup","%",0,100,45,1},
 {"Tangential speed","cm/s",0,150,0,2},{"Travel direction","deg",0,359,0,2},{"Follow-through","m/s2",0,80,0,2},{"Withdrawal","m/s2",0,200,30,2},{"Withdraw after","ms",0,120,0,2},
 {"Grip amount","%",0,100,0,3},{"Grip variation","%",0,100,0,3},{"Hand X","",0,127,64,3},{"Hand Y","",0,127,64,3},{"Hand area","%",1,100,50,3},
 {"Close hand","",0,1,0,3},{"Closing delay","ms",0,500,0,3},{"Closing time","ms",0,800,18,3},{"Closing curve","",0,2,2,3},
 {"Release hand","",0,1,1,4},{"Release delay","ms",0,500,0,4},{"Release time","ms",0,800,65,4},{"Remaining grip","%",0,100,0,4},{"Release curve","",0,2,2,4},{"Choke / press only","",0,1,0,3},{"Support surface","",0,2,0,3},{"Striking hand","",0,2,0,1}};
static_assert(std::size(specs)==Fields);
inline const char* choice(int f,int v){
 static constexpr const char* surface[]={"Head","Rim","Shell"},*shape[]={"Ellipse","Rectangle"},*curves[]={"Linear","Fast","S-curve"},*velocity[]={"From MIDI","Fixed"},*action[]={"Strike","Choke / press"};
 if(f==Face||f==HandFace)return surface[std::clamp(v,0,2)];
 if(f==Shape)return shape[std::clamp(v,0,1)];
 if(f==CloseCurve||f==ReleaseCurve)return curves[std::clamp(v,0,2)];
 if(f==Fixed)return velocity[std::clamp(v,0,1)];
 if(f==Side){static constexpr const char* side[]={"From player","Left","Right"};return side[std::clamp(v,0,2)];}
 if(f==Action)return action[std::clamp(v,0,1)];
 return nullptr;
}
constexpr int nameWords=8,words=Fields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+32*words,size=layoutStart+8*layoutWords,beaterFirst=first+size,BeaterMass=beaterFirst,BeaterLength=beaterFirst+1,BeaterFriction=beaterFirst+2,end=beaterFirst+3;
inline int bank(int part){return part==Campana?1:0;}
inline int id(int p,int f,int part=0){return first+1+(16*bank(part)+p)*words+f;}
inline int layoutId(int l,int f){return first+layoutStart+(l-5)*layoutWords+f;}
inline float clean(int i,float v){
 if(!std::isfinite(v))return 0;
 int j=i-first;
 if(i>=beaterFirst&&i<end){constexpr float low[]={5,10,0},high[]={120,40,100};return std::clamp(v,low[i-beaterFirst],high[i-beaterFirst]);}
 if(j==0)return std::clamp(std::round(v),0.f,8.f);
 if(j<1||j>=size)return 0;
 if(j<layoutStart){int f=(j-1)%words;return f<Fields?float(std::clamp(double(std::round(v)),0.,specs[f].hi+1)):std::clamp(std::round(v),0.f,16777215.f);}
 return std::clamp(std::round(v),0.f,(j-layoutStart)%layoutWords<128?209.f:16777215.f);
}
inline double curve(double u,int k){u=std::clamp(u,0.,1.);return k==1?1-std::pow(1-u,3):k==2?u*u*(3-2*u):u;}
struct Recipe {
 bool bell=false;double v[Fields];Recipe(bool metal=false):bell(metal){for(int f=0;f<Fields;f++)v[f]=specs[f].initial;}
 double operator[](int f)const{return v[f];}
 bool enabled(int f)const{
  if(f==Direction&&!v[Speed])return false;
  if(bell&&(f==Palm||f==Firmness||f==Spread||f==Cup))return false;
  if(f>=CloseDelay&&f<=CloseCurve)return v[CloseOn]!=0;
  if(f>=ReleaseDelay&&f<=ReleaseCurve)return v[ReleaseOn]!=0;
  if(f==Velocity)return !v[Action]&&v[Fixed];
  if(f==VelocityVar||f==Fixed||(f>=Palm&&f<=WithdrawAfter))return !v[Action];
  return true;
 }
 void set(int f,double x){if(f>=0&&f<Fields&&std::isfinite(x))v[f]=std::clamp(std::round(x),specs[f].lo,specs[f].hi);}
 void project(){if(!bell&&!v[Face]){pm::play::Profile p{};p.v[pm::play::X]=int(v[X]);p.v[pm::play::Y]=int(v[Y]);p.project(pm::play::Dueto);v[X]=p[pm::play::X];v[Y]=p[pm::play::Y];}}
 void samplePosition(pm::dsp::Performance& rng){
  project();double cx=v[X],cy=v[Y],a=v[Rotation]*.017453292519943295,c=std::cos(a),s=std::sin(a),rx=v[XVar]*1.27,ry=v[YVar]*1.27;
  for(int j=0;j<32;j++){
   double u=rx?rng.draw():0,w=ry?rng.draw():0;if(!v[Shape]&&u*u+w*w>1)continue;
   int x=int(std::round(cx+c*u*rx-s*w*ry)),y=int(std::round(cy+s*u*rx+c*w*ry));
   if(x<0||x>127||y<0||y>127||(!bell&&!v[Face]&&pm::play::Profile::radius(x,y)>1))continue;
   double dx=c*(x-cx)+s*(y-cy),dy=c*(y-cy)-s*(x-cx);
   if(std::abs(dx)>rx+(rx?1e-8:.501)||std::abs(dy)>ry+(ry?1e-8:.501))continue;
   if(!v[Shape]&&rx&&ry&&dx*dx/(rx*rx)+dy*dy/(ry*ry)>1.00000001)continue;
   v[X]=x;v[Y]=y;break;
  }
 }
 double pressure(double ms,double initial=0)const{
  double target=v[Grip]*.01,closeEnd=v[CloseOn]?v[CloseDelay]+v[CloseTime]:0;
  if(v[CloseOn]&&ms<closeEnd)return ms<v[CloseDelay]?initial:initial+(target-initial)*curve(v[CloseTime]?(ms-v[CloseDelay])/v[CloseTime]:1,int(v[CloseCurve]));
  if(!v[ReleaseOn]||ms<closeEnd+v[ReleaseDelay])return target;
  return target*(1+(v[Remaining]*.01-1)*curve(v[ReleaseTime]?(ms-closeEnd-v[ReleaseDelay])/v[ReleaseTime]:1,int(v[ReleaseCurve])));
 }
};
// Named techniques are recipes only: no name or gesture reaches the solver.
inline Recipe preset(int art,int part=0){
 Recipe q(part==Campana);
 if(q.bell){
  q.set(Y,9);q.set(Angle,16);q.set(HandY,95);q.set(HandArea,38);q.set(ReleaseTime,60);
  switch(art){
  case Thumb:q.set(Grip,88);q.set(ReleaseOn,0);break;
  case Tip:q.set(Grip,45);break;
  case Martillo:q.set(Y,65);break;case Bass:q.set(Y,109);break;
  case Muffled:q.set(Y,65);q.set(Grip,88);q.set(ReleaseOn,0);break;
  case OpenSlap:q.set(Y,109);q.set(Grip,88);q.set(ReleaseOn,0);break;
  case Touch:q.set(Grip,100);q.set(HandY,9);q.set(ReleaseOn,0);break;
  case Rim:q.set(Y,2);q.set(Angle,40);break;
  case Choke:q.set(Action,1);q.set(Grip,100);q.set(CloseOn,1);q.set(ReleaseOn,0);break;
  case Press:q.set(Speed,65);q.set(Angle,60);q.set(WithdrawAfter,14);break;
  case Flam:q.set(Follow,50);q.set(WithdrawAfter,45);q.set(Withdraw,180);break;
  case MutedSlap:q.set(Y,65);q.set(Grip,45);break;
  case ShellTap:q.set(Face,1);q.set(Y,55);break;
  case Roll:q.set(Follow,30);q.set(WithdrawAfter,100);q.set(Withdraw,80);break;
  case LeftOpen:q.set(Face,2);q.set(Y,65);break;default:break;
  }return q;
 }
 if(art>=gestures::flat){constexpr int legacy[]={Open,Bass,Thumb,Tip,OpenSlap,Press,Roll,Thumb};art=legacy[std::clamp(art-int(gestures::flat),0,7)];}
 switch(art){
 case Flam:q.set(Firmness,82);q.set(Palm,10);q.set(Angle,10);q.set(Follow,80);q.set(Withdraw,160);q.set(WithdrawAfter,45);break;
 case Bass:q.set(Y,64);q.set(Palm,95);q.set(Firmness,30);q.set(Cup,15);break;
 case Thumb:q.set(Y,48);q.set(Palm,85);q.set(Grip,60);q.set(ReleaseTime,110);break;
 case Tip:q.set(Y,28);q.set(Palm,5);q.set(Spread,25);q.set(Grip,15);break;
 case Martillo:case MutedSlap:case OpenSlap:q.set(Y,14);q.set(Palm,8);q.set(Firmness,82);q.set(Angle,48);q.set(Cup,75);q.set(Follow,14);q.set(WithdrawAfter,5);if(art!=OpenSlap){q.set(Grip,85);q.set(ReleaseOn,0);}break;
 case Muffled:q.set(Grip,85);q.set(ReleaseOn,0);break;
 case Touch:q.set(Palm,8);q.set(Fixed,1);q.set(Velocity,32);break;
 case Rim:q.set(Face,1);q.set(Y,64);q.set(Palm,8);break;
 case Choke:q.set(Action,1);q.set(Grip,100);q.set(CloseOn,1);q.set(ReleaseOn,0);break;
 case Press:q.set(Action,1);q.set(Grip,70);q.set(CloseOn,1);q.set(CloseTime,120);q.set(ReleaseOn,0);break;
 case ShellTap:q.set(Face,2);q.set(Palm,12);break;
 case Roll:q.set(Y,45);q.set(Speed,35);q.set(Grip,30);q.set(Withdraw,0);q.set(WithdrawAfter,120);break;
 default:break;
 }return q;
}
inline void decode(const float* d,char* s){int n=0;for(int i=0;i<nameWords;i++){unsigned w=unsigned(d[i]);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)s[n++]=char(w&255);}s[n]=0;}
struct Book:pm::play::Book {
 const float* extra;
 int profileCount()const{return 16;}
 int layoutCount()const{return 13;}
 const char* partName(int part)const{return parts[std::clamp(part,0,2)];}
 // Display charts follow the rendered mesh; stored coordinates and scatter
 // remain in each surface's original normalized chart.
 pm::execution::Surface surface(int part,int face)const{
  using enum pm::execution::SurfaceShape;
  auto p=data-base+baseFor(part);
  if(part!=Campana){
   if(face==0)return {disk};
   if(face==2)return {rectangle};
   double r=diameter(p)/7.55;
   return {annulus,1,1,(r-.019)/(r+.071),1.5707963267948966,1,-1};
  }
  pm::execution::Surface out{trapezoid};
  // Art's Front, Bend and Side charts span 8, 4 and 8 segments of the
  // same 48-segment superellipse. Their arc lengths change along the bell.
  int begin=face==0?8:face==1?16:20,end=face==0?16:face==1?20:28;
  double belly=model(p).belly*p[Belly]*.01;
  auto span=[&](double u){
   double w=.46+.54*std::pow(u,belly),d=.27+.32*u,length=0;
   auto node=[&](int k){double a=6.283185307179586*k/48;return pm::execution::Point{w*std::copysign(std::pow(std::abs(std::cos(a)),.42),std::cos(a)),d*std::copysign(std::pow(std::abs(std::sin(a)),.42),std::sin(a))};};
   for(int k=begin;k<end;k++){auto a=node(k),b=node(k+1);length+=std::hypot(b.x-a.x,b.y-a.y);}return length;
  };
  double mouth=span(1);out.topWidth=span(0)/mouth;
  for(int j=0;j<=16;j++)out.rows.push_back({j/16.,span(1-j/16.)/mouth});
  return out;
 }
 pm::execution::Schema schema(int part)const{
  static constexpr const char* groups[]={"Position","Contact","Motion","Grip / closing","Release"};
  static constexpr const char* faces[]={"Head","Rim","Shell"},*bellFaces[]={"Front","Bend","Side"},*shapes[]={"Ellipse","Rectangle"},*curves[]={"Linear","Fast","S-curve"},*velocity[]={"From MIDI","Fixed"},*action[]={"Strike","Choke / press"},*sides[]={"From player","Left","Right"};
  static const auto hand=[](){std::array<Spec,Fields> table{};std::copy(std::begin(specs),std::end(specs),table.begin());
   table[X].variation=XVar;table[Y].variation=YVar;table[Velocity].variation=VelocityVar;table[Velocity].selector=Fixed;table[Grip].variation=GripVar;
   for(int f:{Face,HandFace}){table[f].choices=faces;table[f].choiceCount=3;}
   table[Shape].choices=shapes;table[Shape].choiceCount=2;
   for(int f:{CloseCurve,ReleaseCurve}){table[f].choices=curves;table[f].choiceCount=3;}
   table[Fixed].choices=velocity;table[Fixed].choiceCount=2;table[Action].choices=action;table[Action].choiceCount=2;
   table[Side].choices=sides;table[Side].choiceCount=3;table[CloseOn].toggle=table[ReleaseOn].toggle=true;
   return table;}();
  static const auto bell=[](){auto table=hand;
   for(int f:{Face,HandFace})table[f].choices=bellFaces;
   for(int f:{Palm,Firmness,Spread,Cup})table[f].group=-1;
   table[Angle].name="Incident angle";table[HandX].name="Grip X";table[HandY].name="Grip Y";table[HandArea].name="Grip area";
   table[Side].name="Beater hand";table[CloseOn].name="Close grip";table[ReleaseOn].name="Release grip";
   return table;}();
  return {(part==Campana?bell:hand).data(),Fields,groups,5,{X,Y,XVar,YVar,Rotation,Shape,Face},Action,part==Campana?"Move the beater independently of the hand supporting the bell.":"Finger and palm contact drive the head; the support hand has its own pressure and position.",true};
 }
 pm::execution::Preview preview(const Recipe& q)const{
  double end=(q[CloseOn]?q[CloseDelay]+q[CloseTime]:0)+(q[ReleaseOn]?q[ReleaseDelay]+q[ReleaseTime]:0);
  pm::execution::Preview preview{q.bell?"Supporting hand pressure":"Hand pressure","ms","%",std::max(100.,end),100};
  for(int i=0;i<=120;i++){double t=preview.xMax*i/120;preview.points.push_back({t,q.pressure(t)*100});}return preview;
 }
 int layout()const{return extra[0]?4+int(extra[0]):pm::play::Book::layout();}
 int routeId(int l,int n)const{return l<5?base+keys+l*128+n:layoutId(l,n);}
 pm::play::Route routeAt(int l,int n)const{
  if(n<0||n>127)return {};
  if(l<5){// Base routing needs only a different layout selector.
   int code=int(data[keys+l*128+n]);if(code)return code==1?pm::play::Route{-2}:((code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{-2});
   if(l==0){if(n>=firstNote&&n<firstNote+slots*12)return {(n-firstNote)/12,legacyProfile((n-firstNote)%12,(n-firstNote)/12)};return {};}
   // Resolve factory layout without modifying stored state.
   static constexpr int patterns[4][12]={{0x11,0x16,0x02,0x03,0x00,0x10,0x12,0x01,0x13,0x07,0x06,0x05},{0x00,0x07,0x04,0x06,0x05,0x10,0x13,0x01,0x02,0x20,0x03,0x21},{0x04,0x07,0x05,0x06,0x02,0x00,0x03,0x10,0x12,0x11,0x20,0x21},{0x01,0x13,0x02,0x06,0x05,0x03,0x12,0x00,0x14,0x11,0x20,0x07}};
   int j=n-firstNote;if(j<0||j>=12)return {};int c=patterns[l-1][j];return {(c>>4)%slots,c&15};
  }
  int c=int(extra[routeId(l,n)-first]);return c<2?pm::play::Route{c==1?-2:-1}:((c-2)/16<slots?pm::play::Route{(c-2)/16,(c-2)%16}:pm::play::Route{-2});
 }
 static int legacyProfile(int art,int part=0){constexpr int p[]={0,4,5,2,1,6,3,7,8,9,10,11},bell[]={0,2,8,1,7,2,2,6,3,9,10,11};return (part==Campana?bell:p)[(art<0?0:art>11?11:art)];}
 pm::play::Route route(int n)const{return routeAt(layout(),n);}
 Recipe recipe(int p,int part=0)const{
  constexpr int arts[]={Open,Bass,Martillo,OpenSlap,Thumb,Tip,Muffled,Touch,Rim,Choke,Press,Flam};
  constexpr int bellArts[]={Open,Martillo,Thumb,Rim,ShellTap,LeftOpen,Touch,Bass,Tip,Choke,Press,Flam};
  Recipe q=preset((part==Campana?bellArts:arts)[p>=8&&legacyAuthored(p,part)?p%8:p%12],part);
  auto old=pm::play::Book::read({part,p});
  if(data[start({part,p})+pm::play::Gesture])q=preset(part==Campana?old[pm::play::Gesture]:int(gestures::flat)+old[pm::play::Gesture],part);
  const float* legacy=data-base+baseFor(part);
  if(p==0&&!data[start({part,p})+pm::play::Gesture]){
   int action=int(legacy[Art]);
   if(part!=Campana&&data[-base+Gestures::id(part)]>0)action=Gestures::selected(data-base,part,action);
   if(action)q=preset(action,part);
  }
  for(auto pair:{std::pair{Firmness,::Firm},{Palm,::Span},{duetoexec::Angle,::Angle},{duetoexec::Cup,::Cup},{Grip,::Pressure},{ReleaseTime,::Release},{ReleaseDelay,::Delay},{Remaining,::FinalGrip},{ReleaseCurve,::Curve}})
   if(legacy[pair.second]!=::fields[pair.second].start)q.set(pair.first,legacy[pair.second]);
  // Only import authored legacy values; canonical factory recipes own defaults.
  for(auto pair:{std::pair{X,pm::play::X},{Y,pm::play::Y},{Rotation,pm::play::Rotation},{Shape,pm::play::Shape},{Face,pm::play::Face},{Grip,pm::play::Pressure},{GripVar,pm::play::PressureSpread},{ReleaseTime,pm::play::Release}})
   if(data[start({part,p})+pair.second])q.set(pair.first,old[pair.second]);
  if(data[start({part,p})+pm::play::SpreadX])q.set(XVar,old[pm::play::SpreadX]/1.27);
  if(data[start({part,p})+pm::play::SpreadY])q.set(YVar,old[pm::play::SpreadY]/1.27);
  for(int f=0;f<Fields;f++)if(float raw=extra[id(p,f,part)-first])q.set(f,raw-1);
  q.project();return q;
 }
 void name(pm::play::Route r,char* s)const{decode(extra+id(r.index,Fields,r.part)-first,s);if(!*s&&legacyAuthored(r.index,r.part)){pm::play::Book::name(r,s);return;}if(!*s){constexpr const char* names[]={"Open tone","Bass","Closed slap","Open slap","Heel","Toe","Mute","Touch","Rim","Choke","Press","Rebound"};constexpr const char* bellNames[]={"Mouth","Body","Muted mouth","Lip","Bend","Side","Dead lip","Back","Half mouth","Choke","Glance","Rebound"};if(r.index<12)std::snprintf(s,25,"%s",(r.part==Campana?bellNames:names)[r.index]);else std::snprintf(s,25,"User %d",r.index-11);}}
 bool legacyAuthored(int p,int part=0)const{for(int j=0;j<pm::play::Book::words;j++)if(data[start({part,p})+j])return true;return false;}
 bool used(int p,int part=0)const{if(legacyAuthored(p,part))return true;for(int f=0;f<words;f++)if(extra[id(p,f,part)-first])return true;for(int l=0;l<13;l++)if(layoutUsed(l))for(int n=0;n<128;n++){auto r=routeAt(l,n);if(r.assigned()&&bank(r.part)==bank(part)&&r.index==p)return true;}return false;}
 bool layoutUsed(int l)const{if(l<5)return true;for(int f=0;f<layoutWords;f++)if(extra[layoutId(l,f)-first])return true;return false;}
 void layoutName(int l,char* s)const{if(l<5)std::snprintf(s,25,"%s",pm::play::layouts[l]);else decode(extra+layoutId(l,128)-first,s);}
};
inline Book book(const float* legacy,const float* extra,int count){return {{pm::play::Dueto,Executions::first,count,legacy+Executions::first},extra};}
struct Draft {
 int note=-1,part=0,profile=0,layout=0,mode=0;Recipe recipe;bool copy=false,copyLayout=false,dirty=false,silent=false;std::string name,layoutName,error;
 void load(Book b,int n,int selected){note=n;layout=b.layout();mode=b.mode();auto r=b.route(n);silent=r.silent();part=r.assigned()?r.part:selected;select(b,r.assigned()?r.index:0);copy=copyLayout=dirty=false;error.clear();char text[25];b.layoutName(layout,text);layoutName=text;}
 void select(Book b,int p){profile=std::clamp(p,0,15);recipe=b.recipe(profile,part);char text[25];b.name({part,profile},text);name=text;dirty=true;}
 void edit(int f,double value){recipe.set(f,value);
 if(f==X||f==Y||f==Face)recipe.project();
 dirty=true;}
 void place(double x,double y){recipe.set(X,x);recipe.set(Y,y);recipe.project();dirty=true;}
 void assign(Book b,int nextPart,int nextProfile){int previous=part;part=std::clamp(nextPart,0,b.slots-1);if(nextProfile!=profile||bank(previous)!=bank(part))select(b,nextProfile);dirty=true;}
 template<class Fn>void affected(Book b,Fn fn)const{if(!copy)for(int l=0;l<13;l++)if(b.layoutUsed(l))for(int n=0;n<128;n++){auto r=b.routeAt(l,n);if(r.assigned()&&bank(r.part)==bank(part)&&r.index==profile)fn(l,n,r.part);}}
 static bool valid(const std::string& s){return !s.empty()&&s.size()<=24&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<127;});}
 template<class Write>bool save(Book b,Write write){
  error.clear();for(int f=0;f<Fields;f++)if(!std::isfinite(recipe[f])||recipe[f]<specs[f].lo||recipe[f]>specs[f].hi){error="Invalid physical profile";return false;}int p=profile,l=layout;if(note<0||note>127||part<0||part>=b.slots){error="Select an active drum and MIDI key";return false;}
  if(copy){if(!valid(name)){error="Enter a profile name (1-24 characters)";return false;}char text[25];for(int j=0;j<16;j++){b.name({part,j},text);if(name==text){error="Profile name already exists";return false;}}p=-1;for(int j=12;j<16;j++)if(!b.used(j,part)){p=j;break;}if(p<0){error="All four user profiles are in use";return false;}}
  if(copyLayout){if(!valid(layoutName)){error="Enter a layout name";return false;}l=-1;char text[25];for(int j=0;j<13;j++)if(b.layoutUsed(j)){b.layoutName(j,text);if(layoutName==text){error="Layout name already exists";return false;}}for(int j=5;j<13;j++)if(!b.layoutUsed(j)){l=j;break;}if(l<0){error="All user layouts are in use";return false;}}
  auto put=[&](int id,const std::string& s){for(int i=0;i<nameWords;i++){unsigned w=0;for(int j=0;j<3;j++)if(i*3+j<int(s.size()))w|=unsigned(s[i*3+j])<<(8*j);write(id+i,float(w));}};
  if(copyLayout){for(int n=0;n<128;n++)write(layoutId(l,n),b.routeAt(layout,n).code());put(layoutId(l,128),layoutName);}
  if(!silent){for(int f=0;f<Fields;f++)write(id(p,f,part),recipe[f]+1);if(copy)put(id(p,Fields,part),name);}
  write(b.base+pm::play::Book::modeId,mode);write(b.routeId(l,note),silent?1:pm::play::Route{part,p}.code());write(first,l<5?0:l-4);if(l<5)write(b.base,l);
  dirty=false;return true;
 }
};
struct Audition {int part=0,velocity=112;Recipe recipe;};
inline Control beaterSpec(int i){constexpr Control list[]={{"Beater mass","beater_mass","g",5,120,28},{"Beater length","beater_length","cm",10,40,25},{"Beater friction","beater_friction","%",0,100,35}};return list[std::clamp(i-beaterFirst,0,2)];}
struct Beater {double mass=28,length=25,friction=35;};
}
