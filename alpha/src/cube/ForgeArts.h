#pragma once
#include "cube/SmithTempers.h"

namespace cube::forge_art {
// Two unused bits of a smith's existing stamp. Zero keeps every pre-existing
// temper intact. The temper still determines the materials and passive effect.
enum Art {
    Beacon, Reversal, Undertow, Grapnel, Wildfire, Ambush, Nightshade, Shatter, Launch, Pursuit, Fault,
    Prism, Sentinel, Lifetide, Snare, Cinder, Silence, Siphon, Whiteout, Plunge, Crosswind, Aftershock, Count
};
static_assert(Count==2*smithy::TemperCount);
struct Design { const wchar_t *name,*help; int cooldown; };
inline constexpr Design designs[]={
    {L"Beacon",L"Hits mend the most wounded nearby ally, including pets.",5500},
    {L"Reversal",L"Strike while hurt to shove surrounding foes away.",4200},
    {L"Undertow",L"Gather nearby enemies around the one you strike.",6200},
    {L"Grapnel",L"Drag a distant enemy toward you on hit.",3500},
    {L"Wildfire",L"Hit a poisoned foe to spread the burn to its neighbors.",2500},
    {L"Ambush",L"Open on a healthy foe with a stunning critical hit.",3900},
    {L"Nightshade",L"Poison healthy targets on your opening strike.",3400},
    {L"Shatter",L"Burst a slowed or stunned target for area damage.",2900},
    {L"Launch",L"Critical hits throw a foe upward for a follow-up.",2600},
    {L"Pursuit",L"Snag a fleeing foe and slow it to a crawl.",3100},
    {L"Fault",L"Heavy blows stagger the pack around your target.",5400},
    {L"Prism",L"Split a hit between up to two additional foes.",3600},
    {L"Sentinel",L"Draw a foe attacking an ally onto yourself.",1900},
    {L"Lifetide",L"Critical hits heal you and nearby party members.",6500},
    {L"Snare",L"Ground airborne foes and pin them briefly.",2200},
    {L"Cinder",L"Hits on a wounded foe ignite a blast around it.",4600},
    {L"Silence",L"Interrupt a foe during its attack windup.",4700},
    {L"Siphon",L"Below half life, steal health with a hit.",3800},
    {L"Whiteout",L"Slow your target and nearby enemies in a frost field.",5700},
    {L"Plunge",L"Strike while falling to slam nearby enemies outward.",2700},
    {L"Crosswind",L"Moving strikes sweep enemies sideways out of your path.",4200},
    {L"Aftershock",L"Every fifth hit echoes through the target and its pack.",2400}
};
static_assert(sizeof(designs)/sizeof(*designs)==Count);
inline int read(const Item &i) {
    const int t=smithy::temper(i),v=(unsigned(i.formulaCategory)>>2)&3u;
    if(i.category!=ItemCategoryWeapon || smithy::grade(i)==0 || !v || v>2)return -1;
    return t+(v-1)*smithy::TemperCount;
}
inline void write(Item &i,int id) {
    if(id>=0 && id<Count && i.category==ItemCategoryWeapon && smithy::temper(i)==id%smithy::TemperCount)
        i.formulaCategory=(i.formulaCategory&~12)|((1+id/smithy::TemperCount)<<2);
}
inline int recovery(int id,int rank){return designs[id].cooldown*(11-std::clamp(rank,1,3))/10;}
inline std::wstring describe(int id,int rank){
    const auto &d=designs[id];
    int t=(recovery(id,rank)+50)/100;
    return std::wstring(d.name)+L" "+std::to_wstring(rank)+L"  "+d.help+L"  "+std::to_wstring(t/10)+L"."+
        std::to_wstring(t%10)+L"s cooldown";
}
}
