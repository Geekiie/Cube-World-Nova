#pragma once
// Small stories of the wild (2.2.39): what a traveler can stumble on between the roads and towns
// without any marker. Revision-7 living worlds only, host-run (WildStories.inl, included at the end
// of WollayEcology.cpp, ticked every 500 ms beside the road ambushes); clients see ordinary creatures,
// the wagon's runtime blocks, a carcass particle and the speech below.
//
//  * Remains: an animal killed in a wild hunt or a skirmish leaves its body for a few minutes. By day
//    crows find it, land, pick at it and scatter when a traveler walks up; it is bones before it goes.
//  * Herds: in spring and autumn a few wild herds (horses on open grass, red deer in wetter country)
//    cross a land on a long seasonal lane over a few game hours, grazing as they go. Their position is a
//    pure function of the seed and the clock, so a herd met again later is where its walk has taken it.
//  * Skirmishes: goblins and a wolf pack fighting in the wilds, seen from a distance.
//  * A caravan beset: a wagon on a far country road, its guards holding off road bandits. Helped, the
//    master pays; left alone, the bandits take the cargo and the wreck stays by the road a while.
//
// Runtime actor tag (EntityData::questZone[2], synchronized):
//   0x5753 0000 | kind << 12 | role << 8 | phase << 5 | line (0..31)
#include <list>

namespace cube {
class World;
class Creature;
struct ServerUpdates;
namespace wildstories {

constexpr int Tag = 0x57530000;
// A carcass on the ground (host to clients): position at the ground, acceleration = {yaw, race, age
// 0..1}, size = the animal's body width. The host repeats it every few seconds while a traveler is near.
constexpr int Remains = 0x52454d41;

enum Kind { Scavenging = 1, Herd = 2, Skirmish = 3, Caravan = 4 };
enum Role { Crow, Grazer, Calf, Goblin, Wolf, Master, Guard, Bandit };
enum Phase { Calm, Fighting, Saved, Robbed, Leaving, Alarmed };

inline bool actor(int t) { return (t & 0xffff0000) == Tag; }
inline int kindOf(int t) { return (t >> 12) & 15; }
inline int roleOf(int t) { return (t >> 8) & 15; }
inline int phaseOf(int t) { return (t >> 5) & 7; }
inline int lineOf(int t) { return t & 31; }
inline int tag(int kind, int role, int phase, int line)
{
    return Tag | ((kind & 15) << 12) | ((role & 15) << 8) | ((phase & 7) << 5) | (line & 31);
}
inline int rephase(int t, int phase) { return (t & ~0xe0) | ((phase & 7) << 5); }
// The two sides of a fight: the caravan's people against the bandits, goblins against wolves.
inline int sideOf(int role) { return role == Bandit || role == Wolf ? 1 : 0; }

// The words a caravan member says in its present phase, or nullptr. Each is heard once per phase.
inline const wchar_t *line(int t)
{
    if (!actor(t) || kindOf(t) != Caravan) return nullptr;
    static const wchar_t *const masterFight[] = {L"They came up out of the ditch!", L"Hold the wagon!",
                                                 L"Not the strongbox, not the strongbox!"};
    static const wchar_t *const masterSaved[] = {
        L"You came at the right moment. Take this, for the road.",
        L"We'd have lost the lot. Take this, it's the least we owe you.",
        L"Stars keep you, traveler. Here, for your trouble."};
    static const wchar_t *const masterRobbed[] = {L"Take it, take it all!", L"Three seasons of trade, gone in a breath."};
    static const wchar_t *const guardFight[] = {L"Back to back!", L"Keep them off the horses!", L"Hold the line!"};
    static const wchar_t *const banditFight[] = {L"Cut the traces!", L"Get the strongbox!", L"Finish the guards!"};
    static const wchar_t *const banditRobbed[] = {L"Load it up, quick!", L"Leave the wheel, take the crates."};
    const int role = roleOf(t), phase = phaseOf(t), n = lineOf(t);
    if (role == Master) {
        if (phase == Fighting) return masterFight[n % 3];
        if (phase == Saved) return masterSaved[n % 3];
        if (phase == Robbed) return masterRobbed[n % 2];
        return nullptr;
    }
    if (role == Guard) return phase == Fighting ? guardFight[n % 3] : nullptr;
    if (role == Bandit) {
        if (phase == Fighting && (n & 16)) return banditFight[n % 3];
        if (phase == Robbed && (n & 16)) return banditRobbed[n % 2];
    }
    return nullptr;
}

// Host, every 500 ms (wonders::step, beside ambush::tick).
void tick(World &, const std::list<Creature *> &players, ServerUpdates &);
// Host: an animal died here in the wild (a hunt's bite, a skirmish); its body stays a while.
void remains(World &, const Creature &);

} }
