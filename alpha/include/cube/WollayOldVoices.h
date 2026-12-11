#pragma once
#include "cube/Fixed.h"
#include "cube/WollayCrown.h"
#include <string>
#include <list>

namespace cube {
class Creature; struct Item; struct Interaction; struct ServerUpdates;
namespace voices {
using wollay::WardPoint;
using wollay::CrownPlan;
enum Culture { Engine, Giants, Celestial, Dwarven, Grove };
// Offering (2.2.6): the four culture niches in the shrine below the Knotted
// Grove. Their tag carries the culture (bits 8-10), not Grove.
enum Station { Tablet=1, Watcher, Bough, RootArch, StarArch, ShadeArch, Dais, Return, Offering };
enum Answer { History=1, Gaze, Leaves, Turn, Fold, Chamber, Prayer, Outside, Niche };
constexpr int Mark=0x4f560000, RelicMark=0x4f590000, ReplyBase=0x4f560100, GiftMark=0x4f5a0000;
// Prayer replies carry these flags in the passage anchor instead of the arch step.
constexpr int FirstGift=1<<4, CrownGift=1<<5, CrownDone=1<<6;
inline bool marked(int tag) { return (tag&0xffff0000)==Mark; }
inline bool answered(int reply) { return reply>ReplyBase && reply<=ReplyBase+Niche; }
inline int processionU(const CrownPlan &p,int k) { return -p.span+(k==Grove?1664:2432+k*512); }
inline WardPoint site(const CrownPlan &p,int k,int x=0,int y=0)
{
    return wollay::crownWorld(p,processionU(p,k)+x,96+y);
}
inline bool occupiesProcession(const CrownPlan &p,int x,int y)
{
    auto local=wollay::crownLocal(p,x,y);
    if (local.v<48 || local.v>144) return false;
    for (int k=Engine;k<=Grove;++k)
        if (wollay::magnitude(local.u-processionU(p,k))<=(k==Grove?60:45)) return true;
    return false;
}
inline int artifactCode(const CrownPlan &p,int k) { return RelicMark|int(p.key&0x1fff)<<3|k; }
enum Stone { Empty, Blockwork, Metal, Gold, Glow, Bark, LeavesStone };
inline int depth(int culture,int y)
{
    if(culture!=Dwarven) return 0;
    return y<-30?0:y<-15? -((y+30)*10/15):-10;
}
inline bool hearsMonument(int culture,int dx,int dy,int heightAboveFloor)
{
    return culture>=Engine && culture<=Dwarven && wollay::magnitude(dx)<=32 &&
        wollay::magnitude(dy)<=25 && wollay::magnitude(heightAboveFloor-depth(culture,dy))<=14;
}

inline Stone architecture(int c,int x,int y,int z)
{
    int a=wollay::magnitude(x),b=wollay::magnitude(y);
    if (z<1 || a>29 || b>23) return Empty;
    switch(c) {
    case Engine:
        if(y==-17 && a<=5) {
            if ((a==4 || a==5) && z<=8) return z==2 || z==6?Gold:Metal;
            if (a<4 && (z==7 || z==8)) return z==7 && a<=1?Glow:Metal;
            return Empty;
        }
        if(b==17 && a<26 && z<=4) return (x+30)%7<2?Metal:Blockwork;
        if((a==20 || a==14) && b<=11 && z<=9 && (b==11 || z>=7)) return Metal;
        if(x>=-7 && x<=7 && y>=4 && y<=12 && z<=6) return z==6?Glow:Metal;
        break;
    case Giants:
        if((x==-19 || x==0 || x==19) && b<=12 && ((b>=8 && z<=22) || (z>=20 && z<=23))) return z==20?Gold:Blockwork;
        if(a<=7 && y>=16 && z<=3) return Metal;
        break;
    case Celestial:
        if((x==-21 || x==-7 || x==7 || x==21) && b<=14 && b>=4 &&
           (b>=12?z<=11:z==10+(13-b)/2)) return z>=12?Gold:Blockwork;
        if(a*a+(y-8)*(y-8)>=65 && a*a+(y-8)*(y-8)<=90 && z==1) return Glow;
        break;
    case Dwarven:
        if(b<=16 && a<=26) {
            if((a==26 || y==16) && z<=11) return (z==4 || z==9)?Metal:Blockwork;
            if(y==-16 && a>3 && z<=11) return Metal;
            if((a==17 || a==9) && b%8==0 && z<=9 && z>=2) return z==8?Gold:Blockwork;
            if(z==11 || (a>=22 && z==10)) return Blockwork;
        }
        break;
    }
    return Empty;
}
struct Memory { int magic=0x4f560101,words=0,step=0,seen=0,heard=0; };
// heard: bit 0 the fifth note was rung (first gift), bit 1 the bell rang with all four voices.
inline bool valid(const Memory &s) { return s.magic==0x4f560101 && !(s.words&~15) && s.step>=0 && s.step<3 && !(s.seen&~15) && s.heard>=0 && s.heard<=3; }
struct Choice { Answer reply; bool move; bool underground; };
inline Choice visit(Memory &s,int k,int station)
{
    if(station==Tablet && k<Grove) { s.words|=1<<k;s.seen|=1<<k;return {History,false,false}; }
    if(station==Offering) return {Niche,false,false};
    if(station==Dais) { s.heard|=1;return {Prayer,false,false}; }
    if(station==Return) { s.step=0;return {Outside,true,false}; }
    if(station==Watcher) return {Gaze,false,false};
    if(station==Bough) return {Leaves,false,false};
    const int rule[]={ShadeArch,StarArch,RootArch};
    if(station!=rule[s.step]) { s.step=0;return {Turn,true,false}; }
    if(++s.step==3) {s.step=0;return {Chamber,true,true};}
    return {Fold,true,false};
}
inline int resonance(int dx,int dy)
{
    if(wollay::magnitude(dx)>96 || wollay::magnitude(dy)>96) return 0;
    int d=dx*dx+dy*dy;
    return d<=100?4:d<=625?3:d<=2304?2:d<=9216?1:0;
}
inline bool stormTracks(int day,int time,int &stormDay)
{
    stormDay=time<6*3600000?day-1:day;
    return time>=18*3600000 || time<6*3600000;
}
inline bool listening(int elapsed,int &quiet,bool moving)
{
    if(moving) { quiet=0;return false; }
    int before=quiet;quiet=wollay::nearer(10000,quiet+wollay::nearer(10000,elapsed));
    if(quiet>=9500) {quiet=2400;return true;}
    return before<2400 && quiet>=2400;
}
inline std::wstring inscription(int words)
{
    const wchar_t *glyph[]={L"SHAD",L"ASTRA",L"RAD",L"UNA"};
    const wchar_t *meaning[]={L"shade",L"star",L"root",L"beneath"};
    std::wstring text;
    for(int i=0;i<4;++i){if(i)text+=L" / ";text+=(words&(1<<i))?meaning[i]:glyph[i];}
    return text;
}
std::wstring describe(int reply,int k,int words,int step);
const wchar_t *label(int tag);
const wchar_t *artifactName(const Item &);
// The two shrine gifts (a ring for the fifth note, a pendant for all four voices).
const wchar_t *giftName(const Item &);
// The grove keeper's one line, chosen from what this client knows of the local traveler.
const wchar_t *keeperLine();
// Client copy of the local traveler's grove progress, from an answered passage.
void remember(int reply,int anchor,unsigned words);
bool place(World &,const plasma::Vector<3,Fixed> &,std::wstring &,std::wstring &);
float chamberLight(World &,const plasma::Vector<3,Fixed> &,plasma::Vector<4,float> &,
                   plasma::Vector<4,float> &,plasma::Vector<4,float> &);
void build(World &,Zone &);
void operate(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void takeGuardedRelic(World &,const Interaction &,int x,int y,ServerUpdates &);
constexpr int GroveHoof=0x475650,GroveLeafTurn=0x475651;
inline int thresholdCrossed(float oldX,float oldY,float x,float y,float height) {
    if(oldY>=18.5f || y<18.5f || height<.3f || height>4.5f)return -1;
    const float dx=x-oldX,dy=y-oldY;
    if(dx*dx+dy*dy>64.f || dy<=0.f)return -1;
    const float intercept=oldX+(18.5f-oldY)*dx/dy;
    for(int i=0;i<3;++i)if(std::abs(intercept-(3.f+13.f*i))<=2.75f)return i;
    return -1;
}
void turnWatcher(World &,Zone &,const std::list<Creature *> &,ServerUpdates &);
void soundsAndSigns(World &,Creature &,int,ServerUpdates &);
}
}
