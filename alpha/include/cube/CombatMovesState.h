// 2.2.15: per-creature state of the dash, the parry, the guard and the sneak key (CombatMoves.h).
// It lives in Creature::m_moves; it is neither networked nor saved. Clocks are World::getClock().
#pragma once

namespace cube {
namespace combat_moves {
struct State {
    int dashMs = 0;              // drive remaining (milliseconds)
    int dashCooldownMs = 0;      // until the next dash
    int dashAt = -1000000;       // clock when the last dash started
    float dashX = 0.f, dashY = 0.f; // its horizontal direction (unit)
    bool airDashUsed = false;    // one dash per airtime
    bool keySneak = false;       // the sneak key started AbilitySneak (not the rogue skill)
    int parryAt = -1000000;      // clock when the current parry started
    int parryWindowMs = 0;       // its window
    bool parryLanded = false;    // the current parry caught a hit
    int parriedAt = -1000000;    // clock of the last parry that landed
    int guardHitAt = -1000000;   // clock of the last blocked hit (the guard regenerates after a pause)
    int blockAt = -1000000;      // clock when the block was raised (perfect block)
    // 2.2.16
    int parryCooldownMs = 0;     // until the next parry may start (no spamming)
    int flashAt = -1000000;      // clock of the last landed parry seen on this creature (the white flash)
    bool sneakLatched = false;   // the sneak keys were let go while sneaking: it holds until the creature moves
    int sneakReleasedMs = 0;     // since they were let go
    // 2.2.17: a short driven step (a ranged sidestep / backstep shot, the air backflip's drift)
    int hopMs = 0, hopTotal = 0;
    float hopX = 0.f, hopY = 0.f, hopSpeed = 0.f;
    // Patch 729: a dash (1) or a roll (2) pressed during an attack's strike, waiting to come out
    int evadeQueued = 0, evadeQueuedAt = -1000000;
    float evadeX = 0.f, evadeY = 0.f; // its direction (world, horizontal; a roll's whole velocity direction)
};
}
}
