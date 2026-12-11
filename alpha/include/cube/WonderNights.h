#pragma once
// Rare wonders as changed worlds (2.2.5). The calendar of omens (WollayOmens.h)
// and named skies (WollaySky.h) is unchanged, so every wonder keeps its rarity.
// While one is up, creatures that exist only then walk the wild or its site,
// each wonder has one heart to find (a walker to best, a crossing to make, a
// summit to reach, a chamber to enter), townsfolk speak of it before, during and
// after, and the heart gives one keepsake per occurrence. Creatures are runtime
// actors outside every generated spawn table, so no saved ordinal moves.
#include "cube/WollayOmens.h"
#include <string>
#include <list>
#include <set>

namespace cube {
struct Item;
struct Interaction;
namespace wonders {
// 2.2.39: Storm (a charged afternoon thunderstorm) and Fog (a thick-fog night)
// follow the ten wonders of 2.2.5. Kinds stay below 16 (four tag bits).
enum Kind { HollowMoon, Eclipse, Veil, Meteor, Bloom, Aurora, Ferry, Fracture, Flowers, RedMoon, Storm, Fog, Count };
// 2.2.39 roles: the red moon's graveyard dead, the Veil's echoes and a fallen
// star's lodes of star-metal. (A fog night's stalkers are its Ambient walkers.)
enum Role { Ambient=0, Heart=1, Passenger=2, Risen=3, Echo=4, Lode=6 };
constexpr int Tag=0x574e0000; // own family; 0x5744 (2.2.5-2.2.7) was the ward residents' (WollayResidents.cpp)
constexpr unsigned KeepsakeMark=0x57560000u;
inline bool actor(int tag){return (tag&0xffff0000)==Tag;}
inline int kindOf(int tag){return (tag>>4)&15;}
inline int roleOf(int tag){return tag&15;}
inline int fromOmen(omen::Kind k) {
    switch(k) {
    case omen::Hollow:return HollowMoon;
    case omen::Eclipse:return Eclipse;
    case omen::Veil:return Veil;
    case omen::Bloom:return Bloom;
    case omen::Phantom:return Ferry;
    case omen::Fracture:return Fracture;
    case omen::Flowers:return Flowers;
    default:return -1;
    }
}
inline int fromSky(sky::Weather w) {
    return w==sky::Weather::Meteor?Meteor:w==sky::Weather::Aurora?Aurora:w==sky::Weather::RedMoon?RedMoon:-1;
}
// Wonders whose actors answer to the sky's clock rather than an omen window.
inline bool skyKind(int kind){return kind==Meteor || kind==Aurora || kind==RedMoon || kind==Storm || kind==Fog;}
// A wonder that shows over the whole sky (as opposed to one seen only at its site).
// A charged storm and a fog night are weather: towns do not gather to watch them.
inline bool global(int kind){return kind==HollowMoon || kind==Eclipse || kind==Veil || kind==Meteor || kind==Aurora || kind==RedMoon;}
// A wonder whose walkers come to travelers anywhere in the open.
inline bool roams(int kind){return global(kind) || kind==Storm || kind==Fog;}
// 2.2.39: a thick-fog night, about one night in 43 that is otherwise plain:
// never on, or beside, an omen or a named sky (red moon, meteors, aurora), and
// never after a charged storm. Fog gathers in the low country from 18:30, is
// thick from about 20:00 and lifts at 04:30.
inline bool fogNight(unsigned seed,int day) {
    if(day<sky::QuietOpeningDays+2)return false;
    if(wollay::landHash(seed^0x666f6721u,day,47)%43u!=11u)return false;
    if(sky::charged(seed,day))return false;
    for(int d=-1;d<=1;++d)
        if(sky::night(seed,day+d)!=sky::Weather::Fair || omen::omenDay(seed,day+d)!=omen::Quiet)return false;
    return true;
}
inline float fogStrength(unsigned seed,int day,int time) {
    const int minute=(std::max)(0,(std::min)(1439,time/60000));
    const int night=minute<5*60?day-1:day;
    const int offset=minute+(minute<5*60?1440:0);
    constexpr int first=18*60+30,last=28*60+30;
    if(offset<first || offset>=last || !fogNight(seed,night))return 0.f;
    const float fraction=float((std::max)(time,0)%60000)/60000.f;
    float t=(std::min)((float(offset-first)+fraction)/90.f,(float(last-offset)-fraction)/50.f);
    t=(std::min)(1.f,(std::max)(0.f,t));
    return t*t*(3.f-2.f*t);
}
// The wonder up at this moment, or -1. Shared by host and guests.
inline int now(unsigned seed,int day,int time,float *strength=nullptr) {
    const auto w=omen::window(seed,day,time);
    if(w.kind!=omen::Quiet && w.strength>=.18f) {if(strength)*strength=w.strength;return fromOmen(w.kind);}
    const auto s=sky::at(seed,day,time);
    const int k=fromSky(s.weather);
    if(k>=0 && s.intensity>=.30f) {if(strength)*strength=s.intensity;return k;}
    if(s.weather==sky::Weather::Thunder && s.intensity>=.30f && sky::charged(seed,s.day)) {if(strength)*strength=s.intensity;return Storm;}
    const float fog=fogStrength(seed,day,time);
    if(fog>=.30f) {if(strength)*strength=fog;return Fog;}
    return -1;
}
// Whether a sky-kind actor's own weather still holds (the creature sweep, WollaySky.cpp).
inline bool lingering(unsigned seed,int kind,const sky::Sky &s,int day,int time) {
    if(kind==Storm)return s.weather==sky::Weather::Thunder && s.intensity>=.12f && sky::charged(seed,s.day);
    if(kind==Fog)return fogStrength(seed,day,time)>=.12f;
    return true;
}
// The calendar day that names one occurrence (a night that runs past midnight keeps its evening's day).
inline int occurrence(int day,int time) {return time<4*60*60000?day-1:day;}
// The wonder that a calendar day carries (evening or daylight), before any weather cuts it short.
inline int carried(unsigned seed,int day) {
    const int o=fromOmen(omen::omenDay(seed,day));
    if(o>=0)return o;
    const int k=fromSky(sky::night(seed,day));
    if(k>=0)return k;
    if(sky::charged(seed,day))return Storm;
    if(fogNight(seed,day))return Fog;
    return -1;
}
// 2.2.39 fog stalkers: in two cycles of three a stalker thins into the fog for
// 1.2 real seconds at an unsteady point of each seven-second cycle, and stands
// somewhere else when it comes back. Host and guests read the same world clock.
constexpr int FadePeriod=70000, FadeLength=12000; // game milliseconds (ten per real one)
inline bool stalker(int tag){return actor(tag) && kindOf(tag)==Fog && roleOf(tag)==Ambient;}
inline bool fadeWindow(long long id,int time,int *cycle=nullptr) {
    const unsigned offset=unsigned((id^(id>>29))&0xffffffll);
    const unsigned t=unsigned((std::max)(time,0))+offset;
    const unsigned n=t/unsigned(FadePeriod),within=t%unsigned(FadePeriod);
    const unsigned h=wollay::landHash(offset,int(n),0x66616465);
    if(cycle)*cycle=int(n);
    if(h%3u==0)return false;
    const unsigned start=(h>>4)%unsigned(FadePeriod*5/8);
    return within>=start && within<start+unsigned(FadeLength);
}
// 2.2.39 places that exist only while their wonder is up. Each is drawn by the
// client from these shapes alone (WonderSky.inl, never blocks or collision);
// the host keeps their spirits and the aurora ruin's prism.
//  - auroraRuin: a ring of light-built standing stones on open ground, one
//    2,048-block cell in two, seen only under an aurora.
//  - veilHamlet: the outline of a hamlet that is not there, one 1,024-block
//    cell in three, seen only on a Veil night, with spirit lanterns from it
//    toward the nearest mist bridge.
struct Phantom { int x=0,y=0,z=0,turn=0; unsigned hash=0; };
constexpr int AuroraRuinCell=2048, VeilHamletCell=1024;
inline bool auroraRuin(unsigned seed,int cellX,int cellY,Phantom &p) {
    if(cellX<0 || cellY<0)return false;
    const unsigned h=wollay::landHash(seed^0x61757275u,cellX,cellY);
    if(h%2u)return false;
    const int zx=cellX*8+int((h>>2)%8u),zy=cellY*8+int((h>>5)%8u);
    p.x=zx*256+40+int((h>>8)%176u);p.y=zy*256+40+int((h>>16)%176u);p.turn=int((h>>24)&3u);p.hash=h;
    return true;
}
inline bool veilHamlet(unsigned seed,int cellX,int cellY,Phantom &p) {
    if(cellX<0 || cellY<0)return false;
    const unsigned h=wollay::landHash(seed^0x7665696cu,cellX,cellY);
    if(h%3u)return false;
    const int zx=cellX*4+int((h>>2)&3u),zy=cellY*4+int((h>>4)&3u);
    p.x=zx*256+40+int((h>>8)%176u);p.y=zy*256+40+int((h>>16)%176u);p.turn=int((h>>24)&3u);p.hash=h;
    return true;
}
// Fills p.z with the ground of a phantom site and says whether the place can
// hold it: open natural ground, roughly level, outside towns. Host and guests.
bool phantomGround(World &,Phantom &p,int reach);
constexpr int LiftPrism = 0x41555250;
struct Prism {
    plasma::Vector<3,int> site{0,0,0};
    plasma::Vector<3,Fixed> light;
    bool inVault=false;
};
inline plasma::Vector<3,Fixed> vaultLight(int x,int y,int z) {
    return {Fixed(x)+.5f,Fixed(y+1)+.5f,Fixed(z+1)+.75f};
}
bool nearPrism(World &,Creature &,Prism &);
bool touchPrism(World &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> &);
int prismSprite();
// The nearest omen site of one kind (from the seed alone), as an absolute point.
bool omenSiteNear(unsigned seed,omen::Kind kind,int x,int y,int &sx,int &sy);
// Despawn rules for wonder actors, read by the ordinary creature sweep.
inline bool omenPresent(int tag,omen::Kind active) {
    if(!actor(tag) || skyKind(kindOf(tag)))return true;
    return fromOmen(active)==kindOf(tag);
}
inline bool skyPresent(int tag,const sky::Sky &s) {
    if(!actor(tag) || !skyKind(kindOf(tag)))return true;
    if(kindOf(tag)==Storm || kindOf(tag)==Fog)return true; // lingering() holds their seeded clocks
    return fromSky(s.weather)==kindOf(tag) && s.intensity>=.12f;
}
const wchar_t *name(int kind);
int keepsakeIndex(const Item &);
const wchar_t *keepsakeName(const Item &);
int keepsakeSprite(const Item &);
// Host, every 500 ms: wonder actors, hearts, site rewards and the star-vault hum.
void step(World &,const std::list<Creature *> &players,const std::set<Zone *> &zones,
          const omen::Window &,const sky::Sky &,ServerUpdates &);
// Host, on any named creature's death.
void fallen(World &,Creature &,Creature *owner,std::set<Zone *> *changed);
// Guest or host: what a townsperson, keeper or wonder actor says, or empty.
std::wstring talk(World &,const Creature &speaker);
}
}
