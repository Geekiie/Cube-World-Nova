// 2.2.15 enemy tactics memory (FoeTactics.h). Host only: never saved and never sent. A plain struct so
// Creature.h can hold it without pulling in the tactics code.
#pragma once
#include "plasma/Vector.h"
#include "cube/Fixed.h"
#include "cube/FrontierDuty.h"

namespace cube {
namespace foe {

struct Mind {
    int chargeAbility = 0, chargeTime = 0;
    float lastCharge = 0.f;
    bool chargeFlashed = false;
    frontier::Duty frontierDuty = frontier::Duty::Native; // host only, in the padding before poseGesture
    int poseGesture = 0, poseLead = 0, poseArt = 0; // client-only scripted body animation
    float poseForce = 1.f;
    long long poseStart = 0;
    unsigned char phase = 0;       // foe::Phase
    unsigned char family = 0xff;   // foe::Family, 0xff until first resolved
    unsigned char special = 0;     // foe::Special chosen for this creature
    unsigned char step = 0;        // the special's own step
    unsigned char hitsLeft = 0;    // hits left in the current string
    unsigned char hitIndex = 0;    // hit number inside the string
    unsigned char bossPhase = 0;   // 0, 1, 2 (crossed 66 % and 33 % health)
    unsigned char flags = 0;       // foe::Flag bits
    int phaseMs = 0, phaseLen = 0; // time in the phase and its planned length
    int gapMs = 0;                 // wait before the next hit of a string
    int specialCd = 0;             // until the special may start
    int evadeCd = 0, guardCd = 0;  // reaction cooldowns
    int rescanMs = 0;              // until targets are scored again
    int focusLockMs = 0;           // a fresh target switch holds for this long
    int tauntMs = 0;               // taunt left from m_taunter
    int lastAbilityTime = 0;       // timeSinceAbility seen last tick (paced mode counts new attacks)
    int swingTime = 0;             // the last watched swing of the target (for one reaction per swing)
    int sinceEngage = 0;           // ms since this fight began
    long long focus = 0;           // the target chosen by scoring (0: Alpha's aggro choice)
    long long taunter = 0;
    long long swinger = 0;
    unsigned char swingAbility = 0;
    unsigned char lastAbility = 0;
    float orbit = 1.f;             // strafing direction around the target
    float slot = 0.f;              // preferred bearing around the target (radians), packs surround
    float hurt = 0.f;              // damage taken lately (decays), share of max health
    float hurtWindup = 0.f;        // damage taken during the current wind-up, share of max health
    float baseDamage = 0.f, baseSpeed = 0.f; // multipliers before an enrage (0: not enraged)
    unsigned rng = 0;
    plasma::Vector<3, Fixed> mark{0, 0, 0}; // a special's locked spot
    float dirX = 0.f, dirY = 0.f;           // a special's locked heading
    plasma::Vector<3, Fixed> hazard{0, 0, 0}; // a lingering spit pool
    int hazardMs = 0, hazardTick = 0;
    int regroupMs = 0;                      // until allies are looked for again
    int parryMs = -1;                       // a parry timed to the target's swing starts in this long
    struct Threat {
        long long id = 0;
        float recent = 0.f; // damage share dealt to this creature lately (decays)
        bool healer = false;
    };
    Threat threat[4];
    // 2.2.16 fighting styles (FoeTactics.inl Style): the race's style, its own timers and flags.
    unsigned char style = 0xff;    // foe::StyleId, 0xff until resolved
    unsigned char flags2 = 0;      // foe::Flag2 bits
    unsigned char primary = 0;     // the style's first special (a second one alternates with it)
    float lastHurt = 0.f;          // m.hurt after last tick's decay (a fresh hit shows as a rise)
    int hopMs = 0;                 // until the next hop or zig-zag turn
    int reactCd = 0;               // until the next reaction to a hit
    int dashCd = 0;                // until the next dash, roll or blink (long: dashes are rare)
    // 2.2.18 (FoeTelegraph.h): stun windows, the slow mend out of combat, a boss's arena.
    int staggerTotal = 0;          // the stun window last opened (ms)
    int staggerRecentMs = 0;       // a new stun window this soon after the last one is shorter
    int calmMs = 0;                // out of combat this long (the mend starts after 5 s)
    int arenaGoneMs = 0;           // the quarry has been outside the arena this long
    int tellMs = 0;                // the native telegraph's mark clock
    float arenaR = 0.f;            // a boss's arena radius round arena (0: none; keepers use their den)
    plasma::Vector<3, Fixed> arena{0, 0, 0};
    bool markedBoss = false;       // tell::markBoss: a creature the dungeon code made a boss
    bool staggered = false;        // a stun window just opened: FoeTactics resumes in a recovery
    // 2.2.18b (FoeSpeed.h): the walking speed worked out from the creature's kind and level, and what it was
    // worked out from (a cache on every peer; recomputed when one of them changes).
    float pace = 0.f;
    int paceRace = 0, paceLevel = -1;
    unsigned paceKey = 0;
    // 2.2.19 (FoeArts.h): area attacks are rare (one shared clock), and the curated abilities ("arts").
    int aoeCd = 0;                 // until this creature may use an area attack again
    unsigned char art = 0;         // foe::arts::Art (0: none)
    bool surfaceSpecial = false;   // authored guild or camp signature owns imported native special slots
    unsigned char artAlt = 0;      // a second art it alternates with (0: none)
    unsigned char artNow = 0;      // the art running (Art phase)
    unsigned char artStep = 0;     // its own step
    int artCd = 0;                 // until an art may start
    int artMs = 0, artLen = 0;     // time into the running art, and how long it holds the body
    int artAux = 0;                // a running art's own counter
    plasma::Vector<3, Fixed> artMark{0, 0, 0};
    float artDirX = 0.f, artDirY = 1.f;
    long long artTarget = 0;       // the creature a tether or a flank is aimed at
    int hasteMs = 0;               // a rally horn or a pack howl: shorter waits and recoveries
    int wardMs = 0;                // a ward (totem, drones, a braced shell): it takes less damage while it lasts
    float wardShare = 0.f;         // the share of each blow it gives back
    float hpSeen = -1.f;           // health last tick (the ward's refund)
    int backstabMs = 0;            // out of its smoke: the next blow within this window is a backstab
    unsigned packCall = 0;         // host clock at the last call made or answered
};

}
}
