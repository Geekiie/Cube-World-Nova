#pragma once
#include "cube/WollayPilgrims.h"
#include <cstdint>
#include <string>

namespace cube { namespace wollay {
namespace roadwitness {

enum Subject { NoSubject, SkyWhale, MovingCastle, SpiritFox, MountainDragon, WalkingHill, SoundingCoil,
               RedAxle, VioletBlade, CartDriver };
enum Reach { AlderFold, AlderTrack, Culvert, GlassTrack, GlassReach };
constexpr int GlassNotes=48, WagonNotes=49;
constexpr int Word=0x57530000;

struct Sight {
    std::int64_t minute=-1;
    int subject=NoSubject;
    int reach=AlderFold;
};
static_assert(sizeof(Sight)==16,"Dated wagon sighting on disk");
inline bool valid(const Sight &s)
{
    // Subject 1 remains reserved in old saves and packets.
    return s.minute>=0 && s.minute/1440<=2147483647 && s.subject>=MovingCastle &&
           s.subject<=CartDriver && s.reach>=AlderFold && s.reach<=GlassReach;
}
inline Reach reachAt(int along)
{
    if(along<136)return AlderFold;
    if(along<370)return AlderTrack;
    if(along<=665)return Culvert;
    return along<888?GlassTrack:GlassReach;
}
inline int importance(int subject)
{
    if(subject>=MovingCastle && subject<=SoundingCoil)return 3;
    if(subject==RedAxle || subject==VioletBlade)return 2;
    return subject==CartDriver?1:0;
}
inline bool remember(const Sight &previous,const Sight &s)
{
    if(!valid(s))return false;
    if(!valid(previous) || s.minute<previous.minute)return true;
    if(s.minute/1440==previous.minute/1440 && s.subject==previous.subject && s.reach==previous.reach)return false;
    // A fleeting sight of a legend outlasts an ordinary day's road gossip.
    return importance(s.subject)>=importance(previous.subject) || s.minute-previous.minute>=2*1440;
}
inline int tell(const Sight &s,std::int64_t now)
{
    if(!valid(s) || now<s.minute)return 0;
    auto days=now/1440-s.minute/1440;
    if(days>6)return 0;
    return Word|s.subject|(s.reach<<4)|(int(s.minute%1440/360)<<7)|(int(days)<<9);
}
inline bool known(int word)
{
    return (word&~0xfff)==Word && (word&15)>=MovingCastle && (word&15)<=CartDriver &&
           ((word>>4)&7)<=GlassReach && ((word>>9)&7)<=6;
}
inline int speaker(int tag)
{
    if(!pilgrim(tag))return -1;
    if((tag&255)==GlassTrader)return GlassNotes;
    if((tag&255)==WagonHost)return WagonNotes;
    return -1;
}
inline bool notebook(int which) { return which==GlassNotes || which==WagonNotes; }
inline const wchar_t *name(int which) { return which==WagonNotes?L"Una Rollaway":L"Lio Glassfoot"; }
inline std::wstring words(int word)
{
    if(!known(word))return {};
    const wchar_t *subjects[]={L"",L"",L"a walking castle",L"a fox trailing pale sparks",
        L"a black dragon",L"a hill walking on stone legs",L"a great coil break the water",L"Red Axle with his blade out",
        L"Edda carrying her violet blade",L"Bram the cart driver"};
    const wchar_t *places[]={L"near Alder Fold",L"on the Alder track",L"by the old culvert",L"on the Glass track",L"near Glass Reach"};
    const wchar_t *times[]={L"before dawn",L"in the morning",L"in the afternoon",L"after sundown"};
    const wchar_t *days[]={L"Today",L"Yesterday",L"Two days ago",L"Three days ago",L"Four days ago",L"Five days ago",L"Six days ago"};
    const int age=(word>>9)&7;
    return std::wstring(days[age])+L" "+times[(word>>7)&3]+L" I saw "+subjects[word&15]+L" "+places[(word>>4)&7]+
           (age?L". That was the last I saw.":L".");
}

} } }
