// Creature represents a world creature, including the player. It stores network entity state,
// Appearance, inventory, pathfinding and animation state. Unidentified state remains opaque.
#pragma once
#include <winsock2.h>
#include "cube/LivingLegacy.h"
#ifndef CUBE_SERVER
#include "cube/CrowFlightPose.h"
#include "cube/BodyVoxelPose.h"
#endif
#include "cube/SkillIds.h"
#include "cube/SkillTreeBook.h"
#include "cube/CombatBehavior.h"
#include "cube/Petrify.h"
#include "cube/WollayFishing.h"
#include "cube/WollayJourney.h"
#include "cube/RestraintMotion.h"
#include "cube/PartyStrikes.h"
#include "cube/WollayAtlas.h"
#include "cube/PersonalSales.h"
#include "cube/CombatMovesState.h"
#include "cube/CombatComboState.h"
#include "cube/FoeMind.h"
#include "cube/LifewayRecord.h"
#include "cube/CrownPassage.h"
#include <array>
#include <memory>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "plasma/Vector.h"
#include "plasma/Matrix.h"
#include "cube/Fixed.h"
#include "cube/Equipment.h"
#include "cube/Inventory.h"
#include "cube/Interaction.h"
#include "cube/Zone.h"

namespace cube {

enum {
    DefaultHealthMultiplier = 100,
    StunRecoveryDelayMs = 3000
};
// A roll (EntityData::rollTime, counted down by the world update) lasts 600 ms: the player's and
// the AI's dodges, the player's shuriken retreat and a ninja's attack rolls.
enum {
    RollDurationMs = 600
};

namespace country_walk { struct Visit; }
class CubeShader;
class Sprite;
class SpriteManager;
class Behavior;
class World;
struct ServerUpdates;

class Creature {
public:
    struct Appearance {
        // Default humanoid rest pose: part positions are model-space x/y/z offsets; scales preserve the
        // authored proportions.
        Appearance()
            : unsetPair(0, 0),
              hairColor(255, 255, 255),
              appearanceFlags(0),
              size(1.0f, 1.0f, 1.0f),
              headModel(-1),
              hairModel(-1),
              handsModel(-1),
              feetModel(-1),
              chestModel(-1),
              tailModel(-1),
              shoulderModel(-1),
              wingsModel(-1),
              headScale(1.01f),
              chestScale(1.0f),
              handsScale(1.0f),
              feetScale(0.98f),
              shoulderModelScale(1.0f),
              weaponScale(0.95f),
              tailScale(0.8f),
              shoulderArmorScale(1.0f),
              wingScale(1.0f),
              chestRotation(0),
              handsRotation(0, 0, 0),
              feetRotation(0),
              wingsRotation(0),
              tailRotation(0),
              chestPosition(0, 0, -5),
              headPosition(0, 0.5f, 5),
              handsPosition(6, 0, 0),
              feetPosition(3, 1, -10.5f),
              tailPosition(0, -8, 2),
              wingsPosition(0, 0, 0)
        {}

        // Member by member; the entity-data writer's changed test.
        bool operator!=(const Appearance &other) const
        {
            return unsetPair != other.unsetPair || hairColor != other.hairColor ||
                   appearanceFlags != other.appearanceFlags || size != other.size || headModel != other.headModel ||
                   hairModel != other.hairModel || handsModel != other.handsModel || feetModel != other.feetModel ||
                   chestModel != other.chestModel || tailModel != other.tailModel ||
                   shoulderModel != other.shoulderModel || wingsModel != other.wingsModel ||
                   headScale != other.headScale || chestScale != other.chestScale || handsScale != other.handsScale ||
                   feetScale != other.feetScale || shoulderModelScale != other.shoulderModelScale ||
                   weaponScale != other.weaponScale || tailScale != other.tailScale ||
                   shoulderArmorScale != other.shoulderArmorScale || wingScale != other.wingScale ||
                   chestRotation != other.chestRotation || handsRotation != other.handsRotation ||
                   feetRotation != other.feetRotation || wingsRotation != other.wingsRotation ||
                   tailRotation != other.tailRotation || chestPosition != other.chestPosition ||
                   headPosition != other.headPosition || handsPosition != other.handsPosition ||
                   feetPosition != other.feetPosition || wingsPosition != other.wingsPosition ||
                   tailPosition != other.tailPosition;
        }

        plasma::Vector<2, unsigned char> unsetPair;
        plasma::Vector<3, unsigned char> hairColor;
        unsigned short appearanceFlags;
        plasma::Vector<3, float> size;
        short headModel;
        short hairModel;
        short handsModel;
        short feetModel;
        short chestModel;
        short tailModel;
        short shoulderModel;
        short wingsModel;
        float headScale;
        float chestScale;
        float handsScale;
        float feetScale;
        float shoulderModelScale;
        float weaponScale;
        float tailScale;
        float shoulderArmorScale;
        float wingScale;
        float chestRotation;
        plasma::Vector<3, float> handsRotation;
        float feetRotation;
        float wingsRotation;
        float tailRotation;
        plasma::Vector<3, float> chestPosition;
        plasma::Vector<3, float> headPosition;
        plasma::Vector<3, float> handsPosition;
        plasma::Vector<3, float> feetPosition;
        plasma::Vector<3, float> tailPosition;
        plasma::Vector<3, float> wingsPosition;
    };

    // Sixteen one-bit toggles (2 bytes),. The behaviours clear CreatureToggleFastMovement.
    struct BinaryToggles {
        // Bit 0: climbing a wall.
        unsigned short climbing : 1;
        unsigned short active : 1;
        unsigned short faceAim : 1;
        unsigned short readingChronicle : 1; // Deliberately held field book, replicated with the owner.
        // Bit 4: hang gliding.
        unsigned short gliding : 1;
        unsigned short combatSideOverride : 1;
        unsigned short fastMovement : 1;

        unsigned short dodge : 1;
        unsigned short missionComplete : 1;
        // Bit 9: the lamp; key F flips it and a lit lamp within ten blocks reveals a stealthy creature.
        unsigned short lampOn : 1;
        // Bit 10: sneaking: the stealth factor grows with skill 99.
        unsigned short sneaking : 1;
        unsigned short moored : 1; // The deployed boat has its stone anchor down.
        unsigned short beltGlass : 4; // Two cosmetic 2-bit bottles in the existing wire word.
    };

    // These scalars travel as a single entity field; each getter multiplies by the corresponding
    // scalar.
    struct StatMultipliers {
        StatMultipliers()
            : hp(DefaultHealthMultiplier),
              attackSpeed(1),
              damage(1),
              armor(1),
              resistance(1)
        {}
        bool operator!=(const StatMultipliers &other) const
        {
            return hp != other.hp || attackSpeed != other.attackSpeed || damage != other.damage ||
                   armor != other.armor || resistance != other.resistance;
        }
        float hp;
        float attackSpeed; // scales tempo in attack timing
        float damage;      // scales base damage and block power
        float armor;
        float resistance;
    };

    // Network entity state, including position, appearance, equipment and combat state. Unidentified
    // state remains opaque.
    struct EntityData {
        EntityData();
        void resetMotion();
        void reset();
        // Sets or clears the supplied mask in binaryToggles.
        void setToggles(unsigned short mask, bool value)
        {
            unsigned short &toggles = *reinterpret_cast<unsigned short *>(&binaryToggles);
            if (value)
                toggles |= mask;
            else
                toggles &= ~mask;
        }

        plasma::Vector<3, Fixed> position;
        plasma::Vector<3, float> rotation;
        plasma::Vector<3, float> velocity;
        plasma::Vector<3, float> acceleration;
        plasma::Vector<3, float> retreat;
        float headRotation;
        unsigned int flags;
        unsigned char hostilityType;
        int race;
        unsigned char currentAbility;
        int timeSinceAbility; // integer milliseconds
        int hitCombo;
        int timeSinceHit; // integer milliseconds
        Appearance appearance;
        BinaryToggles binaryToggles;
        int rollTime;
        int stunTime; // Initially negative 3000.
        // Four synchronized integer values, copied separately.
        int actionLockTime; // milliseconds the creature cannot act (a hit's actionLockTime; animation 56)
        int slowedTime;     // remaining slow effect, milliseconds
        int sprintTime;     // Remaining speed boost in milliseconds.
        // Negative while recovering, rising towards zero; drinking adds to it. The model wears sign 2550
        // while it is negative.
        float revivalPenalty;
        unsigned char classType;
        unsigned char specialization;
        float charge;
        plasma::Vector<3, float> finalHandsRotation;
        plasma::Vector<3, float> initialHandsRotation;
        plasma::Vector<3, float> attackRotation;
        float hp;
        float mp;
        // Blocking costs damage divided by blockPower and adds the result to mana and charge, with a
        // minimum of negative one.
        float blockPower;
        StatMultipliers multipliers;
        unsigned char interactionState;
        unsigned char
            buildingModel; // synchronized byte: the building mode's model (World::update's InteractionBuild places it; render
                           // previews it)
        int level;         // 1 initially
        int xp;
        long long ownerId;
        long long focusId;
        unsigned char rarity; // Rarity zero to four scales health, loot quality and experience.
        // Replicates the fight's high-water mark in the former unused19c wire slot.
        int extraAttackers;
        plasma::Vector<3, int>
            spawnSlot; // synchronized; the zone (x, y) and index of the spawn the creature came from, (-1, -1, 0) for
                       // none
        plasma::Vector<3, Fixed> origin; // left unset
        unsigned char
            speechExpression; // synchronized byte: the Speech::Expression of the creature's quest talk (GameController::talkTo)
        plasma::Vector<3, int> questZone; // synchronized; the zone its quest talk is about (x, y), (-1, -1, 0) for none
        Item actionItem;
        Equipment equipment;
        int skillLevels[SkillCount];
        int manaCubeCount; // pickups increment it; each four grant a skill point
        char name[16];
    };

    // List node size 0x20 : two links and 0x18 data. World decrements the integer lifetime and uses
    // strength as a float.
    struct Buff {
        Buff()
            : type(0),
              strength(0),
              timeRemaining(0),
              sourceId(0)
        {}
        unsigned char type;
        // Use two former alignment bytes. A recast or an absorption update
        // replaces this along with the shield, including on remote players.
        unsigned short visualId=0;
        float
            strength; // a multiplier, a shield's remaining absorption (type 6), damage per tick or tameness; member too
        int timeRemaining; // milliseconds
        long long sourceId;
    };

    // Extent from Creature's next member, -. The pose Constructor is in another file.
    class AnimationState {
    public:
        AnimationState(Creature *creature);
        // Poses and draws the model using the view, projection, sprites, color, origin, hidden-part mask
        // and mount. A zero time step draws an after-image.
        void addSprites(CubeShader *shader, const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                        SpriteManager *spriteManager, int milliseconds, const plasma::Vector<4, float> &color,
                        const Fixed &originX, const Fixed &originY, int hiddenParts, Creature *mount);
        Creature *m_creature;
        int m_animationTime; // integer milliseconds
        float m_bookOpening=0.f;
        int m_foeSkin=-1;
        int m_skillPoseLength=0; // patch 730: a skill ability's pose drawn this frame (its length, ms), else 0
   // patch 712: the accent (0..9) a dungeon beast's hide is repainted in (FoeSkin.h), -1 none
        int m_animation;
        plasma::Vector<3, float> m_leftHandOffset;
        plasma::Vector<3, float> m_rightHandOffset;
        plasma::Vector<3, float> m_leftHandRotation;
        plasma::Vector<3, float> m_rightHandRotation;
        // Six unused words initialized to zero.
        int unused03c;
        int unused040;
        int unused044;
        int unused048;
        int unused04c;
        int unused050;
        plasma::Vector<3, float> m_bodyRotation;
        plasma::Vector<3, float> m_creatureRotation;
        plasma::Vector<3, float> m_bodyOffset;
        plasma::Vector<3, float> m_headOffset;
        plasma::Vector<3, float> m_headRotation;
        plasma::Vector<3, float> m_tailRotation;
        plasma::Vector<3, float> m_handsTurn;
        float m_bodyTurn;
        plasma::Vector<3, float> m_creatureOffset;
        float
            m_glideLift; // the lift the creature's turn pivots about (half its height while gliding), blended by addSprites
        Sprite *m_headSprite;
        Sprite *m_hairSprite = nullptr;
        Sprite *m_chestSprite;
        Sprite *m_shouldersSprite;
        Sprite *m_handsSprite;
        Sprite *m_wingsSprite;
        Sprite *m_tailSprite;
        Sprite *m_feetSprite;
        Sprite *m_rightWeaponSprite;
        Sprite *m_leftWeaponSprite; // left unset by constructor
        Sprite *m_shoulderArmorSprite;
        Sprite *m_neckSprite;
        // Part matrices are applied immediately before their corresponding sprites are drawn.
        plasma::Matrix<float> m_bodyMatrix;
        plasma::Matrix<float> m_handsMatrix;
        plasma::Matrix<float> m_chestMatrix;
        plasma::Matrix<float> m_headMatrix;
        plasma::Matrix<float> m_hairMatrix;
        plasma::Matrix<float> m_leftShoulderMatrix;
        plasma::Matrix<float> m_rightShoulderMatrix;
        plasma::Matrix<float> m_rightWeaponMatrix;
        plasma::Matrix<float> m_leftWeaponMatrix;
        plasma::Matrix<float> m_leftHandMatrix;
        plasma::Matrix<float> m_rightHandMatrix;
        plasma::Matrix<float> m_shoulderArmorMatrix;
        plasma::Matrix<float> m_neckMatrix;
        plasma::Matrix<float> m_leftWingMatrix;
        plasma::Matrix<float> m_rightWingMatrix;
        plasma::Matrix<float> m_leftFootMatrix;
        plasma::Matrix<float> m_rightFootMatrix;
        plasma::Matrix<float> m_tailMatrix;
        // Four strips of sixteen points forming weapon trails.
        plasma::Vector<3, float> m_trails[4][16];
        plasma::Vector<3, float> m_blendedFacing;
        bool m_hasSpriteUpdate;
        Fixed m_originX;
        Fixed m_originY;
#ifndef CUBE_SERVER
        BodyVoxelPose m_bodyVoxels;
        CrowFlightPose m_crowFlight;
        plasma::Vector<3,Fixed> m_lastFishPosition{0,0,0};
        unsigned long long m_lastFishStroke=0;
        float m_fishSpeed=0,m_fishPitch=0,m_fishTurn=0,m_fishYaw=0,m_fishPhase=0;
        // 2.2.18: where the last combo strike drawn left the striking hand (ComboPoses.inl: its direction
        // from the shoulder in degrees, its reach), so the next strike's windup starts from that pose.
        struct NovaSwing {
            int move = -1;          // the combo move drawn last
            int time = 0;           // its clock last frame
            int sinceMs = 1000000;  // since the hand point was last written
            float az = -30.f, el = -25.f, reach = 6.f;      // the hand point now
            float fromAz = -30.f, fromEl = -25.f, fromReach = 6.f; // where this move's windup began
            plasma::Vector<3, float> blade{0.f, 1.f, 0.f}, edge{0.f, 0.f, 1.f};         // the blade and its edge now
            plasma::Vector<3, float> fromBlade{0.f, 1.f, 0.f}, fromEdge{0.f, 0.f, 1.f}; // ... at the windup's start
            // Patch 723 (the player: "the current one's animations jitter around between attacks because they don't
            // link right"): the step the last strike left the figure in (its shift in blocks, its stride,
            // + the left foot ahead, and its wide stance), and where this move's windup found them; and the
            // hands of an air cut, which the next air cut starts from.
            float shiftX = 0.f, shiftY = 0.f, stride = 0.f, wide = 0.f;
            float fromShiftX = 0.f, fromShiftY = 0.f, fromStride = 0.f, fromWide = 0.f;
            int airMove = -1, airTime = 0, airSinceMs = 1000000;
            float airShare = 0.f;
            plasma::Vector<3, float> airAt{0.f, 0.f, 0.f}, airTurn{0.f, 0.f, 0.f};
            plasma::Vector<3, float> airFromAt{0.f, 0.f, 0.f}, airFromTurn{0.f, 0.f, 0.f};
            // Patch 729: the body the last strike left the figure in (twist, turn, roll, pitch, the torso's
            // pitch, crouch, rise, the head's yaw and pitch) and where this move's windup found it.
            float body[9]{}, fromBody[9]{};
        };
        NovaSwing m_novaSwing;
#endif
    };

    // A discovered path-search block (0x18 bytes, the map's value). The start is exceptional: {1,
    // heuristic, heuristic, start}.
    struct PathNode {
        PathNode() {}

        PathNode(int movementCost, int heuristic, int totalCost, const plasma::Vector<3, int> &parent)
            : movementCost(movementCost),
              heuristic(heuristic),
              totalCost(totalCost),
              parent(parent)
        {}

        int movementCost;              // accumulated movement cost
        int heuristic;                 // estimated remaining distance
        int totalCost;                 // movementCost + heuristic, except at the start
        plasma::Vector<3, int> parent; // the block it was reached from
    };

    // One entry of a creature's daily schedule : from its time of day on, the creature keeps to its
    // place. SpawnLocationBehavior::Update selects by World::m_time and sends the creature along a path
    // to the selected position.
    struct ScheduleEntry {
        plasma::Vector<3, Fixed> position; // the place, a world position
        int time;                          // compared with World::m_time
    };

    // The first 0x14 saved bytes of the player's character style.
    struct CharacterStyle {
        CharacterStyle()
            : race(0),
              gender(0),
              face(0),
              haircut(0),
              hairColor(255, 255, 255)
        {}

        int race;
        unsigned char gender;
        int face;
        int haircut;
        plasma::Vector<3, unsigned char> hairColor;
    };

    // Player state, including saved world positions keyed by seed and name.
    struct PlayerData : CharacterStyle {
        typedef std::map<std::pair<int, std::string>, plasma::Vector<3, Fixed>> WorldPositions;
        PlayerData() {}

        std::list<Item> knownFormulas; // known formulas
        WorldPositions worldPositions; // Saved world positions.
        shopping::PersonalSales recentSales;
        std::set<WorldPositions::key_type> repairedLegacyArrivals;
        wollay::Atlas atlas;
        std::set<std::pair<int,int>> exploredLands; // world seed and unique climate cell
        int surveySeed=0, surveyLand=-1, surveyX=0, surveyY=0;
        int explorationCap() const { return 6+4*int(exploredLands.size()); }
        // The last world seed and name, stored as a pair with an initially zero seed.
        std::pair<int, std::string> lastWorld;
        Item quickChoice; // The traveler’s preferred consumable, even when the last stack runs out.
        angling::PersonalBests bestFish{};
        int surveyPreviousX=0,surveyPreviousY=0; // only this continuous walk, outside saved fields
        skill_tree::Book skills; // 2.2.18: the skill trees (SkillTreeBook.h; saved as the NST1 trailer)
        lifeway::Record lifeways; // 2.2.39: oath, epithet and songs (Lifeways.h; saved as the LWY1 trailer)
        // Patch 752: gear a traveler saved under the power bands could already wear stays wearable. The top
        // level of the band they stood in when first loaded by a level-rule game (saved as the GLV1 trailer);
        // 0 for a traveler made since.
        int provenGearLevel=0;
    };

    Creature(const long long &id);
    virtual ~Creature();

    // The most hit points the creature can have. maxHP, which sorts between maxCombo and maxStunTime
    // here too.
    float maxHP();
    // Clears the creature's state for a new player : entity data, interactions, inventory, path,
    // timers. Like Creature::reset, this clears entity state and owned containers; onSelectCharacter
    // uses it for a new character.
    void reset();

    // Stat helpers in CreatureStats.cpp
    bool canBeDamaged();
    bool canEquipItem(const Item &item);
    bool canTakeItem(const Item &item,int copies=1);
    bool canStowStack(const ItemStack &incoming, int copies = 1) const;
    bool canUseFormula(const Item &item);
    // Whether the player data's known formulas hold an equal item (false without player data).
    // KnowsFormula
    bool knowsFormula(const Item &item);
    // The id of the creature with the most aggro (0 if none). The release's maxAggroTarget
    long long maxAggroTarget();
    // Raises the level while the xp reach the level's maximum, taking it off and restoring full hp.
    void applyLevelUps(World *world);
    float armor();
    float resistance();
    // Ends what the creature is doing: motion, action, combat counters, aggro and cooldowns (hp is
    // kept). stopActions; the name sorts between spellPower and strikeTime.
    void stopActions();
    float damageScale(int ability);
    float abilitySkillBonus(int ability, int points);
    float manaCost(int ability, int points);
    int maxCombo();
    int attackDuration();
    bool isBlocking();
    // Attack starters and boss predicate, observed by CombatBehavior::Update. performAttack and
    // performSpecialAttack are
    bool performAttack();
    // Whether the attack in progress allows the right-button skill.
    bool canCancelAbility();
    bool isBoss();
    // A dodge's reward (applyDodgeBonus): for a rogue of specialization 1, mana and a buff, queued for
    // the clients.
    void applyDodgeBonus(ServerUpdates *updates);
    // The weapons the current attack uses (attackWeapons).
    std::list<Item *> attackWeapons();
    // How much damage a block absorbs per unit of blockPower (from the level and the weapons' damage).
    // BlockPower.
    float blockPower();
    // The damage of the creature's weapons and level. attackPower (the same sum over the weapons,
    // scaled by the current ability)
    float attackPower();
    // Walks skill cooldowns without changing them.
    void onHit();
    // Returns false, so cooldowns are never held.
    bool holdsCooldown(int ability);
    // The damage of the creature's spells. spellPower (the weapons' damage summed the same way).
    float spellPower();
    // Position plus an appearance-dependent rotated offset. sightPosition (forward by half the body
    // and up by 0.35 of it for AppearanceFlagHeadAimOrigin); the name sorts between setBuff and
    // SpellPower.
    plasma::Vector<3, Fixed> sightPosition();
    int nextSpecialAttackSkill();
    // Starts the next special attack skill when the current one is over (its hold time left out after
    // a hit), the creature is not rolling and has the mana.
    bool performSpecialAttack();
    int nextAttackSkill();
    int cooldown(int ability, int points = -1);
    float knockback(int ability);
    // Patch 730 (the player: "I used the hamstring ability ... it made my character model completely invisible and it wont appear again"): while a skill ability's pose is drawn (no Alpha ability running), the pose's own
    // windup, strike and hold (three, four and three tenths of it), set by AnimationState::addSprites for
    // the drawing only. Alpha's attack poses divided by these, which are 0 with no ability: NaN, and the
    // figure was never drawn again.
    int m_skillPoseMs = 0;
    int anticipationTime(int ability = -1);
    int strikeTime(int ability = -1);
    int holdTime(int ability = -1);
    float tempo();
    PlayerPursuit m_playerPursuit;
    bool canUseSkill(int ability);
    Buff *findBuff(int type);
    bool hasRandomChance(float chance);
    bool hasTwoHandedWeapon();
    bool isAttackingFromRange();
    bool isCaster();
    // Gliding: binary toggle 4 with a falling velocity, off the ground and neither stunned nor
    // rolling.
    bool isGliding();
    int maxStunTime();
    // The experience the next level needs. maxExperience
    int maxExperience();
    // Peaceful animal races, unless AppearanceFlagTinted, AppearanceFlagSummoned or
    // AppearanceFlagMissionLevel are set; World::areEnemies uses this to exempt peaceful creatures from
    // ordinary hostility.
    bool isPeaceful();
    // Patch 752: the highest gear level this creature may wear or wield: its own level, or for a traveler
    // saved before gear went by level, the highest level the old power bands let them wear.
    int gearLevel() const;
    plasma::Vector<4, float> color();
    float critical();
    float criticalChance();
    bool rollCritical();
    float regeneration();
    float tempoBonus();
    void setBuff(const Buff &buff);

    // Clears both path-search block sets, the found path and overlapping objects before a new search.
    void clearPath()
    {
        m_pathRebuilt=false;
        m_pathNodes.clear();
        m_pendingPathNodes.clear();
        m_path.clear();
        m_nearestPathNode = m_pathNodes.end();
        m_overlappedObjects.clear();
    }

    // Returns the discovered path node at block coordinates (x, y, z), or null.
    PathNode *findPathNode(int x, int y, int z);
    // Whether the block is still pending expansion.
    bool isPathNodePending(int x, int y, int z);
    void setPathNode(int x, int y, int z, const PathNode &node);

    long long m_id;
    EntityData m_entityData;
    std::list<Buff> m_buffs;
    // Initially zero; height remaining to blend when drawing a step up.
    float m_stepOffset;
    float m_hitFlash; // Initially zero; hits set one, support rays 0.3, and hits without an attacker 0.5.
    // Initially zero; the walk-cycle weight grows during movement and fades afterwards.
    float m_walkAmplitude;
    // Zero in constructor; the walk cycle's phase.
    float m_walkPhase;
    float m_stealth; // sneaking builds it, light/movement remove it; detection and criticalChance consume it
    // Session-only rendezvous. The signed recruitment remains in the world ledger.
    bool m_hasRoadCompanion=false;
    long long m_guildQuote=0,m_guildVisitor=0;
    long long m_guildReadingDesk=-1;
    int m_guildReadingLeaf=0,m_guildReadingAt=0;
    int m_guildQuoteAt=0,m_guildInviteDay=-1,m_guildActive=-1,m_guildTimer=0;
    bool m_guildRollSent=false;
    plasma::Vector<3,Fixed> m_lastRescueFoot{};
    bool m_hasRescueFoot=false;
    int m_supperPlace=-1;
    legacy::Seal m_legacySeal{};
    unsigned m_mineralBookRealm=0,m_spiritFolioRealm=0,m_moonwakeRealm=0; // 2.2.222: moonwake pages restored once
    int m_legacyPhase=0, m_legacyMemories=0, m_legacyIndex=-1, m_legacySync=-1, m_legacyConfirm=0;
    int m_legacyConfirmAt=0, m_legacyVigil=0, m_legacyWatchDay=-1, m_legacyGrace=0;
    int m_legacyWatchSample=0;
    bool m_legacyKnown=false;
    long long m_legacyCarrier=0,m_legacyPassenger=0;
    bool m_hasCarryFooting=false;
    plasma::Vector<3,Fixed> m_carryFooting;
    plasma::Vector<3,Fixed> m_legacyAnchor;
    bool m_ecoTracked=false, m_ecoCovered=false;
    int m_combatLayerMs = 0;
    int m_farStepMs = 0;   // Nova: time owed to the content packs' step hook while far from every player
    bool m_combatAboveTravelers = false;
    float m_ecoWet=0.f, m_ecoBootWet=0.f, m_ecoSnow=0.f, m_clothWind=0.f;
    float m_trackDistance=0.f;
    bool m_trackLeft=false, m_trackGrounded=false;
    int m_wildAlarm=0, m_wildScan=0;
    float m_wildEscapeYaw=0.f;
    bool m_wildAsleep=false, m_wildRunning=false;
    int m_escapePlanMs=0,m_foodCalmMs=0;
    plasma::Vector<3,Fixed> m_perchGoal{};
    bool m_perchGoalSet=false;
    float m_fabricWindX=0.f,m_fabricWindY=0.f;
    plasma::Vector<3,Fixed> m_ecoLast;
    int m_travelSongBeat = -1, m_travelSongStart = 0, m_travelMelody = 0, m_travelCalmMs = 0;
    float m_travelHarmony = 1.f; // a joining player's interval over the lead pipe (not saved)
    bool m_travelHasPlayed = false;
    int m_reedGestureMs = 0;
    int m_campDreamReplayIndex=0;
    long long m_finishedCampDreamPartner=0;
    float m_stamina; // Initially one; dodging costs 0.25.
    // riding stamina is saved with the player, drains during riding movement and ends riding at zero.
    // A pet in water refills it.
    float m_ridingStamina; // Initially one.
    // Initially zero; saved and loaded with the player but otherwise unused.
    int unused119c;
    plasma::Vector<3, float> m_wallNormal;  // unset; the wall a climbing creature moves along
    std::set<long long> m_struckCreatures;  // signed creature ids
    std::set<long long> m_dodgingCreatures; // same node type
    unsigned int unused11bc;                // never written or read
    long long m_petId;                      // Initially zero; identifies the pet controlled while riding.
    // The summoned companion identifier. Kills grant its experience and update the pet item with its
    // level and experience.
    long long m_companionId; // zero in constructor
    long long
        m_opponentId; // zero in constructor; the creature it fights: set by both sides of a hit and by CombatBehavior;
                      // World::onKill clears it
    unsigned int m_leapDuration; // zero in constructor; a jump's flight time in milliseconds (speed / 50 * 1000,
                                 // GameController::update)
    Inventory m_inventory;
    std::list<Interaction> m_interactions;
    unsigned int
        m_swingCount; // zero in constructor; AnimationState counts the swings by it (every third double swing turns the
                      // Creature)
    unsigned int m_rollTime;                  // zero in constructor; a copy of EntityData::rollTime (World::update)
    unsigned short m_talentRelayTick[2]{};    // host visual throttle, launch/impact, no wire or save state
    plasma::Vector<3, Fixed> m_abilityTarget; // Aim position captured before releasing a spell.
    // When a server update preserves the old origin, the client draws from the previous pose and
    // counts smoothing time down from sixty.
    plasma::Vector<3, Fixed> m_previousDrawnPosition; // unset; m_drawnPosition when a server update arrived
    plasma::Vector<3, Fixed> m_drawnPosition;         // initially zero
    plasma::Vector<3, float> m_previousDrawnRotation; // unset; m_drawnRotation then
    plasma::Vector<3, float> m_drawnRotation;         // initially zero
    plasma::Vector<3, float> m_previousDrawnAim;      // Unset until the drawn aim is captured.
    // The drawn aim follows attackRotation smoothly, taking it directly between attacks; rendering
    // uses it for beam effects.
    plasma::Vector<3, float> m_drawnAim; // Initially unset.
    // Initially zero; positive values blend the drawn position and rotation towards the real pose.
    int m_smoothingTime;
    std::map<int, int> m_skillCooldowns;
    // Transient host validation only, allocated for a guest earth mage.
    std::shared_ptr<petrify::Trail<plasma::Vector<3, Fixed>>> m_petrifyTrail;
    // A local predator or skirmisher commits to one marked opponent.
    long long m_woodlandOpponent=0;
    unsigned m_woodlandStarted=0;
    // Host-only wildlife encounter. A pair reserves each other for one short chase.
    struct Hunt {
        long long quarry=0,hunter=0;
        int scan=-1,rest=0,left=0,windup=-1,plan=0;
        bool biting=false;
    } m_hunt;
    bool m_woodlandReleased=false;
    int m_fieldcraftTime=0;
    int m_doseIndex=-1,m_doseMs=0,m_sippingDose=-1,m_sippingMs=0,m_lastSipTime=0;
    long long m_doseDeadline=0;
    // The host retries this original wall-clock deadline if the save or traveler identity arrives late.
    long long m_pendingDoseExpiry=0;
    bool m_doseRestored=false,m_doseFinished=false;
    // 2.2.223 the cooking pot's meal (CookingMeal.inl): the dish's 24 effect bits and the time left, as the
    // host published them (MealBuff); the host's own note of the bite that earned it and its saved deadline.
    int m_mealBits=0,m_mealMs=0,m_mealEatTime=-1;
    long long m_mealDeadline=0,m_pendingMealExpiry=0;
    bool m_mealRestored=false,m_mealServed=false;
    int m_cavernBeat=0,m_cavernSequence=0;
    plasma::Vector<3,Fixed> m_fieldcraftOrigin,m_fieldcraftAim;
    // A leashed floor keeper's answer to a traveler who struck it from beyond its hollow
    // (KeeperAnswer.inl): who, for how long it stays roused, time since a traveler last hurt
    // it, the telegraphed bolt's clock and whether it is walking home. Host memory only.
    long long m_keeperQuarry=0;
    int m_keeperQuarryMs=0,m_keeperCalmMs=0,m_keeperVolley=0;
    bool m_keeperReturning=false;
    // 2.2.8: a landscape keeper that fell back to its den once this fight (cleared once calm).
    bool m_keeperRetreated=false;
    std::map<long long, float> m_aggro; // target creature id -> weight
    std::map<long long, float> m_hitCounts;
    // Initially zero; attack power reflects its mana cost, mana or charge spent, and affects stun
    // chance.
    int m_boomerangFlight=0, m_boomerangSequence=0; // transient, per creature; zero means its hand is free
    float m_attackPower;
    unsigned char m_strikeLanded;   // zero in constructor; set once the attack under way has struck
    float m_fallStartHeight;        // zero in constructor; the z (blocks) where the current fall began
    unsigned char m_criticalStrike; // zero in constructor; the attack under way is a critical one
    unsigned int m_behaviorTime;    // zero in constructor
    int m_groveQuiet=0; unsigned m_lastGroveListen=0;
    bool m_lastGroveStepValid=false;
    float m_lastGroveX=0,m_lastGroveY=0;
    bool m_windReturnRead=false;
    int m_windReturnX=-1,m_windReturnY=-1;
    float m_damageDealt; // zero in constructor; the damage of the hits it dealt since its last ten quiet seconds
    unsigned int m_damageDealtTime; // zero in constructor
    int m_timeSinceDamageDealt;     // zero in constructor; milliseconds since it last dealt damage
    unsigned int unused13d4;        // zero in constructor; nothing reads it
    float unused13d8;               // 1.0 in constructor; nothing reads it
    unsigned int unused13dc;        // Initially zero and unread.
    // Zeroed by construction, reset, stopActions and combat updates; unread.
    unsigned int unused13e0;
    Behavior *m_behavior;             // owned, nonvirtual deletion
    std::vector<int> m_specialSkills; // ability ids
    int m_summonAppearanceMode;       // 1 in constructor; the spawn's summonAppearanceMode
    std::vector<int> m_summonRaces;   // race ids
    unsigned int unused1404;          // Zeroed by construction, reset and stopActions; unread.
    // Path search traverses blocks between m_pathStart and m_pathGoal, keyed by three integer block
    // coordinates.
    using PathKey=std::array<int,3>;
    using PathPriority=std::pair<int,PathKey>;
    bool m_pathRebuilt=false;
    std::map<PathKey,PathNode>::iterator m_nearestPathNode; // the discovered block with the lowest heuristic
    std::map<PathKey,PathNode> m_pathNodes;                 // all discovered blocks
    std::set<PathPriority> m_pendingPathNodes;                    // pending blocks, expanded by lowest totalCost
    plasma::Vector<3, int> m_pathStartBlock;
    plasma::Vector<3, Fixed> m_pathStart;
    plasma::Vector<3, Fixed> m_pathGoal;
    float m_pathRadius;   // how near the goal the path may end, in blocks
    int m_pathSearchTime; // zeroed by beginPathSearch; milliseconds of the search, which restarts after 3000
    std::list<plasma::Vector<3, int>> m_path; // Found path blocks, with the goal last.
    // Objects overlapping the start or goal are excluded from path obstacles. The set is cleared with
    // the path.
    std::set<Zone::Object *> m_overlappedObjects;
    // Cleared by reset and stopActions; nothing fills or reads this list.
    std::list<plasma::Vector<3, int>> unused1470;
    plasma::Vector<3, int> m_interactionTarget; // Zone coordinates and object index.
    // Daily schedule state tracks the last place reached, the next destination and entries ordered by
    // time.
    int m_scheduleReached;
    int m_scheduleEntry;
    std::vector<ScheduleEntry> m_schedule;
    AnimationState m_animationState;
    // Initially null; copied when saving the player character.
    bool m_slotUnreadable=false; // A character-list card whose database row could not be loaded.
    PlayerData *m_playerData;
    float
        m_despawnDistance; // initially 200.0; a spawn's: World::update removes it beyond this plus 20 blocks from every player
    long long generationKey; // unset; a spawned creature's Spawn::generationKey (World::update)
    unsigned char
        m_dungeonMissionTarget; // initially zero; from its spawn: its death counts for a dungeon mission (World::applyHit)
    int m_shownLevel;           // initially 1; the level the HUD last announced (GameController::update)
    unsigned int m_shownXp;     // initially zero; the xp the HUD last announced
    unsigned int
        m_lastPetSkillLevel; // initially zero; the pet skill level the companion was last built with (World::update)
    std::set<long long> m_fightingPlayers;
    int m_runeStrikes = 0;
    int m_runeRecovery = 0;
    struct ArtCast {
        int ability = 0;
        int elapsed = 0;
        int lastInputTime = 0;
        int cooldown = 0;
        long long target = 0;
        float mana = 0;
        bool active = false;
        plasma::Vector<3, Fixed> origin, aim;
        plasma::Vector<3, float> forward;
        std::set<long long> struck;
    } m_art;
    binding::Pose m_bindCast,m_bindHold;

    // Client-only target expires with the two local druids' last authority pulse.
    unsigned long long m_groveRayUntil=0;
    plasma::Vector<3,Fixed> m_groveStone{0,0,0};
    float m_groveReach=0.f;
    angling::Line m_line;
    journey::State m_journey;
    long long m_fishingOwner=0;
    Item m_lastPetItem;      // the pet item the companion was last built with
    long long m_legacyConfirmTarget=0; // live witness for a pending irreversible decision
    angling::RodCue m_rodCue;
    unsigned long long m_rodSeen=0;
    plasma::Vector<3,float> m_rodWrist{0,0,0};
    plasma::Vector<3,Fixed> m_iceOpening{0,0,0};
    int m_shopServiceMs = 0;
    // Host only (TalkHold.h): a walker stopped by a traveler's Talk faces them and keeps still.
    int m_talkHoldMs = 0, m_talkHoldAge = 0;
    long long m_talkHoldWith = 0;
    bool m_talkWithNeighbour = false;
    unsigned m_nextStreetTalk = 0; // host clock, between overheard exchanges
    // 2.2.39 (Abyss.h): a traveler's weight stage below the Hush, 0..4. The host sets it (AbyssRules.inl) and
    // sends it to the traveler (AbyssView.inl); maxHP takes a tenth for each stage from the second.
    unsigned char m_abyssStage = 0;
    // 2.2.17, host only (NightService.h): woken by a traveler (out of bed, kept up for m_awakeMs),
    // and the class a seller opened for a customer goes back to when the service ends (-1: none).
    int m_awakeMs = 0, m_serveRestore = -1;
    plasma::Vector<3,int> m_seatAddress{-1,-1,-1},m_seatRequest{-1,-1,-1};
    unsigned m_seatRequestedAt=0;
    long long m_awakeWith = 0;
    // 2.2.17, host only (WalkPathBehavior::advance): headway toward the walk's goal. A friendly NPC
    // that gains no ground on a goal for WalkStallMs gives that goal up (m_walkBlocked, until
    // m_walkBlockedUntil on the host clock) instead of standing at the end of a short path forever.
    plasma::Vector<3,Fixed> m_walkGoal{0,0,0}, m_walkAnchor{0,0,0}, m_walkBlocked{0,0,0};
    float m_walkBest = 0.f;
    unsigned m_walkSince = 0, m_walkLast = 0, m_walkBlockedUntil = 0;
    int m_walkGiveUps = 0;
    bool m_walkGoalMoving = false;
    // 2.2.20, host only (WorldUpdate, after followPath): a friendly NPC pushing along its path without
    // moving (a walk cycle played on the spot against a wall, a post, a closed door): where and since
    // when it last got anywhere, and how often in a row it was stopped there.
    plasma::Vector<3,Fixed> m_pressAt{0,0,0};
    unsigned m_pressSince = 0, m_pressStopAt = 0;
    int m_pressCount = 0;
    // 2.2.11, client render only (GameControllerRender): how long a townsperson has been drawn
    // (-1: not yet; they fade in over their first second instead of popping into view), this
    // frame's opacity (fade-in and the far edge of the creature range), and how long the current
    // work stroke of a household has run.
    int m_shownMs = -1, m_workBeatMs = 0;
    // 2.2.15, client only: a speaker pointing the way to a place it names (AnimationPointWay). m_pointMs
    // counts up from 1 while it points (0: not pointing); m_pointYaw is the drawn yaw (degrees) of the
    // first leg of the way.
    int m_pointMs = 0;
    float m_pointYaw = 0.f;
    // 2.2.17, client only (StreetTalk.h): a townsperson in a street conversation, 1 speaking, 2 listening
    // (Animation.cpp: the speaker's hand, the listener's nod); 0 otherwise.
    int m_streetTalk = 0;
    float m_drawFade = 1.f;
    int m_streetDuty=0;
    bool m_streetActive=false;
    long long m_streetThreat=0;
    unsigned m_streetLook=0,m_streetCalm=0,m_streetCoverAt=0,m_streetReturnUntil=0;
    plasma::Vector<3,Fixed> m_streetStation{},m_streetCover{};
    CombatBehavior m_streetCombat{0.f};
    int m_shoalFedMs = 0;
    long long m_shoalQuarry = 0;
    int m_legacyNotebookCount=-1; // Authenticated guest's cosmetic journal detail.
    int m_shoalLureMs = 0, m_shoalTurnMs = 0;
    plasma::Vector<3,float> m_shoalCourse{0,0,0};
    // Client only: the eased point a drawn school fish follows between the server's swim steps.
    plasma::Vector<3,Fixed> m_fishGlide{0,0,0};
    bool m_fishGlideSet=false;
    // Client only: the drawn end of this angler's line, eased like a drawn fish (FishingHud.inl).
    plasma::Vector<3,Fixed> m_lureGlide{0,0,0},m_lureDrawn{0,0,0};
    unsigned long long m_lureEasedAt=0;
    crownentry::GateTraveler m_gateTraveler;
    bool m_checkedCrownArrival=false; // Transient on a returning body.
    unsigned long long m_checkedCampArrival=0;
    bool m_bondReturning=false; // native follow AI and the bond timer share the same recovery interval
    int m_campLaunchMs=0;
    journey::PartyStrikes m_partyStrikes;
    bool m_awaitingField=false; // transient on a newly connected traveler, never serialized
#define NOVA_RETAINED_GUILD_COMPANION 1
    // Restored from this traveler's own paid guild book. The equipped animal has its separate slot.
    long long m_paidGuildCompanion=0;
    // Local workbench pose and the last successfully finished piece. Neither is part of EntityData.
    float m_fieldWorkingProgress=-1.f;
    int m_fieldWorkingStation=0;
    int m_fieldWorkFinishedAt=-1;
    int m_fieldWorkFinishedStation=-1;
    plasma::Vector<3,Fixed> m_fieldWorkFinishedPosition{0,0,0};
    Item m_fieldWorkFinishedItem;
    std::shared_ptr<country_walk::Visit> m_countryVisit;
    bool m_catchSavePending=false;
    // 2.2.15: dash, parry, guard and sneak-key state (CombatMoves.h); transient.
    combat_moves::State m_moves;
    // 2.2.15: the weapon combo chain of the creature its own process drives (CombatCombos.h); transient.
    combo::State m_combo;
    // 2.2.15: the party down-and-revive state (PartyDowned.h). Transient, never serialized.
    unsigned char m_downState=0;      // downed::State
    long long m_downHoldTarget=0;     // selected patient while kneeling
    int m_downHoldSerial=0;           // bind aid and its release to this fall
    int m_downLastVerdict=-1;         // last host phase received for this serial
    int m_downSetbackMs=0;            // a blow interrupted this helper
    int m_downBleedMs=0;              // left before the bleed runs out
    float m_downRevive=0.f;           // revive progress, 0 to 1 (the host's; clients ease m_downShown to it)
    float m_downShown=0.f;            // client: the ring's drawn fill
    long long m_downReviver=0;        // who holds the revive now (0: nobody)
    int m_downReviverSeen=0;          // host clock of that reviver's last hold
    long long m_downPatient=0;        // host: whom this creature last held a revive for
    int m_downPatientSeen=0;          // host clock of that hold
    int m_downClock=0;                // clock of the last state change (grace, verdict wait)
    int m_downSignalMs=0;             // host: since the last Signal
    int m_downCheckMs=0;              // host: since the last party check
    int m_downHoldMs=0;               // client: the give-in hold, or the revive hold's repeat
    int m_downSerial=0;               // which fall this is (a Rising only answers its own fall)
    plasma::Vector<3,Fixed> m_downAnchor{0,0,0};
    // 2.2.15: an enemy's tactics memory (FoeMind.h, FoeTactics.inl); host only, transient.
    foe::Mind m_foe;
    // 2.2.39: a musician's set (host) and a townsperson listening to one (Lifeways.h); transient.
    plasma::Vector<3,Fixed> m_performOrigin{};
    int m_performNotes=0;
    int m_performStart=0, m_performNext=-1, m_performInstrument=0, m_performSong=0, m_performVenue=0;
    int m_performGrade=-1, m_performEnd=0, m_performNoteAt=0, m_performNoteBeat=-1;
    long long m_listenTo=0;
    int m_listenUntil=0, m_listenSlot=0, m_listenHop=-1;
    int m_shoreDrinkMs=0; // A resting mount's next drink, transient.
};

// Builds a creature appearance from its race and optional player style.
void fillAppearance(int &race, Creature::Appearance &appearance, const Creature::PlayerData *style);

class BytesIO;

// Fills sprite IDs, scales and model offsets for the selected race and optional player style.
void fillAppearance(int &race, Creature::Appearance &appearance, const Creature::PlayerData *style);

// Receives an entity-data update straight from the socket into the entity data (Network.cpp; the
// full entity list of GameController::connect's receiving thread); returns its size, 0 when the
// connection fails.
int receiveEntityData(SOCKET socket, Creature::EntityData &entityData);

}
