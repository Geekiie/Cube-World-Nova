#pragma once
// 2.2.18 skill trees (the player on 2.2.17: "please make a super expanded upon skill tree like a real rpg.
// Currently it's just dog shit. There's only a couple abilities and stuff. I want you to have a huge
// massive skill tree for every single class. Having stuff for both your class specifics, but also just
// regular character skill tree stuff"; "sneaking ... acquired from the skill tree ... just for rogues").
//
// This header is the character's saved skill book (Creature::PlayerData::skills) and the per-frame
// effect cache every hook reads. It has no catalog: SkillTree.h holds the trees, the rules and the
// refresh that fills the cache; SkillTreeFx.h the one-line reader for hot paths.
//
// Alpha kept eleven skill levels (SkillIds.h, two points a level and one per four mana cubes) in
// EntityData::skillLevels, networked and saved. They still exist and are now derived from the book
// (skill_tree::syncLegacy), so every Alpha rule that reads them keeps working on every peer.
#include <array>

namespace cube {
namespace skill_tree {

// The effect channels. Each node adds per rank to one or two of them; a technique's boon adds to them
// for a while. Values are fractions for percentages (0.06 = 6 %), milliseconds, blocks or points.
enum Fx : unsigned char {
    FxNone = 0,
    // Survival
    FxMaxHp,         // more maximum health (multipliers.hp)
    FxArmor,         // more armour (multipliers.armor)
    FxResist,        // more resistance (multipliers.resistance)
    FxRegen,         // health a second out of combat, share of the maximum
    FxRegenDelay,    // seconds sooner that regeneration begins (base 6 s)
    FxFallHeight,    // blocks fallen before a fall hurts (base 20)
    FxFallDamage,    // less fall damage
    FxPotion,        // more from drinks (health, mana, stamina)
    FxFood,          // more health from food
    FxSleep,         // faster healing asleep
    FxDamageTaken,   // less damage taken
    FxLowGuard,      // less damage taken below 35 % health
    FxStunResist,    // shorter stuns
    FxLastStand,     // a killing blow leaves this share of health instead (once every 180 s)
    FxEvasion,       // chance to shrug a blow off entirely
    // Movement
    FxRunSpeed, FxSwimSpeed, FxClimbCost, FxGlideSpeed, FxGlideCost, FxStaminaRegen, FxDashCost, FxRollCost,
    FxRideSpeed, FxRideStamina, FxBoatSpeed,
    // Alpha's skill points (SkillIds.h) that the movement and pet skills feed
    FxClimbPoints, FxGlidePoints, FxSwimPoints, FxBoatPoints, FxTamePoints, FxRidePoints,
    // Crafting and gathering
    FxOreYield,      // chance of one more piece from an ore voxel
    FxMineSpeed,     // each pick strike bites deeper
    FxForage,        // chance of one more from a picked plant or mineral
    FxCraftExtra,    // chance a craft makes one more
    FxSmithDiscount, // smiths' fees
    FxFishWindow,    // milliseconds longer to strike a bite
    // Trade and social
    FxBuyDiscount, FxSellBonus, FxGuildFavor, FxRespecDiscount,
    FxRumors,        // more leads one teller shares a day
    // Exploration
    FxMapRadius,     // zones charted around the traveler
    FxLampRadius,    // a carried lamp's reach
    FxTreasureSense, // blocks within which a closed chest is felt
    FxXp,            // more experience from kills
    FxDiscoverXp,    // share of a level's experience for each newly charted zone
    // Combat
    FxParryWindow,   // milliseconds
    FxParryStamina,  // a landed parry restores more breath (and a little mana)
    FxCritChance,    // chance points
    FxCritDamage, FxAttackSpeed, FxDamage, FxMelee, FxRanged, FxSpell, FxBossDamage, FxManaCost, FxCooldown,
    FxLifeSteal, FxBlock, FxExecute, FxBackstab, FxFarShot, FxRage, FxBurn, FxHealPower, FxGuardDR,
    FxManaOnHit, FxKillHeal, FxFirstStrike,
    // Weapon families (more damage while wielding)
    FxOneHanded, FxTwoHanded, FxShield, FxDual, FxDagger, FxFist, FxLongsword, FxBow, FxCrossbow, FxBoomerang,
    FxStaff, FxWand, FxBracelet,
    // Rogue
    FxSneak,         // the sneak key works; its value feeds Alpha's Sneak skill points
    FxCrawl,         // the crawl works
    FxSneakSpeed,    // faster while sneaking
    // 2.2.19 keystones that change how abilities play (not flat damage)
    FxKillRefresh,   // milliseconds taken off every ability's recovery for each enemy you fell
    FxParryRefresh,  // milliseconds taken off every ability's recovery for each landed parry
    FxCastWard,      // each ability cast wraps you in a ward worth this share of your health
    FxCastHeal,      // each ability cast heals this share of your health
    FxEcho,          // chance that an ability's strike goes off a second time
    FxAbilityPower,  // abilities (not weapon blows) strike harder
    FxCount,
    // Per-ability channels (node.ability names the ability or technique), cached in Book::ab / tech
    FxAbUnlock = 200, FxAbPoints, FxAbDamage, FxAbCooldown, FxAbMana, FxAbDuration,
    // 2.2.19 technique modifiers (upgrades that change what an ability does)
    FxAbRadius,      // a larger area or a longer reach (share)
    FxAbExtra,       // more pulses of a field, more jumps of a chain
    FxAbSlow,        // milliseconds of slow on every foe it strikes
    FxAbStun,        // stun chance on every foe it strikes
    FxAbBurn,        // chance to set struck foes burning (or poisoned)
    FxAbDrain,       // share of its damage that heals you
    FxAbHeal,        // share of health healed (on cast, or for each pulse of a mending field)
    FxAbKnock,       // more knockback (negative: pulls)
    FxAbWard         // a ward worth this share of your health when it is cast
};
enum AbilityChannel { AbPoints, AbDamage, AbCooldown, AbMana, AbDuration, AbRadius, AbExtra, AbSlow, AbStun, AbBurn, AbDrain,
                      AbHeal, AbKnock, AbWard, AbChannels };

// 2.2.19 (the player: "I want the other skill points in the skill tree to improve based on what you do, not just
// from levels"): the six general trees earn their points by practice (Book::xp), the class trees by level.
enum Practice { PracticeSurvival, PracticeMovement, PracticeCraft, PracticeTrade, PracticeExplore, PracticeCombat, PracticeCount };

constexpr int NodeCapacity = 1024;       // node ids 1..1023 (saved by id; 2.2.19 class trees use 600..899)
constexpr int SlotCount = 4;             // ability keys 1-4
constexpr int TechniqueFirst = 3000;     // technique ids on the hotbar (never in currentAbility)
constexpr int TechniqueCapacity = 200;   // 3000..3199
constexpr int FieldCount = 10;           // 2.2.19: delayed and pulsing ability strikes in flight
constexpr int CastCount = 16;            // 2.2.19: recent casts and pulses for the client's visuals
constexpr int LedgerSize = 96;           // recent purchases (an item bought here never sells back for more)
constexpr int BoonCount = 6;
constexpr unsigned BookTag = 0x3154534e; // NST1

struct Bought {
    unsigned hash = 0;
    int paid = 0;
};
struct Boon {
    short technique = -1;
    int ms = 0;
    float scale = 1.f;
};
// 2.2.19: an ability strike that goes off later or again (a meteor's fall, a field's pulses). Positions are
// Fixed raw values (1/65536 block).
struct Field {
    short technique = -1;
    int waitMs = 0;           // until the next pulse
    int pulsesLeft = 0;
    long long x = 0, y = 0, z = 0;
    float ax = 0.f, ay = 1.f; // the aim on the ground plane
    float power = 1.f;
    bool follow = false;      // centred on the caster as it moves
    bool echo = false;        // a keystone's repeat (it does not echo again)
    bool windup = false;      // 2.2.222: an ultimate not yet struck (a stun on the caster breaks it)
};
// 2.2.19: what the client draws for a cast or a pulse (SkillTreeView.inl spawns its particles once).
struct Cast {
    unsigned serial = 0;
    short technique = -1;
    bool pulse = false;
    long long ox = 0, oy = 0, oz = 0; // the caster
    long long tx = 0, ty = 0, tz = 0; // where it lands (the area's centre)
    float ax = 0.f, ay = 1.f, reach = 0.f, width = 0.f;
};

struct Book {
    // ---- saved (Serializer.cpp, NST1 trailer) ----
    std::array<unsigned char, NodeCapacity> ranks{};
    std::array<unsigned short, SlotCount> slots{}; // node ids on keys 1-4 (0: filled automatically)
    std::array<unsigned short, SlotCount> reserveSlots{};
    bool reservePrepared = false, secondSet = false;
    int bossPoints = 0, missionPoints = 0, keeperPoints = 0;
    int respecs = 0;
    bool present = false; // a book was read or begun (false: an older character, every point returned)
    bool notice = false;  // the "your points were returned" note not yet read
    std::array<Bought, LedgerSize> bought{};
    int boughtNext = 0;
    float xp[PracticeCount] = {}; // 2.2.19 (trailer version 2): practice in each general tree
    // ---- runtime (never saved) ----
    int readVersion = 0;      // the trailer's version as read (1: a 2.2.18 book, migrated by afterLoad)
    int droppedRanks = 0;     // ranks of nodes that no longer exist, dropped as the book was read
    int pointsSeen[PracticeCount] = {-1, -1, -1, -1, -1, -1}; // general points last told (a rise is announced)
    std::array<Field, FieldCount> fields{};
    std::array<Cast, CastCount> casts{};
    unsigned castSerial = 0;
    int poseAnimation = 0, poseMs = 0, poseLength = 0; // the caster's pose while a technique goes off
    int combatMs = 600000;    // since the last blow given or taken (dodges count in a fight)
    long long lastX = 0, lastY = 0, lastZ = 0;
    bool placed = false;      // lastX.. hold a real position
    int lastTalkId = 0, lastTalkAt = 0;
    int lastAbility = 0;      // the ability running last frame (eating and drinking count once each)
    int restMs = 0;           // resting (sitting or asleep) practice carry
    // 2.2.20: each general tree's recent practice (a minute's decay) and when it was last counted (steady-clock
    // seconds): practice beyond SkillTreeFx.h pace::SoftPerMinute a minute is damped (SkillTreeFx.h practice).
    double paceRecent[PracticeCount] = {};
    double paceAt[PracticeCount] = {};
    unsigned revision = 1, cachedRevision = 0;
    int cachedClass = -1, cachedSpec = -1;
    float base[FxCount] = {}; // from the nodes
    float fx[FxCount] = {};   // base plus running boons (what every hook reads)
    float ab[AbChannels][256] = {};                // by Alpha ability id
    float tech[AbChannels][TechniqueCapacity] = {}; // by technique index
    std::array<unsigned char, 256> knowsAbility{};
    std::array<unsigned char, TechniqueCapacity> knowsTechnique{};
    std::array<Boon, BoonCount> boons{};
    int quietMs = 0;          // since the last damage taken (regeneration waits for it)
    float lastHp = -1.f;
    int lastStandReadyAt = 0; // world clock
    int senseMs = 0, chartMs = 0, chartCount = -1;
    int lastDashAt = 0, lastRollTime = 0, lastParriedAt = 0;
    float lastStamina = 0.f;
    bool primed = false;      // the tick has seen one frame (the clocks above hold real values)
    int lastWorldSeed = 0;
    void touch() { ++revision; }
};

} // namespace skill_tree
} // namespace cube
