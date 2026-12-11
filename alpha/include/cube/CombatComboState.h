// 2.2.15: per-creature state of the weapon combo chains (CombatCombos.h). It lives in
// Creature::m_combo on the client that drives the creature (the local player; an enemy on the host if
// combat-ai uses combo::chainAttack). It is neither networked nor saved: remote clients see only
// EntityData::currentAbility (the combo move ids 160-199) and timeSinceAbility.
#pragma once

namespace cube {
namespace combo {
struct State {
    int step = 0;              // next step of the weapon's chain (0 = opener)
    int done = 0;              // steps landed in a row in this chain (for the right-button follow-up)
    int family = -1;           // the weapon family the chain belongs to (a weapon change restarts it)
    int idleMs = 100000;       // since the last move could be cancelled (chain resets after ChainResetMs)
    int bufferMs = 0;          // a left-button press waiting for the current move's cancel point
    int heldMs = 0;            // how long the left button has been held
    bool leftWas = false;      // the left button last frame
    unsigned char move = 0;    // the ability this driver started last (0 = none)
    bool rollQueued = false;   // the left button was pressed during a roll
    int sinceRoll = 100000;    // since the last roll ended
    unsigned int rollWas = 0;  // rollTime last frame
    int airMs = 0;             // how long the creature has been off the ground
    int airHits = 0;           // aerial strikes this airtime
    bool fromSneak = false;    // the move in progress started from sneaking (rogue backstab)
    bool riposte = false;      // the move in progress is a riposte (guaranteed critical)
    float scale = 1.0f;        // the local damage factor of the move in progress (ranged/spell steps)
    unsigned char scaleAbility = 0; // ... which ability it belongs to
    float followBonus = 1.0f;  // a right-button skill started straight out of a chain hits harder
    int followMs = 0;          //   for this long
    int usedDash = -1;         // the dash (m_moves.dashAt), parry (parriedAt) and blocked hit (guardHitAt)
    int usedParry = -1;        //   a branch has already answered: one dash, one dash attack
    int usedGuard = -1;
    unsigned char lastAbility = 0; // currentAbility last frame (to see a skill begin)
    int lastTime = 0;          // timeSinceAbility last frame
    // 2.2.17
    bool launchJumped = false; // the held launcher already jumped after its foe
    int lastHop = -100000;     // clock of the last ranged sidestep / backstep shot
    // 2.2.18
    int prevDir = 0;                // the key the last string step was made with (combo::Direction)
    unsigned char prevMove = 0;     // the last melee move, whose guard the next strike flows from
    unsigned char spellKind = 0;    // the kind of spell the step in progress casts (combo::SpellKind) ...
    unsigned char spellAbility = 0; //   ... for this ability
    int cutMs = 0;                  // a spell step may give way at this time since its ability began ...
    unsigned char cutAbility = 0;   //   ... for this ability
    // 2.2.19: the ranged tempos (CombatCombos.h tempoBeat): a beat's pause before the next may start, and a
    // charged beat's extra windup (Creature::anticipationTime adds it to this ability while it runs).
    int restMs = 0;
    int chargeMs = 0;
    unsigned char chargeAbility = 0;
};
}
}
