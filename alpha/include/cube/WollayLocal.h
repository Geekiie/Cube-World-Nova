#pragma once
#include "cube/WollayCrown.h"
#include <cstdint>
#include <cstdlib>
#include <string>

namespace cube {
class Creature; struct Interaction; struct Item; struct ServerUpdates;
namespace local {
constexpr int Marker=0x4c440000, Actor=0x4c410000, Gift=0x4c570000, ReplyBase=0x4c440100;
constexpr long long SpringWolfId=0x506b000000000005LL;
enum Place { Pot=1,ReedPipe,Bath,Weaver };
constexpr int SpringVapor=0x4c5650, ReedVoice=0x5b74;
#define NOVA_REEDWAKE_PROCESSION 1
enum class FairWork { Rest, Winding, Open, Clearing };
inline int daysToFair(int seed,int day,int time) {
    const unsigned phase=(unsigned(day)+((unsigned(seed)>>4)&31u))&31u;
    const int days=int((18u-phase)&31u);
    return days==0 && time>=20*3600000?32:days;
}
inline FairWork fairWork(int seed,int day,int time) {
    const int hour=time/3600000;
    const int days=daysToFair(seed,day,0);
    if (days==1 && hour>=16 && hour<20) return FairWork::Winding;
    if (days!=0) return FairWork::Rest;
    if (hour>=7 && hour<9) return FairWork::Winding;
    if (hour>=9 && hour<20) return FairWork::Open;
    return hour>=20 && hour<22?FairWork::Clearing:FairWork::Rest;
}
enum Resident { Cook=1,Minstrel,WeaverGuest,SpringWolf };
enum Keepsake { Broth=1,Shawl,Stone,FeastBowl };
enum Entry { Bathing=1,Festival=2,Recipe=4,Cooked=8,Song=16,Played=32,Calmed=64,Title=128,Story=256,Cloth=512,PickedStone=1024,AteAtFeast=2048 };
enum Reply { Quiet=0,Steam,Invitation,Taught,Learned,WaitForSong,MissingFood,Dinner,FullBowl,AlreadyServed,NeedSong,Music,WolfListens,OldStory,Thread,Bathstone,NeedFiber,OutOfSeason,UnderTheEaves };
struct Memory {
    int magic=0x4c440101,bits=0,lastFeast=-1;
};
struct Journal { long long player=0;int seed=0,bits=0;unsigned owner=0; };
inline bool valid(const Memory &m) {return m.magic==0x4c440101 && (m.bits&~4095)==0 && m.lastFeast>=-1;}
inline bool tagged(int tag){return (tag&0xffff0000)==Marker;}
inline bool resident(int tag){return (tag&0xffff0000)==Actor;}
inline bool holdingVerse(int tag) { return resident(tag) && (tag&255)==Minstrel && (tag&0x200)!=0; }
inline bool showingWork(int tag,int who) { return resident(tag) && (tag&255)==who && (tag&0x400)!=0; }
inline bool reply(int tag){return tag>ReplyBase && tag<=ReplyBase+UnderTheEaves;}
inline bool festival(int seed,int day,int time) {
    return fairWork(seed,day,time)==FairWork::Open;
}
inline bool tavernSong(int time) {return time>=17*3600000 && time<23*3600000;}
inline wollay::WardPoint spot(const wollay::CrownPlan &p,int x,int y) {return wollay::crownWorld(p,-p.span+288+x,83+y);}
// Short connector lanes join the road to the market yards at each end.
inline wollay::WardPoint wagonLeg(int64_t minute,int lane,int offset) {
    int t=int((minute+offset)%180);
    if(t<25)return {0,34};
    if(t<28)return {0,34+(lane-34)*(t-25)/3};
    if(t<87)return {(t-28)*1024/59,lane};
    if(t<90)return {1024,lane+(34-lane)*(t-87)/3};
    if(t<115)return {1024,34};
    if(t<118)return {1024,34+(lane-34)*(t-115)/3};
    if(t<177)return {(177-t)*1024/59,lane};
    return {0,lane+(34-lane)*(t-177)/3};
}
inline bool inPool(int x,int y) {x+=12;y-=5;return x*x*25+y*y*49<=1225;}
inline int poolDepth(int x,int y) {
    if (!inPool(x,y)) return 0;
    return (y<=2 || (x>=-7 && y>=3 && y<=7)) ? 1 : 2;
}
inline bool dancingBar(long long time) { return time%22000>=15000; }
inline int code(const wollay::CrownPlan &p,int kind){return Gift|int(p.key&0xfff)<<4|kind;}
inline Reply chat(Memory &m,int who,bool holiday,bool singing,int day) {
    if(holiday)m.bits|=Festival;
    if(who==Cook) {
        if((m.bits&Title) && !(m.bits&Story)) {m.bits|=Story;return OldStory;}
        if(!(m.bits&Recipe)){m.bits|=Recipe;return Taught;}
        if(holiday && m.lastFeast!=day){m.bits|=AteAtFeast;m.lastFeast=day;return FullBowl;}
        return holiday?AlreadyServed:Taught;
    }
    if(who==Minstrel) {
        if(!(holiday || singing))return WaitForSong;
        m.bits|=Song;return Learned;
    }
    return holiday?Invitation:OutOfSeason;
}
inline Reply service(Memory &m,int place,bool holiday,bool fed,bool fiber,bool beast) {
    if(holiday)m.bits|=Festival;
    if(place==Bath){m.bits|=Bathing; if(!(m.bits&PickedStone)){m.bits|=PickedStone;return Bathstone;}return Steam;}
    if(place==Pot){if(!(m.bits&Recipe) || !fed)return MissingFood;m.bits|=Cooked;return Dinner;}
    if(place==Weaver){
        if(!holiday)return OutOfSeason;
        if(!fiber)return NeedFiber;
        m.bits|=Cloth;return Thread;
    }
    if(!(m.bits&Song))return NeedSong;
    m.bits|=Played;
    if(beast){m.bits|=Calmed|Title;return WolfListens;}
    return Music;
}
const wchar_t *label(int);
const wchar_t *itemName(const Item &);
std::wstring line(int);
// Nearby households share the spring road. A cave below the road is a different place.
inline bool nearDipper(const wollay::WardPoint &bath,int floor,int x,int y,int z) {
    const int dx=x-bath.u,dy=y-bath.v;
    return std::abs(dx)<=96 && std::abs(dy)<=96 && std::abs(z-floor)<=12 && dx*dx+dy*dy<=96*96;
}
std::wstring invitation(World &,const Creature &,bool askingAtSpring=false);
void build(World &,Zone &);
void updateSite(World &,Zone &);
void tune(World &,Zone &,ServerUpdates &);
void atmosphere(World &,Creature &,int,ServerUpdates &);
void use(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void talk(World &,Creature &,Creature &,const Interaction &,ServerUpdates &);
}
}
