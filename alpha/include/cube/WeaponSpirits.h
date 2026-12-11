#pragma once
// 2.2.39 weapon spirits. A few rare weapons carry a dormant spirit of their own: they are found where the
// world keeps its old things (a legendary beast's lair, the keeper of a town's deep floors, the Scar, a star
// vault on its open night, the Abyss), never sold, never crafted. Use wakes it slowly (kills made with it,
// great foes, the country it is carried through) over several in-game days:
//   stage 0  dormant: "it feels heavier than it looks", nothing more;
//   stage 1  stirring: it glows faintly after dark (WeaponGlow.inl, client);
//   stage 2  speaking: now and then it says a short line above its bearer (rare: tens of minutes apart, or
//            after a great kill, a new country, a deep place); its name and story show on the card;
//   stage 3  answering: a charge held past its peak calls its hidden signature art (WollayJourney.cpp);
//   stage 4  unfolded: it wears its own colours (a tint on the drawn weapon and a soft aura).
// The item carries everything others must see (Item::flags: journey::Kindred and the stage in
// journey::ProgressMask; the spirit's identity is the hash of the weapon's own fields, below), so it travels
// with the equipment in every entity update and in every save. The slow progress inside a stage is the
// host's (the world database, nova/weapon-spirit/v1/<traveler>/<signature>), an optional record: an old
// save has none and an old build ignores both the flag bits and the record.
// This header is shared by the client and the host: the roster, the item helpers and the card's lines.
#include "cube/Item.h"
#include "cube/WollayJourneyRules.h"
#include <set>
#include <string>
#include <vector>

namespace cube { class World; class Creature; class Zone; struct ServerUpdates;
namespace spirits {

// Never change Count or reorder the roster: a weapon's spirit is its signature modulo Count.
constexpr int Count = 12;
enum Origin { FromDeep = 1, FromLegend = 2, FromStar = 4, FromAbyss = 8, FromScar = 16, FromAny = 32 };
enum Shape { Wave, Ring, Rain };
enum Line { Wake, Idle, Night, Boss, Place, Deep, Signature, Unfold, LineCount };
constexpr unsigned Bits = journey::Kindred | journey::ProgressMask;
constexpr int MaxStage = 4;

struct Spirit {
    const wchar_t *name, *epithet, *history, *nature, *art;
    unsigned char origin, shape;
    float r, g, b;
    const wchar_t *lines[LineCount];
};

inline const Spirit &spirit(int index)
{
    static const Spirit roster[Count] = {
        {L"Dawncleft", L"the First Light",
         L"Forged for the eastern gate, it stood watch the night the first lantern failed.",
         L"Steadfast and dutiful; it talks like an old guard at the end of a long watch.", L"Sunbreak",
         FromStar | FromAny, Wave, 1.f, .81f, .51f,
         {L"I stood at the eastern gate when the first lantern failed. I am awake again.",
          L"Keep your guard high. The road forgives; the dark does not.",
          L"Night. Hold me where they can see the light.",
          L"A great one falls. The gate holds another day.",
          L"New ground. Let me see it before the sun does.",
          L"No dawn reaches this far down. Then I will be it.",
          L"Hold me past your breath, and I will break the dark like morning.",
          L"There. This is how I looked at the gate."}},
        {L"Nightskein", L"the Unfolded Edge",
         L"It walked the dark between the watchfires, and the dark taught it patience.",
         L"Quiet and wry; it notices what others step past.", L"Threadcut",
         FromAbyss, Wave, .72f, .61f, .95f,
         {L"I remember the dark between the watchfires. You carry it well.",
          L"Walk softer. The grass is listening.",
          L"Ah. My hour.",
          L"It never saw the thread. They never do.",
          L"This place has shadows I have not met yet.",
          L"Down here the dark is old. It knows my name.",
          L"Hold the charge longer. Let me pass through the whole line.",
          L"Unfolded at last. Do not tell the watchfires."}},
        {L"Ossery", L"the Bone Choir",
         L"Carved from something that sang under the mountain, long before there were miners to hear it.",
         L"Gentle and a little sad; it keeps the names of the fallen.", L"Choir of Stones",
         FromDeep, Ring, .80f, .93f, .84f,
         {L"You woke the choir. We have not sung in a long while.",
          L"Every stone here was once somewhere else.",
          L"Hush. The hills hum at night, if you stand still.",
          L"Another name for the choir. Say it once, so it is kept.",
          L"The stone is different here. Older. Listen.",
          L"Home is below. I can hear it singing.",
          L"Hold and wait, and the stones will rise to sing with me.",
          L"Look. The choir has remembered its colour."}},
        {L"Hearthwick", L"the Hoard Ember",
         L"A dragon's tooth once, kept warm in a hoard for a thousand winters.",
         L"Warm, proud and a little grumbly; it misses its gold.", L"Hoardfire",
         FromLegend, Rain, 1.f, .55f, .22f,
         {L"A thousand winters on a pile of coins, and now this. Well. Warm your hands.",
          L"You could stand to carry more gold. Just a thought.",
          L"Cold out. Keep me close; I don't mind.",
          L"Ha! A worthy one. The old dragon would have liked that.",
          L"Hm. Nobody has hoarded anything here. A waste.",
          L"Caves. Proper ones. Smells like home.",
          L"Hold me longer. Let the hoard's old fire come down.",
          L"There, the old glow. I was rather handsome, wasn't I."}},
        {L"Mirelune", L"the Drowned Moon",
         L"It lay in a black lake so long that it drank the light of a moon that sank there.",
         L"Dreamy and distracted; it hums to itself between fights.", L"Drowned Moon",
         FromDeep, Ring, .52f, .90f, .74f,
         {L"Is it morning? Is it a lake? Oh. It's you. Hello.",
          L"Do you hear water? I always hear water.",
          L"The moon is up. Not mine. Mine sank.",
          L"Oh! Was that something big? I was dreaming.",
          L"A new shore. I like shores.",
          L"So dark, like the lake bed. I feel quite at home.",
          L"Hold me still a while, and the drowned moon will rise around us.",
          L"I found my colour. It was at the bottom of the lake all along."}},
        {L"Grisaille", L"the Grey Warden",
         L"It held the line at the Scar until the line was all that was left.",
         L"Stern and sparing with words; it approves of a steady hand.", L"The Last Line",
         FromScar | FromAny, Ring, .68f, .76f, .88f,
         {L"Bearer. Stand straight. We have a line to hold.",
          L"Check your footing.",
          L"Watch the edges. Things come at night.",
          L"Good. Next.",
          L"Unfamiliar ground. Mark your way back.",
          L"Close walls. Keep your back to one.",
          L"Hold. Hold. Now let them break on the line.",
          L"The warden's grey. Wear it with care."}},
        {L"Sorrowmere", L"the Undertow",
         L"It slipped from a ferry into the deep, and the deep kept it for a long time.",
         L"Lonely and kind; it is glad of company.", L"Undertow",
         FromAbyss, Wave, .40f, .58f, 1.f,
         {L"It was so quiet in the deep. Thank you for bringing me up.",
          L"It's nice, not being alone.",
          L"The sea is loudest at night. Can you hear it from here?",
          L"Gone under. I'm a little sorry for it.",
          L"Somewhere new. Will you stay a while?",
          L"Deep places don't frighten me. I've been deeper.",
          L"Hold me a breath longer, and let the undertow carry them off.",
          L"The deep gave me back my blue."}},
        {L"Thistlewren", L"the Wanderer's Blade",
         L"A wanderer's weapon that never stayed long in one hand, or in one country.",
         L"Restless and cheerful; nothing pleases it like a road it has not taken.", L"Wanderwind",
         FromAny, Wave, .78f, .95f, .48f,
         {L"Finally! Where are we going? Anywhere. Let's go anywhere.",
          L"We've been here a while. Haven't we been here a while?",
          L"Stars out. Good walking weather, if you ask me.",
          L"Ha! Tell that one at the next inn.",
          L"New country! Oh, look at it.",
          L"Bit cramped. There's a sky somewhere up there, you know.",
          L"Hold on, hold on... now let the wind take them.",
          L"Look at me. Road-coloured."}},
        {L"Vesper", L"the Last Bell",
         L"It rang the hour in a tower that is no longer there.",
         L"Wistful; it counts the hours and keeps them.", L"Vesper Fall",
         FromStar, Rain, .76f, .88f, 1.f,
         {L"Is it the hour? It has been the hour for so long.",
          L"Another hour gone. I counted it for you.",
          L"The evening bell. I used to ring it.",
          L"That one's hour has come.",
          L"I'll remember the hour we came here.",
          L"No hours down here. Only waiting.",
          L"Hold me until the bell is full, and the stars will answer.",
          L"The tower's silver. I had forgotten it."}},
        {L"Ironroot", L"the Giant's Forgetting",
         L"It grew in the hand of a giant who held it so long he forgot it was there.",
         L"Slow and kind; it is in no hurry about anything.", L"Rootwake",
         FromLegend | FromDeep | FromAny, Ring, .64f, .80f, .44f,
         {L"Mm. Small hand. Warm, though. That will do.",
          L"No hurry. Roots don't hurry.",
          L"Night's good for growing.",
          L"There. Let it rest in the ground now.",
          L"The soil is different here. I like knowing soil.",
          L"Ah, under the roots. The giant slept down here once.",
          L"Hold. Let the roots wake under them.",
          L"Moss on me again. Good."}},
        {L"Cinderwake", L"the Quenched",
         L"It was quenched in something that was not water, and has been hungry ever since.",
         L"Sharp and hungry; it means well, mostly.", L"Cinderline",
         FromLegend | FromScar, Wave, .96f, .36f, .16f,
         {L"Awake. Hungry. You'll do.",
          L"We could be fighting something right now.",
          L"The dark burns nicely.",
          L"More. Find me more like that.",
          L"New ground to scorch. Lead on.",
          L"Warm down here. Getting warmer.",
          L"Don't let go yet. Let it build. Now, the cinderline.",
          L"This colour? It was always under the soot."}},
        {L"Hollowmoon", L"the Inside Light",
         L"It says it saw the moon from the inside once. It does not say how.",
         L"Strange and riddling; it answers questions nobody asked.", L"Moonhalo",
         FromStar | FromAbyss, Ring, .86f, .82f, 1.f,
         {L"The moon is hollow. Did you know? Of course you didn't. Hello.",
          L"Everything round is hollow, if you wait long enough.",
          L"Look up. No, the other moon.",
          L"It went inside. They all go inside, eventually.",
          L"This place is new to you. Not to me.",
          L"Inside again. I like insides.",
          L"Hold, and I'll show you the light from inside.",
          L"Inside out. That's better."}},
    };
    return roster[index < 0 || index >= Count ? 0 : index];
}

// The weapon's own signature: its fields without the level (an adaption changes the level) and without the
// flags (the stage lives there). The spirit is fixed by it for the weapon's life.
inline unsigned signature(const Item &i)
{
    unsigned h = 2166136261u;
    for (unsigned v : {unsigned(i.category), unsigned(i.id), unsigned(i.material), unsigned(i.rarity), i.modifier})
        h = (h ^ v) * 16777619u;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline int identity(const Item &i) { return int((signature(i) >> 7) % unsigned(Count)); }
// A weapon with a spirit of its own. The old awakened blades (journey::Awake) keep their own path.
inline bool kindred(const Item &i)
{
    return i.category == ItemCategoryWeapon && (i.flags & journey::Kindred) && !(i.flags & journey::Awake);
}
inline int stage(const Item &i)
{
    if (!kindred(i)) return -1;
    const int s = int((i.flags & journey::ProgressMask) >> 2);
    return s > MaxStage ? MaxStage : s;
}
inline unsigned char staged(unsigned char flags, int s)
{
    s = s < 0 ? 0 : s > MaxStage ? MaxStage : s;
    return static_cast<unsigned char>((flags & ~journey::ProgressMask) | journey::Kindred | (unsigned(s) << 2));
}
// The kindred weapon a creature wields (right hand first), or null.
template <class Equipment> const Item *wielded(const Equipment &e)
{
    if (kindred(e.weaponRight)) return &e.weaponRight;
    if (kindred(e.weaponLeft)) return &e.weaponLeft;
    return nullptr;
}
template <class Equipment> Item *wielded(Equipment &e)
{
    if (kindred(e.weaponRight)) return &e.weaponRight;
    if (kindred(e.weaponLeft)) return &e.weaponLeft;
    return nullptr;
}
template<class Equipment> const Item *answering(const Equipment &e) {
    if(stage(e.weaponRight)>=3)return &e.weaponRight;
    if(stage(e.weaponLeft)>=3)return &e.weaponLeft;
    return nullptr;
}
// A line as it shows above the bearer.
inline std::wstring spoken(int index, int line)
{
    const Spirit &s = spirit(index);
    return std::wstring(s.name) + L": " + s.lines[line < 0 || line >= LineCount ? Idle : line];
}
// SpiritSpeechCue's `before` for a roster line (0 and 1 stay the old Dawncleft / Nightskein lines).
constexpr unsigned SpeechBase = 0x100;
inline unsigned speech(int index, int line) { return SpeechBase | (unsigned(index & 15) << 4) | unsigned(line & 15); }
inline bool speechCue(unsigned before) { return (before & ~0xffu) == SpeechBase && ((before >> 4) & 15) < unsigned(Count); }

// The drawn weapon's colour at stage 4 (Animation.cpp multiplies the material colour by it): its spirit's
// own colour folded in a little, never washed out.
inline void tint(const Item &i, float &r, float &g, float &b)
{
    r = g = b = 1.f;
    if (stage(i) < MaxStage) return;
    const Spirit &s = spirit(identity(i));
    r = .70f + .38f * s.r; g = .70f + .38f * s.g; b = .70f + .38f * s.b;
}

// The weapon card's lines (PreviewWidget equipmentPanel), by stage. Nothing that reads like a checklist.
inline std::vector<std::wstring> lines(const Item &i)
{
    std::vector<std::wstring> out;
    const int s = stage(i);
    if (s < 0) return out;
    const Spirit &k = spirit(identity(i));
    if (s == 0) { out.push_back(L"It feels heavier than it looks."); return out; }
    if (s == 1) { out.push_back(L"It is faintly warm to hold, and after dark a little light gathers in it."); return out; }
    out.push_back(k.history);
    out.push_back(k.nature);
    if (s >= 3) out.push_back(std::wstring(L"Held past the peak of a charge, it answers: ") + k.art + L".");
    if (s >= 4) out.push_back(L"Unfolded: it wears its own colours now.");
    return out;
}
// The item's name at stages 2 to 4 (World::createItemName); empty below.
inline std::wstring name(const Item &i, const std::wstring &plain)
{
    const int s = stage(i);
    if (s < 2) return {};
    const Spirit &k = spirit(identity(i));
    if (s >= MaxStage) return std::wstring(k.name) + L", " + k.epithet;
    return plain + L" (" + k.name + L")";
}

// ---- the host (WeaponSpirits.inl, built into WollayJourney.cpp) ----------------------------------------
// The finds. `kind` is the victim's kill_xp::Kind (World.cpp): a legendary beast, a floor keeper, the Scar's
// guardian or boss, the titan, a rare elite. Abyss keepers (an "Abyss" in the name) count as the Abyss.
enum Source { SourceNone, SourceLegend, SourceKeeper, SourceAbyss, SourceScar, SourceTitan, SourceElite, SourceVault };
// A new kindred weapon of the spirit's own kind for this class at this level (rarity: legendary).
Item forge(int level, int classType, int originMask, unsigned seed);
// World::dropLoot: perhaps leave a kindred weapon by the body, reserved for its slayer (hash-decided, at most
// one find for a traveler in three in-game days).
void bestow(World &world, Creature &victim, Creature *owner, int source, std::set<Zone *> *changed);
// World.cpp's kill credit: a kill made by a bearer feeds its weapon's spirit.
void witness(World &world, Creature &bearer, Creature &victim, int source, ServerUpdates &out);
// journey::tick (host, players): the country carried through, a star vault's open night, the spirit's
// whispers and the signature's falling strikes.
void tick(World &world, Creature &bearer, int ms, ServerUpdates &out, std::set<Zone *> &changed);
} }
