// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <algorithm>
#include <cstddef>

enum ShellMaterial {Oak,Ash,Glass,Hardwood,Resin};
enum Skin {Hide,Thick,Fibre};
constexpr int Macho=0,Hembra=1,Campana=2;
constexpr const char* parts[]={"Macho","Hembra","Campana"};
// The main near-rim resonance and two other strong peaks. A measured
// overtone can be louder than the perceived pitch. See docs/Model.md.
struct VoiceFit {float hz,decay,companion,body,edge,tap;};
struct Pair {
    const char* name;
    float high,low,depth,flare;
    ShellMaterial shell;
    Skin skin;
    unsigned rgb;
    VoiceFit macho,hembra;
    int lugs=4;
};
constexpr Pair pairs[]={
    {"Studio II",7.25,8.625,6.8,1.04,Oak,Hide,0xc05126,
        {757,.63,1149,336,.84,1.42},{298,.48,455,238,.58,.86}},
    {"Aspire Oak",6.75,8,6.45,1.05,Oak,Hide,0xbe7238,
        {758,.65,1128,319,.76,1.90},{299,.72,458,267,.45,.95}},
    {"Barrio",7,8,6.4,1.07,Hardwood,Thick,0xb83d33,
        {516,.38,734,318,.61,1.25},{265,.35,431,155,.43,.97}},
    {"Club ABS",6.5,7.5,6.0,1.03,Resin,Hide,0xef8a32,
        {595,.32,912,305,.45,1.25},{351,.41,525,197,.47,1.06}},
    {"Coral Glass",7,8.5,6.75,1.045,Glass,Hide,0x146585,
        {655,.385,1210,314,.66,1.4},{351,.35,446,222,.32,1.55}},
    {"Dandy Nine",7.25,9,7.1,1.04,Oak,Thick,0x894127,
        {692,.52,1036,329,.6,1.16},{284,.62,439,173,.57,.77}},
    {"Galaxy Ash",7.25,8.625,7.1,1.03,Ash,Hide,0xd18c48,
        {729,.56,1100,334,.75,1.55},{305,.63,458,236,.71,.84}},
    {"Harbor Five",7,9,7,1.065,Hardwood,Hide,0x784027,
        {797,.48,1165,353,.77,1.62},{289,.51,410,173,.34,1.04},5},
    {"Island Six",6,7,5.75,1.075,Hardwood,Hide,0xbc782b,
        {331,.39,538,205,.29,1.0},{299,.35,611,168,.35,.92}},
    {"Mariano",7,8.5,6.8,1.07,Hardwood,Thick,0xce813f,
        {632,.68,970,328,.47,1.55},{289,.65,442,205,.44,1.07}},
    {"Matador",7.25,8.625,6.95,1.05,Oak,Hide,0x833729,
        {730,.49,1125,350,.53,1.65},{304,.80,437,218,.46,1.16}},
    {"Mini Wood",3.5,4.25,3.4,1.04,Oak,Hide,0xe2a457,
        {614,.26,924,510,.43,1.2},{456,.29,924,265,.5,.93}},
    {"Night Glass",7.25,8.625,6.9,1.025,Glass,Fibre,0x283775,
        {820,.42,1240,382,.76,1.7},{428,.52,731,239,.53,1.12}},
    {"Patio",7,8.5,6.5,1.04,Oak,Hide,0xab5627,
        {803,.36,1113,559,.38,1.3},{431,.4,608,216,.42,.95}},
    {"Sol de Cuba",7.25,8.625,6.85,1.045,Hardwood,Hide,0x218675,
        {843,.24,824,370,.57,.6},{314,.43,658,231,.48,.54}},
    {"Spectrum",7,8.5,6.7,1.045,Hardwood,Hide,0x495362,
        {594,.48,1122,300,.69,1.52},{353,.33,376,231,.51,1.56}}
};
constexpr int pairCount=std::size(pairs);
struct Drum {
    const char *name,*role;
    float diameter,height,open,decay,belly;
    ShellMaterial shell;
    Skin skin;
    unsigned color;
    float companion,body,edge,tap;
    int lugs;
};
// The first two dimensions for a bell are shell length and mouth width.
// Material indices refer to metal and beater choices in the bell editor.
constexpr Drum bells[]={
    {"Bronze Son","Campana",8,4.75,518,.50,1.21,Oak,Hide,0xbc8a48,1087,933,.92,1,0},
    {"Black Steel","Campana",8.5,4.95,452,.42,1.25,Ash,Hide,0x474758,893,745,.81,1.27,0},
    {"Bright Chico","Campana",6.25,3.7,679,.37,1.17,Glass,Thick,0xd1b05f,1377,1122,.78,1.29,0},
    {"Deep Calle","Campana",9.5,5.6,374,.61,1.26,Hardwood,Hide,0x616f77,711,573,.72,.92,0},
    {"Old Brass","Campana",7.75,4.15,489,.33,1.15,Glass,Fibre,0xc87837,947,800,.63,.88,0},
    {"Silver Claro","Campana",7.5,4.35,577,.63,1.16,Resin,Thick,0x97acba,1163,971,.95,1.10,0}
};
constexpr int bellCount=std::size(bells),bellBase=pairCount*2;
constexpr int profileBase(int part){return part*pairCount;}
constexpr int profileCount(int part){return part==Campana?bellCount:pairCount;}
constexpr auto drums=[]{
    std::array<Drum,bellBase+bellCount> result{};
    for(int i=0;i<pairCount;i++)for(int d=0;d<2;d++){
        auto p=pairs[i];auto v=d?p.hembra:p.macho;
        result[profileBase(d)+i]={p.name,parts[d],d?p.low:p.high,p.depth,v.hz,v.decay,
            p.flare,p.shell,p.skin,p.rgb,v.companion,v.body,v.edge,v.tap,p.lugs};
    }
    for(int i=0;i<bellCount;i++)result[bellBase+i]=bells[i];
    return result;
}();
constexpr int drumCount=std::size(drums);
// Preserve stable host IDs and kit values independently of browser order.
constexpr auto order=[]{
    std::array<int,drumCount> ids{};
    auto before=[](const char* a,const char* b){
        while(*a&&*a==*b){++a;++b;}
        return *a<*b;
    };
    for(int d=0;d<3;d++)
        for(int i=profileBase(d);i<profileBase(d)+profileCount(d);i++){
            int at=i;
            while(at>profileBase(d)&&before(drums[i].name,drums[ids[at-1]].name)){
                ids[at]=ids[at-1];--at;
            }
            ids[at]=i;
        }
    return ids;
}();
inline int stepProfile(int id,int step){
    int d=id>=bellBase?2:id/pairCount,start=profileBase(d),n=profileCount(d);
    int at=int(std::find(order.begin(),order.end(),id)-order.begin())-start;
    return order[start+(at+step+n)%n];
}
