#pragma once
// 2.2.39 campfire rest (vision: "sit at campfires at night, companions talk, music changes, ambience,
// temporary rest buffs"). Client side and header-only: the local traveller's fireside session and the
// well-rested state it leaves behind. GameController's fireside block runs the session (sitting by any
// campfire, or asleep on a bedroll or tent by one), NovaFx swells the crackle by swell(), the soundtrack
// takes its camp context while seated() holds, and the bag's Items title shows benefitText().
//
// Rest gathers while seated by a fire and out of the fight: a night rest in full, a day rest at half
// (it only ever reaches the first tier), sleep a half again faster. Standing up after at least forty
// seconds leaves the traveller well rested for six, twelve or twenty minutes of real time by how long
// the rest was; a cooked supper or camp tea taken by that fire adds its own small comfort (a fish dish
// also makes the rest last half again as long). Nothing is saved: a temporary comfort, gone on a relog.
#include "cube/Creature.h"
#include "cube/NightRoster.h"
#include "cube/TravelCamp.h"
#include "cube/WollayAngling.h"
#include "cube/CookingPot.h"
#include <algorithm>
#include <chrono>
#include <string>

namespace cube { namespace campfire {
enum Flavor : unsigned { Hearty=1, Mending=2, Warming=4, Breath=8, Clear=16 };
struct Rest {
    // The session at the fire.
    unsigned long long since=0;  // tick the traveller settled by this fire (0: not seated)
    int restMs=0;                // rest gathered this session
    int nightMs=0, restQuarter=0, sharedMs=0;
    long long companion=0;
    plasma::Vector<3,Fixed> hearth;
    bool night=false, ownCamp=false, lantern=false, bedding=false;
    unsigned meal=0;             // comforts of what was eaten or drunk by this fire this session
    int lastEatTime=-1;          // the eating ability already counted
    // What it leaves.
    int tier=0;
    unsigned flavor=0;
    long long until=0;           // steady-clock deadline of the well-rested state
    // Shared with the ambience and the soundtrack.
    float swell=0.f;             // 0..1, smoothed
    bool seatedNow=false;
    // The companion's part, per night.
    int bondNight=-1, evolvedNight=-1, remarkNight=-1, remarks=0;
    unsigned long long nextRemark=0;
};
inline Rest &rest() { static Rest r; return r; }
inline float swell() { return rest().swell; }
inline bool seated() { return rest().seatedNow; }
inline long long steadyNow() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
// The comfort a cooked dish or a camp tea leaves at the fire. Raw food is no supper.
inline unsigned flavorOf(const Item &item) {
    if(item.category!=ItemCategoryConsumable) return 0;
    if(angling::dishId(item.id)) return Hearty;
    // 2.2.223: a cooking pot's dish comforts by what it does; a plain hot meal is a hearty supper.
    if(cooking::Dish dish; cooking::unpack(item,dish)) {
        if(dish.form==cooking::Dubious || dish.form==cooking::RockHard || dish.form==cooking::WarmWater) return 0;
        switch(dish.effect[0]) {
        case cooking::Mending: case cooking::Soothing: return Mending;
        case cooking::Spicy: return Warming;
        case cooking::Energizing: case cooking::Breezy: return Breath;
        case cooking::Mystic: case cooking::Wise: return Clear;
        default: return dish.form==cooking::Tea || dish.form==cooking::Elixir ? Clear : Hearty;
        }
    }
    if(wollay::blossomTea(item)) return Clear;
    if(wollay::campTea(item)) {
        static const unsigned teas[wollay::TeaCount]={Mending,Breath,Warming,Clear};
        return teas[(item.id-wollay::FirstTea)%wollay::TeaCount];
    }
    switch(item.id) {
    case ConsumableGinsengSoup: return Mending;
    case ConsumableMushroomSpit: return Warming;
    case ConsumableSnowBerryMash: case ConsumableSavannaHash: return Breath;
    case ConsumablePumpkinMuffin: return Clear;
    default: return 0;
    }
}
inline int tierFor(int restMs) { return restMs>=180000?3:restMs>=100000?2:restMs>=40000?1:0; }
inline int minutesFor(int tier,unsigned flavor) {
    static const int minutes[]={0,6,12,20};
    const int m=minutes[(std::max)(0,(std::min)(3,tier))];
    return (flavor&Hearty)?m*3/2:m;
}
inline bool active(long long now) { const auto &r=rest(); return r.tier>0 && now<r.until; }
// Quarter milliseconds retain the half-speed daylight and sleeping rates on short frames.
inline void gather(Rest &r,int step,bool night,bool asleep,long long pet,bool fighting) {
    if (r.companion!=pet) { r.companion=pet; r.sharedMs=0; }
    if (fighting || step<=0) return;
    const int weighted=r.restQuarter+step*(night?2:1)*(asleep?3:2);
    const int credit=weighted/4;
    r.restQuarter=weighted%4;
    r.restMs=(std::min)(180000,r.restMs+credit);
    if (night) {
        r.night=true;
        r.nightMs=(std::min)(180000,r.nightMs+credit);
        if (pet) r.sharedMs=(std::min)(180000,r.sharedMs+step);
    }
}
inline void clearSession(Rest &r) {
    r.since=0; r.restMs=0; r.nightMs=0; r.restQuarter=0; r.sharedMs=0; r.companion=0;
    r.meal=0; r.lastEatTime=-1; r.night=r.ownCamp=r.lantern=r.bedding=false;
}
// Ends a session: true when it left the traveller rested (the stronger of the old and new rest stays).
inline bool finish(long long now) {
    auto &r=rest();
    int tier=tierFor(r.restMs);
    // Daylight can earn the first tier. Longer benefits require time actually rested at night.
    tier=(std::min)(tier,(std::max)(1,tierFor(r.nightMs)));
    if(tier>0 && r.ownCamp && r.lantern && r.nightMs>=40000) tier=(std::min)(3,tier+1);
    const unsigned flavor=r.meal;
    clearSession(r);
    if(tier<=0) return false;
    const long long until=now+60000LL*minutesFor(tier,flavor);
    if(active(now) && r.until>=until && r.tier>=tier) { r.flavor|=flavor; return true; }
    const bool still=active(now);
    r.tier=(std::max)(tier,still?r.tier:0); r.flavor=flavor|(still?r.flavor:0u); r.until=(std::max)(until,still?r.until:0LL);
    return true;
}
// What the traveller says, getting up from a good rest. Plain, in the traveller's own voice.
inline const wchar_t *risingLine(int tier,unsigned flavor,unsigned salt) {
    if(flavor&Hearty) return (salt&1)?L"A good fish supper and a long sit. I could walk till noon.":L"Fed and rested. Let's go.";
    if(flavor&Warming) return L"Warm right through. The cold can wait.";
    if(flavor&Mending) return L"That soup did me good. The aches are gone.";
    if(flavor&Breath) return L"I can breathe again. Lungs full of night air.";
    if(flavor&Clear) return L"My head's clear. That was what I needed.";
    // A short first-tier sit (a daylight pause) passes without a remark.
    static const wchar_t *plain[]={L"",L"",L"That was a good rest.",L"I feel like a new traveler."};
    return plain[(std::max)(0,(std::min)(3,tier))];
}
// The bag's Items title while no remedy is working: "Well rested, warm (12m)".
inline std::wstring benefitText(long long now) {
    const auto &r=rest();
    if(!active(now)) return {};
    std::wstring text=r.tier>=3?L"Deeply rested":L"Well rested";
    static const struct { unsigned bit; const wchar_t *word; } comforts[]={{Mending,L"mending"},{Warming,L"warm"},
        {Breath,L"easy breath"},{Clear,L"clear head"},{Hearty,L"well fed"}};
    for(const auto &c:comforts) if(r.flavor&c.bit) { text+=L", "; text+=c.word; }
    const long long left=(r.until-now+59999)/60000;
    text+=L" ("+std::to_wstring(left)+L"m)";
    return text;
}
// The well-rested state's effect, applied every frame to the local traveller. Small on purpose:
// a quicker breath (stamina), a slow mend out of the fight, and each supper's own comfort.
inline void apply(Creature &me,int ms,bool fighting,long long now) {
    auto &r=rest();
    if(!active(now) || ms<=0 || ms>500) return;
    auto &e=me.m_entityData;
    if(e.hp<=0) return;
    const float t=ms*.001f;
    const auto &toggles=e.binaryToggles;
    const bool onWall=toggles.climbing && (e.flags&(1<<CreatureFlagAtWall)) && !(e.flags&(1<<CreatureFlagOnGround));
    if(!onWall && !(toggles.gliding && !(e.flags&(1<<CreatureFlagOnGround))))
        me.m_stamina=(std::min)(1.f,me.m_stamina+ms*.0001f*.12f*r.tier*((r.flavor&Breath)?2.f:1.f));
    if(!fighting && e.hp<me.maxHP())
        e.hp=(std::min)(me.maxHP(),e.hp+me.maxHP()*.0012f*r.tier*((r.flavor&Mending)?2.f:1.f)*((r.flavor&Hearty)?1.25f:1.f)*t);
    if((r.flavor&Warming) && e.slowedTime>0) e.slowedTime=(std::max)(0,e.slowedTime-ms/2);
    if((r.flavor&Clear) && e.mp<.6f) e.mp=(std::min)(.6f,e.mp+.004f*t);
}
} }
