#pragma once
// 2.2.40 co-op concords (notes2240/coop.md). The player's vision lists "co-op combo skills" for multiplayer.
// Two travelers who land their big blows on one foe at the same moment get a shared finisher that both see:
//
//  * Two weapon-chain finishers (CombatCombos.h, the Finisher moves) within ChainMs, or a caster's powered
//    spell / an archer's powered or critical shot within ShotMs of the other's accent:
//      - a caster in the pair  -> ConcordCircle: a rune circle opens under the foe and binds it, four pulses;
//      - a heavy weapon        -> ConcordSkyfall: the foe is thrown up and slammed down (bosses only slammed);
//      - otherwise (blades)    -> ConcordCross: two cuts cross on the foe.
//  * Two parries of the same foe within ParryMs, or one traveler's parry and the other's finisher within
//    OpeningMs -> ConcordRiposte: the foe reels (a boss's stun floor applies) and takes a shared counter.
//  * Two charged arts (WollayJourneyRules.h chargedConcord) that together() has no name for: the same three,
//    a third stronger, and both travelers strike the art's pose.
//
// Rare and earned: the timing is tight, one pair of travelers waits PairRestMs between concords, one foe
// RestMs; only a real fight answers (a foe no more than two levels under the weaker traveler, or a boss or an
// elite of any level). The host resolves every
// concord (CoopConcord.inl, compiled into WollayJourney.cpp); the clients see the host's damage, sounds and
// particles and draw the sigil packet below (ConcordView.inl). Each traveler's first concord of a kind with a
// partner goes into the Chronicle (the "shared-weapon-art" field record, as the older company arts).
// No save data beyond the company-art leaves (nova/party-arts/v1/<seal>/<art>); no rand().
#include <set>

namespace cube {
class World;
class Creature;
class Zone;
struct ServerUpdates;
struct HitPacket;
namespace concord {

// Windows: two blows within these milliseconds of each other on one foe meet. A pair then rests PairRestMs
// (at most one concord a minute between the same two travelers, however long the fight), a foe RestMs.
constexpr int ChainMs = 300, ShotMs = 500, ParryMs = 1200, OpeningMs = 700;
constexpr int PairRestMs = 60000, RestMs = 20000;

// ParticlePacket.type of a concord's sigil (host -> every client within the particle reach; ConcordView.inl
// draws it). position: the centre (the ground under the foe for Circle, Launch and Slam; its chest for Cross and
// Riposte); acceleration = {Sigil, yaw in degrees, radius}; size: the foe's width; spread: seconds it lasts;
// color: its tone; count 1. Clear of Alpha's ids and of the other Nova packets (0x4654..., 0x4e46..., 0x5245...).
constexpr int SigilPacket = 0x434f4e31; // 'CON1'
enum Sigil { CircleOpen = 1, Launch = 2, Slam = 3, Cross = 4, Riposte = 5, AirCatch = 6 };

// ---- Host ----
// World::applyHit: a traveler's blow landed on a foe (damage applied, the foe still standing).
void contact(World &, Creature &attacker, Creature &target, const HitPacket &, ServerUpdates *, std::set<Zone *> *);
// A traveler parried a foe's blow (World::attackCreature's parry, or a remote client's counter notice).
void parried(World &, Creature &parrier, Creature *foe, ServerUpdates *);
// WorldUpdate.cpp, every step after the incoming hits: starts the concords found and runs their beats.
void step(World &, int ms, ServerUpdates &, std::set<Zone *> &);

} // namespace concord
} // namespace cube
