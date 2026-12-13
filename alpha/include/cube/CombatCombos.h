// 2.2.15 weapon combos: the player's attack chains per weapon kind and class, and the ways a chain
// branches. The player: "there should be different hit combos for each class for each weapon, and depending
// on what you do, it should change how the combo continues ... It feels like you do like 2-3 hits,
// and then theres just a big gap of slow that feels really rigid ... it shouldnt feel forced, it
// should flow through the animations. I want it where you could do 1 or 2 attacks, but if you dash a
// direction and then attack quickly after, it continues the attack in a different way, or rolling".
//
// Alpha: each weapon alternates two or three abilities (Creature::nextAttackSkill); a strike that
// misses ends the combo and plays the whole half-second hold before the next swing; the two-handed
// chain ends in an 800 ms windup. Here:
// - Melee chains are combo moves, ability ids 160-230. They travel in EntityData::currentAbility like
//   any ability, so every client animates them; their timings come from the table below (scaled by
//   tempo and attack speed like Alpha's) and are the same on every client. Each step can be cut at
//   its cancel point (the end of the strike) by the next press, a dash, a roll or the right button;
//   a press made early is buffered. The finisher plays out its follow-through (a short recovery
//   lock), then the chain starts over. Tapping and holding the left button pick different finishers.
// - Ranged and spell chains keep Alpha's abilities (their projectile code is untouched) and start
//   later steps part-way into the draw or the windup (as Alpha's instant-fire buff does), each with a
//   damage factor that keeps the damage per second close to Alpha's.
// - Branches: an attack within 380 ms of a dash (forward lunge, side sweep, back-step counter /
//   strafing and back-step shots / point-blank kick), after a roll (rising strike), in the air (aerial
//   strike, then a slam), after a landed parry (riposte), out of a shield block or after blocking a
//   hit (shield bash), and the right button's skill straight out of a chain (a stronger follow-up).
// - Class flavour: rogue backstab (from behind or out of sneaking) and flurries; warrior cleaves and
//   shield work; rangers kick at point blank; mages mix bolts and close bursts.
// Damage is decided where the attack runs (the attacker's own client for a player, as in Alpha), so
// the local-only parts (backstab, follow-up, ranged step factors) never need to travel.
// State: Creature::m_moves (combat-movement's dash/parry/guard clocks, read only here) and
// Creature::m_combo (CombatComboState.h). Neither is networked or saved.
#pragma once
#include "cube/BulletPacket.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/Item.h"
#include "cube/StarterKit.h" // patch 725: the knotted club is the starting greatsword
#include "plasma/Vector.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace combo {

// The combo moves (ability ids). 160-199 belong to this file.
enum MoveId : unsigned char {
    First = 160,
    Slash1 = 160, Slash2 = 161, Slash3 = 162, Chop = 163, Cleave = 164, BladeFlurry = 165,
    ShieldChain = 166, ShieldBash = 167,
    Pierce1 = 170, Pierce2 = 171, Pierce3 = 172, Pierce4 = 173, DaggerFlurry = 174, Eviscerate = 175,
    Jab1 = 176, Jab2 = 177, Hook = 178, SpinKick = 179,
    Sweep1 = 180, Sweep2 = 181, Thrust = 182, Whirl = 183, Sunder = 184,
    HeavySweep = 185, HeavySwing = 186, HeavySpin = 187, HeavyThrust = 188, Earthsplitter = 189,
    DashLunge = 190, SweepLeft = 191, SweepRight = 192, BackstepCounter = 193, RisingStrike = 194,
    AerialStrike = 195, AerialSlam = 196, Riposte = 197, PointBlankKick = 198,
    // 2.2.16: the roll's follow-up (weak, ends the string).
    RollStrike = 199,
    // 2.2.17 (the player: "You cant really tell a different between them. Like left and right attacks should
    // obviously be mirrored versions of each other, backward I feel like should be upward swings of some
    // kind, maybe you could knock your enemy up depending on the string of attacks, forward should hit
    // normally or downward. There should also be air/jump attacks as well, that also have different
    // versions depending on direction"): the directional strings' own moves, each with its own motion
    // (ComboPoses.inl; 2.2.16's stabs, guard cuts and wide cuts reused the chain's poses and are gone;
    // their ids are reused). Forward: a lunging thrust, an overhead chop down, a leaping slam. Back:
    // rising cuts (the second rises from the other side) and a launcher. Left / right: mirrored
    // horizontal sweeps (a high one, a low one) and a turning sweep, each travelling that way. Air: a
    // slash, a forward dive, a backflip cut, mirrored spins; the landing's recovery.
    FwdThrust = 168, FwdChop = 169, FwdSlam = 200, RiseCut = 201, RiseDiagLeft = 202, Launcher = 203,
    ArcLeft = 204, ArcRight = 205, ShieldRush = 206, ArcLeftLow = 207, ArcRightLow = 208, SpinLeft = 209,
    SpinRight = 210, AirSlash = 211, AirDive = 212, AirRise = 213, AirSpinLeft = 214, AirSpinRight = 215,
    AirLand = 216,
    // 2.2.18 (the player: "Each attack is supposed to flow into the next one regardless of where I am in the
    // string ... If I'm on attack 2 and I switch to holding back for attack 3, that back attack 3 should
    // be different than if I was holding left attack 2 before attack 3"): the strikes of the transition
    // strings (transitionStep). Every one starts where a guard leaves the weapon and ends in a guard
    // (Guard, endGuard), so a string flows from one strike into the next. 202 (2.2.17's second rising cut)
    // is the rising diagonal travelling left; 217 its mirror. The falling diagonals, the two rising
    // crescents (the back finisher of a string that did not hold back: only a back-held string ends in
    // the launcher) and the heavy chop (a finisher with no hop).
    RiseDiagRight = 217, FallDiagLeft = 218, FallDiagRight = 219, CrescentLeft = 220, CrescentRight = 221,
    HeavyChop = 222,
    // 2.2.20: the forward air cut (a tap holding forward in the air): pitched ahead, it strikes in the air
    // and does not plunge. Only a held press holding forward dives (AirDive), and that one gently.
    AirLunge = 223,
    // First draw, then a continuous six-cut cycle. The wheel is optional.
    GreatCross = 224, GreatReturn = 225, GreatBreaker = 226, GreatReap = 227,
    GreatWheel = 228, GreatBackhand = 229, GreatCascade = 230,
    Last = GreatCascade
};
// The case labels of every move that strikes, for the ability switches (WorldUpdate's melee block).
// AirLand (216) is a recovery with no strike and is left out.
#define NOVA_COMBO_CASES                                                                                  \
    case 160: case 161: case 162: case 163: case 164: case 165: case 166: case 167: case 170: case 171:  \
    case 172: case 173: case 174: case 175: case 176: case 177: case 178: case 179: case 180: case 181:  \
    case 182: case 183: case 184: case 185: case 186: case 187: case 188: case 189: case 190: case 191:  \
    case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 168: case 169: case 199: \
    case 200: case 201: case 202: case 203: case 204: case 205: case 206: case 207: case 208: case 209: \
    case 210: case 211: case 212: case 213: case 214: case 215: case 217: case 218: case 219: case 220: \
    case 221: case 222: case 223: case 224: case 225: case 226: case 227: case 228: case 229: case 230

enum MoveFlag : unsigned char {
    Spin = 1,     // hits all round the attacker
    Crit = 2,     // always a critical hit
    Plunge = 4,   // an aerial slam: falls, and strikes when it lands
    Finisher = 8, // ends the chain; its follow-through can't be cut before the lock passes
    Aerial = 16,  // made in the air: carries no forward step
    // 2.2.17
    Juggle = 32,  // keeps a foe that is already in the air aloft (airLift)
    Spike = 64,   // drives a foe that is in the air down to the ground
    Paced = 128   // the weapon family sets its tempo and weight (pace, might)
};

// Timings are Alpha-style base milliseconds at tempo 1 (divided by tempo x attack speed): windup (a),
// strike (s), follow-through (h); lock: the part of the follow-through a finisher keeps; travel: how
// long the strike carries the attacker forward (Alpha: 200 ms for every melee attack). damage is the
// damageScale (Alpha: 1 for a slash, 2 for a two-handed sweep); knock as Creature::knockback; lift
// the upward push (a launch); stun the stun chance passed to attackCreature; reach in widths of the
// attacker and forward the share of a width the strike centre sits ahead (Alpha's slashes: 2, 1).
struct Move {
    unsigned char id;
    short a, s, h, lock, travel;
    float damage, knock, lift, stun, reach, forward;
    unsigned char hits, flags;
    int pose;
};

inline const Move *find(int ability)
{
    if (ability < First || ability > Last)
        return nullptr;
    //                   id   a    s    h  lock travel dmg  knock lift stun reach fwd  hits flags  pose
    static const Move table[] = {
        // One-handed (sword, axe, mace, dual): right slash, left slash, backhand, then a finisher.
        {Slash1,        160, 170, 220,   0, 160, 0.75f,  5.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightSlash},
        {Slash2,        110, 170, 220,   0, 160, 0.75f,  5.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationLeftSlash},
        {Slash3,        120, 160, 220,   0, 160, 0.80f,  5.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightBackhand},
        {Chop,          200, 200, 300, 150, 200, 1.50f, 10.f, 0.f, 0.15f, 2.2f, 1.1f, 1, Finisher, AnimationOverheadChop},
        {Cleave,        260, 260, 320, 160, 120, 2.00f, 12.f, 0.f, 0.f,  2.6f, 0.2f, 1, Finisher | Spin, AnimationComboCleave},
        {BladeFlurry,   120, 300, 200,  80, 200, 0.55f,  4.f, 0.f, 0.f,  2.0f, 1.0f, 3, Finisher, AnimationCrossedWeaponSweep},
        // Shield and one-handed: two slashes, a shield punch, the finisher; the bash out of a block.
        {ShieldChain,   120, 160, 220,   0, 160, 0.70f,  9.f, 0.f, 0.25f, 1.8f, 1.0f, 1, 0, AnimationComboShieldBash},
        {ShieldBash,     60, 160, 240, 100, 220, 1.00f, 14.f, 2.f, 0.6f, 1.9f, 1.0f, 1, 0, AnimationComboShieldBash},
        // Daggers: four quick piercing strikes, then a three-hit flurry (tap) or a lunge (hold).
        {Pierce1,        80, 130, 180,   0, 140, 0.80f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationLeftBackhand},
        {Pierce2,        70, 130, 180,   0, 140, 0.80f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightBackhand},
        {Pierce3,        60, 120, 160,   0, 120, 0.70f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightStab},
        {Pierce4,        60, 120, 160,   0, 120, 0.70f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationLeftStab},
        {DaggerFlurry,  100, 300, 200,  60, 200, 0.60f,  6.f, 0.f, 0.f,  2.0f, 1.0f, 3, Finisher, AnimationCrossedWeaponSweep},
        {Eviscerate,    140, 220, 200, 120, 320, 2.10f,  8.f, 0.f, 0.f,  2.1f, 1.2f, 1, Finisher, AnimationAmbush},
        // Fists: jab, jab, hook, a spinning kick (tap) or a rising uppercut (hold).
        {Jab1,           50, 110, 160,   0, 120, 0.90f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightStab},
        {Jab2,           50, 110, 160,   0, 120, 0.90f,  3.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationLeftStab},
        {Hook,           70, 130, 180,   0, 140, 1.00f,  5.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationRightBackhand},
        {SpinKick,       90, 260, 220,  80, 120, 1.90f, 12.f, 0.f, 0.f,  2.6f, 0.6f, 1, Finisher, AnimationKick},
        // Longsword: sweeps right and left, a thrust, then a two-hit whirl (tap) or a sundering chop (hold).
        {Sweep1,        110, 200, 200,   0, 160, 0.90f,  7.f, 0.f, 0.f,  2.2f, 1.0f, 1, 0, AnimationRightSweep},
        {Sweep2,        130, 200, 200,   0, 160, 0.90f,  7.f, 0.f, 0.f,  2.2f, 1.0f, 1, 0, AnimationLeftSweep},
        {Thrust,        120, 160, 200,   0, 200, 0.90f,  6.f, 0.f, 0.f,  2.4f, 1.4f, 1, 0, AnimationPerforate},
        {Whirl,         160, 320, 240, 100, 120, 0.85f, 10.f, 0.f, 0.f,  2.2f, 0.0f, 2, Finisher | Spin, AnimationSwirlStrike},
        {Sunder,        220, 220, 300, 140, 200, 2.00f, 11.f, 0.f, 0.2f, 2.4f, 1.2f, 1, Finisher, AnimationOverheadChop},
        // Two-handed (greatsword, greataxe, greatmace): a heavy sweep, a swing, a spin, then a thrust
        // (tap) or the earthsplitter (hold). Wide and heavy, slower than the rest.
        {HeavySweep,    320, 260, 260,   0, 200, 1.15f,  8.f, 0.f, 0.f,  2.4f, 0.8f, 1, 0, AnimationTwoHandedSweep},
        {HeavySwing,    150, 220, 160,   0, 200, 0.75f,  6.f, 0.f, 0.f,  2.0f, 1.0f, 1, 0, AnimationTwoHandedSwing},
        {HeavySpin,     200, 320, 240,   0, 160, 1.00f, 10.f, 0.f, 0.f,  2.2f, 0.0f, 1, Spin, AnimationTwoHandedSpin},
        {HeavyThrust,   260, 260, 300, 160, 200, 1.60f, 12.f, 0.f, 0.3f, 2.4f, 1.4f, 1, Finisher, AnimationTwoHandedThrust},
        {Earthsplitter, 420, 240, 360, 180, 120, 2.20f, 14.f, 4.f, 0.4f, 2.6f, 0.9f, 1, Finisher, AnimationComboSlam},
        // Branches (any melee weapon; the pose follows the weapon, see pose()).
        {DashLunge,      90, 220, 220,  60, 320, 1.30f, 10.f, 0.f, 0.f,  2.2f, 1.4f, 1, 0, AnimationPerforate},
        {SweepLeft,      80, 220, 220,   0,  80, 1.00f,  9.f, 0.f, 0.f,  2.8f, 0.3f, 1, 0, AnimationLeftSweep},
        {SweepRight,     80, 220, 220,   0,  80, 1.00f,  9.f, 0.f, 0.f,  2.8f, 0.3f, 1, 0, AnimationRightSweep},
        {BackstepCounter,60, 160, 200,   0,   0, 0.90f, 14.f, 0.f, 0.f,  2.6f, 1.6f, 1, 0, AnimationRightStab},
        {RisingStrike,   70, 220, 260,  80, 160, 1.20f,  4.f, 14.f, 0.f, 2.0f, 1.0f, 1, 0, AnimationComboRising},
        {AerialStrike,   60, 200, 160,   0,   0, 0.85f,  6.f, 3.f, 0.f,  2.2f, 0.6f, 1, Aerial | Spin, AnimationComboAerial},
        {AerialSlam,    120, 260, 300, 120,   0, 1.60f, 10.f, 2.f, 0.2f, 2.8f, 0.4f, 1, Aerial | Plunge, AnimationComboSlam},
        {Riposte,        50, 150, 240,   0, 150, 2.20f, 10.f, 0.f, 0.5f, 2.2f, 1.0f, 1, Crit, AnimationRightBackhand},
        {PointBlankKick, 60, 240, 200,  60, 120, 1.00f, 16.f, 3.f, 0.f,  2.6f, 0.8f, 1, 0, AnimationKick},
        // 2.2.16: the roll's follow-up: a light rising cut that ends the string (the player: "we shouldnt have
        // the roll based attack follow ups very strong or continue into more strings").
        // 2.2.18: no launch (the player: "When I said I wanted holding back to knock enemies up, I didn't mean
        // like every attack should do that").
        {RollStrike,     70, 200, 300, 120, 120, 0.55f,  4.f, 0.f, 0.f,  2.0f, 1.0f, 1, Finisher, AnimationComboRising},
        {ShieldRush,    140, 220, 300, 140, 320, 1.30f, 15.f, 2.f, 0.35f, 2.0f, 1.1f, 1, Finisher, AnimationComboShieldBash},
        // 2.2.17 directional strings (directionalStep) and air strings (aerialStep), one-handed base
        // timings: the family's pace and might scale them (Paced; a dagger is quicker, a two-hander
        // slower and heavier). Each string, tapped and landing, gives about 2.6 damage units a second
        // at pace 1, like the weapon's own chain. Forward: thrust, chop (spikes a foe in the air), slam.
        {FwdThrust,     110, 150, 200,   0, 240, 0.70f,  6.f, 0.f, 0.f,  2.5f, 1.5f, 1, Paced, AnimationNovaCombo},
        {FwdChop,       150, 160, 220,   0, 160, 0.85f,  5.f, 0.f, 0.05f, 2.2f, 1.1f, 1, Paced | Spike, AnimationNovaCombo},
        {FwdSlam,       240, 200, 320, 160, 240, 1.60f,  9.f, 0.f, 0.25f, 2.7f, 0.9f, 1, Paced | Spike | Finisher, AnimationNovaCombo},
        // Back: rising cuts (2.2.18: they no longer pop a grounded foe up; they keep one that is already
        // in the air aloft), then the launcher, only as the finisher of a string held back (lift 16: about
        // four blocks up for a man-sized foe, under a second in the air; a bigger one barely leaves the
        // ground).
        {RiseCut,       120, 170, 220,   0,  60, 0.75f, 3.5f, 0.f, 0.f,  2.2f, 1.0f, 1, Paced | Juggle, AnimationNovaCombo},
        {RiseDiagLeft,  125, 175, 220,   0,  60, 0.78f, 4.f, 0.f, 0.f,  2.3f, 1.0f, 1, Paced | Juggle, AnimationNovaCombo},
        {Launcher,      200, 200, 320, 140, 100, 1.40f, 1.5f, 16.f, 0.f, 2.3f, 1.1f, 1, Paced | Juggle | Finisher, AnimationNovaCombo},
        {RiseDiagRight, 125, 175, 220,   0,  60, 0.78f, 4.f, 0.f, 0.f,  2.3f, 1.0f, 1, Paced | Juggle, AnimationNovaCombo},
        // 2.2.18 transition strikes: the falling diagonals (from a high guard down across the body, and
        // a foe in the air is driven down), the rising crescents (a back finisher that throws the foe
        // away instead of up) and the heavy chop (a finisher straight down, no hop).
        {FallDiagLeft,  130, 170, 220,   0, 120, 0.80f,  6.f, 0.f, 0.f,  2.5f, 0.9f, 1, Paced | Spike, AnimationNovaCombo},
        {FallDiagRight, 130, 170, 220,   0, 120, 0.80f,  6.f, 0.f, 0.f,  2.5f, 0.9f, 1, Paced | Spike, AnimationNovaCombo},
        {CrescentLeft,  200, 230, 320, 150, 100, 1.45f, 13.f, 0.f, 0.05f, 2.8f, 0.8f, 1, Paced | Finisher, AnimationNovaCombo},
        {CrescentRight, 200, 230, 320, 150, 100, 1.45f, 13.f, 0.f, 0.05f, 2.8f, 0.8f, 1, Paced | Finisher, AnimationNovaCombo},
        {HeavyChop,     230, 200, 330, 160, 160, 1.60f, 10.f, 0.f, 0.25f, 2.5f, 1.1f, 1, Paced | Finisher | Spike, AnimationNovaCombo},
        // Left / right: sweeps travelling that way (sidePush bends the knockback with them), a turn.
        {ArcLeft,       120, 180, 220,   0, 100, 0.75f,  7.f, 0.f, 0.f,  2.7f, 0.6f, 1, Paced, AnimationNovaCombo},
        {ArcRight,      120, 180, 220,   0, 100, 0.75f,  7.f, 0.f, 0.f,  2.7f, 0.6f, 1, Paced, AnimationNovaCombo},
        {ArcLeftLow,    110, 180, 220,   0,  80, 0.75f,  7.f, 0.f, 0.f,  2.7f, 0.5f, 1, Paced, AnimationNovaCombo},
        {ArcRightLow,   110, 180, 220,   0,  80, 0.75f,  7.f, 0.f, 0.f,  2.7f, 0.5f, 1, Paced, AnimationNovaCombo},
        {SpinLeft,      160, 300, 280, 140, 120, 1.50f, 12.f, 0.f, 0.f,  2.8f, 0.2f, 1, Paced | Finisher | Spin, AnimationNovaCombo},
        {SpinRight,     160, 300, 280, 140, 120, 1.50f, 12.f, 0.f, 0.f,  2.8f, 0.2f, 1, Paced | Finisher | Spin, AnimationNovaCombo},
        // Air: each juggles a foe already in the air; the dive plunges and strikes as it lands; the
        // backflip cut launches; the landing (no strike) is the recovery of an air string.
        {AirSlash,       70, 180, 160,   0,   0, 0.80f,  5.f, 0.f, 0.f,  2.3f, 0.7f, 1, Paced | Aerial | Juggle, AnimationNovaCombo},
        {AirDive,       120, 220, 300, 140, 150, 1.50f,  9.f, 0.f, 0.2f, 2.6f, 0.8f, 1, Paced | Aerial | Plunge | Finisher | Spike, AnimationNovaCombo},
        // 2.2.18: the backflip cut keeps a juggled foe up, no longer launching one from the ground.
        {AirRise,        80, 260, 200,   0,   0, 0.90f,  3.f, 0.f, 0.f, 2.3f, 0.8f, 1, Paced | Aerial | Juggle, AnimationNovaCombo},
        {AirSpinLeft,    70, 240, 180,   0,   0, 0.85f,  7.f, 0.f, 0.f,  2.6f, 0.3f, 1, Paced | Aerial | Spin | Juggle, AnimationNovaCombo},
        {AirSpinRight,   70, 240, 180,   0,   0, 0.85f,  7.f, 0.f, 0.f,  2.6f, 0.3f, 1, Paced | Aerial | Spin | Juggle, AnimationNovaCombo},
        {AirLand,        20,   0, 130,   0,   0, 0.00f,  0.f, 0.f, 0.f,  1.0f, 0.0f, 1, Paced, AnimationNovaCombo},
        // Greatsword timing includes weight. Only a released button plays the hold.
        // Lower push on linking cuts keeps a normal target in the next arc.
        // Give the windups and strikes about one eighth more time. No pause at the links.
        // Base repeat times are 2898 ms held and 2268 ms tapped. Damage per cut is unchanged.
        {GreatCross,    248,306,340, 0,104, 1.29f,3.4f,0.f, .00f, 2.75f,1.0f, 1, 0,     AnimationNovaCombo},
        {GreatReturn,   130,298,340, 0,  0,  .92f,2.4f,0.f, .00f, 2.60f,1.0f, 1, Juggle,AnimationNovaCombo},
        {GreatBreaker,  186,334,340, 0, 74, 1.55f,4.2f,0.f, .15f, 2.65f,1.2f, 1, Spike, AnimationNovaCombo},
        {GreatReap,     140,302,340, 0,  0,  .94f,2.6f,0.f, .00f, 2.95f, .8f, 1, 0,     AnimationNovaCombo},
        {GreatWheel,    292,338,340, 0,  0, 1.17f,4.6f,0.f, .04f, 3.10f, .3f, 1, Spin,  AnimationNovaCombo},
        {GreatBackhand, 112,282,340, 0,  0,  .85f,2.5f,0.f, .00f, 2.80f,1.0f, 1, 0,     AnimationNovaCombo},
        {GreatCascade,  170,314,340, 0, 76, 1.17f,3.6f,0.f, .08f, 2.80f,1.1f, 1, 0,     AnimationNovaCombo},
        // Forward air cut with a short carry.
        {AirLunge,       90, 200, 180,   0, 100, 0.85f,  6.f, 0.f, 0.f,  2.5f, 1.0f, 1, Paced | Aerial | Juggle, AnimationNovaCombo},
    };
    for (const Move &move : table)
        if (move.id == ability)
            return &move;
    return nullptr;
}
inline bool greatCut(int id) { return id >= GreatCross && id <= GreatCascade; }
inline unsigned char greatStep(int previous, bool held)
{
    switch (previous) {
    case DashLunge: case SweepLeft: case SweepRight: case BackstepCounter:
    case GreatCross: case GreatCascade: return GreatReturn;
    case GreatReturn: return GreatBreaker;
    case GreatBreaker: return GreatReap;
    case GreatReap: return held ? GreatWheel : GreatBackhand;
    case GreatWheel: return GreatBackhand;
    case GreatBackhand: return GreatCascade;
    default: return GreatCross;
    }
}
// One buffered press. Discard it on an interrupt, and start fresh once the
// two hands have begun to settle back to guard after a deliberate pause.
constexpr int GreatCoastMs = 130;
inline int greatLinkTime(int anticipation, int strike) { return anticipation + strike; }
inline int greatQueue(int time, int link, int frameMs) {
    return (std::max)(260, link - time + (std::max)(50, frameMs * 2));
}
inline bool isMove(int ability) { return find(ability) != nullptr; }

// --- Weapon families -------------------------------------------------------------------------------
enum Family { Unarmed, OneHand, Shield, Dagger, Longsword, TwoHand, Bow, Crossbow, Boomerang, Wand, Staff,
              Bracelet, FamilyCount };

inline bool weaponIs(const Item &item, int id) { return item.category == ItemCategoryWeapon && item.id == id; }
// The family by the equipment alone (any client can tell it from EntityData).
inline int familyOf(const Creature::EntityData &d, bool caster)
{
    const Equipment &e = d.equipment;
    const bool armed = e.weaponRight.category == ItemCategoryWeapon;
    const int right = armed ? e.weaponRight.id : -1;
    if (caster || right == WeaponWand || right == WeaponStaff || right == WeaponBracelet)
        return right == WeaponWand ? Wand : right == WeaponStaff ? Staff : Bracelet;
    if (right == WeaponBow || weaponIs(e.weaponLeft, WeaponBow))
        return Bow;
    if (right == WeaponCrossbow || weaponIs(e.weaponLeft, WeaponCrossbow))
        return Crossbow;
    if (right == WeaponDagger)
        return Dagger;
    if (!armed || right == WeaponFist)
        return Unarmed;
    if (right == WeaponLongsword)
        return Longsword;
    if (right == WeaponBoomerang)
        return Boomerang;
    if (e.weaponRight.isTwoHanded())
        return TwoHand;
    if (weaponIs(e.weaponLeft, WeaponShield))
        return Shield;
    return OneHand;
}
inline int family(Creature &c) { return familyOf(c.m_entityData, c.isCaster()); }
inline bool melee(int family) { return family <= TwoHand; }
inline bool spell(int family) { return family >= Wand; }

inline bool pairedWeapons(const Creature::EntityData &d) {
    const auto blade=[](const Item &w){return w.category==ItemCategoryWeapon && w.id<=WeaponDagger;};
    return d.hostilityType==HostilityPlayer && blade(d.equipment.weaponRight) && blade(d.equipment.weaponLeft);
}
// Patch 760 (the player: "The 2 handed dagger attack string is really really shitty"): a traveler with a dagger in
// each hand. Patch 485's paired-blade sweeps (DualBladePose.h) drew every dagger strike as the same wide cut out
// of one ready guard; its ground string is now Alpha's own rogue rhythm, the dagger pierces from each hand in
// turn (AbilityRightDaggerPierce / LeftDaggerPierce: Alpha's backhands), quickening through the string, then a
// flurry of three pierces from alternate hands (tap) or Alpha's ambush lunge with both blades (held).
inline bool pairedDaggers(const Creature::EntityData &d)
{
    return d.hostilityType == HostilityPlayer && weaponIs(d.equipment.weaponRight, WeaponDagger) &&
           weaponIs(d.equipment.weaponLeft, WeaponDagger);
}

// The pose of a move for the renderer (GameControllerRender's ability switch): the branch moves take
// the weapon's own version of the motion.
inline int pose(const Creature::EntityData &d)
{
    const Move *move = find(d.currentAbility);
    if (!move)
        return AnimationNone;
    const int kind = familyOf(d, d.classType == ClassMage);
    switch (move->id) {
    // 2.2.17: the dash attacks forward and to a side take the directional strings' own motions
    // (ComboPoses.inl reads the move), so a dash left sweeps left exactly as the left string does.
    case DashLunge:
    case SweepLeft:
    case SweepRight:
        return melee(kind) ? AnimationNovaCombo : move->pose;
    // Patch 760: a pair of daggers pierces with Alpha's backhands (the flurry's beats: flurryBeat), and its
    // held finisher is Alpha's ambush.
    case Pierce1: case Pierce3:
        return pairedDaggers(d) ? AnimationLeftBackhand : move->pose;
    case Pierce2: case Pierce4:
        return pairedDaggers(d) ? AnimationRightBackhand : move->pose;
    case DaggerFlurry:
        if (pairedDaggers(d))
            return AnimationLeftBackhand;
        return pairedWeapons(d) ? AnimationNovaCombo : move->pose;
    case Eviscerate:
        if (pairedDaggers(d))
            return AnimationAmbush;
        return pairedWeapons(d) ? AnimationNovaCombo : move->pose;
    case BladeFlurry: case AerialStrike:
        return pairedWeapons(d)?AnimationNovaCombo:move->pose;
    case BackstepCounter:
        return kind == TwoHand ? AnimationTwoHandedThrust : AnimationRightStab;
    case Sunder:
        // 2.2.222: a longsword's held finisher is Alpha's own longsword lunge (Perforate: the blade drawn
        // back at the hip, then the flash forward), not an overhead chop.
        return kind == Longsword ? AnimationPerforate : move->pose;
    case Riposte:
        return kind == TwoHand ? AnimationTwoHandedSwing : melee(kind) ? AnimationRightBackhand : AnimationKick;
    case RollStrike:
        return kind == TwoHand ? AnimationTwoHandedSwing : move->pose;
    default:
        return move->pose;
    }
}
// Patch 760: the paired daggers' tapped finisher is three pierces from alternate hands (DaggerFlurry's three
// hits land at the start of each third of its strike, WorldUpdate). The renderer (GameControllerRender) draws
// each beat as a backhand of its own: the strike from the start of its beat, then for the last third of the beat
// the next hand cocks. Every client can tell this from EntityData alone.
inline void flurryBeat(Creature &c, int &animation, int &time)
{
    const auto &d = c.m_entityData;
    if (d.currentAbility != DaggerFlurry || !pairedDaggers(d))
        return;
    const int windup = c.anticipationTime(), strike = (std::max)(3, c.strikeTime());
    const int t = d.timeSinceAbility;
    if (t < windup)
        return; // the first beat's cock
    if (t >= windup + strike) {
        animation = AnimationLeftBackhand; // the third beat's follow-through
        return;
    }
    const int length = strike / 3;
    const int beat = (std::min)(2, (t - windup) / length);
    const int into = t - windup - beat * length;
    if (beat < 2 && into * 3 >= length * 2) {
        animation = beat == 0 ? AnimationRightBackhand : AnimationLeftBackhand;
        time = 0;
    } else {
        animation = beat == 1 ? AnimationRightBackhand : AnimationLeftBackhand;
        time = windup;
    }
}

// --- Timing ----------------------------------------------------------------------------------------
inline int scaled(Creature &c, int base)
{
    return (int)((float)base / (c.tempo() * c.m_entityData.multipliers.attackSpeed));
}
// 2.2.18 (the player: "The great sword attacks are way too fast for greatsword attacks"): the weapon class
// (style) a Paced move takes its weight from. 2.2.17 had one pace per family (a two-hander x1.4 on
// every phase: a 154 ms windup, a 400 ms cycle, nearly a sword's). Each class now has its own tempo per
// phase, grounded in Alpha's own ratios (CreatureStats: a sword slash winds up 100-300 ms, a two-handed
// sweep or thrust 800 ms with a 300 ms hold; a spin or slam 300 + 400): a great weapon winds up about
// three times a sword's, swings through 1.7-1.9 times slower, carries through a long follow-through and
// takes a short recovery before the next strike may start. Its hits are much heavier, so the damage per
// second stays near the class's own chain (2.2.15's table: sword 2.64, shield 2.57, dagger 3.9, fists
// 4.95, longsword 2.93, two-handed 2.09): might = target / 2.6 x cycle / 300 ms, where a string step's
// cycle is windup + strike + recovery (300 ms for the sword's sweep). The mace hits hardest and stuns
// most, the axe a little less, the greatsword reaches widest.
enum Style { StyleFists, StyleOneHand, StyleShield, StyleDagger, StyleLongsword, StyleGreatsword, StyleGreataxe,
             StyleGreatmace, StyleCount };
inline int styleOf(const Creature::EntityData &d)
{
    switch (familyOf(d, false)) {
    case Unarmed: return StyleFists;
    case Shield: return StyleShield;
    case Dagger: return StyleDagger;
    case Longsword: return StyleLongsword;
    case TwoHand: {
        const int id = d.equipment.weaponRight.id;
        // Patch 725 (the player, after patches 723 and 724 both rewrote the greatsword's string: "The greatsword
        // attack combo is still the same old one ... are you sure you're changing the warrior greatsword
        // attack combo?"): the warrior's starting "Greatsword" is the knotted club (StarterKit.h, 2.2.19:
        // "The club is already classified as a greatsword and is used like one"), which is a greatmace by
        // its id, so it played the mace's lift, sweep and smash and none of the greatsword's work ever
        // reached a new warrior. The knotted club fights as the greatsword it is offered as.
        if (id == WeaponGreatmace && starter::index(d.equipment.weaponRight) == starter::KnottedClub)
            return StyleGreatsword;
        if (id == WeaponGreatmace)
            return StyleGreatmace;
        if (id == WeaponGreataxe || id == WeaponIronPickaxe)
            return StyleGreataxe;
        return StyleGreatsword;
    }
    default: return StyleOneHand;
    }
}
inline int style(const Creature &c) { return styleOf(c.m_entityData); }
// windup, strike, hold: multipliers on a Paced move's base milliseconds; recover: ms after the strike
// before the next step may start (at tempo 1); might: damage; reach: the strike's reach; knock, stun:
// added weight; heavy: 0 light .. 1 heaviest, for the poses (how the swing eases, how far it cocks and
// carries through, how much the body is thrown after it).
struct Heft {
    float windup, strike, hold;
    short recover;
    float might, reach, knock, stun, heavy;
};
inline const Heft &heftOf(int style)
{
    static const Heft table[StyleCount] = {
        //  windup strike hold  recover might  reach  knock  stun   heavy
        {0.70f, 0.70f, 0.70f,   0, 1.33f, 0.88f, 0.85f, 0.00f, 0.00f}, // fists
        {1.00f, 1.00f, 1.00f,   0, 1.00f, 1.00f, 1.00f, 0.00f, 0.25f}, // one-handed
        {1.10f, 1.05f, 1.00f,   0, 1.06f, 0.95f, 1.10f, 0.03f, 0.30f}, // sword and shield
        {0.75f, 0.75f, 0.70f,   0, 1.12f, 0.92f, 0.80f, 0.00f, 0.00f}, // daggers
        {0.85f, 0.85f, 0.85f,   0, 0.96f, 1.10f, 1.00f, 0.00f, 0.15f}, // longsword (katana: quick, light)
        {3.00f, 1.70f, 2.20f,  90, 2.08f, 1.18f, 1.35f, 0.08f, 0.85f}, // greatsword
        {3.20f, 1.80f, 2.30f, 100, 2.20f, 1.12f, 1.40f, 0.12f, 0.92f}, // greataxe
        {3.40f, 1.90f, 2.40f, 110, 2.28f, 1.08f, 1.55f, 0.20f, 1.00f}, // greatmace
    };
    return table[style < 0 || style >= StyleCount ? StyleOneHand : style];
}
inline const Heft &heft(const Creature &c) { return heftOf(style(c)); }
// 2.2.17's names, kept for anyone reading them: the strike's pace and the damage weight.
inline float pace(const Creature &c) { return heft(c).strike; }
inline float might(const Creature &c) { return heft(c).might; }
// A move's timing (CreatureStats' anticipation, strike and hold) by phase, and its damage scale. The
// travel (the lunge) takes at most x1.25, so a heavy weapon does not glide forward through its windup.
enum Phase { PhaseWindup, PhaseStrike, PhaseHold, PhaseTravel };
// Patch 729 (the player: "the start-up for the next attack is so fast that I can attack in rapid succession if I
// attack, dash, attack, dash on repeat"): the attacks out of a dash or a roll had one-handed timings
// whatever the weapon (a greatsword's dash lunge wound up in 90 ms against its string's 420), so dashing
// between attacks skipped the weapon's whole weight. They now take the weapon's tempo too (their damage is
// unchanged: a quick weapon's stay quick, a great weapon's are as slow as its own swings).
inline bool weighed(const Move &move)
{
    switch (move.id) {
    case DashLunge: case SweepLeft: case SweepRight: case BackstepCounter: case RollStrike: return true;
    default: return (move.flags & Paced) != 0;
    }
}
inline int timing(Creature &c, const Move &move, int base, int phase = PhaseStrike)
{
    if (!weighed(move))
        return scaled(c, base);
    const Heft &h = heft(c);
    float k = phase == PhaseWindup ? h.windup : phase == PhaseHold ? h.hold
              : phase == PhaseTravel ? (std::min)(h.strike, 1.25f) : h.strike;
    // Patch 723 (the player: "Slow down the aerial greatsword attacks a tiny bit. They're really fast").
    // Patch 729: a little slower again (x1.12 to x1.2), to sit with the weight of the new ground string.
    if ((move.flags & Aerial) && phase != PhaseTravel && style(c) == StyleGreatsword)
        k *= 1.2f;
    return scaled(c, (int)((float)base * k + 0.5f));
}
inline float damage(Creature &c, const Move &move)
{
    return (move.flags & Paced) ? move.damage * heft(c).might : move.damage;
}
// The knockback of a combo strike (Creature::knockback): a heavier weapon throws further.
inline float knock(Creature &c, const Move &move)
{
    return (move.flags & Paced) ? move.knock * heft(c).knock : move.knock;
}
// The short recovery after a Paced strike before the next step (a great weapon's weight).
inline int recovery(Creature &c, const Move &move)
{
    // Patch 723: a greatsword takes a breath between its air cuts too.
    if ((move.flags & Paced) && (move.flags & Aerial) && !(move.flags & (Finisher | Plunge)) &&
        style(c) == StyleGreatsword)
        return scaled(c, 40);
    if (!(move.flags & Paced) || (move.flags & (Aerial | Finisher)))
        return 0;
    return scaled(c, heft(c).recover);
}
// When the current ability may give way to the next step: a combo move at the end of its strike
// (plus a finisher's lock, plus a little after a whiff); an Alpha ability the chain started when
// Alpha's own performAttack would allow the next one.
inline int cancelPoint(Creature &c)
{
    auto &e = c.m_entityData;
    if (const Move *move = find(e.currentAbility)) {
        if (move->id == RollStrike || move->id == AirLand)
            return c.attackDuration(); // 2.2.16: its whole follow-through (it ends the string); the landing
        // A continuous greatsword stroke hands over as the blade leaves the
        // target, on the same clock for an empty swing or a connected swing.
        if (greatCut(move->id))
            return greatLinkTime(c.anticipationTime(), c.strikeTime());
        // Other heavy weapons keep their recovery after the strike.
        int point = c.anticipationTime() + c.strikeTime() + timing(c, *move, move->lock, PhaseHold) +
                    recovery(c, *move);
        if (!c.m_strikeLanded)
            point += 80;
        return (std::min)(point, c.attackDuration());
    }
    int duration = c.attackDuration();
    // Polish: the chain's bow, crossbow or boomerang shot gives way at one fixed point, hit or miss (Alpha's
    // rule below cut the hold only while the hit combo ran, so the pace shifted as shots landed or missed).
    if (e.currentAbility == c.m_combo.move &&
        (e.currentAbility == AbilityShoot || e.currentAbility == AbilityThrowBoomerang))
        return duration - c.holdTime();
    // 2.2.18: a spell step of the caster rhythms (spellStep) may give way at its own point, a little
    // after its cast (rapid bangle bolts, a cut short beam).
    if (c.m_combo.cutMs > 0 && c.m_combo.cutAbility == e.currentAbility && e.currentAbility == c.m_combo.move)
        return (std::min)(duration, c.m_combo.cutMs);
    if (e.hitCombo != 0 && e.currentAbility != AbilityFireSwirl && e.currentAbility != AbilityWaterSwirl)
        duration -= c.holdTime();
    return duration;
}
// A dash or roll may cut the current move short (its follow-through), not a finisher's lock.
inline bool cancellable(Creature &c)
{
    const Move *move = find(c.m_entityData.currentAbility);
    if (!move)
        return false;
    const int t = c.m_entityData.timeSinceAbility;
    return t >= c.anticipationTime() + c.strikeTime() + timing(c, *move, move->lock, PhaseHold);
}
// The right button's skill may cut in (Creature::canCancelAbility), except in a finisher's lock.
inline bool locked(Creature &c)
{
    const Move *move = find(c.m_entityData.currentAbility);
    if (!move || !move->lock)
        return false;
    const int t = c.m_entityData.timeSinceAbility;
    const int strikeEnd = c.anticipationTime() + c.strikeTime();
    return t >= c.anticipationTime() && t < strikeEnd + timing(c, *move, move->lock, PhaseHold);
}
// The strike carries the attacker forward for the move's travel (WorldUpdate's lunge step).
inline bool lunging(Creature &c)
{
    const Move *move = find(c.m_entityData.currentAbility);
    if (!move || !move->travel) return false;
    const int travel = timing(c, *move, move->travel, PhaseTravel);
    if (greatCut(move->id)) {
        // Only step into a planted cut, leaving the other beats free to steer.
        const int remaining = c.anticipationTime() + c.strikeTime()/2 - c.m_entityData.timeSinceAbility;
        return remaining > 0 && remaining <= travel;
    }
    return c.m_entityData.timeSinceAbility < travel;
}
// Several hits over the strike (WorldUpdate's repeating strikes).
inline int hits(int ability)
{
    const Move *move = find(ability);
    return move ? move->hits : 1;
}

// --- Chains ----------------------------------------------------------------------------------------
enum { ChainResetMs = 700, BufferMs = 260, HoldMs = 250, DashWindowMs = 380, RollWindowMs = 420,
       ParryWindowMs = 900, GuardWindowMs = 700, GuardHoldMs = 120, FollowWindowMs = 450, FollowMs = 1500 };

inline int chainLength(int family)
{
    switch (family) {
    case Dagger: return 5;
    case Bow: case Crossbow: return 3;
    case Boomerang: return 2;
    case Wand: case Staff: return 3; // 2.2.18 caster rhythms (spellStep)
    case Bracelet: return 5;
    default: return 4;
    }
}
// A melee chain's step; the last one is the finisher, tapped or held.
inline unsigned char meleeStep(int family, int step, int job, bool held)
{
    const bool last = step >= chainLength(family) - 1;
    switch (family) {
    case Dagger: {
        static const unsigned char steps[] = {Pierce1, Pierce2, Pierce3, Pierce4};
        return last ? (held ? Eviscerate : DaggerFlurry) : steps[step];
    }
    case Unarmed: {
        static const unsigned char steps[] = {Jab1, Jab2, Hook};
        return last ? (held ? RisingStrike : SpinKick) : steps[step];
    }
    case Longsword: {
        static const unsigned char steps[] = {Sweep1, Sweep2, Thrust};
        return last ? (held ? Sunder : Whirl) : steps[step];
    }
    case TwoHand: {
        static const unsigned char steps[] = {HeavySweep, HeavySwing, HeavySpin};
        return last ? (held ? Earthsplitter : HeavyThrust) : steps[step];
    }
    case Shield: {
        static const unsigned char steps[] = {Slash1, Slash2, ShieldChain};
        return last ? (held ? Cleave : Chop) : steps[step];
    }
    default: {
        // A warrior cleaves on a held finish; a rogue's tapped finish is a flurry of three cuts.
        static const unsigned char steps[] = {Slash1, Slash2, Slash3};
        if (!last)
            return steps[step];
        if (job == ClassRogue)
            return held ? Chop : BladeFlurry;
        return held ? Cleave : Chop;
    }
    }
}
// 2.2.16 directional strings (the player: "different attack combos for each weapon depending on what
// direction you hold on the keyboard"): the movement key held when the button is pressed picks the
// string the step is taken from (0 none: the weapon's own chain, meleeStep; 1 forward; 2 back;
// 3 left; 4 right). The step count is shared, so changing direction mid-chain carries on at the same
// step of the other string; the last step is that string's finisher (2.2.17: always the string's own;
// holding the launcher jumps after its foe instead).
enum Direction { DirNone = 0, DirForward = 1, DirBack = 2, DirLeft = 3, DirRight = 4 };
// 2.2.18 transition strings (the player: "holding the direction just feels like I'm swinging that way over
// and over, it doesn't feel fluid. Each attack is supposed to flow into the next one regardless of where
// I am in the string ... This should be true for all weapons of all classes"). 2.2.17 had one fixed
// string per direction (A B A B finisher), each step blind to the one before. Now the strike of a step
// depends on the weapon class, the step, the direction held now, and the previous step's direction and
// strike:
// - Guards. Every strike ends with the weapon in a guard (endGuard), and every strike starts from one.
//   The pose (ComboPoses.inl) starts the windup where the last strike actually left the hands, so the
//   swing continues from that pose.
// - The direction held is the same as the previous step's (or it is the string's opener): the class's
//   own held string for that direction (heldStep), authored step by step so a direction held through a
//   string never repeats a swing, each strike starting where the one before ended.
// - The direction changed: the strike that flows from the guard the last one ended in, that way
//   (flowStep). After a left sweep (the blade out at the left) a back attack rises from the left low
//   guard to high on the right; after a forward chop (the blade low in the centre) it rises straight up
//   the middle; after a thrust it drops and rises; no key after a sweep is the return sweep.
// - The last step is the finisher (finisherStep): back ends in the launcher only when back was held the
//   step before too (the player: "When I said I wanted holding back to knock enemies up, I didn't mean like
//   every attack should do that"); otherwise a rising crescent that throws the foe away. Forward, the
//   class's heavy finish; left / right, the turning sweeps; none, the class's own finisher.
// The full tables (5 directions x the previous step's 5 directions x the steps, for every class) are in
// notes2218\combat-player.md.
enum Guard {
    GuardRest, // low and to the right, the ready stance
    GuardMR,   // out at the right, level (a sweep to the right ends here)
    GuardML,   // out at the left, level (a sweep to the left ends here)
    GuardHR,   // high over the right shoulder
    GuardHL,   // high over the left shoulder
    GuardHC,   // overhead (a rising cut ends here)
    GuardLR,   // low at the right
    GuardLL,   // low at the left
    GuardLC,   // low in front (a chop ends here)
    GuardFX,   // straight out in front (a thrust ends here)
    GuardCount
};
inline int mirrorGuard(int g)
{
    switch (g) {
    case GuardMR: return GuardML;
    case GuardML: return GuardMR;
    case GuardHR: return GuardHL;
    case GuardHL: return GuardHR;
    case GuardLR: return GuardLL;
    case GuardLL: return GuardLR;
    default: return g;
    }
}
inline bool leftGuard(int g) { return g == GuardML || g == GuardHL || g == GuardLL; }
inline int mirrorDir(int dir) { return dir == DirLeft ? DirRight : dir == DirRight ? DirLeft : dir; }
inline unsigned char mirrorMove(int move)
{
    switch (move) {
    case ArcLeft: return ArcRight;
    case ArcRight: return ArcLeft;
    case ArcLeftLow: return ArcRightLow;
    case ArcRightLow: return ArcLeftLow;
    case RiseDiagLeft: return RiseDiagRight;
    case RiseDiagRight: return RiseDiagLeft;
    case FallDiagLeft: return FallDiagRight;
    case FallDiagRight: return FallDiagLeft;
    case SpinLeft: return SpinRight;
    case SpinRight: return SpinLeft;
    case CrescentLeft: return CrescentRight;
    case CrescentRight: return CrescentLeft;
    case SweepLeft: return SweepRight;
    case SweepRight: return SweepLeft;
    default: return (unsigned char)move;
    }
}
// Where a move leaves the weapon (its last guard).
inline int endGuard(int move)
{
    switch (move) {
    case FwdThrust: case DashLunge: case BackstepCounter: case AirLunge: return GuardFX;
    case FwdChop: case FwdSlam: case HeavyChop: case AerialSlam: case AirDive: return GuardLC;
    case RiseCut: case Launcher: case RollStrike: case RisingStrike: return GuardHC;
    case RiseDiagLeft: case CrescentLeft: return GuardHL;
    case RiseDiagRight: case CrescentRight: return GuardHR;
    case FallDiagLeft: case ArcLeftLow: return GuardLL;
    case FallDiagRight: case ArcRightLow: return GuardLR;
    case ArcLeft: case SweepLeft: case SpinRight: case Slash1: case Sweep1: return GuardML;
    case ArcRight: case SweepRight: case SpinLeft: case Slash2: case Sweep2: return GuardMR;
    default: return GuardRest;
    }
}
// The steps of a class's string (the last is the finisher): a great weapon makes fewer, heavier strikes.
inline int stringLength(int style)
{
    switch (style) {
    case StyleDagger: return 5;
    case StyleGreataxe: case StyleGreatmace: return 3;
    default: return 4;
    }
}
// A class's held string: [direction][step] for the steps before the finisher (0 none, 1 forward, 2 back,
// 3 left, 4 right). Each strike starts near where the one before ends, and no two steps in a row repeat.
inline unsigned char heldStep(int style, int dir, int step)
{
    typedef unsigned char U;
    static const U fists[5][3] = {
        {FwdThrust, ArcRight, ArcLeft},          // jab, the other hand's hook, a hook
        {FwdThrust, FallDiagRight, FwdChop},     // jab, the other hand's overhand, a hammer fist
        {RiseDiagLeft, RiseDiagRight, RiseCut},  // rising hook, the other hand's, an uppercut
        {ArcLeft, ArcLeftLow, FallDiagLeft},     // hook, body hook, overhand, travelling left
        {ArcRight, ArcRightLow, FallDiagRight}};
    static const U oneHand[5][3] = {
        {ArcLeft, ArcRight, FallDiagLeft},       // forehand, backhand, falling cut
        {FwdThrust, FwdChop, FallDiagLeft},      // thrust, overhead chop, falling diagonal
        {RiseDiagLeft, RiseDiagRight, RiseCut},  // rising left, rising right, straight up
        {ArcLeft, FallDiagLeft, ArcLeftLow},     // sweep, wheel over into a falling cut, low sweep
        {ArcRight, FallDiagRight, ArcRightLow}};
    static const U shield[5][3] = {
        {ArcLeft, ArcRight, ShieldChain},        // two cuts and a shield punch
        {FwdThrust, ShieldChain, FwdThrust},     // stab, shield punch, stab
        {RiseDiagLeft, ShieldChain, RiseCut},
        {ArcLeft, FallDiagLeft, ArcLeftLow},
        {ArcRight, ShieldChain, ArcRightLow}};
    static const U dagger[5][4] = {
        {ArcLeft, ArcRight, FwdThrust, FallDiagLeft},
        {FwdThrust, FallDiagRight, FwdThrust, FwdChop},          // stab, slash, stab, a stab straight down
        {RiseDiagLeft, RiseDiagRight, RiseCut, RiseDiagLeft},
        {ArcLeft, FallDiagLeft, ArcLeftLow, RiseDiagLeft},
        {ArcRight, FallDiagRight, ArcRightLow, RiseDiagRight}};
    // 2.2.222 (the player: "The long sword is supposed to be like a katana, but now the attack string just looks
    // like I'm swinging an axe"): the katana's string is Alpha's longsword rhythm (its sweeps from the
    // right and the left, never overhead): a level draw cut across, a rising diagonal back the other way,
    // then the falling diagonal down across, each starting where the one before ended.
    static const U longsword[5][3] = {
        {ArcLeft, RiseDiagRight, FallDiagLeft},   // draw cut, rising reverse cut, falling cut
        {FwdThrust, FallDiagLeft, FwdChop},
        {RiseDiagLeft, RiseCut, RiseDiagRight},
        {ArcLeft, FallDiagLeft, RiseDiagLeft},
        {ArcRight, FallDiagRight, RiseDiagRight}};
    // The neutral rows feed naturalStep. Each second strike sets up its weapon's finishing guard.
    // The greatsword uses greatStep.
    static const U greataxe[5][2] = {
        {FallDiagLeft, ArcRightLow},               // bury the edge, hook it back across the knees
        {FwdChop, FallDiagLeft},
        {RiseDiagLeft, RiseDiagRight},
        {FallDiagLeft, ArcLeft},
        {FallDiagRight, ArcRight}};
    static const U greatmace[5][2] = {
        {RiseDiagLeft, ArcRight},                  // lift the head, carry it across at shoulder height
        {FwdChop, FallDiagRight},
        {RiseCut, RiseDiagLeft},
        {ArcLeft, ArcLeftLow},
        {ArcRight, ArcRightLow}};
    const int d = dir < DirNone || dir > DirRight ? DirNone : dir;
    const int n = stringLength(style) - 1;
    const int k = step < 0 ? 0 : step >= n ? n - 1 : step;
    switch (style) {
    case StyleFists: return fists[d][k];
    case StyleShield: return shield[d][k];
    case StyleDagger: return dagger[d][k];
    case StyleLongsword: return longsword[d][k];
    case StyleGreataxe: return greataxe[d][k];
    case StyleGreatmace: return greatmace[d][k];
    default: return oneHand[d][k];
    }
}
// The strike that flows from a guard the way the key now held points: the general table, written for
// the guards on the right and the middle (a guard on the left is the mirror), then each class's own
// grammar (an axe or mace never thrusts, a dagger stabs, a longsword cuts its diagonals, fists cross).
inline unsigned char flowStep(int style, int dir, int guard)
{
    if (leftGuard(guard))
        return mirrorMove(flowStep(style, mirrorDir(dir), mirrorGuard(guard)));
    typedef unsigned char U;
    // [guard: Rest MR HR HC LR LC FX][direction: none forward back left right]
    static const int order[GuardCount] = {0, 1, -1, 2, -1, 3, 4, -1, 5, 6};
    static const U base[7][5] = {
        // Rest: the opener of a direction.
        {ArcLeft, FwdThrust, RiseDiagLeft, ArcLeft, ArcRight},
        // MR (a sweep to the right just ended there): none returns forehand; back drops low and rises
        // across; right keeps going: the blade wheels over the head into a falling cut to the right.
        {ArcLeft, FwdThrust, RiseDiagLeft, ArcLeft, FallDiagRight},
        // HR (high on the right): down across, or straight down; back drops down the right side first.
        {FallDiagLeft, FwdChop, RiseDiagLeft, FallDiagLeft, FallDiagRight},
        // HC (overhead, after a rising cut): the chop comes down; back falls away to the right and rises.
        {FwdChop, FwdChop, RiseDiagLeft, FallDiagLeft, FallDiagRight},
        // LR (low on the right, after a cut down to the right): it rises across, or stabs up, or reaps low.
        {RiseDiagLeft, FwdThrust, RiseDiagLeft, ArcLeftLow, ArcRightLow},
        // LC (low in front, after a chop): rises straight up the middle, or stabs from low.
        {RiseCut, FwdThrust, RiseCut, ArcLeftLow, ArcRightLow},
        // FX (straight out, after a thrust): drawn back to a side and swept, or raised and chopped.
        {ArcLeft, FwdChop, RiseCut, ArcLeft, ArcRight}};
    const int d = dir < DirNone || dir > DirRight ? DirNone : dir;
    const int g = order[guard < 0 || guard >= GuardCount ? GuardRest : guard];
    U move = base[g < 0 ? 0 : g][d];
    const bool high = guard == GuardHR || guard == GuardHC, low = guard == GuardLR || guard == GuardLC;
    switch (style) {
    case StyleGreataxe:
        // An axe cuts: forward is a falling diagonal from the right shoulder, or the chop from high or low.
        if (move == FwdThrust)
            move = low ? FwdChop : FallDiagLeft;
        break;
    case StyleGreatmace:
        if (move == FwdThrust)
            move = FwdChop; // a mace smashes down
        break;
    case StyleDagger:
        // Daggers stab ahead from anywhere; out of a stab, a stab straight down.
        if (d == DirForward)
            move = guard == GuardFX ? FwdChop : FwdThrust;
        break;
    case StyleFists:
        // After a jab the other hand crosses over; from high, a hammer fist.
        if (d == DirForward && guard == GuardFX)
            move = FallDiagRight;
        else if (d == DirForward && high)
            move = FwdChop;
        break;
    case StyleLongsword:
        // A longsword's forward from high is the diagonal cut down across.
        if (d == DirForward && guard == GuardHR)
            move = FallDiagLeft;
        break;
    case StyleShield:
        // No key from out at the right: the shield punches while the sword recovers.
        if (d == DirNone && guard == GuardMR)
            move = ShieldChain;
        break;
    default:
        break;
    }
    return move;
}
// The finisher of a string: by the class, the direction held now, the previous step's direction (back
// held the step before: the launcher), and where the last strike left the weapon.
inline unsigned char finisherStep(int style, int dir, int prevDir, int guard, int job, bool held)
{
    switch (dir) {
    case DirBack:
        if (prevDir == DirBack)
            return Launcher;
        return leftGuard(guard) ? CrescentRight : CrescentLeft;
    case DirForward:
        switch (style) {
        case StyleShield: return ShieldRush;
        case StyleDagger: return Eviscerate;
        case StyleLongsword: return HeavyChop;
        default: return FwdSlam;
        }
    case DirLeft: return SpinLeft;
    case DirRight: return SpinRight;
    default: {
        // No key: the class's own finish (2.2.15's flavour). A held press, a turning sweep the way the
        // last strike was going.
        const unsigned char spin = leftGuard(guard) ? SpinRight : SpinLeft;
        switch (style) {
        case StyleFists: return held ? HeavyChop : SpinKick;
        case StyleDagger: return held ? Eviscerate : DaggerFlurry;
        case StyleLongsword: return held ? Sunder : spin; // a spinning cut (held: the lunging flash)
        case StyleShield: return held ? spin : HeavyChop;
        case StyleGreatmace: return held ? spin : FwdSlam;
        case StyleGreataxe: return held ? HeavyChop : spin;
        default:
            if (job == ClassRogue)
                return held ? HeavyChop : BladeFlurry;
            return held ? spin : HeavyChop;
        }
    }
    }
    return HeavyChop;
}
// 2.2.222: transitionStep (2.2.17-19's held-direction transitions, unused since 2.2.20) is removed.
// 2.2.20 (the player: "I take back what I said about the left right forward and back swings for weapons. It just
// doesn't feel natural. Lets remove the combo attack directional stuff. But I still want aerial attacks
// to be different"): one natural flowing string per weapon class. The key held no longer reaches a ground
// melee step: the step is the class's own string (heldStep's none row; each strike starts where the one
// before left the weapon, as 2.2.18 authored them), and its finisher the class's own (finisherStep with
// no key: a tapped or a held finish, never the launcher). The weapon's tempo and weight (Heft) and the
// pose continuity (ComboPoses.inl starts each windup where the last strike ended) are unchanged.
//   fists      jab, cross, hook -> spinning kick (held: hammer fist)
//   one-handed forehand, backhand, falling cut -> heavy chop (held: turning sweep; rogue: flurry / chop)
//   shield     forehand, backhand, shield punch -> heavy chop (held: turning sweep)
//   daggers    forehand, backhand, stab, falling cut -> flurry (held: eviscerate)
//   longsword  draw cut, rising reverse, falling cut -> spinning cut (held: Alpha's lunge) (2.2.222)
//   greatsword continuous ground chain (greatStep)
//   greataxe   falling cut, low hooking return -> spinning sweep (held: overhead chop)
//   greatmace  rising lift, shoulder sweep -> downward smash (held: turning sweep)
// prevMove is the previous step's strike (0 when the string starts; a dash attack may stand in for the
// first step, so the string carries on from where it left the weapon).
inline unsigned char naturalStep(int style, int step, int prevMove, int job, bool held)
{
    const int guard = prevMove ? endGuard(prevMove) : GuardRest;
    if (step >= stringLength(style) - 1)
        return finisherStep(style, DirNone, DirNone, guard, job, held);
    unsigned char move = heldStep(style, DirNone, step);
    if (move == prevMove)
        move = flowStep(style, DirNone, guard); // never the same swing twice in a row
    if (move == prevMove)
        move = mirrorMove(move);
    return move;
}
// The air string follows attack order. Movement remains available throughout each stroke.
enum { AirStringMax = 4 };
inline unsigned char aerialStep(int style, int airHits)
{
    constexpr unsigned char cuts[] = {AirSlash, AerialStrike, AirLunge};
    // Patch 723: a greatsword's air spin is the weighted one drawn with its other air cuts (AerialStrike
    // is the light weapons' quick spin: 260 ms whatever the weapon, and a pose of its own).
    constexpr unsigned char great[] = {AirSlash, AirSpinLeft, AirLunge};
    return style == StyleGreatsword ? great[airHits % 3] : cuts[airHits % 3];
}
// A ranged or spell step: one of Alpha's abilities, started this far (a share of its windup) into
// the draw, with this damage factor. A burst step is a close spell, made only with a foe near (else
// the chain's bolt).
// 2.2.18: kind shapes the spell it casts (SpellKind, SpellCraft.h); cut lets the next step start this
// many ms (tempo 1) after the cast instead of waiting out the strike (0: Alpha's rule).
// 2.2.19: gap: ms (tempo 1) after the cast before the next beat may start: shorter than the strike it cuts
// it (a double tap), longer it is a pause (restMs holds the press); charge: ms added to the windup (a
// charged beat: the hands or the bow held a moment longer).
struct Step {
    unsigned char ability;
    float skip, scale;
    bool burst;
    unsigned char kind = 0;
    short cut = 0;
    short gap = 0;
    short charge = 0;
};
// 2.2.18 (the player: "I did some mage gameplay and all of it feels pretty same same. Its the same tempo of
// throwing spells with the bangles ... I think you should just make different magic blasts. The
// tornadoes are for staffs"): the kinds of spell a caster's step makes, carried on the projectile
// (BulletPacket::unused30, SpellCraft.h), which shapes its flight, its burst and its impact.
enum SpellKind {
    SpellNone = 0,
    SpellBolt = 1,     // a rapid small bolt (bangles, quick wand bolts)
    SpellBurst = 2,    // the bangles' charged burst: a big bolt with a wide burst
    SpellPellet = 3,   // one of a spread of three: hits what it touches, no burst
    SpellRing = 4,     // a ring blast: goes off at once around the caster
    SpellPrecise = 5,  // the wand's precise bolt: fast, tight burst
    SpellChain = 6,    // the wand's chain: a bolt that arcs on to two more foes
    SpellOrb = 7,      // the staff's heavy orb: slow, wide burst
    SpellEruption = 8, // the staff's area spell: lobbed, falls, bursts widest
    SpellJump = 9,     // a chain's arc from one foe to the next
    // 2.2.19: the earth and electric arts (ElementArts.h).
    SpellSpike = 10,   // an earth spike bursting from the ground where it stands, after a delay (jumps x 70 ms)
    SpellStrike = 11,  // a bolt of lightning or a rock falling from the sky, bursting where it lands
    SpellBall = 12,    // ball lightning: a slow orb that zaps every foe near it as it flies
    SpellKindLast = 12
};
inline Step rangedStep(int family, int step, bool water, bool closeFoe)
{
    const unsigned char bolt = water ? AbilityWandWaterDrop : AbilityWandFirebolt;
    const unsigned char swirl = water ? AbilityWaterSwirl : AbilityFireSwirl;
    const unsigned char rightBolt = water ? AbilityBraceletWaterDrop : AbilityBraceletFirebolt;
    const unsigned char leftBolt = water ? AbilityWaterDrop : AbilityFirebolt;
    Step s{AbilityShoot, 0.f, 1.f, false};
    switch (family) {
    case Bow: {
        static const float skips[] = {0.f, 0.30f, 0.45f}, scales[] = {1.f, 0.80f, 0.70f};
        s = Step{AbilityShoot, skips[step % 3], scales[step % 3], false};
        break;
    }
    case Crossbow: {
        static const float skips[] = {0.f, 0.25f, 0.40f}, scales[] = {1.f, 0.85f, 0.75f};
        s = Step{AbilityShoot, skips[step % 3], scales[step % 3], false};
        break;
    }
    case Boomerang:
        s = step % 2 ? Step{AbilityThrowBoomerang, 0.45f, 0.85f, false} : Step{AbilityThrowBoomerang, 0.f, 1.f, false};
        break;
    case Wand:
        s = step == 0 ? Step{bolt, 0.f, 1.f, false} : step == 1 ? Step{bolt, 0.30f, 0.90f, false}
                                                                : Step{swirl, 0.50f, 1.f, true};
        if (s.burst && !closeFoe)
            s = Step{bolt, 0.30f, 0.90f, false};
        break;
    case Staff:
        // The staff's close burst, then a bolt: bursts and projectiles alternate.
        s = step % 2 ? Step{bolt, 0.40f, 0.70f, false} : Step{swirl, 0.f, 1.f, false};
        break;
    default: // Bracelet: right bolt, left bolt, a quick right bolt, a burst at close range.
        s = step == 0 ? Step{rightBolt, 0.f, 1.f, false} : step == 1 ? Step{leftBolt, 0.f, 1.f, false}
            : step == 2 ? Step{rightBolt, 0.30f, 0.90f, false} : Step{swirl, 0.70f, 0.90f, true};
        if (s.burst && !closeFoe)
            s = Step{leftBolt, 0.f, 1.f, false};
        break;
    }
    return s;
}

// 2.2.16: the held direction shapes a ranged or spell chain: forward keeps every shot at full draw
// (and full damage), sideways makes a strafing rhythm of quick shots, back opens with the close burst
// when a foe is near (casters) or keeps the weapon's own rhythm.
inline Step directionalShot(int family, int dir, int step, bool water, bool closeFoe)
{
    Step s = rangedStep(family, step, water, closeFoe);
    const bool caster = spell(family);
    switch (dir) {
    case DirForward:
        if (caster)
            s = rangedStep(family, family == Staff ? 1 : (step % 2), water, false); // bolts only
        else
            s.skip = 0.f, s.scale = 1.f;
        break;
    case DirLeft:
    case DirRight:
        if (caster) {
            if (!s.burst)
                s.skip = (std::max)(s.skip, 0.3f), s.scale = (std::min)(s.scale, 0.85f);
        } else {
            s.skip = step % 3 == 0 ? 0.35f : 0.5f;
            s.scale = step % 3 == 0 ? 0.8f : 0.7f;
        }
        break;
    case DirBack:
        if (caster && closeFoe && step == 0) {
            const Step burst = rangedStep(family, family == Wand ? 2 : family == Bracelet ? 3 : 0, water, true);
            if (burst.burst || family == Staff)
                s = burst;
        }
        break;
    default:
        break;
    }
    return s;
}
// 2.2.19 (the player: "I want the ranged stuff to have like unique tempos for their combos. Currently shooting blasts
// and firing arrows is just a consistent left right left right left right or fire fire fire in a constant
// rhythm. It doesnt feel like combat. Lets leave the major combo stuff to just melee type weapons"; and of the
// bangles: "The laser and the triple blast dont feel like they belong in the default moveset ... lets just
// keep those attacks vanilla, however I do like that the light attack combos sometimes have big blasts"):
// every ranged weapon plays an authored rhythm, a bar of beats with pauses, double taps, flurries and charged
// beats, and a caster's bar is its school's own (fire rattles and booms, water laps in waves, earth thuds and
// heaves, electric stutters and discharges). A beat names its hand or weapon role, how far into the windup it
// starts (skip), its damage factor, its spell kind, the pause after its cast before the next beat (gap) and a
// charge (extra windup); a close alternative (the ring blast, the staff's tornado) replaces it with a foe near.
// The bangles' forward and back attacks are Alpha's own bolts again (the spread and the short beam are gone).
// Damage per second stays near Alpha's: bangles 1.6-1.9 a second (Alpha's alternation 2.0, plus the bolts'
// small bursts), wands 1.2-1.5, staves 1.6-1.7, bows 1.7, crossbows 1.5.
enum BeatRole : unsigned char { RoleRight = 1, RoleLeft, RoleHand, RoleWand, RoleSwirl, RoleShot, RoleThrow };
struct Beat {
    unsigned char role;
    float skip, scale;
    unsigned char kind;
    short gap, charge;
    unsigned char closeRole = 0; // with a foe close: this instead
    float closeSkip = 0.f, closeScale = 1.f;
    unsigned char closeKind = 0;
};
// The bar of beats a weapon family plays with this element (BulletPacket element; 0 for a bow).
inline const Beat *beats(int family, int element, int &count)
{
    typedef Beat B;
    const unsigned char R = RoleRight, L = RoleLeft, W = RoleWand, S = RoleSwirl, T = RoleShot, H = RoleThrow;
    // ---- bangles: rattling bolts from alternating hands with a big blast in the bar
    static const B fireBangles[] = {
        {R, .30f, .45f, SpellBolt, 70, 0},   {L, .45f, .45f, SpellBolt, 70, 0},  {R, .45f, .45f, SpellBolt, 300, 0},
        {L, .20f, .60f, SpellBolt, 90, 0},   {R, .45f, .60f, SpellBolt, 90, 0, R, .35f, 1.1f, SpellRing},
        {W, 0.f, 1.8f, SpellBurst, 400, 120}};
    static const B waterBangles[] = { // two laps and a breath, twice, then the wave breaks
        {R, .25f, .60f, SpellBolt, 170, 0},  {L, .40f, .60f, SpellBolt, 330, 0}, {R, .25f, .60f, SpellBolt, 170, 0},
        {L, .40f, .60f, SpellBolt, 330, 0},  {W, .10f, 1.5f, SpellBurst, 420, 60, R, .30f, 1.1f, SpellRing}};
    static const B earthBangles[] = { // slow heavy thuds, a quick knuckle pair, the boulder
        {R, 0.f, .85f, SpellBolt, 280, 0},   {L, 0.f, .85f, SpellBolt, 280, 0},  {R, .35f, .60f, SpellBolt, 50, 0},
        {L, .50f, .60f, SpellBolt, 340, 0},  {W, 0.f, 2.1f, SpellBurst, 480, 260, R, .20f, 1.3f, SpellRing}};
    // Give each lightning bolt the full 200 ms hand windup, including during
    // a sidestep. Keep an even bar length so moving forward or back still
    // alternates hands. Fewer, stronger bolts keep the ranged damage rate
    // near 1.72 per second before arcs. The final chain or ring is unchanged.
    static const B electricBangles[] = {
        {R, 0.f, .72f, SpellBolt, 175, 0}, {L, 0.f, .72f, SpellBolt, 225, 0},
        {R, 0.f, .72f, SpellBolt, 175, 0}, {L, 0.f, .72f, SpellBolt, 225, 0},
        {R, 0.f, .72f, SpellBolt, 200, 0},
        {W, .20f, 1.3f, SpellChain, 380, 80, R, .35f, 1.0f, SpellRing}};
    // ---- wands: a precise caster's instrument
    static const B fireWand[] = { // crack ... crack-crack ... the charged burst
        {W, 0.f, 1.0f, SpellPrecise, 260, 0}, {W, .55f, .55f, SpellBolt, 50, 0}, {W, .60f, .55f, SpellBolt, 320, 0},
        {W, 0.f, 1.7f, SpellBurst, 380, 220}};
    static const B waterWand[] = { // drip ... drip . drip ... the chain wave
        {W, .30f, .70f, SpellBolt, 140, 0}, {W, .50f, .60f, SpellBolt, 300, 0}, {W, .30f, .70f, SpellBolt, 140, 0},
        {W, .20f, .85f, SpellChain, 420, 0}};
    static const B earthWand[] = { // a shard, a long breath, a shard and the quake
        {W, 0.f, 1.1f, SpellPrecise, 360, 0}, {W, .10f, 1.1f, SpellPrecise, 120, 0}, {W, 0.f, 2.0f, SpellBurst, 520, 320}};
    static const B electricWand[] = { // tk-tk-tk ... ZAP-ZAP
        {W, .60f, .45f, SpellBolt, 40, 0},  {W, .65f, .45f, SpellBolt, 40, 0}, {W, .65f, .45f, SpellBolt, 260, 0},
        {W, .20f, .80f, SpellChain, 90, 0}, {W, .45f, .80f, SpellChain, 380, 0}};
    // ---- staves: heavy orbs, the tornado up close, the lobbed eruption
    static const B fireStaff[] = {
        {W, .10f, 1.4f, SpellOrb, 240, 0}, {W, .35f, 1.2f, SpellOrb, 460, 0},
        {W, .20f, 1.3f, SpellOrb, 200, 0, S, .25f, 1.0f, SpellNone}, {W, 0.f, 1.9f, SpellEruption, 520, 260}};
    static const B waterStaff[] = {
        {W, .20f, .95f, SpellOrb, 170, 0}, {W, .40f, .85f, SpellOrb, 170, 0},
        {W, .10f, 1.4f, SpellEruption, 520, 0, S, .25f, 1.0f, SpellNone}};
    static const B earthStaff[] = {
        {W, 0.f, 1.6f, SpellEruption, 400, 0}, {W, .20f, 1.1f, SpellOrb, 220, 0},
        {W, .30f, .9f, SpellOrb, 90, 0, S, .25f, 1.0f, SpellNone}, {W, 0.f, 2.1f, SpellEruption, 620, 360}};
    static const B electricStaff[] = {
        {W, .30f, .9f, SpellOrb, 110, 0}, {W, .45f, .7f, SpellChain, 70, 0}, {W, .50f, .7f, SpellChain, 320, 0},
        {W, .10f, 1.5f, SpellBurst, 380, 180, S, .25f, 1.0f, SpellNone}};
    // ---- bows, crossbows, boomerangs
    // Polish (the player: "Fix the ranger shooting arrows. Just have it at a constant tempo"): one steady beat,
    // Alpha's own full shot or throw with no pause or charge (2.2.19's bars of double taps, power shots and
    // reloads are gone).
    static const B bow[] = {{T, 0.f, 1.0f, 0, 0, 0}};
    static const B crossbow[] = {{T, 0.f, 1.0f, 0, 0, 0}};
    static const B boomerang[] = {{H, 0.f, 1.0f, 0, 0, 0}};
#define NOVA_BEATS(a) (count = int(sizeof(a) / sizeof(a[0])), a)
    switch (family) {
    case Bow: return NOVA_BEATS(bow);
    case Crossbow: return NOVA_BEATS(crossbow);
    case Boomerang: return NOVA_BEATS(boomerang);
    case Wand:
        return element == ElementWater ? NOVA_BEATS(waterWand) : element == ElementEarth ? NOVA_BEATS(earthWand)
             : element == ElementElectric ? NOVA_BEATS(electricWand) : NOVA_BEATS(fireWand);
    case Staff:
        return element == ElementWater ? NOVA_BEATS(waterStaff) : element == ElementEarth ? NOVA_BEATS(earthStaff)
             : element == ElementElectric ? NOVA_BEATS(electricStaff) : NOVA_BEATS(fireStaff);
    default:
        return element == ElementWater ? NOVA_BEATS(waterBangles) : element == ElementEarth ? NOVA_BEATS(earthBangles)
             : element == ElementElectric ? NOVA_BEATS(electricBangles) : NOVA_BEATS(fireBangles);
    }
#undef NOVA_BEATS
}
inline int beatCount(int family, int element)
{
    int count = 1;
    beats(family, element, count);
    return (std::max)(1, count);
}
// The ability a role casts (a water caster uses Alpha's water abilities, every other school the fire ones).
inline unsigned char roleAbility(int role, bool water, int step)
{
    switch (role) {
    case RoleRight: return water ? AbilityBraceletWaterDrop : AbilityBraceletFirebolt;
    case RoleLeft: return water ? AbilityWaterDrop : AbilityFirebolt;
    case RoleHand: return step % 2 ? roleAbility(RoleLeft, water, 0) : roleAbility(RoleRight, water, 0);
    case RoleWand: return water ? AbilityWandWaterDrop : AbilityWandFirebolt;
    case RoleSwirl: return water ? AbilityWaterSwirl : AbilityFireSwirl;
    case RoleThrow: return AbilityThrowBoomerang;
    default: return AbilityShoot;
    }
}
inline Step beatStep(const Beat &b, bool water, bool closeFoe, int step)
{
    if (b.closeRole && closeFoe) {
        Step s{roleAbility(b.closeRole, water, step), b.closeSkip, b.closeScale, b.closeRole == RoleSwirl, b.closeKind, 0};
        s.cut = b.closeKind ? 200 : 0;
        return s;
    }
    Step s{roleAbility(b.role, water, step), b.skip, b.scale, b.role == RoleSwirl, b.kind, 0};
    s.gap = b.gap;
    s.charge = b.charge;
    return s;
}
// A ranged or spell step by weapon, element and the key held (the beat of the bar at `step`).
// - no key, and left / right (stepping aside as it looses): the bar's beat;
// - forward: aimed shots, a full draw and then a charged one (casters: precise bolts or orbs; the bangles:
//   Alpha's own alternating bolts);
// - back: a disengaging shot while stepping back (the wand's chain, the staff's tornado up close or its
//   eruption; the bangles: Alpha's bolts).
// Bows, crossbows and boomerangs: Alpha's plain shot every time, at a constant tempo.
inline Step tempoBeat(int family, int element, int dir, int step, bool closeFoe)
{
    const bool water = element == ElementWater;
    const bool caster = spell(family);
    if(family==Staff) {
        Step light{roleAbility(RoleSwirl,water,0),0.f,.76f,true,SpellNone,0};
        light.gap=420;
        return light;
    }
    if (dir == DirForward || dir == DirBack) {
        if (family == Bracelet) // Alpha's bangles: right, left, right ... at Alpha's own pace
            return Step{roleAbility(RoleHand, water, step), 0.f, 1.f, false, SpellNone, 0};
        if (family == Wand) {
            if (dir == DirBack) { Step s{roleAbility(RoleWand, water, 0), .25f, .7f, false, SpellChain, 0}; s.gap = 220; return s; }
            Step s{roleAbility(RoleWand, water, 0), 0.f, step % 2 ? 1.35f : 1.05f, false, SpellPrecise, 0};
            s.gap = step % 2 ? 300 : 240;
            s.charge = step % 2 ? 160 : 0;
            return s;
        }
        if (family == Staff) {
            if (dir == DirBack) {
                if (closeFoe) return Step{roleAbility(RoleSwirl, water, 0), .25f, 1.f, true};
                Step s{roleAbility(RoleWand, water, 0), .1f, 1.6f, false, SpellEruption, 0};
                s.gap = 420;
                return s;
            }
            Step s{roleAbility(RoleWand, water, 0), 0.f, 1.4f, false, SpellOrb, 0};
            s.gap = 300;
            return s;
        }
    }
    // Polish: bows, crossbows and boomerangs shoot at one steady pace whatever key is held (2.2.17-19's aimed,
    // charged, stepping-back and strafing variants made the shots come at uneven times).
    if (!caster)
        return Step{(unsigned char)(family == Boomerang ? AbilityThrowBoomerang : AbilityShoot), 0.f, 1.f, false};
    int count = 1;
    const Beat *bar = beats(family, caster ? element : 0, count);
    return beatStep(bar[((step % count) + count) % count], water, closeFoe, step);
}
// 2.2.18's name for a caster's step (kept for any caller): now the school's bar.
inline Step spellStep(int family, int dir, int step, bool water, bool closeFoe)
{
    return tempoBeat(family, water ? ElementWater : ElementFire, dir, step, closeFoe);
}

// --- Starting a move -------------------------------------------------------------------------------
inline void startMove(Creature &c, unsigned char ability)
{
    c.m_entityData.currentAbility = ability;
    c.m_entityData.timeSinceAbility = 0;
    c.m_combo.move = ability;
    c.m_combo.scale = 1.f;
    c.m_combo.scaleAbility = 0;
    c.m_combo.riposte = false;
    c.m_combo.launchJumped = false;
    c.m_combo.cutMs = 0;
    c.m_combo.spellKind = 0;
    c.m_combo.restMs = 0; // 2.2.19
    c.m_combo.chargeMs = 0;
    c.m_combo.chargeAbility = 0;
}
inline void startStep(Creature &c, const Step &step)
{
    auto &e = c.m_entityData;
    e.currentAbility = step.ability;
    e.timeSinceAbility = 0;
    if (step.skip > 0.f)
        e.timeSinceAbility = (std::min)(c.anticipationTime(), (int)(step.skip * (float)c.anticipationTime()));
    c.m_combo.move = step.ability;
    c.m_combo.scale = step.scale;
    c.m_combo.scaleAbility = step.ability;
    c.m_combo.riposte = false;
    // 2.2.18: the spell's kind and the step's own cancel point (a little after its cast).
    c.m_combo.spellKind = step.kind;
    c.m_combo.spellAbility = step.ability;
    c.m_combo.cutAbility = step.ability;
    // 2.2.19: a charged beat holds its windup longer (anticipationTime reads chargeMs for this ability); the
    // beat's gap sets both its cancel point and the rest before the next beat (a pause outlasts the ability).
    c.m_combo.chargeAbility = step.charge > 0 ? step.ability : 0;
    c.m_combo.chargeMs = step.charge > 0 ? step.charge : 0;
    const int windup = c.anticipationTime(); // with the charge
    const int start = e.timeSinceAbility;
    if (step.gap > 0) {
        c.m_combo.cutMs = windup + scaled(c, step.gap);
        c.m_combo.restMs = (std::max)(0, windup - start) + scaled(c, step.gap);
    } else {
        c.m_combo.cutMs = step.cut > 0 ? windup + scaled(c, step.cut) : 0;
        c.m_combo.restMs = 0;
    }
}
// Whether a new attack may begin now (Alpha's performAttack rule, with the combo moves' cancel point).
inline bool ready(Creature &c)
{
    auto &e = c.m_entityData;
    if (e.rollTime != 0 || e.currentAbility == AbilityIntercept || e.stunTime > 0 || e.actionLockTime > 0 ||
        e.hp <= 0.f)
        return false;
    if (e.currentAbility == AbilityNone || e.currentAbility == AbilitySneak)
        return true;
    if (e.currentAbility == AbilityParry)
        return e.timeSinceAbility >= c.attackDuration();
    if (find(e.currentAbility) || e.currentAbility == c.m_combo.move)
        return e.timeSinceAbility >= cancelPoint(c);
    return e.timeSinceAbility >= c.attackDuration();
}

// A chain step for any creature with a melee weapon (combat-ai may use it on the host instead of
// performAttack). Returns false when nothing started.
inline bool chainAttack(Creature &c, bool held)
{
    const int kind = family(c);
    if (!melee(kind))
        return c.performAttack();
    if (!ready(c))
        return false;
    State &s = c.m_combo;
    const int since = c.m_entityData.timeSinceAbility - (find(c.m_entityData.currentAbility) ? cancelPoint(c) : 0);
    if (s.family != kind || !find(c.m_entityData.currentAbility) || since > ChainResetMs)
        s.step = 0;
    s.family = kind;
    const unsigned char move = meleeStep(kind, s.step, c.m_entityData.classType, held);
    startMove(c, move);
    s.step = (s.step + 1) % chainLength(kind);
    return true;
}

// --- Damage (where the attack runs) ----------------------------------------------------------------
// Whether the attacker stands behind the target (outside the front 110 degrees of its facing).
inline bool behind(const Creature &attacker, const Creature &target)
{
    const float yaw = target.m_entityData.rotation[2] * 0.017453292f;
    // A creature faces (-sin yaw, cos yaw): Matrix::rotateZ applied to +y.
    const float fx = -sinf(yaw), fy = cosf(yaw);
    plasma::Vector<3, float> to(attacker.m_entityData.position - target.m_entityData.position);
    const float length = sqrtf(to[0] * to[0] + to[1] * to[1]);
    return length > 0.01f && (fx * to[0] + fy * to[1]) / length < -0.35f;
}
inline bool rogueBlade(const Creature &attacker)
{
    const auto &e = attacker.m_entityData;
    return e.hostilityType == HostilityPlayer && e.classType == ClassRogue && melee(familyOf(e, false));
}
// The local factor on a melee or close-spell strike of a player: the ranged/spell step's factor, the
// right-button follow-up, a rogue's backstab (from behind: x1.5; out of sneaking: x1.3; both: x1.8).
inline float strikeFactor(Creature &attacker, const Creature &target)
{
    auto &e = attacker.m_entityData;
    if (e.hostilityType != HostilityPlayer)
        return 1.f;
    const State &s = attacker.m_combo;
    float factor = 1.f;
    if (s.scaleAbility && s.scaleAbility == e.currentAbility)
        factor *= s.scale;
    if (s.followMs > 0 && !find(e.currentAbility))
        factor *= s.followBonus;
    if (rogueBlade(attacker)) {
        float back = behind(attacker, target) ? 1.5f : 1.f;
        if (s.fromSneak)
            back *= 1.3f;
        factor *= (std::min)(back, 1.8f);
    }
    return factor;
}
// A strike that is always critical: the riposte; a rogue's strike out of sneaking from behind.
inline bool forcedCritical(Creature &attacker, const Creature &target)
{
    const Move *move = find(attacker.m_entityData.currentAbility);
    if (move && (move->flags & Crit))
        return true;
    return rogueBlade(attacker) && attacker.m_combo.fromSneak && behind(attacker, target);
}
// The stun chance a strike passes to attackCreature: its power (Alpha), or the move's own.
inline float stunChance(const Creature &attacker, float power)
{
    const Move *move = find(attacker.m_entityData.currentAbility);
    if (!move)
        return power;
    // 2.2.18: a great weapon's weight staggers more (the mace most).
    const float weight = (move->flags & Paced) ? heft(attacker).stun : 0.f;
    return (std::max)(power, move->stun + weight);
}
// The upward push of a launching strike, less on a bigger target (WorldUpdate: push[2]).
inline float lift(const Creature &attacker, float width, float targetWidth, float up)
{
    const Move *move = find(attacker.m_entityData.currentAbility);
    if (!move || move->lift <= 0.f || targetWidth <= 0.f)
        return up;
    return (std::max)(up, move->lift * (std::min)(1.f, sqrtf(width / targetWidth)));
}
// 2.2.17 juggles (the player: "maybe you could knock your enemy up depending on the string of attacks"):
// WorldUpdate's upward push for a player's combo strike. A launch as lift() gives it; a foe already in
// the air (not a flier, not much bigger than the attacker) is kept aloft by a juggling move (its
// climb set to JuggleRise whatever it was falling at; the push replaces the foe's retreat on its
// owner, World::applyHit) or driven down by a spiking one (the forward chop, the slam, the dive).
constexpr float JuggleRise = 5.f, JuggleCap = 28.f, SpikeDrop = 16.f;
inline float airLift(const Creature &attacker, const Creature &target, float width, float targetWidth, float up)
{
    up = lift(attacker, width, targetWidth, up);
    const Move *move = find(attacker.m_entityData.currentAbility);
    if (!move || attacker.m_entityData.hostilityType != HostilityPlayer || targetWidth <= 0.f)
        return up;
    const auto &t = target.m_entityData;
    const bool aloft = !(t.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) &&
                       !(t.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) && t.stunTime <= 0;
    const float share = (std::min)(1.f, sqrtf(width / targetWidth));
    if (!aloft || share < 0.6f)
        return up;
    if (move->flags & Spike)
        return -SpikeDrop * share;
    if (move->flags & Juggle)
        return (std::max)(up, (std::min)(JuggleCap, (JuggleRise - t.velocity[2]) * share));
    return up;
}
inline bool juggling(const Creature &attacker, const Creature &target, float width, float targetWidth)
{
    const Move *move = find(attacker.m_entityData.currentAbility);
    if (!move || !(move->flags & (Juggle | Spike)) || attacker.m_entityData.hostilityType != HostilityPlayer ||
        targetWidth <= 0.f)
        return false;
    const auto &t = target.m_entityData;
    return !(t.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) &&
           !(t.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) && t.stunTime <= 0 &&
           sqrtf(width / targetWidth) >= 0.6f;
}
// Whether a sweep travels to the attacker's left (1) or right (-1); 0 for any other move.
inline int sweepSide(int ability)
{
    switch (ability) {
    case ArcLeft: case ArcLeftLow: case SweepLeft: case AirSpinLeft: case FallDiagLeft: case RiseDiagLeft:
    case CrescentLeft: return 1;
    case ArcRight: case ArcRightLow: case SweepRight: case AirSpinRight: case FallDiagRight: case RiseDiagRight:
    case CrescentRight: return -1;
    default: return 0;
    }
}
// A sweep's knockback bends toward the side it travels (a left sweep throws the foe to the left).
inline void sidePush(const Creature &attacker, plasma::Vector<3, float> &push)
{
    const int side = sweepSide(attacker.m_entityData.currentAbility);
    const float flat = sqrtf(push[0] * push[0] + push[1] * push[1]);
    if (!side || flat < 0.01f)
        return;
    const float yaw = attacker.m_entityData.rotation[2] * 0.017453292f;
    const float fx = -sinf(yaw), fy = cosf(yaw); // the facing; its left is (-fy, fx)
    const float x = push[0] / flat - 0.9f * fy * (float)side, y = push[1] / flat + 0.9f * fx * (float)side;
    const float length = sqrtf(x * x + y * y);
    if (length < 0.01f)
        return;
    push[0] = x / length * flat;
    push[1] = y / length * flat;
}
// The whole push of a player's combo strike (WorldUpdate): a sweep's sideways throw, the launch, and
// for a foe in the air the juggle or the spike, its sideways part cut down so the foe stays in reach
// (a retreat keeps its speed through the air until the foe lands).
inline void airPush(const Creature &attacker, const Creature &target, float width, float targetWidth,
                    plasma::Vector<3, float> &push)
{
    sidePush(attacker, push);
    const bool held = juggling(attacker, target, width, targetWidth);
    push[2] = airLift(attacker, target, width, targetWidth, push[2]);
    if (held) {
        push[0] *= 0.3f;
        push[1] *= 0.3f;
    }
}
// A combo move's strike: its reach and how far ahead its centre sits (in widths of the attacker).
// 2.2.17: a Paced move reaches by the weapon (a two-hander and a longsword further, fists less).
inline void strikeShape(const Creature &attacker, float width, float &reach, float &forwardShare)
{
    if (const Move *move = find(attacker.m_entityData.currentAbility)) {
        // 2.2.18: by the weapon class (heft: a greatsword reaches widest, fists least).
        const float length = (move->flags & Paced) ? heft(attacker).reach : 1.f;
        reach = width * move->reach * length;
        forwardShare = (move->flags & Spin) ? (std::min)(move->forward, 0.6f) : move->forward;
    }
}
// Alpha gives a hit's mana by its attack's length; combo swings are shorter, so a weapon's chain
// gives back the mana per second of Alpha's alternation (worked out per family in the notes).
inline float manaScale(Creature &attacker)
{
    if (!find(attacker.m_entityData.currentAbility))
        return 1.f;
    switch (familyOf(attacker.m_entityData, false)) {
    case Unarmed: return 1.6f;
    case OneHand: case Shield: return 1.45f;
    case Dagger: return 1.4f;
    case Longsword: return 1.05f;
    case TwoHand: return 0.95f;
    default: return 1.2f;
    }
}
// The factor on a player's projectile (arrows, boomerangs, bolts) as it is made.
inline float shotFactor(Creature &shooter)
{
    auto &e = shooter.m_entityData;
    if (e.hostilityType != HostilityPlayer)
        return 1.f;
    const State &s = shooter.m_combo;
    float factor = 1.f;
    if (s.scaleAbility && s.scaleAbility == e.currentAbility)
        factor *= s.scale;
    if (s.followMs > 0 && s.scaleAbility != e.currentAbility)
        factor *= s.followBonus;
    return factor;
}

// --- The player's driver (GameController::update, the local player only) ---------------------------
// Runs every frame while the player can act. left: the left button is down; skillInput: a bar skill's
// input is down (the right button or keys 1-4); closeFoe: a hostile creature within seven blocks.
// clock is World::getClock() (the clocks in Creature::m_moves). Returns true when it started an attack.
// 2.2.16: dir is the movement key held (Direction; DirNone without one), for the directional strings.
inline bool drive(Creature &c, int clock, int ms, bool left, bool skillInput, bool closeFoe, int dir = DirNone)
{
    State &s = c.m_combo;
    auto &e = c.m_entityData;
    const bool pressed = left && !s.leftWas;
    s.leftWas = left;
    s.heldMs = left ? s.heldMs + ms : 0;
    s.bufferMs = (std::max)(0, s.bufferMs - ms);
    s.followMs = (std::max)(0, s.followMs - ms);
    s.sinceRoll = (std::min)(100000, s.sinceRoll + ms);
    s.restMs = (std::max)(0, s.restMs - ms); // 2.2.19: a ranged beat's pause ...
    if (c.m_moves.dashMs > 0 || e.currentAbility == AbilityParry || e.rollTime != 0)
        s.restMs = 0; // ... which a dash, a roll or a parry cuts, as they cut any attack
    // A charged beat's extra windup belongs to the beat it was given to (another ability, or the same one
    // started again by a skill, drops it).
    if (s.chargeMs > 0 && (e.currentAbility != s.chargeAbility || e.timeSinceAbility < s.lastTime))
        s.chargeMs = 0, s.chargeAbility = 0;
    if (pressed)
        s.bufferMs = BufferMs;
    if (greatCut(s.prevMove)) {
        if (e.currentAbility != s.prevMove || e.stunTime > 0 || e.rollTime != 0 ||
            c.m_moves.dashMs > 0 || skillInput || e.hp <= 0.f || style(c) != StyleGreatsword) {
            if (!pressed || skillInput || e.stunTime > 0) s.bufferMs = 0;
            s.prevMove = 0;
        } else if (pressed) {
            s.bufferMs = greatQueue(e.timeSinceAbility, cancelPoint(c), ms);
        }
    }
    // A roll: pressing during it queues the rising strike for its end.
    if (e.rollTime != 0) {
        if (pressed)
            s.rollQueued = true;
    } else if (s.rollWas != 0) {
        s.sinceRoll = 0;
    }
    s.rollWas = e.rollTime;
    const bool grounded = (e.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) != 0;
    const bool flying = !grounded && !e.binaryToggles.gliding && !e.binaryToggles.climbing && c.m_petId == 0;
    const Move *now = find(e.currentAbility);
    if (grounded) {
        // 2.2.17: an air move still running (not a plunge, whose strike is its landing) gives way to
        // the landing's short recovery (AirLand), so an air string ends with weight; a dash cuts it.
        if (s.airMs > 0 && now && (now->flags & Aerial) && !(now->flags & Plunge) && e.currentAbility == s.move &&
            e.timeSinceAbility < c.attackDuration() + 80) {
            startMove(c, AirLand);
            s.step = 0;
        }
        s.airMs = 0;
        s.airHits = 0;
    } else {
        s.airMs += ms;
    }
    // 2.2.17: the launcher, held through its strike, jumps after the foe it throws up (an air string
    // can follow it).
    if (e.currentAbility == Launcher && e.currentAbility == s.move && left && s.heldMs >= HoldMs && grounded &&
        !s.launchJumped && e.timeSinceAbility >= c.anticipationTime() + c.strikeTime() / 3) {
        e.velocity[2] = (std::max)(e.velocity[2], 11.f);
        s.launchJumped = true;
    }
    // A parry begins (both buttons): the press that was part of the chord is spent, and a step it
    // started a moment earlier is given back.
    if (e.currentAbility == AbilityParry && s.lastAbility != AbilityParry) {
        if (s.lastAbility == s.move && s.lastTime < 120 && s.move != 0) {
            s.step = (std::max)(0, s.step - 1);
            s.move = 0;
        }
        s.bufferMs = 0;
    }
    // A bar skill begun straight out of a chain (the right button's weapon skill) is its follow-up.
    if (e.currentAbility != s.lastAbility && e.currentAbility != AbilityNone && e.currentAbility != AbilityParry &&
        !find(e.currentAbility) && e.currentAbility != s.move) {
        if (find(s.lastAbility) && s.done >= 2 && s.idleMs < FollowWindowMs) {
            s.followBonus = 1.f + 0.1f * (float)(std::min)(s.done, 4);
            s.followMs = FollowMs;
        }
        if (e.currentAbility != AbilitySneak) {
            s.step = 0;
            s.done = 0;
            s.prevDir = DirNone;
            s.prevMove = 0;
        }
    }
    // The chain's idle time: from the cancel point of the move it started last.
    const bool ours = s.move != 0 && e.currentAbility == s.move;
    if ((ours && e.timeSinceAbility < cancelPoint(c)) || s.restMs > 0) // 2.2.19: a beat's pause is not idling
        s.idleMs = 0;
    else
        s.idleMs = (std::min)(100000, s.idleMs + ms);
    if (s.idleMs > ChainResetMs) {
        s.step = 0;
        s.done = 0;
        s.prevDir = DirNone; // 2.2.18: a fresh string starts from the ready guard
        s.prevMove = 0;
    }
    const bool fromSneak = e.currentAbility == AbilitySneak;
    bool started = false;
    bool stringStep = false; // 2.2.18: the step is a transition string's (its key is the next one's previous)
    const int kind = family(c);
    if (kind != s.family) {
        s.family = kind;
        s.step = 0;
        s.done = 0;
        s.prevDir = DirNone;
        s.prevMove = 0;
    }
    // Shield bash out of the guard: the left button while a shield block has been held a moment.
    const bool guarding = e.currentAbility == AbilityBlock && weaponIs(e.equipment.weaponLeft, WeaponShield) &&
                          e.timeSinceAbility >= GuardHoldMs;
    if (pressed && guarding && e.stunTime <= 0 && e.actionLockTime <= 0) {
        startMove(c, ShieldBash);
        s.bufferMs = 0;
        s.fromSneak = false;
        if (kind == Shield)
            s.step = 3; // the bash leads into the finisher
        started = true;
    }
    const bool want = s.bufferMs > 0 || left || (s.rollQueued && e.rollTime == 0);
    const int sinceParry = c.m_moves.parriedAt == s.usedParry ? 100000 : clock - c.m_moves.parriedAt;
    // A riposte wants a fresh press (not the chord's buttons still held); the right button may still
    // be down from the parry.
    const bool riposte = sinceParry >= 0 && sinceParry <= ParryWindowMs && s.bufferMs > 0;
    // 2.2.19: a ranged beat's pause holds the next beat (a press made in it waits while the button is held).
    const bool resting = s.restMs > 0 && !melee(kind) && !riposte;
    if (resting && s.bufferMs > 0)
        s.bufferMs = (std::max)(s.bufferMs, 40);
    if (!started && !resting && (!skillInput || riposte) && want && ready(c)) {
        const int sinceDash = c.m_moves.dashAt == s.usedDash ? 100000 : clock - c.m_moves.dashAt;
        const int sinceGuard = c.m_moves.guardHitAt == s.usedGuard ? 100000 : clock - c.m_moves.guardHitAt;
        const bool held = left && s.heldMs >= HoldMs;
        // 2.2.19: the caster's school (its element) picks its bar; a water caster casts Alpha's water abilities.
        const int element = (e.classType == ClassMage || e.classType == ClassRunekeeper)
                                ? (e.specialization == SpecializationWater ? ElementWater
                                   : e.classType == ClassMage && e.specialization == SpecializationEarth ? ElementEarth
                                   : e.classType == ClassMage && e.specialization == SpecializationElectric ? ElementElectric
                                   : ElementFire)
                                : (e.specialization == SpecializationWater ? ElementWater : ElementFire);
        const bool water = element == ElementWater;
        // The dash's direction against the aim: forward, back, or to a side.
        int dash = -1; // 0 forward, 1 left, 2 right, 3 back
        if (sinceDash >= 0 && sinceDash <= DashWindowMs) {
            float fx = e.attackRotation[0], fy = e.attackRotation[1];
            float length = sqrtf(fx * fx + fy * fy);
            if (length < 0.01f) {
                const float yaw = e.rotation[2] * 0.017453292f;
                fx = -sinf(yaw);
                fy = cosf(yaw);
                length = 1.f;
            }
            fx /= length;
            fy /= length;
            const float ahead = c.m_moves.dashX * fx + c.m_moves.dashY * fy;
            // 2.2.17: the left of the aim is (-fy, fx) (Matrix::rotateZ is counter-clockwise, and A moves
            // the player along +x of the camera's yaw while W moves it along -y). 2.2.16 used (fy, -fx),
            // so a dash to the left gave the sweep to the right.
            const float leftward = c.m_moves.dashY * fx - c.m_moves.dashX * fy;
            dash = ahead >= 0.5f ? 0 : ahead <= -0.5f ? 3 : leftward > 0.f ? 1 : 2;
        }
        const bool afterRoll = s.rollQueued || s.sinceRoll <= RollWindowMs;
        const bool aerial = flying && s.airMs >= 120;
        const bool caster = spell(kind);
        if (riposte && !caster) {
            startMove(c, Riposte);
            s.riposte = true;
            s.usedParry = c.m_moves.parriedAt;
            s.step = 0;
        } else if (riposte) {
            // A caster's riposte: an instant, doubled bolt (2.2.18: a precise one).
            startStep(c, Step{(unsigned char)(water ? AbilityWandWaterDrop : AbilityWandFirebolt), 1.f, 2.f, false,
                              SpellPrecise, 0});
            s.usedParry = c.m_moves.parriedAt;
        } else if (kind == Shield && sinceGuard >= 0 && sinceGuard <= GuardWindowMs) {
            startMove(c, ShieldBash);
            s.usedGuard = c.m_moves.guardHitAt;
            s.step = 3; // the bash leads into the finisher
        } else if (melee(kind)) {
            if (aerial) {
                startMove(c, aerialStep(style(c), s.airHits));
                if (s.airHits < AirStringMax && e.velocity[2] < 2.5f)
                    e.velocity[2] = 2.5f;
                ++s.airHits;
            } else if (afterRoll) {
                // 2.2.16: a light cut that ends the string: the next press starts the chain over.
                startMove(c, RollStrike);
                s.step = 0;
            } else if (dash >= 0) {
                startMove(c, dash == 0 ? DashLunge : dash == 1 ? SweepLeft : dash == 2 ? SweepRight : BackstepCounter);
                s.step = 1; // the chain carries on with its second step
            } else if (style(c) == StyleGreatsword) {
                const bool rested = greatCut(s.prevMove) &&
                    e.timeSinceAbility > cancelPoint(c) + scaled(c, GreatCoastMs);
                startMove(c, greatStep(rested ? 0 : s.prevMove, held));
                s.step = 0;
            } else {
                // 2.2.20: the class's one natural string (naturalStep): the key held plays no part in a
                // ground melee step any more (2.2.17-19's directional and transition strings are gone).
                const int st = style(c);
                unsigned char next;
                if (pairedDaggers(e)) {
                    // Patch 760: a dagger in each hand: Alpha's pierces from either hand in turn, quickening, then
                    // the flurry (tap) or the ambush lunge (held) (2.2.15's dagger chain, meleeStep).
                    next = meleeStep(Dagger, s.step, e.classType, held);
                } else if (st == StyleFists) {
                    // Patch 760 (the player: "The empty-handed attacks are the same as the 1 handed dagger attacks ... it
                    // should be the same combat as the knuckles weapons"): bare hands and knuckles punch: a jab, the
                    // other hand's jab and a hook (Alpha's own punches, as a brawler with knuckles throws them,
                    // meleeStep), not the blade strings' cuts; then the spinning kick (held: the hammer fist).
                    static const unsigned char punches[] = {Jab1, Jab2, Hook};
                    next = s.step >= stringLength(st) - 1
                               ? finisherStep(st, DirNone, DirNone, GuardRest, e.classType, held)
                               : punches[(s.step < 0 ? 0 : s.step) % 3];
                } else {
                    next = naturalStep(st, s.step, s.prevMove, e.classType, held);
                }
                startMove(c, next);
                stringStep = false;
                const Move *move = find(e.currentAbility);
                s.step = move && (move->flags & Finisher) ? 0 : (s.step + 1) % stringLength(st);
            }
        } else if (!caster && dash == 0) {
            // Bows, crossbows, boomerangs: a dash in is a point-blank kick.
            startMove(c, PointBlankKick);
            s.step = 0;
        } else if (!caster) {
            // Polish (the player: "Just have it at a constant tempo. It keeps shooting arrows at seemingly random
            // times"): bows, crossbows and boomerangs loose Alpha's own full shot or throw at one steady pace,
            // held or clicked: no bar of pauses and charged beats, no quicker strafing, stepping-back or
            // after-roll shots, no hop with the shot.
            startStep(c, tempoBeat(kind, 0, DirNone, 0, false));
            s.step = 0;
        } else {
            // 2.2.19: every caster plays its school's bar of beats (tempoBeat): pauses, double taps, flurries,
            // charged beats.
            const int bar = beatCount(kind, element);
            Step step = tempoBeat(kind, element, grounded ? dir : DirNone, s.step % bar, closeFoe);
            {
                if (dash >= 0) {
                    step = Step{rangedStep(kind, 1, water, false).ability, 1.f, 0.85f, false, SpellBolt, 140};
                } else if (afterRoll) {
                    // After a roll: the staff's tornado; the bangles' ring blast (2.2.17 cast a little
                    // tornado here, the player: "It feels weird ... The tornadoes are for staffs"); the wand's
                    // quick precise bolt.
                    if (kind == Staff)
                        step = Step{(unsigned char)(water ? AbilityWaterSwirl : AbilityFireSwirl), 0.60f, 0.6f, true};
                    else if (kind == Bracelet)
                        step = Step{(unsigned char)(water ? AbilityBraceletWaterDrop : AbilityBraceletFirebolt), 0.5f,
                                    0.9f, true, SpellRing, 200};
                    else
                        step = Step{(unsigned char)(water ? AbilityWandWaterDrop : AbilityWandFirebolt), 0.6f, 0.6f,
                                    false, SpellPrecise, 180};
                }
            }
            startStep(c, step);
            s.step = afterRoll && dash < 0 ? 0 : (s.step + 1) % bar;
            // 2.2.17: wands, staves and bracelets: a cast made holding left or right steps that way as it
            // looses, holding back steps back (a disengaging cast); a short driven hop at most every 550 ms,
            // on the ground. (Bows, crossbows and boomerangs no longer hop: their branch above.)
            if (grounded && dash < 0 && !afterRoll && (dir == DirLeft || dir == DirRight || dir == DirBack) &&
                clock - s.lastHop >= 550 && c.m_moves.dashMs <= 0) {
                float fx = e.attackRotation[0], fy = e.attackRotation[1];
                const float length = sqrtf(fx * fx + fy * fy);
                if (length > 0.0001f) {
                    fx /= length;
                    fy /= length;
                    float hx = -fx, hy = -fy; // back
                    if (dir == DirLeft)
                        hx = -fy, hy = fx;
                    else if (dir == DirRight)
                        hx = fy, hy = -fx;
                    c.m_moves.hopX = hx;
                    c.m_moves.hopY = hy;
                    c.m_moves.hopSpeed = 11.f;
                    c.m_moves.hopMs = c.m_moves.hopTotal = 140;
                    if (e.velocity[2] < 3.5f)
                        e.velocity[2] = 3.5f;
                    s.lastHop = clock;
                }
            }
        }
        s.fromSneak = fromSneak;
        s.bufferMs = 0;
        s.rollQueued = false;
        s.sinceRoll = 100000;
        if (dash >= 0)
            s.usedDash = c.m_moves.dashAt; // one dash, one dash attack
        started = true;
    }
    if (started) {
        ++s.done;
        s.idleMs = 0;
        // 2.2.18: what the next step flows from: this strike (any melee move leaves the weapon in a guard)
        // and, for a string's step, the key it was made with.
        if (find(e.currentAbility)) {
            s.prevMove = e.currentAbility;
            s.prevDir = stringStep ? dir : DirNone;
        } else {
            s.prevMove = 0;
            s.prevDir = DirNone;
        }
        // 2.2.16: the roll's follow-up ends the string: no right-button follow-up bonus out of it.
        if (e.currentAbility == RollStrike)
            s.done = 0;
    }
    if (e.rollTime == 0 && !left && s.bufferMs == 0)
        s.rollQueued = false;
    s.lastAbility = e.currentAbility;
    s.lastTime = e.timeSinceAbility;
    return started;
}

}
}
