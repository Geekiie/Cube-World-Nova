#pragma once
#include "cube/WollayAngling.h"
#include "cube/Equipment.h"
#include "cube/Fixed.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <string>

namespace cube {
class World;
class Creature;
struct ServerUpdates;
namespace wollay {
enum class SlimeForm { Young, Crystal, Volcanic, Storm, Celestial };
struct SlimeCrest {
    float scale, height, forward;
    plasma::Vector<3,float> light;
};
inline const SlimeCrest &slimeCrest(SlimeForm form) {
    // The native 12 x 12 x 8 body is centred at the chest, at 1.5x scale.
    // Tail sprites start a full sprite-depth behind their joint. Move the
    // joint forward so the occupied voxels root in the crown of the body.
    static const SlimeCrest looks[]={
        {1.f,0.f,0.f,{0,0,0}},
        {.86f,9.75f,5.55f,{.20f,.42f,.56f}},
        {.90f,9.55f,5.70f,{.53f,.20f,.07f}},
        {.83f,10.05f,5.15f,{.28f,.30f,.54f}},
        {.87f,10.05f,5.40f,{.46f,.38f,.20f}}
    };
    return looks[int(form)];
}
SlimeForm companionForm(World &,const Creature &pet);
SlimeForm fittedSlimeForm(const Creature &pet);
#define NOVA_BONDED_RETREAT 1
#define NOVA_SHARED_OPPONENT_BOND 1
enum class SlimeMemory { Journey = 0, Meal = 4, Battle = 8 };
constexpr int SlimeMark = 0x534c0000;
constexpr int BossMemory = 1 << 12;

inline bool slimeRace(int race) { return race >= RaceGreenSlime && race <= RaceBlueSlime; }

constexpr int TrailMark=0x54520000;
enum TrailMemory { FirstTracks=1, LongWalk=2, SharedMeal=4, SharedBattle=8, GreatBeast=16 };
inline bool trailPet(const Item &item) {
    return item.category==ItemCategoryPet && !slimeRace(item.id) &&
           (item.formulaCategory==0 || (unsigned(item.formulaCategory)&0xffff0000u)==TrailMark);
}
inline bool learnedGuard(const Item &item) {
    const int memories=LongWalk|SharedMeal|SharedBattle;
    return trailPet(item) && (item.formulaCategory&memories)==memories;
}
inline void followTracks(Item &item,int x,int y) {
    if(!(item.formulaCategory&FirstTracks)) {
        if(item.spirits[29].level || item.spirits[30].level) return;
        item.spirits[29].level=x; item.spirits[30].level=y;
        item.formulaCategory|=TrailMark|FirstTracks;
    } else {
        const double dx=double(x)-item.spirits[29].level, dy=double(y)-item.spirits[30].level;
        // A long walk leaves the home fields behind: half a region from the first tracks.
        if(dx*dx+dy*dy>=1024.0*1024.0) item.formulaCategory|=LongWalk;
    }
}
inline const wchar_t *trailStory(const Item &item) {
    if(learnedGuard(item)) return (item.formulaCategory&GreatBeast)
        ? L"Even the great beast could not shake us. I will guard you through the next fight."
        : L"When a foe turns on us, I will cover your flank.";
    if(!(item.formulaCategory&LongWalk)) return L"I know our first trail. Let's follow it beyond the last lantern.";
    if(!(item.formulaCategory&SharedMeal)) return L"We have come far together. I can smell supper by the fire.";
    return L"We have shared the road and the fire. Let me stand beside you in battle.";
}

// Pet items already travel with the character and preserve their own XP and name.
// Alpha only uses formulaCategory on other item categories. Respect foreign metadata.
inline bool recordsSlime(const Item &item)
{
    return item.category == ItemCategoryPet && slimeRace(item.id) &&
           (item.formulaCategory == 0 || (item.formulaCategory & 0xffff0000u) == SlimeMark);
}
inline SlimeForm slimeForm(const Item &item)
{
    if (!recordsSlime(item)) return SlimeForm::Young;
    int form = (item.formulaCategory >> 13) & 7;
    return form <= int(SlimeForm::Celestial) ? SlimeForm(form) : SlimeForm::Young;
}
inline int memoryBit(SlimeForm form, SlimeMemory kind)
{
    return form == SlimeForm::Young ? 0 : 1 << (int(form) - 1 + int(kind));
}
inline void rememberSlime(Item &item, SlimeForm path, SlimeMemory kind, bool boss = false)
{
    if (!recordsSlime(item) || path == SlimeForm::Young) return;
    item.formulaCategory |= SlimeMark | memoryBit(path, kind) | (boss ? BossMemory : 0);
    if (kind != SlimeMemory::Meal || slimeForm(item) != SlimeForm::Young) return;
    const int required = memoryBit(path, SlimeMemory::Journey) | memoryBit(path, SlimeMemory::Battle) |
                         (path == SlimeForm::Celestial ? BossMemory : 0);
    if ((item.formulaCategory & required) == required)
        item.formulaCategory |= int(path) << 13;
}
// Alpha serializes the whole pet Item. Its name uses the spirit material bytes,
// and its XP and bond keep their own fields. The spirit levels have no pet use.
constexpr int OriginSlot=16, OriginMark=0x534c4f31;
inline bool originWords(const std::string &token,unsigned (&words)[4])
{
    if (token.size()!=32) return false;
    for (int i=0;i<4;++i) {
        unsigned value=0;
        for (int j=0;j<8;++j) {
            const char c=token[i*8+j];
            if (!(c>='0' && c<='9') && !(c>='a' && c<='f')) return false;
            value=(value<<4)|unsigned(c<='9'?c-'0':c-'a'+10);
        }
        words[i]=value;
    }
    return true;
}
inline bool rememberOrigin(Item &item,const unsigned (&realmWords)[4],const unsigned (&ownerWords)[4],int x,int y,int z,int day)
{
    if (slimeForm(item)==SlimeForm::Young || x<0 || y<0) return false;
    auto *data=item.spirits+OriginSlot;
    // A completed pet can never acquire a second origin through a later visit.
    if (data[0].level==OriginMark) return false;
    data[0].level=OriginMark;data[1].level=x;data[2].level=y;data[3].level=z;data[4].level=day;
    for (int i=0;i<4;++i) {
        data[i+5].level=static_cast<int>(realmWords[i]);
        data[i+9].level=static_cast<int>(ownerWords[i]);
    }
    return true;
}
inline bool carriesOrigin(const Item &item,const unsigned (&realm)[4],const unsigned (&owner)[4])
{
    const auto *data=item.spirits+OriginSlot;
    if (slimeForm(item)==SlimeForm::Young || data[0].level!=OriginMark) return false;
    for (int i=0;i<4;++i)
        if (static_cast<unsigned>(data[i+5].level)!=realm[i] || static_cast<unsigned>(data[i+9].level)!=owner[i]) return false;
    return true;
}
inline SlimeForm slimeMeal(int food)
{
    switch (food) {
    case angling::FirstDish+angling::Storm: return SlimeForm::Storm;
    case angling::FirstDish+angling::Sky: return SlimeForm::Celestial;
    case angling::FirstDish+angling::Lantern: return SlimeForm::Crystal;
    case ConsumableSnowBerryMash: return SlimeForm::Crystal;
    case ConsumableMushroomSpit: return SlimeForm::Volcanic;
    case ConsumableGinsengSoup: return SlimeForm::Storm;
    case ConsumablePumpkinMuffin: return SlimeForm::Celestial;
    default: return SlimeForm::Young;
    }
}
inline SlimeForm slimeBattle(const Equipment &gear)
{
    if ((gear.weaponLeft.category == ItemCategoryWeapon && gear.weaponLeft.id == WeaponShield) ||
        (gear.weaponRight.category == ItemCategoryWeapon && gear.weaponRight.id == WeaponShield))
        return SlimeForm::Crystal;
    const auto &weapon = gear.weaponRight.category == ItemCategoryWeapon ? gear.weaponRight : gear.weaponLeft;
    if (weapon.category == ItemCategoryWeapon) {
        if (weapon.id == WeaponBow || weapon.id == WeaponCrossbow || weapon.id == WeaponBoomerang) return SlimeForm::Storm;
        if (weapon.id == WeaponStaff || weapon.id == WeaponWand || weapon.id == WeaponBracelet) return SlimeForm::Celestial;
    }
    return SlimeForm::Volcanic;
}
inline const wchar_t *slimeName(SlimeForm form)
{
    const wchar_t *names[] = {L"Slime", L"Crystal Slime", L"Volcanic Slime", L"Storm Slime", L"Celestial Slime"};
    return names[int(form)];
}
inline std::wstring slimeStory(const Item &item, SlimeForm path)
{
    constexpr const wchar_t *places[] = {L"the deep cave", L"the firelands", L"the rain", L"the high ridge at night"};
    constexpr const wchar_t *foods[] = {L"snowberry mash", L"a mushroom skewer", L"ginseng soup", L"a pumpkin muffin"};
    constexpr const wchar_t *styles[] = {L"your shield", L"your close strikes", L"your ranged attacks", L"your spells"};
    constexpr const wchar_t *gifts[] = {L"I'll shield us.", L"I'll strike the foe we corner.",
                                        L"I'll quicken our steps.", L"I'll mend our wounds."};
    int i = int(path) - 1;
    if (i < 0 || i > 3) return {};
    int history = item.formulaCategory;
    std::wstring text = (history & memoryBit(path, SlimeMemory::Journey)) ? L"I remember " : L"Take me to ";
    text += places[i];
    text += (history & memoryBit(path, SlimeMemory::Battle)) ? L". I saw " : L". Show me ";
    text += styles[i];
    if (path == SlimeForm::Celestial && !(history & BossMemory)) text += L". Let me see a great beast fall";
    else if (history & BossMemory) text += L". We faced a great beast";
    text += (history & memoryBit(path, SlimeMemory::Meal)) ? L". We shared " : L". Share ";
    text += foods[i];
    text += L" by the fire.";
    if (slimeForm(item) == path) text += std::wstring(L" ") + gifts[i];
    return text;
}
// A companion's own remark by the night fire, drawn only from what it has
// actually lived through with this traveller. Nothing remembered, nothing said.
inline const wchar_t *firesideMemory(const Item &item,unsigned salt)
{
    const wchar_t *said[13]{};int n=0;
    const int history=item.formulaCategory;
    if (recordsSlime(item)) {
        constexpr const wchar_t *journeys[]={L"The fire is warmer than the deep cave was.",L"This is better than the firelands. Less smoke.",
            L"I remember how heavy the rain sounded on the leaves.",L"Remember that ridge? I could see stars right down to the grass."};
        constexpr const wchar_t *meals[]={L"Is there any snowberry mash left?",L"I still dream about that mushroom skewer.",
            L"Ginseng soup again soon?",L"I saved you a crumb of pumpkin muffin. I ate it."};
        constexpr const wchar_t *fights[]={L"You held that shield well today.",L"Your strikes were close. Too close for me.",
            L"You never miss from far away. I watched.",L"Your spells light the dark like this fire."};
        for (int i=0;i<4;++i) {
            const SlimeForm path=SlimeForm(i+1);
            if (history & memoryBit(path,SlimeMemory::Journey)) said[n++]=journeys[i];
            if (history & memoryBit(path,SlimeMemory::Meal)) said[n++]=meals[i];
            if (history & memoryBit(path,SlimeMemory::Battle)) said[n++]=fights[i];
        }
        if (history & BossMemory) said[n++]=L"That great beast... I still wobble when I think of it.";
    } else if (trailPet(item)) {
        if (history & LongWalk) said[n++]=L"We're a long way from where we first met.";
        if (history & SharedMeal) said[n++]=L"Remember the supper at the last fire? I do.";
        if (history & SharedBattle) said[n++]=L"Still sore from that fight. It was worth it.";
        if (history & GreatBeast) said[n++]=L"I won't forget the great beast. Neither will you.";
    }
    return n ? said[salt%unsigned(n)] : nullptr;
}
// ---------------------------------------------------------------------------------------------
// 2.2.39 companion bonds. Every pet that keeps a road record (slimes and trail pets) also keeps a
// slowly growing bond and a few plain tallies of the life it has shared, in the LEVEL words of
// its item's spirit slots 0..11 (slot 0 holds the mark). The names stay in the spirit MATERIAL
// bytes, a slime's origin in 16..28 and a trail pet's first tracks in 29/30, so nothing moves.
// Pet name slots omit bond tallies from equipment comparisons: these ride the character save, and only the
// rare changes that others must see (a trail pet's bond stage and variant, in formulaCategory
// bits 5..10) replicate.
#define NOVA_COMPANION_BONDS 1
constexpr int BondMark=0x31444e42; // 'BND1'
enum BondSlot { BondPointsSlot=1, BondPathSlot=2 /*2..5: the four paths*/, BondNightSlot=6, BondPlacesSlot=7,
                BondBeastSlot=8, BondMealSlot=9, BondFirstNightSlot=10, BondChangedSlot=11 };
// Places the companion has actually seen beside its traveller (BondPlacesSlot bits).
enum BondPlace { SeenMeadow=1, SeenDesert=2, SeenJungle=4, SeenCold=8, SeenSavanna=16, SeenDeadlands=32,
                 SeenMarsh=64, SeenSpores=128, SeenDeep=256, SeenSea=512, SeenRidge=1024, SeenFirelands=2048 };
constexpr int BondSteps[]={0,90,300,700,1400};
constexpr int TrailStageShift=5, TrailVariantShift=8;
inline bool bondRecord(const Item &item) { return recordsSlime(item) || trailPet(item); }
inline bool bondMarked(const Item &item) { return item.spirits[0].level==BondMark; }
// Starts the record in empty words only; any foreign data in slots 0..11 keeps it closed.
inline bool openBond(Item &item) {
    if(!bondRecord(item)) return false;
    if(bondMarked(item)) return true;
    for(int i=0;i<=BondChangedSlot;++i) if(item.spirits[i].level) return false;
    item.spirits[0].level=BondMark;
    return true;
}
inline int bondPoints(const Item &item) { return bondMarked(item)?(std::max)(0,item.spirits[BondPointsSlot].level):0; }
inline int stageFor(int points) { int s=0; for(int i=1;i<5;++i) if(points>=BondSteps[i]) s=i; return s; }
inline int bondStage(const Item &item) {
    // A trail pet's replicated stage serves peers that only hold the formula bits.
    if(trailPet(item) && !bondMarked(item)) return (std::min)(4,(item.formulaCategory>>TrailStageShift)&7); // 0..4: bondLine's table
    return stageFor(bondPoints(item));
}
inline SlimeForm trailVariant(const Item &item) {
    if(!trailPet(item)) return SlimeForm::Young;
    const int v=(item.formulaCategory>>TrailVariantShift)&7;
    return v>=1 && v<=int(SlimeForm::Celestial)?SlimeForm(v):SlimeForm::Young;
}
// True when the replicated stage changed (the caller's equipment then differs from its last send).
inline bool addBond(Item &item,int points) {
    if(points<=0 || !openBond(item)) return false;
    int &bond=item.spirits[BondPointsSlot].level;
    const int before=stageFor(bond);
    bond=(std::min)(1<<24,bond+points);
    const int after=stageFor(bond);
    if(after==before || !trailPet(item)) return after!=before;
    item.formulaCategory=(item.formulaCategory&~(7<<TrailStageShift))|TrailMark|(after<<TrailStageShift);
    return true;
}
inline int pathTally(const Item &item,SlimeForm path) {
    const int i=int(path);
    return bondMarked(item) && i>=1 && i<=4?item.spirits[BondPathSlot+i-1].level:0;
}
inline void tallyPath(Item &item,SlimeForm path,int amount) {
    const int i=int(path);
    if(i<1 || i>4 || amount<=0 || !openBond(item)) return;
    int &t=item.spirits[BondPathSlot+i-1].level;
    t=(std::min)(1<<20,t+amount);
}
inline void notePlace(Item &item,int places) { if(places && openBond(item)) item.spirits[BondPlacesSlot].level|=places; }
inline int placesSeen(const Item &item) { return bondMarked(item)?item.spirits[BondPlacesSlot].level:0; }
// A trail pet settles into a variant at a night fire once the bond is deep (stage 3) and one way of
// life clearly leads the others: real time in that country, the traveller's fighting, the suppers.
inline SlimeForm readyVariant(const Item &item) {
    if(!trailPet(item) || trailVariant(item)!=SlimeForm::Young || stageFor(bondPoints(item))<3) return SlimeForm::Young;
    int best=0,second=0; SlimeForm path=SlimeForm::Young;
    for(int i=1;i<=4;++i) {
        const int t=pathTally(item,SlimeForm(i));
        if(t>best) {second=best;best=t;path=SlimeForm(i);} else if(t>second) second=t;
    }
    // A tally is five seconds walked in that kind of country (or a won fight's share): 360 is half an
    // hour of one way of life at the least, and it must lead the next by a quarter.
    if(best<360 || best*4<second*5) return SlimeForm::Young;
    return path;
}
inline void becomeVariant(Item &item,SlimeForm path,int day) {
    item.formulaCategory=(item.formulaCategory&~(7<<TrailVariantShift))|TrailMark|(int(path)<<TrailVariantShift);
    if(openBond(item)) item.spirits[BondChangedSlot].level=day+1;
}
inline const wchar_t *variantWord(SlimeForm form) {
    static const wchar_t *words[]={L"",L"Geode",L"Cinder",L"Storm",L"Starlit"};
    return words[int(form)];
}
// The name shown on the companion bar and over its head.
inline std::wstring bondedName(SlimeForm form,bool slime,const std::wstring &species) {
    if(form==SlimeForm::Young) return species;
    if(slime) return slimeName(form);
    return std::wstring(variantWord(form))+L" "+species;
}
// A trail variant's coat: a light multiply of Alpha's own palette, so a wolf stays a wolf.
inline bool bondTint(SlimeForm form,float &r,float &g,float &b) {
    static const float shade[5][3]={{1,1,1},{.86f,.95f,1.07f},{1.07f,.85f,.74f},{.85f,.90f,1.05f},{1.05f,.99f,.85f}};
    if(form==SlimeForm::Young) return false;
    r=shade[int(form)][0];g=shade[int(form)][1];b=shade[int(form)][2];
    return true;
}
// "Recall journey" at the fire: a settled variant tells what it has become and what it does now.
inline const wchar_t *trailTale(const Item &item) {
    static const wchar_t *tales[]={nullptr,
        L"The deep stone is in my coat now. When a foe turns on us, crystals close around us both.",
        L"The firelands stayed in me. When we corner a foe, I'll give it an ember.",
        L"I carry the storm now. In a fight it quickens both our steps.",
        L"Starlight clings to me. When we're hurt in a fight, it mends us a little."};
    const SlimeForm form=trailVariant(item);
    return form==SlimeForm::Young?trailStory(item):tales[int(form)];
}
inline const wchar_t *stageWord(int stage) {
    static const wchar_t *words[]={L"",L"Familiar",L"Trusting",L"Bonded",L"Devoted"};
    return words[(std::max)(0,(std::min)(4,stage))];
}
// The pet tooltip's plain line: how close it is, and what it has lived through with you.
inline std::wstring bondLore(const Item &item) {
    if(item.category!=ItemCategoryPet || !bondRecord(item)) return {};
    const int stage=bondStage(item);
    static const wchar_t *closeness[]={L"",L"It is getting used to you.",L"It trusts you and keeps close on the road.",
        L"Bonded. It would follow you anywhere.",L"Devoted. It knows your step from any other."};
    std::wstring text=closeness[(std::max)(0,(std::min)(4,stage))];
    const SlimeForm form=recordsSlime(item)?slimeForm(item):trailVariant(item);
    static const wchar_t *coats[]={L"",L" Its coat has a geode sheen from the deep places.",L" Embers glow in its coat, from the firelands.",
        L" Its coat smells of rain and lightning.",L" Faint starlight clings to it after dark."};
    if(trailPet(item)) text+=coats[int(form)];
    const int seen=placesSeen(item);
    static const struct { int bit; const wchar_t *word; } lands[]={{SeenCold,L"the snow"},{SeenDesert,L"the desert"},
        {SeenMarsh,L"the marsh"},{SeenJungle,L"the jungle"},{SeenSavanna,L"the savanna"},{SeenDeadlands,L"the dead lands"},
        {SeenSpores,L"the mushroom woods"},{SeenDeep,L"the deep caves"},{SeenSea,L"the sea"},{SeenFirelands,L"the firelands"}};
    const wchar_t *named[3]{};int n=0;
    for(const auto &l:lands) if((seen&l.bit) && n<3) named[n++]=l.word;
    if(n && stage>0) {
        text+=L" It remembers ";
        for(int i=0;i<n;++i) { text+=named[i]; text+=i+2<n?L", ":i+1<n?L" and ":L"."; }
    }
    while(!text.empty() && text[0]==L' ') text.erase(text.begin());
    return text;
}
// What a pet says the night it changes beside the fire (it speaks in its own bubble).
inline const wchar_t *awakeningLine(SlimeForm form) {
    static const wchar_t *said[]={L"",L"The fire is catching in my coat. It feels like the deep stone.",
        L"I'm warm all the way through. I think the firelands stayed in me.",
        L"Something crackles in my fur. Like the storms we walked through.",
        L"Look. I'm glowing a little. Like the stars over the ridge."};
    return said[int(form)];
}
// A few short words for the bond's quieter nights, nearest first. Only stages it has reached.
inline const wchar_t *bondLine(const Item &item,unsigned salt) {
    const int stage=bondStage(item);
    static const wchar_t *lines[5][2]={{nullptr,nullptr},
        {L"I like this fire. I'll stay close.",L"You walk fast. I'm learning your pace."},
        {L"I keep watch while you rest. I always do.",L"I know which side you like me on now."},
        {L"Wherever the road goes tomorrow, I go.",L"I'm not afraid of the dark when you're here."},
        {L"I knew you'd stop here. I can tell your tired walk.",L"We've had a lot of nights like this. I want a lot more."}};
    if(stage<=0) return nullptr;
    return lines[stage][salt%2u];
}
bool recordCompanionMeal(World &,Creature &owner,long long animal,int race,int food,
                         const plasma::Vector<3,Fixed> &feet,int day);
bool atCompanionFire(World &world, const Creature &owner);
// The fire the traveller sits by (within five blocks), for faces and settling. False: none.
bool companionFire(World &world, const Creature &owner, plasma::Vector<3,Fixed> &fire);
bool sharesHearth(World &,Creature &,const plasma::Vector<3,Fixed> &,float);
// Any campfire within radius blocks of a point (the nearest is written to *fire when given).
bool fireWithin(World &world, const plasma::Vector<3,Fixed> &point, float radius, plasma::Vector<3,Fixed> *fire);
// A pet's pose by the night fire (Animation.cpp). The host refreshes it while the owner sits.
constexpr unsigned char FiresideSettled=241;
constexpr unsigned char CalledToHeel=237;
constexpr int HeelMs=6000;
bool callPet(World &,Creature &owner,ServerUpdates &);
bool calledPet(Creature &pet);
constexpr int SettledMs=2600;
} }
