#pragma once
// 2.2.18 skill trees: the catalog, the rules, the refresh of the effect cache and the save format.
// The player on 2.2.17: "please make a super expanded upon skill tree like a real rpg ... a huge massive skill
// tree for every single class. Having stuff for both your class specifics, but also just regular
// character skill tree stuff"; "sneaking should just be for rogues".
// The player on 2.2.18 (2.2.19): "I want the other skill points in the skill tree to improve based on what you do,
// not just from levels ... The class based points should be from levels though. I also want the class skill
// tree stuff to be more about getting different abilities, not just increasing damage by a percentage. Those
// kinds of skills are just lame. I wanted a bunch of different abilities, and then players can choose which
// of them they want to put in their 4 slots."
//
// Alpha (Infinite-Cubes-main/alpha SkillWidget.cpp, GameController.cpp): eleven skills on one page, two
// points a level and one per four mana cubes; a class's four abilities (the 2nd, 3rd and 4th each needing
// five points in the one before), pet taming/riding, climbing/hang gliding and swimming/boat driving, a
// specialization chosen from two (changed at a class master for coin). Nova keeps all of Alpha's
// abilities and their numbers and grows the page into trees:
//   - per class: a class tree and the specialization trees (Alpha's two; the mage also Earth and Electric);
//     only the chosen specialization's tree takes points, the others are shown (a class master changes it);
//   - for everyone: Survival, Movement, Crafting & Gathering, Trade & Social, Exploration, Combat.
// Each tree is five columns by seven tiers. A tier needs points spent in the tiers above it (in that tree:
// two per tier in the class trees, three in the general ones); a class tree's tier also needs character
// level 1 + 2 x tier. Nodes have ranks, one prerequisite, and the last tier is two independent keystones.
// 2.2.19: the class trees are mostly ABILITIES (Alpha's own and Nova techniques, each with its own shape,
// pose and look; upgrades change what one does), with a few passives and keystones that change play. Any four
// learned abilities go on the ability keys (the book's loadout strip).
// Two class points per level gained. General trees progress by practice.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/SkillIds.h"
#include "cube/TravelLessons.h"
#include "cube/SoundIds.h"
#include "cube/SpellCueIds.h"
#include "cube/BootWear.h"
#include "cube/SkillTreeBook.h"
#include "cube/SkillTreeFx.h"
#include "cube/StatCurves.h"
#include "cube/BytesIO.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <string>

namespace cube {
namespace skill_tree {

enum Tree { TreeClass = 0, TreeSpecA, TreeSpecB, TreeSpecC, TreeSpecD, TreeSurvival, TreeMovement, TreeCraft, TreeTrade, TreeExplore, TreeCombat, TreeCount };
// 2.2.19 the mage's two new specializations (EntityData::specialization; ranged-mage, notes2219).
enum MageSpec { SpecFire = 0, SpecWater = 1, SpecEarth = 2, SpecElectric = 3 };
inline int specCount(int cls) { return cls == ClassMage ? 4 : 2; }
inline int specOfTree(int tree) { return tree >= TreeSpecA && tree <= TreeSpecD ? tree - TreeSpecA : -1; }
inline int practiceOf(int tree) { return tree >= TreeSurvival && tree <= TreeCombat ? tree - TreeSurvival : -1; }
enum Kind : unsigned char { KindPassive = 0, KindActive, KindUpgrade, KindKeystone };
constexpr int KindUltimateLabel = 16; // 2.2.222: kindName's word for an ultimate (its node is a KindActive)
// The icons (12 x 12 masks in SkillTreeView.inl, shaded and edged procedurally in Alpha's icon rule).
enum Glyph : unsigned char {
    GSword, GShield, GHeart, GBoot, GWing, GWave, GHand, GPick, GLeaf, GFish, GHammer, GCoin, GScales, GScroll,
    GBanner, GEye, GMap, GLamp, GChest, GCompass, GBow, GArrow, GDagger, GFist, GStaff, GFlame, GDrop, GBolt,
    GSkull, GStar, GClock, GTarget, GMask, GMoon, GCrown, GFlask, GMeat, GFeather, GPaw, GAnchor, GRune, GSwirl,
    GHorn, GPlus, GAnvil, GAxe, GSnow, GFoot, GBed, GMountain,
    // 2.2.222 the ultimates' own icons (gold-rimmed: SkillTreeView.inl icon)
    GUltFissure, GUltRampage, GUltDome, GUltHunt, GUltComet, GUltPhantom, GUltRift, GUltMeteor, GUltTide, GUltPeak,
    GUltCrown, GUltLotus, GUltExecute, GUltTempest, GUltSigil, GUltOath, GUltProphecy, GGlyphCount
};
constexpr int GUltFirst = GUltFissure;
enum Tone : unsigned char {
    ToneRed, ToneGreen, ToneBrown, ToneGold, ToneBlue, ToneSteel, ToneFire, ToneWater, ToneShadow, ToneNature,
    ToneArcane, ToneStone, ToneTeal, ToneBlood, ToneIndigo, ToneCount
};

struct Node {
    unsigned short id;
    unsigned char cls;   // ClassNone for the general trees
    unsigned char tree;  // Tree
    unsigned char col, row, ranks, cost;
    unsigned short need; // prerequisite node id (0: none)
    unsigned char needRank;
    unsigned char kind, group, glyph, tone;
    Fx e1; float v1;
    Fx e2; float v2;
    short ability;       // FxAb* nodes: the Alpha ability id or technique id
    const wchar_t *name;
    const wchar_t *text; // %1 / %2: the totals of e1 / e2 at the rank shown
};

// ---- techniques (Nova actives; SkillTreeWorld.h runs them, SkillTreeView.inl draws them) ---------------
// 2.2.19: each technique is a shape (around you, a cone or a line along your aim, a spot ahead, a chain from
// foe to foe), a timing (at once, after a delay, pulsing for a while, following you), what it does to the
// foes it strikes (damage, knock or pull, slow, stun, burning, life drain) and to you (a boon, a heal, a ward,
// a leap or a dash, a taunt, mana), a pose the caster strikes while it goes off and a look (SkillTreeView.inl
// draws it with Nova's particles: rocks, spikes, arcs, rain, a meteor, a pillar, a wall, a breath...).
enum TechniqueFlag : unsigned short {
    TkBoon = 1, TkHeal = 2, TkHit = 4, TkTaunt = 8, TkLeap = 16, TkBuff = 32, TkAllies = 64, TkMana = 128,
    TkMend = 256, // each pulse heals you and the friends inside its area
    // 2.2.222 ultimates (the player: "for every class and for every sub class, can you create an ultimate ability that's at
    // the end of the skill tree? Make it super awesome and special. It should need a lot of mana to use for each one."):
    TkUltimate = 512, // an ultimate (or one of its phases): no echo, no recovery refresh, bosses resist it, a stun
                      // during its wind-up breaks it
    TkHop = 1024,     // each beat but the last springs the caster on along its live aim (leap, lift, zigzag)
    TkAround = 2048   // a chain finds the nearest foe in any direction (not only along the aim)
};
enum Shape : unsigned char { ShSelf, ShRing, ShCone, ShLine, ShPoint, ShChain };
enum Look : unsigned char {
    LkBurst, LkShock, LkSpikes, LkPillar, LkBolt, LkRain, LkSpiral, LkWall, LkBreath, LkMeteor, LkMotes, LkSmoke,
    LkVines, LkRunes, LkSplash, LkFlames, LkRocks, LkWard, LkBlades, LkStars, LkSlash, LkTrail, LkWave, LkQuake,
    LkBubbles, LkLowCut, LkLookCount
};
struct Technique {
    unsigned char glyph = GStar, tone = ToneSteel;
    int cooldownMs = 10000;
    float mana = 0.f;          // share of the mana bar
    unsigned short flags = 0;
    Fx b1 = FxNone; float v1 = 0.f; Fx b2 = FxNone; float v2 = 0.f; int boonMs = 0;
    float heal = 0.f;          // share of max health: on cast (TkHeal), or each pulse (TkMend)
    float aura = 10.f;         // the reach of a taunt and of a heal shared with friends
    unsigned char shape = ShSelf;
    // ring: radius; cone: reach and half-angle (degrees); line: length and half-width; point: distance and
    // radius; chain: reach and jumps after the first foe.
    float range = 0.f, width = 0.f;
    float power = 0.f, knock = 0.f; int slowMs = 0; float stun = 0.f; bool magical = false;
    float burn = 0.f, drain = 0.f;
    int delayMs = 0, pulses = 1, pulseMs = 0; bool follow = false;
    unsigned char buffType = 0; int buffMs = 0; float buffStrength = 0.f; // buff strength: x maxHP for a ward
    float leap = 0.f;          // blocks a second along the aim (negative: away)
    unsigned char look = LkBurst;
    int pose = 0, poseMs = 600; // AnimationId the caster shows (client only)
    float r = 1.f, g = 1.f, b = 1.f;
    int sound = -1;
    // 2.2.222 ultimates: the next phase (a technique index) that begins `thenMs` after this one's last beat, the
    // height of a leap (blocks a second; 0: Alpha's spring), a hop's swing from side to side (degrees) and the
    // sound of each strike.
    short then = -1; int thenMs = 0;
    float lift = 0.f, zigzag = 0.f;
    int hitSound = -1;
    int landSound = -1; // Patch 733: heard at a struck foe, only when the blow lands
    int strokeMs = 0;   // Patch 749: the left button's next attack waits this long, so the stroke is seen through
};
struct Make {
    Technique t;
    Make &icon(int glyph, int tone) { t.glyph = (unsigned char)glyph; t.tone = (unsigned char)tone; return *this; }
    Make &cost(int ms, float mana) { t.cooldownMs = ms; t.mana = mana; return *this; }
    Make &boon(int ms, Fx a, float va, Fx b = FxNone, float vb = 0.f) { t.flags |= TkBoon; t.boonMs = ms; t.b1 = a; t.v1 = va; t.b2 = b; t.v2 = vb; return *this; }
    Make &heal(float share, bool allies = false, float reach = 10.f) { t.flags |= TkHeal; if (allies) t.flags |= TkAllies; t.heal = share; t.aura = reach; return *this; }
    Make &mend(float share) { t.flags |= TkMend; t.heal = share; return *this; }
    Make &ring(float radius) { t.shape = ShRing; t.range = radius; t.width = radius; return *this; }
    Make &cone(float reach, float halfDeg) { t.shape = ShCone; t.range = reach; t.width = halfDeg; return *this; }
    Make &line(float length, float half) { t.shape = ShLine; t.range = length; t.width = half; return *this; }
    Make &point(float distance, float radius) { t.shape = ShPoint; t.range = distance; t.width = radius; return *this; }
    Make &chain(float reach, int jumps) { t.shape = ShChain; t.range = reach; t.width = float(jumps); return *this; }
    Make &hit(float power, bool magical) { t.flags |= TkHit; t.power = power; t.magical = magical; return *this; }
    Make &knock(float k) { t.knock = k; return *this; }
    Make &slow(int ms) { t.slowMs = ms; return *this; }
    Make &stun(float s) { t.stun = s; return *this; }
    Make &burn(float b) { t.burn = b; return *this; }
    Make &drain(float d) { t.drain = d; return *this; }
    Make &field(int delay, int pulses, int every, bool follow = false) { t.delayMs = delay; t.pulses = pulses; t.pulseMs = every; t.follow = follow; return *this; }
    Make &buff(int type, int ms, float strength) { t.flags |= TkBuff; t.buffType = (unsigned char)type; t.buffMs = ms; t.buffStrength = strength; return *this; }
    Make &leap(float speed) { t.flags |= TkLeap; t.leap = speed; return *this; }
    Make &taunt(float reach) { t.flags |= TkTaunt; t.aura = reach; return *this; }
    Make &mana(float share) { t.flags |= TkMana; t.buffStrength = share; return *this; }
    Make &ult() { t.flags |= TkUltimate; return *this; }
    Make &then(int index, int ms) { t.then = short(index); t.thenMs = ms; return *this; }
    Make &hop(float zigzag) { t.flags |= TkHop; t.zigzag = zigzag; return *this; }
    Make &lift(float up) { t.lift = up; return *this; }
    Make &around() { t.flags |= TkAround; return *this; }
    Make &thud(int sound) { t.hitSound = sound; return *this; }
    Make &land(int sound) { t.landSound = sound; return *this; }
    Make &stroke(int ms) { t.strokeMs = ms; return *this; }
    Make &look(int look, int pose, int poseMs, float r, float g, float b, int sound)
    {
        t.look = (unsigned char)look; t.pose = pose; t.poseMs = poseMs; t.r = r; t.g = g; t.b = b; t.sound = sound;
        return *this;
    }
};
enum TechniqueIndex {
    // general
    TkBandage, TkBattleFocus,
    // Warrior, Berserker, Guardian
    TkWarCry, TkSecondWind, TkShockwave, TkCharge, TkSunder, TkHamstring,
    TkBloodlust, TkRampage, TkReave, TkBloodLeap,
    TkShieldWall, TkRallyBanner, TkShieldBash, TkBastion,
    // Ranger, Sniper, Scout
    TkEagleEye, TkCaltrops, TkVolley, TkSnareTrap, TkPiercingArrow,
    TkSteadyAim, TkConcussive, TkHeadshot, TkExplosiveShot, TkBarrage,
    TkFleetfoot, TkSmokePellet, TkSweepingShot, TkFalconStrike, TkTumbleShot,
    // Mage, Fire, Water, Earth, Electric
    TkArcaneSurge, TkArcaneMissiles, TkFrostNova, TkArcaneOrb,
    TkCombustion, TkFlameWave, TkMeteor, TkFlamePillar, TkDragonBreath, TkRingOfFire,
    TkTidalMend, TkUndertow, TkHealingRain, TkTidalWave, TkBubbleWard, TkWhirlpool,
    TkStoneSpikes, TkBoulderToss, TkEarthquake, TkGraniteHide, TkEarthenWall, TkPetrify, TkLandslide,
    TkChainLightning, TkThunderclap, TkStaticField, TkLightningStrike, TkOvercharge, TkBallLightning, TkSparkDash,
    // Rogue, Assassin, Ninja
    TkShadowstep, TkSmokeBomb, TkFanOfKnives, TkGouge, TkEviscerate, TkTumble,
    TkPoisonBlades, TkMarkDeath, TkToxicCloud, TkAmbushStrike,
    TkFlicker, TkIronCaltrops, TkBladeStorm, TkKunaiVolley, TkShadowLeap,
    // Runekeeper, Warden, Seer
    TkRuneWard, TkGlyphBurst, TkRuneTrap, TkRunicChains, TkSigilPower, TkRuneBlade,
    TkStoneskin, TkEarthGrasp, TkBastionRune,
    TkForesight, TkMendingRune, TkStarfall,
    // 2.2.222 the ultimates (one at the foot of every class and specialization tree) and their later phases
    // (no node of their own). Appended: technique ids are never saved, but keep the old ones where they were.
    TkUltEarthsplitter, TkUltAftershock,
    TkUltRampage, TkUltRampageFinale,
    TkUltBulwark, TkUltBulwarkBreak,
    TkUltWildHunt,
    TkUltComet, TkUltCometShards,
    TkUltPhantom,
    TkUltSingularity, TkUltCollapse,
    TkUltMeteorFall, TkUltFirestorm,
    TkUltTide, TkUltEbb,
    TkUltMountain, TkUltTitanFist,
    TkUltStormCrown, TkUltThunderfall,
    TkUltLotus, TkUltLotusBloom,
    TkUltExecution, TkUltShadowBloom,
    TkUltTempest, TkUltKunaiBurst,
    TkUltSigil, TkUltSigilSecond, TkUltSigilThird,
    TkUltGrasp, TkUltGraspCrush,
    TkUltProphecy, TkUltGreatStar,
    TechniqueTotal
};
static_assert(TechniqueTotal <= TechniqueCapacity, "technique ids 3000..3199");
constexpr short tid(int index) { return short(TechniqueFirst + index); }

inline const Technique &technique(int index)
{
    static const std::array<Technique, TechniqueTotal> table = [] {
        std::array<Technique, TechniqueTotal> t{};
        const bool spell = true, blade = false;
        // ---- general ----
        t[TkBandage] = Make().icon(GPlus, ToneRed).cost(60000, 0.f).heal(.12f).boon(8000, FxRegen, .01f)
            .look(LkMotes, AnimationDrink, 900, .95f, .90f, .85f, SoundPickup).t;
        t[TkBattleFocus] = Make().icon(GTarget, ToneSteel).cost(45000, .05f).boon(8000, FxCritChance, .15f, FxParryWindow, 60.f)
            .look(LkMotes, AnimationBlock, 500, 1.f, 1.f, .80f, SoundCharge2).t;
        // ---- Warrior ----
        t[TkWarCry] = Make().icon(GHorn, ToneSteel).cost(18000, .08f).taunt(12.f).boon(6000, FxDamageTaken, .15f, FxStunResist, .30f)
            .look(LkShock, AnimationScream, 700, 1.f, .85f, .45f, SoundCry).t;
        t[TkSecondWind] = Make().icon(GPlus, ToneRed).cost(45000, 0.f).heal(.16f).boon(6000, FxRegen, .015f)
            .look(LkMotes, AnimationBulwark, 600, .55f, 1.f, .55f, SoundUpgrade2).t;
        t[TkShockwave] = Make().icon(GMountain, ToneStone).cost(12000, .12f).line(13.f, 1.6f).hit(1.5f, blade).knock(8.f).slow(1500)
            .look(LkSpikes, AnimationGuardianCrushStrike, 600, .80f, .68f, .50f, SoundSlamGround).t;
        t[TkCharge] = Make().icon(GBoot, ToneSteel).cost(14000, .10f).line(14.f, 1.4f).leap(34.f).hit(1.1f, blade).stun(.5f).knock(6.f)
            .look(LkTrail, AnimationMonsterCharge, 450, .85f, .85f, .90f, SoundSmashJump).t;
        t[TkSunder] = Make().icon(GAxe, ToneSteel).cost(10000, .08f).point(3.5f, 2.2f).hit(2.6f, blade).stun(.35f)
            .look(LkSlash, AnimationOverheadChop, 500, 1.f, .90f, .70f, SoundSmash1).t;
        // Patch 730 (the player: Hamstring "didn't do any damage"): a real cut, harder than a plain swing (was 0.8).
        // Patch 733 (the player: "The animation for the hamstring ability is still dog shit. It doesn't even look
        // like I do anything. There's no sound effect"). Its pose was Alpha's left sweep cut off at 400 ms,
        // which is that sweep's wind-up and little more, so the cut itself never showed, and its only sound
        // was the light swing. It is now its own low cut (AnimationHamstring: the blade drawn back on the
        // right, swept through at shin height as the body turns with it, and held), a long blade's sound as
        // it goes, a crescent of steel along the ground (LkLowCut), and a blade's bite with a spray of red at
        // every foe it catches.
        // Patch 749 (the player: "The hamstring ability still doesn't do any kind of sword swing. It just does an
        // effect, again, with no sound effect"). None of patch 733's cut or sounds ever reached the screen, for
        // three reasons that had nothing to do with the pose itself: a key press's sounds, sparks and blows were
        // written after the frame's had been played and then dropped (GameController.cpp `pressed`); the pose was
        // refused for ten seconds after any ordinary attack, which is all of a fight (SkillTreeView.inl pose); and
        // out of a fight the weapon stayed on the back while the empty hand swept (Animation.cpp `skillArmed`).
        // The cut is now heard as Alpha's own weapon swing (SoundSwing, pitched as Alpha pitches it for the
        // weapon held), the blade leaves its trail, and the left button's next attack waits 400 ms for the cut.
        t[TkHamstring] = Make().icon(GSword, ToneSteel).cost(9000, .06f).cone(5.5f, 70.f).hit(1.6f, blade).slow(4000)
            .land(SoundSwordHit03).stroke(400).look(LkLowCut, AnimationHamstring, 620, .90f, .90f, 1.f, SoundSwing).t;
        t[TkBloodlust] = Make().icon(GSkull, ToneBlood).cost(30000, .12f).boon(8000, FxAttackSpeed, .30f, FxLifeSteal, .06f)
            .look(LkMotes, AnimationScream, 600, 1.f, .25f, .20f, SoundCry).t;
        t[TkRampage] = Make().icon(GMountain, ToneFire).cost(16000, .18f).ring(6.f).hit(2.0f, blade).knock(10.f).stun(.4f)
            .look(LkQuake, AnimationSmash, 600, 1.f, .55f, .25f, SoundSlamGround).t;
        t[TkReave] = Make().icon(GAxe, ToneBlood).cost(11000, .10f).cone(6.5f, 100.f).hit(1.4f, blade).drain(.30f)
            .look(LkSlash, AnimationTwoHandedSpin, 500, .90f, .15f, .20f, SoundLongBlade1).t;
        t[TkBloodLeap] = Make().icon(GFoot, ToneBlood).cost(14000, .10f).point(12.f, 3.5f).leap(30.f).field(520, 1, 0).hit(1.7f, blade).knock(8.f)
            .look(LkQuake, AnimationSmash, 700, .90f, .20f, .20f, SoundSmashJump).t;
        t[TkShieldWall] = Make().icon(GShield, ToneStone).cost(25000, .10f).boon(4000, FxDamageTaken, .40f, FxRunSpeed, -.30f)
            .look(LkWard, AnimationBlock, 4000, .55f, .75f, 1.f, SoundBulwark).t;
        t[TkRallyBanner] = Make().icon(GBanner, ToneGold).cost(40000, .20f).heal(.10f, true, 10.f).boon(8000, FxArmor, .25f)
            .look(LkPillar, AnimationPresentItem, 800, 1.f, .85f, .40f, SoundLevelUp2).t;
        t[TkShieldBash] = Make().icon(GShield, ToneSteel).cost(10000, .06f).point(2.8f, 2.f).hit(.9f, blade).stun(.9f).knock(12.f)
            .look(LkShock, AnimationBlockStrike, 450, .85f, .90f, 1.f, SoundShieldSlam).t;
        t[TkBastion] = Make().icon(GMountain, ToneStone).cost(30000, .15f).ring(5.f).field(0, 6, 800, true).hit(.35f, blade).knock(14.f)
            .boon(5000, FxDamageTaken, .20f).look(LkWall, AnimationBulwark, 800, .70f, .68f, .62f, SoundBulwark).t;
        // ---- Ranger ----
        t[TkEagleEye] = Make().icon(GEye, ToneNature).cost(25000, .10f).boon(8000, FxCritChance, .20f, FxFarShot, .15f)
            .look(LkMotes, AnimationDrawBow, 600, .70f, 1.f, .55f, SoundUpgrade2).t;
        t[TkCaltrops] = Make().icon(GStar, ToneNature).cost(18000, .12f).ring(5.f).field(0, 5, 1000).hit(.35f, blade).slow(1500)
            .look(LkBlades, AnimationThrow, 450, .75f, .70f, .55f, SoundSpikeTrap).t;
        t[TkVolley] = Make().icon(GArrow, ToneNature).cost(16000, .14f).point(16.f, 3.5f).field(890, 4, 350).hit(.55f, blade)
            .look(LkRain, AnimationShoot, 600, .85f, .78f, .60f, SoundSalvo2).t;
        t[TkSnareTrap] = Make().icon(GLeaf, ToneNature).cost(20000, .10f).point(6.f, 2.5f).field(800, 1, 0).hit(.4f, blade).slow(5000).stun(.8f)
            .look(LkVines, AnimationThrow, 450, .45f, .85f, .30f, SoundSpikeTrap).t;
        t[TkPiercingArrow] = Make().icon(GArrow, ToneTeal).cost(9000, .08f).line(24.f, 1.f).hit(1.9f, blade)
            .look(LkTrail, AnimationShoot, 500, .60f, 1.f, .90f, SoundHitArrowCritical).t;
        t[TkSteadyAim] = Make().icon(GTarget, ToneTeal).cost(30000, .10f).boon(6000, FxRanged, .35f, FxCritDamage, .25f)
            .look(LkMotes, AnimationDrawBow, 700, .45f, 1.f, .95f, SoundCharge2).t;
        t[TkConcussive] = Make().icon(GArrow, ToneTeal).cost(16000, .15f).ring(5.f).hit(1.2f, blade).knock(18.f).stun(.25f).leap(-26.f)
            .look(LkShock, AnimationKick, 450, .55f, .95f, 1.f, SoundExplosion).t;
        t[TkHeadshot] = Make().icon(GTarget, ToneTeal).cost(18000, .12f).chain(30.f, 0).hit(3.2f, blade).stun(.3f)
            .look(LkTrail, AnimationDrawBow, 700, 1.f, .95f, .80f, SoundHitArrowCritical).t;
        t[TkExplosiveShot] = Make().icon(GFlame, ToneTeal).cost(14000, .14f).point(18.f, 3.5f).field(400, 1, 0).hit(1.6f, blade).knock(10.f).burn(.3f)
            .look(LkBurst, AnimationShoot, 500, 1.f, .60f, .25f, SoundExplosion).t;
        t[TkBarrage] = Make().icon(GBow, ToneTeal).cost(15000, .14f).cone(14.f, 25.f).field(0, 4, 250).hit(.6f, blade)
            .look(LkTrail, AnimationShoot, 1000, .75f, .95f, .85f, SoundSalvo2).t;
        t[TkFleetfoot] = Make().icon(GBoot, ToneGreen).cost(30000, .10f).boon(6000, FxRunSpeed, .35f, FxEvasion, .20f)
            .look(LkMotes, AnimationDashForward, 400, .70f, 1.f, .50f, SoundSwirl).t;
        t[TkSmokePellet] = Make().icon(GMoon, ToneGreen).cost(35000, .15f).buff(BuffCamouflage, 4000, 0.f).boon(4000, FxBackstab, .30f)
            .look(LkSmoke, AnimationThrow, 400, .70f, .75f, .80f, SoundMagic02).t;
        t[TkSweepingShot] = Make().icon(GWing, ToneGreen).cost(10000, .10f).cone(10.f, 60.f).hit(.9f, blade).knock(6.f)
            .look(LkTrail, AnimationShoot, 450, .70f, 1.f, .55f, SoundSwing).t;
        t[TkFalconStrike] = Make().icon(GFeather, ToneGreen).cost(15000, .12f).chain(20.f, 3).hit(1.0f, blade).slow(1500)
            .look(LkTrail, AnimationPresentItem, 600, .85f, .80f, .60f, SoundBird1).t;
        t[TkTumbleShot] = Make().icon(GFoot, ToneGreen).cost(12000, .10f).leap(-28.f).cone(9.f, 30.f).hit(1.1f, blade)
            .look(LkTrail, AnimationDiveBite, 450, .80f, 1.f, .70f, SoundRoll).t;
        // ---- Mage ----
        t[TkArcaneSurge] = Make().icon(GBolt, ToneArcane).cost(40000, 0.f).mana(.50f).boon(6000, FxSpell, .15f)
            .look(LkSpiral, AnimationCastSpell, 700, .75f, .55f, 1.f, SoundMagic0256).t;
        t[TkArcaneMissiles] = Make().icon(GStar, ToneArcane).cost(10000, .14f).chain(18.f, 2).field(0, 3, 280).hit(.7f, spell)
            .look(LkBolt, AnimationLeftCast, 800, .80f, .55f, 1.f, SoundChannelHit).t;
        t[TkFrostNova] = Make().icon(GSnow, ToneWater).cost(16000, .20f).ring(7.f).hit(1.f, spell).slow(3000).stun(.2f)
            .look(LkShock, AnimationCastSpell, 500, .65f, .92f, 1.f, SoundMagic02).t;
        t[TkArcaneOrb] = Make().icon(GSwirl, ToneArcane).cost(14000, .18f).point(15.f, 3.f).field(700, 3, 500).hit(.8f, spell).knock(-4.f)
            .look(LkSpiral, AnimationFireball, 600, .70f, .50f, 1.f, SoundMagic0256).t;
        t[TkCombustion] = Make().icon(GFlame, ToneFire).cost(35000, .15f).boon(8000, FxCritChance, .25f, FxBurn, .50f)
            .look(LkFlames, AnimationCastSpell, 600, 1.f, .50f, .15f, SoundFireball).t;
        t[TkFlameWave] = Make().icon(GFlame, ToneFire).cost(14000, .25f).ring(8.f).hit(2.f, spell).knock(12.f).burn(.3f)
            .look(LkFlames, AnimationCastSpell, 500, 1.f, .45f, .10f, SoundExplosion).t;
        t[TkMeteor] = Make().icon(GStar, ToneFire).cost(24000, .30f).point(18.f, 4.5f).field(1100, 1, 0).hit(3.2f, spell).knock(14.f).stun(.5f).burn(.4f)
            .look(LkMeteor, AnimationFireballCharge, 1000, 1.f, .50f, .12f, SoundFireball).t;
        t[TkFlamePillar] = Make().icon(GFlame, ToneFire).cost(15000, .18f).point(12.f, 2.6f).field(250, 5, 400).hit(.6f, spell).burn(.25f)
            .look(LkPillar, AnimationSupportRay, 900, 1.f, .55f, .15f, SoundFireTrap).t;
        t[TkDragonBreath] = Make().icon(GFlame, ToneFire).cost(12000, .18f).cone(9.f, 35.f).field(0, 5, 220).hit(.45f, spell).burn(.35f)
            .look(LkBreath, AnimationFirebolt, 1100, 1.f, .50f, .10f, SoundFireball).t;
        t[TkRingOfFire] = Make().icon(GSwirl, ToneFire).cost(22000, .22f).ring(6.f).field(0, 6, 700, true).hit(.45f, spell).burn(.4f)
            .look(LkFlames, AnimationCastSpell, 600, 1.f, .40f, .10f, SoundFireTrap).t;
        // Water: the player on 2.2.18 "Make the healing for the water mage less strong starting out ... It should be
        // pretty bad and basic at first": the heals start small; Tidewater, Spring Tide, Monsoon and Ocean's
        // Grace grow them.
        t[TkTidalMend] = Make().icon(GDrop, ToneWater).cost(30000, .22f).heal(.10f, true, 10.f)
            .look(LkSplash, AnimationHealingStream, 700, .35f, .75f, 1.f, SoundWatersplash).t;
        t[TkUndertow] = Make().icon(GWave, ToneWater).cost(18000, .20f).ring(9.f).hit(.9f, spell).knock(-8.f).stun(.5f)
            .look(LkWave, AnimationCastSpell, 600, .25f, .55f, 1.f, SoundWatersplashHit).t;
        t[TkHealingRain] = Make().icon(GDrop, ToneWater).cost(32000, .25f).point(8.f, 4.5f).field(300, 6, 800).mend(.02f)
            .look(LkRain, AnimationSupportRay, 800, .45f, .80f, 1.f, SoundWaterSplash01).t;
        t[TkTidalWave] = Make().icon(GWave, ToneWater).cost(14000, .20f).line(15.f, 2.6f).hit(1.3f, spell).knock(16.f)
            .look(LkWave, AnimationFireball, 600, .30f, .65f, 1.f, SoundWatersplashHit).t;
        t[TkBubbleWard] = Make().icon(GShield, ToneWater).cost(28000, .18f).buff(BuffManashield, 8000, .15f)
            .look(LkBubbles, AnimationBulwark, 600, .55f, .85f, 1.f, SoundWaterSplash01).t;
        t[TkWhirlpool] = Make().icon(GSwirl, ToneWater).cost(20000, .22f).point(12.f, 4.f).field(400, 5, 600).hit(.35f, spell).knock(-10.f).slow(1200)
            .look(LkSpiral, AnimationCastSpell, 700, .30f, .60f, 1.f, SoundWatersplash).t;
        // Earth (2.2.19).
        t[TkStoneSpikes] = Make().icon(GMountain, ToneStone).cost(10000, .14f).line(14.f, 1.6f).hit(1.6f, spell).knock(4.f).stun(.3f)
            .look(LkSpikes, AnimationQuake, 600, .72f, .62f, .48f, SoundSpikeTrap).t;
        t[TkBoulderToss] = Make().icon(GMountain, ToneBrown).cost(12000, .16f).point(15.f, 3.f).field(600, 1, 0).hit(2.2f, spell).knock(10.f).stun(.5f)
            .look(LkRocks, AnimationThrowRock, 600, .62f, .50f, .36f, SoundSmashHit2).t;
        t[TkEarthquake] = Make().icon(GMountain, ToneBrown).cost(22000, .24f).ring(8.f).field(0, 5, 700, true).hit(.55f, spell).slow(1500).stun(.15f)
            .look(LkQuake, AnimationStomp, 900, .66f, .56f, .42f, SoundSlamGround).t;
        t[TkGraniteHide] = Make().icon(GShield, ToneStone).cost(30000, .12f).boon(8000, FxArmor, .40f, FxStunResist, .50f)
            .look(LkRocks, AnimationBulwark, 600, .70f, .66f, .60f, SoundBulwark).t;
        t[TkEarthenWall] = Make().icon(GMountain, ToneStone).cost(24000, .20f).point(5.f, 3.5f).field(0, 8, 600).hit(.2f, spell).knock(16.f)
            .look(LkWall, AnimationGuardianCrushStrike, 600, .68f, .60f, .50f, SoundSlamGround).t;
        t[TkPetrify] = Make().icon(GSkull, ToneStone).cost(20000, .18f).chain(16.f, 0).hit(.8f, spell).stun(1.f).slow(4000)
            .look(LkRunes, AnimationSupportRay, 700, .78f, .74f, .66f, SoundMagic02).t;
        t[TkLandslide] = Make().icon(GMountain, ToneBrown).cost(18000, .24f).cone(12.f, 40.f).hit(1.8f, spell).knock(18.f)
            .look(LkRocks, AnimationCastSpell, 600, .60f, .48f, .34f, SoundExplosion).t;
        // Electric (2.2.19).
        t[TkChainLightning] = Make().icon(GBolt, ToneIndigo).cost(9000, .14f).chain(18.f, 4).hit(1.1f, spell).stun(.15f)
            .look(LkBolt, AnimationLeftCast, 500, .80f, .85f, 1.f, spellsound::ElectricZap).t;
        t[TkThunderclap] = Make().icon(GBolt, ToneIndigo).cost(15000, .18f).ring(7.f).hit(1.3f, spell).stun(.6f).knock(8.f)
            .look(LkShock, AnimationQuake, 500, .75f, .80f, 1.f, spellsound::ElectricThunder).t;
        t[TkStaticField] = Make().icon(GSwirl, ToneIndigo).cost(20000, .20f).ring(5.f).field(0, 8, 500, true).hit(.25f, spell).slow(800)
            .look(LkBolt, AnimationCastSpell, 600, .70f, .80f, 1.f, spellsound::ElectricCast).t;
        t[TkLightningStrike] = Make().icon(GBolt, ToneIndigo).cost(16000, .22f).point(18.f, 2.5f).field(500, 1, 0).hit(2.8f, spell).stun(.7f)
            .thud(spellsound::ElectricThunder).look(LkPillar, AnimationSupportRay, 600, .85f, .90f, 1.f, spellsound::ElectricCast).t;
        t[TkOvercharge] = Make().icon(GBolt, ToneArcane).cost(30000, .10f).boon(6000, FxAttackSpeed, .30f, FxCritChance, .15f)
            .look(LkBolt, AnimationCastSpell, 600, .80f, .80f, 1.f, spellsound::ElectricCast).t;
        t[TkBallLightning] = Make().icon(GStar, ToneIndigo).cost(18000, .20f).point(13.f, 3.f).field(500, 6, 450).hit(.4f, spell).stun(.1f)
            .look(LkSpiral, AnimationFireball, 600, .75f, .80f, 1.f, spellsound::ElectricCast).t;
        t[TkSparkDash] = Make().icon(GBolt, ToneTeal).cost(12000, .12f).line(14.f, 1.4f).leap(36.f).hit(.9f, spell).stun(.4f)
            .look(LkTrail, AnimationDashForward, 400, .80f, .90f, 1.f, spellsound::ElectricZap).t;
        // ---- Rogue ----
        t[TkShadowstep] = Make().icon(GFoot, ToneShadow).cost(12000, .10f).leap(34.f).boon(3000, FxBackstab, .50f)
            .look(LkSmoke, AnimationDashForward, 400, .55f, .40f, .85f, SoundRoll).t;
        t[TkSmokeBomb] = Make().icon(GMask, ToneShadow).cost(40000, .15f).buff(BuffCamouflage, 8000, 0.f).ring(5.f).hit(.1f, blade).slow(3000)
            .look(LkSmoke, AnimationThrow, 400, .55f, .55f, .60f, SoundMagic02).t;
        t[TkFanOfKnives] = Make().icon(GDagger, ToneShadow).cost(10000, .10f).ring(5.f).hit(.8f, blade).burn(.25f)
            .look(LkBlades, AnimationSwirlStrike, 450, .80f, .80f, .90f, SoundBlade1).t;
        t[TkGouge] = Make().icon(GFist, ToneShadow).cost(14000, .08f).point(2.5f, 1.8f).hit(.6f, blade).stun(1.f)
            .look(LkSlash, AnimationRightStab, 400, .90f, .90f, .95f, SoundPunch1).t;
        t[TkEviscerate] = Make().icon(GDagger, ToneBlood).cost(12000, .10f).point(2.8f, 1.8f).hit(2.8f, blade).burn(.5f)
            .look(LkSlash, AnimationPerforate, 500, .90f, .15f, .25f, SoundSwordHit03).t;
        t[TkTumble] = Make().icon(GFeather, ToneShadow).cost(10000, .06f).leap(-30.f).boon(2000, FxEvasion, .50f)
            .look(LkSmoke, AnimationDiveBite, 400, .60f, .55f, .75f, SoundRoll).t;
        t[TkPoisonBlades] = Make().icon(GDagger, ToneBlood).cost(30000, .10f).boon(10000, FxBurn, .60f)
            .look(LkMotes, AnimationPresentItem, 600, .45f, .95f, .30f, SoundDrink2).t;
        t[TkMarkDeath] = Make().icon(GSkull, ToneBlood).cost(30000, .10f).boon(8000, FxCritDamage, .50f, FxExecute, .30f)
            .look(LkRunes, AnimationScream, 600, .90f, .15f, .25f, SoundLichScream).t;
        t[TkToxicCloud] = Make().icon(GFlask, ToneBlood).cost(20000, .16f).point(9.f, 3.5f).field(200, 6, 700).hit(.3f, blade).burn(.5f).slow(1000)
            .look(LkSmoke, AnimationThrow, 450, .45f, .90f, .30f, SoundMagic02).t;
        t[TkAmbushStrike] = Make().icon(GMask, ToneBlood).cost(16000, .12f).leap(32.f).chain(10.f, 0).hit(2.2f, blade).stun(.3f)
            .look(LkSlash, AnimationAmbush, 500, .85f, .20f, .30f, SoundBlade2).t;
        t[TkFlicker] = Make().icon(GSwirl, ToneIndigo).cost(25000, .10f).boon(6000, FxAttackSpeed, .35f, FxEvasion, .15f)
            .look(LkMotes, AnimationDashLeft, 400, .55f, .55f, 1.f, SoundSwirl).t;
        t[TkIronCaltrops] = Make().icon(GStar, ToneIndigo).cost(18000, .15f).ring(6.f).field(0, 4, 900).hit(.4f, blade).slow(1800)
            .look(LkBlades, AnimationThrow, 400, .65f, .65f, .85f, SoundSpikeTrap).t;
        t[TkBladeStorm] = Make().icon(GSwirl, ToneIndigo).cost(18000, .18f).ring(4.5f).field(0, 6, 350, true).hit(.45f, blade)
            .look(LkBlades, AnimationCyclone, 2100, .70f, .70f, .95f, SoundSwirl).t;
        t[TkKunaiVolley] = Make().icon(GDagger, ToneIndigo).cost(11000, .10f).cone(14.f, 20.f).field(0, 3, 180).hit(.7f, blade)
            .look(LkTrail, AnimationThrow, 600, .75f, .75f, .95f, SoundBlade1).t;
        t[TkShadowLeap] = Make().icon(GMoon, ToneIndigo).cost(15000, .12f).leap(-32.f).ring(4.f).field(600, 1, 0).hit(1.4f, blade).stun(.4f)
            .look(LkSmoke, AnimationDiveBite, 450, .45f, .40f, .80f, SoundMagic02).t;
        // ---- Runekeeper ----
        t[TkRuneWard] = Make().icon(GRune, ToneTeal).cost(30000, .15f).buff(BuffManashield, 8000, .25f)
            .look(LkWard, AnimationBulwark, 600, .40f, 1.f, .90f, SoundManashield).t;
        t[TkGlyphBurst] = Make().icon(GRune, ToneArcane).cost(15000, .20f).ring(7.f).hit(1.5f, spell).knock(8.f).stun(.3f)
            .look(LkRunes, AnimationCastSpell, 500, .55f, 1.f, .85f, SoundChannelHit).t;
        t[TkRuneTrap] = Make().icon(GRune, ToneTeal).cost(18000, .16f).point(8.f, 3.f).field(1200, 1, 0).hit(2.4f, spell).stun(.6f)
            .look(LkRunes, AnimationPresentItem, 500, .45f, 1.f, .85f, SoundMagic0256).t;
        t[TkRunicChains] = Make().icon(GAnchor, ToneTeal).cost(14000, .16f).chain(16.f, 3).hit(.8f, spell).slow(3000)
            .look(LkBolt, AnimationSupportRay, 600, .40f, 1.f, .80f, SoundChannel2).t;
        t[TkSigilPower] = Make().icon(GStar, ToneTeal).cost(28000, .22f).ring(6.f).field(0, 6, 800).hit(.3f, spell).mend(.015f)
            .look(LkRunes, AnimationCastSpell, 700, .45f, 1.f, .75f, SoundUpgrade2).t;
        t[TkRuneBlade] = Make().icon(GSword, ToneTeal).cost(9000, .12f).cone(6.f, 70.f).hit(1.6f, spell)
            .look(LkSlash, AnimationRightSweep, 450, .45f, 1.f, .90f, SoundLongBlade2).t;
        t[TkStoneskin] = Make().icon(GMountain, ToneStone).cost(35000, .10f).boon(8000, FxArmor, .50f, FxStunResist, .60f)
            .look(LkRocks, AnimationBulwark, 600, .75f, .70f, .60f, SoundBulwark).t;
        t[TkEarthGrasp] = Make().icon(GHand, ToneStone).cost(20000, .15f).ring(8.f).hit(.8f, spell).knock(-4.f).slow(3500).stun(.3f)
            .look(LkVines, AnimationStomp, 600, .65f, .55f, .40f, SoundSlamGround).t;
        t[TkBastionRune] = Make().icon(GRune, ToneStone).cost(30000, .18f).ring(5.f).field(0, 6, 800, true).hit(.25f, spell).knock(12.f)
            .boon(5000, FxDamageTaken, .15f).look(LkWall, AnimationBulwark, 800, .65f, .80f, .70f, SoundBulwark).t;
        t[TkForesight] = Make().icon(GEye, ToneArcane).cost(28000, .10f).boon(6000, FxEvasion, .30f, FxCritChance, .10f)
            .look(LkMotes, AnimationCastSpell, 500, .80f, .65f, 1.f, SoundMagic02).t;
        t[TkMendingRune] = Make().icon(GRune, ToneWater).cost(30000, .25f).heal(.15f, true, 10.f).boon(6000, FxRegen, .012f)
            .look(LkRunes, AnimationHealingStream, 700, .55f, 1.f, .80f, SoundUpgrade2).t;
        t[TkStarfall] = Make().icon(GStar, ToneArcane).cost(20000, .22f).point(15.f, 4.f).field(500, 4, 400).hit(.8f, spell).mend(.025f)
            .look(LkMeteor, AnimationSupportRay, 900, .80f, .70f, 1.f, SoundMagic0256).t;
        // ---- 2.2.222 ultimates ----
        // Each costs most of the mana bar and recovers in two to three minutes (Archmage and the recovery nodes move
        // that little: techniqueMana / techniqueCooldown). Each has a wind-up the caster's pose and the look announce;
        // a stun before its first strike breaks it (stepFields: half the mana back, a short recovery). Bosses take
        // seven tenths of its blows and shrug off its stuns, and its knock barely moves them (strike). Its later
        // phases are techniques of their own (`then`), each with its own look. SkillTreeView.inl adds each one's
        // flourish (the dome, the comet's fall, the crown, the sigil...) and the camera's rumble.
        // Warrior: Earthsplitter. A great overhead blow after a roar; the ground splits along the aim, then shudders.
        t[TkUltEarthsplitter] = Make().icon(GUltFissure, ToneSteel).cost(150000, .85f).ult().taunt(16.f)
            .boon(8000, FxDamageTaken, .30f, FxStunResist, .60f).line(22.f, 2.4f).field(950, 1, 0).hit(4.0f, blade).knock(12.f)
            .stun(.7f).slow(3000).then(TkUltAftershock, 350).thud(SoundSlamGround)
            .look(LkSpikes, AnimationGuardianCrushStrike, 1200, .95f, .82f, .58f, SoundCry).t;
        t[TkUltAftershock] = Make().icon(GUltFissure, ToneSteel).ult().line(22.f, 2.f).field(0, 3, 450).hit(.9f, blade).knock(4.f)
            .slow(1500).thud(SoundSmashHit2).look(LkSpikes, 0, 0, .85f, .74f, .55f, -1).t;
        // Berserker: Worldbreaker. Four seismic leaps along your aim (steer them), each landing in a quake; a last
        // crater-blow when the rampage ends. Bloodlust runs through it.
        t[TkUltRampage] = Make().icon(GUltRampage, ToneBlood).cost(140000, .85f).ult().boon(9000, FxAttackSpeed, .40f, FxLifeSteal, .10f)
            .ring(5.5f).field(800, 4, 800, true).hop(0.f).leap(24.f).lift(9.f).hit(1.9f, blade).knock(10.f).stun(.35f)
            .then(TkUltRampageFinale, 150).thud(SoundSmashJump).look(LkQuake, AnimationSmash, 700, 1.f, .35f, .20f, SoundCry).t;
        t[TkUltRampageFinale] = Make().icon(GUltRampage, ToneBlood).ult().ring(8.f).field(0, 1, 0, true).hit(3.0f, blade).knock(16.f)
            .stun(.6f).thud(SoundSlamGround).look(LkMeteor, AnimationSmash, 600, 1.f, .30f, .18f, -1).t;
        // Guardian: Unbreakable Bulwark. A dome planted where you stand for 8 s: foes inside are thrown out at every
        // beat, you and your friends inside are mended, and it bursts outward as it falls.
        t[TkUltBulwark] = Make().icon(GUltDome, ToneStone).cost(150000, .85f).ult().taunt(16.f).boon(8000, FxDamageTaken, .55f, FxStunResist, .80f)
            .ring(7.f).field(600, 8, 1000).hit(.4f, blade).knock(14.f).mend(.03f).then(TkUltBulwarkBreak, 200).thud(SoundShieldSlam)
            .look(LkWard, AnimationBulwark, 1200, .70f, .82f, 1.f, SoundBulwark).t;
        t[TkUltBulwarkBreak] = Make().icon(GUltDome, ToneStone).ult().ring(7.5f).field(0, 1, 0).hit(2.2f, blade).knock(18.f).stun(.5f)
            .thud(SoundBulwark).look(LkShock, 0, 0, .70f, .82f, 1.f, -1).t;
        // Ranger: Wild Hunt. Three passes of a spirit falcon flock that finds foes all around you and rakes them.
        t[TkUltWildHunt] = Make().icon(GUltHunt, ToneNature).cost(130000, .80f).ult().around().boon(8000, FxRunSpeed, .30f, FxRanged, .25f)
            .chain(26.f, 6).field(500, 3, 550).hit(1.7f, blade).slow(2500).thud(SoundBird2)
            .look(LkTrail, AnimationPresentItem, 900, .85f, 1.f, .55f, SoundBird1).t;
        // Sniper: Skyfall Comet. One arrow loosed straight up; it comes back down as a comet on the spot ahead, and
        // its shards rain after it.
        t[TkUltComet] = Make().icon(GUltComet, ToneTeal).cost(150000, .90f).ult().point(30.f, 5.f).field(1400, 1, 0).hit(5.5f, blade)
            .knock(16.f).stun(.8f).burn(.4f).then(TkUltCometShards, 150).thud(SoundExplosion)
            .look(LkMeteor, AnimationDrawBow, 1400, .55f, 1.f, .95f, SoundCharge2).t;
        t[TkUltCometShards] = Make().icon(GUltComet, ToneTeal).ult().point(30.f, 6.5f).field(0, 4, 220).hit(.8f, blade).slow(2000)
            .thud(SoundHitArrowCritical).look(LkRain, 0, 0, .60f, 1.f, .92f, -1).t;
        // Scout: Phantom Step. Five dashes swinging left and right along your aim, cutting through all in the way;
        // blows slide off you meanwhile.
        t[TkUltPhantom] = Make().icon(GUltPhantom, ToneGreen).cost(120000, .80f).ult().boon(5000, FxEvasion, .45f, FxCritChance, .25f)
            .line(11.f, 1.8f).field(0, 5, 330, true).hop(38.f).leap(34.f).hit(1.4f, blade).stun(.25f).thud(SoundBlade2)
            .look(LkTrail, AnimationDashForward, 420, .70f, 1.f, .60f, SoundSwirl).t;
        // Mage: Arcane Singularity. A rift on the spot ahead drags foes into it for 2.4 s, then collapses in a nova.
        t[TkUltSingularity] = Make().icon(GUltRift, ToneArcane).cost(140000, .90f).ult().point(16.f, 6.f).field(600, 6, 400)
            .hit(.5f, spell).knock(-9.f).slow(1200).then(TkUltCollapse, 250).thud(SoundChannel2)
            .look(LkSpiral, AnimationSupportRay, 1200, .72f, .50f, 1.f, SoundMagic0256).t;
        t[TkUltCollapse] = Make().icon(GUltRift, ToneArcane).ult().point(16.f, 7.f).field(0, 1, 0).hit(4.2f, spell).knock(18.f).stun(.6f)
            .thud(SoundExplosion).look(LkBurst, 0, 0, .78f, .52f, 1.f, -1).t;
        // Fire: Meteor Fall. A great meteor called down on the spot ahead, leaving the crater burning.
        t[TkUltMeteorFall] = Make().icon(GUltMeteor, ToneFire).cost(150000, .95f).ult().point(20.f, 6.f).field(1600, 1, 0).hit(6.0f, spell)
            .knock(18.f).stun(.7f).burn(.8f).then(TkUltFirestorm, 300).thud(SoundExplosion)
            .look(LkMeteor, AnimationFireballCharge, 1600, 1.f, .45f, .10f, SoundFireball).t;
        t[TkUltFirestorm] = Make().icon(GUltMeteor, ToneFire).ult().point(20.f, 6.f).field(0, 5, 600).hit(.45f, spell).burn(.5f)
            .thud(SoundFireTrap).look(LkFlames, 0, 0, 1.f, .42f, .10f, -1).t;
        // Water: Great Tide. Heals you and your friends near you, then a wall of water rolls out along your aim; the
        // ebb that follows keeps mending everyone around you and draws foes back in.
        t[TkUltTide] = Make().icon(GUltTide, ToneWater).cost(140000, .90f).ult().heal(.25f, true, 16.f).line(22.f, 4.f).field(700, 1, 0)
            .hit(2.6f, spell).knock(20.f).slow(2500).then(TkUltEbb, 400).thud(SoundWatersplashHit)
            .look(LkWave, AnimationHealingStream, 1000, .30f, .65f, 1.f, SoundWatersplash).t;
        t[TkUltEbb] = Make().icon(GUltTide, ToneWater).ult().ring(10.f).field(0, 4, 900, true).hit(.3f, spell).knock(-5.f).mend(.035f)
            .thud(SoundWaterSplash01).look(LkSplash, 0, 0, .35f, .72f, 1.f, -1).t;
        // Earth: Rising Mountain. A spire of rock bursts up under the spot ahead and holds what it lifts; a titan's
        // fist of stone comes down on it.
        t[TkUltMountain] = Make().icon(GUltPeak, ToneStone).cost(150000, .90f).ult().point(14.f, 5.f).field(1000, 1, 0).hit(3.6f, spell)
            .knock(4.f).stun(1.f).then(TkUltTitanFist, 650).thud(SoundSlamGround)
            .look(LkSpikes, AnimationQuake, 1200, .70f, .60f, .46f, SoundSlamGround).t;
        t[TkUltTitanFist] = Make().icon(GUltPeak, ToneStone).ult().point(14.f, 6.f).field(0, 1, 0).hit(3.2f, spell).knock(16.f).slow(4000)
            .thud(SoundSmashHit2).look(LkRocks, 0, 0, .66f, .56f, .42f, -1).t;
        // Electric: Storm Crown. A crown of lightning over your head lashes the foes around you for 6 s; it ends in
        // a thunderfall.
        t[TkUltStormCrown] = Make().icon(GUltCrown, ToneIndigo).cost(140000, .90f).ult().around().boon(7000, FxRunSpeed, .20f, FxAttackSpeed, .25f)
            .chain(15.f, 3).field(500, 9, 650, true).hit(.95f, spell).stun(.2f).then(TkUltThunderfall, 200).thud(spellsound::ElectricZap)
            .look(LkBolt, AnimationCastSpell, 900, .80f, .88f, 1.f, spellsound::ElectricCast).t;
        t[TkUltThunderfall] = Make().icon(GUltCrown, ToneIndigo).ult().ring(8.f).field(0, 1, 0, true).hit(2.6f, spell).stun(.8f).knock(8.f)
            .thud(spellsound::ElectricThunder).look(LkPillar, 0, 0, .82f, .88f, 1.f, -1).t;
        // Rogue: Death Lotus. Spring up and let a lotus of daggers fall around you; it blooms as you land, and you
        // come down unseen.
        t[TkUltLotus] = Make().icon(GUltLotus, ToneShadow).cost(120000, .80f).ult().buff(BuffCamouflage, 2500, 0.f).leap(4.f).lift(10.f)
            .ring(8.f).field(350, 4, 300, true).hit(1.0f, blade).burn(.5f).slow(1000).then(TkUltLotusBloom, 100).thud(SoundBlade1)
            .look(LkBlades, AnimationSwirlStrike, 900, .80f, .75f, .95f, SoundSwirl).t;
        t[TkUltLotusBloom] = Make().icon(GUltLotus, ToneShadow).ult().ring(5.f).field(0, 1, 0, true).hit(2.2f, blade).burn(.6f).knock(8.f)
            .thud(SoundBlade2).look(LkBlades, 0, 0, .70f, .55f, .95f, -1).t;
        // Assassin: Shadow Execution. You fade from sight; your shadow rises behind the foe nearest your aim and
        // executes it (far deadlier on the wounded), then leaps on to three more.
        t[TkUltExecution] = Make().icon(GUltExecute, ToneBlood).cost(130000, .85f).ult().buff(BuffCamouflage, 1500, 0.f)
            .boon(4000, FxExecute, .80f, FxCritDamage, .60f).chain(20.f, 0).field(900, 1, 0).hit(6.5f, blade).stun(.6f).drain(.25f)
            .then(TkUltShadowBloom, 120).thud(SoundSwordHit03).look(LkSmoke, AnimationAmbush, 1100, .55f, .15f, .35f, SoundLichScream).t;
        t[TkUltShadowBloom] = Make().icon(GUltExecute, ToneBlood).ult().chain(20.f, 3).field(0, 1, 0).hit(1.4f, blade).slow(2000)
            .thud(SoundBlade2).look(LkSlash, 0, 0, .60f, .15f, .40f, -1).t;
        // Ninja: Tempest of Blades. A storm of steel whirls round you for 3.5 s as you move, and flings itself outward
        // at the end.
        t[TkUltTempest] = Make().icon(GUltTempest, ToneIndigo).cost(130000, .85f).ult().boon(4500, FxRunSpeed, .35f, FxEvasion, .30f)
            .ring(6.f).field(200, 14, 250, true).hit(.5f, blade).slow(700).then(TkUltKunaiBurst, 100).thud(SoundBlade1)
            .look(LkBlades, AnimationCyclone, 3600, .70f, .72f, 1.f, SoundSwirl).t;
        t[TkUltKunaiBurst] = Make().icon(GUltTempest, ToneIndigo).ult().ring(10.f).field(0, 1, 0, true).hit(2.0f, blade).knock(10.f).burn(.4f)
            .thud(SoundBlade2).look(LkBlades, 0, 0, .75f, .75f, 1.f, -1).t;
        // Runekeeper: Sigil of Ruin. A great sigil inscribed on the spot ahead binds what stands on it, then goes off
        // twice, each ring wider than the last.
        t[TkUltSigil] = Make().icon(GUltSigil, ToneTeal).cost(140000, .90f).ult().point(14.f, 7.f).field(900, 1, 0).hit(1.0f, spell)
            .slow(4500).stun(.6f).then(TkUltSigilSecond, 550).thud(SoundChannelHit)
            .look(LkRunes, AnimationCastSpell, 1100, .45f, 1.f, .85f, SoundMagic0256).t;
        t[TkUltSigilSecond] = Make().icon(GUltSigil, ToneTeal).ult().point(14.f, 5.5f).field(0, 1, 0).hit(2.0f, spell).knock(-6.f)
            .then(TkUltSigilThird, 500).thud(SoundMagic02).look(LkRunes, 0, 0, .50f, 1.f, .80f, -1).t;
        t[TkUltSigilThird] = Make().icon(GUltSigil, ToneTeal).ult().point(14.f, 8.5f).field(0, 1, 0).hit(3.4f, spell).knock(16.f).stun(.5f)
            .thud(SoundExplosion).look(LkShock, 0, 0, .45f, 1.f, .85f, -1).t;
        // Warden: Worldroot Grasp. Stone hands rise across a wide cone ahead, seize every foe and drag it toward you;
        // then they close. Stone wards you meanwhile.
        t[TkUltGrasp] = Make().icon(GUltOath, ToneStone).cost(140000, .85f).ult().buff(BuffManashield, 9000, .35f).cone(15.f, 60.f)
            .field(700, 1, 0).hit(1.2f, spell).knock(-8.f).stun(1.f).slow(5000).then(TkUltGraspCrush, 900).thud(SoundSlamGround)
            .look(LkRocks, AnimationStomp, 1000, .62f, .55f, .40f, SoundSlamGround).t;
        t[TkUltGraspCrush] = Make().icon(GUltOath, ToneStone).ult().cone(15.f, 60.f).field(0, 1, 0).hit(3.2f, spell).knock(6.f)
            .thud(SoundSmashHit2).look(LkRocks, 0, 0, .58f, .50f, .38f, -1).t;
        // Seer: Prophecy of Stars. Heals you and your friends near you and steadies your hand; six stars fall on the
        // spot ahead, and the last and greatest after them.
        t[TkUltProphecy] = Make().icon(GUltProphecy, ToneArcane).cost(140000, .90f).ult().heal(.20f, true, 16.f)
            .boon(6000, FxEvasion, .35f, FxCritChance, .15f).point(18.f, 6.f).field(500, 6, 280).hit(.9f, spell).then(TkUltGreatStar, 300)
            .thud(SoundMagic02).look(LkMotes, AnimationSupportRay, 1000, .82f, .72f, 1.f, SoundMagic0256).t;
        t[TkUltGreatStar] = Make().icon(GUltProphecy, ToneArcane).ult().point(18.f, 7.f).field(0, 1, 0).hit(3.6f, spell).knock(12.f).stun(.5f)
            .thud(SoundExplosion).look(LkMeteor, 0, 0, .85f, .75f, 1.f, -1).t;
        return t;
    }();
    return table[size_t((std::max)(0, (std::min)(int(TechniqueTotal) - 1, index)))];
}

// ---- the trees ------------------------------------------------------------------------------------
inline const Node *catalog(int &count)
{
    using A = AbilityId;
    static const Node n[] = {
        // ===== Survival (general) =====
        {1, ClassNone, TreeSurvival, 2, 0, 5, 1, 0, 0, KindPassive, 0, GHeart, ToneRed, FxMaxHp, .03f, FxNone, 0, 0, L"Hardy", L"+%1 maximum health."},
        {2, ClassNone, TreeSurvival, 1, 1, 5, 1, 1, 1, KindPassive, 0, GShield, ToneRed, FxArmor, .04f, FxNone, 0, 0, L"Thick Skin", L"+%1 armour."},
        {3, ClassNone, TreeSurvival, 3, 1, 3, 1, 1, 1, KindPassive, 0, GPlus, ToneRed, FxRegen, .004f, FxNone, 0, 0, L"Second Breath", L"Out of combat you recover %1 of your health every second."},
        {4, ClassNone, TreeSurvival, 0, 2, 4, 1, 2, 2, KindPassive, 0, GRune, ToneRed, FxResist, .05f, FxNone, 0, 0, L"Warded", L"+%1 resistance against spells."},
        {5, ClassNone, TreeSurvival, 2, 2, 3, 1, 1, 3, KindPassive, 0, GMeat, ToneRed, FxFood, .15f, FxPotion, .10f, 0, L"Iron Gut", L"Food heals %1 more and drinks restore %2 more."},
        {6, ClassNone, TreeSurvival, 4, 2, 3, 1, 3, 1, KindPassive, 0, GClock, ToneRed, FxRegenDelay, 1.f, FxNone, 0, 0, L"Quick Mending", L"Recovery out of combat begins %1 sooner."},
        {7, ClassNone, TreeSurvival, 1, 3, 3, 1, 2, 1, KindPassive, 0, GFeather, ToneRed, FxFallHeight, 4.f, FxFallDamage, .15f, 0, L"Sure-Footed", L"Falls of %1 more are harmless, and longer falls hurt %2 less."},
        {8, ClassNone, TreeSurvival, 3, 3, 3, 1, 5, 1, KindPassive, 0, GFlask, ToneRed, FxPotion, .12f, FxNone, 0, 0, L"Field Medic", L"Drinks restore %1 more health, mana and stamina."},
        {9, ClassNone, TreeSurvival, 2, 3, 3, 1, 5, 1, KindActive, 0, GPlus, ToneRed, FxAbUnlock, 1.f, FxAbDamage, .2f, tid(TkBandage), L"Bandage", L"Bind your wounds: heal 12% of your health at once and 1% more every second for 8 s. Training bonus: %2."},
        {10, ClassNone, TreeSurvival, 0, 4, 3, 1, 4, 1, KindPassive, 0, GAnchor, ToneRed, FxStunResist, .12f, FxNone, 0, 0, L"Steadfast", L"Stuns on you are %1 shorter."},
        {11, ClassNone, TreeSurvival, 2, 4, 5, 1, 9, 1, KindPassive, 0, GHeart, ToneRed, FxMaxHp, .02f, FxDamageTaken, .01f, 0, L"Toughness", L"+%1 maximum health and %2 less damage taken."},
        {12, ClassNone, TreeSurvival, 4, 4, 2, 1, 6, 1, KindPassive, 0, GBed, ToneRed, FxSleep, .5f, FxNone, 0, 0, L"Deep Sleeper", L"Sleep heals %1 faster."},
        {13, ClassNone, TreeSurvival, 1, 5, 3, 1, 10, 1, KindPassive, 0, GShield, ToneRed, FxLowGuard, .08f, FxNone, 0, 0, L"Grit", L"Below 35% health you take %1 less damage."},
        {14, ClassNone, TreeSurvival, 3, 5, 1, 1, 7, 3, KindPassive, 0, GFeather, ToneRed, FxFallDamage, .40f, FxFallHeight, 10.f, 0, L"Featherfall", L"Falls hurt %1 less and the first %2 of a fall are free."},
        {15, ClassNone, TreeSurvival, 1, 6, 1, 2, 13, 1, KindKeystone, 1, GCrown, ToneRed, FxLastStand, .10f, FxNone, 0, 0, L"Last Stand", L"Once every three minutes a killing blow leaves you at %1 of your health instead."},
        {16, ClassNone, TreeSurvival, 3, 6, 1, 2, 11, 3, KindKeystone, 1, GCrown, ToneRed, FxMaxHp, .15f, FxRunSpeed, -.05f, 0, L"Juggernaut", L"+%1 maximum health, but you run %2 slower."},
        // ===== Movement (general) =====
        {30, ClassNone, TreeMovement, 1, 0, 5, 1, 0, 0, KindPassive, 0, GHand, ToneGreen, FxClimbPoints, 3.f, FxNone, 0, 0, L"Climbing", L"Climbing skill %1: walls cost less stamina the higher it is."},
        {31, ClassNone, TreeMovement, 3, 0, 5, 1, 0, 0, KindPassive, 0, GWave, ToneGreen, FxSwimPoints, 3.f, FxNone, 0, 0, L"Swimming", L"Swimming skill %1: faster in water."},
        {32, ClassNone, TreeMovement, 0, 1, 5, 1, 30, 2, KindPassive, 0, GWing, ToneGreen, FxGlidePoints, 3.f, FxNone, 0, 0, L"Hang Gliding", L"Hang gliding skill %1: the glider flies and flies faster with it."},
        {33, ClassNone, TreeMovement, 2, 1, 5, 1, 0, 0, KindPassive, 0, GBoot, ToneGreen, FxRunSpeed, .02f, FxNone, 0, 0, L"Fleet Foot", L"You run %1 faster."},
        {34, ClassNone, TreeMovement, 4, 1, 5, 1, 31, 2, KindPassive, 0, GAnchor, ToneGreen, FxBoatPoints, 3.f, FxNone, 0, 0, L"Sailing", L"Boat driving skill %1: a boat moves only with it, and faster the higher it is."},
        {35, ClassNone, TreeMovement, 1, 2, 3, 1, 30, 3, KindPassive, 0, GHand, ToneGreen, FxClimbCost, .12f, FxNone, 0, 0, L"Strong Grip", L"Climbing costs %1 less stamina."},
        {36, ClassNone, TreeMovement, 2, 2, 5, 1, 33, 1, KindPassive, 0, GSwirl, ToneGreen, FxStaminaRegen, .08f, FxNone, 0, 0, L"Second Wind", L"Stamina returns %1 faster."},
        {37, ClassNone, TreeMovement, 3, 2, 3, 1, 31, 3, KindPassive, 0, GWave, ToneGreen, FxSwimSpeed, .08f, FxNone, 0, 0, L"Strong Stroke", L"You swim %1 faster."},
        {38, ClassNone, TreeMovement, 0, 3, 3, 1, 32, 3, KindPassive, 0, GWing, ToneGreen, FxGlideSpeed, .06f, FxGlideCost, .10f, 0, L"Updraft", L"You glide %1 faster and a fast glide costs %2 less stamina."},
        {39, ClassNone, TreeMovement, 2, 3, 3, 1, 36, 2, KindPassive, 0, GFoot, ToneGreen, FxDashCost, .10f, FxRollCost, .08f, 0, L"Light Step", L"A dash costs %1 less stamina and a roll %2 less."},
        {40, ClassNone, TreeMovement, 4, 3, 5, 1, 0, 0, KindPassive, 0, GPaw, ToneGreen, FxTamePoints, 3.f, FxNone, 0, 0, L"Pet Taming", L"Pet taming skill %1: wild creatures take to your food sooner and companions grow stronger."},
        {41, ClassNone, TreeMovement, 1, 4, 3, 1, 39, 1, KindPassive, 0, GBoot, ToneGreen, FxRunSpeed, .03f, FxNone, 0, 0, L"Wayfarer's Pace", L"You run %1 faster."},
        {42, ClassNone, TreeMovement, 4, 4, 5, 1, 40, 2, KindPassive, 0, GPaw, ToneGreen, FxRidePoints, 3.f, FxNone, 0, 0, L"Riding", L"Pet riding skill %1: a mount carries you, faster the higher it is."},
        {43, ClassNone, TreeMovement, 2, 5, 3, 1, 41, 1, KindPassive, 0, GSwirl, ToneGreen, FxStaminaRegen, .10f, FxRideStamina, .15f, 0, L"Tireless", L"Stamina returns %1 faster and riding tires your mount %2 less."},
        {44, ClassNone, TreeMovement, 4, 5, 2, 1, 42, 2, KindPassive, 0, GPaw, ToneGreen, FxRideSpeed, .06f, FxNone, 0, 0, L"Saddle Sense", L"Mounts carry you %1 faster."},
        {45, ClassNone, TreeMovement, 1, 6, 1, 2, 43, 1, KindKeystone, 2, GCrown, ToneGreen, FxRunSpeed, .08f, FxDashCost, .20f, 0, L"Wind Runner", L"You run %1 faster and a dash costs %2 less stamina."},
        {46, ClassNone, TreeMovement, 3, 6, 1, 2, 38, 2, KindKeystone, 2, GCrown, ToneGreen, FxGlideSpeed, .15f, FxGlideCost, .30f, 0, L"Sky Sailor", L"You glide %1 faster and a fast glide costs %2 less stamina."},
        // ===== Crafting & Gathering (general) =====
        {60, ClassNone, TreeCraft, 1, 0, 5, 1, 0, 0, KindPassive, 0, GPick, ToneBrown, FxOreYield, .06f, FxNone, 0, 0, L"Prospector", L"%1 chance of one more piece from each ore block you break."},
        {61, ClassNone, TreeCraft, 3, 0, 5, 1, 0, 0, KindPassive, 0, GLeaf, ToneBrown, FxForage, .06f, FxNone, 0, 0, L"Forager", L"%1 chance of one more of each plant or mineral you pick up."},
        {62, ClassNone, TreeCraft, 0, 1, 3, 1, 60, 1, KindPassive, 0, GPick, ToneBrown, FxMineSpeed, .10f, FxNone, 0, 0, L"Pickwork", L"Each strike of a pick bites %1 deeper into ore."},
        {63, ClassNone, TreeCraft, 2, 1, 5, 1, 0, 0, KindPassive, 0, GFish, ToneBrown, FxFishWindow, 250.f, FxNone, 0, 0, L"Angler", L"A bite waits %1 longer for your strike."},
        {64, ClassNone, TreeCraft, 4, 1, 3, 1, 61, 1, KindPassive, 0, GFlask, ToneBrown, FxPotion, .06f, FxNone, 0, 0, L"Herbalist", L"Drinks restore %1 more."},
        {65, ClassNone, TreeCraft, 2, 2, 5, 1, 61, 1, KindPassive, 0, GHammer, ToneBrown, FxCraftExtra, .04f, FxNone, 0, 0, L"Handy", L"%1 chance that a craft makes one more."},
        {66, ClassNone, TreeCraft, 1, 3, 3, 1, 65, 1, KindPassive, 0, GAnvil, ToneBrown, FxSmithDiscount, .06f, FxNone, 0, 0, L"Forge Regular", L"Smiths charge %1 less for their work."},
        {67, ClassNone, TreeCraft, 3, 3, 3, 1, 65, 1, KindPassive, 0, GMeat, ToneBrown, FxFood, .10f, FxNone, 0, 0, L"Camp Cook", L"Food heals %1 more."},
        {68, ClassNone, TreeCraft, 0, 4, 3, 1, 62, 2, KindPassive, 0, GPick, ToneBrown, FxOreYield, .05f, FxNone, 0, 0, L"Rich Veins", L"%1 more chance of an extra ore piece."},
        {69, ClassNone, TreeCraft, 2, 4, 3, 1, 63, 3, KindPassive, 0, GFish, ToneBrown, FxFishWindow, 300.f, FxNone, 0, 0, L"Patient Line", L"A bite waits %1 longer for your strike."},
        {70, ClassNone, TreeCraft, 4, 4, 3, 1, 64, 1, KindPassive, 0, GLeaf, ToneBrown, FxForage, .05f, FxNone, 0, 0, L"Bountiful", L"%1 more chance of an extra pick-up."},
        {71, ClassNone, TreeCraft, 2, 5, 3, 1, 66, 1, KindPassive, 0, GHammer, ToneBrown, FxCraftExtra, .06f, FxNone, 0, 0, L"Master Crafter", L"%1 more chance that a craft makes one more."},
        {72, ClassNone, TreeCraft, 1, 6, 1, 2, 71, 1, KindKeystone, 3, GCrown, ToneBrown, FxOreYield, .20f, FxMineSpeed, .20f, 0, L"Motherlode", L"%1 more chance of extra ore, and picks bite %2 deeper."},
        {73, ClassNone, TreeCraft, 3, 6, 1, 2, 71, 1, KindKeystone, 3, GCrown, ToneBrown, FxForage, .20f, FxCraftExtra, .10f, 0, L"Harvest Moon", L"%1 more chance of extra pick-ups and %2 more of an extra craft."},
        // ===== Trade & Social (general) =====
        {90, ClassNone, TreeTrade, 1, 0, 5, 1, 0, 0, KindPassive, 0, GCoin, ToneGold, FxBuyDiscount, .02f, FxNone, 0, 0, L"Haggler", L"Merchants sell to you for %1 less."},
        {91, ClassNone, TreeTrade, 3, 0, 5, 1, 0, 0, KindPassive, 0, GScales, ToneGold, FxSellBonus, .03f, FxNone, 0, 0, L"Silver Tongue", L"Merchants pay you %1 more for your finds (never more than you paid them)."},
        {92, ClassNone, TreeTrade, 0, 1, 2, 1, 90, 1, KindPassive, 0, GScroll, ToneGold, FxRumors, 1.f, FxNone, 0, 0, L"Gossip", L"A townsperson who knows of places tells you %1 more a day."},
        {93, ClassNone, TreeTrade, 2, 1, 3, 1, 0, 0, KindPassive, 0, GBanner, ToneGold, FxGuildFavor, .15f, FxNone, 0, 0, L"Guild Favor", L"%1 chance that a guild job you hand in counts twice toward your rank."},
        {94, ClassNone, TreeTrade, 4, 1, 3, 1, 91, 2, KindPassive, 0, GEye, ToneGold, FxSellBonus, .02f, FxNone, 0, 0, L"Merchant's Eye", L"Merchants pay %1 more."},
        {95, ClassNone, TreeTrade, 1, 2, 3, 1, 90, 2, KindPassive, 0, GScroll, ToneGold, FxRespecDiscount, .15f, FxNone, 0, 0, L"Trainer's Pet", L"Class masters charge %1 less to unlearn skills or change specialization."},
        {96, ClassNone, TreeTrade, 3, 2, 3, 1, 90, 3, KindPassive, 0, GCoin, ToneGold, FxBuyDiscount, .02f, FxNone, 0, 0, L"Bargain Hunter", L"Merchants sell for %1 less."},
        {97, ClassNone, TreeTrade, 2, 3, 3, 1, 93, 1, KindPassive, 0, GAnvil, ToneGold, FxSmithDiscount, .05f, FxNone, 0, 0, L"Smith's Friend", L"Smiths charge %1 less."},
        {98, ClassNone, TreeTrade, 0, 3, 2, 1, 92, 2, KindPassive, 0, GScroll, ToneGold, FxRumors, 1.f, FxNone, 0, 0, L"Well Connected", L"Tellers share %1 more lead a day."},
        {99, ClassNone, TreeTrade, 4, 3, 3, 1, 94, 1, KindPassive, 0, GBanner, ToneGold, FxGuildFavor, .10f, FxNone, 0, 0, L"Honest Reputation", L"%1 more chance a guild job counts twice."},
        {100, ClassNone, TreeTrade, 2, 4, 3, 1, 97, 1, KindPassive, 0, GCoin, ToneGold, FxBuyDiscount, .03f, FxNone, 0, 0, L"Purse Strings", L"Merchants sell for %1 less."},
        {101, ClassNone, TreeTrade, 2, 5, 3, 1, 100, 1, KindPassive, 0, GScales, ToneGold, FxSellBonus, .03f, FxRespecDiscount, .10f, 0, L"Silver Spoon", L"Merchants pay %1 more and class masters charge %2 less."},
        {102, ClassNone, TreeTrade, 1, 6, 1, 2, 101, 1, KindKeystone, 4, GCrown, ToneGold, FxBuyDiscount, .06f, FxSellBonus, .06f, 0, L"Master Trader", L"Merchants sell for %1 less and pay %2 more."},
        {103, ClassNone, TreeTrade, 3, 6, 1, 2, 101, 1, KindKeystone, 4, GCrown, ToneGold, FxGuildFavor, .25f, FxRumors, 1.f, 0, L"Folk Hero", L"%1 more chance a guild job counts twice, and tellers share %2 more lead a day."},
        // ===== Exploration (general) =====
        {120, ClassNone, TreeExplore, 1, 0, 2, 1, 0, 0, KindPassive, 0, GMap, ToneBlue, FxMapRadius, 1.f, FxNone, 0, 0, L"Cartographer", L"Your map charts %1 further around you as you travel."},
        {121, ClassNone, TreeExplore, 3, 0, 3, 1, 0, 0, KindPassive, 0, GLamp, ToneBlue, FxLampRadius, .10f, FxNone, 0, 0, L"Lamplighter", L"A carried lamp lights %1 further."},
        {122, ClassNone, TreeExplore, 0, 1, 3, 1, 120, 1, KindPassive, 0, GCompass, ToneBlue, FxDiscoverXp, .01f, FxNone, 0, 0, L"Pathfinder's Insight", L"Each new zone you chart is worth %1 of a level in experience."},
        {123, ClassNone, TreeExplore, 2, 1, 3, 1, 0, 0, KindPassive, 0, GChest, ToneBlue, FxTreasureSense, 16.f, FxNone, 0, 0, L"Treasure Sense", L"You feel a closed chest within %1: a glint shows where it lies."},
        {124, ClassNone, TreeExplore, 4, 1, 3, 1, 121, 1, KindPassive, 0, GScroll, ToneBlue, FxXp, .03f, FxNone, 0, 0, L"Scholar of the Road", L"+%1 experience from defeated enemies."},
        {125, ClassNone, TreeExplore, 1, 2, 1, 1, 122, 1, KindPassive, 0, GMap, ToneBlue, FxMapRadius, 1.f, FxNone, 0, 0, L"Surveyor", L"Your map charts %1 further."},
        {126, ClassNone, TreeExplore, 3, 2, 2, 1, 123, 2, KindPassive, 0, GChest, ToneBlue, FxTreasureSense, 16.f, FxNone, 0, 0, L"Glint Seeker", L"Chests are felt from %1 further."},
        {127, ClassNone, TreeExplore, 0, 3, 3, 1, 125, 1, KindPassive, 0, GWave, ToneBlue, FxStaminaRegen, .05f, FxSwimSpeed, .04f, 0, L"Explorer's Stamina", L"Stamina returns %1 faster and you swim %2 faster."},
        {128, ClassNone, TreeExplore, 2, 3, 3, 1, 126, 1, KindPassive, 0, GStar, ToneBlue, FxXp, .04f, FxNone, 0, 0, L"Veteran", L"+%1 experience from defeated enemies."},
        {129, ClassNone, TreeExplore, 4, 3, 2, 1, 124, 1, KindPassive, 0, GLamp, ToneBlue, FxLampRadius, .15f, FxNone, 0, 0, L"Night Lantern", L"A carried lamp lights %1 further."},
        {130, ClassNone, TreeExplore, 1, 4, 3, 1, 127, 1, KindPassive, 0, GCompass, ToneBlue, FxDiscoverXp, .015f, FxNone, 0, 0, L"Wayfinder", L"Each new zone charted is worth %1 more of a level."},
        {131, ClassNone, TreeExplore, 3, 4, 3, 1, 128, 1, KindPassive, 0, GMountain, ToneBlue, FxClimbCost, .08f, FxFallHeight, 3.f, 0, L"Mountaineer", L"Climbing costs %1 less stamina and falls of %2 more are harmless."},
        {132, ClassNone, TreeExplore, 2, 5, 3, 1, 130, 1, KindPassive, 0, GBoot, ToneBlue, FxRunSpeed, .02f, FxRideSpeed, .04f, 0, L"Old Roads", L"You run %1 faster and ride %2 faster."},
        {133, ClassNone, TreeExplore, 1, 6, 1, 2, 132, 1, KindKeystone, 5, GCrown, ToneBlue, FxTreasureSense, 40.f, FxForage, .08f, 0, L"Treasure Hunter", L"Chests are felt from %1 further and pick-ups have %2 more chance of an extra."},
        {134, ClassNone, TreeExplore, 3, 6, 1, 2, 132, 1, KindKeystone, 5, GCrown, ToneBlue, FxXp, .10f, FxDiscoverXp, .03f, 0, L"World Walker", L"+%1 experience from enemies and %2 more of a level for each new zone."},
        // ===== Combat (general) =====
        {150, ClassNone, TreeCombat, 1, 0, 3, 1, 0, 0, KindPassive, 0, GShield, ToneSteel, FxParryWindow, 15.f, FxNone, 0, 0, L"Parry Training", L"Your parry window is %1 wider."},
        {151, ClassNone, TreeCombat, 3, 0, 5, 1, 0, 0, KindPassive, 0, GSword, ToneSteel, FxDamage, .02f, FxNone, 0, 0, L"Weapon Training", L"+%1 damage."},
        {152, ClassNone, TreeCombat, 0, 1, 3, 1, 150, 1, KindPassive, 0, GSwirl, ToneSteel, FxParryStamina, .20f, FxNone, 0, 0, L"Riposte", L"A landed parry restores %1 more stamina and some mana."},
        {153, ClassNone, TreeCombat, 2, 1, 5, 1, 0, 0, KindPassive, 0, GTarget, ToneSteel, FxCritChance, .015f, FxNone, 0, 0, L"Precision", L"+%1 critical hit chance."},
        {154, ClassNone, TreeCombat, 4, 1, 3, 1, 151, 2, KindPassive, 0, GClock, ToneSteel, FxAttackSpeed, .02f, FxNone, 0, 0, L"Swift Strikes", L"You attack %1 faster."},
        {155, ClassNone, TreeCombat, 1, 2, 3, 1, 150, 2, KindPassive, 0, GFoot, ToneSteel, FxRollCost, .10f, FxEvasion, .02f, 0, L"Tumbler", L"A roll costs %1 less stamina and you shrug off %2 of blows."},
        {156, ClassNone, TreeCombat, 3, 2, 3, 1, 153, 2, KindPassive, 0, GSkull, ToneSteel, FxCritDamage, .10f, FxNone, 0, 0, L"Brutal Crits", L"Critical hits deal %1 more damage."},
        {157, ClassNone, TreeCombat, 0, 3, 3, 1, 155, 1, KindPassive, 0, GShield, ToneSteel, FxBlock, .12f, FxNone, 0, 0, L"Guard Training", L"Your guard holds %1 longer under blows."},
        {158, ClassNone, TreeCombat, 2, 3, 3, 1, 153, 1, KindActive, 0, GTarget, ToneSteel, FxAbUnlock, 1.f, FxAbDamage, .2f, tid(TkBattleFocus), L"Battle Focus", L"Steady yourself: +15% critical chance and a 60 ms wider parry for 8 s. Training bonus: %2."},
        {159, ClassNone, TreeCombat, 4, 3, 3, 1, 154, 1, KindPassive, 0, GAxe, ToneSteel, FxBossDamage, .05f, FxNone, 0, 0, L"Giant Slayer", L"+%1 damage against bosses."},
        {160, ClassNone, TreeCombat, 1, 4, 3, 1, 157, 1, KindPassive, 0, GHeart, ToneSteel, FxKillHeal, .02f, FxNone, 0, 0, L"Battle Hunger", L"Each enemy you defeat heals %1 of your health."},
        {161, ClassNone, TreeCombat, 3, 4, 3, 1, 159, 1, KindPassive, 0, GBolt, ToneSteel, FxFirstStrike, .06f, FxNone, 0, 0, L"Momentum", L"+%1 damage against enemies still at full health."},
        {162, ClassNone, TreeCombat, 2, 5, 3, 1, 158, 1, KindPassive, 0, GStar, ToneSteel, FxDamage, .02f, FxCritChance, .01f, 0, L"Veteran Fighter", L"+%1 damage and +%2 critical chance."},
        {163, ClassNone, TreeCombat, 1, 6, 1, 2, 162, 1, KindKeystone, 6, GCrown, ToneSteel, FxParryWindow, 60.f, FxParryStamina, .40f, 0, L"Duelist", L"Your parry window is %1 wider and a landed parry restores %2 more."},
        {164, ClassNone, TreeCombat, 3, 6, 1, 2, 162, 1, KindKeystone, 6, GCrown, ToneSteel, FxCritDamage, .25f, FxExecute, .10f, 0, L"Slayer", L"Critical hits deal %1 more and you deal %2 more to enemies below 30% health."},

        // 2.2.19: the class and specialization trees are abilities first. Ids 600..939 (the 2.2.18 class
        // nodes 200..492 are gone: a book read with them has those points returned).
        // ===== Warrior =====
        {600, ClassWarrior, TreeClass, 1, 0, 1, 2, 0, 0, KindActive, 0, GMountain, ToneSteel, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilitySmash, L"Smash", L"Leap toward your aim and crush the ground where you land. Smash skill %2."},
        {601, ClassWarrior, TreeClass, 3, 0, 1, 2, 0, 0, KindActive, 0, GSword, ToneSteel, FxAbUnlock, 1.f, FxNone, 0, tid(TkHamstring), L"Hamstring", L"A low sweep through the foes before you: they are cut and slowed for 4 s."},
        {602, ClassWarrior, TreeClass, 1, 1, 1, 2, 600, 1, KindActive, 0, GSwirl, ToneSteel, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityCyclone, L"Cyclone", L"Spin with your weapon out, striking all around and turning blows aside. Cyclone skill %2."},
        {603, ClassWarrior, TreeClass, 3, 1, 1, 2, 601, 1, KindUpgrade, 0, GAxe, ToneSteel, FxAbKnock, -6.f, FxNone, 0, tid(TkHamstring), L"Heel Hook", L"Hamstring draws fleeing foes back toward you by %1."},
        {604, ClassWarrior, TreeClass, 0, 1, 2, 1, 600, 1, KindUpgrade, 0, GMountain, ToneSteel, FxAbCooldown, .12f, FxAbPoints, 3.f, A::AbilitySmash, L"Earthbreaker", L"Smash recovers %1 sooner and lands harder (+%2 Smash skill)."},
        {605, ClassWarrior, TreeClass, 2, 2, 1, 2, 0, 0, KindActive, 0, GHorn, ToneSteel, FxAbUnlock, 1.f, FxNone, 0, tid(TkWarCry), L"War Cry", L"Roar: enemies within 12 blocks turn on you, and for 6 s you take 15% less damage and shake off stuns."},
        {606, ClassWarrior, TreeClass, 4, 2, 2, 1, 601, 1, KindUpgrade, 0, GSword, ToneSteel, FxAbSlow, 1500.f, FxAbRadius, .20f, tid(TkHamstring), L"Crippling Cut", L"Hamstring slows %1 longer and reaches %2 further."},
        {607, ClassWarrior, TreeClass, 0, 2, 1, 2, 604, 1, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkShockwave), L"Shockwave", L"Slam the ground: a line of stone spikes erupts along your aim, throwing back and slowing what it meets."},
        {608, ClassWarrior, TreeClass, 1, 3, 1, 2, 602, 1, KindActive, 0, GBoot, ToneSteel, FxAbUnlock, 1.f, FxNone, 0, tid(TkCharge), L"Charge", L"Brace, then rush up to 14 blocks along your aim. Only foes in your path are bowled aside."},
        {609, ClassWarrior, TreeClass, 2, 3, 2, 1, 605, 1, KindUpgrade, 0, GHorn, ToneSteel, FxAbHeal, .05f, FxAbDuration, .25f, tid(TkWarCry), L"Rallying Roar", L"War Cry also heals you for %1 of your health and its guard lasts %2 longer."},
        {610, ClassWarrior, TreeClass, 3, 3, 2, 1, 603, 1, KindUpgrade, 0, GAxe, ToneSteel, FxAbStun, .15f, FxAbCooldown, .10f, tid(TkHamstring), L"Cut the Tendon", L"Hamstring has an extra %1 chance to stun and recovers %2 sooner."},
        {611, ClassWarrior, TreeClass, 3, 4, 1, 2, 610, 1, KindActive, 0, GPlus, ToneRed, FxAbUnlock, 1.f, FxNone, 0, tid(TkSecondWind), L"Second Wind", L"Catch your breath: heal 16% of your health at once and 1.5% more every second for 6 s."},
        {612, ClassWarrior, TreeClass, 0, 4, 2, 1, 607, 1, KindUpgrade, 0, GMountain, ToneStone, FxAbExtra, 1.f, FxAbSlow, 800.f, tid(TkShockwave), L"Fissure", L"The ground keeps breaking: Shockwave erupts %1 more time and slows %2 longer."},
        {613, ClassWarrior, TreeClass, 1, 4, 2, 1, 608, 1, KindUpgrade, 0, GBoot, ToneSteel, FxAbStun, .25f, FxAbWard, .06f, tid(TkCharge), L"Unstoppable", L"Charge stuns %1 more often and wraps you in a ward worth %2 of your health."},
        {614, ClassWarrior, TreeClass, 2, 5, 2, 1, 609, 1, KindPassive, 0, GAnchor, ToneSteel, FxStunResist, .15f, FxNone, 0, 0, L"Unbreakable", L"Stuns on you are %1 shorter."},
        {615, ClassWarrior, TreeClass, 4, 5, 2, 1, 611, 1, KindPassive, 0, GClock, ToneSteel, FxKillRefresh, 1500.f, FxNone, 0, 0, L"Battle Rhythm", L"Each enemy you fell takes %1 off every ability's recovery."},
        {616, ClassWarrior, TreeClass, 3, 5, 2, 1, 611, 1, KindUpgrade, 0, GPlus, ToneRed, FxAbHeal, .05f, FxAbCooldown, .15f, tid(TkSecondWind), L"Adrenaline", L"Second Wind heals %1 more of your health and recovers %2 sooner."},
        {617, ClassWarrior, TreeClass, 1, 6, 1, 3, 614, 1, KindKeystone, 30, GCrown, ToneSteel, FxKillRefresh, 4000.f, FxCastHeal, .03f, 0, L"Relentless", L"Each enemy you fell takes %1 off every ability's recovery, and every ability you use heals %2 of your health."},
        {618, ClassWarrior, TreeClass, 3, 6, 1, 3, 614, 1, KindKeystone, 30, GCrown, ToneSteel, FxCastWard, .08f, FxStunResist, .20f, 0, L"Iron Resolve", L"Every ability you use wraps you in a ward worth %1 of your health; stuns are %2 shorter."},
        // Berserker
        {620, ClassWarrior, TreeSpecA, 2, 0, 1, 2, 0, 0, KindActive, 0, GSkull, ToneBlood, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityWarFrenzy, L"War Frenzy", L"Fly into a frenzy for 10 s. War Frenzy skill %2."},
        {621, ClassWarrior, TreeSpecA, 1, 1, 1, 2, 620, 1, KindActive, 0, GAxe, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkReave), L"Reave", L"Draw a rising cleave across the pack. Recover 30% of damage as health."},
        {622, ClassWarrior, TreeSpecA, 3, 1, 2, 1, 620, 1, KindUpgrade, 0, GSkull, ToneBlood, FxAbDuration, .20f, FxAbCooldown, .10f, A::AbilityWarFrenzy, L"Frenzied Pace", L"War Frenzy lasts %1 longer and recovers %2 sooner."},
        {623, ClassWarrior, TreeSpecA, 2, 2, 1, 2, 620, 1, KindActive, 0, GFist, ToneBlood, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityRockFist, L"Rock Fist", L"Drive through a line of enemies with a stone fist. Rock Fist skill %2."},
        {624, ClassWarrior, TreeSpecA, 0, 2, 1, 2, 621, 1, KindActive, 0, GSkull, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkBloodlust), L"Bloodlust", L"For 8 s you attack 30% faster and your hits heal you for 6% of their damage."},
        {625, ClassWarrior, TreeSpecA, 1, 3, 2, 1, 621, 1, KindUpgrade, 0, GAxe, ToneBlood, FxAbDrain, .15f, FxAbRadius, .20f, tid(TkReave), L"Gorge", L"Reave heals you for %1 more of its damage and cleaves %2 wider."},
        {626, ClassWarrior, TreeSpecA, 3, 3, 2, 1, 623, 1, KindUpgrade, 0, GFist, ToneBlood, FxAbCooldown, .12f, FxAbPoints, 3.f, A::AbilityRockFist, L"Shattering Fist", L"Rock Fist recovers %1 sooner and drives harder (+%2 Rock Fist skill)."},
        {627, ClassWarrior, TreeSpecA, 2, 4, 1, 2, 623, 1, KindUpgrade, 0, GMountain, ToneFire, FxAbPoints, 4.f, FxAbCooldown, .15f, A::AbilityRockFist, L"Stone Knuckle", L"Rock Fist gains %1 skill and recovers %2 sooner."},
        {628, ClassWarrior, TreeSpecA, 0, 4, 3, 1, 624, 1, KindPassive, 0, GFlame, ToneBlood, FxRage, .02f, FxNone, 0, 0, L"Rage", L"The closer to death, the harder you hit: +%1 damage for every tenth of your health missing."},
        {629, ClassWarrior, TreeSpecA, 1, 5, 1, 2, 627, 1, KindActive, 0, GFoot, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkBloodLeap), L"Blood Leap", L"Hurl yourself 12 blocks forward and come down on your foes, scattering them."},
        {630, ClassWarrior, TreeSpecA, 3, 5, 2, 1, 627, 1, KindUpgrade, 0, GMountain, ToneFire, FxAbDamage, .14f, FxAbMana, .12f, A::AbilityRockFist, L"Fault Hammer", L"Rock Fist strikes %1 harder and costs %2 less mana."},
        {631, ClassWarrior, TreeSpecA, 1, 6, 1, 3, 627, 1, KindKeystone, 31, GCrown, ToneBlood, FxRage, .05f, FxLifeSteal, .04f, 0, L"Blood Rage", L"+%1 more damage for every tenth of health missing, and your hits heal %2 of their damage."},
        {632, ClassWarrior, TreeSpecA, 3, 6, 1, 3, 627, 1, KindKeystone, 31, GCrown, ToneBlood, FxAttackSpeed, .12f, FxArmor, -.10f, 0, L"Berserk", L"You attack %1 faster, but have %2 less armour."},
        // Guardian
        {640, ClassWarrior, TreeSpecB, 2, 0, 1, 2, 0, 0, KindActive, 0, GShield, ToneStone, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityBulwark, L"Bulwark", L"Brace yourself for 10 s: blows hurt far less and no stun holds you. Bulwark skill %2."},
        {641, ClassWarrior, TreeSpecB, 1, 1, 1, 2, 640, 1, KindActive, 0, GShield, ToneSteel, FxAbUnlock, 1.f, FxNone, 0, tid(TkShieldBash), L"Shield Bash", L"Ram your guard into the foe before you: it reels back, stunned."},
        {642, ClassWarrior, TreeSpecB, 3, 1, 2, 1, 640, 1, KindUpgrade, 0, GShield, ToneStone, FxAbDuration, .20f, FxAbCooldown, .10f, A::AbilityBulwark, L"Long Watch", L"Bulwark lasts %1 longer and recovers %2 sooner."},
        {643, ClassWarrior, TreeSpecB, 2, 2, 1, 2, 640, 1, KindActive, 0, GHorn, ToneStone, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityHeroicShout, L"Heroic Shout", L"Call nearby enemies to you and steady your allies. Heroic Shout skill %2."},
        {644, ClassWarrior, TreeSpecB, 0, 2, 1, 2, 641, 1, KindActive, 0, GShield, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkShieldWall), L"Shield Wall", L"Plant your feet: for 4 s you take 40% less damage but move 30% slower."},
        {645, ClassWarrior, TreeSpecB, 1, 3, 2, 1, 641, 1, KindUpgrade, 0, GShield, ToneSteel, FxAbStun, .05f, FxAbRadius, .30f, tid(TkShieldBash), L"Concussion", L"Shield Bash stuns surely and strikes %2 wider."},
        {646, ClassWarrior, TreeSpecB, 3, 3, 2, 1, 643, 1, KindUpgrade, 0, GHorn, ToneStone, FxAbCooldown, .15f, FxAbPoints, 3.f, A::AbilityHeroicShout, L"Rallying Cry", L"Heroic Shout recovers %1 sooner and carries further (+%2 Heroic Shout skill)."},
        {647, ClassWarrior, TreeSpecB, 2, 4, 1, 2, 643, 1, KindActive, 0, GBanner, ToneGold, FxAbUnlock, 1.f, FxNone, 0, tid(TkRallyBanner), L"Rallying Banner", L"Raise your banner: you and allies within 10 blocks heal 10% of health and gain 25% armour for 8 s."},
        {648, ClassWarrior, TreeSpecB, 0, 4, 2, 1, 644, 1, KindPassive, 0, GShield, ToneStone, FxBlock, .15f, FxNone, 0, 0, L"Shieldbearer", L"Your guard holds %1 longer under blows."},
        {649, ClassWarrior, TreeSpecB, 3, 5, 1, 2, 647, 1, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkBastion), L"Bastion", L"A ring of earth rises around you for 5 s: foes that come close are shoved away, and you take 20% less damage."},
        {650, ClassWarrior, TreeSpecB, 1, 5, 2, 1, 647, 1, KindUpgrade, 0, GBanner, ToneGold, FxAbHeal, .05f, FxAbDuration, .30f, tid(TkRallyBanner), L"Standard Bearer", L"Rallying Banner heals %1 more and its armour lasts %2 longer."},
        {651, ClassWarrior, TreeSpecB, 1, 6, 1, 3, 647, 1, KindKeystone, 32, GCrown, ToneStone, FxDamageTaken, .10f, FxRunSpeed, -.06f, 0, L"Immovable", L"You take %1 less damage, but run %2 slower."},
        {652, ClassWarrior, TreeSpecB, 3, 6, 1, 3, 647, 1, KindKeystone, 32, GCrown, ToneStone, FxParryRefresh, 3000.f, FxGuardDR, .10f, 0, L"Vanguard", L"Each landed parry takes %1 off every ability's recovery; while guarding you take %2 less damage."},

        // ===== Ranger =====
        {660, ClassRanger, TreeClass, 1, 0, 1, 2, 0, 0, KindActive, 0, GBoot, ToneNature, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityRangerKick, L"Ranger Kick", L"A spinning kick that knocks a close enemy away. Kick skill %2."},
        {661, ClassRanger, TreeClass, 3, 0, 1, 2, 0, 0, KindActive, 0, GArrow, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkPiercingArrow), L"Piercing Arrow", L"A heavy arrow that flies 24 blocks straight through every foe in its line."},
        {662, ClassRanger, TreeClass, 1, 1, 1, 2, 660, 1, KindActive, 0, GArrow, ToneNature, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityRetreat, L"Retreat", L"Leap back away from your aim. Retreat skill %2."},
        {663, ClassRanger, TreeClass, 4, 1, 2, 1, 661, 1, KindUpgrade, 0, GArrow, ToneTeal, FxAbRadius, .25f, FxAbSlow, 1500.f, tid(TkPiercingArrow), L"Broadhead", L"Piercing Arrow flies %1 further and slows what it pierces for %2."},
        {664, ClassRanger, TreeClass, 3, 1, 1, 2, 661, 1, KindActive, 0, GEye, ToneNature, FxAbUnlock, 1.f, FxNone, 0, tid(TkEagleEye), L"Eagle Eye", L"For 8 s: +20% critical chance and +15% damage against far targets."},
        {665, ClassRanger, TreeClass, 2, 2, 1, 2, 662, 1, KindActive, 0, GLeaf, ToneNature, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityEntangle, L"Entangle", L"Bind one enemy in vines (a Scout's snare also speeds you). Entangle skill %2."},
        {666, ClassRanger, TreeClass, 0, 2, 2, 1, 660, 1, KindUpgrade, 0, GBoot, ToneNature, FxAbCooldown, .15f, FxAbPoints, 3.f, A::AbilityRangerKick, L"Hamstring Kick", L"Ranger Kick recovers %1 sooner and kicks harder (+%2 Kick skill)."},
        {667, ClassRanger, TreeClass, 3, 3, 1, 2, 664, 1, KindActive, 0, GArrow, ToneNature, FxAbUnlock, 1.f, FxNone, 0, tid(TkVolley), L"Volley", L"Loose arrows high into the air: they rain on the spot ahead in four waves."},
        {668, ClassRanger, TreeClass, 1, 3, 1, 2, 662, 1, KindActive, 0, GStar, ToneNature, FxAbUnlock, 1.f, FxNone, 0, tid(TkCaltrops), L"Caltrops", L"Scatter caltrops around you: foes within 5 blocks are cut and slowed for 5 s."},
        {669, ClassRanger, TreeClass, 2, 3, 2, 1, 665, 1, KindUpgrade, 0, GLeaf, ToneNature, FxAbPoints, 3.f, FxAbCooldown, .15f, A::AbilityEntangle, L"Deep Roots", L"+%1 Entangle skill and it recovers %2 sooner."},
        {670, ClassRanger, TreeClass, 1, 4, 1, 2, 668, 1, KindActive, 0, GLeaf, ToneNature, FxAbUnlock, 1.f, FxNone, 0, tid(TkSnareTrap), L"Snare Trap", L"Set a snare ahead. It waits up to six seconds to catch and slow intruders."},
        {671, ClassRanger, TreeClass, 3, 4, 2, 1, 667, 1, KindUpgrade, 0, GArrow, ToneNature, FxAbExtra, 1.f, FxAbRadius, .20f, tid(TkVolley), L"Arrow Storm", L"Volley rains %1 more wave and covers %2 more ground."},
        {672, ClassRanger, TreeClass, 0, 4, 2, 1, 668, 1, KindUpgrade, 0, GStar, ToneNature, FxAbBurn, .20f, FxAbExtra, 1.f, tid(TkCaltrops), L"Barbed", L"Caltrops make foes bleed (%1 chance) and bite %2 more time."},
        {673, ClassRanger, TreeClass, 2, 5, 2, 1, 667, 1, KindPassive, 0, GClock, ToneNature, FxKillRefresh, 1500.f, FxNone, 0, 0, L"Hunter's Instinct", L"Each enemy you fell takes %1 off every ability's recovery."},
        {674, ClassRanger, TreeClass, 1, 6, 1, 3, 673, 1, KindKeystone, 33, GCrown, ToneNature, FxEcho, .15f, FxFarShot, .08f, 0, L"Hunter's Rhythm", L"%1 chance that an ability strikes a second time; +%2 damage against far targets."},
        {675, ClassRanger, TreeClass, 3, 6, 1, 3, 673, 1, KindKeystone, 33, GCrown, ToneNature, FxRunSpeed, .08f, FxEvasion, .06f, 0, L"Pathfinder", L"You run %1 faster and shrug off %2 of blows."},
        // Sniper
        {680, ClassRanger, TreeSpecA, 2, 0, 1, 2, 0, 0, KindActive, 0, GTarget, ToneTeal, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityAim, L"Aim", L"Hold still and gather stealth for a deadly shot. Aim skill %2."},
        {681, ClassRanger, TreeSpecA, 1, 1, 1, 2, 680, 1, KindActive, 0, GTarget, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkHeadshot), L"Headshot", L"Pick off a single target up to 30 blocks away. A shot against a foe below one third health resets half its cooldown."},
        {682, ClassRanger, TreeSpecA, 3, 1, 2, 1, 680, 1, KindUpgrade, 0, GClock, ToneTeal, FxAbCooldown, .15f, FxAbPoints, 3.f, A::AbilityAim, L"Patient Hunter", L"Aim recovers %1 sooner (+%2 Aim skill)."},
        {683, ClassRanger, TreeSpecA, 2, 2, 1, 2, 680, 1, KindActive, 0, GTarget, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkSteadyAim), L"Steady Aim", L"For 6 s: +35% ranged damage and critical hits deal 25% more."},
        {684, ClassRanger, TreeSpecA, 0, 2, 1, 2, 681, 1, KindActive, 0, GFlame, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkExplosiveShot), L"Explosive Shot", L"An arrow with a charge: it bursts on the spot ahead, throwing foes back and setting some burning."},
        {685, ClassRanger, TreeSpecA, 1, 3, 2, 1, 681, 1, KindUpgrade, 0, GSkull, ToneTeal, FxAbStun, .20f, FxAbCooldown, .15f, tid(TkHeadshot), L"Execution Round", L"Headshot stuns %1 more often and recovers %2 sooner."},
        {686, ClassRanger, TreeSpecA, 3, 3, 1, 2, 683, 1, KindUpgrade, 0, GArrow, ToneTeal, FxAbDuration, .35f, FxAbWard, .10f, tid(TkSteadyAim), L"Hold Breath", L"Steady Aim lasts %1 longer and grants a ward worth %2 of your health."},
        {687, ClassRanger, TreeSpecA, 2, 4, 1, 2, 683, 1, KindActive, 0, GBow, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkBarrage), L"Barrage", L"Empty your quiver down a narrow cone: four quick waves of arrows."},
        {688, ClassRanger, TreeSpecA, 0, 4, 2, 1, 684, 1, KindUpgrade, 0, GFlame, ToneTeal, FxAbExtra, 1.f, FxAbBurn, .20f, tid(TkExplosiveShot), L"Cluster Bomb", L"Explosive Shot bursts %1 more time and sets %2 more foes burning."},
        {689, ClassRanger, TreeSpecA, 2, 5, 2, 1, 687, 1, KindUpgrade, 0, GBow, ToneTeal, FxAbSlow, 1200.f, FxAbExtra, 1.f, tid(TkBarrage), L"Suppressing Fire", L"Barrage slows what it hits for %1 and looses %2 more wave."},
        {690, ClassRanger, TreeSpecA, 4, 4, 2, 1, 686, 1, KindPassive, 0, GEye, ToneTeal, FxFarShot, .06f, FxNone, 0, 0, L"Deadeye", L"+%1 damage against enemies more than 14 blocks away."},
        {691, ClassRanger, TreeSpecA, 1, 6, 1, 3, 687, 1, KindKeystone, 34, GCrown, ToneTeal, FxCritChance, .08f, FxFarShot, .10f, 0, L"Sharpshooter", L"+%1 critical chance and +%2 damage at long range."},
        {692, ClassRanger, TreeSpecA, 3, 6, 1, 3, 687, 1, KindKeystone, 34, GCrown, ToneTeal, FxFirstStrike, .25f, FxBossDamage, .08f, 0, L"Hunter's Patience", L"+%1 damage against untouched enemies and +%2 against bosses."},
        // Scout
        {700, ClassRanger, TreeSpecB, 2, 0, 1, 2, 0, 0, KindActive, 0, GWing, ToneGreen, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilitySwiftness, L"Swiftness", L"For 10 s everything you do is quicker. Swiftness skill %2."},
        {701, ClassRanger, TreeSpecB, 1, 1, 1, 2, 700, 1, KindActive, 0, GWing, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkSweepingShot), L"Sweeping Shot", L"A fan of arrows across a wide arc before you, pushing foes back."},
        {702, ClassRanger, TreeSpecB, 3, 1, 2, 1, 700, 1, KindUpgrade, 0, GWing, ToneGreen, FxAbDuration, .20f, FxAbCooldown, .10f, A::AbilitySwiftness, L"Tailwind", L"Swiftness lasts %1 longer and recovers %2 sooner."},
        {703, ClassRanger, TreeSpecB, 2, 2, 1, 2, 700, 1, KindActive, 0, GBoot, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkFleetfoot), L"Fleetfoot", L"For 6 s you run 35% faster and shrug off 20% of blows."},
        {704, ClassRanger, TreeSpecB, 0, 2, 1, 2, 701, 1, KindActive, 0, GFoot, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkTumbleShot), L"Tumble Shot", L"Roll back out of reach and loose a shot down the gap as you go."},
        {705, ClassRanger, TreeSpecB, 3, 3, 1, 2, 703, 1, KindActive, 0, GFeather, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkFalconStrike), L"Falcon Strike", L"Send your falcon: it dives on the foe nearest your aim and on to three more, slowing each."},
        {706, ClassRanger, TreeSpecB, 1, 3, 2, 1, 701, 1, KindUpgrade, 0, GWing, ToneGreen, FxAbKnock, 6.f, FxAbRadius, .25f, tid(TkSweepingShot), L"Gale Shot", L"Sweeping Shot throws foes much further and reaches %2 further."},
        {707, ClassRanger, TreeSpecB, 2, 4, 1, 2, 703, 1, KindActive, 0, GMoon, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkSmokePellet), L"Smoke Pellet", L"Vanish in smoke for 4 s; your blows from it deal 30% more."},
        {708, ClassRanger, TreeSpecB, 4, 4, 2, 1, 705, 1, KindUpgrade, 0, GFeather, ToneGreen, FxAbExtra, 1.f, FxAbSlow, 1000.f, tid(TkFalconStrike), L"Hunting Flock", L"Falcon Strike dives on %1 more foe and slows %2 longer."},
        {709, ClassRanger, TreeSpecB, 0, 4, 2, 1, 704, 1, KindUpgrade, 0, GFoot, ToneGreen, FxAbWard, .06f, FxAbCooldown, .15f, tid(TkTumbleShot), L"Acrobat", L"Tumble Shot wraps you in a ward worth %1 of your health and recovers %2 sooner."},
        {710, ClassRanger, TreeSpecB, 2, 5, 2, 1, 707, 1, KindPassive, 0, GFoot, ToneGreen, FxDashCost, .10f, FxRollCost, .10f, 0, L"Hit and Run", L"A dash costs %1 less stamina and a roll %2 less."},
        {711, ClassRanger, TreeSpecB, 1, 6, 1, 3, 707, 1, KindKeystone, 35, GCrown, ToneGreen, FxEvasion, .08f, FxRunSpeed, .06f, 0, L"Ghost Runner", L"You shrug off %1 more blows and run %2 faster."},
        {712, ClassRanger, TreeSpecB, 3, 6, 1, 3, 707, 1, KindKeystone, 35, GCrown, ToneGreen, FxAttackSpeed, .10f, FxCritChance, .04f, 0, L"Swift Death", L"You attack %1 faster with +%2 critical chance."},

        // ===== Mage =====
        {720, ClassMage, TreeClass, 1, 0, 1, 2, 0, 0, KindActive, 0, GRune, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityManaShield, L"Mana Shield", L"Wrap yourself in mana that takes blows for you. Mana Shield skill %2."},
        {721, ClassMage, TreeClass, 3, 0, 1, 2, 0, 0, KindActive, 0, GStar, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkArcaneMissiles), L"Arcane Missiles", L"Three volleys of seeking motes: each strikes the foe nearest your aim and leaps on to two more."},
        {722, ClassMage, TreeClass, 1, 1, 1, 2, 720, 1, KindActive, 0, GStar, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityTeleport, L"Teleport", L"Blink a short way along your aim. Teleport skill %2."},
        {723, ClassMage, TreeClass, 3, 1, 2, 1, 721, 1, KindUpgrade, 0, GStar, ToneArcane, FxAbExtra, 1.f, FxAbCooldown, .10f, tid(TkArcaneMissiles), L"Seeking Missiles", L"Arcane Missiles leap to %1 more foe and recover %2 sooner."},
        {724, ClassMage, TreeClass, 2, 2, 1, 2, 722, 1, KindActive, 0, GRune, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityArcaneBind, L"Arcane Bind", L"Bind one enemy in bands of your element. Bind skill %2."},
        {725, ClassMage, TreeClass, 0, 2, 1, 2, 720, 1, KindActive, 0, GSnow, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkFrostNova), L"Frost Nova", L"Freeze nearby foes in place, then leave them slowed for 3 s."},
        {726, ClassMage, TreeClass, 3, 3, 1, 2, 721, 1, KindUpgrade, 0, GSwirl, ToneArcane, FxAbExtra, 1.f, FxNone, 0, tid(TkArcaneMissiles), L"Ricochet", L"Each wave of Arcane Missiles finds %1 more nearby foe."},
        {727, ClassMage, TreeClass, 1, 3, 2, 1, 720, 1, KindUpgrade, 0, GRune, ToneArcane, FxAbDuration, .25f, FxAbPoints, 3.f, A::AbilityManaShield, L"Thick Shield", L"Mana Shield lasts %1 longer and holds more (+%2 Mana Shield skill)."},
        {728, ClassMage, TreeClass, 2, 4, 1, 2, 724, 1, KindActive, 0, GBolt, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkArcaneSurge), L"Arcane Surge", L"Restore half your mana at once; +15% spell damage for 6 s."},
        {729, ClassMage, TreeClass, 0, 4, 2, 1, 725, 1, KindUpgrade, 0, GSnow, ToneWater, FxAbStun, .20f, FxAbSlow, 1500.f, tid(TkFrostNova), L"Deep Freeze", L"Frost Nova freezes foes solid (%1 more stun chance) and slows %2 longer."},
        {730, ClassMage, TreeClass, 4, 4, 2, 1, 726, 1, KindUpgrade, 0, GSwirl, ToneArcane, FxAbWard, .04f, FxNone, 0, tid(TkArcaneMissiles), L"Refracting Shell", L"Casting Arcane Missiles wards you for %1 of your health."},
        {731, ClassMage, TreeClass, 1, 5, 2, 1, 722, 1, KindUpgrade, 0, GStar, ToneArcane, FxAbCooldown, .20f, FxAbPoints, 3.f, A::AbilityTeleport, L"Blink Mastery", L"Teleport recovers %1 sooner and carries further (+%2 Teleport skill)."},
        {732, ClassMage, TreeClass, 3, 5, 2, 1, 728, 1, KindPassive, 0, GDrop, ToneArcane, FxManaOnHit, .01f, FxNone, 0, 0, L"Mana Font", L"Each hit you land returns %1 of your mana."},
        {733, ClassMage, TreeClass, 1, 6, 1, 3, 728, 1, KindKeystone, 36, GCrown, ToneArcane, FxAbilityPower, .12f, FxManaCost, -.10f, 0, L"Archmage", L"Your abilities strike %1 harder, but cost %2 more mana."},
        {734, ClassMage, TreeClass, 3, 6, 1, 3, 728, 1, KindKeystone, 36, GCrown, ToneArcane, FxEcho, .15f, FxManaOnHit, .01f, 0, L"Spellweaver", L"%1 chance that an ability strikes a second time; each hit returns %2 more mana."},
        // Fire
        {740, ClassMage, TreeSpecA, 2, 0, 1, 2, 0, 0, KindActive, 0, GFlame, ToneFire, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityFireExplosion, L"Fire Explosion", L"Detonate the air around you in fire. Explosion skill %2."},
        {741, ClassMage, TreeSpecA, 1, 1, 1, 2, 740, 1, KindActive, 0, GFlame, ToneFire, FxAbUnlock, 1.f, FxNone, 0, tid(TkDragonBreath), L"Dragon's Breath", L"Breathe a gout of flame down a cone before you for a second, setting foes burning."},
        {742, ClassMage, TreeSpecA, 3, 1, 2, 1, 740, 1, KindUpgrade, 0, GFlame, ToneFire, FxAbDamage, .15f, FxAbCooldown, .10f, A::AbilityFireExplosion, L"Blast Radius", L"Fire Explosion strikes %1 harder and recovers %2 sooner."},
        {743, ClassMage, TreeSpecA, 3, 2, 1, 2, 740, 1, KindActive, 0, GFlame, ToneFire, FxAbUnlock, 1.f, FxNone, 0, tid(TkFlamePillar), L"Flame Pillar", L"A column of fire erupts ahead for 2 s. Each beat lifts enemies off their feet."},
        {744, ClassMage, TreeSpecA, 0, 2, 1, 2, 741, 1, KindActive, 0, GFlame, ToneFire, FxAbUnlock, 1.f, FxNone, 0, tid(TkCombustion), L"Combustion", L"For 8 s: +25% critical chance and half your hits set enemies burning."},
        {745, ClassMage, TreeSpecA, 2, 3, 1, 2, 741, 1, KindUpgrade, 0, GFlame, ToneFire, FxAbRadius, .24f, FxNone, 0, tid(TkDragonBreath), L"Bellows", L"Widen the breath cone and extend its reach by %1."},
        {746, ClassMage, TreeSpecA, 1, 3, 2, 1, 741, 1, KindUpgrade, 0, GFlame, ToneFire, FxAbBurn, .20f, FxAbExtra, 1.f, tid(TkDragonBreath), L"Searing Breath", L"Dragon's Breath sets %1 more foes burning and lasts %2 more gout."},
        {747, ClassMage, TreeSpecA, 1, 4, 1, 2, 745, 1, KindActive, 0, GSwirl, ToneFire, FxAbUnlock, 1.f, FxNone, 0, tid(TkRingOfFire), L"Ring of Fire", L"An orbiting band of flame burns foes between 2 and 6 blocks away for 4 s. Keep them on its rim."},
        {748, ClassMage, TreeSpecA, 3, 4, 2, 1, 743, 1, KindUpgrade, 0, GFlame, ToneFire, FxAbExtra, 1.f, FxAbRadius, .20f, tid(TkFlamePillar), L"Inferno Column", L"Flame Pillar burns %1 more time and spreads %2 wider."},
        {749, ClassMage, TreeSpecA, 2, 5, 1, 2, 745, 1, KindUpgrade, 0, GStar, ToneFire, FxAbWard, .14f, FxNone, 0, tid(TkDragonBreath), L"Kiln Skin", L"Ward yourself for %1 of your health as you breathe fire."},
        {750, ClassMage, TreeSpecA, 0, 5, 2, 1, 745, 1, KindUpgrade, 0, GFlame, ToneFire, FxAbKnock, 3.f, FxAbDrain, .04f, tid(TkDragonBreath), L"Backdraft", L"The fire pushes enemies back by %1 and returns %2 of damage as health."},
        {751, ClassMage, TreeSpecA, 1, 6, 1, 3, 749, 1, KindKeystone, 37, GCrown, ToneFire, FxBurn, .15f, FxAbilityPower, .06f, 0, L"Inferno", L"%1 more chance to set enemies burning and your abilities strike %2 harder."},
        {752, ClassMage, TreeSpecA, 3, 6, 1, 3, 749, 1, KindKeystone, 37, GCrown, ToneFire, FxLastStand, .20f, FxCastHeal, .02f, 0, L"Phoenix", L"Once every three minutes a killing blow leaves you at %1 of your health; every ability you use heals %2."},
        {753, ClassMage, TreeSpecA, 4, 5, 2, 1, 743, 1, KindPassive, 0, GFlame, ToneFire, FxBurn, .04f, FxNone, 0, 0, L"Kindling", L"%1 chance that a hit sets the enemy burning."},
        // Water
        {760, ClassMage, TreeSpecB, 2, 0, 1, 2, 0, 0, KindActive, 0, GDrop, ToneWater, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityHealingStream, L"Healing Stream", L"A stream of water that mends you and your allies, gently at first. Stream skill %2."},
        {761, ClassMage, TreeSpecB, 1, 1, 1, 2, 760, 1, KindActive, 0, GWave, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkTidalWave), L"Tidal Wave", L"A wall of water rolls out along your aim, sweeping foes away."},
        {762, ClassMage, TreeSpecB, 3, 1, 3, 1, 760, 1, KindPassive, 0, GPlus, ToneWater, FxHealPower, .12f, FxNone, 0, 0, L"Tidewater", L"Your healing is %1 stronger."},
        {763, ClassMage, TreeSpecB, 2, 2, 1, 2, 760, 1, KindActive, 0, GDrop, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkTidalMend), L"Tidal Mend", L"A splash of clear water heals you and allies within 10 blocks for 10% of health."},
        {764, ClassMage, TreeSpecB, 0, 2, 1, 2, 761, 1, KindActive, 0, GWave, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkUndertow), L"Undertow", L"A dragging wave: enemies within 9 blocks are struck, pulled in and dazed."},
        {765, ClassMage, TreeSpecB, 3, 3, 2, 1, 762, 1, KindUpgrade, 0, GDrop, ToneWater, FxAbMana, .15f, FxAbPoints, 3.f, A::AbilityHealingStream, L"Deep Stream", L"Healing Stream costs %1 less mana and flows stronger (+%2 Stream skill)."},
        {766, ClassMage, TreeSpecB, 1, 3, 1, 2, 763, 1, KindActive, 0, GShield, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkBubbleWard), L"Bubble Ward", L"A bubble of water takes blows worth 15% of your health for 8 s."},
        {767, ClassMage, TreeSpecB, 2, 4, 1, 2, 763, 1, KindActive, 0, GDrop, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkHealingRain), L"Healing Rain", L"A soft rain falls on the spot ahead for 5 s, healing you and friends under it a little each beat."},
        {768, ClassMage, TreeSpecB, 3, 4, 2, 1, 763, 1, KindUpgrade, 0, GDrop, ToneWater, FxAbHeal, .06f, FxAbCooldown, .15f, tid(TkTidalMend), L"Spring Tide", L"Tidal Mend heals %1 more of health and recovers %2 sooner."},
        {769, ClassMage, TreeSpecB, 0, 4, 1, 2, 764, 1, KindActive, 0, GSwirl, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkWhirlpool), L"Whirlpool", L"A vortex pulls enemies in a spiral toward the eye, slowing them for your next spell."},
        {770, ClassMage, TreeSpecB, 2, 5, 2, 1, 767, 1, KindUpgrade, 0, GDrop, ToneWater, FxAbExtra, 2.f, FxAbHeal, .01f, tid(TkHealingRain), L"Monsoon", L"Healing Rain falls %1 beats longer and each beat heals %2 more."},
        {771, ClassMage, TreeSpecB, 0, 5, 2, 1, 761, 1, KindUpgrade, 0, GWave, ToneWater, FxAbStun, .20f, FxAbRadius, .20f, tid(TkTidalWave), L"Breaker", L"Tidal Wave knocks foes off their feet (%1 stun chance) and rolls %2 further."},
        {772, ClassMage, TreeSpecB, 4, 5, 2, 1, 762, 1, KindPassive, 0, GPlus, ToneWater, FxHealPower, .10f, FxRegen, .003f, 0, L"Wellspring of Life", L"Your healing is %1 stronger and you recover %2 of your health a second out of combat."},
        {773, ClassMage, TreeSpecB, 1, 6, 1, 3, 767, 1, KindKeystone, 38, GCrown, ToneWater, FxHealPower, .30f, FxCastHeal, .02f, 0, L"Ocean's Grace", L"Your healing is %1 stronger and every ability you use heals you %2."},
        {774, ClassMage, TreeSpecB, 3, 6, 1, 3, 767, 1, KindKeystone, 38, GCrown, ToneWater, FxDamageTaken, .08f, FxResist, .12f, 0, L"Frozen Heart", L"You take %1 less damage and have +%2 resistance."},
        // Water's healing grows here: the spells heal at 30% of Alpha's at first (ranged-mage, SpellCraft.h
        // mend: 0.30 + 0.5 x FxHealPower) and reach Alpha's full strength at +140% from these nodes.
        {775, ClassMage, TreeSpecB, 4, 2, 3, 1, 762, 1, KindPassive, 0, GPlus, ToneWater, FxHealPower, .10f, FxNone, 0, 0, L"Mending Waters", L"Your healing is %1 stronger."},
        {776, ClassMage, TreeSpecB, 4, 4, 2, 1, 775, 1, KindPassive, 0, GDrop, ToneWater, FxHealPower, .12f, FxNone, 0, 0, L"Font of Life", L"Your healing is %1 stronger."},
        // Earth (2.2.19): the element arts (ElementArts.h, ids 3200..; ranged-mage) and a few techniques. An art's
        // second rank strikes 20% harder (element_arts::use reads the rank).
        {780, ClassMage, TreeSpecC, 2, 0, 2, 2, 0, 0, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxNone, 0, 3202, L"Stone Spikes", L"Five spikes of rock burst from the ground one after another in a line ahead. Rank 2 strikes 20% harder."},
        {781, ClassMage, TreeSpecC, 1, 1, 2, 2, 780, 1, KindActive, 0, GMountain, ToneBrown, FxAbUnlock, 1.f, FxNone, 0, 3200, L"Boulder Toss", L"Lob a boulder that bursts where it lands, staggering what it hits. Rank 2 strikes 20% harder."},
        {782, ClassMage, TreeSpecC, 3, 1, 2, 2, 780, 1, KindActive, 0, GShield, ToneStone, FxAbUnlock, 1.f, FxNone, 0, 3203, L"Granite Skin", L"Stone wraps you: a shield worth 30% of your health for 8 s. Rank 2 holds 20% more."},
        {783, ClassMage, TreeSpecC, 2, 2, 2, 2, 780, 1, KindActive, 0, GMountain, ToneBrown, FxAbUnlock, 1.f, FxNone, 0, 3201, L"Tremor", L"The ground heaves around you: foes are thrown, staggered and slowed. Rank 2 strikes 20% harder."},
        {784, ClassMage, TreeSpecC, 0, 2, 1, 2, 781, 1, KindActive, 0, GSkull, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkPetrify), L"Petrify", L"Turn the foe nearest your aim to stone: it cannot move or act for a while, and stays slowed after."},
        {785, ClassMage, TreeSpecC, 3, 3, 2, 2, 782, 1, KindActive, 0, GMountain, ToneBrown, FxAbUnlock, 1.f, FxNone, 0, 3204, L"Rockfall", L"Rocks crash down on up to five foes within 16 blocks. Rank 2 strikes 20% harder."},
        {786, ClassMage, TreeSpecC, 1, 3, 2, 1, 784, 1, KindUpgrade, 0, GSkull, ToneStone, FxAbExtra, 1.f, FxAbSlow, 1500.f, tid(TkPetrify), L"Basilisk Gaze", L"Petrify spreads to %1 more foe near the first and slows %2 longer."},
        {787, ClassMage, TreeSpecC, 2, 4, 1, 2, 783, 1, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkEarthenWall), L"Earthen Wall", L"Raise a wide barrier across your aim for 5 s. It pushes enemies back to the far side."},
        {789, ClassMage, TreeSpecC, 4, 4, 2, 2, 785, 1, KindPassive, 0, GMountain, ToneBrown, FxCastWard, .025f, FxNone, 0, 0, L"Basalt Shell", L"Casting a technique grants a ward worth %1 of your health."},
        {788, ClassMage, TreeSpecC, 1, 5, 2, 1, 787, 1, KindUpgrade, 0, GMountain, ToneStone, FxAbExtra, 2.f, FxAbKnock, 4.f, tid(TkEarthenWall), L"Rampart", L"Earthen Wall stands %1 beats longer and shoves foes further."},
        {790, ClassMage, TreeSpecC, 2, 5, 1, 2, 787, 1, KindUpgrade, 0, GMountain, ToneBrown, FxAbSlow, 1400.f, FxAbStun, .22f, tid(TkEarthenWall), L"Gatehouse", L"Earthen Wall holds enemies for %1 longer with a %2 chance to stun on contact."},
        {791, ClassMage, TreeSpecC, 4, 5, 2, 1, 789, 1, KindPassive, 0, GAnchor, ToneStone, FxStunResist, .15f, FxArmor, .05f, 0, L"Bedrock", L"Stuns on you are %1 shorter; +%2 armour."},
        {792, ClassMage, TreeSpecC, 1, 6, 1, 3, 790, 1, KindKeystone, 39, GCrown, ToneStone, FxCastWard, .08f, FxArmor, .15f, 0, L"Mountain Heart", L"Every technique you use wards you for %1 of your health; +%2 armour."},
        {793, ClassMage, TreeSpecC, 3, 6, 1, 3, 790, 1, KindKeystone, 39, GCrown, ToneStone, FxCooldown, .08f, FxStunResist, .20f, 0, L"Tectonic", L"Abilities recover %1 sooner; stuns on you are %2 shorter."},
        // Electric (2.2.19): the element arts and a few techniques.
        {800, ClassMage, TreeSpecD, 2, 0, 2, 2, 0, 0, KindActive, 0, GBolt, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, 3220, L"Chain Lightning", L"A bolt that leaps from the foe it strikes to four more. Rank 2 strikes 20% harder."},
        {801, ClassMage, TreeSpecD, 1, 1, 1, 2, 800, 1, KindActive, 0, GBolt, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkSparkDash), L"Spark Dash", L"Become a streak of lightning for an instant: dash 14 blocks, shocking everything you pass through."},
        {802, ClassMage, TreeSpecD, 3, 1, 2, 2, 800, 1, KindActive, 0, GBolt, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, 3221, L"Thunderclap", L"A stunning blast of thunder around you. Rank 2 strikes 20% harder."},
        {803, ClassMage, TreeSpecD, 2, 2, 2, 2, 800, 1, KindActive, 0, GSwirl, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, 3225, L"Static Field", L"For 4 s every foe within 5.5 blocks is shocked twice a second. Rank 2 strikes 20% harder."},
        {804, ClassMage, TreeSpecD, 0, 2, 2, 1, 801, 1, KindUpgrade, 0, GBolt, ToneTeal, FxAbWard, .06f, FxAbCooldown, .15f, tid(TkSparkDash), L"Afterimage", L"Spark Dash leaves you warded for %1 of your health and recovers %2 sooner."},
        {805, ClassMage, TreeSpecD, 3, 3, 1, 2, 802, 1, KindActive, 0, GBolt, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkLightningStrike), L"Lightning Strike", L"Half a second after you point, a bolt from the sky strikes the spot ahead with a stunning crash."},
        {807, ClassMage, TreeSpecD, 1, 3, 2, 2, 801, 1, KindActive, 0, GBolt, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, 3223, L"Overcharge", L"For 6 s your spells leave your hands with no windup. Rank 2 is stronger still."},
        {808, ClassMage, TreeSpecD, 0, 4, 2, 2, 807, 1, KindUpgrade, 0, GBolt, ToneIndigo, FxAbSlow, 1600.f, FxAbMana, .12f, tid(TkSparkDash), L"Slipstream", L"Spark Dash leaves pursuers slowed for %1 and costs %2 less mana."},
        {810, ClassMage, TreeSpecD, 2, 4, 2, 2, 803, 1, KindActive, 0, GStar, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, 3224, L"Ball Lightning", L"A slow orb drifts out, zapping every foe within 4 blocks, then bursts. Rank 2 strikes 20% harder."},
        {806, ClassMage, TreeSpecD, 4, 4, 2, 1, 805, 1, KindUpgrade, 0, GBolt, ToneIndigo, FxAbExtra, 1.f, FxAbRadius, .25f, tid(TkLightningStrike), L"Thunderhead", L"Lightning Strike falls %1 more time and over %2 more ground."},
        {811, ClassMage, TreeSpecD, 4, 5, 2, 1, 805, 1, KindPassive, 0, GBolt, ToneIndigo, FxManaOnHit, .008f, FxNone, 0, 0, L"Conductive", L"Each hit you land returns %1 of your mana."},
        {812, ClassMage, TreeSpecD, 1, 6, 1, 3, 810, 1, KindKeystone, 40, GCrown, ToneIndigo, FxKillRefresh, 3500.f, FxAttackSpeed, .06f, 0, L"Live Wire", L"Each enemy you fell takes %1 off every ability's recovery; you attack %2 faster."},
        {813, ClassMage, TreeSpecD, 3, 6, 1, 3, 810, 1, KindKeystone, 40, GCrown, ToneIndigo, FxCooldown, .08f, FxCritChance, .05f, 0, L"Storm Caller", L"Abilities recover %1 sooner; +%2 critical chance."},

        // ===== Rogue =====
        {820, ClassRogue, TreeClass, 2, 0, 1, 2, 0, 0, KindActive, 0, GArrow, ToneShadow, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityIntercept, L"Intercept", L"Dash along your aim into an enemy. Intercept skill %2."},
        {821, ClassRogue, TreeClass, 0, 0, 3, 1, 0, 0, KindPassive, 0, GFoot, ToneShadow, FxSneak, 4.f, FxNone, 0, 0, L"Sneak", L"The sneak key crouches you into a quiet walk that enemies notice from nearer. Sneak skill %1."},
        {822, ClassRogue, TreeClass, 4, 0, 1, 2, 0, 0, KindActive, 0, GFist, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkGouge), L"Gouge", L"A dirty jab to the foe right before you: it is stunned and cannot act for a moment."},
        {823, ClassRogue, TreeClass, 2, 1, 1, 2, 820, 1, KindActive, 0, GFoot, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkShadowstep), L"Shadowstep", L"Dart forward in a blur; for 3 s your blows from behind or from the shadows deal 50% more."},
        {824, ClassRogue, TreeClass, 0, 1, 2, 1, 821, 1, KindPassive, 0, GFeather, ToneShadow, FxSneakSpeed, .08f, FxNone, 0, 0, L"Silent Step", L"You sneak %1 faster."},
        {825, ClassRogue, TreeClass, 4, 1, 1, 2, 822, 1, KindUpgrade, 0, GDagger, ToneBlood, FxAbBurn, .55f, FxNone, 0, tid(TkGouge), L"Open Wound", L"Gouge has a %1 chance to leave a bleeding wound."},
        {826, ClassRogue, TreeClass, 0, 2, 1, 1, 821, 2, KindPassive, 0, GFoot, ToneShadow, FxCrawl, 1.f, FxNone, 0, 0, L"Crawl", L"The sneak key with the walk key drops you to a crawl: lower, slower and quieter still."},
        {827, ClassRogue, TreeClass, 2, 2, 1, 2, 823, 1, KindActive, 0, GDagger, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkFanOfKnives), L"Fan of Knives", L"Spin and fling knives in every direction: foes within 5 blocks are cut, some left bleeding."},
        {828, ClassRogue, TreeClass, 3, 2, 2, 1, 820, 1, KindUpgrade, 0, GArrow, ToneShadow, FxAbCooldown, .15f, FxAbDamage, .20f, A::AbilityIntercept, L"Lunge", L"Intercept recovers %1 sooner and strikes %2 harder."},
        {829, ClassRogue, TreeClass, 1, 3, 2, 1, 823, 1, KindPassive, 0, GDagger, ToneShadow, FxBackstab, .10f, FxNone, 0, 0, L"Backstab", L"+%1 damage from behind an enemy or out of sneaking."},
        {830, ClassRogue, TreeClass, 3, 3, 1, 2, 823, 1, KindActive, 0, GMask, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkSmokeBomb), L"Smoke Bomb", L"Leave smoke for 8 s. You and allies inside can attack at full stealth. Slows nearby foes."},
        {831, ClassRogue, TreeClass, 4, 3, 2, 1, 825, 1, KindUpgrade, 0, GDagger, ToneBlood, FxAbDrain, .15f, FxAbCooldown, .12f, tid(TkGouge), L"Hemorrhage", L"Gouge returns %1 of damage as health and recovers %2 sooner."},
        {832, ClassRogue, TreeClass, 2, 4, 1, 2, 827, 1, KindActive, 0, GFeather, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkTumble), L"Tumble", L"Flip away from your aim; for 2 s you shrug off half of all blows."},
        {833, ClassRogue, TreeClass, 1, 4, 2, 1, 827, 1, KindUpgrade, 0, GDagger, ToneShadow, FxAbBurn, .25f, FxAbRadius, .25f, tid(TkFanOfKnives), L"Poisoned Fans", L"Fan of Knives leaves %1 more foes bleeding and flies %2 further."},
        {834, ClassRogue, TreeClass, 3, 4, 2, 1, 822, 1, KindUpgrade, 0, GFist, ToneShadow, FxAbSlow, 2000.f, FxAbCooldown, .15f, tid(TkGouge), L"Blinding Gouge", L"Gouge leaves the foe slowed for %1 after the stun and recovers %2 sooner."},
        {835, ClassRogue, TreeClass, 0, 5, 2, 1, 826, 1, KindPassive, 0, GMoon, ToneShadow, FxSneak, 4.f, FxNone, 0, 0, L"Deep Shadows", L"+%1 Sneak skill."},
        {836, ClassRogue, TreeClass, 2, 5, 2, 1, 832, 1, KindPassive, 0, GClock, ToneShadow, FxKillRefresh, 1500.f, FxNone, 0, 0, L"Cutthroat Tempo", L"Each enemy you fell takes %1 off every ability's recovery."},
        {837, ClassRogue, TreeClass, 1, 6, 1, 3, 832, 1, KindKeystone, 41, GCrown, ToneShadow, FxBackstab, .20f, FxCritChance, .04f, 0, L"Night Blade", L"+%1 damage from behind or out of sneaking and +%2 critical chance."},
        {838, ClassRogue, TreeClass, 3, 6, 1, 3, 832, 1, KindKeystone, 41, GCrown, ToneShadow, FxAttackSpeed, .08f, FxEvasion, .06f, 0, L"Quicksilver", L"You attack %1 faster and shrug off %2 of blows."},
        // Assassin
        {840, ClassRogue, TreeSpecA, 2, 0, 1, 2, 0, 0, KindActive, 0, GMask, ToneBlood, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityCamouflage, L"Camouflage", L"Fade from sight for a while. Camouflage skill %2."},
        {841, ClassRogue, TreeSpecA, 1, 1, 1, 2, 840, 1, KindActive, 0, GDagger, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkPoisonBlades), L"Poisoned Blades", L"Coat your blades: for 10 s most hits poison."},
        {842, ClassRogue, TreeSpecA, 3, 1, 2, 1, 840, 1, KindUpgrade, 0, GMask, ToneBlood, FxAbDuration, .25f, FxAbCooldown, .10f, A::AbilityCamouflage, L"Lingering Shade", L"Camouflage lasts %1 longer and recovers %2 sooner."},
        {843, ClassRogue, TreeSpecA, 2, 2, 1, 2, 840, 1, KindActive, 0, GDagger, ToneBlood, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityAssassinate, L"Assassinate", L"Leap behind one foe and land four stabs. Assassinate skill %2."},
        {844, ClassRogue, TreeSpecA, 0, 2, 1, 2, 841, 1, KindActive, 0, GFlask, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkToxicCloud), L"Toxic Cloud", L"Shatter a flask on the spot ahead: a green cloud hangs there for 4 s, poisoning and slowing foes inside."},
        {845, ClassRogue, TreeSpecA, 3, 3, 1, 2, 843, 1, KindActive, 0, GSkull, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkMarkDeath), L"Mark for Death", L"For 8 s critical hits deal 50% more and wounded foes take 30% more."},
        {846, ClassRogue, TreeSpecA, 1, 3, 2, 1, 843, 1, KindUpgrade, 0, GDagger, ToneBlood, FxAbDamage, .20f, FxAbPoints, 3.f, A::AbilityAssassinate, L"Death Blow", L"Assassinate strikes %1 harder (+%2 Assassinate skill)."},
        {847, ClassRogue, TreeSpecA, 2, 4, 1, 2, 843, 1, KindActive, 0, GMask, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkAmbushStrike), L"Ambush Strike", L"Lunge at the foe nearest your aim and drive your blade home: a heavy blow that may stun."},
        {848, ClassRogue, TreeSpecA, 0, 4, 2, 1, 844, 1, KindUpgrade, 0, GFlask, ToneBlood, FxAbExtra, 2.f, FxAbRadius, .25f, tid(TkToxicCloud), L"Miasma", L"Toxic Cloud lingers %1 beats longer and spreads %2 wider."},
        {849, ClassRogue, TreeSpecA, 2, 5, 2, 1, 847, 1, KindUpgrade, 0, GMask, ToneBlood, FxAbStun, .25f, FxAbCooldown, .15f, tid(TkAmbushStrike), L"Silent Kill", L"Ambush Strike stuns %1 more often and recovers %2 sooner."},
        {850, ClassRogue, TreeSpecA, 4, 4, 2, 1, 845, 1, KindPassive, 0, GDrop, ToneBlood, FxBurn, .04f, FxNone, 0, 0, L"Venom", L"%1 chance that a hit poisons the enemy."},
        {851, ClassRogue, TreeSpecA, 1, 6, 1, 3, 847, 1, KindKeystone, 42, GCrown, ToneBlood, FxExecute, .20f, FxCritDamage, .15f, 0, L"Deathmark", L"+%1 damage to wounded foes and critical hits deal %2 more."},
        {852, ClassRogue, TreeSpecA, 3, 6, 1, 3, 847, 1, KindKeystone, 42, GCrown, ToneBlood, FxBurn, .20f, FxLifeSteal, .03f, 0, L"Plague Blade", L"%1 more chance to poison and your hits heal %2 of their damage."},
        // Ninja
        {860, ClassRogue, TreeSpecB, 2, 0, 1, 2, 0, 0, KindActive, 0, GStar, ToneIndigo, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityShuriken, L"Shuriken", L"Roll away and loose a spread of stars. Shuriken skill %2."},
        {861, ClassRogue, TreeSpecB, 1, 1, 1, 2, 860, 1, KindActive, 0, GDagger, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkKunaiVolley), L"Kunai Volley", L"Three quick throws of kunai down a narrow line before you."},
        {862, ClassRogue, TreeSpecB, 3, 1, 2, 1, 860, 1, KindUpgrade, 0, GStar, ToneIndigo, FxAbDamage, .20f, FxAbCooldown, .15f, A::AbilityShuriken, L"Star Storm", L"Shuriken strikes %1 harder and recovers %2 sooner."},
        {863, ClassRogue, TreeSpecB, 2, 2, 1, 2, 860, 1, KindActive, 0, GMoon, ToneIndigo, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityShadowBind, L"Shadow Bind", L"Pin one enemy's shadow to the ground. Bind skill %2."},
        {864, ClassRogue, TreeSpecB, 0, 2, 1, 2, 861, 1, KindActive, 0, GSwirl, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkFlicker), L"Flicker", L"For 6 s you attack 35% faster and shrug off 15% of blows."},
        {865, ClassRogue, TreeSpecB, 3, 3, 1, 2, 863, 1, KindActive, 0, GMoon, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkShadowLeap), L"Shadow Leap", L"Spring away, leaving your shadow behind: a moment later it bursts, stunning foes around it."},
        {866, ClassRogue, TreeSpecB, 1, 3, 2, 1, 861, 1, KindUpgrade, 0, GDagger, ToneIndigo, FxAbExtra, 1.f, FxAbSlow, 800.f, tid(TkKunaiVolley), L"Kunai Rain", L"Kunai Volley throws %1 more time and slows what it hits for %2."},
        {867, ClassRogue, TreeSpecB, 2, 4, 1, 2, 863, 1, KindActive, 0, GSwirl, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkBladeStorm), L"Blade Storm", L"Become a whirl of steel for 2 s, cutting everything close as you move."},
        {868, ClassRogue, TreeSpecB, 0, 4, 1, 2, 864, 1, KindUpgrade, 0, GStar, ToneIndigo, FxAbStun, .28f, FxNone, 0, tid(TkKunaiVolley), L"Pinning Needles", L"Each kunai has a %1 chance to stun a pursuer."},
        {869, ClassRogue, TreeSpecB, 4, 4, 2, 1, 863, 1, KindUpgrade, 0, GMoon, ToneIndigo, FxAbPoints, 3.f, FxAbCooldown, .15f, A::AbilityShadowBind, L"Shadow Grip", L"+%1 bind skill and Shadow Bind recovers %2 sooner."},
        {870, ClassRogue, TreeSpecB, 2, 5, 2, 1, 867, 1, KindUpgrade, 0, GSwirl, ToneIndigo, FxAbExtra, 2.f, FxAbRadius, .20f, tid(TkBladeStorm), L"Tempest", L"Blade Storm spins %1 beats longer and %2 wider."},
        {871, ClassRogue, TreeSpecB, 4, 5, 2, 1, 865, 1, KindPassive, 0, GSwirl, ToneIndigo, FxParryRefresh, 1500.f, FxParryWindow, 15.f, 0, L"Counter Stance", L"Each landed parry takes %1 off every ability's recovery; your parry window is %2 wider."},
        {872, ClassRogue, TreeSpecB, 1, 6, 1, 3, 867, 1, KindKeystone, 43, GCrown, ToneIndigo, FxEvasion, .10f, FxBackstab, .10f, 0, L"Shadow Dance", L"You shrug off %1 more blows and deal %2 more from behind."},
        {873, ClassRogue, TreeSpecB, 3, 6, 1, 3, 867, 1, KindKeystone, 43, GCrown, ToneIndigo, FxEcho, .15f, FxManaOnHit, .015f, 0, L"Thousand Cuts", L"%1 chance that an ability strikes a second time; each hit returns %2 of your mana."},

        // ===== Runekeeper =====
        {880, ClassRunekeeper, TreeClass, 1, 0, 1, 2, 0, 0, KindActive, 0, GRune, ToneTeal, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityManaShield, L"Mana Shield", L"Wrap yourself in mana that takes blows for you. Mana Shield skill %2."},
        {881, ClassRunekeeper, TreeClass, 3, 0, 1, 2, 0, 0, KindActive, 0, GSword, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkRuneBlade), L"Rune Blade", L"A sweeping inscription restores mana for each foe hit, up to three."},
        {882, ClassRunekeeper, TreeClass, 1, 1, 1, 2, 880, 1, KindActive, 0, GRune, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkRuneWard), L"Rune Ward", L"A ward that takes blows worth a quarter of your health, for 8 s."},
        {883, ClassRunekeeper, TreeClass, 3, 1, 1, 2, 881, 1, KindUpgrade, 0, GRune, ToneArcane, FxAbKnock, 11.f, FxNone, 0, tid(TkRuneBlade), L"Repulsion", L"Rune Blade drives foes back by %1 to make space."},
        {884, ClassRunekeeper, TreeClass, 2, 2, 1, 2, 880, 1, KindActive, 0, GAnchor, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkRunicChains), L"Runic Chains", L"Chains of light lash the foe nearest your aim and three more, slowing them all."},
        {885, ClassRunekeeper, TreeClass, 3, 3, 2, 1, 883, 1, KindUpgrade, 0, GRune, ToneArcane, FxAbRadius, .20f, FxAbStun, .15f, tid(TkRuneBlade), L"Resonance", L"Rune Blade reaches %1 further and stuns %2 more often."},
        {886, ClassRunekeeper, TreeClass, 1, 3, 1, 2, 882, 1, KindActive, 0, GRune, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkRuneTrap), L"Rune Trap", L"Etch a rune on the spot ahead: a moment later it detonates, stunning foes on it."},
        {887, ClassRunekeeper, TreeClass, 0, 3, 2, 1, 880, 1, KindUpgrade, 0, GShield, ToneTeal, FxAbDuration, .25f, FxAbPoints, 3.f, A::AbilityManaShield, L"Sigil Shield", L"Mana Shield lasts %1 longer and holds more (+%2 Mana Shield skill)."},
        {888, ClassRunekeeper, TreeClass, 2, 4, 1, 2, 884, 1, KindActive, 0, GStar, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkSigilPower), L"Sigil of Power", L"Inscribe a sigil around you for 5 s: foes in it are struck each beat, and you and friends in it mend a little."},
        {889, ClassRunekeeper, TreeClass, 4, 4, 2, 1, 884, 1, KindUpgrade, 0, GAnchor, ToneTeal, FxAbExtra, 1.f, FxAbSlow, 1500.f, tid(TkRunicChains), L"Binding Script", L"Runic Chains lash %1 more foe and slow %2 longer."},
        {890, ClassRunekeeper, TreeClass, 1, 5, 2, 1, 886, 1, KindUpgrade, 0, GRune, ToneTeal, FxAbExtra, 1.f, FxAbRadius, .30f, tid(TkRuneTrap), L"Twin Glyphs", L"Rune Trap goes off %1 more time and %2 wider."},
        {891, ClassRunekeeper, TreeClass, 3, 5, 2, 1, 888, 1, KindPassive, 0, GBolt, ToneTeal, FxManaOnHit, .01f, FxNone, 0, 0, L"Charged Glyphs", L"Each hit you land returns %1 of your mana."},
        {892, ClassRunekeeper, TreeClass, 1, 6, 1, 3, 888, 1, KindKeystone, 44, GCrown, ToneTeal, FxEcho, .15f, FxCooldown, .06f, 0, L"Runemaster", L"%1 chance that an ability strikes a second time; abilities recover %2 sooner."},
        {893, ClassRunekeeper, TreeClass, 3, 6, 1, 3, 888, 1, KindKeystone, 44, GCrown, ToneTeal, FxRegen, .008f, FxMaxHp, .06f, 0, L"Living Rune", L"You recover %1 of your health a second out of combat; +%2 maximum health."},
        // Warden
        {900, ClassRunekeeper, TreeSpecA, 2, 0, 1, 2, 0, 0, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilitySmash, L"Smash", L"Leap toward your aim and crush the ground where you land. Smash skill %2."},
        {901, ClassRunekeeper, TreeSpecA, 1, 1, 1, 2, 900, 1, KindActive, 0, GHand, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkEarthGrasp), L"Earthen Grasp", L"The ground seizes enemies within 8 blocks: struck, drawn in and slowed."},
        {902, ClassRunekeeper, TreeSpecA, 3, 1, 2, 1, 900, 1, KindUpgrade, 0, GMountain, ToneStone, FxAbCooldown, .12f, FxAbPoints, 3.f, A::AbilitySmash, L"Quake Steps", L"Smash recovers %1 sooner and lands harder (+%2 Smash skill)."},
        {903, ClassRunekeeper, TreeSpecA, 2, 2, 1, 2, 900, 1, KindActive, 0, GShield, ToneStone, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityBulwark, L"Bulwark", L"Brace yourself: blows hurt far less and no stun holds you. Bulwark skill %2."},
        {904, ClassRunekeeper, TreeSpecA, 0, 2, 1, 2, 901, 1, KindActive, 0, GMountain, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkStoneskin), L"Stoneskin", L"For 8 s: +50% armour and stuns 60% shorter."},
        {905, ClassRunekeeper, TreeSpecA, 3, 3, 1, 2, 903, 1, KindActive, 0, GFist, ToneStone, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityRockFist, L"Stoneward", L"Charge through foes; your first contact lends a short ward. Rock Fist skill %2."},
        {906, ClassRunekeeper, TreeSpecA, 1, 3, 2, 1, 901, 1, KindUpgrade, 0, GHand, ToneStone, FxAbStun, .20f, FxAbKnock, -3.f, tid(TkEarthGrasp), L"Grave Hold", L"Earthen Grasp holds foes fast (%1 more stun chance) and drags them closer."},
        {907, ClassRunekeeper, TreeSpecA, 2, 4, 1, 2, 903, 1, KindActive, 0, GRune, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkBastionRune), L"Bastion Rune", L"A rune circle follows you for 5 s, shoving back foes that close in; you take 15% less damage."},
        {908, ClassRunekeeper, TreeSpecA, 4, 4, 2, 1, 905, 1, KindUpgrade, 0, GFist, ToneStone, FxAbDamage, .20f, FxAbCooldown, .15f, A::AbilityRockFist, L"Boulder Fist", L"Stoneward strikes %1 harder and recovers %2 sooner."},
        {909, ClassRunekeeper, TreeSpecA, 1, 5, 2, 1, 903, 1, KindUpgrade, 0, GShield, ToneStone, FxAbDuration, .25f, FxAbCooldown, .10f, A::AbilityBulwark, L"Mountain's Patience", L"Bulwark lasts %1 longer and recovers %2 sooner."},
        {910, ClassRunekeeper, TreeSpecA, 3, 5, 2, 1, 907, 1, KindPassive, 0, GAnchor, ToneStone, FxStunResist, .15f, FxNone, 0, 0, L"Rooted", L"Stuns on you are %1 shorter."},
        {911, ClassRunekeeper, TreeSpecA, 1, 6, 1, 3, 907, 1, KindKeystone, 45, GCrown, ToneStone, FxAbilityPower, .10f, FxBossDamage, .08f, 0, L"Avalanche", L"Your abilities strike %1 harder and you deal +%2 to bosses."},
        {912, ClassRunekeeper, TreeSpecA, 3, 6, 1, 3, 907, 1, KindKeystone, 45, GCrown, ToneStone, FxDamageTaken, .08f, FxMaxHp, .06f, 0, L"Stone Warden", L"You take %1 less damage; +%2 maximum health."},
        // Seer
        {920, ClassRunekeeper, TreeSpecB, 2, 0, 1, 2, 0, 0, KindActive, 0, GDrop, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityHealingStream, L"Healing Stream", L"A stream that mends you and your allies. Stream skill %2."},
        {921, ClassRunekeeper, TreeSpecB, 1, 1, 1, 2, 920, 1, KindActive, 0, GEye, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkForesight), L"Foresight", L"For 6 s you shrug off 30% of blows and gain +10% critical chance."},
        {922, ClassRunekeeper, TreeSpecB, 4, 1, 1, 2, 920, 1, KindActive, 0, GStar, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityTeleport, L"Teleport", L"Blink a short way along your aim. Teleport skill %2."},
        {928, ClassRunekeeper, TreeSpecB, 3, 1, 2, 1, 920, 1, KindUpgrade, 0, GDrop, ToneArcane, FxAbMana, .15f, FxAbPoints, 3.f, A::AbilityHealingStream, L"Clear Waters", L"Healing Stream costs %1 less mana and flows stronger (+%2 Stream skill)."},
        {923, ClassRunekeeper, TreeSpecB, 2, 2, 1, 2, 920, 1, KindActive, 0, GRune, ToneArcane, FxAbUnlock, 1.f, FxAbPoints, 5.f, A::AbilityArcaneBind, L"Guiding Rune", L"Bind one enemy; your rune links it to a wounded friend and restores them. Bind skill %2."},
        {924, ClassRunekeeper, TreeSpecB, 0, 2, 3, 1, 921, 1, KindPassive, 0, GPlus, ToneArcane, FxHealPower, .10f, FxNone, 0, 0, L"Insight", L"Your healing is %1 stronger."},
        {925, ClassRunekeeper, TreeSpecB, 1, 3, 1, 2, 921, 1, KindActive, 0, GRune, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkMendingRune), L"Mending Rune", L"Heal yourself and allies within 10 blocks for 15%, then 1.2% a second for 6 s."},
        {926, ClassRunekeeper, TreeSpecB, 4, 3, 2, 1, 922, 1, KindUpgrade, 0, GStar, ToneArcane, FxAbCooldown, .20f, FxAbPoints, 3.f, A::AbilityTeleport, L"Far Step", L"Teleport recovers %1 sooner and carries further (+%2 Teleport skill)."},
        {927, ClassRunekeeper, TreeSpecB, 2, 4, 1, 2, 923, 1, KindActive, 0, GStar, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkStarfall), L"Starfall", L"Call four falling stars. Each impact also mends allies in the impact zone."},
        {929, ClassRunekeeper, TreeSpecB, 1, 5, 2, 1, 925, 1, KindUpgrade, 0, GRune, ToneWater, FxAbHeal, .05f, FxAbDuration, .40f, tid(TkMendingRune), L"Renewal", L"Mending Rune heals %1 more of health at once and its mending lasts %2 longer."},
        {930, ClassRunekeeper, TreeSpecB, 3, 5, 2, 1, 927, 1, KindUpgrade, 0, GStar, ToneArcane, FxAbExtra, 1.f, FxAbRadius, .20f, tid(TkStarfall), L"Comet Shower", L"Starfall rains %1 more wave over %2 more ground."},
        {931, ClassRunekeeper, TreeSpecB, 1, 6, 1, 3, 927, 1, KindKeystone, 46, GCrown, ToneArcane, FxHealPower, .20f, FxCooldown, .06f, 0, L"Prophet", L"Your healing is %1 stronger and abilities recover %2 sooner."},
        {932, ClassRunekeeper, TreeSpecB, 3, 6, 1, 3, 927, 1, KindKeystone, 46, GCrown, ToneArcane, FxEvasion, .08f, FxCritChance, .05f, 0, L"Fate Weaver", L"You shrug off %1 more blows and gain +%2 critical chance."},
        // ===== 2.2.222 ultimates: the eighth tier (UltimateRow) of every class and specialization tree =====
        // The tier needs 20 points spent above it in that tree and level 20 (tierNeed,
        // tierLevel). Fresh ids 940..956: no older book ever held them.
        {940, ClassWarrior, TreeClass, 2, 7, 1, 3, 614, 1, KindActive, 0, GUltFissure, ToneSteel, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltEarthsplitter), L"Earthsplitter", L"Roar, and every foe within 16 blocks turns on you while you raise your weapon; then bring it down. The ground splits for 22 blocks along your aim, hurling, stunning and slowing all on it, and shudders three times more. You take 30% less damage for 8 s."},
        {941, ClassWarrior, TreeSpecA, 2, 7, 1, 3, 627, 1, KindActive, 0, GUltRampage, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltRampage), L"Worldbreaker", L"Four seismic leaps along your aim (steer them as you go), each landing in a quake that throws foes and may stun them, and a crater-blow after the last. For 9 s you attack 40% faster and your hits heal you for 10% of their damage."},
        {942, ClassWarrior, TreeSpecB, 2, 7, 1, 3, 647, 1, KindActive, 0, GUltDome, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltBulwark), L"Unbreakable Bulwark", L"Plant a dome of force where you stand for 8 s: foes within 16 blocks turn on you, every foe inside it is thrown out at each beat, and you and your friends inside are mended. You take 55% less damage and shrug off stuns; the dome bursts outward as it falls."},
        {943, ClassRanger, TreeClass, 2, 7, 1, 3, 673, 1, KindActive, 0, GUltHunt, ToneNature, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltWildHunt), L"Wild Hunt", L"Call a spirit falcon flock: three times it finds a foe anywhere near you and rakes on through six more, slowing them. For 8 s you run 30% faster and your shots strike 25% harder."},
        {944, ClassRanger, TreeSpecA, 2, 7, 1, 3, 689, 1, KindActive, 0, GUltComet, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltComet), L"Skyfall Comet", L"Loose one arrow straight up. It comes back down as a comet on the spot ahead up to 30 blocks away, a crushing, stunning blow that sets foes burning, and its shards rain on the crater after it."},
        {945, ClassRanger, TreeSpecB, 2, 7, 1, 3, 710, 1, KindActive, 0, GUltPhantom, ToneGreen, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltPhantom), L"Phantom Step", L"Five dashes swinging left and right along your aim, cutting through every foe in the way. For 5 s blows slide off you 45% of the time and you strike critically 25% more often."},
        {946, ClassMage, TreeClass, 2, 7, 1, 3, 728, 1, KindActive, 0, GUltRift, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltSingularity), L"Arcane Singularity", L"Tear a rift open on the spot ahead: for 2.4 s it drags foes into it and slows them, then it collapses in a nova that hurls and stuns everything near it."},
        {947, ClassMage, TreeSpecA, 2, 7, 1, 3, 749, 1, KindActive, 0, GUltMeteor, ToneFire, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltMeteorFall), L"Meteor Fall", L"Call a great meteor down on the spot ahead. It strikes after a long breath, hurling and stunning all around and setting them burning, and the crater burns on for 3 s."},
        {948, ClassMage, TreeSpecB, 2, 7, 1, 3, 770, 1, KindActive, 0, GUltTide, ToneWater, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltTide), L"Great Tide", L"Heal yourself and your friends within 16 blocks, then send a wall of water 22 blocks along your aim that throws foes far and slows them. The ebb after it mends everyone around you four times and draws foes back in."},
        {949, ClassMage, TreeSpecC, 2, 7, 1, 3, 790, 1, KindActive, 0, GUltPeak, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltMountain), L"Rising Mountain", L"A spire of rock bursts up under the spot ahead, striking and holding all it lifts; then a titan's fist of stone comes down on them, hurling them and slowing them for 4 s."},
        {950, ClassMage, TreeSpecD, 2, 7, 1, 3, 810, 1, KindActive, 0, GUltCrown, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltStormCrown), L"Storm Crown", L"A crown of lightning forms over your head: for 6 s it lashes the foes around you, leaping on to three more each time, and it ends in a thunderfall that stuns all near you. You move and strike faster while it lasts."},
        {951, ClassRogue, TreeClass, 2, 7, 1, 3, 836, 1, KindActive, 0, GUltLotus, ToneShadow, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltLotus), L"Death Lotus", L"Spring up and let a lotus of daggers fall around you four times, cutting and poisoning all within 8 blocks; it blooms as you land, and you come down unseen."},
        {952, ClassRogue, TreeSpecA, 2, 7, 1, 3, 849, 1, KindActive, 0, GUltExecute, ToneBlood, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltExecution), L"Shadow Execution", L"Fade from sight. A moment later your shadow rises behind the foe nearest your aim and executes it: a terrible blow, far deadlier on the wounded, that heals you for a quarter of it. Then it leaps on to three more."},
        {953, ClassRogue, TreeSpecB, 2, 7, 1, 3, 870, 1, KindActive, 0, GUltTempest, ToneIndigo, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltTempest), L"Tempest of Blades", L"A storm of steel whirls round you for 3.5 s, cutting all within 6 blocks as you run, and flings itself outward at the end. You run 35% faster and blows slide off you 30% of the time meanwhile."},
        {954, ClassRunekeeper, TreeClass, 2, 7, 1, 3, 888, 1, KindActive, 0, GUltSigil, ToneTeal, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltSigil), L"Sigil of Ruin", L"Inscribe a great sigil on the spot ahead. It binds what stands on it, then goes off twice, each ring wider and stronger than the last."},
        {955, ClassRunekeeper, TreeSpecA, 2, 7, 1, 3, 907, 1, KindActive, 0, GUltOath, ToneStone, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltGrasp), L"Worldroot Grasp", L"Stone hands rise across a wide cone ahead, seize every foe there and drag it toward you; a moment later they close on them. Stone wards you for 9 s, worth 35% of your health."},
        {956, ClassRunekeeper, TreeSpecB, 2, 7, 1, 3, 927, 1, KindActive, 0, GUltProphecy, ToneArcane, FxAbUnlock, 1.f, FxNone, 0, tid(TkUltProphecy), L"Prophecy of Stars", L"Heal yourself and your friends within 16 blocks; for 6 s blows slide off you more often and you strike critically more often. Six stars fall on the spot ahead, and the last and greatest after them."},
    };
    count = int(sizeof(n) / sizeof(n[0]));
    return n;
}
// The node with this id (null for an unknown id).
inline const Node *node(int id)
{
    static const std::array<short, NodeCapacity> index = [] {
        std::array<short, NodeCapacity> at{};
        at.fill(-1);
        int count = 0;
        const Node *all = catalog(count);
        for (int i = 0; i < count; ++i)
            if (all[i].id > 0 && all[i].id < NodeCapacity) at[all[i].id] = short(i);
        return at;
    }();
    if (id <= 0 || id >= NodeCapacity || index[id] < 0) return nullptr;
    int count = 0;
    return &catalog(count)[index[id]];
}

// ---- trees, names ----------------------------------------------------------------------------------
inline bool general(int tree) { return tree >= TreeSurvival; }
inline const wchar_t *specName(int cls, int spec)
{
    switch (cls) {
    case ClassWarrior: return spec == 1 ? L"Guardian" : spec == 0 ? L"Berserker" : L"";
    case ClassRanger: return spec == 1 ? L"Scout" : spec == 0 ? L"Sniper" : L"";
    case ClassMage: return spec == SpecWater ? L"Water Mage" : spec == SpecEarth ? L"Earth Mage" : spec == SpecElectric ? L"Lightning Mage" : L"Fire Mage";
    case ClassRogue: return spec == 1 ? L"Ninja" : spec == 0 ? L"Assassin" : L"";
    case ClassRunekeeper: return spec == 1 ? L"Seer" : spec == 0 ? L"Warden" : L"";
    default: return L"";
    }
}
inline const wchar_t *className(int cls)
{
    switch (cls) {
    case ClassWarrior: return L"Warrior";
    case ClassRanger: return L"Ranger";
    case ClassMage: return L"Mage";
    case ClassRogue: return L"Rogue";
    case ClassRunekeeper: return L"Runekeeper";
    default: return L"Adventurer";
    }
}
// Whether the book shows this tree for the class (the third and fourth specialization trees: the mage's).
inline bool treeFor(int tree, int cls)
{
    const int s = specOfTree(tree);
    return s < 0 || s < specCount(cls);
}
inline const wchar_t *treeName(int tree, int cls)
{
    switch (tree) {
    case TreeClass: return className(cls);
    case TreeSpecA: case TreeSpecB: case TreeSpecC: case TreeSpecD: return specName(cls, specOfTree(tree));
    case TreeSurvival: return L"Survival";
    case TreeMovement: return L"Movement";
    case TreeCraft: return L"Crafting & Gathering";
    case TreeTrade: return L"Trade & Social";
    case TreeExplore: return L"Exploration";
    case TreeCombat: return L"Combat";
    default: return L"";
    }
}
inline int treeGlyph(int tree, int cls)
{
    switch (tree) {
    case TreeClass:
        return cls == ClassWarrior ? GSword : cls == ClassRanger ? GBow : cls == ClassMage ? GStaff : cls == ClassRogue ? GDagger : GRune;
    case TreeSpecA:
        return cls == ClassWarrior ? GSkull : cls == ClassRanger ? GTarget : cls == ClassMage ? GFlame : cls == ClassRogue ? GMask : GMountain;
    case TreeSpecB:
        return cls == ClassWarrior ? GShield : cls == ClassRanger ? GWing : cls == ClassMage ? GDrop : cls == ClassRogue ? GStar : GEye;
    case TreeSpecC: return GMountain;
    case TreeSpecD: return GBolt;
    case TreeSurvival: return GHeart;
    case TreeMovement: return GBoot;
    case TreeCraft: return GPick;
    case TreeTrade: return GCoin;
    case TreeExplore: return GCompass;
    default: return GSword;
    }
}
inline int treeTone(int tree, int cls)
{
    switch (tree) {
    case TreeClass:
        return cls == ClassWarrior ? ToneSteel : cls == ClassRanger ? ToneNature : cls == ClassMage ? ToneArcane : cls == ClassRogue ? ToneShadow : ToneTeal;
    case TreeSpecA:
        return cls == ClassWarrior ? ToneBlood : cls == ClassRanger ? ToneTeal : cls == ClassMage ? ToneFire : cls == ClassRogue ? ToneBlood : ToneStone;
    case TreeSpecB:
        return cls == ClassWarrior ? ToneStone : cls == ClassRanger ? ToneGreen : cls == ClassMage ? ToneWater : cls == ClassRogue ? ToneIndigo : ToneArcane;
    case TreeSpecC: return ToneStone;
    case TreeSpecD: return ToneIndigo;
    case TreeSurvival: return ToneRed;
    case TreeMovement: return ToneGreen;
    case TreeCraft: return ToneBrown;
    case TreeTrade: return ToneGold;
    case TreeExplore: return ToneBlue;
    default: return ToneSteel;
    }
}

// ---- rules ----------------------------------------------------------------------------------------
// Points per tier spent in the tiers above (in the same tree): two in a class tree (an ability costs two),
// three in a general one.
inline int tierPoints(int tree) { return general(tree) ? 3 : 2; }
// 2.2.222: the class and specialization trees end in an eighth tier, the ultimate's, which needs 20 points spent
// above it in that tree (the tier rule's 14 would come long before a tree is nearly learned) and level 20.
constexpr int UltimateRow = 7;
inline int tierRows(int tree) { return general(tree) ? 7 : UltimateRow + 1; }
inline int tierLevel(int row) { return row >= UltimateRow ? 20 : 1 + 2 * row; }
inline int tierNeed(int tree, int row) { return row >= UltimateRow && !general(tree) ? 20 : (row == 1 && !general(tree) ? 1 : row * tierPoints(tree)); }
// A node the character may hold: a general node, or one of its class (a specialization node only of
// the chosen specialization).
inline bool belongs(const Node &n, int cls, int spec)
{
    if (general(n.tree)) return n.cls == ClassNone;
    if (n.cls != cls) return false;
    const int s = specOfTree(n.tree);
    return s < 0 || s == spec;
}
// Shown in the book: the class's trees (every specialization) and the general ones.
inline bool shown(const Node &n, int cls) { return general(n.tree) ? n.cls == ClassNone : n.cls == cls; }
using Ranks = decltype(Book::ranks);
// 2026-12-06 (the player: "why does it say I have 2 but I only can use 1"): abilities and keystones took two
// points a rank, so the count on the page did not match what a click spent. Every rank of every node
// now takes one point.
inline int price(const Node &) { return 1; }

// The class trees' points: by level (2.2.19: the general trees no longer take them).
constexpr int ClassPointsPerLevel = SkillPointsPerLevel;
inline int classEarned(const Creature &c)
{
    return lessons::availablePoints(c.m_entityData.level, 0);
}
// Practice for the k-th point of a general tree (k from 1), and in all for the first `points`: a growing
// curve (the first point after a few minutes of running, crafting or fighting; the twentieth after hours).
// 2.2.20 (the player: "I'm getting the other skill points from the other actions way too fast"): 360 + 150 j + 6 j^2
// (2.2.19: 60 + 30 j + 2.5 j^2), with every deed worth about a third as much (SkillTreeFx.h pace): at ~20 a minute
// of focused play the first point takes ~18 minutes, the 5th ~53, the 10th ~1.8 hours, the 20th ~4.5 hours.
inline double practiceFor(int k) { const double j = double((std::max)(1, k) - 1); return 360.0 + 150.0 * j + 6.0 * j * j; }
// 2.2.19's curve (a version 2 book's practice was counted on it; afterLoad carries it over).
inline double practiceForV2(int k) { const double j = double((std::max)(1, k) - 1); return 60.0 + 30.0 * j + 2.5 * j * j; }
inline double practiceTotal(int points)
{
    double sum = 0.0;
    for (int k = 1; k <= points; ++k) sum += practiceFor(k);
    return sum;
}
inline int pointsFromPractice(float xp)
{
    int p = 0;
    double need = practiceFor(1), have = double((std::max)(0.f, xp));
    while (p < 400 && have >= need) { have -= need; ++p; need = practiceFor(p + 1); }
    return p;
}
// 2.2.20: a version 2 book's practice on the new curve: the points it had earned are kept (spent ranks stay
// paid for) and so is its share of the way to the next.
inline float practiceFromV2(float xp)
{
    int p = 0;
    double have = double((std::max)(0.f, xp)), need = practiceForV2(1);
    while (p < 400 && have >= need) { have -= need; ++p; need = practiceForV2(p + 1); }
    const double toward = std::clamp(have / need, 0.0, 1.0);
    double total = 0.0;
    for (int k = 1; k <= p; ++k) total += practiceFor(k);
    return float((std::min)(1.e9, total + toward * practiceFor(p + 1)));
}
// How far toward the next point (0..1).
inline float practiceProgress(float xp)
{
    const int p = pointsFromPractice(xp);
    const double before = practiceTotal(p);
    return float(std::clamp((double(xp) - before) / practiceFor(p + 1), 0.0, 1.0));
}
inline int generalEarned(const Creature &c, int tree)
{
    const Book *b = bookOf(c);
    const int i = practiceOf(tree);
    return b && i >= 0 ? pointsFromPractice(b->xp[i]) : 0;
}
inline int treeSpent(const Ranks &ranks, int tree, int cls, int spec, int belowRow = 99)
{
    int count = 0, spent = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i) {
        const Node &n = all[i];
        if (n.tree == tree && n.row < belowRow && ranks[n.id] && belongs(n, cls, spec)) spent += ranks[n.id] * price(n);
    }
    return spent;
}
// The class trees' spending (the class tree and the chosen specialization's).
inline int classSpent(const Ranks &ranks, int cls, int spec)
{
    int count = 0, spent = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i)
        if (ranks[all[i].id] && !general(all[i].tree) && belongs(all[i], cls, spec)) spent += ranks[all[i].id] * price(all[i]);
    return spent;
}
// Every point spent (class and general trees), for a class master's price.
inline int pointsSpent(const Ranks &ranks, int cls, int spec)
{
    int count = 0, spent = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i)
        if (ranks[all[i].id] && belongs(all[i], cls, spec)) spent += ranks[all[i].id] * price(all[i]);
    return spent;
}
// Points to spend in a tree's pool (a general tree's own, or the class trees' shared one).
inline int available(const Creature &c, const Ranks &ranks, int tree)
{
    const auto &e = c.m_entityData;
    if (general(tree)) return generalEarned(c, tree) - treeSpent(ranks, tree, e.classType, e.specialization);
    return classEarned(c) - classSpent(ranks, e.classType, e.specialization);
}
inline int needed(const Node &n)
{
    if (!n.need) return 0;
    const Node *p = node(n.need);
    return p ? (n.needRank ? (std::min)(int(n.needRank), int(p->ranks)) : int(p->ranks)) : 0;
}
enum Lock { Open, NoPoints, NeedsLevel, NeedsTier, NeedsParent, OtherSpec, OtherClass };
inline Lock blocked(const Creature &c, const Ranks &ranks, const Node &n)
{
    const auto &e = c.m_entityData;
    if (!shown(n, e.classType)) return OtherClass;
    if (!belongs(n, e.classType, e.specialization)) return OtherSpec;
    if (!general(n.tree) && e.level < tierLevel(n.row)) return NeedsLevel;
    if (treeSpent(ranks, n.tree, e.classType, e.specialization, n.row) < tierNeed(n.tree, n.row)) return NeedsTier;
    if (n.need && ranks[n.need] < needed(n)) return NeedsParent;
    if (available(c, ranks, n.tree) < price(n)) return NoPoints;
    return Open;
}
// Whether one rank of n can come off (a rank bought this visit): nothing learned leans on it.
inline bool removable(const Creature &c, const Ranks &ranks, const Node &n)
{
    if (!ranks[n.id]) return false;
    const auto &e = c.m_entityData;
    Ranks after = ranks;
    after[n.id]--;
    int count = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i) {
        const Node &m = all[i];
        if (!after[m.id] || !belongs(m, e.classType, e.specialization)) continue;
        if (m.need == n.id && after[n.id] < needed(m)) return false;
        if (m.tree == n.tree && m.row > n.row &&
            treeSpent(after, m.tree, e.classType, e.specialization, m.row) < tierNeed(m.tree, m.row)) return false;
    }
    return true;
}

// The old rank total is the soft knee. Keep every existing rank at full
// strength and approach 175% of its former total with decreasing increments.
// Spending, refunds, prerequisites and saves always use actual ranks.
inline float strength(const Node &n, int rank)
{
    const float knee = n.ranks;
    const float extra = float(rank) - knee;
    return extra <= 0.f ? float(rank) : knee + .75f * knee * extra / (extra + 1.5f * knee);
}
// A one-time unlock still needs a useful next rank, including non-damaging
// techniques. Their recovery improves by at most 20 percentage points.
inline float training(int rank)
{
    const float extra = float((std::max)(0, rank - 1));
    return .20f * extra / (extra + 5.f);
}
inline bool trainsRecovery(const Node &n)
{
    return n.e1 == FxAbUnlock && (isTechnique(n.ability) || n.ability < 256);
}

// ---- the cache ------------------------------------------------------------------------------------
inline void addFx(Book &b, Fx e, float v, int ability)
{
    if (e == FxNone) return;
    if (e < FxCount) { b.base[e] += v; return; }
    if (e == FxAbUnlock) {
        if (isTechnique(ability)) b.knowsTechnique[ability - TechniqueFirst] = 1;
        else if (ability > 0 && ability < 256) b.knowsAbility[ability] = 1;
        return;
    }
    const int channel = e - FxAbPoints;
    if (channel < 0 || channel >= AbChannels) return;
    if (isTechnique(ability)) b.tech[channel][ability - TechniqueFirst] += v;
    else if (ability > 0 && ability < 256) b.ab[channel][ability] += v;
}
// Rebuilds the node totals (base) and the per-ability tables from the ranks. Boons are added on top
// every frame by the client's tick (SkillTreeView.inl); fx starts equal to base.
inline void refresh(Creature &c)
{
    Book *b = bookOf(c);
    if (!b) return;
    const auto &e = c.m_entityData;
    for (float &v : b->base) v = 0.f;
    for (auto &row : b->ab) for (float &v : row) v = 0.f;
    for (auto &row : b->tech) for (float &v : row) v = 0.f;
    b->knowsAbility.fill(0);
    b->knowsTechnique.fill(0);
    int count = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i) {
        const Node &n = all[i];
        const int r = b->ranks[n.id];
        if (!r || !belongs(n, e.classType, e.specialization)) continue;
        const float scale = strength(n, r);
        addFx(*b, n.e1, n.v1 * scale, n.ability);
        if (trainsRecovery(n)) addFx(*b, FxAbCooldown, training(r), n.ability);
        if (n.e1 == FxCrawl) addFx(*b, FxSneak, 25.f * training(r), 0);
        // A technique's later ranks make it stronger (the first rank is the technique itself).
        const bool technique = n.e1 == FxAbUnlock && isTechnique(n.ability);
        addFx(*b, n.e2, n.v2 * (technique ? scale - 1.f : scale), n.ability);
    }
    for (int i = 0; i < FxCount; ++i) b->fx[i] = b->base[i];
    b->cachedRevision = b->revision;
    b->cachedClass = e.classType;
    b->cachedSpec = e.specialization;
}
// The book's share of Alpha's networked multipliers (so the host and every peer see the same maximum
// health, armour and resistance). Only the owner's process calls it (tick, afterLoad).
inline void applyMultipliers(Creature &c)
{
    if (!c.m_playerData || c.m_entityData.hostilityType != HostilityPlayer) return;
    auto &m = c.m_entityData.multipliers;
    m.hp = float(DefaultHealthMultiplier) * (std::max)(.3f, 1.f + fx(c, FxMaxHp));
    m.armor = (std::max)(.2f, 1.f + fx(c, FxArmor));
    m.resistance = (std::max)(.2f, 1.f + fx(c, FxResist));
}
// Alpha's eleven skill levels from the book (networked and saved as before).
inline void syncLegacy(Creature &c)
{
    Book *b = bookOf(c);
    if (!b) return;
    auto &levels = c.m_entityData.skillLevels;
    for (int i = 0; i < SkillCount; ++i) levels[i] = 0;
    auto points = [&](Fx e) { return (std::max)(0, int(std::lround(b->base[e]))); };
    levels[SkillPetTaming] = points(FxTamePoints);
    levels[SkillPetRiding] = points(FxRidePoints);
    levels[SkillClimbing] = points(FxClimbPoints);
    levels[SkillHangGliding] = points(FxGlidePoints);
    levels[SkillSwimming] = points(FxSwimPoints);
    levels[SkillBoatDriving] = points(FxBoatPoints);
    for (int a = 1; a < 256; ++a) {
        if (!b->knowsAbility[a]) continue;
        const int slot = abilitySkillIndex(a);
        if (slot < SkillClassAbilityFirst || slot > SkillClassAbilityFifth) continue;
        levels[slot] = (std::max)(levels[slot], (std::max)(1, int(std::lround(b->ab[AbPoints][a]))));
    }
    // Alpha's rogue Sneak skill (slot 2) carries the Sneak node's points (combat_moves::sneakSkill).
    if (c.m_entityData.classType == ClassRogue)
        levels[SkillClassAbilitySecond] = (std::max)(levels[SkillClassAbilitySecond], points(FxSneak));
}
// Refreshes when the ranks, the class or the specialization changed since the last refresh.
inline void ensure(Creature &c)
{
    Book *b = bookOf(c);
    if (!b) return;
    if (b->cachedRevision != b->revision || b->cachedClass != c.m_entityData.classType ||
        b->cachedSpec != c.m_entityData.specialization) {
        refresh(c);
        syncLegacy(c);
    }
}
// Commits new ranks.
inline void learn(Creature &c, const Ranks &ranks)
{
    Book *b = bookOf(c);
    if (!b) return;
    b->ranks = ranks;
    b->present = true;
    b->touch();
    refresh(c);
    syncLegacy(c);
}
// Training, its coin fee, and both ability bars share one character record.
template<class Change, class Save>
inline bool recordLesson(Creature &p, Change change, Save save) {
    auto *b = bookOf(p);
    if (!b) return false;
    const auto previous = std::make_unique<Book>(*b);
    const auto copper = p.m_inventory.m_copperBalance;
    const auto school = p.m_entityData.specialization;
    change();
    if (save()) return true;
    *b = *previous;
    p.m_inventory.m_copperBalance = copper;
    p.m_entityData.specialization = school;
    syncLegacy(p);
    return false;
}
inline void cleanAbilitySets(Book &b) {
    for(auto *layout : {&b.slots,&b.reserveSlots})
        for(auto &id : *layout) {
            if(!id || id==0xffff) continue;
            const auto *skill=id<NodeCapacity?node(id):nullptr;
            if(!skill || skill->kind!=KindActive || !b.ranks[id]) id=0;
        }
}
inline bool canChangeSet(const Creature &c) {
    const auto *b=bookOf(c);
    return b && c.m_entityData.hp>0 && b->combatMs>=6000 &&
        c.m_entityData.currentAbility==AbilityNone && !c.m_combo.bufferMs && (!b->poseAnimation || b->poseMs>=b->poseLength);
}
inline void exchangeSets(Book &b) {
    if(!b.reservePrepared) { b.reserveSlots=b.slots; b.reservePrepared=true; }
    b.reserveSlots.swap(b.slots); b.secondSet=!b.secondSet;
}
// Every rank of every tree (or of one tree) returned.
inline void unlearn(Creature &c, int tree = -1)
{
    Book *b = bookOf(c);
    if (!b) return;
    int count = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i)
        if (tree < 0 || all[i].tree == tree) b->ranks[all[i].id] = 0;
    cleanAbilitySets(*b);
    b->touch();
    refresh(c);
    syncLegacy(c);
}
// A class master's price, in copper, to unlearn `points` points (or to change specialization).
inline int unlearnCost(const Creature &c, int points)
{
    const float scale = itemPowerScale(float((std::max)(1, c.m_entityData.level)), ItemRarityWhite);
    const float discount = std::clamp(fx(c, FxRespecDiscount), 0.f, .6f);
    return (std::max)(0, int(std::lround((100.f + 25.f * float(points)) * scale * (1.f - discount))));
}
inline int specializationCost(const Creature &c)
{
    if (c.m_entityData.level <= 1) return 0;
    const float scale = itemPowerScale(float(c.m_entityData.level), ItemRarityWhite);
    const float discount = std::clamp(fx(c, FxRespecDiscount), 0.f, .6f);
    return (std::max)(0, int(std::lround(200.f * scale * (1.f - discount))));
}

// ---- actives and the ability keys -------------------------------------------------------------------
inline int activeAbility(const Node &n) { return n.e1 == FxAbUnlock ? n.ability : 0; }
// The learned actives of this class and specialization, in the book's order.
inline int knownActives(const Creature &c, const Node **out, int capacity)
{
    const Book *b = bookOf(c);
    if (!b) return 0;
    const auto &e = c.m_entityData;
    int count = 0, found = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count && found < capacity; ++i) {
        const Node &n = all[i];
        if (n.kind != KindActive || !b->ranks[n.id] || !belongs(n, e.classType, e.specialization)) continue;
        out[found++] = &n;
    }
    return found;
}
// The abilities on keys 1-4: the placed ones, then the other learned actives in the book's order (a key
// left on "auto"); a key cleared on purpose (0xffff) stays empty.
inline void keys(const Creature &c, int out[SlotCount])
{
    for (int i = 0; i < SlotCount; ++i) out[i] = AbilityNone;
    const Book *b = bookOf(c);
    if (!b) return;
    const Node *known[96];
    const int n = knownActives(c, known, 96);
    bool used[96] = {};
    for (int s = 0; s < SlotCount; ++s) {
        if (!b->slots[s] || b->slots[s] == 0xffff) continue;
        for (int i = 0; i < n; ++i)
            if (!used[i] && known[i]->id == b->slots[s]) { out[s] = activeAbility(*known[i]); used[i] = true; break; }
    }
    // An explicitly placed key keeps its place; the free ones take the rest in order.
    for (int s = 0; s < SlotCount; ++s) {
        if (out[s] != AbilityNone || b->slots[s] == 0xffff) continue;
        for (int i = 0; i < n; ++i)
            if (!used[i]) { out[s] = activeAbility(*known[i]); used[i] = true; break; }
    }
}
// The node on a key (0: none or auto-filled).
inline int slotNode(const Creature &c, int slot)
{
    const Book *b = bookOf(c);
    return b && slot >= 0 && slot < SlotCount && b->slots[slot] != 0xffff ? b->slots[slot] : 0;
}
// Puts a learned active on a key (it leaves any other key it was on); 0 sets the key to fill itself,
// 0xffff leaves it empty.
inline void place(Creature &c, int slot, int nodeId)
{
    Book *b = bookOf(c);
    if (!b || slot < 0 || slot >= SlotCount) return;
    if (nodeId && nodeId != 0xffff)
        for (auto &s : b->slots) if (s == nodeId) s = 0;
    b->slots[slot] = (unsigned short)nodeId;
}
// Whether the book runs the character (a player with player data in a world).
inline bool active(const Creature &c) { return c.m_playerData && c.m_entityData.hostilityType == HostilityPlayer; }

// ---- save ------------------------------------------------------------------------------------------
// Version 1 (2.2.18): ranks, keys, deeds, ledger. Version 2 (2.2.19) appends the six general trees' practice.
inline void write(BytesIO &out, const Book &b)
{
    BytesIO body;
    const unsigned version = 5; // 32-bit ranks. Versions 1-4 stored each rank in a byte.
    body.write(&version, 4);
    unsigned short pairs = 0;
    for (int i = 1; i < NodeCapacity; ++i) if (b.ranks[i]) ++pairs;
    body.write(&pairs, 2);
    for (int i = 1; i < NodeCapacity; ++i) {
        if (!b.ranks[i]) continue;
        const unsigned short id = (unsigned short)i;
        body.write(&id, 2);
        body.write(&b.ranks[i], 4);
    }
    body.write(b.slots.data(), int(sizeof(unsigned short) * SlotCount));
    body.write(&b.bossPoints, 4);
    body.write(&b.missionPoints, 4);
    body.write(&b.keeperPoints, 4);
    body.write(&b.respecs, 4);
    const unsigned char flags = b.notice ? 1 : 0;
    body.write(&flags, 1);
    const unsigned char ledger = (unsigned char)LedgerSize;
    body.write(&ledger, 1);
    for (const auto &e : b.bought) { body.write(&e.hash, 4); body.write(&e.paid, 4); }
    body.write(&b.boughtNext, 4);
    const unsigned char practices = (unsigned char)PracticeCount;
    body.write(&practices, 1);
    for (int i = 0; i < PracticeCount; ++i) body.write(&b.xp[i], 4);
    const unsigned char sets=(b.reservePrepared?1:0)|(b.secondSet?2:0);
    body.write(&sets,1);
    body.write(b.reserveSlots.data(),int(sizeof(unsigned short)*SlotCount));
    const unsigned length = unsigned(body.size());
    out.write(&BookTag, 4);
    out.write(&length, 4);
    if (length) out.write(body.m_data.data(), int(length));
}
// Reads the trailer if it is there (a damaged one is dropped as a whole; the points come back).
inline bool read(BytesIO &in, Book &b)
{
    if (in.size() - in.m_offset < 8) return false;
    unsigned tag = 0, length = 0;
    in.read(&tag, 4);
    in.read(&length, 4);
    if (tag != BookTag || length > unsigned(in.size() - in.m_offset) || length < 6) return false;
    BytesIO body;
    body.m_data.assign(in.m_data.begin() + in.m_offset, in.m_data.begin() + in.m_offset + int(length));
    in.skip(int(length));
    Book got;
    unsigned version = 0;
    unsigned short pairs = 0;
    body.read(&version, 4);
    body.read(&pairs, 2);
    if (version < 1 || version > 5 || pairs >= NodeCapacity || int(pairs) * (version >= 5 ? 6 : 3) > body.size() - body.m_offset) return false;
    long long totalRanks = 0;
    for (unsigned i = 0; i < pairs; ++i) {
        unsigned short id = 0;
        int rank = 0;
        body.read(&id, 2);
        body.read(&rank, version >= 5 ? 4 : 1);
        if (rank < 0 || (totalRanks += rank) > (std::numeric_limits<int>::max)()) return false;
        const Node *n = node(id);
        // A rank of a node that no longer exists (2.2.18's class nodes) is dropped: its points come back.
        if (n) got.ranks[id] = rank;
        else if (rank) got.droppedRanks += rank;
    }
    if (body.size() - body.m_offset < int(sizeof(unsigned short) * SlotCount) + 18) return false;
    body.read(got.slots.data(), int(sizeof(unsigned short) * SlotCount));
    body.read(&got.bossPoints, 4);
    body.read(&got.missionPoints, 4);
    body.read(&got.keeperPoints, 4);
    body.read(&got.respecs, 4);
    unsigned char flags = 0, ledger = 0;
    body.read(&flags, 1);
    body.read(&ledger, 1);
    if(body.size()-body.m_offset<int(ledger)*8+4) return false;
    got.notice = (flags & 1) != 0;
    for (int i = 0; i < int(ledger); ++i) {
        Bought e;
        body.read(&e.hash, 4);
        body.read(&e.paid, 4);
        if (i < LedgerSize) got.bought[size_t(i)] = e;
    }
    body.read(&got.boughtNext, 4);
    got.boughtNext = ((got.boughtNext % LedgerSize) + LedgerSize) % LedgerSize;
    if (version >= 2) {
        if(body.size()-body.m_offset<1) return false;
        unsigned char practices = 0;
        body.read(&practices, 1);
        if(body.size()-body.m_offset<int(practices)*4) return false;
        for (int i = 0; i < int(practices); ++i) {
            float v = 0.f;
            body.read(&v, 4);
            if (i < PracticeCount) got.xp[i] = std::isfinite(v) ? std::clamp(v, 0.f, 1.e9f) : 0.f;
        }
    }
    if(version>=4) {
        unsigned char sets=0;
        if(body.size()-body.m_offset<1+int(sizeof(unsigned short)*SlotCount))return false;
        body.read(&sets,1);
        if(sets!=0 && sets!=1 && sets!=3)return false;
        got.reservePrepared=(sets&1)!=0;got.secondSet=(sets&2)!=0;
        body.read(got.reserveSlots.data(),int(sizeof(unsigned short)*SlotCount));
    }
    got.readVersion = int(version);
    got.present = true;
    b = got;
    return true;
}
// After a character is read: drops ranks the class or specialization cannot hold, and an older
// character (no book) gets every point back: Alpha's eleven levels are cleared and the note is set.
// A 2.2.18 book (version 1): its general ranks stay, with each tree's practice set to what pays for them
// (2.2.18 bought them with level points); its class ranks were of nodes that are gone, so those points
// come back (the note says so), and keys that held them fill themselves again.
inline void afterLoad(Creature &c)
{
    Book *b = bookOf(c);
    if (!b) return;
    const auto &e = c.m_entityData;
    if (!b->present) {
        int spent = 0;
        for (int i = 0; i < SkillCount; ++i) spent += (std::max)(0, e.skillLevels[i]);
        b->ranks.fill(0);
        b->slots.fill(0);
        b->present = true;
        b->notice = spent > 0 || e.level > 1;
    } else {
        int count = 0;
        const Node *all = catalog(count);
        for (int i = 0; i < count; ++i)
            if (b->ranks[all[i].id] && !belongs(all[i], e.classType, e.specialization)) {
                // A specialization no longer held (or another class): returned.
                b->droppedRanks += b->ranks[all[i].id];
                b->ranks[all[i].id] = 0;
            }
        // 2.2.20: a 2.2.19 book (version 2) keeps the points it earned; its practice moves to the slower curve.
        if (b->readVersion == 2) {
            for (int i = 0; i < PracticeCount; ++i) b->xp[i] = practiceFromV2(b->xp[i]);
            b->readVersion = 3; // once (afterLoad may run again on the same book)
        }
        if (b->readVersion == 1)
            for (int t = TreeSurvival; t <= TreeCombat; ++t) {
                const int spent = treeSpent(b->ranks, t, e.classType, e.specialization);
                const float paid = float(practiceTotal(spent));
                float &xp = b->xp[t - TreeSurvival];
                if (xp < paid) xp = paid;
            }
        // A tree whose spending exceeds what it earned (a damaged record) is returned whole.
        for (int t = TreeSurvival; t <= TreeCombat; ++t)
            if (treeSpent(b->ranks, t, e.classType, e.specialization) > generalEarned(c, t)) {
                for (int i = 0; i < count; ++i) if (all[i].tree == t) b->ranks[all[i].id] = 0;
                b->notice = true;
            }
        if (classSpent(b->ranks, e.classType, e.specialization) > classEarned(c)) {
            for (int i = 0; i < count; ++i) if (!general(all[i].tree)) b->ranks[all[i].id] = 0;
            b->notice = true;
        }
        if (b->droppedRanks > 0) b->notice = true;
        cleanAbilitySets(*b);
    }
    b->touch();
    refresh(c);
    syncLegacy(c);
    applyMultipliers(c);
}

// ---- purchases (an item bought at a discount never sells back for profit) --------------------------
inline unsigned itemHashWithFormula(const Item &i,int formula)
{
    unsigned h = 2166136261u;
    auto mix = [&](unsigned v) { h = (h ^ v) * 16777619u; };
    mix(i.category); mix(unsigned(i.id)); mix(unsigned(i.modifier)); mix(formula); mix(i.rarity);
    mix(i.material); mix(i.flags); mix(unsigned(i.level)); mix(unsigned(i.spiritCount));
    return h ? h : 1u;
}
inline unsigned itemHash(const Item &i){return itemHashWithFormula(i,boot_wear::identity(i));}
inline int buyPrice(const Creature &c, int price)
{
    const float d = std::clamp(fx(c, FxBuyDiscount), 0.f, .30f);
    return (std::max)(price > 0 ? 1 : 0, int(std::floor(float(price) * (1.f - d) + .5f)));
}
// Trade practice for a purchase or a sale: a little for any deal, more for a dear one.
// 2.2.20: x pace::DealShare (1 to ~3.5 a deal; 2.2.19: 3 to ~10).
inline float dealPractice(int copper) { return pace::DealShare * (3.f + 2.f * std::log10(1.f + float((std::max)(0, copper)))); }
inline void noteBought(Creature &c, const Item &item, int paid)
{
    Book *b = bookOf(c);
    if (!b) return;
    auto &slot = b->bought[size_t(b->boughtNext)];
    slot.hash = itemHash(item);
    slot.paid = paid;
    b->boughtNext = (b->boughtNext + 1) % LedgerSize;
    practice(c, PracticeTrade, dealPractice(paid)); // 2.2.19
}
inline int sellPrice(const Creature &c, const Item &item, int price)
{
    const float s = std::clamp(fx(c, FxSellBonus), 0.f, .40f);
    int value = int(std::floor(float(price) * (1.f + s) + .5f));
    if (const Book *b = bookOf(c)) {
        // Bought here or elsewhere at a discount: it sells back for no more than was paid.
        const unsigned h=itemHash(item);
        std::array<unsigned,3> older{};
        if(item.category==ItemCategoryFeet && boot_wear::identity(item)==0) {
            for(int i=0;i<3;++i)older[i]=itemHashWithFormula(item,int(boot_wear::Plain)|int(i+1));
        }
        for(const auto &entry:b->bought)
            if(entry.paid>0 && entry.hash && (entry.hash==h || std::find(older.begin(),older.end(),entry.hash)!=older.end()))
                value=(std::min)(value,entry.paid);
    }
    return (std::max)(0, value);
}

// ---- text -------------------------------------------------------------------------------------------
enum Unit { UPct, UFineP, USec, UBlocks, UZones, UMs, UPoints, UCount, UNone };
inline Unit unit(Fx e)
{
    switch (e) {
    case FxRegen: case FxDiscoverXp: case FxManaOnHit: return UFineP;
    case FxRegenDelay: return USec;
    case FxFallHeight: case FxTreasureSense: case FxAbKnock: return UBlocks;
    case FxMapRadius: return UZones;
    case FxParryWindow: case FxFishWindow: case FxKillRefresh: case FxParryRefresh: case FxAbSlow: return UMs;
    case FxClimbPoints: case FxGlidePoints: case FxSwimPoints: case FxBoatPoints: case FxTamePoints: case FxRidePoints:
    case FxSneak: case FxAbPoints: return UPoints;
    case FxRumors: case FxAbExtra: return UCount;
    case FxCrawl: case FxAbUnlock: case FxNone: return UNone;
    default: return UPct;
    }
}
inline std::wstring number(float v, int decimals)
{
    wchar_t text[32];
    if (decimals <= 0 || std::fabs(v - std::round(v)) < 0.05f) swprintf(text, 32, L"%d", int(std::lround(v)));
    else swprintf(text, 32, L"%.1f", double(v));
    return text;
}
inline std::wstring amount(Fx e, float v)
{
    v = std::fabs(v);
    switch (unit(e)) {
    case UPct: return number(v * 100.f, 1) + L"%";
    case UFineP: return number(v * 100.f, 1) + L"%";
    case USec: return number(v, 1) + L" s";
    case UBlocks: return number(v, 0) + (std::lround(v) == 1 ? L" block" : L" blocks");
    case UZones: return number(v, 0) + (std::lround(v) == 1 ? L" zone" : L" zones");
    case UMs: return v >= 1000.f ? number(v / 1000.f, 1) + L" s" : number(v, 0) + L" ms";
    case UPoints: case UCount: return number(v, 0);
    default: return L"";
    }
}
// The node's text at a rank (its totals in place of %1 and %2).
inline std::wstring describe(const Node &n, int rank)
{
    const bool technique = n.e1 == FxAbUnlock && isTechnique(n.ability);
    const float scale = strength(n, rank);
    const float a = n.v1 * scale, b = n.v2 * (technique ? (std::max)(0.f, scale - 1.f) : scale);
    std::wstring out, src = n.text ? n.text : L"";
    for (size_t i = 0; i < src.size(); ++i) {
        if (src[i] == L'%' && i + 1 < src.size() && (src[i + 1] == L'1' || src[i + 1] == L'2')) {
            out += src[i + 1] == L'1' ? amount(n.e1, a) : amount(n.e2, b);
            ++i;
        } else out += src[i];
    }
    if (rank > 1) {
        if (trainsRecovery(n)) out += L" Recovery bonus: " + amount(FxAbCooldown, training(rank)) + L".";
        else if (n.e1 == FxAbUnlock) out += L" Power bonus: " + amount(FxAbDamage, .2f * (scale - 1.f)) + L".";
        else if (n.e1 == FxCrawl) out += L" Sneak skill +" + amount(FxSneak, 25.f * training(rank)) + L".";
    }
    return out;
}
inline const wchar_t *kindName(int kind)
{
    switch (kind) {
    case KindActive: return L"ABILITY";
    case KindUpgrade: return L"UPGRADE";
    case KindKeystone: return L"KEYSTONE";
    case KindUltimateLabel: return L"ULTIMATE";
    default: return L"PASSIVE";
    }
}
inline const wchar_t *blockText(Lock b)
{
    switch (b) {
    case NoPoints: return L"No skill points left";
    case NeedsLevel: return L"Needs a higher level";
    case NeedsTier: return L"Needs more points in this tree";
    case NeedsParent: return L"Needs the skill above it";
    case OtherSpec: return L"Another specialization's tree";
    case OtherClass: return L"Another class";
    default: return L"";
    }
}
// The shape of a technique in words (the tooltip's second line).
inline std::wstring shapeText(const Technique &t)
{
    std::wstring s;
    switch (t.shape) {
    case ShRing: s = L"Around you, " + number(t.range, 0) + L" blocks"; break;
    case ShCone: s = L"Cone ahead, " + number(t.range, 0) + L" blocks"; break;
    case ShLine: s = (t.flags & TkLeap) ? L"Dash, " + number(t.range, 0) + L" blocks" : L"Line ahead, " + number(t.range, 0) + L" blocks"; break;
    case ShPoint: s = L"Spot ahead, " + number(t.width, 0) + L"-block area"; break;
    case ShChain: s = t.width >= 1.f ? L"Chains to " + number(t.width, 0) + L" more foes" : L"The foe nearest your aim"; break;
    default: s = L"On yourself"; break;
    }
    if (t.pulses > 1) s += L", " + number(float(t.pulses), 0) + L" beats";
    if (t.delayMs >= 300) s += L", after " + number(float(t.delayMs) / 1000.f, 1) + L" s";
    return s;
}

// ---- techniques: numbers for their owner ---------------------------------------------------------
inline int techniqueIndex(int ability) { return isTechnique(ability) ? ability - TechniqueFirst : -1; }
// 2.2.222: an ultimate (or one of its phases), by technique index, by ability id and by node.
inline bool ultimate(int index) { return index >= 0 && index < TechniqueTotal && (technique(index).flags & TkUltimate) != 0; }
inline bool ultimateAbility(int ability) { return ultimate(techniqueIndex(ability)); }
inline bool ultimateNode(const Node &n) { return n.e1 == FxAbUnlock && ultimateAbility(n.ability); }
inline float techMod(const Creature &c, int index, AbilityChannel ch)
{
    const Book *b = bookOf(c);
    return b && index >= 0 && index < TechniqueCapacity ? b->tech[ch][index] : 0.f;
}
inline float techniquePower(const Creature &c, int index)
{
    return (std::max)(.2f, 1.f + techMod(c, index, AbDamage) + fx(c, FxAbilityPower));
}
inline int techniqueCooldown(const Creature &c, int ability)
{
    const int i = techniqueIndex(ability);
    if (i < 0 || i >= TechniqueTotal) return 0;
    const float less = fx(c, FxCooldown) + techMod(c, i, AbCooldown);
    // 2.2.222: an ultimate's long recovery gives way to at most a quarter.
    return int(float(technique(i).cooldownMs) * (1.f - std::clamp(less, 0.f, ultimate(i) ? .25f : .6f)));
}
inline float techniqueMana(const Creature &c, int ability)
{
    const int i = techniqueIndex(ability);
    if (i < 0 || i >= TechniqueTotal) return 0.f;
    const float less = fx(c, FxManaCost) + techMod(c, i, AbMana);
    // 2.2.222: an ultimate always takes most of the bar (never more than the whole of it).
    if (ultimate(i)) return (std::min)(1.f, technique(i).mana * (1.f - std::clamp(less, -.15f, .15f)));
    return technique(i).mana * (1.f - std::clamp(less, -1.f, .7f));
}
inline int boonMs(const Creature &c, int index)
{
    return int(float(technique(index).boonMs) * (1.f + techMod(c, index, AbDuration)));
}
// A running technique's boon adds to the cache (SkillTreeView.inl tick).
inline void addBoons(Book &b, int ms)
{
    for (int i = 0; i < FxCount; ++i) b.fx[i] = b.base[i];
    for (auto &boon : b.boons) {
        if (boon.technique < 0 || boon.ms <= 0) continue;
        boon.ms -= ms;
        if (boon.ms <= 0) { boon.technique = -1; continue; }
        const Technique &t = technique(boon.technique);
        if (t.b1 != FxNone && t.b1 < FxCount) b.fx[t.b1] += t.v1 * (t.v1 > 0.f ? boon.scale : 1.f);
        if (t.b2 != FxNone && t.b2 < FxCount) b.fx[t.b2] += t.v2 * (t.v2 > 0.f ? boon.scale : 1.f);
    }
}

} // namespace skill_tree
} // namespace cube
