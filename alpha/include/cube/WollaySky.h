#pragma once
#include "cube/WollayLands.h"
#include "cube/Block.h"
#include <algorithm>
#include <set>

namespace cube {
class World;
class Zone;
class Creature;
class Field;
struct Formula;
struct Item;
struct ServerUpdates;
namespace sky {

constexpr int Hour = 3600000;
enum class Weather { Fair, Thunder, RedMoon, Mist, Aurora, Meteor };
enum class Season { Spring, Summer, Autumn, Winter };
enum class Site { None, Thunderglass, Ford, StarVault, FallVault, Migrants, Seedbed };
constexpr int StormActor=0x53594b01, SpringBird=0x53594b02, AutumnBird=0x53594b03;
constexpr int SkyMineral=0x53594b04, SandFlower=0x53594b05, MistWalker=0x53594b06;

struct Sky {
    Weather weather=Weather::Fair;
    Season season=Season::Spring;
    float intensity=0;
    int minute=0, day=0;
};
inline int phaseDay(unsigned seed,int day) { return int((unsigned(day)+wollay::landHash(seed,3,9))&7u); }
// A new world keeps its first days and nights ordinary, so the opening
// sessions are not crowded with rare skies. Every peer derives the same calendar.
constexpr int QuietOpeningDays=4;
// The candidate named sky for a night, before spacing. Each is a sight of
// many days: a red moon about one night in 40, a meteor shower about one in
// 53 and an aurora about one in 37 (a game day lasts 2.4 real hours awake).
inline Weather nightCandidate(unsigned seed,int day)
{
    unsigned k=wollay::landHash(seed^0x8dd3c5u,day,17);
    if (phaseDay(seed,day)==4 && k%5==0) return Weather::RedMoon;
    if (k%53==7) return Weather::Meteor;
    if (k%37==5) return Weather::Aurora;
    return Weather::Fair;
}
inline Weather night(unsigned seed,int day)
{
    if (day<QuietOpeningDays) return Weather::Fair;
    const Weather candidate=nightCandidate(seed,day);
    if (candidate==Weather::Fair) return candidate;
    // At least two ordinary nights separate named skies. Spacing reads the
    // earlier candidates, so the rule cannot recurse and stays deterministic.
    for (int back=1;back<=2;++back)
        if (nightCandidate(seed,day-back)!=Weather::Fair) return Weather::Fair;
    return candidate;
}
inline Sky at(unsigned seed,int day,int time)
{
    const int minute=(std::max)(0,(std::min)(1439,time/60000));
    Sky s;
    s.minute=minute;s.day=day;
    unsigned phase=unsigned(day)+((seed>>4)&31);
    s.season=Season((phase/8)&3);
    int start=0,end=0,pos=minute;
    if (minute>=19*60 || minute<4*60) {
        if (minute<4*60) pos+=1440;
        s.weather=night(seed,minute<4*60?day-1:day);
        start=19*60;end=28*60;
    } else {
        unsigned k=wollay::landHash(seed^0x836bacu,day,39);
        if (minute<9*60 && k%9==3) {s.weather=Weather::Mist;start=4*60;end=9*60;}
        else if (minute>=12*60 && minute<18*60 && k%17==4) {s.weather=Weather::Thunder;start=12*60;end=18*60;}
    }
    // A thunderstorm builds and breaks over 48 game minutes (almost five real).
    if (s.weather!=Weather::Fair)
        s.intensity=(std::min)(1.f,float((std::min)(pos-start,end-pos))/(s.weather==Weather::Thunder?48.f:24.f));
    return s;
}
// A weather front passes across many zones at once. Shops, clothes, rain and
// the renderer sample the same clock. Blend adjacent fronts along their edges.
inline float rainfall(const Sky &s,unsigned seed,int x,int y)
{
    const float thunder=s.weather==Weather::Thunder?s.intensity:0.f;
    if (thunder>=1.f) return 1.f;
    // Consecutive twelve-hour watches share an absolute calendar across midnight.
    // At the world clock rate a game minute lasts six real seconds. Two watches
    // in nine carry a front (roughly one shower in five to six real hours for a
    // region). A front gathers over 55 game minutes (5.5 real), holds 23-43 real
    // minutes with slow heavier bands, then recedes over 75 game minutes.
    const long long absolute=static_cast<long long>(s.day)*1440+s.minute;
    auto front=[&](int col,int row) {
        unsigned region=wollay::landHash(seed^0x154ad113u,col,row);
        const long long shifted=absolute+int(region%631u);
        const long long watch=shifted>=0?shifted/720:-1-((-1-shifted)/720);
        const int minute=int(shifted-watch*720);
        unsigned h=wollay::landHash(region,int(watch),97);
        // 2.2.9: one watch in thirteen, and shorter, so a region sees a shower
        // roughly once in ten real hours instead of every five or six.
        if(h%13u!=0u)return 0.f;
        const int duration=170+int((h>>13)%160);
        const int start=30+int((h>>5)%unsigned(720-duration-90));
        const int elapsed=minute-start;
        if(elapsed<=0 || elapsed>=duration)return 0.f;
        constexpr float rise=55.f,recede=75.f;
        float t=(std::min)(1.f,(std::min)(float(elapsed)/rise,float(duration-elapsed)/recede));
        t=t*t*(3.f-2.f*t);
        const float body=.62f+.36f*float((h>>23)&127)/127.f;
        // Heavier bands pass about every nine real minutes. Integer phase keeps
        // the server's shelter and market thresholds identical to the client's.
        const int phase=(elapsed+int(h&63))%88;
        const float bands=.74f+.26f*float(phase<44?phase:88-phase)/44.f;
        return (std::min)(1.f,body*bands)*t;
    };
    // Fronts cover 48 zones and fade over 1,536 blocks, so a traveler crosses
    // into or out of a shower gradually rather than walking out of it in minutes.
    constexpr int cell=12288,edge=1536;
    const int col=wollay::floorLand(x+edge/2,cell),row=wollay::floorLand(y+edge/2,cell);
    auto mix=[](int offset) {
        float t=(std::min)(1.f,float(offset)/1536.f);
        return t*t*(3.f-2.f*t);
    };
    const float tx=mix(x+edge/2-col*cell),ty=mix(y+edge/2-row*cell);
    float a=front(col,row);
    if (tx<1.f) a=a*tx+front(col-1,row)*(1.f-tx);
    if (ty<1.f) {
        float b=front(col,row-1);
        if (tx<1.f) b=b*tx+front(col-1,row-1)*(1.f-tx);
        a=a*ty+b*(1.f-ty);
    }
    return (std::max)(a,thunder);
}
// Desert flowers open in daylight after a soaking shower has passed. Use the absolute
// calendar so an unloaded seedbed receives exactly the same rain as one beside a camp.
template<class Sample>
inline bool wetSand(const Sky &now,Sample rain) {
    if(now.season==Season::Winter || now.minute<6*60 || now.minute>=19*60)return false;
    const long long hour=static_cast<long long>(now.day)*1440+(now.minute/15)*15;
    if(rain(hour)>.42f)return false;
    const int hours=now.season==Season::Spring?20:now.season==Season::Summer?7:11;
    bool wet=false;
    for(int elapsed=15;elapsed<=hours*60;elapsed+=30) {
        const float amount=rain(hour-elapsed);
        if(wet && amount>=.40f)return true;
        wet=amount>=.40f;
    }
    return false;
}
inline bool sandRain(unsigned seed,const Sky &now,int x,int y) {
    return wetSand(now,[&](long long stamp) {
        if(stamp<0)return 0.f;
        const int day=int(stamp/1440),time=int(stamp%1440)*60000;
        return rainfall(at(seed,day,time),seed,x,y);
    });
}
// The grey ceiling arrives before the first drops and slowly clears behind them.
inline float cloudBank(const Sky &now,unsigned seed,int x,int y,float rain)
{
    auto nearby=[&](int delta) {
        int day=now.day,minute=now.minute+delta;
        if(minute>=1440){minute-=1440;++day;}
        else if(minute<0){minute+=1440;--day;}
        return rainfall(at(seed,day,minute*60000),seed,x,y);
    };
    // Cloud leads the drops by up to an hour (six real minutes) and trails the
    // last of them as the front breaks up.
    float cover=(std::max)(rain,(std::max)(.88f*nearby(30),.66f*nearby(60)));
    cover=(std::max)(cover,(std::max)(.82f*nearby(-30),.54f*nearby(-60)));
    return (std::min)(1.f,1.55f*cover);
}
// A passing morning flurry in cold country. Adjacent loaded zones share a weather window.
inline bool snowfall(const Sky &sky,unsigned seed,int x,int y,float temperature)
{
    if (sky.season!=Season::Winter || sky.weather!=Weather::Fair || temperature>=.32f) return false;
    unsigned front=wollay::landHash(seed^0x5a3bu,x/2048,y/2048);
    if ((unsigned(sky.day)+front)%3u!=0) return false;
    int start=360+int((front>>5)%180u);
    return sky.minute>=start && sky.minute<start+75;
}
inline bool meteorLanded(const Sky &s)
{
    return s.weather==Weather::Meteor && (s.minute>=20*60+1 || s.minute<4*60);
}
// 2.2.39: a charged storm. About one afternoon thunderstorm in four carries a
// violet charge (roughly one day in 68): lightning walks the summits as
// elementals until the front breaks. Read from the seed by every peer.
inline bool charged(unsigned seed,int day)
{
    if (day<QuietOpeningDays) return false;
    const unsigned k=wollay::landHash(seed^0x836bacu,day,39);
    if (k%17!=4) return false; // the afternoon thunder of at() above
    return wollay::landHash(seed^0x63687267u,day,43)%4u==0;
}
// 2.2.39: the great falls of a meteor night. One 1,024-block cell in three
// takes one large stone at a fixed minute between 21:30 and 01:30 (shower
// minutes, past midnight counted on). The point sits well inside one zone so
// its crater never crosses a zone edge.
struct GreatFall { int x=0,y=0,minute=0; unsigned hash=0; };
constexpr int GreatFallCell=1024;
inline bool greatFall(unsigned seed,int showerDay,int cellX,int cellY,GreatFall &out)
{
    if (cellX<0 || cellY<0) return false;
    const unsigned h=wollay::landHash(seed^0x67666c6cu^unsigned(showerDay)*0x9e3779b9u,cellX,cellY);
    if (h%3u!=0) return false;
    const int zx=cellX*4+int((h>>3)&3u),zy=cellY*4+int((h>>5)&3u);
    out.x=zx*256+28+int((h>>7)%200u);
    out.y=zy*256+28+int((h>>15)%200u);
    out.minute=21*60+30+int((h>>23)%240u);
    out.hash=h;
    return true;
}
inline bool present(int tag,const Sky &s)
{
    // Wonder walkers of the meteor (3), aurora (5) and red moon (9) skies (WonderNights.h).
    if ((tag&0xffff0000)==0x574e0000) {
        const int wonder=(tag>>4)&15;
        if (wonder==3) return s.weather==Weather::Meteor && s.intensity>=.12f;
        if (wonder==5) return s.weather==Weather::Aurora && s.intensity>=.12f;
        if (wonder==9) return s.weather==Weather::RedMoon && s.intensity>=.12f;
        return true;
    }
    switch (tag) {
    case StormActor:return s.weather==Weather::Thunder && s.intensity>=.35f;
    case SpringBird:return s.season==Season::Spring || s.season==Season::Summer;
    case AutumnBird:return s.season==Season::Autumn || s.season==Season::Winter;
    case SkyMineral:return meteorLanded(s);
    case SandFlower:return s.season==Season::Spring;
    case MistWalker:return s.weather==Weather::Mist && s.intensity>=.25f;
    default:return true;
    }
}
inline bool shifted(Site site,const Sky &s)
{
    switch (site) {
    case Site::Ford:return s.season==Season::Winter;
    case Site::StarVault:return s.weather==Weather::Aurora && s.intensity>=.30f;
    case Site::FallVault:return meteorLanded(s);
    case Site::Seedbed:return s.season==Season::Spring;
    default:return false;
    }
}
struct Cell {
    int x,y,z;
    Block ordinary,changed;
    bool lintel;
};
enum Relic { Cinder, Glass, Crescent, Meridian, RelicCount };
inline int impactMinute(int fragment) { return 1201+fragment*8; }
inline int showerMinute(const Sky &s) { return s.minute+(s.minute<240?1440:0); }
inline int showerDay(const Sky &s) { return s.day-(s.minute<240); }
struct Feature {
    Site kind=Site::None;
    int x=0,y=0,z=0, last=-1;
    bool fracture=false,showerLoaded=false;
    int showerNight=-2, landed=0;
    int seedbedDay=-1,seedbedQuarter=-1,cactusFloor=-20000;
    bool seedbedWet=false;
};
int relicIndex(const Item &);
const wchar_t *relicName(const Item &);
int relicSprite(const Item &);
bool relicFormula(const Item &,Formula &);
void learnMeridian(Creature &);
bool pendulum(World &,const Feature &,const Sky &,const Creature &,ServerUpdates &);
// A learned regional song answers one particular site: a star vault opens at
// night for the one tune its stones keep, and the marsh rain song wakes a
// desert seedbed under a brief shower out of season.
int vaultSong(unsigned seed,const Feature &);
bool songOpens(World &,const Feature &,const Sky &,const Creature &,ServerUpdates &);
void seedSite(World &,Zone &,bool settled,int level);
void lightFracture(const Zone &,Field &,int x,int y);
bool mineralPresent(World &,int tag,int x,int y,const Sky &);
void snapshotSkyGate(World &,Zone &,ServerUpdates &);
void mineGlass(World &,Creature &,Creature *,std::set<Zone*> *);
void moveWeather(World &,Zone &,const Sky &,ServerUpdates *,bool occupied);
void weatherParticles(World &,Zone &,const Sky &,int time,int clock,ServerUpdates &);
bool belongs(const Zone &,int x,int y,int z);
// 2.2.39: a meteor relic fragment (Cinder, Glass or Crescent), and whether a
// great fall can open its crater at a column (WonderNights.inl's starfall).
Item meteorRelic(int part);
bool craterGround(World &,Zone &,int x,int y,int &z);
void light(const Sky &,plasma::Vector<4,float>&,plasma::Vector<4,float>&,
           plasma::Vector<4,float>&,plasma::Vector<4,float>&,plasma::Vector<4,float>&);
}
}
