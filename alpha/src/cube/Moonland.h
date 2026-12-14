#pragma once
#include <algorithm>
#include <cmath>
#include "cube/WorldDimensions.h"

// World-space samples. All passes (including the low resolution survey)
// see the same country, independent of the order in which zones are loaded.
namespace cube::glade {
inline unsigned hash(unsigned s,int a,int b) {
    unsigned n=s^(unsigned(a)*0x9e3779b9u)^(unsigned(b)*0x27d4eb2du);
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return n^(n>>16);
}
inline float ease(float f) {f=std::clamp(f,0.f,1.f);return f*f*(3-2*f);}
inline float noise(unsigned s,int a,int b,int width) {
    int x=a/width,y=b/width;
    float u=ease(float(a%width)/width),v=ease(float(b%width)/width);
    auto n=[&](int i,int j){return float(hash(s,i,j)&65535)/32768-1;};
    return (1-v)*((1-u)*n(x,y)+u*n(x+1,y))+v*((1-u)*n(x,y+1)+u*n(x+1,y+1));
}
enum Habitat { Boughs, Meadow, Mirror, Fold, Hush, Star };
constexpr const wchar_t *district[]={L"White Boughs",L"Lantern Meadows",L"Mirrorwater",
                                    L"Folded Hills",L"Hushwood",L"Starfall Hollows"};
struct Country {
    unsigned key=0;
    int cx=0,cy=0,dx=0,dy=0;
    float mix=0;
    int kind=0;
    explicit operator bool()const{return mix>.49f;}
};
constexpr int homeX=worldBlockCoordinate(0)-24*BlocksPerSceneryRecord+1152;
constexpr int homeY=worldBlockCoordinate(0)+1152;
constexpr int stride=30*256;
inline int nearestCell(int t) {return (t+stride/2+stride*1200)/stride-1200;}
inline Country at(int seed,int x,int y) {
    int a=nearestCell(x-homeX),b=nearestCell(y-homeY-stride/2);
    unsigned h=hash(seed^0x4d474c44u,a,b);
    // The first valley has a known bearing from the starting hamlet.
    const bool first=a==0 && b==0;
    int cx=homeX+stride*a+(first?0:(int(h%7)-3)*256);
    int cy=homeY+stride*b+(first?16*256:stride/2+(int((h>>6)%5)-2)*256);
    int u=x-cx,v=y-cy;
    if(std::abs(u)>1920 || std::abs(v)>1920)return {};
    float radial=std::sqrt(float(u*u)+1.08f*v*v);
    float edge=1580.f+220*noise(h,x,y,580)+75*noise(h+1,x,y,200)-radial;
    if(edge<=0)return {};
    float weight=ease(edge/360.f);
    if(!a && (b==-1 || b==0))weight*=ease((std::abs(y-homeY)-2910.f)/280.f);
    if(weight<=0)return {};
    // Six catchments, with a different broad prevailing landscape per valley.
    const float ax=u+noise(h+2,x,y,380)*145,ay=v+noise(h+3,x,y,430)*164;
    int index=0;float best=1.e10f;
    constexpr int centers[][2]={{-460,-485},{128,-610},{0,0},{655,62},{-530,390},{235,625}};
    for(int i=0;i<6;++i){
        const float rx=ax-centers[i][0],ry=ay-centers[i][1];
        float d=(rx*rx+ry*ry)*(unsigned(i)==(h>>9)%6?.58f:1.f);
        if(d<best){best=d;index=i;}
    }
    return {h,cx,cy,u,v,weight,index};
}
inline float relief(const Country &c,int x,int y,float before) {
    if(c.mix<=0)return before;
    // Continuous envelopes, never quantized at a vegetation boundary.
    auto hill=[&](int a,int b,float radius) {
        float u=float(c.dx-a)/radius,v=float(c.dy-b)/radius;
        return ease(1.f-u*u-v*v);
    };
    auto ripple=noise(c.key+5,x,y,124);
    const float folds=hill(695,80,650);
    const float rib=.5f+.5f*std::sin(c.dx*.058f+c.dy*.021f+ripple*1.3f);
    const float hollow=hill(235,680,570);
    const float glass=std::hypot(float((x+92)%184-92),float((y+92)%184-92))+ripple*14;
    float raised=hill(-525,430,440)*16+folds*(16+rib*rib*46);
    raised+=hollow*(ease(1-std::abs(glass-50)/22)*14-ease(1-glass/47)*14);
    float plateau=61.f+float(c.key%13)+noise(c.key+4,x,y,370)*31+ripple*8
        +noise(c.key+6,x,y,49)*2+raised-hill(128,-610,430)*25;
    plateau+=(53.f-plateau)*hill(0,0,410);
    // The observatory sits on a shoulder between the pleats. Preserve
    // the ribs beyond the approach without putting a cliff in the dome.
    const float bench=ease((122.f-std::hypot(float(c.dx-512),float(c.dy)))/68.f);
    plateau+=(94.f+float(c.key%7)-plateau)*bench;
    return before+c.mix*(plateau-before);
}
constexpr int Sunrise = 8, Sunset = 16, Hour = 3600000;
inline bool dusk(int t){return t>=Sunset*Hour && t<(Sunset+2)*Hour;}
inline bool night(int t){return t>=Sunset*Hour || t<Sunrise*Hour;}
inline bool dawn(int t){return t>=Sunrise*Hour && t<(Sunrise+3)*Hour;}

// Keep a single civil clock for calendars, weather and multiplayer. Bend the
// solar angle through the terrain blend so crossing the treeline is gradual.
struct Sun { float hour, light; };
inline Sun sunlight(int ms, float mix) {
    const float h = std::clamp(ms / float(Hour), 0.f, 24.f);
    const float rise = 4.f + (Sunrise - 4.f) * std::clamp(mix,0.f,1.f);
    const float fromMidnight = 12.f - std::abs(h - 12.f);
    const float a = fromMidnight < rise ? fromMidnight * 6.f / rise
                  : 6.f + (fromMidnight - rise) * 6.f / (12.f - rise);
    // Twilight straddles the horizon. Match the two halves exactly at noon.
    const float light = .5f * ease((a - 4.f) * .5f) + .5f * ease((a - 6.f) / 3.75f);
    return {h <= 12.f ? a : 24.f - a, light};
}
inline Sun localSun(int ms, bool living, int seed, int x, int y) {
    return sunlight(ms, living ? at(seed,x,y).mix : 0.f);
}
// Distinct in-world finishes for repairable pieces. A repair can only
// replace its own original block, never a player build on the same tile.
enum Finish {wickGlass=0x393e57, emptyYoke=0x724a29, shutter=0x835032,
    mailSeal=0xad3636, snag=0x715437, cache=0xbc9276, spindle=0x97756c, sluice=0x80634c};
enum Place { Wild=-1, Wick, Tower, Mill, SkyHall, Ball, Crown, Inn, Orchard, Sleepers, Exchange, Ferry, Mile,
             Bath, Loom, Picnic, Split, Organ, Ford, Gulp, Gate, Bandit, Crossing, Lamps, Garden, Choir, Cheese, Regatta };
constexpr const wchar_t *title[]={L"Wickwater",L"The Drowned Bell Tower",L"The Orchard Under the Hill",
    L"The Observatory Below",L"Palace of Empty Coats",L"The Hollow Crown",L"The Inn with Two Front Doors",
    L"The Upside-Down Orchard",L"Seven Sleepers",L"The Crow Exchange",L"The Dry Ferry",L"The Crooked Mile",
    L"The Bathhouse Spring",L"The Moth Loom",L"The Last Picnic",L"The Split Star",L"The Reed Organ",
    L"The Painted Ford",L"Old Gulp",L"The Antler Gate",L"The Hundred-Footed Bandit",L"The Great Crossing",
    L"A Night Without Lamps",L"The Falling Garden",L"The Fog Choir",L"Breakfast for a Giant",L"The Lantern Regatta"};
inline int place(const Country &c) {
    if(c.mix<.77f)return Wild;
    const int a=c.dx/256,b=c.dy/256;
    if(!a && !b)return Wick;
    if(a==0 && b==1)return Tower;
    if(a==-2 && b==-1)return Mill;
    if(a==2 && b==0)return SkyHall;
    if(a==1 && b==2)return Ball;
    if(a==-2 && b==2)return Crown;
    if(a==-1 && b==-1)return Picnic;
    if(a==1 && b==-1)return Ford;
    if(std::abs(a)>4 || std::abs(b)>4)return Wild;
    // A permutation of the remaining sites, repeated on the outskirts so
    // a protected road, fortress or town can veto a plot without losing it.
    unsigned n=0;
    for(int j=-4;j<=4;++j)for(int i=-4;i<=4;++i) {
        if((!i && (j==0 || j==1)) || (i==-2 && (j==-1 || j==2)) || (i==2 && !j) ||
           (i==1 && j==2) || (std::abs(i)==1 && j==-1))continue;
        if(i==a && j==b) {
            int p=Inn+int((n*7+c.key%19)%19);
            if(p>=Picnic)++p;
            if(p>=Ford)++p;
            return p;
        }
        ++n;
    }
    return Wild;
}
}
