#pragma once
// Road ambushes (2.2.9, the player: "walking down a road and all of a sudden you get jumped by
// thieves"). Revision-7 living worlds only. The host rolls them (RoadAmbush.inl, included at
// the end of WollayEcology.cpp); clients only see the band's creatures and voice their shouts
// through the ordinary speech bubble (GameController::updateNearbySpeech, talkTo).
//
// A bandit's quest tag (EntityData::questZone[2], synchronized):
//   0x4142 0000 | role << 12 | phase << 8 | 0x80 if this member speaks | line (0..127)
#include <list>

namespace cube {
class World;
class Creature;
struct ServerUpdates;
namespace ambush {

constexpr int Tag = 0x41420000;
// Patch 733: Robber is a thief after a carried crate of supplies (SupplyRuns.h); Hauling, one making off
// with it.
enum Role { Knife, Archer, Leader, Bait, Camper, Robber };
enum Phase { Lurking, Sprung, Fled, Hauling };

inline bool actor(int tag) { return (tag & 0xffff0000) == Tag; }
inline int roleOf(int tag) { return (tag >> 12) & 15; }
inline int phaseOf(int tag) { return (tag >> 8) & 15; }
inline bool speaks(int tag) { return (tag & 0x80) != 0; }
inline int lineOf(int tag) { return tag & 0x7f; }
inline int tag(int role, int phase, bool speak, int line)
{
    return Tag | ((role & 15) << 12) | ((phase & 15) << 8) | (speak ? 0x80 : 0) | (line & 0x7f);
}
inline int rephase(int t, int phase) { return (t & ~0xf00) | ((phase & 15) << 8); }

// The words a speaking bandit calls out in its present phase, or nullptr. Text describes the
// moment; nothing tells the traveler what to do.
inline const wchar_t *shout(int t)
{
    if (!actor(t) || !speaks(t)) return nullptr;
    static const wchar_t *const spring[] = {
        L"Your purse or your teeth!", L"Toll road, friend. Pay up!", L"Nice boots. They're mine now.",
        L"Nobody walks this road for free.", L"That's a heavy pack for one traveler.",
        L"Easy now. Just the coin.", L"Wrong road, wanderer."};
    static const wchar_t *const leader[] = {
        L"Take them, lads!", L"Cut the purse and be quick about it.", L"Fox's road, Fox's toll.",
        L"Another fat goose on the road!"};
    static const wchar_t *const bait[] = {
        L"Help! My axle's split and the horse bolted!", L"Over here, please! The cart's gone over!",
        L"Thank the stars, a traveler! Can you lend a hand?"};
    static const wchar_t *const baited[] = {
        L"Sorry, friend. Business is business.", L"The cart was never broken.",
        L"You should have kept walking."};
    static const wchar_t *const camp[] = {
        L"Who let you near the fire?", L"Up, all of you! We've a guest!", L"This camp's not on any map."};
    static const wchar_t *const fled[] = {L"Not worth it!", L"I'm out, I'm out!", L"Run!"};
    static const wchar_t *const supplies[] = {
        L"Give us those supplies!", L"Drop the crate and walk away!", L"That box is ours now!",
        L"Hand over the goods and nobody bleeds!", L"Set it down. Nice and slow."};
    static const wchar_t *const hauling[] = {L"Got it! Go, go!", L"I've got the crate!", L"It's ours! Move!"};
    const int line = lineOf(t), phase = phaseOf(t), role = roleOf(t);
    if (phase == Hauling) return hauling[line % 3];
    if (role == Robber && phase == Sprung) return supplies[line % 5];
    // 2.2.39 (RoadStories.h bitterLeader): a rival company's survivor whom a traveler watched die alone.
    if (role == Leader && line == 0x7f && phase == Sprung) return L"Remember me? You stood there and watched my company die.";
    if (role == Leader && line == 0x7f && phase == Fled) return L"This isn't over.";
    if (phase == Fled) return fled[line % 3];
    if (role == Bait) return phase == Lurking ? bait[line % 3] : baited[line % 3];
    if (phase != Sprung) return nullptr;
    if (role == Camper) return camp[line % 3];
    if (role == Leader) return leader[line % 4];
    return spring[line % 7];
}

// Host, every 500 ms (wonders::step): rolls road ambushes for travelers on open roads, runs
// each band (bait, springing, flight, clean-up) and the rare roadside bandit camps.
void tick(World &, const std::list<Creature *> &players, ServerUpdates &);

// For other systems (notes229/ambushes.md), host only:
//  * campSite: a fire spot for a camp of four tents round x,y,z (natural dry ground, off roads,
//    never in water or a town); false when none is found within reach 14..30.
//  * layCamp: lays (or re-lays) the fire ring and tents at that spot as runtime blocks, sent to
//    clients; nothing is saved with the zone, so re-lay it while players are near.
//  * raiseCampBand: raises count (1..5) bandits round the fire with ids idBase+0..count-1 (the
//    caller keeps them unique); they sit until a traveler comes within 20 blocks. Returns the
//    number raised.
bool campSite(World &, int x, int y, int z, unsigned seed, int &fx, int &fy, int &fz);
void layCamp(World &, int fx, int fy, int fz, unsigned seed, ServerUpdates &, bool resend);
int raiseCampBand(World &, int fx, int fy, int fz, int level, int count, unsigned seed, long long idBase);
// Host, on a named death (ecology::campFallen): counts a roadside camp's dead toward clearing it.
void fallen(World &, Creature &);

} }
#include "cube/RoadStories.h" // 2.2.39: road stories share the road and its bandits
