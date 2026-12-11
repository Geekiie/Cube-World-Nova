#pragma once
// 2.2.15: the party down-and-revive system (the player's combat brief, combat-downed).
//
// A traveler with a party (another traveler up in the world, or a hired guild companion) who
// drops to 0 hp goes down instead of dying: they lie where they fell and bleed out over 45 s,
// 5 s longer for each ally within 32 blocks (at most 60 s). A teammate who walks up and holds R
// beside them revives them (the reviver stands still; a ring of cubes over the patient fills
// clockwise); a water mage's or seer's healing stream on them counts too, faster with skill; a
// hired companion kneels by its downed employer. They rise with 5% of their health. Blows on
// the downed make them bleed faster; a blow on the reviver sets the revive back. When the bleed
// runs out, when they give in (hold R), or when nobody in the party is left standing, it is the
// ordinary death: the coin toll and the angel statue (a sworn traveler's oath then wounds them
// as before, LivingLegacy). Pets and hired companions go down the same way at 0 hp; one that
// bleeds out falls back on the native 20 s return to its owner.
//
// The host decides and owns every state. It tells everyone through a BuffPacket of type Signal
// (Server.cpp drops that type when a client sends it); a reviver's hold travels as Interaction
// ReviveHold (repeated every 200 ms while held), a give-in as GiveIn. Nothing is saved: the
// state is transient and the character, legacy and guild records keep their formats.
#include "plasma/Matrix.h"
#include "cube/Fixed.h"

namespace cube {
class Creature; class World; class GameController;
struct Interaction; struct BuffPacket; struct ServerUpdates;
namespace downed {
enum State : unsigned char { None = 0, Down = 1, Rising = 2, Out = 3, Pending = 4 };
constexpr int Signal = 243;                       // BuffPacket type, host to clients only
constexpr int ReviveHold = 244, GiveIn = 245;     // Interaction types, client to host
constexpr int BaseBleedMs = 45000, AllyBleedMs = 5000, MaxBleedMs = 60000;
constexpr int ReviveMs = 4500, CompanionReviveMs = 7500, GiveInMs = 2000;
constexpr float RevivedHealth = .05f, ReviveReach = 3.4f;

State state(const Creature &);
// Down, or (on the owning client) the moment before the host's verdict.
bool isDowned(const Creature &);
// Down, Pending or Rising: the native death and respawn wait.
bool holds(const Creature &);
// The patient this creature is reviving right now (host), or 0. Enemy targeting may prefer them.
long long reviving(World &, const Creature &);
// Whether this creature, dropping to 0 hp now, would go down (someone in its party is up).
bool wouldDown(World &, Creature &);

// Host. World::applyHit: a party NPC (pet or hired companion) reached 0 hp. True when it went
// down; the caller then skips the death (no loot, no burst, no kill).
bool fall(World &, Creature &, ServerUpdates &);
// Host. World::attackCreature on a downed target: it bleeds faster. True when the blow landed.
bool strike(World &, Creature &target, Creature *attacker, float damage, ServerUpdates &);
// Host. World::applyHit: a damaging hit on someone reviving an ally sets that revive back.
void struck(World &, Creature &target, float damage);
// Host. A healing-stream pulse reaching a downed ally (WollayArts): revive progress.
bool mend(World &, Creature &patient, Creature &caster, const plasma::Vector<3,Fixed> &splash, ServerUpdates &);
// Every creature's step (WorldUpdate), before legacy::tick.
void tick(World &, Creature &, int milliseconds, ServerUpdates &);
// Host. Interactions ReviveHold and GiveIn.
void command(World &, Creature &actor, const Interaction &, ServerUpdates &);
// Everyone. A Signal buff (the host applies its own at once).
void receive(World &, const BuffPacket &);
// Holds a downed body where it lies (also on the host after a client's entity update).
void lockPosition(World &, Creature &);

#ifndef CUBE_SERVER
// Client, R. The downed player's own prompt and give-in hold, or a reviver's hold on a downed
// ally within reach. True when it owns R this frame (the prompt is m_livingInteractionHint).
bool controls(GameController &,bool held,int milliseconds,bool available,bool pressed=false);
bool decisionOpen();
void closeDecision();
bool decisionKey(GameController &,unsigned char key);
void decisionClick(GameController &);
void drawDecision(GameController &);
// The local player is reviving someone: no walking this frame.
bool holdsStill(GameController &);
// The local player is down (or waiting for the host's verdict): R does not respawn.
bool blocksRespawn(GameController &);
// The revive ring over a downed creature (GameControllerRender's creature pass).
void draw(GameController &, Creature &, const plasma::Matrix<float> &view);
#endif
} }
