#include "Nova.h"
#include "cube/WollayGoods.h"
#include "cube/HatFitting.h"
#include "cube/IslandRookery.h"
#include "cube/FieldBodies.h"
#include "cube/WollayResidents.h"
#include "cube/ServedDish.h"
#include "cube/SupplyRunView.h" // patch 733: carriedBy
#include "cube/Fieldcraft.h"
#include "cube/Mycology.h"
#include "cube/VariantBodies.h"
#include "cube/BodyFit.h"   // patch 753: a treant's head rides with its chest
#include "cube/FoeSkin.h"   // patch 712: a dungeon beast's hide in its accent
#include "cube/FoeJaw.h"    // patch 712: a crocodile's jaws open when it bites
#include "cube/StarterKit.h"
#include "cube/WollayEcology.h"
#include "cube/RegionalFreight.h"
#include "cube/TravelCamp.h"
#include "cube/TravelRemedies.h"
#include "cube/WollaySwim.h"
#include "cube/BankAndHearth.h"
#include "cube/WollayLocal.h"
#include "cube/WollayLegendRoute.h"
#include "cube/WollayPilgrims.h"
#include "cube/RedWatch.h"
#include "cube/PartyDowned.h"
#include "cube/Lifeways.h"
// Creature animation updates and renders the parts of each creature model.
#include <cmath>
#include <math.h>
#include "cube/Animation.h"
#include "cube/Formula.h"
#include "cube/WollayGrovePortal.h"
#include "cube/LivingCompanions.h"
#include "cube/MineShift.h"
#include "cube/MineCounter.h"
#include "cube/WollayImperialOutpost.h"
#include "cube/LivingLegacy.h"
#include "cube/Creature.h"
#include "cube/CombatCombos.h"
#include "cube/BoomerangFlight.h"
#include "cube/DualBladePose.h"
#include "cube/WarriorBlades.h"
#include "cube/CombatMoves.h"
#include "cube/CreatureIds.h"
#include "cube/CrownbackFooting.h"
#include "cube/QuestScenarios.h" // patch 725: a guild keepsake's worn model
#include "cube/NeckCord.h"       // patch 738: a pendant's cord, laid over the body that wears it
#include "cube/MeadowGait.h"   // patch 725: the wild horse and the deer swing their legs from the hip
#include "cube/CubeShader.h"
#ifndef CUBE_SERVER
#include "cube/NovaPoseFrame.h"
#include "cube/AttackPose.h"
#include "cube/FoeTelegraph.h"
#include "cube/CrabStrike.h"
#include "cube/FoeArts.h"
#include "cube/VigilRosterArt.h"
#include "DeepwayArt.inl"
#include "cube/WildFoeArt.h"
#include "cube/VigilInventory.h"
#include "cube/VigilSip.h"
#include "cube/VigilCombatPlan.h"
#include "cube/VigilReach.h"
#include "cube/VigilCombat.h"
#endif
#include "cube/DefaultBlocks.h"
#include "cube/HouseholdOrders.h"
#include "cube/CountryCircuits.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/Sprite.h"
#include "cube/SpriteManager.h"
#include "plasma/Matrix.h"
#include "plasma/Vector.h"

#include "cube/SpriteIds.h"
#include "cube/WeaponSpirits.h" // 2.2.39: a kindred weapon's own colours (stage 4)

#include "MoonIdentity.h"
#ifndef CUBE_SERVER
#include "MoonWildlife.inl"
#endif
namespace cube {

namespace {
// Only take over an attack if it is still the pose being drawn. Hit
// reactions, Journey and skill overrides must keep precedence.
warrior_blades::Move warriorMotion(const Creature::EntityData &d,int animation) {
    using M=warrior_blades::Move;
    if(d.classType!=ClassWarrior || !combo::pairedWeapons(d) ||
       d.equipment.weaponRight.id>WeaponMace || d.equipment.weaponLeft.id>WeaponMace)
        return M::None;
    if(combo::isMove(d.currentAbility) && animation!=combo::pose(d))return M::None;
    switch(d.currentAbility) {
    case combo::ArcLeft: return M::Forehand;
    case combo::ArcRight: return M::Return;
    case combo::FallDiagLeft: return M::Diagonal;
    case combo::HeavyChop: return M::Chop;
    case combo::SpinLeft: case combo::SpinRight: return M::Wheel;
    case combo::DashLunge: return M::Rush;
    case combo::SweepLeft: case combo::SweepRight: return M::Sweep;
    case combo::BackstepCounter: return M::Counter;
    case combo::RollStrike: return M::Roll;
    case combo::Riposte: return M::Riposte;
    case combo::AirSlash: return M::AirCut;
    case combo::AerialStrike: return M::AirWheel;
    case combo::AirLunge: return M::AirThrust;
    case combo::AirLand: return M::Land;
    case AbilitySwirl: return animation==AnimationSwirl?M::Brace:M::None;
    case AbilitySwirlStrike: return animation==AnimationSwirlStrike?M::Release:M::None;
    case AbilitySmash: return animation==AnimationSmash?M::Smash:M::None;
    case AbilityCyclone: return animation==AnimationCyclone?M::Cyclone:M::None;
    default: return M::None;
    }
}
enum {
    BowDrawPoseDurationMultiplier = 2,
    CycloneWindupMs = 600,
    QuakePoseStrikeExtensionMs = 400,
    ParryWindupMs = 100,
    ParryFollowThroughStartMs = 500,
};
}

Creature::AnimationState::AnimationState(Creature *creature)
    : m_creature(creature),
      m_animationTime(0),
      m_animation(AnimationNone),
      m_leftHandOffset(0, 0, 0),
      m_rightHandOffset(0, 0, 0),
      m_leftHandRotation(0, 0, 0),
      m_rightHandRotation(0, 0, 0),
      unused03c(0),
      unused040(0),
      unused044(0),
      unused048(0),
      unused04c(0),
      unused050(0),
      m_bodyRotation(0, 0, 0),
      m_creatureRotation(0, 0, 0),
      m_bodyOffset(0, 0, 0),
      m_headOffset(0, 0, 0),
      m_headRotation(0, 0, 0),
      m_tailRotation(0, 0, 0),
      m_handsTurn(0, 0, 0),
      m_bodyTurn(0),
      m_creatureOffset(0, 0, 0),
      m_glideLift(0),
      m_headSprite(0),
      m_chestSprite(0),
      m_shouldersSprite(0),
      m_handsSprite(0),
      m_wingsSprite(0),
      m_tailSprite(0),
      m_feetSprite(0),
      m_rightWeaponSprite(0),
      m_shoulderArmorSprite(0),
      m_neckSprite(0),
      m_blendedFacing(0, 0, 0),
      m_hasSpriteUpdate(false),
      m_originX(0),
      m_originY(0)
{}

#ifndef CUBE_SERVER // Server builds do not render creatures.
// Poses and draws up to twelve model sprites using rotations in degrees, offsets in model units
// and blended poses. Equipment replaces body models; the walk cycle supplies the rest pose, each
// Animation supplies targets, and stun, climbing and lamp state add corrections. Model x points
// sideways, y forwards and z up; left parts have negative x and right limbs mirror the left
// models.
//
// milliseconds is the blend interval, zero for after-images. color multiplies the material color;
// OriginX and originY use 16.16 world coordinates. hiddenParts masks the head, hair, shoulder
// armor, chest, hands, weapons and feet. mount supplies rider offsets when riding. Curves use
// radians for sine and cosine phases and milliseconds for timing.
void Creature::AnimationState::addSprites(CubeShader *shader, const plasma::Matrix<float> &view,
                                          const plasma::Matrix<float> &projection, SpriteManager *spriteManager,
                                          int milliseconds, const plasma::Vector<4, float> &color, const Fixed &originX,
                                          const Fixed &originY, int hiddenParts, Creature *mount)
{
    // Reserved cast members continue to occupy their saved slots between
    // phases. Skip even shadow/portrait draws while they are off stage.
    if(m_creature->m_entityData.buildingModel==int(vigil::Pose::Dormant) &&
       vigil::foe(m_creature->m_entityData.questZone[2]))return;
    milliseconds=(int)nova::fire(nova::Animation,milliseconds,{nullptr,m_creature},{{"pose",this}});
    m_hasSpriteUpdate = true;
    // Patch 730 (the player: "I used the hamstring ability ... it made my character model completely invisible and it wont appear again"): a skill ability's pose
    // reads its own timing while it is drawn, and nobody else ever sees it (Creature.h m_skillPoseMs).
    struct SkillPoseClock {
        Creature *c;
        SkillPoseClock(Creature *c, int ms) : c(c) { c->m_skillPoseMs = ms; }
        ~SkillPoseClock() { c->m_skillPoseMs = 0; }
    } skillPoseClock(m_creature, m_skillPoseLength > 0 ? m_skillPoseLength : 0);
    // Patch 749 (the player: "The hamstring ability still doesn't do any kind of sword swing"): a skill ability never
    // becomes the current ability, and with no current ability the weapons hang on the back, so out of a fight
    // its stroke was an empty hand swept through the air. While a skill ability's pose is drawn the weapons are
    // in the hands, except for the poses Alpha itself makes with the weapon put away (a drink, a kick, a throw,
    // something held up) and the dashes. Read here, before a pose's last part clears m_animation.
    const bool skillArmed = m_skillPoseLength > 0 && m_animation != AnimationNone && m_animation != AnimationDrink &&
                            m_animation != AnimationEat && m_animation != AnimationPresentItem && m_animation != AnimationKick &&
                            m_animation != AnimationThrow && m_animation != AnimationThrowRock && m_animation != AnimationQuake &&
                            m_animation != AnimationDashForward && m_animation != AnimationDashLeft &&
                            m_animation != AnimationDashRight && m_animation != AnimationDiveBite;
    // And a pose gone to NaN or infinity (one bad division) starts over from rest instead of hiding the
    // figure for good: every blended part is set back, and the combo hand memory with it.
    {
        auto bad = [](const plasma::Vector<3, float> &v) { return !std::isfinite(v[0]) || !std::isfinite(v[1]) || !std::isfinite(v[2]); };
        if (bad(m_leftHandOffset) || bad(m_rightHandOffset) || bad(m_leftHandRotation) || bad(m_rightHandRotation) ||
            bad(m_bodyRotation) || bad(m_creatureRotation) || bad(m_bodyOffset) || bad(m_headOffset) || bad(m_headRotation) ||
            bad(m_tailRotation) || bad(m_handsTurn) || bad(m_creatureOffset) || !std::isfinite(m_bodyTurn) || !std::isfinite(m_glideLift)) {
            const plasma::Vector<3, float> zero(0.f, 0.f, 0.f);
            m_leftHandOffset = m_rightHandOffset = m_leftHandRotation = m_rightHandRotation = zero;
            m_bodyRotation = m_creatureRotation = m_bodyOffset = m_headOffset = m_headRotation = zero;
            m_tailRotation = m_handsTurn = m_creatureOffset = zero;
            m_bodyTurn = 0.f;
            m_glideLift = 0.f;
#ifndef CUBE_SERVER
            m_novaSwing = NovaSwing{};
#endif
        }
    }
    m_originX = originX;
    m_originY = originY;

    if (legacy::memorial(*m_creature) == legacy::Dead) {
        const auto &appearance = m_creature->m_entityData.appearance;
        const bool afloat = (m_creature->m_entityData.questZone[1] & legacy::FloatingMarker) != 0;
        // The reserved floor is the base of the rolled bank stone or the waterline
        // of the lashed float. Both objects use the same world units as the bank.
        const auto &place = m_creature->m_drawnPosition;
        const float voxel = afloat ? .074f : .088f;
        plasma::Matrix<float> footing;
        footing.identity();
        footing.translate(float(place[0] + originX), float(place[1] + originY),
                          float(place[2]) - (afloat ? 1.10f : appearance.size[2] * .5f));
        if (afloat)
            footing.rotateX(m_creature->m_drawnRotation[0]);
        m_chestSprite = spriteManager->sprite(appearance.chestModel);
        shader->setMaterialColor(color);
        if (m_chestSprite) {
            m_chestMatrix = footing;
            m_chestMatrix.scale(voxel, voxel, voxel);
            m_chestMatrix.translate(-.5f * m_chestSprite->sizeX(), -.5f * m_chestSprite->sizeY(), 0.f);
            shader->setMatrices(m_chestMatrix, view, projection);
            m_chestSprite->draw();
        }
        if (!afloat && appearance.tailModel >= 0) {
            m_tailSprite = spriteManager->sprite(appearance.tailModel);
            if (m_tailSprite) {
                m_tailMatrix = footing;
                m_tailMatrix.translate(-.48f, .26f, .23f);
                m_tailMatrix.scale(.034f, .034f, .034f);
                m_tailMatrix.translate(-.5f * m_tailSprite->sizeX(), -.5f * m_tailSprite->sizeY(), 0.f);
                shader->setMatrices(m_tailMatrix, view, projection);
                m_tailSprite->draw();
            }
        }
        return;
    }

    if (wollay::groveScenery(m_creature->m_entityData.questZone[2])) {
        // A masonry landmark is fixed to the generated aperture even while an
        // NPC nearby turns to face the player or steps onto the threshold.
        const auto &portal = m_creature->m_entityData;
        m_headSprite = spriteManager->sprite(portal.appearance.headModel);
        if (m_headSprite) {
            m_headMatrix.identity();
            const int tag=portal.questZone[2];
            const bool gate=tag==wollay::runePortalNode;
            const float voxel=gate?wollay::runePortalVoxel:tag==wollay::runePortalNode-3?.155f:
                              tag==wollay::runePortalNode+3?.165f:.14f;
            m_headMatrix.translate(float(portal.origin[0] + originX),
                                   float(portal.origin[1] + originY) + (gate?1.f:0.f),
                                   float(portal.origin[2])+.015f);
            m_headMatrix.scale(voxel,voxel,voxel);
            m_headMatrix.translate(-0.5f * m_headSprite->sizeX(), -0.5f * m_headSprite->sizeY(), 0.f);
            shader->setMatrices(m_headMatrix, view, projection);
            shader->setMaterialColor(color);
            m_headSprite->draw();
        }
        return;
    }

    // --- The sprites --- Worn equipment replaces the body's own model of that part; the head, the
    // hair, the shoulders, the tail and the wings come from the appearance.
    m_headSprite = 0;
    m_hairSprite = 0;
    m_shouldersSprite = 0;
    m_handsSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.hands);
    m_feetSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.feet);
    m_shoulderArmorSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.shoulder);
    m_neckSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.neck);
    m_rightWeaponSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.weaponRight);
    m_leftWeaponSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.weaponLeft);
    m_chestSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.chest);
    m_tailSprite = 0;
    m_wingsSprite = 0;
    if (m_headSprite == 0) {
        m_headSprite = spriteManager->sprite(m_creature->m_entityData.appearance.headModel);
        m_hairSprite = spriteManager->sprite(m_creature->m_entityData.appearance.hairModel);
    }
    if (m_handsSprite == 0)
        m_handsSprite = spriteManager->sprite(m_creature->m_entityData.appearance.handsModel);
    if (m_feetSprite == 0)
        m_feetSprite = spriteManager->sprite(m_creature->m_entityData.appearance.feetModel);
    if (m_chestSprite == 0)
        m_chestSprite = spriteManager->sprite(m_creature->m_entityData.appearance.chestModel);
    if (m_tailSprite == 0)
        m_tailSprite = spriteManager->sprite(m_creature->m_entityData.appearance.tailModel);
    if (m_wingsSprite == 0)
        m_wingsSprite = spriteManager->sprite(m_creature->m_entityData.appearance.wingsModel);
    if (m_shouldersSprite == 0)
        m_shouldersSprite = spriteManager->sprite(m_creature->m_entityData.appearance.shoulderModel);
    // Field species with bodies of their own (FieldBodies.h) replace the native rig's parts.
    const int bodyKind = fieldcraft::kind(m_creature->m_entityData.questZone);
    field_bodies::dress(bodyKind, *spriteManager, m_headSprite, m_hairSprite,
                        m_chestSprite, m_handsSprite, m_feetSprite, m_tailSprite, m_wingsSprite, m_shouldersSprite);
    // The Mushroom Woods' creatures (Mycology.h) wear their own parts the same way.
    mycology::dressBody(m_creature->m_entityData.questZone[2], *spriteManager, m_headSprite, m_hairSprite,
                        m_chestSprite, m_handsSprite, m_feetSprite, m_tailSprite, m_wingsSprite, m_shouldersSprite);
    // 2.2.17: themed-floor foes, keepers, scenario bosses, elites, beasts, hunters and camp chiefs wear
    // their own parts (VariantBodies.h), only where the race's own appearance part is drawn.
    // Retain the native joints and every part that is not deliberately
    // fitted to that species. In particular many small animals have no
    // separate chest, and their single head sprite includes their torso.
    const int gladeKind=glade::visibleKind(m_creature->m_entityData.questZone[2]);
    if(gladeKind>=0)
        glade::wildlife::dress(gladeKind,m_headSprite,m_chestSprite,m_feetSprite,m_wingsSprite,m_tailSprite);
    const auto &denActor=m_creature->m_entityData;
    const auto denTag=denActor.questZone[2];
    const auto *rosterBody=dungeon_bosses::bodyOf(*m_creature);
    // An older spawn may still have a stand-in's race. Only accept
    // the exact fifteen synced bytes on an encounter-owned enemy.
    const bool denSabre=denActor.hostilityType==HostilityEnemy &&
        (town_depths::combatActor(denTag) || (denTag&~255)==town_depths::SummonMark ||
         denTag==endless_tower::KeeperTag) &&
        std::strncmp(denActor.name,"Fossil Sabretooth",15)==0;
    const auto denRat=denActor.hostilityType==HostilityEnemy &&
        (denActor.race==RaceWolf || denActor.race==RaceBiter) &&
        (town_depths::combatActor(denTag) || (denTag&~255)==town_depths::SummonMark ||
         denTag==endless_tower::KeeperTag) ? pack_hunt::rat(denActor.name) : pack_hunt::Other;
    const auto *ratSource=m_headSprite?m_headSprite:m_chestSprite;
    const auto *ratBody=denRat && ratSource?vigil::art::rodent(ratSource->m_device,denRat):nullptr;
    const bool denBrute=denActor.hostilityType==HostilityEnemy &&
        (denActor.race==RaceTroll || denActor.race==RaceGoblinMale) &&
        denActor.name[0]=='G' && dungeon_bosses::goblinBrute(rosterBody);
    const auto *bruteBody=denBrute?vigil::art::goblinBrute(spriteManager):nullptr;
    const bool denUrchin=denActor.hostilityType==HostilityEnemy && denActor.race==RaceGreenSlime &&
        denActor.name[0]=='S' && rosterBody==dungeon_bosses::bodyNamed("Spiny Urchin");
    const auto *urchinBody=denUrchin && ratSource?vigil::art::spinyUrchin(ratSource->m_device):nullptr;
    const auto *catSource=ratSource || !denSabre?ratSource:spriteManager->sprite(SpriteWolfTail);
    const auto *sabreBody=denSabre && catSource?vigil::art::deep::sabre(catSource->m_device):nullptr;
    if(!ratBody && !denBrute && !urchinBody && !sabreBody)
        variant_bodies::dress(*m_creature, *spriteManager, m_headSprite, m_chestSprite, m_handsSprite,
                              m_feetSprite, m_tailSprite, m_wingsSprite, m_shouldersSprite);
    // Keep the native coat accent for the older layouts. New dungeon
    // sculpts use their own mineral, hide and plumage colours.
    if (!rosterBody && !denSabre && m_foeSkin >= 0) {
        const auto &worn = m_creature->m_entityData.equipment;
        foe_skin::dress(m_foeSkin, m_headSprite, m_chestSprite, m_handsSprite, m_feetSprite, m_tailSprite, m_wingsSprite,
                        m_shouldersSprite, spriteManager->itemSprite(&worn.chest) == 0, spriteManager->itemSprite(&worn.hands) == 0,
                        spriteManager->itemSprite(&worn.feet) == 0);
    }
    const auto *vigilBody=rosterBody || denSabre?nullptr:vigil::art::dress(m_creature->m_entityData.questZone[2],
        m_creature->m_entityData.speechExpression,m_headSprite?m_headSprite:m_chestSprite,spriteManager);
    const bool customBody=vigilBody || ratBody || bruteBody || urchinBody || sabreBody;
    const bool rodent=ratBody || (vigilBody && vigil::foe(denTag) &&
        vigil::atelier::castList[vigil::kind(denTag)].form==vigil::atelier::Form::Rat);
    auto seatRig=[&](const auto &body) {
        m_headSprite=body.skull.get();m_hairSprite=nullptr;
        m_chestSprite=body.chest.get();m_handsSprite=body.hands.get();
        m_feetSprite=body.feet.get();m_shouldersSprite=nullptr;
        m_shoulderArmorSprite=nullptr;
        m_tailSprite=body.tail.get();m_wingsSprite=body.wings.get();
        if(body.right)m_rightWeaponSprite=body.right.get();
        if(body.left)m_leftWeaponSprite=body.left.get();
    };
    if(denBrute) {
        if(bruteBody)seatRig(*bruteBody);
        else {
            m_headSprite=spriteManager->sprite(SpriteGoblinHeadM03);
            m_hairSprite=m_shouldersSprite=m_shoulderArmorSprite=nullptr;
            m_chestSprite=spriteManager->sprite(SpriteBody2Slot0);
            m_handsSprite=spriteManager->sprite(SpriteGoblinHand);
            m_feetSprite=spriteManager->sprite(SpriteFoot);
        }
        m_leftWeaponSprite=m_rightWeaponSprite=m_neckSprite=nullptr;
    }
    if(ratBody || urchinBody || sabreBody) {
        seatRig(sabreBody?*sabreBody:urchinBody?*urchinBody:*ratBody);
        m_leftWeaponSprite=m_rightWeaponSprite=m_neckSprite=nullptr;
    }
    if(rosterBody && !denBrute && !denSabre && !denUrchin)
        vigil::art::deep::fit(*rosterBody,m_headSprite,m_chestSprite,m_feetSprite,m_wingsSprite);
    if(vigilBody) {
        seatRig(*vigilBody);
        // Boss neck equipment contributes to stats, but its native chain
        // is seated on a humanoid chest, well above most quadruped heads.
        if(vigil::foe(m_creature->m_entityData.questZone[2]))m_neckSprite=nullptr;
        if(vigilBody->hideLeft)m_leftWeaponSprite=nullptr;
        if(vigilBody->hideRight)m_rightWeaponSprite=nullptr;
    }
    if(!customBody && gladeKind<0)wild_art::dress(*m_creature,m_headSprite,m_chestSprite);
    // Their new parts are seated on the native joints (FieldBodies.h seats).
    const field_bodies::Seat *fieldSeat = field_bodies::seat(bodyKind);

    // --- The rest pose, from the appearance --- The animation cases change these copies.
    // Old saves still carry the troll joints. Sample the goblin rig locally
    // for those too, leaving the synced appearance and hit box untouched.
    static const auto bruteRig=[]() {
        Creature::Appearance a;
        dungeon_bosses::seatBrute(a);
        return a;
    }();
    static const auto catRig=[]() {
        Creature::Appearance a{};
        dungeon_bosses::shape(*dungeon_bosses::bodyNamed("Fossil Sabretooth"),a,nullptr);
        a.appearanceFlags|=1<<AppearanceFlagQuadruped;
        return a;
    }();
    const auto &joints=denBrute?bruteRig:sabreBody?catRig:denActor.appearance;
    float headScale = joints.headScale;
    if(bruteBody && m_headSprite)
        headScale=std::clamp(8.35f/(std::max)(1,m_headSprite->sizeZ()-8),.49f,.91f);
    float chestScale = urchinBody?.52f:joints.chestScale;
    float handsScale = joints.handsScale;
    float feetScale = joints.feetScale;
    float shouldersScale = m_creature->m_entityData.appearance.shoulderModelScale;
    float rightWeaponScale = m_creature->m_entityData.appearance.weaponScale;
    float leftWeaponScale = m_creature->m_entityData.appearance.weaponScale;
    float tailScale = sabreBody?joints.tailScale:m_creature->m_entityData.appearance.tailScale;
    float shoulderArmorScale = m_creature->m_entityData.appearance.shoulderArmorScale;
    plasma::Vector<3, float> chestPosition = joints.chestPosition;
    plasma::Vector<3, float> headPosition = joints.headPosition;
    if (fieldSeat) {
        chestPosition[2] -= fieldSeat->drop;
        headPosition += plasma::Vector<3, float>(fieldSeat->head[0], fieldSeat->head[1],
                                                 fieldSeat->head[2] - fieldSeat->drop);
    }
    // Extra turns of the weapon in each hand; no case sets them, so they stay zero (the in-hand weapon
    // matrices still apply them).
    plasma::Vector<3, float> rightWeaponTurn(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> leftWeaponTurn(0.0f, 0.0f, 0.0f);
    // The hands' own rotation applies only without an animation; the left hand's is mirrored.
    plasma::Vector<3, float> leftHandAngles(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> rightHandAngles(0.0f, 0.0f, 0.0f);
    if (m_animation == AnimationNone) {
        leftHandAngles = m_creature->m_entityData.appearance.handsRotation;
        rightHandAngles = m_creature->m_entityData.appearance.handsRotation;
        leftHandAngles[1] = -leftHandAngles[1];
        leftHandAngles[2] = -leftHandAngles[2];
    }

    // --- The walk cycle --- m_walkAmplitude is the cycle's weight and m_walkPhase its phase
    // (Creature.h). armSwing is the angle (radians) the arms swing by, damped for what the hands are
    // doing; swing keeps it before the weapon and item dampings.
    float cycle = sinf((float)(m_creature->m_walkPhase + 1.5707963267948966));
    float armSwing = (float)(m_creature->m_walkAmplitude * 2.199114820062152 * cycle);
    unsigned char ability = m_creature->m_entityData.currentAbility;
    if (ability == AbilitySneak)
        armSwing *= 0.5f;
    if (ability == AbilityRidePet || ability == AbilitySailBoat)
        armSwing *= 0.1f;
    // Leaning forward at speed: running while pushing and moving, or the intercept.
    bool leaningForward;
    if ((!(m_creature->m_entityData.binaryToggles.climbing &&
           (m_creature->m_entityData.flags & (1 << CreatureFlagAtWall))) &&
         m_creature->m_entityData.binaryToggles.fastMovement &&
         m_creature->m_entityData.acceleration.squaredLength() > 0.1f &&
         m_creature->m_entityData.velocity[0] * m_creature->m_entityData.velocity[0] +
                 m_creature->m_entityData.velocity[1] * m_creature->m_entityData.velocity[1] >
             0.1f) ||
        ability == AbilityIntercept) {
        armSwing *= 1.25f;
        leaningForward = true;
    } else {
        leaningForward = false;
    }
    // A flier in the air does not swing; a four-legged creature less.
    if ((m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) &&
        !(m_creature->m_entityData.flags & (1 << CreatureFlagOnGround)))
        armSwing = 0.0f;
    if (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))
        armSwing *= 0.75f;
    float swing = armSwing;
    if (m_creature->m_entityData.equipment.weaponRight.id == WeaponLongsword && ability != AbilityNone)
        armSwing *= 0.25f;
    if ((m_animation == AnimationDrink || m_animation == AnimationEat) &&
        m_creature->m_entityData.timeSinceAbility < m_creature->m_entityData.actionItem.cooldown())
        armSwing *= 0.1f;
    if (m_animation == AnimationOfferPetFood)
        armSwing *= 0.1f;
    if (ability == AbilityShoot || ability == AbilityChargeFireball || ability == AbilitySwirl ||
        ability == AbilityBlock || ability == AbilitySupportRay || m_animation == AnimationTwoHandedSweep ||
        m_animation == AnimationTwoHandedThrust || m_animation == AnimationTwoHandedSpin ||
        m_animation == AnimationGuardianCrushStrike || m_animation == AnimationTwoHandedSwing)
        armSwing *= 0.5f;
    if (m_creature->m_entityData.binaryToggles.gliding)
        armSwing = 0.0f;

    // --- The target pose --- What the animation asks for; the state's pose members move towards these
    // after the switch.
    plasma::Vector<3, float> rightHandRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> leftHandRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> leftHandOffset(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> rightHandOffset(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> bodyRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> creatureRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> bodyOffset(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> headRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> tailRotation(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> creatureOffset(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> headOffset(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, float> handsTurn(0.0f, 0.0f, 0.0f);
    float bodyTurn = 0.0f;
    float glideLift = 0.0f;
    if (m_creature->isGliding())
        glideLift = m_creature->m_entityData.appearance.size[2] * 0.5f;
    // With faceAim the body turns from the facing direction (attackRotation) towards the acceleration:
    // the angle between them in the ground plane, in degrees, reversed when they point apart.
    if (m_creature->m_entityData.binaryToggles.faceAim) {
        float pushSquared = m_creature->m_entityData.acceleration[0] * m_creature->m_entityData.acceleration[0] +
                            m_creature->m_entityData.acceleration[1] * m_creature->m_entityData.acceleration[1];
        if (pushSquared > 5.0f) {
            float facingSquared =
                m_creature->m_entityData.attackRotation[0] * m_creature->m_entityData.attackRotation[0] +
                m_creature->m_entityData.attackRotation[1] * m_creature->m_entityData.attackRotation[1];
            if (facingSquared > 0.0f) {
                float pushScale = 1.0f / sqrtf(pushSquared);
                float pushX = m_creature->m_entityData.acceleration[0] * pushScale;
                float pushY = m_creature->m_entityData.acceleration[1] * pushScale;
                float facingScale = 1.0f / sqrtf(facingSquared);
                float facingX = m_creature->m_entityData.attackRotation[0] * facingScale;
                float facingY = m_creature->m_entityData.attackRotation[1] * facingScale;
                float sine = facingX * pushY - facingY * pushX;
                if (sine < -1.0f)
                    sine = -1.0f;
                else if (sine > 1.0f)
                    sine = 1.0f;
                bodyTurn = (float)(asinf(sine) * 57.29577951308232);
                if (facingY * pushY + facingX * pushX < -0.2f)
                    bodyTurn = -bodyTurn;
            }
        }
        // Patch 712 (the player: "A LOT of enemies look really wonky when they walk backwards. Their body tilts to the
        // side and their leg goes out of place and it looks really broken. The crocodile was one of them"): this
        // turn was made for a traveler strafing on two legs. On a four-legged body it swung the hind legs out
        // round the middle and bent the trunk half as far, and Nova's enemies back off and circle far more than
        // Alpha's did. A four-legged body now keeps its line (its legs still step), and any other creature that is
        // not a traveler turns its hips at most a little.
        if (m_creature->m_entityData.hostilityType != HostilityPlayer) {
            if (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))
                bodyTurn = 0.0f;
            else
                bodyTurn = bodyTurn > 28.0f ? 28.0f : bodyTurn < -28.0f ? -28.0f : bodyTurn;
        }
    }

    // --- The feet's part of the walk cycle --- The swing of each foot about the x axis in degrees
    // (the left forwards while the right is back), the feet's roll and how far each is lifted.
    float footRoll = (float)((swing * 0.0f * 80.0f) / 3.141592653589793);
    float leftFootSwing = (float)((swing * 180.0f) / 3.141592653589793);
    float rightFootSwing = -leftFootSwing;
    if (leftFootSwing > 0.0f)
        leftFootSwing *= 1.5f;
    if (rightFootSwing > 0.0f)
        rightFootSwing *= 1.5f;
    float leftFootLift = m_creature->m_walkAmplitude * 4.0f * cycle;
    float rightFootLift = (1.0f - cycle) * (m_creature->m_walkAmplitude * 4.0f);
    if ((m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) &&
        !(m_creature->m_entityData.flags & (1 << CreatureFlagOnGround))) {
        leftFootLift = 0.0f;
        rightFootLift = 0.0f;
    }
    if (0.0f > leftFootSwing)
        leftFootSwing *= 1.5f;
    if (0.0f > rightFootSwing)
        rightFootSwing *= 1.5f;
    // Riding a pet (not as a hostility-5 creature): the legs spread.
    if (m_creature->m_petId != 0 && m_creature->m_entityData.hostilityType != HostilityPet) {
        footRoll = 10.0f;
        leftFootSwing = 20.0f;
        rightFootSwing = 20.0f;
    }
    // Sitting, eating, riding, sailing: the legs forward.
    if (m_animation == AnimationSit || m_animation == AnimationEat || m_animation == AnimationRide ||
        m_animation == AnimationSailBoat) {
        footRoll = 10.0f;
        leftFootSwing = 40.0f;
        rightFootSwing = 40.0f;
    }
    if (m_animation == AnimationSleep) {
        leftFootSwing = -10.0f;
        rightFootSwing = -10.0f;
    }

    // --- The hands' resting places --- A four-legged creature keeps its hands (front feet) where the
    // appearance puts them; the others swing them along the walk, raised a little with the cycle.
    plasma::Vector<3, float> leftHandPosition;
    plasma::Vector<3, float> rightHandPosition;
    if (sabreBody || (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))) {
        leftHandPosition = plasma::Vector<3, float>(-joints.handsPosition[0],
                                                    joints.handsPosition[1],
                                                    joints.handsPosition[2]);
        rightHandPosition = joints.handsPosition;
    } else {
        float reach = joints.handsPosition[0] * m_creature->m_walkAmplitude +
                      joints.handsPosition[0];
        float across = -(cosf(armSwing) * reach);
        float along = -(sinf(armSwing) * reach);
        leftHandPosition = plasma::Vector<3, float>(across, along,
                                                    joints.handsPosition[2] - 4.1f +
                                                        m_creature->m_walkAmplitude * 6.0f);
        rightHandPosition = plasma::Vector<3, float>(-across, -along,
                                                     joints.handsPosition[2] - 4.1f +
                                                         m_creature->m_walkAmplitude * 6.0f);
        leftHandPosition[1] = joints.handsPosition[1] + leftHandPosition[1];
        rightHandPosition[1] = joints.handsPosition[1] + rightHandPosition[1];
    }
    leftHandPosition[1] = 2.1f - m_creature->m_walkAmplitude * 5.0f + leftHandPosition[1];
    rightHandPosition[1] = 2.1f - m_creature->m_walkAmplitude * 5.0f + rightHandPosition[1];
    if (fieldSeat) {
        leftHandPosition += plasma::Vector<3, float>(-fieldSeat->hand[0], fieldSeat->hand[1],
                                                     fieldSeat->hand[2] - fieldSeat->drop);
        rightHandPosition += plasma::Vector<3, float>(fieldSeat->hand[0], fieldSeat->hand[1],
                                                      fieldSeat->hand[2] - fieldSeat->drop);
    }
    // On a pet the hands hold the reins: closer together and forwards.
    if (m_creature->m_petId != 0) {
        leftHandPosition[1] += 2.0f;
        rightHandPosition[1] += 2.0f;
        leftHandPosition[0] *= 0.5f;
        rightHandPosition[0] *= 0.5f;
    }
    // The shoulders' places, halfway between each hand and the top of the body (drawn with the
    // shoulder model).
    plasma::Vector<3, float> leftShoulderPosition(
        (joints.handsPosition[0] * -0.3f + leftHandPosition[0]) * 0.5f,
        (leftHandPosition[1] - 8.0f) * 0.5f,
        (leftHandPosition[2] + (joints.handsPosition[2] + 12.0f)) * 0.5f);
    leftShoulderPosition[1] *= 0.5f;
    plasma::Vector<3, float> rightShoulderPosition(
        (joints.handsPosition[0] * 0.3f + rightHandPosition[0]) * 0.5f,
        (rightHandPosition[1] - 8.0f) * 0.5f,
        (rightHandPosition[2] + (joints.handsPosition[2] + 12.0f)) * 0.5f);
    rightShoulderPosition[1] *= 0.5;
    plasma::Vector<3, float> leftFootPosition(-joints.feetPosition[0],
                                              joints.feetPosition[1],
                                              joints.feetPosition[2]);
    plasma::Vector<3, float> rightFootPosition = joints.feetPosition;
    plasma::Vector<3, float> tailPosition = sabreBody?joints.tailPosition:m_creature->m_entityData.appearance.tailPosition;
    if (fieldSeat) {
        leftFootPosition += plasma::Vector<3, float>(-fieldSeat->foot[0], fieldSeat->foot[1], fieldSeat->foot[2]);
        rightFootPosition += plasma::Vector<3, float>(fieldSeat->foot[0], fieldSeat->foot[1], fieldSeat->foot[2]);
        tailPosition += plasma::Vector<3, float>(fieldSeat->tail[0], fieldSeat->tail[1], fieldSeat->tail[2]);
    }
    // Arrows in the left hand are drawn on the back, not in the hand.
    Sprite *arrowsSprite = 0;
    if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon &&
        m_creature->m_entityData.equipment.weaponLeft.id == WeaponArrows) {
        arrowsSprite = spriteManager->itemSprite(&m_creature->m_entityData.equipment.weaponLeft);
        m_leftWeaponSprite = 0;
    }

    float feetTurn = 0.0f;          // added to both feet's swing (a kick)
    bool leftFootTurnedOut = false; // the left foot turned out 60 degrees (a stance)
    float blendRate =
        0.01f; // how fast the pose follows the target (per millisecond) Sneaking: crouched, the head held up, the
    // hands raised (more while attacking).
    if (m_creature->m_entityData.binaryToggles.sneaking) {
        creatureRotation = plasma::Vector<3, float>(-70.0f, 0.0f, 0.0f);
        creatureOffset[2] =
            (m_creature->m_entityData.appearance.size[1] - m_creature->m_entityData.appearance.size[2]) * 0.5f;
        headRotation[0] = 70.0f;
        leftHandOffset = plasma::Vector<3, float>(0.0f, 3.0f, 1.0f);
        rightHandOffset = plasma::Vector<3, float>(0.0f, 3.0f, 1.0f);
        headOffset = plasma::Vector<3, float>(0.0f, -1.0f, 0.0f);
        if (m_creature->m_entityData.equipment.weaponRight.id == WeaponCrossbow)
            rightHandOffset[1] = 11.0f;
        leftFootSwing = -20.0f;
        rightFootSwing = -20.0f;
        if (m_creature->m_entityData.currentAbility != AbilityNone &&
            m_creature->m_entityData.timeSinceAbility < m_creature->attackDuration()) {
            leftHandOffset += plasma::Vector<3, float>(0.0f, -5.0f, 6.0f);
            rightHandOffset += plasma::Vector<3, float>(0.0f, -5.0f, 6.0f);
        }
    }

    // The animation switch computes the target pose. Case comments describe the pose and the abilities that select it.
    const auto &vigilActor=m_creature->m_entityData;
    const bool vigilFlask=vigil::drawingCampaign && vigilActor.currentAbility==AbilityDrink &&
        (vigil::flask(vigilActor.actionItem,false) || vigil::flask(vigilActor.actionItem,true));
    bool pairedStrike=false;
    float jawGape = 0.f;   // patch 712: a crocodile's mouth, in degrees (FoeJaw.h)
    const auto &cast=m_creature->m_journey;
    int attackClock=m_animationTime;
    const bool chargingArt=cast.pose==journey::Windup;
    const auto chargedMotion = m_skillPoseLength<=0 && cast.poseMs>0 && m_animation!=AnimationActionLocked
        ? attack_motion::journeyProfile(chargingArt ? cast.windupArt : cast.pose, chargingArt,
              cast.poseLength-cast.poseMs, cast.poseLength, attackClock)
        : attack_motion::Profile{};
    const auto attackMotion = chargedMotion ? chargedMotion : attack_motion::profile(m_animation);
    bool attackTrail = false;
    using BladeMove=warrior_blades::Move;
    const auto blades=m_skillPoseLength<=0 && !attackMotion ? warriorMotion(vigilActor,m_animation) : BladeMove::None;
    const bool warriorPair=blades!=BladeMove::None &&
        (blades==BladeMove::Brace || m_animationTime<m_creature->attackDuration());
    const bool crabJab=crab_strike::large(denActor) && crab_strike::jab(ability) &&
        (m_animation==AnimationLeftStab || m_animation==AnimationRightStab) && denActor.stunTime<=0;
    bool clawAim=crabJab;
    if(crabJab) {
        // Lift the striking pincer, plant the opposite foot and scoop down.
        // Both contact poses are in the same local frame as the host strike.
        const auto claw=crab_strike::contact(denActor,ability);
        const auto move=crab_strike::motion(float(m_animationTime),float(m_creature->anticipationTime()),
            float(m_creature->strikeTime()),float(m_creature->attackDuration()));
        const bool left=ability==AbilityLeftStab;
        const float sign=left?-1.f:1.f;
        const float unit=11.2f/denActor.appearance.size[0];
        const auto &rest=left?leftHandPosition:rightHandPosition;
        auto &active=left?leftHandOffset:rightHandOffset;
        auto &brace=left?rightHandOffset:leftHandOffset;
        bodyOffset[1]=1.75f*move.hit-.9f*move.draw;
        bodyOffset[2]=.55f*move.draw-.8f*move.hit;
        bodyRotation[2]=-sign*(16.f*move.draw-9.f*move.recoil);
        bodyRotation[0]=5.f*move.draw;
        const plasma::Vector<3,float> closing(claw.side*unit,claw.forward*unit,claw.z*unit);
        active=(closing-rest-bodyOffset)*move.hit;
        active[0]+=sign*(2.6f*move.draw-1.f*move.recoil);
        active[1]+=1.1f*move.recoil-2.4f*move.draw;
        active[2]+=2.8f*move.draw-1.2f*move.recoil;
        brace={-sign*1.4f*move.hit,1.7f*move.draw-1.4f*move.hit,-1.2f*move.hit};
        rightHandRotation=joints.handsRotation;
        leftHandRotation={joints.handsRotation[0],-joints.handsRotation[1],-joints.handsRotation[2]};
        auto &pinch=left?leftHandRotation:rightHandRotation;
        pinch[0]+=13.f*move.draw-24.f*move.hit;
        pinch[2]+=sign*(24.f*move.hit-19.f*move.draw);
        headRotation[0]-=10.f*move.hit;
        (left?rightFootSwing:leftFootSwing)-=12.f*move.draw;
        blendRate=.035f+.095f*move.hit;
    } else if(warriorPair) {
        const bool mirror=ability==combo::SweepRight || ability==combo::SpinLeft;
        const auto pose=warrior_blades::sample(blades,mirror,float(m_animationTime),
            float(m_creature->anticipationTime()),float(m_creature->strikeTime()),float(m_creature->attackDuration()));
        const auto &k=pose.key;
        pairedStrike=true;
        attackTrail=pose.trail;
        rightHandOffset=plasma::Vector<3,float>(k.right.x,k.right.y,k.right.z)-rightHandPosition;
        leftHandOffset=plasma::Vector<3,float>(k.left.x,k.left.y,k.left.z)-leftHandPosition;
        rightHandRotation={k.right.pitch,k.right.roll,k.right.yaw};
        leftHandRotation={k.left.pitch,k.left.roll,k.left.yaw};
        bodyRotation={k.pitch,k.bank,k.twist};
        bodyOffset[2]+=k.sink;
        creatureRotation={0.f,0.f,pose.turn};
        creatureOffset[1]+=k.forward;
        headRotation[0]-=.43f*k.pitch;
        headRotation[2]+=.35f*k.twist;

        // Start by following the actual last visible pose, including a
        // cancelled air move. Tighten the blend as the edges reach speed.
        blendRate=.009f+.12f*pose.entry*pose.entry;
        float stride=m_novaSwing.sinceMs<100?m_novaSwing.stride:0.f;
        blend(stride,k.stride,milliseconds,(std::min)(blendRate,.035f));
        if(milliseconds>0) {
            m_novaSwing.stride=stride;
            m_novaSwing.sinceMs=0;
            m_novaSwing.move=-1;
        }
        rightFootPosition[1]+=stride; leftFootPosition[1]-=stride;
        const float catchFoot=blades==BladeMove::Land?1.f-pose.entry:0.f;
        const float rightKnee=k.tuckRight+catchFoot;
        const float leftKnee=k.tuckLeft+catchFoot;
        rightFootLift+=rightKnee; leftFootLift+=leftKnee;
        rightFootSwing+=9.f*rightKnee-4.f*leftKnee;
        leftFootSwing+=9.f*leftKnee-4.f*rightKnee;
    } else if (attackMotion) {
        const auto &gear = m_creature->m_entityData.equipment;
        const bool right = gear.weaponRight.id == WeaponBow || gear.weaponRight.id == WeaponCrossbow;
        const auto &bow = right ? gear.weaponRight : gear.weaponLeft;
        const auto pose = attack_motion::sample(attackMotion, attackClock,
            m_creature->hasTwoHandedWeapon(), right, bow.id == WeaponCrossbow, chargedMotion ? 0 : m_animation);
        const float w = pose.weight;
        rightHandOffset = (pose.right - rightHandPosition) * w;
        leftHandOffset = (pose.left - leftHandPosition) * w;
        rightHandRotation = pose.wrist * w;
        leftHandRotation = pose.off * w;
        if (pose.grip) {
            leftShoulderPosition[1] += 10.f*w;
            leftShoulderPosition[2] -= 4.f*w;
        }
        if (pose.arrow && bow.category == ItemCategoryWeapon && bow.id == WeaponBow)
            (right ? m_leftWeaponSprite : m_rightWeaponSprite) = spriteManager->sprite(SpriteArrow);
        bodyRotation[2] += pose.twist*w;
        bodyRotation[0] += pose.lean*w;
        headRotation[2] -= .55f*pose.twist*w;
        headRotation[0] -= .4f*pose.lean*w;
        bodyOffset[2] += pose.dip*w;
        // Whole turns finish on an integer revolution. Fading that angle would rewind the spin.
        creatureRotation[2] += pose.turn * (attackMotion.action == attack_motion::Action::Spin ? 1.f : w);
        creatureRotation[1] += pose.bank*w;
        rightFootPosition[1] += 2.6f*pose.stride*w;
        leftFootPosition[1] -= 2.6f*pose.stride*w;
        rightFootLift += pose.lift*w;
        leftFootLift += .6f*pose.lift*w;
        pairedStrike = pose.grip || pose.trail;
        attackTrail = pose.trail;
        blendRate = .095f;
    } else switch (m_animation) {
    case AnimationSit: // sitting (AbilitySit; AnimationSit)
        creatureOffset[2] = -0.14f;
        bodyRotation[0] = 10.0f;
        leftHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 0.0f);
        rightHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 0.0f);
        headOffset = plasma::Vector<3, float>(0.0f, 2.0f, -2.0f);
        break;
    case AnimationPresentItem: // ability 109: holding sprite 2566 up for five seconds (AnimationPresentItem)
        if (m_animationTime < 5000) {
            bodyRotation[0] = 20.0f;
            headRotation[0] = 30.0f;
            leftHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 16.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 16.0f);
        }
        break;
    case AnimationRide: // ability 106: riding the mount (AnimationRide)
        if (mount) {
            creatureOffset[1] -= 0.25f;
            creatureOffset[2] =
                mount->m_entityData.appearance.size[2] * 0.75f + leftFootLift * 0.3f + creatureOffset[2];
            creatureOffset += riderOffset(mount->m_entityData.race);
            if (mount->m_entityData.race == RaceAlpaca || mount->m_entityData.race == RaceBrownAlpaca)
                creatureOffset[2] -= 0.75f;
            glideLift = -creatureOffset[2];
        }
        bodyRotation[0] = 20.0f;
        leftHandOffset = plasma::Vector<3, float>(4.0f, 6.0f, -3.0f);
        rightHandOffset = plasma::Vector<3, float>(-4.0f, 6.0f, -3.0f);
        headOffset = plasma::Vector<3, float>(0.0f, 2.0f, -2.0f);
        leftHandRotation = plasma::Vector<3, float>(60.0f, 90.0f, 60.0f);
        rightHandRotation = plasma::Vector<3, float>(60.0f, -90.0f, -60.0f);
        break;
    case AnimationSailBoat: // ability 107: sailing (AnimationSailBoat)
        bodyRotation[0] = 20.0f;
        creatureOffset[2] += 1.25f;
        creatureRotation[2] = -50.0f;
        leftHandOffset = plasma::Vector<3, float>(4.0f, 6.0f, -3.0f);
        rightHandOffset = plasma::Vector<3, float>(-4.0f, 6.0f, -3.0f);
        headOffset = plasma::Vector<3, float>(0.0f, 1.0f, 0.0f);
        headRotation = plasma::Vector<3, float>(0.0f, 0.0f, 30.0f);
        leftHandRotation = plasma::Vector<3, float>(60.0f, 90.0f, 60.0f);
        rightHandRotation = plasma::Vector<3, float>(60.0f, -90.0f, -60.0f);
        break;
    case AnimationSleep:
        if(m_creature->m_entityData.questZone[2]==(legends::Tag|legends::Dragon)) {
            const float breath=.5f+.5f*std::cos(m_animationTime*(6.2831853f/5200.f));
            creatureOffset[2]=-.42f+.07f*breath;
            bodyRotation[0]=-5.f+1.6f*breath;
            headOffset={-2.f,-2.f,-3.f+breath*.4f};headRotation={-16.f,5.f,22.f};
            tailRotation={4.f,0.f,-26.f};
            leftHandOffset={1.5f,-1.5f,1.5f};rightHandOffset={-1.5f,-1.5f,1.5f};
            leftFootSwing=rightFootSwing=18.f;
            break;
        }
        // 2.2.225 (the player: sleeping horses lay face-down): a four-legged sleeper rolls onto its side
        // about its long axis, legs out to one side and the head laid down, breathing slowly. The pitch
        // the travelers' pose below uses stood a horse on its nose.
        if ((m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped)) &&
            !downed::isDowned(*m_creature)) {
            const auto &size = m_creature->m_entityData.appearance.size;
            const float breath = .5f + .5f * std::cos(m_animationTime * (6.2831853f / 4200.f));
            creatureRotation = plasma::Vector<3, float>(0.0f, 84.0f, 0.0f);
            creatureOffset[2] = (size[0] - size[2]) * 0.5f - 0.05f;
            bodyRotation[0] = 1.5f * breath;
            headRotation = plasma::Vector<3, float>(-8.0f, 0.0f, 0.0f);
            tailRotation = plasma::Vector<3, float>(0.0f, 0.0f, 12.0f);
            leftFootSwing = rightFootSwing = 14.0f;
            break;
        }
        // Sleeping travelers lie on their backs.
        creatureRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f);
        headRotation[0] = 20.0f;
        creatureOffset[2] =
            (m_creature->m_entityData.appearance.size[1] - m_creature->m_entityData.appearance.size[2]) * 0.5f - 0.15f;
        headOffset = plasma::Vector<3, float>(0.0f, -1.0f, 0.0f);
        leftHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 3.0f);
        rightHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 3.0f);
        if (downed::isDowned(*m_creature)) {
            // 2.2.15: downed, not asleep (PartyDowned.h): half turned onto one side, the head
            // raised, one hand pressed to the wound and the other reaching, breathing hard.
            const float breath = .5f + .5f * std::cos(m_animationTime * (6.2831853f / 1150.f));
            const float reach = .5f + .5f * std::cos(m_animationTime * (6.2831853f / 3700.f));
            creatureRotation[1] = 16.0f + 3.0f * breath;
            bodyRotation[0] = 2.5f * breath;
            headRotation[0] = 34.0f + 6.0f * breath;
            headRotation[2] = -12.0f;
            rightHandOffset = plasma::Vector<3, float>(1.5f, 1.0f, 1.0f + .6f * breath);
            leftHandOffset = plasma::Vector<3, float>(-1.0f, 1.5f + 2.5f * reach, 3.5f);
        }
        break;
    case AnimationEat: // eating (AbilityEat; AnimationEat): seated, then as drinking
        creatureOffset[2] = -0.14f;
        bodyRotation[0] = 10.0f;
        leftHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 0.0f);
        rightHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 0.0f);
        headOffset = plasma::Vector<3, float>(0.0f, 2.0f, -2.0f);
        // Fall through
    case AnimationDrink: // drinking (AbilityDrink; AnimationDrink): the item to the mouth while its cooldown runs
        if (m_creature->m_entityData.timeSinceAbility < m_creature->m_entityData.actionItem.cooldown()) {
            const int dose=remedies::index(m_creature->m_entityData.actionItem);
            const float serving=(dose>=0)?float(m_creature->m_entityData.timeSinceAbility)/remedies::doses[dose].drinkMs:0.f;
            if(dose==25) {
                // Press the roll against the opposite palm, draw its end tight, then release it.
                const float pull=sinf(serving*3.141593f), wrap=sinf(serving*12.56637f);
                headRotation[0]=-15.f*pull;bodyRotation[2]=-7.f*pull;
                leftHandOffset={2.f,5.f,1.5f+pull};rightHandOffset={-1.f+wrap*2.f,6.5f,2.f+2.f*pull};
                leftHandRotation[0]=12.f;rightHandRotation[0]=19.f+wrap*12.f;break;
            }
            if(dose>=29 && dose<remedies::FirstElixir) { // a brewed potion (patch 748) is a bottle, tipped as Alpha tips one
                // Support the open cup from beneath, raising it without inverting the contents.
                const float lift=sinf(serving*3.141593f);
                headRotation[0]=11.f*lift;bodyRotation[0]=3.f*lift;
                leftHandOffset={1.5f,5.5f,2.f+5.f*lift};rightHandOffset={-1.f,5.f,1.5f+4.5f*lift};
                leftHandRotation[0]=12.f+24.f*lift;rightHandRotation[0]=14.f+20.f*lift;break;
            }
            headRotation = plasma::Vector<3, float>(cosf(m_animationTime * 0.02f) * 5.0f + 45.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(10.0f, 0.0f, 0.0f);
            creatureRotation = plasma::Vector<3, float>(10.0f, 0.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(1.0f, 7.0f, 8.0f);
            rightHandOffset = plasma::Vector<3, float>(-1.0f, 7.0f, 8.0f);
            leftHandRotation = plasma::Vector<3, float>(100.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(100.0f, 0.0f, 0.0f);
        }
        break;
    case AnimationOfferPetFood: // ability 82: holding out the pet food (AnimationOfferPetFood)
        bodyRotation = plasma::Vector<3, float>(-30.0f, 0.0f, 0.0f);
        leftHandOffset = plasma::Vector<3, float>(4.0f, 6.0f, 6.0f);
        rightHandOffset = plasma::Vector<3, float>(-4.0f, 6.0f, 6.0f);
        bodyOffset[1] = 3.0f;
        break;
    case AnimationSneak: // sneaking (AbilitySneak; AnimationSneak): crouched while moving
        if (combat_moves::crawling(*m_creature)) {
            // 2.2.16: the crawl (Alt + Ctrl): low over the ground on hands and knees, after Alpha's
            // prone aim (toggle bit 10 above) but less flat; the head up to see ahead.
            const bool creeping = m_creature->m_entityData.acceleration.squaredLength() > 0.0f;
            creatureRotation[0] = creeping ? -52.0f : -46.0f;
            creatureOffset[2] =
                (m_creature->m_entityData.appearance.size[1] - m_creature->m_entityData.appearance.size[2]) * 0.38f;
            headRotation[0] = creeping ? 48.0f : 42.0f;
            headOffset = plasma::Vector<3, float>(0.0f, -1.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(0.0f, 5.0f, -2.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 5.0f, -2.0f);
            leftHandRotation[0] = -40.0f;
            rightHandRotation[0] = -40.0f;
            leftFootSwing = -25.0f + leftFootSwing * 0.5f; // the knees still shuffle
            rightFootSwing = -25.0f + rightFootSwing * 0.5f;
            break;
        }
        if (m_creature->m_entityData.acceleration.squaredLength() > 0.0f) {
            creatureRotation[0] = 20.0f;
            bodyRotation[0] = -10.0f;
            headRotation[0] = -20.0f;
            leftHandRotation[0] = -20.0f;
            leftHandOffset[1] += 4.0f;
            rightHandRotation[0] = -20.0f;
            rightHandOffset[1] += 4.0f;
            feetTurn = -40.0f;
            leftFootPosition[2] += 3.0f;
            rightFootPosition[2] += 3.0f;
            rightFootPosition[1] += 4.0f;
            leftFootPosition[1] += 4.0f;
        } else {
            // 2.2.15: standing still while sneaking (the sneak key): a low, ready stance.
            creatureRotation[0] = 8.0f;
            bodyRotation[0] = -6.0f;
            headRotation[0] = -8.0f;
            leftHandOffset[1] += 2.0f;
            rightHandOffset[1] += 2.0f;
        }
        break;
    case AnimationDiveBite: // ability 51: a forward roll (AnimationDiveBite)
        if (m_animationTime < m_creature->anticipationTime())
            creatureRotation[0] = -30.0f;
        else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime())
            creatureRotation[0] = 120.0f;
        break;
    case AnimationHeadbutt: // AbilityHeadbutt (AnimationHeadbutt)
        if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2) {
            headRotation = plasma::Vector<3, float>(-30.0f, 10.0f, 90.0f);
            bodyRotation = plasma::Vector<3, float>(0.0f, 0.0f, 60.0f);
            headOffset = plasma::Vector<3, float>(-3.0f, -2.0f, 0.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            headRotation = plasma::Vector<3, float>(30.0f, -10.0f, -30.0f);
            bodyRotation = plasma::Vector<3, float>(10.0f, 0.0f, -20.0f);
            headOffset = plasma::Vector<3, float>(3.0f, 0.0f, 2.0f);
        }
        break;
    case AnimationHornCharge: // ability 69 (AnimationHornCharge)
        if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2) {
            headRotation = plasma::Vector<3, float>(-70.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(-10.0f, 0.0f, 0.0f);
            headOffset = plasma::Vector<3, float>(0.0f, -3.0f, -1.0f);
            leftHandRotation[0] = 20.0f;
            rightHandRotation[0] = 20.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            headRotation = plasma::Vector<3, float>(50.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(20.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, -3.0f, 1.0f);
            headOffset = plasma::Vector<3, float>(0.0f, 0.0f, 2.0f);
            rightHandRotation[0] = -20.0f;
            leftHandRotation[0] = -20.0f;
            tailRotation = plasma::Vector<3, float>(-10.0f, 0.0f, 0.0f);
        }
        break;
    case AnimationStomp: // ability 74 (AnimationStomp)
        if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2) {
            headRotation = plasma::Vector<3, float>(-20.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(50.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, -2.0f, 2.0f);
            headOffset = plasma::Vector<3, float>(0.0f, -6.0f, -2.0f);
            leftHandRotation[0] = 20.0f;
            rightHandRotation[0] = 30.0f;
            tailRotation = plasma::Vector<3, float>(-50.0f, 0.0f, 0.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            headRotation = plasma::Vector<3, float>(-10.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            headOffset = plasma::Vector<3, float>(0.0f, 0.0f, 1.0f);
            leftHandRotation[0] = 0.0f;
            rightHandRotation[0] = 0.0f;
            blendRate = 0.02f;
        }
        break;
    case AnimationClawStrike: // ability 75 (AnimationClawStrike)
    case AnimationEatPetFood: // AbilityPetFood (AnimationEatPetFood)
        // Patch 712: a crocodile bites with its jaws (FoeJaw.h). It draws back and lifts its head as the mouth
        // gapes, drives forward low as the jaws snap shut, shakes what it holds, and settles; it does not rear.
        if (m_animation == AnimationClawStrike && m_creature->m_entityData.race == RaceCrocodile) {
            const int windup = m_creature->anticipationTime(), strike = m_creature->strikeTime();
            jawGape = foe_jaw::gape(m_animationTime, windup, strike);
            if (m_animationTime < windup) {
                headRotation = plasma::Vector<3, float>(24.0f, 0.0f, 0.0f);
                bodyRotation = plasma::Vector<3, float>(-6.0f, 0.0f, 0.0f);
                bodyOffset = plasma::Vector<3, float>(0.0f, -2.0f, 0.0f);
                headOffset = plasma::Vector<3, float>(0.0f, -0.5f, 0.5f);
                tailRotation = plasma::Vector<3, float>(10.0f, 0.0f, 18.0f);
                blendRate = 0.012f;
            } else if (m_animationTime < windup + strike / 3) {
                headRotation = plasma::Vector<3, float>(-6.0f, 0.0f, 0.0f);
                bodyRotation = plasma::Vector<3, float>(4.0f, 0.0f, 0.0f);
                bodyOffset = plasma::Vector<3, float>(0.0f, 4.0f, 0.0f);
                headOffset = plasma::Vector<3, float>(0.0f, 1.5f, 0.0f);
                tailRotation = plasma::Vector<3, float>(-10.0f, 0.0f, -14.0f);
                blendRate = 0.03f;
            } else if (m_animationTime < windup + strike) {
                const bool left = ((m_animationTime - windup) * 3 / (strike > 0 ? strike : 1)) & 1;
                headRotation = plasma::Vector<3, float>(-4.0f, 0.0f, left ? 14.0f : -14.0f);
                bodyOffset = plasma::Vector<3, float>(0.0f, 3.0f, 0.0f);
                headOffset = plasma::Vector<3, float>(0.0f, 1.0f, 0.0f);
                tailRotation = plasma::Vector<3, float>(0.0f, 0.0f, left ? -16.0f : 16.0f);
                blendRate = 0.02f;
            } else if (m_animationTime < m_creature->attackDuration()) {
                headRotation = plasma::Vector<3, float>(4.0f, 0.0f, 0.0f);
                bodyOffset = plasma::Vector<3, float>(0.0f, 1.0f, 0.0f);
            }
            break;
        }
        if (m_animationTime < m_creature->anticipationTime()) {
            headRotation = plasma::Vector<3, float>(10.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(-20.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, -1.0f, 0.0f);
            headOffset = plasma::Vector<3, float>(0.0f, 1.0f, 1.0f);
            leftHandRotation[0] = 20.0f;
            rightHandRotation[0] = 20.0f;
            leftHandOffset[2] = 2.0f;
            rightHandOffset[2] = 2.0f;
            tailRotation = plasma::Vector<3, float>(30.0f, 0.0f, 10.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 3) {
            headRotation = plasma::Vector<3, float>(-30.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(50.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, 0.0f, 1.0f);
            headOffset = plasma::Vector<3, float>(0.0f, -4.0f, 2.0f);
            leftHandRotation[0] = 60.0f;
            rightHandRotation[0] = 70.0f;
            tailRotation = plasma::Vector<3, float>(-30.0f, 0.0f, 0.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() * 2 / 3) {
            headRotation = plasma::Vector<3, float>(-30.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(40.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, 1.0f, 1.0f);
            headOffset = plasma::Vector<3, float>(0.0f, -2.0f, 2.0f);
            leftHandRotation[0] = 70.0f;
            rightHandRotation[0] = -30.0f;
            rightHandOffset = plasma::Vector<3, float>(0.0f, 3.0f, -2.0f);
            tailRotation = plasma::Vector<3, float>(-30.0f, 0.0f, -10.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            headRotation = plasma::Vector<3, float>(-30.0f, 0.0f, 0.0f);
            bodyRotation = plasma::Vector<3, float>(10.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, 1.0f, 1.0f);
            headOffset = plasma::Vector<3, float>(0.0f, -2.0f, 2.0f);
            leftHandRotation[0] = -30.0f;
            rightHandRotation[0] = -40.0f;
            leftHandOffset = plasma::Vector<3, float>(0.0f, 3.0f, -2.0f);
            tailRotation = plasma::Vector<3, float>(-30.0f, 0.0f, -10.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            headRotation = plasma::Vector<3, float>(10.0f, 0.0f, -10.0f);
            bodyRotation = plasma::Vector<3, float>(-20.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, 1.0f, 0.0f);
            headOffset = plasma::Vector<3, float>(0.0f, 1.0f, 1.0f);
            leftHandRotation[0] = 20.0f;
            rightHandRotation[0] = 20.0f;
            leftHandOffset[2] = 2.0f;
            rightHandOffset[2] = 2.0f;
            tailRotation = plasma::Vector<3, float>(30.0f, 0.0f, 10.0f);
        }
        break;
    case AnimationScream: // ability 73 (AnimationScream)
        if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2) {
            headRotation = plasma::Vector<3, float>(-10.0f, 10.0f, 30.0f);
            bodyRotation = plasma::Vector<3, float>(-10.0f, 0.0f, 0.0f);
            headOffset = plasma::Vector<3, float>(-3.0f, 0.0f, -1.0f);
            leftHandRotation[0] = 20.0f;
            rightHandRotation[0] = 20.0f;
            blendRate = 0.005f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            headRotation = plasma::Vector<3, float>(50.0f, 30.0f, 0.0f);
            if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime())
                headRotation[1] = -30.0f;
            bodyRotation = plasma::Vector<3, float>(30.0f, 0.0f, 0.0f);
            bodyOffset = plasma::Vector<3, float>(0.0f, -1.0f, 2.0f);
            headOffset = plasma::Vector<3, float>(0.0f, 0.0f, 2.0f);
            rightHandRotation[0] = -60.0f;
            blendRate = 0.005f;
            leftHandRotation[0] = -20.0f;
            tailRotation = plasma::Vector<3, float>(-20.0f, 0.0f, 0.0f);
        }
        break;
    case AnimationDashRight: // ability 78: a dash to the right with a spin (AnimationDashRight)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 10.0f;
            bodyRotation[1] = -30.0f;
            leftHandRotation[1] = 30.0f;
            rightHandRotation[1] = 30.0f;
            headRotation[2] = -60.0f;
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            leftHandRotation[1] = -80.0f;
            rightHandRotation[1] = -80.0f;
            creatureRotation[1] =
                (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime() * 360.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[1] = 30.0f;
            leftHandRotation[1] = -30.0f;
            rightHandRotation[1] = -30.0f;
        }
        break;
    case AnimationDashLeft: // ability 77: a dash to the left (AnimationDashLeft)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -10.0f;
            bodyRotation[1] = 30.0f;
            leftHandRotation[1] = -30.0f;
            rightHandRotation[1] = -30.0f;
            headRotation[2] = 60.0f;
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            leftHandRotation[1] = 80.0f;
            rightHandRotation[1] = 80.0f;
            creatureRotation[1] =
                (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime() * -360.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[1] = -30.0f;
            leftHandRotation[1] = 30.0f;
            rightHandRotation[1] = 30.0f;
        }
        break;
    case AnimationDashForward: // ability 76: a forward somersault (AnimationDashForward)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[0] = -10.0f;
            headRotation[0] = 10.0f;
            tailRotation[0] = -60.0f;
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            leftHandRotation[0] = 80.0f;
            rightHandRotation[0] = 80.0f;
            headRotation[0] = -60.0f;
            creatureRotation[0] =
                (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime() * -360.0f;
            headOffset = plasma::Vector<3, float>(0.0f, -3.0f, 0.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[0] = 20.0f;
            headRotation[0] = -10.0f;
            headOffset = plasma::Vector<3, float>(0.0f, -2.0f, 0.0f);
        }
        break;
    case AnimationTailStrike: // ability 70: a tail sweep, turning round (AnimationTailStrike)
        if (m_animationTime < m_creature->anticipationTime()) {
            creatureRotation[2] = 90.0f;
            blendRate = 0.002f;
            headRotation = plasma::Vector<3, float>(0.0f, 10.0f, -60.0f);
            tailRotation = plasma::Vector<3, float>(0.0f, 0.0f, -70.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            creatureRotation[2] = 200.0f;
            headRotation = plasma::Vector<3, float>(0.0f, -20.0f, 60.0f);
            headOffset = plasma::Vector<3, float>(-3.0f, 0.0f, -2.0f);
            tailRotation = plasma::Vector<3, float>(0.0f, 0.0f, 70.0f);
        }
        break;
    case AnimationShell: // abilities 71, 72: withdrawing into the shell (AnimationShell) The parts move into the chest over
        // the anticipation, vanish during the strike, and come out again over the hold.
        if (m_animationTime < m_creature->anticipationTime()) {
            float shellRetractionFraction = (float)m_animationTime / (float)m_creature->anticipationTime();
            headPosition[2] += (chestPosition[2] - 2.0f - headPosition[2]) * shellRetractionFraction;
            headPosition[0] += (chestPosition[0] - 0.0f - headPosition[0]) * shellRetractionFraction;
            headPosition[1] += (chestPosition[1] - 0.0f - headPosition[1]) * shellRetractionFraction;
            leftHandPosition[0] += (chestPosition[0] - leftHandPosition[0]) * shellRetractionFraction;
            leftHandPosition[2] += (chestPosition[2] - leftHandPosition[2]) * shellRetractionFraction;
            leftHandPosition[1] += (chestPosition[1] - leftHandPosition[1]) * shellRetractionFraction;
            rightHandPosition[0] += (chestPosition[0] - rightHandPosition[0]) * shellRetractionFraction;
            rightHandPosition[2] += (chestPosition[2] - rightHandPosition[2]) * shellRetractionFraction;
            rightHandPosition[1] += (chestPosition[1] - rightHandPosition[1]) * shellRetractionFraction;
            leftFootPosition[0] += (chestPosition[0] - leftFootPosition[0]) * shellRetractionFraction;
            leftFootPosition[2] += (chestPosition[2] - leftFootPosition[2]) * shellRetractionFraction;
            leftFootPosition[1] += (chestPosition[1] - leftFootPosition[1]) * shellRetractionFraction;
            rightFootPosition[1] += shellRetractionFraction * (chestPosition[1] - rightFootPosition[1]);
            rightFootPosition[2] += shellRetractionFraction * (chestPosition[2] - rightFootPosition[2]);
            rightFootPosition[0] += (chestPosition[0] - rightFootPosition[0]) * shellRetractionFraction;
            tailPosition[0] += shellRetractionFraction * (chestPosition[0] + 0.0f - tailPosition[0]);
            tailPosition[1] += shellRetractionFraction * (chestPosition[1] + 4.0f - tailPosition[1]);
            tailPosition[2] += shellRetractionFraction * (chestPosition[2] + 4.0f - tailPosition[2]);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            m_headSprite = 0;
            m_handsSprite = 0;
            m_feetSprite = 0;
            m_tailSprite = 0;
            bodyOffset = plasma::Vector<3, float>(0.0f, 0.0f, -3.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            float shellRetractionFraction =
                1.0f - (float)(m_animationTime - m_creature->anticipationTime() - m_creature->strikeTime()) /
                           (float)m_creature->holdTime();
            headPosition[0] += shellRetractionFraction * (chestPosition[0] - 0.0f - headPosition[0]);
            headPosition[2] += shellRetractionFraction * (chestPosition[2] - 2.0f - headPosition[2]);
            headPosition[1] += shellRetractionFraction * (chestPosition[1] - 0.0f - headPosition[1]);
            leftHandPosition[0] += shellRetractionFraction * (chestPosition[0] - leftHandPosition[0]);
            leftHandPosition[1] += shellRetractionFraction * (chestPosition[1] - leftHandPosition[1]);
            leftHandPosition[2] += shellRetractionFraction * (chestPosition[2] - leftHandPosition[2]);
            rightHandPosition[0] += shellRetractionFraction * (chestPosition[0] - rightHandPosition[0]);
            rightHandPosition[1] += shellRetractionFraction * (chestPosition[1] - rightHandPosition[1]);
            rightHandPosition[2] += shellRetractionFraction * (chestPosition[2] - rightHandPosition[2]);
            leftFootPosition[1] += (chestPosition[1] - leftFootPosition[1]) * shellRetractionFraction;
            leftFootPosition[2] += (chestPosition[2] - leftFootPosition[2]) * shellRetractionFraction;
            leftFootPosition[0] += (chestPosition[0] - leftFootPosition[0]) * shellRetractionFraction;
            rightFootPosition[1] += (chestPosition[1] - rightFootPosition[1]) * shellRetractionFraction;
            rightFootPosition[2] += (chestPosition[2] - rightFootPosition[2]) * shellRetractionFraction;
            rightFootPosition[0] += (chestPosition[0] - rightFootPosition[0]) * shellRetractionFraction;
            tailPosition[0] += (chestPosition[0] + 0.0f - tailPosition[0]) * shellRetractionFraction;
            tailPosition[1] += (chestPosition[1] + 4.0f - tailPosition[1]) * shellRetractionFraction;
            tailPosition[2] += (chestPosition[2] + 4.0f - tailPosition[2]) * shellRetractionFraction;
        }
        break;
    case AnimationTwoHandedSwing: // ability 67 (AnimationTwoHandedSwing): a swing that ends in a two-handed rest
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, 80.0f);
            bodyRotation[2] = -80.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -90.0f);
            bodyRotation[2] = 90.0f;
            leftFootTurnedOut = true;
            rightHandPosition[0] += 4.0f;
            leftFootPosition[1] -= 4.0f;
            rightFootPosition[1] += 4.0f;
            blendRate = 0.05f;
        } else {
            m_animation = AnimationNone;
            rightHandPosition[1] += 4.0f;
            rightHandPosition[0] -= 8.0f;
            leftHandPosition = rightHandPosition;
            rightHandRotation[0] = -60.0f;
            rightHandRotation[2] = 20.0f;
            bodyRotation[2] = -20.0f;
            leftHandPosition[0] -= 2.0f;
            leftHandPosition[2] -= 1.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
        }
        // Both hands on the weapon.
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] += 2.0f;
        leftShoulderPosition[1] += 10.0f;
        leftShoulderPosition[2] -= 4.0f;
        leftHandRotation = rightHandRotation;
        break;
    case AnimationCrush: // ability 59 (AnimationCrush): a two-handed overhead blow
        if (m_animationTime < m_creature->anticipationTime() / 2) {
            float raise = (float)m_animationTime / (float)(m_creature->anticipationTime() / 2);
            if (raise > 1.0f)
                raise = 1.0f;
            creatureRotation[0] = raise * 5.0f;
            bodyRotation[1] = raise * 10.0f;
            bodyRotation[2] = raise * -20.0f;
            rightHandRotation = (1.0f - raise) * plasma::Vector<3, float>(0.0f, 120.0f, 0.0f) +
                                raise * plasma::Vector<3, float>(60.0f, 60.0f, 60.0f);
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.005f;
            leftHandRotation = rightHandRotation;
        } else {
            float crushPoseBlendRate;
            if (m_creature->m_entityData.classType == ClassWarrior &&
                m_creature->m_entityData.specialization == SpecializationGuardian) {
                rightHandOffset = plasma::Vector<3, float>(2.0f, 7.0f, 4.0f);
                rightHandRotation = plasma::Vector<3, float>(0.0f, -60.0f, 0.0f);
                crushPoseBlendRate = 0.01f;
            } else {
                float fall = (float)(m_animationTime - m_creature->anticipationTime() / 2) /
                             (float)(m_creature->anticipationTime() / 2) * 1.5f;
                if (fall > 1.0f)
                    fall = 1.0f;
                creatureRotation[0] = 0.0f;
                bodyRotation[0] = 20.0f;
                bodyRotation[1] = 0.0f;
                bodyRotation[2] = 0.0f;
                rightHandRotation = (1.0f - fall) * plasma::Vector<3, float>(90.0f, 0.0f, 90.0f) +
                                    fall * plasma::Vector<3, float>(30.0f, 0.0f, 0.0f);
                rightHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + rightHandPosition[2];
                rightHandOffset = plasma::Vector<3, float>(-6.0f, 0.0f, fall * 16.0f);
                crushPoseBlendRate = 0.005f;
            }
            blendRate = crushPoseBlendRate;
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            leftHandRotation = rightHandRotation;
        }
        break;
    case AnimationTwoHandedSweep: // abilities 57, 60 (AnimationTwoHandedSweep): a two-handed sweep
        if (m_animationTime < m_creature->anticipationTime()) {
            float raise = (float)m_animationTime / (float)m_creature->anticipationTime() * 1.5f;
            if (raise > 1.0f)
                raise = 1.0f;
            creatureRotation[0] = raise * 10.0f + 5.0f;
            bodyRotation[0] = 10.0f;
            bodyRotation[1] = 10.0f;
            bodyRotation[2] = -60.0f;
            rightHandRotation = (1.0f - raise) * plasma::Vector<3, float>(90.0f, 0.0f, 90.0f) +
                                raise * plasma::Vector<3, float>(60.0f, 0.0f, 60.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, raise * 14.0f);
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.01f;
            leftHandRotation = rightHandRotation;
        } else if (m_animationTime < m_creature->attackDuration()) {
            float sweep = (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime();
            if (sweep > 1.0f)
                sweep = 1.0f;
            creatureRotation[0] = -10.0f;
            bodyRotation[1] = 10.0f;
            bodyRotation[2] = 60.0f;
            blendRate = 0.04f;
            rightHandRotation = plasma::Vector<3, float>(-70.0f, 0.0f, -60.0f);
            rightHandOffset =
                plasma::Vector<3, float>(0.0f, sinf((float)(sweep * 3.141592653589793 * 0.5)) * 2.0f, 0.0f);
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftHandPosition[1] -= 1.0f;
            leftHandRotation = rightHandRotation;
        } else {
            m_animation = AnimationNone;
            rightHandPosition[1] += 2.0f;
            rightHandPosition[2] += 3.0f;
            leftHandPosition = rightHandPosition;
            rightHandRotation[0] = 0.0f;
            rightHandRotation[1] = 20.0f;
            leftHandPosition[0] -= 3.0f;
            leftHandPosition[2] -= 3.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            leftHandRotation = rightHandRotation;
        }
        break;
    case AnimationTwoHandedSpin: // abilities 61, 66 (AnimationTwoHandedSpin): a two-handed spin, the hands turned by the aim
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        if (m_animationTime < m_creature->anticipationTime() / 2) {
            float raise = (float)m_animationTime / (float)(m_creature->anticipationTime() / 2);
            if (raise > 1.0f)
                raise = 1.0f;
            bodyRotation[1] = raise * 10.0f;
            bodyRotation[2] = raise * -80.0f;
            rightHandRotation = (1.0f - raise) * plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f) +
                                raise * plasma::Vector<3, float>(-90.0f, 90.0f, -30.0f);
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.01f;
        } else if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation = plasma::Vector<3, float>(10.0f, 0.0f, -90.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 110.0f, -20.0f);
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.01f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            creatureRotation[2] = 20.0f;
            bodyRotation[0] = 0.0f;
            bodyRotation[1] = 0.0f;
            bodyRotation[2] = 90.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 90.0f);
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.01f;
        } else {
            m_animation = AnimationNone;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftHandPosition[2] -= 1.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            rightHandRotation[1] = 90.0f;
            bodyRotation[2] = -80.0f;
            leftHandRotation = rightHandRotation;
        }
        {
            // One full turn over the strike.
            float turn = (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime();
            if (turn > 1.0f)
                turn = 1.0f;
            else if (0.0f > turn)
                turn = 0.0f;
            creatureRotation[2] = turn * 360.0f;
        }
        leftHandRotation = rightHandRotation;
        break;
    case AnimationGuardianCrushStrike: // ability 20, AbilityRangerKick (AnimationGuardianCrushStrike): a two-handed turn the other way
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        if (m_animationTime < m_creature->anticipationTime()) {
            creatureRotation[2] = 30.0f;
            bodyRotation[0] = 0.0f;
            bodyRotation[1] = 0.0f;
            bodyRotation[2] = 90.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, 90.0f);
            // Here the right hand joins the left, the other way from the strike below.
            rightHandPosition = leftHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.005f;
            leftHandRotation = rightHandRotation;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[0] = 0.0f;
            bodyRotation[1] = 0.0f;
            bodyRotation[2] = 0.0f;
            m_creature->anticipationTime(); // called and discarded in the code
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, 0.0f);
            if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime())
                creatureOffset[0] = 0.25f;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            float turn = (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime();
            if (turn > 1.0f)
                turn = 1.0f;
            creatureRotation[2] = turn * -360.0f;
            blendRate = 0.03f;
            leftHandRotation = rightHandRotation;
        } else {
            m_animation = AnimationNone;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftHandPosition[2] -= 1.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, 0.0f);
            bodyRotation[2] = 0.0f;
            leftHandRotation = rightHandRotation;
        }
        break;
    case AnimationTwoHandedThrust: // ability 58 (AnimationTwoHandedThrust): a two-handed thrust
        if (m_animationTime < m_creature->anticipationTime()) {
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(-5.0f, 8.0f, 0.0f);
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.005f;
            leftHandRotation = rightHandRotation;
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2) {
            creatureRotation = plasma::Vector<3, float>(10.0f, 0.0f, -10.0f);
            bodyRotation = plasma::Vector<3, float>(30.0f, 0.0f, -30.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandOffset = plasma::Vector<3, float>(-8.0f, -4.0f, 20.0f);
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.005f;
            leftHandRotation = rightHandRotation;
        } else if (m_animationTime < m_creature->attackDuration()) {
            creatureRotation[2] = -30.0f;
            bodyRotation = plasma::Vector<3, float>(0.0f, 20.0f, -60.0f);
            rightHandRotation = plasma::Vector<3, float>(70.0f, 0.0f, 90.0f);
            rightHandOffset = plasma::Vector<3, float>(5.0f, -2.0f, 0.0f);
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            blendRate = 0.02f;
            leftHandRotation = rightHandRotation;
        } else {
            m_animation = AnimationNone;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftHandPosition[2] -= 1.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            rightHandRotation[1] = 90.0f;
            bodyRotation[2] = -80.0f;
            leftHandRotation = rightHandRotation;
        }
        break;
    case AnimationSmash: // abilities 47, AbilitySmash (AnimationSmash): a leap and a blow from above
        if (500.0f > (float)m_animationTime) {
            float leap = (float)m_animationTime / 500.0f;
            if (leap > 1.0f)
                leap = 1.0f;
            if (m_creature->hasTwoHandedWeapon()) {
                rightHandRotation[0] = leap * 120.0f;
                rightHandOffset[1] = 0.0f;
                rightHandOffset[2] = 14.0f;
                rightHandOffset[0] = -rightHandPosition[0];
                leftHandOffset[1] = 0.0f;
                leftHandOffset[2] = 12.0f;
                leftHandOffset[0] = 2.0f - leftHandOffset[0];
            } else {
                rightHandOffset = plasma::Vector<3, float>(1.0f, 0.0f, 14.0f);
                leftHandOffset = plasma::Vector<3, float>(-1.0f, 0.0f, 14.0f);
                leftHandRotation[0] = -100.0f;
                rightHandRotation[0] = -100.0f;
            }
            float lean = leap * -40.0f;
            bodyRotation[0] = lean;
            feetTurn = leap * -50.0f;
            creatureRotation[0] = lean;
            // The intercept somersaults over the leap.
            if (m_creature->m_entityData.currentAbility == AbilityIntercept) {
                float somersault = (float)m_animationTime / 500.0f * 360.0f;
                if (somersault > 360.0f)
                    somersault = 360.0f;
                creatureRotation[0] = lean - somersault;
            }
            m_creature->m_walkAmplitude = 0.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            float land = (float)(m_animationTime - 500) / 500.0f * 2.0f;
            if (land > 1.0f)
                land = 1.0f;
            creatureRotation[0] = (1.0f - land) * -60.0f;
            bodyRotation[0] = -20.0f;
            rightHandRotation[0] = -70.0f;
            if (m_creature->hasTwoHandedWeapon()) {
                rightHandOffset[1] = 4.0f;
                rightHandOffset[2] = 0.0f;
                rightHandOffset[0] = -rightHandPosition[0];
                leftHandOffset[1] = 4.0f;
                leftHandOffset[2] = 0.0f;
                leftHandOffset[0] = 2.0f - leftHandOffset[0];
                blendRate = 0.1f;
            } else {
                rightHandOffset = plasma::Vector<3, float>(1.0f, 3.0f, 8.0f);
                leftHandOffset = plasma::Vector<3, float>(-1.0f, 3.0f, 8.0f);
                leftHandRotation[0] = -150.0f;
                rightHandRotation[0] = -150.0f;
                blendRate = 0.1f;
            }
        } else if (m_creature->hasTwoHandedWeapon()) {
            rightHandPosition[1] += 4.0f;
            rightHandPosition[0] -= 8.0f;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 2.0f;
            leftHandPosition[2] -= 1.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
            rightHandRotation[0] = -60.0f;
            rightHandRotation[2] = 20.0f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(1.0f, 3.0f, 2.0f);
            leftHandOffset = plasma::Vector<3, float>(-1.0f, 3.0f, 2.0f);
            leftHandRotation[0] = -250.0f;
            rightHandRotation[0] = -250.0f;
        }
        // A shield in the left hand stays turned to the front.
        if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon &&
            m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(-250.0f, -90.0f, 0.0f);
        break;
    case AnimationTwoHandedRest: // the two-handed rest (AnimationTwoHandedRest): the hands turned from the initial to the final aim
        if (m_animationTime < m_creature->attackDuration() / 2) {
            handsTurn = m_creature->m_entityData.initialHandsRotation;
            blendRate = 0.005f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            float restAimTransitionProgress =
                (float)(m_animationTime - m_creature->attackDuration() / 2) / (float)(m_creature->attackDuration() / 2);
            float turn = restAimTransitionProgress * restAimTransitionProgress * restAimTransitionProgress * 15.0f;
            if (turn > 1.0f)
                turn = 1.0f;
            handsTurn = (1.0f - turn) * m_creature->m_entityData.initialHandsRotation +
                        turn * m_creature->m_entityData.finalHandsRotation;
            blendRate = 0.03f;
        } else {
            handsTurn = m_creature->m_entityData.finalHandsRotation;
        }
        rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 0.0f);
        if (m_creature->hasTwoHandedWeapon()) {
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
        }
        break;
    case AnimationShoot: // abilities 24, 25, AbilityRetreat, 55 and the intercept with a bow (AnimationShoot) The bow in
        // the left hand, an arrow (sprite 840) in the right; a bow or crossbow in the right hand mirrors
        // the pose.
        if (m_creature->m_entityData.equipment.weaponRight.id != WeaponBow &&
            m_creature->m_entityData.equipment.weaponRight.id != WeaponCrossbow) {
            leftHandOffset[1] += 3.0f;
            leftHandOffset[0] -= 4.0f;
            leftHandOffset[2] += 2.0f;
            rightHandOffset[1] += 2.0f;
            rightHandOffset[0] -= 10.0f;
            rightHandOffset[2] += 1.0f;
            bodyRotation[2] = -60.0f;
            leftHandRotation[2] = 60.0f;
            leftHandRotation[1] = -90.0f;
            rightHandRotation[2] = 60.0f;
            if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon)
                m_rightWeaponSprite = spriteManager->sprite(SpriteArrow);
            // The recoil of the first 300 ms.
            if (m_animationTime < 300) {
                leftHandOffset[2] -= 1.0f;
                leftHandRotation[0] += 20.0f;
                leftHandRotation[1] -= 20.0f;
            }
        } else {
            rightHandOffset[1] += 3.0f;
            rightHandOffset[0] += 4.0f;
            rightHandOffset[2] += 2.0f;
            leftHandOffset[1] += 2.0f;
            leftHandOffset[0] += 10.0f;
            leftHandOffset[2] += 1.0f;
            bodyRotation[2] = 60.0f;
            rightHandRotation[2] = -60.0f;
            rightHandRotation[1] = -90.0f;
            leftHandRotation[2] = -60.0f;
            if (m_creature->m_entityData.equipment.weaponRight.category == ItemCategoryWeapon)
                m_leftWeaponSprite = spriteManager->sprite(SpriteArrow);
            if (m_animationTime < 300) {
                rightHandOffset[2] -= 1.0f;
                rightHandRotation[0] += 20.0f;
                rightHandRotation[1] += 20.0f;
            }
        }
        break;
    case AnimationThrowBoomerang: // ability 26 (AnimationThrowBoomerang): the weapon thrown, with a spin while powered
        if (m_creature->m_attackPower > 0.0f) {
            if (m_animationTime < m_creature->anticipationTime()) {
                bodyRotation[2] = -90.0f;
                rightHandOffset = plasma::Vector<3, float>(2.0f, -2.0f, 1.0f);
                rightHandRotation = plasma::Vector<3, float>(0.0f, 10.0f, 0.0f);
                m_leftWeaponSprite = m_rightWeaponSprite;
            } else if (m_animationTime < m_creature->anticipationTime() + 300) {
                bodyRotation[2] = 10.0f;
                leftHandOffset = plasma::Vector<3, float>(-2.0f, -2.0f, 1.0f);
                leftHandRotation = plasma::Vector<3, float>(0.0f, -10.0f, 0.0f);
                m_leftWeaponSprite = m_rightWeaponSprite;
                m_rightWeaponSprite = 0;
            } else if (m_animationTime < m_creature->attackDuration()) {
                m_rightWeaponSprite = 0;
                bodyRotation[2] = 90.0f;
                m_leftWeaponSprite = 0;
            }
            blendRate = 0.03f;
            if (m_animationTime > m_creature->anticipationTime() && m_animationTime < m_creature->attackDuration()) {
                float spin = (float)(m_animationTime - m_creature->anticipationTime()) * 360.0f / 200.0f;
                creatureRotation[2] = spin;
                if (spin > 700.0f)
                    creatureRotation[2] = 700.0f;
            }
        } else if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -90.0f;
            rightHandOffset = plasma::Vector<3, float>(2.0f, -2.0f, 1.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 10.0f, 0.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = 90.0f;
            m_rightWeaponSprite = 0;
        }
        break;
    case AnimationChargedBoomerang: // ability 27 (AnimationChargedBoomerang): charging a throw
        bodyRotation[2] = m_creature->m_entityData.charge * -90.0f;
        rightHandOffset = plasma::Vector<3, float>(2.0f, -2.0f, 1.0f);
        rightHandRotation = plasma::Vector<3, float>(0.0f, 10.0f, 0.0f);
        rightHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + rightHandPosition[2];
        leftHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + leftHandPosition[2];
        if (m_creature->m_entityData.charge > 0.0f)
            m_leftWeaponSprite = m_rightWeaponSprite;
        break;
    case AnimationThrowRock: // ability 108 (AnimationThrowRock): a rock (sprite 2101) lifted over the head and thrown
        if (m_creature->m_entityData.timeSinceAbility < m_creature->anticipationTime()) {
            rightHandOffset = plasma::Vector<3, float>(-3.0f, -2.0f, 10.0f);
            leftHandOffset = plasma::Vector<3, float>(3.0f, -2.0f, 10.0f);
            m_leftWeaponSprite = spriteManager->sprite(SpriteIronDeposit);
            leftWeaponScale *= 1.5f;
            bodyRotation[0] = 40.0f;
            creatureRotation[0] = 10.0f;
        } else if (m_creature->m_entityData.timeSinceAbility <
                   m_creature->strikeTime() + m_creature->anticipationTime()) {
            blendRate = 0.01f;
            rightHandOffset = plasma::Vector<3, float>(0.0f, 5.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(0.0f, 5.0f, 0.0f);
            bodyRotation[0] = -20.0f;
            creatureRotation[0] = -40.0f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(2.0f, -1.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(-2.0f, -1.0f, 0.0f);
        }
        break;
    case AnimationDrawBow: // abilities 22, 23 (AnimationDrawBow): drawing a bow; an arrow (sprite 840) nocked
        if (m_creature->m_entityData.equipment.weaponRight.id != WeaponBow &&
            m_creature->m_entityData.equipment.weaponRight.id != WeaponCrossbow) {
            // The bow in the left hand.
            if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponCrossbow)
                leftHandRotation[1] = -90.0f;
            if (m_animationTime < m_creature->attackDuration() * BowDrawPoseDurationMultiplier) {
                if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponBow) {
                    leftHandOffset[1] += 5.0f;
                    leftHandOffset[0] -= 7.0f;
                } else {
                    leftHandOffset[1] += 2.0f;
                    leftHandOffset[0] -= 3.0f;
                }
                leftHandOffset[2] += 4.0f;
                rightHandOffset[1] += 3.0f;
                rightHandOffset[0] -= 10.0f;
                rightHandOffset[2] += 3.0f;
                bodyRotation[2] -= 70.0f;
                leftHandRotation[2] = 70.0f;
                rightHandRotation[2] = 70.0f;
                // The first half: the draw, the arrow not yet in hand.
                if (m_animationTime < m_creature->attackDuration() / 2) {
                    leftHandOffset[2] -= 2.0f;
                    leftHandRotation[0] = -5.0f;
                    rightHandOffset = plasma::Vector<3, float>(-5.0f, 1.0f, 0.0f);
                    m_rightWeaponSprite = 0;
                    bodyRotation[2] = -50.0f;
                    leftHandRotation[2] = 70.0f;
                    break;
                }
            } else {
                leftHandOffset[0] -= 1.0f;
                leftHandRotation[0] = -30.0f;
                rightHandRotation[0] = -30.0f;
                rightHandRotation[1] = 45.0f;
                if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponCrossbow)
                    leftHandRotation[2] = 50.0f;
            }
            if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon)
                m_rightWeaponSprite = spriteManager->sprite(SpriteArrow);
        } else {
            // The bow in the right hand: mirrored.
            if (m_creature->m_entityData.equipment.weaponRight.id == WeaponCrossbow)
                rightHandRotation[1] = -90.0f;
            if (m_animationTime < m_creature->attackDuration() * 2) {
                if (m_creature->m_entityData.equipment.weaponRight.id == WeaponBow) {
                    rightHandOffset[1] += 5.0f;
                    rightHandOffset[0] += 7.0f;
                } else {
                    rightHandOffset[1] += 2.0f;
                    rightHandOffset[0] += 3.0f;
                }
                rightHandOffset[2] += 4.0f;
                leftHandOffset[1] += 3.0f;
                leftHandOffset[0] += 10.0f;
                leftHandOffset[2] += 3.0f;
                bodyRotation[2] = 70.0f;
                rightHandRotation[2] = -70.0f;
                leftHandRotation[2] = -70.0f;
                if (m_animationTime < m_creature->attackDuration() / 2) {
                    rightHandOffset[2] -= 2.0f;
                    rightHandRotation[0] = -5.0f;
                    leftHandOffset = plasma::Vector<3, float>(5.0f, 1.0f, 0.0f);
                    m_leftWeaponSprite = 0;
                    bodyRotation[2] = 50.0f;
                    rightHandRotation[2] = -70.0f;
                    break;
                }
            } else {
                rightHandOffset[0] += 1.0f;
                rightHandRotation[0] = -30.0f;
                leftHandRotation[0] = -30.0f;
                leftHandRotation[1] = -45.0f;
            }
            if (m_creature->m_entityData.equipment.weaponRight.category == ItemCategoryWeapon)
                m_leftWeaponSprite = spriteManager->sprite(SpriteArrow);
        }
        break;
    case AnimationSwirlStrike: // ability 11 (AnimationSwirlStrike): a spin with the weapon held out
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -80.0f;
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, -90.0f);
            leftHandRotation = plasma::Vector<3, float>(20.0f, 90.0f, 90.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            bodyRotation[2] = -90.0f;
            creatureRotation[2] =
                (float)(m_animationTime - m_creature->anticipationTime()) * 360.0f / (float)m_creature->strikeTime();
            leftHandRotation = plasma::Vector<3, float>(0.0f, 100.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 0.0f);
            blendRate = 0.2f;
        } else {
            bodyRotation[2] = 80.0f;
            creatureRotation[2] = 0.0f;
            leftHandRotation = plasma::Vector<3, float>(90.0f, 90.0f, 270.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 90.0f);
        }
        break;
    case AnimationCyclone: // AbilityCyclone (AnimationCyclone): spinning for five seconds
        if (m_animationTime < CycloneWindupMs) {
            bodyRotation[2] = -80.0f;
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, -90.0f);
            leftHandRotation = plasma::Vector<3, float>(20.0f, 90.0f, 90.0f);
        } else if (m_animationTime < 5000) {
            bodyRotation[2] = 0.0f;
            creatureRotation[2] = (float)(m_animationTime - CycloneWindupMs) * 360.0f / 300.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 0.0f);
            blendRate = 0.2f;
        } else {
            bodyRotation[2] = 80.0f;
            creatureRotation[2] = 0.0f;
            leftHandRotation = plasma::Vector<3, float>(90.0f, 90.0f, 270.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 90.0f);
        }
        break;
    case AnimationQuake: // ability 91 (AnimationQuake): the hands beat the ground in turn
        if (m_animationTime <
            m_creature->anticipationTime() + (m_creature->strikeTime() + QuakePoseStrikeExtensionMs)) {
            if (m_animationTime <= m_creature->anticipationTime() ||
                (m_animationTime - m_creature->anticipationTime() + 100) / 500 % 2 == 1) {
                leftHandOffset = plasma::Vector<3, float>(2.0f, -2.0f, 12.0f);
                rightHandOffset = plasma::Vector<3, float>(-2.0f, -2.0f, 12.0f);
                bodyRotation[0] = 20.0f;
                creatureRotation[0] = 10.0f;
            } else if ((m_animationTime - m_creature->anticipationTime() + 100) / 1000 % 2 == 1) {
                leftHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, -5.0f);
                rightHandOffset = plasma::Vector<3, float>(-2.0f, -2.0f, 12.0f);
                blendRate = 0.03f;
                bodyRotation = plasma::Vector<3, float>(-10.0f, 0.0f, -20.0f);
                creatureRotation = plasma::Vector<3, float>(-5.0f, 0.0f, -10.0f);
            } else {
                leftHandOffset = plasma::Vector<3, float>(2.0f, -2.0f, 12.0f);
                rightHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, -5.0f);
                blendRate = 0.03f;
                bodyRotation = plasma::Vector<3, float>(-10.0f, 0.0f, 20.0f);
                creatureRotation = plasma::Vector<3, float>(-5.0f, 0.0f, 10.0f);
            }
        }
        break;
    case AnimationBlockStrike: // ability 104 (AnimationBlockStrike): a turn with the weapon held across
    {
        int animationTime = m_animationTime;
        if (animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            blendRate = 0.03f;
            creatureRotation[2] =
                (float)animationTime * -360.0f / (float)(m_creature->anticipationTime() + m_creature->strikeTime());
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, -90.0f);
            rightHandOffset = plasma::Vector<3, float>(4.0f, 3.0f, 0.0f);
            bodyRotation[2] =
                (float)m_animationTime * -60.0f / (float)(m_creature->anticipationTime() + m_creature->strikeTime());
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
        } else {
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(-60.0f, -60.0f, -60.0f);
        }
    } break;
    case AnimationCrossedWeaponSweep: // ability 12 (AnimationCrossedWeaponSweep): both weapons crossed, then swept apart
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandRotation = plasma::Vector<3, float>(-80.0f, -90.0f, 60.0f);
            leftHandRotation = plasma::Vector<3, float>(-80.0f, 90.0f, -60.0f);
            rightHandOffset[1] += 3.0f;
            rightHandOffset[0] -= 5.0f;
            leftHandOffset[0] += 5.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation = plasma::Vector<3, float>(0.0f, 0.0f, -30.0f);
            rightHandOffset[1] -= 5.0f;
            leftHandOffset[1] -= 5.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, 110.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, -110.0f);
            blendRate = 0.04f;
            creatureOffset[1] = -0.5f;
        } else {
            // Over: the weapons lowered; a single right-hand weapon is held with both hands.
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            leftHandRotation[0] = -90.0f;
            bodyRotation[2] = 20.0f;
            rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
            leftHandRotation = plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
            leftHandOffset[1] -= 4.0f;
            leftHandOffset[2] += 2.0f;
            if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                rightHandPosition[1] += 2.0f;
                rightHandPosition[2] += 3.0f;
                leftHandPosition = rightHandPosition;
                leftHandPosition[0] -= 3.0f;
                leftHandPosition[2] -= 3.0f;
                leftShoulderPosition[1] += 10.0f;
                leftShoulderPosition[2] -= 4.0f;
                rightHandRotation[0] = 0.0f;
                rightHandRotation[1] = 20.0f;
                leftHandRotation = rightHandRotation;
            }
        }
        break;
    case AnimationAmbush: // abilities 16, AbilityAmbush and the intercept with a left weapon (AnimationAmbush)
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 40.0f);
            rightHandOffset = plasma::Vector<3, float>(1.0f, -7.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(-1.0f, -7.0f, 0.0f);
            bodyRotation[2] = -40.0f;
            creatureOffset[1] = -0.5f;
            blendRate = 0.005f;
            leftFootTurnedOut = true;
        } else if (m_animationTime < m_creature->attackDuration()) {
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -60.0f, -30.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 60.0f, -50.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, 5.0f, 2.0f);
            leftHandOffset = plasma::Vector<3, float>(6.0f, 8.0f, 2.0f);
            bodyRotation[2] = 40.0f;
            blendRate = 0.05f;
            leftFootTurnedOut = true;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            // Races 96 and 87 do not lower their weapons.
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -60.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        break;
    case AnimationIntercept: // the intercept without a left weapon (AnimationIntercept)
        rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, 80.0f);
        bodyRotation[2] = -80.0f;
        break;
    case AnimationMonsterCharge: // ability 64 (AnimationMonsterCharge): both hands forward, bobbing
        rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -40.0f);
        leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 40.0f);
        rightHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + rightHandPosition[2];
        leftHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + leftHandPosition[2];
        rightHandOffset = plasma::Vector<3, float>(1.0f, -7.0f, 0.0f);
        leftHandOffset = plasma::Vector<3, float>(-1.0f, -7.0f, 0.0f);
        bodyRotation[2] = -40.0f;
        blendRate = 0.005f;
        break;
    case AnimationSwirl: // ability 63 (AnimationSwirl): as 5, with a guard for specialization 1
        if (m_creature->m_entityData.specialization == SpecializationGuardian) {
            rightHandRotation = plasma::Vector<3, float>(-50.0f, -60.0f, 40.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, -50.0f);
            rightHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + rightHandPosition[2];
            leftHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + leftHandPosition[2];
            rightHandOffset = plasma::Vector<3, float>(-3.0f, 7.0f, 3.0f);
            leftHandOffset = plasma::Vector<3, float>(-2.0f, 2.0f, 0.0f);
            bodyRotation[2] = -20.0f;
            blendRate = 0.005f;
        } else {
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -40.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, -40.0f);
            rightHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + rightHandPosition[2];
            leftHandPosition[2] = cosf(m_animationTime * 0.5f) * 0.5f + leftHandPosition[2];
            rightHandOffset = plasma::Vector<3, float>(1.0f, -7.0f, 0.0f);
            // Not pulled back as the right hand is: (-1, 0, 1).
            leftHandOffset = plasma::Vector<3, float>(-1.0f, 0.0f, 1.0f);
            bodyRotation[2] = -40.0f;
            blendRate = 0.005f;
        }
        break;
    case AnimationParry: // ability 98 (AnimationParry): the left weapon (or the right) swung across
        if (m_leftWeaponSprite) {
            if (m_animationTime < ParryWindupMs) {
                bodyRotation[2] = 80.0f;
                leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
                rightHandRotation = plasma::Vector<3, float>(-45.0f, 45.0f, 0.0f);
            } else if (m_animationTime < ParryFollowThroughStartMs) {
                bodyRotation[2] = -90.0f;
                leftHandRotation = plasma::Vector<3, float>(0.0f, 60.0f, 90.0f);
                leftHandOffset[2] += 5.0f;
                rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 45.0f);
            } else {
                bodyRotation[2] = -30.0f;
                leftHandRotation = plasma::Vector<3, float>(0.0f, 100.0f, 60.0f);
                rightHandRotation = plasma::Vector<3, float>(-45.0f, 45.0f, 0.0f);
            }
        } else {
            if (m_animationTime < ParryWindupMs) {
                bodyRotation[2] = -80.0f;
                rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            } else if (m_animationTime < ParryFollowThroughStartMs) {
                bodyRotation[2] = 90.0f;
                rightHandRotation = plasma::Vector<3, float>(0.0f, 60.0f, -90.0f);
                rightHandRotation[2] += 5.0f;
                leftHandOffset[0] += 2.0f;
                rightHandOffset[0] += 2.0f;
                leftHandOffset[1] += 3.0f;
                rightHandOffset[1] += 3.0f;
                leftHandOffset[2] += 3.0f;
                rightHandOffset[2] += 3.0f;
            } else {
                rightHandPosition[1] += 2.0f;
                rightHandPosition[2] += 3.0f;
                leftHandPosition = rightHandPosition;
                leftHandPosition[0] -= 3.0f;
                leftHandPosition[2] -= 3.0f;
                leftShoulderPosition[1] += 10.0f;
                leftShoulderPosition[2] -= 4.0f;
                rightHandRotation[0] = 0.0f;
                rightHandRotation[1] = 20.0f;
            }
            // Both hands on the weapon.
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] -= 3.0f;
            leftHandPosition[2] -= 3.0f;
            leftHandRotation = rightHandRotation;
        }
        break;
    case AnimationThrow: // AbilityShuriken (AnimationThrow): a swing to and fro
        if (m_creature->m_entityData.timeSinceAbility < m_creature->attackDuration()) {
            bodyRotation = plasma::Vector<3, float>(0.0f, 0.0f, sinf(m_animationTime * 0.03f) * 90.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            blendRate = 0.04f;
        }
        break;
    case AnimationFireballCharge: // ability 36 (AnimationFireballCharge): the hands held out, stirring
        bodyRotation[2] = -30.0f;
        rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
        leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
        rightHandOffset[1] += 4.0f;
        leftHandOffset[1] += 4.0f;
        rightHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + rightHandOffset[0];
        rightHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + rightHandOffset[2];
        leftHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + leftHandOffset[0];
        leftHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + leftHandOffset[2];
        break;
    case AnimationFireball: // abilities 37, 43 (AnimationFireball)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -30.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
            rightHandOffset[1] += 4.0f;
            leftHandOffset[1] += 4.0f;
            rightHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + rightHandOffset[0];
            rightHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + rightHandOffset[2];
            leftHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + leftHandOffset[0];
            leftHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + leftHandOffset[2];
        } else {
            bodyRotation[2] = 60.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
        }
        break;
    case AnimationFirebolt: // abilities 38, 44, 45, 46, 94, 95 (AnimationFirebolt)
        if((ability==AbilityWandFirebolt || ability==AbilityWandWaterDrop) &&
           m_creature->m_entityData.classType==ClassMage && m_skillPoseLength<=0) {
            const auto spec=m_creature->m_entityData.specialization;
            const auto pose=attack_motion::wand(m_animationTime,m_creature->anticipationTime(),
                m_creature->attackDuration(),spec==SpecializationEarth,spec==SpecializationElectric);
            const auto w=pose.weight;
            rightHandOffset=(pose.right-rightHandPosition)*w;
            leftHandOffset=(pose.left-leftHandPosition)*w;
            rightHandRotation=pose.wrist*w;
            leftHandRotation=pose.off*w;
            bodyRotation[2]+=pose.twist*w;
            bodyRotation[0]+=pose.lean*w;
            bodyOffset[2]+=pose.dip*w;
            headRotation[2]-=pose.twist*.55f*w;
            creatureRotation[1]+=pose.bank*w;
            blendRate=.085f;
            break;
        }
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -30.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
            rightHandOffset[1] += 4.0f;
            leftHandOffset[1] += 4.0f;
            rightHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + rightHandOffset[0];
            rightHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + rightHandOffset[2];
            leftHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + leftHandOffset[0];
            leftHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + leftHandOffset[2];
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = 90.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -90.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, 0.0f, 1.0f);
            blendRate = 0.03f;
        } else {
            rightHandRotation = plasma::Vector<3, float>(-60.0f, 0.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, 0.0f, 1.0f);
        }
        break;
    case AnimationRightCast: // abilities 40, 42 (AnimationRightCast): cast to the right
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandOffset[1] += 4.0f;
            leftHandOffset[1] += 4.0f;
            rightHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + rightHandOffset[0];
            rightHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + rightHandOffset[2];
            leftHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + leftHandOffset[0];
            leftHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + leftHandOffset[2];
            bodyRotation[2] = -20.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            creatureOffset[0] = -0.5f;
            bodyRotation[2] = 60.0f;
            creatureRotation[2] = 30.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
            leftFootTurnedOut = true;
        }
        break;
    case AnimationLeftCast: // abilities 39, 41 (AnimationLeftCast): cast to the left
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandOffset[1] += 4.0f;
            leftHandOffset[1] += 4.0f;
            rightHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + rightHandOffset[0];
            rightHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + rightHandOffset[2];
            leftHandOffset[0] = sinf(m_animationTime * 0.04f) * 0.5f + leftHandOffset[0];
            leftHandOffset[2] = cosf(m_animationTime * 0.05f) * 0.5f + leftHandOffset[2];
            bodyRotation[2] = 20.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            creatureOffset[0] = 0.5f;
            bodyRotation[2] = -60.0f;
            creatureRotation[2] = -30.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 45.0f, 60.0f);
            rightHandRotation = plasma::Vector<3, float>(-45.0f, 45.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(-2.0f, 0.0f, 0.0f);
            leftFootTurnedOut = true;
        }
        break;
    case AnimationSupportRay: // AbilitySupportRay (AnimationSupportRay); not for AppearanceFlagHeadAimOrigin
        if (!(m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagHeadAimOrigin))) {
            bodyRotation[2] = 60.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, -60.0f);
            leftHandRotation = plasma::Vector<3, float>(-45.0f, -45.0f, 0.0f);
        }
        break;
    case AnimationCastSpell: // abilities 30..33, 34, 49, 87..90, 92, 105 (AnimationCastSpell): the hands circle, then thrust
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[0] = 20.0f;
            headRotation[0] = 20.0f;
            float angle = m_animationTime * 0.005f;
            leftHandOffset = plasma::Vector<3, float>(cosf(angle) * 3.0f - 1.0f, 5.0f, sinf(angle) * 5.0f + 5.0f);
            angle = (float)(m_animationTime * 0.005f + 3.141592653589793);
            rightHandOffset = plasma::Vector<3, float>(cosf(angle) * 3.0f + 1.0f, 5.0f, sinf(angle) * 5.0f + 5.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            bodyRotation[0] = -20.0f;
            bodyRotation[2] = 10.0f;
            leftHandOffset = plasma::Vector<3, float>(2.0f, 4.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(-2.0f, 6.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(0.0f, 45.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, 0.0f);
        } else if (m_animationTime < m_creature->attackDuration()) {
            leftHandOffset = plasma::Vector<3, float>(-3.0f, -6.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, -6.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 130.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -130.0f);
            blendRate = 0.03f;
        }
        break;
    case AnimationHealingStream: // ability 35 (AnimationHealingStream): the hands circle
    {
        bodyRotation[0] = 20.0f;
        headRotation[0] = 20.0f;
        float angle = m_animationTime * 0.005f;
        leftHandOffset = plasma::Vector<3, float>(cosf(angle) * 3.0f - 1.0f, 5.0f, sinf(angle) * 5.0f + 5.0f);
        angle = (float)(m_animationTime * 0.005f + 3.141592653589793);
        rightHandOffset = plasma::Vector<3, float>(cosf(angle) * 3.0f + 1.0f, 5.0f, sinf(angle) * 5.0f + 5.0f);
    } break;
    case AnimationBlock: // ability 8 (AnimationBlock)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 80.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(-45.0f, 45.0f, 0.0f);
            // The intercept turns round meanwhile.
            if (m_creature->m_entityData.currentAbility == AbilityIntercept)
                creatureRotation[2] = (float)-m_animationTime / 300.0f * 360.0f;
        } else {
            bodyRotation[2] = -90.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 45.0f);
        }
        break;
    case AnimationBulwark: // AbilityBulwark, AbilityManaShield (AnimationBulwark)
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[0] = -20.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(1.0f, -2.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(-1.0f, -2.0f, 0.0f);
        } else {
            bodyRotation[0] = 0.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 45.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, -45.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(-2.0f, 5.0f, 0.0f);
            leftHandOffset = plasma::Vector<3, float>(2.0f, 6.0f, 0.0f);
        }
        break;
    case AnimationBlockJab: // ability 10 (AnimationBlockJab): a blocking stance, then a jab
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 80.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(-45.0f, 45.0f, 0.0f);
            // The intercept turns round meanwhile.
            if (m_creature->m_entityData.currentAbility == AbilityIntercept)
                creatureRotation[2] = (float)-m_animationTime / 300.0f * 360.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = -90.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 45.0f);
            leftHandPosition[0] = sinf((m_animationTime - 600) * 0.1f) + leftHandPosition[0];
            blendRate = 0.03f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -90.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = (m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
                                       ? plasma::Vector<3, float>(0.0f, 0.0f, 90.0f)
                                       : plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        break;
    case AnimationRightStab: // ability 6 (AnimationRightStab): a stab to the right
        if (m_animationTime > m_creature->anticipationTime() && m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = 45.0f;
            creatureRotation[2] = 45.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -90.0f);
            rightHandOffset = plasma::Vector<3, float>(8.0f, 0.0f, 4.0f);
            leftHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -30.0f);
            leftHandOffset = plasma::Vector<3, float>(-1.0f, -4.0f, -1.0f);
            headRotation[0] = -10.0f;
            bodyOffset[1] = 3.0f;
            blendRate = 0.03f;
        } else {
            // Between the strikes: the weapons circle slowly.
            bodyRotation[2] = 0.0f;
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
            float angle = m_animationTime * 0.01f;
            rightHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            leftHandRotation = plasma::Vector<3, float>(60.0f, 20.0f, -20.0f);
            angle = (float)(m_animationTime * 0.01f + 1.5707963267948966);
            leftHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            bodyOffset[2] = sinf(m_animationTime * 0.01f) * 0.5f + bodyOffset[2];
            blendRate = 0.03f;
        }
        break;
    case AnimationLeftStab: // ability 7 (AnimationLeftStab): a stab to the left
        if (m_animationTime > m_creature->anticipationTime() && m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = -20.0f;
            creatureRotation[2] = -20.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 40.0f);
            leftHandOffset = plasma::Vector<3, float>(0.0f, 8.0f, 4.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 90.0f, 30.0f);
            rightHandOffset = plasma::Vector<3, float>(1.0f, -4.0f, -1.0f);
            headRotation[0] = -10.0f;
            bodyOffset[1] = 3.0f;
            blendRate = 0.03f;
        } else {
            // Between the strikes: the weapons circle slowly.
            bodyRotation[2] = 0.0f;
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
            float angle = m_animationTime * 0.01f;
            rightHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            leftHandRotation = plasma::Vector<3, float>(60.0f, 20.0f, -20.0f);
            angle = (float)(m_animationTime * 0.01f + 1.5707963267948966);
            leftHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            bodyOffset[2] = sinf(m_animationTime * 0.005f) * 0.5f + bodyOffset[2];
            blendRate = 0.03f;
        }
        break;
    case AnimationLeftSweep: // ability 13 (AnimationLeftSweep): a sweep from the left
        if (m_animationTime < m_creature->anticipationTime()) {
            float progress = (float)m_animationTime / (float)m_creature->anticipationTime();
            rightHandRotation = plasma::Vector<3, float>(-80.0f, 90.0f, -90.0f);
            rightHandOffset = plasma::Vector<3, float>(-10.0f, 8.0f, 8.0f);
            bodyRotation[2] = -45.0f;
            creatureRotation[2] = progress * -20.0f;
            creatureOffset[0] = progress * 0.0f;
            if (m_creature->m_swingCount / 2 % 3 == 2 &&
                m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2)
                creatureRotation[2] += progress * 360.0f;
            blendRate = 0.04f;
        } else if (m_animationTime <
                   m_creature->anticipationTime() + m_creature->strikeTime() + m_creature->holdTime()) {
            float progress =
                (float)(m_animationTime - m_creature->anticipationTime()) * 1.2f / (float)m_creature->strikeTime();
            if (progress > 1.0f)
                progress = 1.0f;
            float remaining = 1.0f - progress;
            creatureOffset[0] = remaining * 0.0f - progress * 0.8f;
            rightHandRotation = remaining * plasma::Vector<3, float>(-90.0f, 90.0f, 48.0f) +
                                progress * plasma::Vector<3, float>(-110.0f, 60.0f, 0.0f);
            rightHandOffset = remaining * plasma::Vector<3, float>(-10.0f, 8.0f, 8.0f) +
                              progress * plasma::Vector<3, float>(-12.0f, 0.0f, -1.0f);
            headRotation[0] = -10.0f;
            bodyRotation[2] = progress * 90.0f - remaining * 45.0f;
            creatureRotation[2] = progress * 30.0f;
            blendRate = 0.05f;
            footRoll = progress * 10.0f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            bodyRotation[2] = -30.0f;
            blendRate = 0.03f;
        }
        // The left hand follows the right, a little behind.
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        // Empty in the code: only the two calls remain.
        if (m_creature->m_swingCount / 2 % 3 == 2 &&
            m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
        }
        break;
    case AnimationRightSweep: // ability 14 (AnimationRightSweep): a sweep from the right
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 0.0f);
            rightHandOffset = plasma::Vector<3, float>(-8.0f, 6.0f, 6.0f);
            headRotation[0] = -10.0f;
            headRotation[2] = 30.0f;
            bodyRotation[2] = 45.0f;
            blendRate = 0.05f;
            creatureOffset[0] = -0.0f;
            creatureRotation[2] = 20.0f;
            float progress = (float)m_animationTime / (float)m_creature->anticipationTime();
            if (m_creature->m_swingCount / 2 % 3 == 2 &&
                m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime() / 2)
                creatureRotation[2] -= progress * 360.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            float progress =
                (float)(m_animationTime - m_creature->anticipationTime()) * 1.2f / (float)m_creature->strikeTime();
            if (progress > 1.0f)
                progress = 1.0f;
            float remaining = 1.0f - progress;
            creatureOffset[0] = progress * 0.8f + remaining * -0.0f;
            headRotation[2] = -30.0f;
            rightHandRotation = remaining * plasma::Vector<3, float>(0.0f, -90.0f, 20.0f) +
                                progress * plasma::Vector<3, float>(0.0f, -90.0f, -130.0f);
            rightHandOffset = remaining * plasma::Vector<3, float>(-8.0f, 6.0f, 6.0f) +
                              progress * plasma::Vector<3, float>(0.0f, 2.0f, 0.0f);
            bodyRotation[2] = remaining * 45.0f - progress * 45.0f;
            creatureRotation[2] = progress * -30.0f;
            creatureRotation[0] = progress * -20.0f;
            blendRate = 0.05f;
            footRoll = progress * 10.0f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            bodyRotation[2] = -30.0f;
            blendRate = 0.03f;
        }
        // The left hand follows the right, a little behind.
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        break;
    case AnimationOverheadChop: // ability 15 (AnimationOverheadChop): an overhead chop
        if (m_animationTime < m_creature->anticipationTime()) {
            float progress = (float)m_animationTime / (float)m_creature->anticipationTime();
            rightHandOffset = plasma::Vector<3, float>(2.0f, 2.0f, 14.0f);
            rightHandRotation = plasma::Vector<3, float>(50.0f, 0.0f, 0.0f);
            bodyRotation[2] = -45.0f;
            creatureRotation[2] = progress * -20.0f;
            creatureOffset[0] = progress * 0.5f;
            blendRate = 0.04f;
        } else if (m_animationTime <
                   m_creature->anticipationTime() + m_creature->strikeTime() + m_creature->holdTime()) {
            float progress =
                (float)(m_animationTime - m_creature->anticipationTime()) * 2.0f / (float)m_creature->strikeTime();
            if (progress > 1.0f)
                progress = 1.0f;
            float remaining = 1.0f - progress;
            creatureRotation[0] = remaining * 20.0f - progress * 10.0f;
            rightHandRotation = remaining * plasma::Vector<3, float>(90.0f, 0.0f, 45.0f) +
                                progress * plasma::Vector<3, float>(-90.0f, 0.0f, -45.0f);
            rightHandOffset = remaining * plasma::Vector<3, float>(2.0f, 2.0f, 14.0f) +
                              progress * plasma::Vector<3, float>(0.0f, 9.0f, 0.0f);
            bodyRotation[2] = progress * 45.0f - remaining * 45.0f;
            blendRate = 0.05f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            bodyRotation[2] = -30.0f;
            blendRate = 0.03f;
        }
        // The left hand follows the right, a little behind.
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        break;
    case AnimationPerforate: // ability 5 (AnimationPerforate): a lunge
        if (m_animationTime < m_creature->anticipationTime()) {
            rightHandOffset = plasma::Vector<3, float>(4.0f, 2.0f, 8.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -180.0f, 90.0f);
            bodyRotation[2] = -90.0f;
            creatureOffset[1] = -1.0f;
            blendRate = 0.02f;
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            rightHandOffset = plasma::Vector<3, float>(6.0f, 0.0f, 0.0f);
            creatureOffset[1] = 0.5f;
            bodyRotation[2] = 90.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -90.0f);
            leftFootTurnedOut = true;
            blendRate = 0.05f;
        } else {
            rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            bodyRotation[2] = -30.0f;
            blendRate = 0.03f;
        }
        // The left hand follows the right, a little behind.
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        break;
    case AnimationLeftBackhand: // abilities 3, 9, 19, 62 (AnimationLeftBackhand): a backhand from the left
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = -40.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, -30.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 20.0f);
            rightHandOffset[1] -= 6.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = 90.0f;
            // A shield is held upright.
            leftHandRotation = m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield
                                   ? plasma::Vector<3, float>(0.0f, 0.0f, 40.0f)
                                   : plasma::Vector<3, float>(-40.0f, 0.0f, -30.0f);
            leftHandOffset = plasma::Vector<3, float>(-3.0f, 0.0f, 4.0f);
            rightHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, -90.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, -1.0f, 0.0f);
            leftFootTurnedOut = true;
            blendRate = 0.05f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -90.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield
                                       ? plasma::Vector<3, float>(0.0f, 0.0f, 90.0f)
                                       : plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        break;
    case AnimationRightBackhand: // abilities 4, 18 (AnimationRightBackhand): a backhand from the right
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 40.0f;
            rightHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, 30.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, -20.0f);
            leftHandOffset[1] -= 6.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = -90.0f;
            rightHandRotation = plasma::Vector<3, float>(-40.0f, 0.0f, 30.0f);
            rightHandOffset = plasma::Vector<3, float>(3.0f, 0.0f, 4.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 90.0f, 90.0f);
            leftHandOffset = plasma::Vector<3, float>(-3.0f, -1.0f, 0.0f);
            leftFootTurnedOut = true;
            blendRate = 0.05f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -90.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        break;
    case AnimationKick: // ability 20, AbilityRangerKick (AnimationKick): a spinning kick
        rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
        rightHandOffset = plasma::Vector<3, float>(0.0f, 2.0f, 4.0f);
        leftHandRotation = plasma::Vector<3, float>(60.0f, 20.0f, -20.0f);
        leftHandOffset = plasma::Vector<3, float>(0.0f, 2.0f, 4.0f);
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 50.0f;
            leftHandRotation[0] = -90.0f;
            leftHandRotation[2] = 90.0f;
            rightHandRotation[0] = -90.0f;
            leftHandOffset = plasma::Vector<3, float>(-4.0f, -4.0f, -2.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 1.0f);
        } else if (m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
            float kick =
                (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime() * 1.5f;
            if (kick > 1.0f)
                kick = 1.0f;
            else if (0.0f > kick)
                kick = 0.0f;
            creatureRotation[2] = kick * -270.0f;
            creatureRotation[1] = kick * -40.0f;
            bodyOffset[2] += 4.0f;
            footRoll = kick * 40.0f;
            leftHandRotation[0] = -90.0f;
            leftHandRotation[2] = 90.0f;
            rightHandRotation[0] = -90.0f;
            leftHandOffset = plasma::Vector<3, float>(-4.0f, -4.0f, -2.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, 4.0f, 1.0f);
            headRotation[0] = -30.0f;
            headRotation[2] = -60.0f;
            blendRate = 0.03f;
        } else {
            bodyRotation[2] = 0.0f;
            creatureRotation[2] = 0.0f;
            rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
            float angle = m_animationTime * 0.01f;
            rightHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            leftHandRotation = plasma::Vector<3, float>(60.0f, 20.0f, -20.0f);
            angle = (float)(m_animationTime * 0.01f + 1.5707963267948966);
            leftHandOffset = plasma::Vector<3, float>(0.0f, sinf(angle) + 2.0f, cosf(angle) + 4.0f);
            bodyOffset[2] = sinf(m_animationTime * 0.005f) * 0.5f + bodyOffset[2];
        }
        break;
    case AnimationLeftSlash: // ability 2 (AnimationLeftSlash): a slash from the left, the hands turned by the aim Every third
        // double swing (m_swingCount counts the swings) also turns the creature (not in a 2.2.15 combo
        // chain, whose own finishers turn).
        if (m_creature->m_swingCount / 2 % 3 == 2 && !combo::isMove(m_creature->m_entityData.currentAbility)) {
            float turn = (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime();
            if (turn > 1.0f)
                turn = 1.0f;
            else if (0.0f > turn)
                turn = 0.0f;
            creatureRotation[2] = turn * -360.0f;
            blendRate = 0.03f;
        } else {
            creatureRotation[2] = 0.0f;
        }
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 40.0f;
            leftHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 30.0f);
            leftHandOffset[1] -= 4.0f;
            leftHandOffset[2] += 4.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -120.0f);
            rightHandOffset[1] -= 6.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = -90.0f;
            creatureOffset[0] = -0.1f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, -90.0f, -30.0f);
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -120.0f);
            rightHandOffset[1] -= 6.0f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -90.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
        break;
    case AnimationRightSlash: // ability 1 (AnimationRightSlash): a slash from the right
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        // Every third double swing (m_swingCount counts the swings) also turns the creature (not in a
        // 2.2.15 combo chain).
        if (m_creature->m_swingCount / 2 % 3 == 1 && !combo::isMove(m_creature->m_entityData.currentAbility)) {
            float turn = (float)(m_animationTime - m_creature->anticipationTime()) / (float)m_creature->strikeTime();
            if (turn > 1.0f)
                turn = 1.0f;
            else if (0.0f > turn)
                turn = 0.0f;
            creatureRotation[2] = turn * -360.0f;
            blendRate = 0.03f;
        } else {
            creatureRotation[2] = 0.0f;
        }
        if (m_animationTime < m_creature->anticipationTime()) {
            bodyRotation[2] = 90.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f);
            rightHandOffset[1] += 6.0f;
            rightHandOffset[2] += 4.0f;
        } else if (m_animationTime < m_creature->attackDuration()) {
            bodyRotation[2] = 20.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, -60.0f, 90.0f);
            leftHandOffset[1] -= 4.0f;
            leftHandOffset[2] += 4.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -220.0f);
            rightHandOffset[1] -= 6.0f;
            creatureOffset[0] = 0.1f;
            leftFootPosition[1] -= 4.0f;
            leftFootTurnedOut = true;
            rightFootPosition[1] += 4.0f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
            if (m_creature->m_entityData.race != RaceZombie && m_creature->m_entityData.race != RaceMole) {
                leftHandRotation[0] = -60.0f;
                bodyRotation[2] = 20.0f;
                rightHandRotation = plasma::Vector<3, float>(-120.0f, -90.0f, 30.0f);
                leftHandRotation = plasma::Vector<3, float>(-80.0f, 40.0f, 60.0f);
                leftHandOffset[1] -= 4.0f;
                leftHandOffset[2] += 2.0f;
                if (m_rightWeaponSprite != 0 && m_leftWeaponSprite == 0) {
                    rightHandPosition[1] += 2.0f;
                    rightHandPosition[2] += 3.0f;
                    leftHandPosition = rightHandPosition;
                    leftHandPosition[0] -= 3.0f;
                    leftHandPosition[2] -= 3.0f;
                    leftShoulderPosition[1] += 10.0f;
                    leftShoulderPosition[2] -= 4.0f;
                    rightHandRotation[0] = 0.0f;
                    rightHandRotation[1] = 20.0f;
                    leftHandRotation = rightHandRotation;
                }
            }
        }
        if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
        break;
    // 2.2.15 combo poses (CombatCombos.h). Each runs on the move's windup (anticipationTime), strike
    // (strikeTime) and follow-through like Alpha's poses, so every client draws the same motion.
    case AnimationComboRising: {
        // A rising strike out of a roll: crouched with the weapon low behind, then swept up over the
        // head as the body straightens. Both hands on the grip, as in the overhead chop.
        const float windup = (float)m_creature->anticipationTime(), strike = (float)m_creature->strikeTime();
        const float t = (float)m_animationTime;
        if (t < windup) {
            bodyRotation[0] = 25.0f;
            bodyOffset[2] = -1.5f;
            rightHandOffset = plasma::Vector<3, float>(3.0f, 3.0f, -2.0f);
            rightHandRotation = plasma::Vector<3, float>(-130.0f, 0.0f, 20.0f);
            headRotation[0] = 10.0f;
            blendRate = 0.05f;
        } else if (t < (float)m_creature->attackDuration()) {
            float rise = strike > 0.0f ? (t - windup) / strike : 1.0f;
            rise = rise < 0.0f ? 0.0f : rise > 1.0f ? 1.0f : rise;
            const float low = 1.0f - rise;
            bodyRotation[0] = 25.0f - 40.0f * rise;
            bodyOffset[2] = -1.5f + 3.0f * rise;
            rightHandOffset = low * plasma::Vector<3, float>(3.0f, 4.0f, -2.0f) +
                              rise * plasma::Vector<3, float>(2.0f, 3.0f, 14.0f);
            rightHandRotation = low * plasma::Vector<3, float>(-120.0f, 0.0f, 20.0f) +
                                rise * plasma::Vector<3, float>(70.0f, 0.0f, -20.0f);
            headRotation[0] = -15.0f * rise;
            leftFootTurnedOut = true;
            blendRate = 0.06f;
        } else {
            m_animation = AnimationNone;
        }
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        break;
    }
    case AnimationComboAerial: {
        // An aerial cut: the right slash's swing made with a full turn of the body, pitched forward,
        // the legs drawn up. The arc of the jump is the world's; the pose only turns.
        const float windup = (float)m_creature->anticipationTime(), strike = (float)m_creature->strikeTime();
        const float t = (float)m_animationTime;
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        if (t < windup) {
            bodyRotation[2] = 90.0f;
            creatureRotation[0] = -15.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f);
            rightHandOffset[1] += 6.0f;
            rightHandOffset[2] += 4.0f;
            feetTurn = -30.0f;
            blendRate = 0.05f;
        } else if (t < (float)m_creature->attackDuration()) {
            float turn = strike > 0.0f ? (t - windup) / strike : 1.0f;
            turn = turn < 0.0f ? 0.0f : turn > 1.0f ? 1.0f : turn;
            creatureRotation[2] = turn * -360.0f;
            creatureRotation[0] = -20.0f;
            bodyRotation[2] = 20.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, -60.0f, 90.0f);
            leftHandOffset[1] -= 4.0f;
            leftHandOffset[2] += 4.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -220.0f);
            rightHandOffset[1] -= 6.0f;
            feetTurn = -40.0f;
            blendRate = 0.05f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
        }
        if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
        break;
    }
    case AnimationComboSlam: {
        // A slam (the aerial plunge, the earthsplitter): the weapon held high over the head through the
        // windup (an aerial slam holds it there while it falls), then brought down to the ground in
        // front as the body pitches over: the blow of Alpha's smash without its leap.
        const float windup = (float)m_creature->anticipationTime(), strike = (float)m_creature->strikeTime();
        const float t = (float)m_animationTime;
        const bool twoHanded = m_creature->hasTwoHandedWeapon();
        if (t < windup) {
            if (twoHanded) {
                rightHandRotation[0] = 120.0f;
                rightHandOffset = plasma::Vector<3, float>(-rightHandPosition[0], 0.0f, 14.0f);
                leftHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 12.0f);
            } else {
                rightHandOffset = plasma::Vector<3, float>(1.0f, 0.0f, 14.0f);
                leftHandOffset = plasma::Vector<3, float>(-1.0f, 0.0f, 14.0f);
                leftHandRotation[0] = -100.0f;
                rightHandRotation[0] = -100.0f;
            }
            bodyRotation[0] = -20.0f;
            creatureRotation[0] = -20.0f;
            feetTurn = -30.0f;
            blendRate = 0.04f;
            m_creature->m_walkAmplitude = 0.0f;
        } else if (t < (float)m_creature->attackDuration()) {
            float land = strike > 0.0f ? (t - windup) / (strike * 0.5f) : 1.0f;
            land = land < 0.0f ? 0.0f : land > 1.0f ? 1.0f : land;
            creatureRotation[0] = land * 30.0f;
            bodyRotation[0] = 20.0f * land;
            rightHandRotation[0] = -70.0f;
            if (twoHanded) {
                rightHandOffset = plasma::Vector<3, float>(-rightHandPosition[0], 4.0f, 0.0f);
                leftHandOffset = plasma::Vector<3, float>(2.0f, 4.0f, 0.0f);
            } else {
                rightHandOffset = plasma::Vector<3, float>(1.0f, 3.0f, 8.0f);
                leftHandOffset = plasma::Vector<3, float>(-1.0f, 3.0f, 8.0f);
                leftHandRotation[0] = -150.0f;
                rightHandRotation[0] = -150.0f;
            }
            leftFootTurnedOut = true;
            blendRate = 0.1f;
            m_creature->m_walkAmplitude = 0.0f;
        } else {
            m_animation = AnimationNone;
        }
        if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon &&
            m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(-250.0f, -90.0f, 0.0f);
        break;
    }
    case AnimationComboShieldBash: {
        // A shield bash: the shield drawn in with the body turned back, then driven straight forward
        // with the left shoulder as the body turns into it and steps in; the weapon is held back.
        const float t = (float)m_animationTime;
        if (t < (float)m_creature->anticipationTime()) {
            bodyRotation[2] = 30.0f;
            leftHandOffset = plasma::Vector<3, float>(1.0f, -2.0f, 3.0f);
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, -3.0f, 2.0f);
            rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
            blendRate = 0.05f;
        } else if (t < (float)m_creature->attackDuration()) {
            bodyRotation[2] = -35.0f;
            creatureOffset[1] = 0.5f;
            leftHandOffset = plasma::Vector<3, float>(0.0f, 9.0f, 3.0f);
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
            rightHandOffset = plasma::Vector<3, float>(0.0f, -4.0f, 1.0f);
            rightHandRotation = plasma::Vector<3, float>(60.0f, -20.0f, 20.0f);
            headRotation[0] = -10.0f;
            leftFootTurnedOut = true;
            blendRate = 0.08f;
        } else {
            m_animation = AnimationNone;
        }
        break;
    }
    case AnimationComboCleave: {
        // A cleave: the right slash wound up low and swept a whole turn round, the feet set wide.
        const float windup = (float)m_creature->anticipationTime(), strike = (float)m_creature->strikeTime();
        const float t = (float)m_animationTime;
        handsTurn = m_creature->m_entityData.finalHandsRotation;
        if (t < windup) {
            bodyRotation[2] = 90.0f;
            bodyOffset[2] = -1.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, 0.0f);
            leftHandRotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f);
            rightHandOffset[1] += 6.0f;
            rightHandOffset[2] += 2.0f;
            blendRate = 0.04f;
        } else if (t < (float)m_creature->attackDuration()) {
            float turn = strike > 0.0f ? (t - windup) / strike : 1.0f;
            turn = turn < 0.0f ? 0.0f : turn > 1.0f ? 1.0f : turn;
            creatureRotation[2] = turn * -360.0f;
            bodyRotation[2] = 20.0f;
            bodyOffset[2] = -1.0f;
            leftHandRotation = plasma::Vector<3, float>(-90.0f, -60.0f, 90.0f);
            leftHandOffset[1] -= 4.0f;
            leftHandOffset[2] += 4.0f;
            rightHandRotation = plasma::Vector<3, float>(0.0f, -90.0f, -220.0f);
            rightHandOffset[1] -= 6.0f;
            leftFootPosition[1] -= 4.0f;
            leftFootTurnedOut = true;
            rightFootPosition[1] += 4.0f;
            blendRate = 0.05f;
        } else {
            handsTurn = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_animation = AnimationNone;
        }
        if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponShield)
            leftHandRotation = plasma::Vector<3, float>(0.0f, 0.0f, 90.0f);
        break;
    }
    case AnimationNovaCombo: {
        // 2.2.17: the directional strings, air strings and landing (CombatCombos.h), each motion its
        // own: mirrored sweeps, thrusts and chops, rising cuts and launches, dives and flips.
#include "ComboPoses.inl"
        break;
    }
    case AnimationActionLocked: // stunned or locked (EntityData::actionLockTime above zero; AnimationActionLocked)
        bodyRotation[0] += 30.0f;
        leftHandOffset = plasma::Vector<3, float>(-2.0f, 0.0f, 0.0f);
        rightHandOffset = plasma::Vector<3, float>(2.0f, 0.0f, 0.0f);
        leftHandRotation = plasma::Vector<3, float>(-10.0f, -10.0f, 90.0f);
        rightHandRotation = plasma::Vector<3, float>(-10.0f, 10.0f, -90.0f);
        break;
    case AnimationPointWay: {
        // 2.2.15 (the player: NPCs say "the boss is just ahead" and "should do a point animation in the
        // direction of it ... towards the path to the boss"): the body turns to the first leg of the
        // way (m_pointYaw, along the walkable route, not through the wall) and the right arm comes up
        // to point along it, held, then lowered (0-250 raise, held to 1750, lowered by 2000 ms).
        const float t = (float)m_animationTime;
        float turn = m_creature->m_pointYaw - m_creature->m_drawnRotation[2];
        while (turn > 180.0f) turn -= 360.0f;
        while (turn < -180.0f) turn += 360.0f;
        const float up = t < 250.0f ? t / 250.0f : t < 1750.0f ? 1.0f : t < 2000.0f ? (2000.0f - t) / 250.0f : 0.0f;
        const float k = up * up * (3.0f - 2.0f * up);
        creatureRotation[2] = turn;
        rightHandOffset = plasma::Vector<3, float>(0.5f * k, 9.0f * k, 8.0f * k);
        rightHandRotation = plasma::Vector<3, float>(-85.0f * k, 0.0f, 0.0f);
        headRotation[0] = -8.0f * k;
        blendRate = 0.04f;
        m_creature->m_walkAmplitude = 0.0f;
        break;
    }
    case AnimationHamstring: {
        // Patch 733 (the player: "It doesn't even look like I do anything"): the Hamstring technique's low cut, on
        // its own clock (620 ms) so the whole motion shows whatever the weapon's swing speed. The blade is
        // drawn back on the right as the knees bend (0-120 ms), swept through at shin height while the
        // waist and the whole body turn with it (120-270), held at the end of the cut (270-380) and brought
        // back up (380-620). The key poses are Alpha's own sweeps (the left sweep, the two-handed sweep),
        // lowered; a two-handed weapon keeps both hands on the haft.
        typedef plasma::Vector<3, float> V;
        const float t = (float)m_animationTime;
        auto ease = [](float k) { k = k < 0.f ? 0.f : k > 1.f ? 1.f : k; return k * k * (3.f - 2.f * k); };
        const bool twoHanded = m_creature->hasTwoHandedWeapon();
        const V backRot = twoHanded ? V(70.0f, 0.0f, 75.0f) : V(-80.0f, 90.0f, -90.0f);
        const V backOff = twoHanded ? V(0.0f, -1.0f, 5.0f) : V(-10.0f, 6.0f, 4.0f);
        const V cutRot = twoHanded ? V(-78.0f, 0.0f, -65.0f) : V(-112.0f, 58.0f, 0.0f);
        const V cutOff = twoHanded ? V(0.0f, 3.0f, -3.5f) : V(-12.0f, 0.0f, -4.0f);
        V rot, off;
        float twist, crouch, lean, turn;
        if (t < 120.0f) {
            const float k = ease(t / 120.0f);
            rot = k * backRot; off = k * backOff;
            twist = -60.0f * k; crouch = k; lean = -6.0f * k; turn = -18.0f * k;
            blendRate = 0.05f;
        } else if (t < 270.0f) {
            const float k = ease((t - 120.0f) / 150.0f);
            rot = (1.0f - k) * backRot + k * cutRot; off = (1.0f - k) * backOff + k * cutOff;
            twist = -60.0f + 150.0f * k; crouch = 1.0f; lean = -6.0f - 8.0f * k; turn = -18.0f + 50.0f * k;
            footRoll = k * 10.0f;
            blendRate = 0.09f;
        } else if (t < 380.0f) {
            rot = cutRot; off = cutOff;
            twist = 90.0f; crouch = 1.0f; lean = -14.0f; turn = 32.0f;
            footRoll = 10.0f;
            blendRate = 0.05f;
        } else {
            const float k = 1.0f - ease((t - 380.0f) / 240.0f);
            rot = k * cutRot; off = k * cutOff;
            twist = 90.0f * k; crouch = k; lean = -14.0f * k; turn = 32.0f * k;
            blendRate = 0.03f;
        }
        rightHandRotation = rot;
        rightHandOffset = off;
        bodyRotation[2] = twist;
        bodyRotation[0] = lean;
        creatureRotation[2] = turn;
        bodyOffset[2] -= 1.3f * crouch;
        headRotation[0] = -8.0f * crouch;
        if (twoHanded) {
            leftHandOffset = rightHandOffset;
            leftHandPosition = rightHandPosition;
            leftHandPosition[0] += 2.0f;
            leftHandPosition[1] -= 1.0f;
            leftHandRotation = rightHandRotation;
        } else {
            // The off hand is thrown out for balance.
            leftHandOffset = V(3.0f * crouch, -2.0f * crouch, 2.0f * crouch);
        }
        break;
    }
    case AnimationWorkStroke: {
        // 2.2.14 (the player: townsfolk "doing a weird dive looking animation" at their doors): the
        // household's fork, hoe or mallet stroke used AnimationSmash, whose first 500 ms are the
        // smash's leap (the whole body pitched 40 degrees forward, the feet kicked back). This is
        // a stroke made standing: the tool lifted to the shoulder in both hands (0-480 ms), brought
        // down in front (480-720), held a moment and lifted back (720-1250). Only the arms and a
        // little of the waist move; the feet stay planted.
        const float t = (float)m_animationTime;
        auto mix = [](float a, float b, float k) { return a + (b - a) * k; };
        auto ease = [](float k) { k = k < 0.f ? 0.f : k > 1.f ? 1.f : k; return k * k * (3.f - 2.f * k); };
        const plasma::Vector<3, float> rest(1.0f, 4.0f, 5.0f), lifted(1.5f, 2.0f, 12.5f), struck(0.5f, 8.0f, 1.5f);
        plasma::Vector<3, float> hand;
        float tilt, lean;
        if (t < 480.0f) {
            const float k = ease(t / 480.0f);
            hand = rest + k * (lifted - rest);
            tilt = mix(0.0f, 55.0f, k);
            lean = mix(0.0f, 4.0f, k);
            blendRate = 0.02f;
        } else if (t < 720.0f) {
            const float k = ease((t - 480.0f) / 240.0f);
            hand = lifted + k * (struck - lifted);
            tilt = mix(55.0f, -75.0f, k);
            lean = mix(4.0f, -12.0f, k);
            blendRate = 0.05f;
        } else {
            const float k = ease((t - 720.0f) / 530.0f);
            hand = struck + k * (rest - struck);
            tilt = mix(-75.0f, 0.0f, k);
            lean = mix(-12.0f, 0.0f, k);
            blendRate = 0.02f;
        }
        rightHandOffset = hand;
        rightHandRotation = plasma::Vector<3, float>(tilt, 0.0f, 0.0f);
        bodyRotation[0] = lean;
        // The left hand grips the haft just behind the right.
        leftHandOffset = rightHandOffset;
        leftHandRotation = rightHandRotation;
        leftHandPosition = rightHandPosition;
        leftHandPosition[0] -= 0.2f;
        leftHandPosition[1] -= 0.2f;
        leftHandPosition[2] -= 1.0f;
        m_creature->m_walkAmplitude = 0.0f;
        break;
    }
    default:
        // Animations 12, 13, 14, 36 and 64 have no pose of their own.
        break;
    }

    // --- Corrections to the target ---
    if (m_animation == AnimationNone)
        m_animationTime = 0;
    leftShoulderPosition = 0.5f * (leftShoulderPosition + leftHandPosition);
    rightShoulderPosition = 0.5f * (rightShoulderPosition + rightHandPosition);
    // Stunned: the creature falls over, onto its side when the appearance flag is set, else forwards;
    // it is lifted by half the difference of its size across and its height.
    if (m_creature->m_entityData.stunTime > 0) {
        if (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped)) {
            creatureRotation = plasma::Vector<3, float>(0.0f, 90.0f, 0.0f);
            creatureOffset[2] =
                (m_creature->m_entityData.appearance.size[0] - m_creature->m_entityData.appearance.size[2]) * 0.5f;
        } else {
            creatureRotation = plasma::Vector<3, float>(90.0f, 0.0f, 0.0f);
            creatureOffset[2] =
                (m_creature->m_entityData.appearance.size[1] - m_creature->m_entityData.appearance.size[2]) * 0.5f;
        }
    }
    // Climbing a wall: the hands raised.
    if (m_creature->m_entityData.binaryToggles.climbing &&
        (m_creature->m_entityData.flags & (1 << CreatureFlagAtWall))) {
        rightHandOffset[2] += 7.0f;
        leftHandOffset[2] += 7.0f;
        leftHandRotation[0] += 90.0f;
        rightHandRotation[0] += 90.0f;
    }
    // A torch in the left hand is held up.
    if (m_creature->m_entityData.equipment.weaponLeft.id == WeaponTorch) {
        leftHandRotation[0] = 0.0f;
        leftHandOffset[1] += 4.0f;
        leftHandOffset[2] += 4.0f;
    }
    // Leaning forward at speed; less while moving the way the creature pushes.
    if (!(m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped)) &&
        m_creature->m_entityData.currentAbility != AbilityRidePet &&
        m_creature->m_entityData.currentAbility != AbilitySailBoat) {
        if (leaningForward) {
            creatureRotation[0] -= 25.0f;
            headRotation[0] += 10.0f;
        } else {
            // Reads the horizontal velocity components and copies them as a pair.
            plasma::Vector<2, float> horizontal(m_creature->m_entityData.velocity[0],
                                                m_creature->m_entityData.velocity[1]);
            if (horizontal.squaredLength() > 0.1f &&
                (m_creature->m_entityData.acceleration & m_creature->m_entityData.velocity) > 0.0f) {
                creatureRotation[0] -= 10.0f;
                headRotation[0] += 5.0f;
            }
        }
    }

    const int fin=angling::schoolKind(m_creature->m_entityData.questZone[2]);
    if(fin>=0) {
        // The shoal swims by sweeping its hull rather than applying a physics
        // velocity. Read the same interpolated world displacement seen on the
        // bank, in the networked peer's view, and during a hooked run.
        const auto &run=angling::runs[fin];
        const auto now=GetTickCount64();
        const auto &where=m_creature->m_drawnPosition;
        const float yaw=m_creature->m_drawnRotation[2];
        const auto since=now-m_lastFishStroke;
        if(!m_lastFishStroke || since>450) {
            m_lastFishPosition=where;m_lastFishStroke=now;m_fishYaw=yaw;
            m_fishSpeed=m_fishPitch=m_fishTurn=0;
            m_fishPhase=float(m_creature->m_id&15)*.42f;
        } else if(since>=40) {
            const plasma::Vector<3,float> travel(where-m_lastFishPosition);
            const float dt=since*.001f,span=travel.length(),blend=(std::min)(1.f,dt*7.f);
            const float pace=span>5.f?0.f:(std::min)(7.f,span/dt);
            const float bend=std::remainder(yaw-m_fishYaw,360.f);
            m_fishSpeed+=(pace-m_fishSpeed)*blend;
            m_fishTurn+=((std::clamp)(bend/(dt*150.f),-1.f,1.f)-m_fishTurn)*blend;
            const float slope=span>.015f && span<5.f?(std::clamp)(travel[2]/span,-.6f,.6f):0.f;
            m_fishPitch+=(slope-m_fishPitch)*blend;
            m_fishPhase=std::fmod(m_fishPhase+float(since)*run.restBeat*(.23f+.49f*m_fishSpeed),6.2831853f);
            m_lastFishPosition=where;m_lastFishStroke=now;m_fishYaw=yaw;
        }
        const float beat=std::sin(m_fishPhase),work=(std::min)(1.5f,m_fishSpeed*.31f);
        bodyRotation[2]+=beat*run.bodyTurn*(.12f+work)+m_fishTurn*4.5f;
        bodyRotation[0]+=m_fishPitch*13.f;
        tailRotation[2]-=beat*(.82f+.18f*std::abs(beat))*run.tailSweep*(.11f+work)+m_fishTurn*15.f;
        if(fin==angling::Sky)bodyRotation[1]+=beat*5.f*work+m_fishTurn*10.f;
        if(fin==angling::Abyss || fin==angling::Deep)headRotation[0]-=beat*(.3f+work);
    }
    if(m_creature->m_entityData.hostilityType==HostilityPet && m_creature->m_entityData.hp>0) {
        for(const auto &buff:m_creature->m_buffs) {
            if(buff.type!=wollay::CalledToHeel || buff.sourceId!=m_creature->m_entityData.ownerId)continue;
            const float age=float(wollay::HeelMs-buff.timeRemaining);
            if(age<0 || age>=760.f)continue;
            const float lift=std::sin(3.14159265f*age/760.f);
            headRotation[0]-=9.f*lift;headOffset[2]+=.7f*lift;
            bodyRotation[0]-=2.f*lift;tailRotation[2]+=13.f*lift*std::sin(age*.012f);
            break;
        }
        // 2.2.39 (campfire rest): settled by the owner's fire. Low on its tucked legs, chin a little
        // down, a slow breath through the body and a lazy tail. The native blend eases it in and out.
        for(const auto &buff:m_creature->m_buffs) {
            if(buff.type!=wollay::FiresideSettled || buff.timeRemaining<=0)continue;
            const float t=float(m_animationTime)*.001f+float(m_creature->m_id&31);
            creatureOffset[2]-=.12f*m_creature->m_entityData.appearance.size[2];
            headRotation[0]+=9.f+2.f*std::sin(t*.55f);
            bodyRotation[0]+=1.3f*std::sin(t*2.1f);
            tailRotation[2]+=8.f*std::sin(t*1.3f);
            break;
        }
        for(const auto &buff:m_creature->m_buffs) {
            if(buff.type!=wollay::EatingAtMat || buff.timeRemaining<=0)continue;
            const float u=std::clamp(1.f-float(buff.timeRemaining)/wollay::MatMealMs,0.f,1.f);
            const float bend=std::sin(3.14159265f*u);
            headRotation[0]+=bend*(21.f+4.f*std::sin(18.f*u));
            headOffset[2]-=bend*1.45f;bodyRotation[0]+=bend*6.f;
            tailRotation[2]+=bend*std::sin(21.f*u)*12.f;
            break;
        }
    }
    const float work=m_creature->m_fieldWorkingProgress;
    if(work>=0 && work<1 && m_creature->m_entityData.hp>0) {
        const auto station=m_creature->m_fieldWorkingStation;
        const float press=std::sin(3.14159265f*work),swing=std::sin(6.2831853f*work);
        if(station==WorkstationWater) {
            Item flask;flask.category=ItemCategoryMaterial;flask.id=work<.55f?MaterialItemFlask:MaterialItemWaterFlask;flask.level=1;
            m_rightWeaponSprite=spriteManager->itemSprite(&flask);m_leftWeaponSprite=nullptr;
            creatureOffset[2]-=.2f*press;bodyRotation[0]+=18.f*press;headRotation[0]+=12.f*press;
            rightHandOffset+=plasma::Vector<3,float>(-1.2f,2.5f+3.2f*press,1.8f-4.6f*press);
            rightHandRotation[0]+=34.f*press;leftHandOffset+=plasma::Vector<3,float>(1.6f,2.f,.6f);
        } else if(station==WorkstationWorkbench || station==WorkstationAnvil) {
            static const auto mallet=nova::modelSlot("zz-nova-fieldcraft",std::string(42,'z')+"-beech-mallet.cub",-1);
            if(mallet>=0)m_rightWeaponSprite=spriteManager->sprite(mallet);
            rightHandOffset+=plasma::Vector<3,float>(-1.f,1.2f+press*3.6f,2.5f+swing*3.2f);
            rightHandRotation[0]+=-21.f-swing*38.f;
            leftHandOffset+=plasma::Vector<3,float>(1.5f,4.2f,.65f);
            bodyRotation[0]+=press*6.5f;
        } else {
            rightHandOffset+=plasma::Vector<3,float>(swing*1.6f,press*3.3f,2.f+press);
            leftHandOffset+=plasma::Vector<3,float>(1.2f,3.3f,1.4f);
        }
    }
    const bool angler=angling::showingRod(*m_creature);
    if(angler) {
        const auto &rod=m_creature->m_rodCue;
        const float windup=(std::max)(0.f,1.f-rod.age/550.f);
        const float pull=std::clamp(rod.strain,0.f,1.35f);
        const float turns=(rod.flags&angling::ReelIn)?std::sin((rod.age&0x3ffff)*.015f):0.f;
        rightHandOffset={-1.f,7.f-3.f*windup,5.f+windup*8.f+pull*2.f};
        leftHandOffset={5.f,6.f+turns*1.6f,3.f+turns*1.3f+pull*2.f};
        rightHandRotation={-26.f-windup*32.f,5.f,8.f};
        leftHandRotation={-20.f+turns*7.f,-8.f,-25.f};
        bodyTurn=-8.f-pull*5.f;
        headRotation[0]+=5.f*rod.aim[2];
        m_rightWeaponSprite=nullptr;
        m_leftWeaponSprite=nullptr;
    }
    const int pierTag=m_creature->m_entityData.questZone[2];
    if(freight::isCrew(pierTag) && m_creature->m_entityData.hp>0 && freight::duty(pierTag)!=freight::RestWatch) {
        const auto task=freight::duty(pierTag);
        const bool clerk=(pierTag&1)==0;
        const int stock=freight::dockStock(pierTag);
        static const std::string prefix=std::string(51,'z')+"-quay-";
        static const std::string ledger=prefix+"slate.cub",line=prefix+"line.cub";
        const int slot=nova::modelSlot("zz-nova-fieldcraft",clerk?ledger:line,-1);
        m_leftWeaponSprite=nullptr;
        m_rightWeaponSprite=slot>=0?spriteManager->sprite(slot):nullptr;
        // 2.2.21: each hand on the quay keeps a stroke of their own (hashed phase, 80-120% pace).
        unsigned crew=unsigned(m_creature->m_id)^unsigned(m_creature->m_id>>32)^0x71756179u;
        crew^=crew>>16;crew*=0x7feb352du;crew^=crew>>15;crew*=0x846ca68bu;crew^=crew>>16;
        const float stroke=std::sin(float((GetTickCount64()+crew%100000u)%100000ull)*.003491f*(.8f+float((crew>>17)&255u)/637.5f));
        if(task==freight::CarryLoad && stock && ((stock-1)&7)<=4) {
            const int family=(stock-1)&7;
            const auto lot=wollay::tradingCargo(wollay::Biome(family))[2];
            Item cargo;cargo.category=ItemCategoryMaterial;cargo.id=static_cast<unsigned char>(lot.item);
            cargo.material=static_cast<unsigned char>(lot.material);cargo.modifier=freight::stamp(0,0);cargo.formulaCategory=family+1;
            m_rightWeaponSprite=spriteManager->itemSprite(&cargo);
            rightHandOffset={-2.f,6.f,3.f};leftHandOffset={3.f,6.f,3.f};
            rightHandRotation={-12.f,0.f,5.f};leftHandRotation={-12.f,0.f,-5.f};
            rightWeaponScale*=.77f;
        } else if(clerk) {
            rightHandOffset={-2.f,4.f,3.f};leftHandOffset={2.f,4.f+stroke,5.f};
            rightHandRotation={-15.f,-10.f,4.f};leftHandRotation={-24.f+stroke*4.f,0.f,-12.f};
            headRotation[0]+=9.f;
        } else {
            rightHandOffset={-2.f,3.f+stroke,2.f};leftHandOffset={3.f,4.f,4.f+stroke};
            rightHandRotation={-8.f,3.f,4.f};leftHandRotation={-10.f,0.f,-8.f};
        }
    }
    const auto &cook=m_creature->m_entityData;
    const bool portOven=cook.questZone[2]==(wollay::PortResidentTag|1) &&
                        (cook.questZone[1]&wollay::TendingPortOven);
    const bool wardOven=wollay::wardRole(*m_creature)==wollay::Baker &&
                        (wollay::wardActions(*m_creature)&wollay::AtWork);
    if((portOven || wardOven) && cook.hp>0 && cook.currentAbility==AbilityNone && !m_creature->m_opponentId) {
        // Knead, slide the tray into the heat and draw it back at chest height.
        const float t=float((cook.timeSinceAbility%3800+3800)%3800)/3800.f;
        const float reach=(std::max)(0.f,std::sin((t-.27f)*5.9f));
        Item food;food.category=ItemCategoryConsumable;
        food.id=portOven && (cook.questZone[1]&8)?ConsumableGinsengSoup:ConsumablePumpkinMuffin;
        food.level=1;
        m_rightWeaponSprite=spriteManager->itemSprite(&food);m_leftWeaponSprite=nullptr;
        rightHandOffset={-2.4f,3.8f+5.2f*reach,3.2f+.65f*reach};
        leftHandOffset={2.5f,4.2f+4.8f*reach,3.4f+.45f*reach};
        rightHandRotation={-8.f-12.f*reach,0.f,5.f};leftHandRotation={-9.f-7.f*reach,0.f,-5.f};
        headRotation[0]+=4.f+5.f*reach;bodyRotation[0]+=5.5f*reach;
    }
    // Patch 733 (the player: "it should be like something that you carry"): a cook's crate of ingredients fills
    // both arms, held in front of the chest; nothing else is in the hands (GameControllerRender.cpp draws it).
    if(supply_view::carriedBy(m_creature->m_id) && cook.hp>0) {
        const float sway=std::sin(m_creature->m_walkPhase)*.25f;
        m_rightWeaponSprite=nullptr;m_leftWeaponSprite=nullptr;
        rightHandOffset={-3.1f,5.6f,2.7f+sway};leftHandOffset={3.1f,5.6f,2.7f-sway};
        rightHandRotation={-12.f,0.f,10.f};leftHandRotation={-12.f,0.f,-10.f};
        bodyRotation[0]-=3.f;
    }
    if(wollay::wardRole(*m_creature)==wollay::Merchant && m_animation==AnimationPresentItem &&
       (wollay::wardActions(*m_creature)&(wollay::AtWork|wollay::CarryingBowl))==(wollay::AtWork|wollay::CarryingBowl)) {
        // 2.2.11 (CookOrders.inl): a skewer held out over the grill and turned.
        const float t=float(m_animationTime%4200)/4200.f;
        const float turn=std::sin(t*6.2831853f);
        Item spit;spit.category=ItemCategoryConsumable;spit.id=ConsumableMushroomSpit;spit.level=1;
        m_rightWeaponSprite=spriteManager->itemSprite(&spit);m_leftWeaponSprite=nullptr;
        rightHandOffset={-2.2f,6.2f,2.6f};leftHandOffset={2.4f,4.6f,3.f};
        rightHandRotation={-18.f,turn*25.f,5.f};leftHandRotation={-10.f,0.f,-6.f};
        headRotation[0]+=8.f;
    }
    if(wollay::wardRole(*m_creature)==wollay::Keeper && m_animation==AnimationPresentItem) {
        const int work=wollay::wardActions(*m_creature);
        if((work&wollay::AtInn) && (work&(wollay::CarryingBowl|wollay::AtWork))) {
            const float t=float(m_animationTime%6100)/6100.f;
            auto pulse=[t](float a,float b) {
                if(t<=a || t>=b)return 0.f;
                const float s=std::sin((t-a)*3.14159265f/(b-a));
                return s*s;
            };
            const bool serving=(work&wollay::CarryingBowl)!=0;
            const float reach=pulse(.08f,.57f),lower=pulse(.1f,.37f),lift=pulse(.34f,.69f);
            rightHandOffset={-2.1f,2.8f+reach*(serving?4.6f:2.8f),2.1f+lift*1.6f-lower*(serving?.5f:2.2f)};
            leftHandOffset={2.3f,2.6f+reach*1.7f,2.2f+lift*.9f};
            rightHandRotation={serving?-4.f:-6.f-18.f*lower,0.f,5.f};
            leftHandRotation={-9.f,0.f,-6.f};
            headRotation[0]+=6.f*lower-3.f*lift;
        }
    }
    // Patch 733 (the player: "walk up to you holding it out as an item, and then you can grab it"): a cook with
    // this traveler's finished order holds the dish out in both hands, at chest height.
    const Item *portion=served::heldBy(m_creature->m_id);
    const bool servingMeal=portion && cook.hp>0 && cook.currentAbility==AbilityNone && !m_creature->m_opponentId;
    if(servingMeal) {
        const float bob=std::sin(float(GetTickCount64()%2400ull)*.002618f);
        m_rightWeaponSprite=spriteManager->itemSprite(portion);m_leftWeaponSprite=nullptr;
        if(!m_rightWeaponSprite)m_rightWeaponSprite=spriteManager->sprite(SpriteSnowBerryMash);
        if(m_rightWeaponSprite) {
            const int width=(std::max)(1,(std::max)(int(m_rightWeaponSprite->sizeX()),int(m_rightWeaponSprite->sizeY())));
            rightWeaponScale=std::clamp(7.5f/float(width),.25f,1.f);
        }
        rightWeaponTurn={0.f,0.f,0.f};
        rightHandOffset={-1.7f,7.6f,3.5f+.25f*bob};leftHandOffset={1.9f,7.2f,3.3f+.25f*bob};
        rightHandRotation={-8.f,0.f,5.f};leftHandRotation={-9.f,0.f,-5.f};
        headRotation[0]+=5.f;bodyRotation[0]+=3.f;
    }
    const auto workCue=m_creature->m_entityData.questZone[1];
    const int workTag=m_creature->m_entityData.questZone[2];
    const int worker=workTag&255;
    const bool working=(workCue & ~3)==wollay::BuilderCue && (workTag&0xffff0000)==wollay::PilgrimTag &&
        (worker==wollay::WestBuilder || worker==wollay::EastBuilder);
    if(working) {
        static const auto prefix=std::string(42,'z');
        static const std::string mallet=prefix+"-beech-mallet.cub",pick=prefix+"-dressing-pick.cub";
        const bool stone=m_creature->m_entityData.equipment.weaponRight.id==WeaponIronPickaxe;
        const int slot=nova::modelSlot("zz-nova-fieldcraft",stone?pick:mallet,-1);
        if(slot>=0)if(auto *tool=spriteManager->sprite(slot))m_rightWeaponSprite=tool;
        const int pose=wollay::workPose(workCue);
        const bool raised=pose==wollay::RaiseTool,hit=pose==wollay::StrikeJoint;
        rightHandOffset=raised?plasma::Vector<3,float>{-1.f,-1.f,10.f}:
            hit?plasma::Vector<3,float>{-2.f,9.f,1.f}:plasma::Vector<3,float>{-1.f,3.f,4.f};
        rightHandRotation={raised?-75.f:hit?35.f:-15.f,4.f,-10.f};
        leftHandOffset={3.f,hit?7.f:5.f,3.f};leftHandRotation={-16.f,-6.f,-20.f};
        bodyRotation[0]+=raised?-4.f:hit?12.f:3.f;
        bodyRotation[2]+=raised?-9.f:hit?6.f:0.f;
        headRotation[0]+=hit?8.f:4.f;
    }
    if(const int shift=town_depths::mineShiftPhase(m_creature->m_entityData.questZone[2]);shift &&
       m_creature->m_entityData.hp>0 && m_creature->m_entityData.currentAbility==AbilityNone) {
        const int depthTag=m_creature->m_entityData.questZone[2];
        const auto job=town_depths::roleOf(depthTag);
        const int theme=town_depths::themeOf(depthTag);
        const bool raised=shift==1,contact=shift==2;
        m_leftWeaponSprite=nullptr;m_rightWeaponSprite=nullptr;
        auto held=[&](int prefix,const char *suffix) -> Sprite * {
            const int slot=nova::modelSlot("zz-nova-fieldcraft",std::string(prefix,'z')+suffix,-1);
            return slot>=0?spriteManager->sprite(slot):nullptr;
        };
        if(job==town_depths::LakeCook) {
            m_leftWeaponSprite=held(65,"-dipper-reedwake-bowl.cub");
            auto ingredient=fieldcraft::catalogItem(fieldcraft::Herb+2);
            m_rightWeaponSprite=spriteManager->itemSprite(&ingredient);
            leftHandOffset={3.5f,5.f,3.f};
            rightHandOffset={-1.f,contact?7.f:4.f,raised?7.f:2.f};
            rightHandRotation={raised?-34.f:24.f,contact?20.f:0.f,-8.f};
        } else if(job==town_depths::LakeGuide || (job==town_depths::Surveyor && theme==2)) {
            m_leftWeaponSprite=held(51,"-quay-line.cub");
            rightHandOffset={-2.f,raised?5.f:8.f,raised?6.f:3.f};
            leftHandOffset={3.f,contact?6.f:4.f,4.f};rightHandRotation={-20.f,10.f,contact?-30.f:-9.f};
        } else if(job==town_depths::Quartermaster || theme==3) {
            auto sample=fieldcraft::catalogItem(job==town_depths::Quartermaster?
                mine_counter::item(theme,mine_counter::Specimen):fieldcraft::Herb+theme);
            m_rightWeaponSprite=spriteManager->itemSprite(&sample);
            rightHandOffset={-2.f,raised?4.f:7.f,raised?6.f:2.f};
            leftHandOffset={3.f,5.f,2.f};rightHandRotation={-22.f,10.f,-12.f};
        } else if(theme==5) {
            m_leftWeaponSprite=held(51,"-quay-slate.cub");
            rightHandOffset={0.f,contact?7.f:4.f,contact?4.f:6.f};
            leftHandOffset={4.f,6.f,4.f};rightHandRotation={-24.f,7.f,-16.f};
        } else {
            m_rightWeaponSprite=theme==1?held(42,"-beech-mallet.cub"):held(42,"-dressing-pick.cub");
            rightHandOffset={-2.f,raised?0.f:contact?8.f:3.f,raised?9.f:contact?1.f:5.f};
            rightHandRotation={raised?-66.f:contact?29.f:-17.f,4.f,-9.f};
            leftHandOffset={4.f,6.f,4.f};
        }
        headRotation[0]+=contact?8.f:4.f;bodyRotation[0]+=contact?7.f:2.f;
    }

    const int springRole=m_creature->m_entityData.questZone[2];
    if (m_creature->m_entityData.hp>0 && m_creature->m_entityData.currentAbility==AbilityNone &&
        (local::showingWork(springRole,local::Cook) || local::showingWork(springRole,local::WeaverGuest))) {
        const bool serving=local::showingWork(springRole,local::Cook);
        const float stroke=std::sin(m_animationTime*(serving?.0021f:.004f));
        if (serving) {
            static const int bowl=nova::modelSlot("zz-nova-fieldcraft",std::string(65,'z')+"-dipper-reedwake-bowl.cub",-1);
            if (bowl>=0) m_leftWeaponSprite=spriteManager->sprite(bowl);
            leftHandOffset={3.5f,5.f+stroke,3.f};
            rightHandOffset={-2.f,6.f+stroke,3.f+1.1f*stroke};
        } else {
            Item fibre;fibre.category=ItemCategoryMaterial;fibre.id=MaterialItemFiber;fibre.material=ItemMaterialPlant;
            m_leftWeaponSprite=spriteManager->itemSprite(&fibre);
            leftHandOffset={3.f,5.f,5.f};rightHandOffset={-2.f,6.f+stroke,5.f-stroke};
        }
    }
    const bool springSong=local::holdingVerse(springRole);
    if(m_creature->m_entityData.hp>0 && (springSong || (m_creature->m_reedGestureMs>0 &&
       wollay::campTool(m_creature->m_entityData.equipment.special,wollay::ReedPipe)))) {
        const float remaining=springSong?float(480+int(m_animationTime)%280):float(m_creature->m_reedGestureMs);
        const float lift=std::clamp((1080.f-remaining)/115.f,0.f,1.f)*std::clamp(remaining/140.f,0.f,1.f);
        const float finger=std::sin((1080.f-remaining)*.01496f);
        leftHandOffset+=plasma::Vector<3,float>{4.f,6.6f,6.1f+finger*.28f}*lift;
        rightHandOffset+=plasma::Vector<3,float>{-3.f,6.8f,6.8f-finger*.22f}*lift;
        headRotation[0]+=4.f*lift;headRotation[2]-=3.f*lift;
        m_rightWeaponSprite=nullptr;m_leftWeaponSprite=nullptr;
    }
    // 2.2.39: the lute held across the body and strummed, or the hand drum held at the hip and struck,
    // for as long as the player's notes keep the gesture alive (Lifeways.h).
    const int instrumentHeld=lifeway::instrument(m_creature->m_entityData.equipment.special);
    if(m_creature->m_entityData.hp>0 && m_creature->m_reedGestureMs>0 &&
       (instrumentHeld==lifeway::Lute || instrumentHeld==lifeway::Drum)) {
        const float remaining=float(m_creature->m_reedGestureMs);
        const float hold=std::clamp(remaining/160.f,0.f,1.f);
        const float stroke=std::sin(std::clamp((1080.f-remaining)/140.f,0.f,1.f)*3.14159f);
        m_leftWeaponSprite=spriteManager->itemSprite(&m_creature->m_entityData.equipment.special);
        m_rightWeaponSprite=nullptr;
        if(instrumentHeld==lifeway::Lute) {
            leftHandOffset={3.5f,5.f,3.f+.6f*hold};
            rightHandOffset={-2.f,5.5f+.6f*stroke,2.6f+1.1f*stroke*hold};
        } else {
            leftHandOffset={3.f,4.f,1.5f};
            rightHandOffset={-1.f,5.f,2.4f+1.6f*stroke*hold};
        }
        headRotation[0]+=5.f*hold;
    }
    const auto &reader=m_creature->m_entityData;
    const bool reading=reader.binaryToggles.readingChronicle && reader.hp>0 &&
        reader.hostilityType==HostilityPlayer && reader.currentAbility==AbilityNone && !reader.binaryToggles.gliding;
    const float elapsed=float((std::max)(0,milliseconds));
    m_bookOpening=std::clamp(m_bookOpening+(reading?elapsed/420.f:-elapsed/230.f),0.f,1.f);
    if(m_bookOpening>0.f) {
        const float lift=m_bookOpening*m_bookOpening*(3.f-2.f*m_bookOpening);
        const float grip=2.1f+2.7f*lift;
        // Each detached hand takes the fore edge; the spine rises between them.
        leftHandOffset+=lift*(plasma::Vector<3,float>(-grip,6.5f,1.9f)-leftHandPosition);
        rightHandOffset+=lift*(plasma::Vector<3,float>(grip,6.5f,1.9f)-rightHandPosition);
        headRotation[0]+=12.f*lift;
        m_rightWeaponSprite=nullptr;m_leftWeaponSprite=nullptr;
    }
    const auto bondedForm=wollay::fittedSlimeForm(*m_creature);
    if(bondedForm!=wollay::SlimeForm::Young && m_creature->m_entityData.hp>0) {
        // Work in original sprite units. The native squash, contact and
        // footsteps still lead the motion; the new crest follows that body.
        const float stride=std::clamp(float(m_creature->m_walkAmplitude),0.f,1.f);
        const float arc=std::sin(float(m_creature->m_walkPhase));
        if(m_creature->m_entityData.appearance.tailRotation< -6.f) {
            bodyOffset[2]-=.8f;
            headRotation[0]+=7.f;
            tailRotation[0]-=4.f*stride;
        } else if(bondedForm==wollay::SlimeForm::Crystal) {
            bodyRotation[1]+=2.8f*arc*stride;
            tailRotation[0]-=4.f*std::max(0.f,-arc)*stride;
        } else if(bondedForm==wollay::SlimeForm::Volcanic) {
            bodyOffset[2]-=1.25f*std::max(0.f,-arc)*stride;
            tailRotation[0]+=6.f*arc*stride;
        } else if(bondedForm==wollay::SlimeForm::Storm) {
            const float flick=std::sin(2.f*float(m_creature->m_walkPhase));
            bodyOffset[2]+=.65f*std::abs(flick)*stride;
            tailRotation[1]+=8.f*flick*stride;
        } else {
            bodyOffset[2]+=(.55f+.48f*arc)*stride;
            tailRotation[1]+=3.5f*arc*stride;
        }
    }
    NovaPoseFrame frame {shader->getDevice(), view, projection, originX.raw / 65536.0, originY.raw / 65536.0,
                         bodyRotation, headRotation, bodyOffset, leftHandOffset, rightHandOffset,
                         leftHandRotation, rightHandRotation};
    if (milliseconds > 0 && nova::active(nova::Pose))
        nova::fire(nova::Pose, milliseconds, {nullptr, m_creature}, {{"frame", &frame}});

    // Pose the native head and trunk before their existing hierarchical blend.
    // Feet, articulated wings, teeth, mounted shell and equipped weapons keep
    // their Alpha pivots, aim and gait. The release visibly settles after a miss.
    const int fieldKind=fieldcraft::kind(m_creature->m_entityData.questZone);
    if(fieldKind>=0 && !m_creature->m_buffs.empty() && m_creature->m_entityData.hp>0) {
        const int shape=fieldKind%10,wind=fieldcraft::fieldWindup(shape);
        struct Gesture {float bow,turn,tip,lean;};
        static constexpr Gesture gesture[]={
            {19, 0, 14, 0},{12,-5,  5, 8},{24, 0,-15, 0},{-9, 0,-19, 0},{15,12,12,-8},
            { 6,-13, 4,11},{-6, 7, -9,-12},{ 7,0,-24, 0},{15,-13, 9,-7},{18,0,10,0}};
        for(const auto &buff:m_creature->m_buffs) {
            if(buff.type!=fieldcraft::PoseSignal || buff.timeRemaining<=0)continue;
            const int until=buff.timeRemaining-fieldcraft::FieldRecovery;
            float pose=0;
            if(until>0)pose=std::clamp(1.f-float(until)/wind,0.f,1.f);
            else {
                const float t=float(-until)/fieldcraft::FieldRecovery;
                pose=t<.22f?1.f-7.1f*t:-.56f*(1.f-t)/.78f;
            }
            const auto &g=gesture[shape];
            bodyRotation[0]+=g.bow*pose;bodyRotation[1]+=g.lean*pose;
            headRotation[0]+=g.tip*pose;headRotation[2]+=g.turn*pose;
            // Hold the planted anticipation, then release through the body's own joints.
            // A buried animal comes up under its mark; a fan banks and a hunter
            // turns its shoulders across the crossing cuts.
            const float release=until>0?0.f:std::sin(3.14159265f*std::clamp(-float(until)/fieldcraft::FieldRecovery,0.f,1.f));
            switch(shape) {
            case 0: bodyOffset[1]-=pose*.85f;headOffset[1]+=release*1.45f;break;
            case 1: bodyRotation[2]+=release*13.f;bodyOffset[2]-=pose*.8f;break;
            case 2: bodyOffset[2]-=pose*1.35f;headOffset[2]+=release*2.2f;break;
            case 3: bodyRotation[1]+=release*17.f;bodyOffset[2]+=release*.72f;break;
            case 4: headOffset[2]+=pose*.9f-release*1.75f;break;
            case 5: tailRotation[2]+=pose*18.f-release*29.f;break;
            case 6: headRotation[2]+=release*12.f;bodyOffset[1]-=release*.8f;break;
            case 7: headOffset[1]+=pose*.65f;bodyOffset[2]+=release*.65f;break;
            case 8: bodyRotation[2]+=pose*9.f-release*22.f;break;
            case 9: bodyOffset[2]+=pose*.75f-release*1.15f;break;
            }
            break;
        }
    }
    const auto &winged=m_creature->m_entityData;
    const bool flightPose=!customBody && winged.hp>0.f && (winged.race==RaceCrow ||
        rookery::resident(winged.race,winged.questZone[2],winged.hostilityType));
    const auto &flight = m_creature->m_animationState.m_crowFlight;
    if (flightPose) {
        // Ground contact releases the toes again without a half-step frozen in the air.
        const float groundWeight = 1.f - flight.airborne;
        leftFootSwing = leftFootSwing * groundWeight - 12.f * flight.tuck;
        rightFootSwing = rightFootSwing * groundWeight - 12.f * flight.tuck;
        leftFootLift = leftFootLift * groundWeight + 4.1f * flight.tuck;
        rightFootLift = rightFootLift * groundWeight + 4.1f * flight.tuck;
        leftFootPosition[1] += 2.f * flight.reach - 2.5f * flight.tuck;
        rightFootPosition[1] += 2.f * flight.reach - 2.5f * flight.tuck;
        // Feet reaching for a perch lower together; the launch crouch bends both
        // legs at once before the first downstroke. Neither alternates.
        leftFootLift -= 1.2f * flight.reach;
        rightFootLift -= 1.2f * flight.reach;
        leftFootSwing += 18.f * flight.reach + 10.f * flight.crouch;
        rightFootSwing += 18.f * flight.reach + 10.f * flight.crouch;
        bodyOffset[2] -= 1.1f * flight.crouch;
        headRotation[0] += 9.f * flight.crouch - 6.f * flight.brake;
        creatureRotation[0] += flight.pitch;
        creatureRotation[1] += flight.bank;
    }
    const bool canopyOpen=m_wingsSprite && wollay::imperialReliefTrooper(m_creature->m_entityData.questZone[2]);
    if (canopyOpen) {
        // Catch the shoulder risers. The ordinary rest target blends back in
        // after touchdown, with both troopers still wearing the same helmet.
        leftHandOffset += plasma::Vector<3,float>(-1.f,1.f,3.5f);
        rightHandOffset += plasma::Vector<3,float>(1.f,1.f,3.5f);
        leftHandRotation[0]-=48.f;
        rightHandRotation[0]-=48.f;
        bodyRotation[0]-=4.f;
    }

    // Native Alpha hands remain detached. Each carried object is subsequently placed on
    // the same transformed hand. Only these named civilian work states own the joints.
    const int homeTag=m_creature->m_entityData.questZone[2];
    // 2.2.11: not while the household plays its work stroke (GameControllerRender), whose hands
    // the stroke itself moves.
    if(m_creature->m_entityData.currentAbility==AbilityNone && wollay::orders::tendingDoor(homeTag) &&
       m_animation==AnimationNone) {
        namespace work=wollay::orders;
        const int activity=(homeTag>>8)&255,trade=homeTag&255;
        const bool lifting=activity==work::DoorReach || activity==work::StallReach;
        const bool hoop=trade==work::CooperTrade,cloth=trade==work::LinenTrade;
        leftHandOffset={cloth?3.2f:1.8f,4.3f,hoop?2.2f:2.8f};
        rightHandOffset={cloth && lifting?-1.0f:-2.8f,lifting?3.5f:5.8f,
                         lifting?(hoop?6.1f:4.6f):2.0f};
        rightHandRotation[0]=lifting?(hoop?-45.f:-14.f):14.f;
        bodyRotation[0]+=lifting?-3.f:6.f;
    } else if(m_creature->m_entityData.currentAbility==AbilityNone && country::traveller(homeTag) &&
              country::job(homeTag)==country::Reader && country::watch(homeTag)==country::AtRemains) {
        const float rub=std::sin(float(m_creature->m_entityData.timeSinceAbility%1030)*.0061f);
        leftHandOffset={2.1f,5.9f,2.6f};rightHandOffset={-2.2f+rub*1.25f,6.1f,3.0f+rub*.35f};
        rightHandRotation[0]=-19.f;bodyRotation[0]+=7.f;
    } else if(m_creature->m_entityData.currentAbility==AbilityNone &&
              (wollay::orders::talkPose(homeTag) || m_creature->m_streetTalk) &&
              m_creature->m_entityData.velocity[0]*m_creature->m_entityData.velocity[0]+
              m_creature->m_entityData.velocity[1]*m_creature->m_entityData.velocity[1]<.1f) {
        // 2.2.9: a guild hall actor or a townsperson talking with someone (the open hand rising and
        // turning as they make a point, the head nodding with it), or a desk keeper writing in the
        // ledger on the counter (head down, the pen hand moving in small strokes).
        // 2.2.17 (StreetTalk.h): in a street conversation the client's turn wins: the one speaking
        // makes their points, the others listen (pose 3: hands at rest, a slow nod now and then).
        // 2.2.21 (the player: every receptionist wiped the desk at the same moment): a hashed phase over the
        // whole cycle and a pace of 80-120% of its own per person (was id&1023, a few ms apart for
        // neighbours spawned together), so nobody writes or gestures in step with the next.
        unsigned own=unsigned(m_creature->m_id)^unsigned(m_creature->m_id>>32)^0x67657374u;
        own^=own>>16;own*=0x7feb352du;own^=own>>15;own*=0x846ca68bu;own^=own>>16;
        const float t=float((unsigned(m_creature->m_entityData.timeSinceAbility)+own%100000u)%100000u)*(.8f+float((own>>17)&255u)/637.5f);
        const int pose=m_creature->m_streetTalk==1?1:m_creature->m_streetTalk==2?3:wollay::orders::talkPose(homeTag);
        if(pose==3) {
            const float nod=std::sin(t*.0031f);
            headRotation[0]+=nod>.55f?(nod-.55f)*14.f:0.f;
            headRotation[1]+=2.5f*std::sin(t*.0013f);
        } else if(pose==1) {
            const float point=std::sin(t*.0042f),turn=std::sin(t*.0023f+1.3f);
            rightHandOffset={-2.9f+turn*.6f,5.4f+point*.9f,2.9f+(point>0.f?point:0.f)*2.2f};
            leftHandOffset={2.6f,4.6f,1.4f+(turn>.6f?(turn-.6f)*3.f:0.f)};
            rightHandRotation[0]=-24.f*(point>0.f?point:0.f);
            headRotation[0]+=4.f*std::sin(t*.0061f);
            bodyRotation[0]+=2.f;
        } else {
            const float stroke=std::sin(t*.011f),line=std::sin(t*.0017f);
            leftHandOffset={2.4f,6.0f,2.0f};rightHandOffset={-1.4f+line*1.1f,6.3f+stroke*.35f,2.2f};
            rightHandRotation[0]=-21.f;bodyRotation[0]+=8.f;headRotation[0]+=16.f;
        }
    } else if(m_creature->m_entityData.currentAbility==AbilityNone &&
              (homeTag&0xffff0000)==wollay::CrossworkTag && (homeTag&4)) {
        const int trade=(homeTag>>8)&255,stage=(homeTag>>4)&7;
        const float press=stage<=2?float(stage)/2.f:1.f-float(stage-2)/2.f;
        const bool splitting=trade==0 || trade==4;
        rightHandOffset={-3.5f,4.8f+press*2.6f,5.8f-press*(splitting?3.5f:1.4f)};
        leftHandOffset={3.8f,5.2f+press,2.4f};bodyRotation[0]+=5.f+3.f*press;
        rightHandRotation[0]+=(splitting?-52.f:-14.f)*(1.f-press);
    } else if(m_creature->m_entityData.currentAbility==AbilityNone && (wollay::orders::fieldLoad(homeTag) ||
              country::loaded(homeTag) || wollay::crossingHand(homeTag))) {
        // The lower hand bears the fruit, the other steadies its outside on the walk.
        rightHandOffset={-3.3f,4.f,2.8f};
        leftHandOffset={4.1f,4.8f,3.6f};
        bodyRotation[0]-=4.f;
    }

    const auto &bindingCast=m_creature->m_bindCast;
    if(!attackMotion && bindingCast.phase==binding::Draw && bindingCast.duration>0) {
        const float draw=binding::smooth(float(bindingCast.frameAge)/bindingCast.duration);
        if(bindingCast.kind==schools::Entangle || bindingCast.kind==schools::RunningSnare) {
            rightHandOffset+=plasma::Vector<3,float>(.8f,-3.1f,.65f)*draw;
            leftHandOffset+=plasma::Vector<3,float>(-.8f,2.f,.75f)*draw;
            bodyRotation[2]+=9.f*draw;
        } else if(bindingCast.kind==schools::ShadowBind) {
            bodyRotation[0]+=9.f*draw;leftFootSwing+=8.f*draw;
            rightHandOffset+=plasma::Vector<3,float>(-.8f,2.7f,-1.5f)*draw;
        } else {
            const float open=std::sin(draw*2.45f);
            leftHandOffset+=plasma::Vector<3,float>(-2.f*open,1.45f*draw,2.1f*draw);
            rightHandOffset+=plasma::Vector<3,float>(2.f*open,2.15f*draw,1.75f*draw);
        }
    }
    // Shape the native detached hand joints throughout a charged move. The
    // observer reconstructs the same family from the equipment on the cast cue.
    if(m_skillPoseLength<=0 && !chargedMotion && cast.poseMs>0 && cast.poseLength>0 && m_animation!=AnimationActionLocked) {
        const bool preparing=cast.pose==journey::Windup;
        const int art=preparing?cast.windupArt:cast.pose;
        const float passed=float(cast.poseLength-cast.poseMs);
        const float load=std::clamp(passed/300.f,0.f,1.f);
        const float t=std::clamp(passed/float(cast.poseLength),0.f,1.f);
        if(art==journey::FormShift) {
            const float open=std::sin(t*3.14159f);
            bodyRotation[2]-=12.f*open;
            rightHandOffset+=plasma::Vector<3,float>(-2.7f,3.2f,2.1f)*open;
            leftHandOffset+=plasma::Vector<3,float>(2.2f,3.6f,3.2f)*open;
            rightHandRotation[2]-=38.f*open;leftHandRotation[0]+=17.f*open;
        } else if(art==journey::Limit || art==journey::Forbidden) {
            const bool dark=art==journey::Forbidden;
            const float brace=(1.f-t)*(.58f+.42f*std::sin(t*3.14159f));
            creatureOffset[2]-=.17f*brace;bodyRotation[0]+=(dark?24.f:13.f)*brace;
            rightHandOffset+=plasma::Vector<3,float>(dark?-3.f:-1.f,dark?1.5f:4.8f,dark?2.1f:3.6f)*brace;
            leftHandOffset+=plasma::Vector<3,float>(dark?3.f:2.f,dark?1.6f:2.9f,dark?1.8f:.6f)*brace;
            rightFootSwing-=17.f*brace;leftFootSwing+=12.f*brace;
        } else if(art==journey::Finisher || art==journey::Fusion || art==journey::FollowUp) {
            const float push=std::sin(std::clamp(t/.7f,0.f,1.f)*3.14159f)*(1.f-.42f*t);
            const float side=cast.companyReply?1.f:-1.f;
            const float reach=art==journey::Fusion?3.4f:5.f;
            const float height=art==journey::FollowUp?4.7f:art==journey::Fusion?2.6f:side*2.5f;
            bodyRotation[2]+=side*25.f*push;bodyRotation[0]-=reach*2.f*push;
            rightHandOffset+=plasma::Vector<3,float>(side*1.9f,reach,height)*push;
            leftHandOffset+=plasma::Vector<3,float>(side*-2.f,1.8f,-height*.50f)*push;
            rightHandRotation[0]+=side*38.f*push;rightFootLift+=2.f*push;
        } else if(art==journey::AirDash) {
            const float lead=(1.f-t)*(1.f-.4f*t);
            bodyRotation[0]-=27.f*lead; bodyRotation[2]+=9.f*lead;
            rightHandOffset+=plasma::Vector<3,float>(1.5f,3.7f,2.6f)*lead;
            leftHandOffset+=plasma::Vector<3,float>(-1.4f,-2.8f,-.9f)*lead;
            rightFootLift+=3.5f*lead;rightFootSwing-=30.f*lead;leftFootSwing+=28.f*lead;
        } else if(art==journey::Grapple && cast.hookViewMs>0) {
            bodyRotation[0]+=13.f;bodyRotation[2]-=17.f;
            rightHandOffset+=plasma::Vector<3,float>(1.2f,4.8f,5.f);
            leftHandOffset+=plasma::Vector<3,float>(-1.1f,1.7f,2.4f);
            rightFootLift+=2.3f;leftFootLift+=3.7f;leftFootSwing-=19.f;rightFootSwing+=12.f;
        } else if(art==journey::GliderDive) {
            const float tuck=(std::min)(1.f,.5f+t*2.f);
            bodyRotation[0]-=31.f*tuck;
            rightHandOffset+=plasma::Vector<3,float>(2.5f,-2.f,.8f)*tuck;
            leftHandOffset+=plasma::Vector<3,float>(-2.5f,-2.f,1.2f)*tuck;
            rightFootLift+=2.7f*tuck;leftFootSwing-=12.f*tuck;rightFootSwing+=18.f*tuck;
        } else if(art==journey::AirCombo) {
            // Lift, cross and fall through. The shaft follows the equipped hand.
            const int beat=cast.airBeat;
            const float stroke=.32f+.68f*std::sin(3.14159f*(.11f+.84f*t));
            const float rise=beat==1?4.9f:beat==2?1.1f:-3.8f;
            bodyRotation[2]+=(beat==2?-28.f:23.f)*stroke;
            bodyRotation[0]+=(beat==1?9.f:beat==3?-15.f:0.f)*stroke;
            rightHandOffset+=plasma::Vector<3,float>(beat==2?-3.1f:2.1f,4.7f,rise)*stroke;
            rightHandRotation[0]+=(beat==3?52.f:beat==1?-38.f:8.f)*stroke;
            rightHandRotation[2]+=(beat==2?-62.f:24.f)*stroke;
            leftHandOffset+=plasma::Vector<3,float>(-1.8f,-1.7f,-rise*.47f)*stroke;
            leftFootLift+=(beat==2?3.2f:1.f)*stroke;rightFootLift+=(beat==2?1.1f:2.9f)*stroke;
            rightFootSwing+=(beat==3?-18.f:21.f)*stroke;
        } else if(art==journey::BladeTornado) {
            if(preparing) {
                bodyRotation[2]-=32.f*load;
                rightHandOffset+=plasma::Vector<3,float>(2.6f,-3.5f,-1.8f)*load;
                leftHandOffset+=plasma::Vector<3,float>(-1.8f,2.7f,2.3f)*load;
            } else {
                const float low=std::sin(journey::arcProgress(0,int(passed))*3.14159f);
                const float high=std::sin(journey::arcProgress(1,int(passed))*3.14159f);
                rightHandOffset+=plasma::Vector<3,float>(2.4f,5.2f,-2.2f)*low;
                leftHandOffset+=plasma::Vector<3,float>(-2.7f,4.5f,3.6f)*high;
                bodyRotation[2]+=(low-high)*29.f;
            }
        }
    }
    if(cast.landingMs>0) {
        const float settle=float(cast.landingMs)/270.f;
        creatureOffset[2]-=.13f*settle;bodyRotation[0]-=12.f*settle;
        rightFootSwing-=9.f*settle;leftFootSwing+=12.f*settle;
        rightHandOffset+=plasma::Vector<3,float>(3.7f,2.3f,1.f)*settle;
        leftHandOffset+=plasma::Vector<3,float>(-3.7f,1.4f,1.9f)*settle;
    }
    const bool acrossShoulders=m_creature->m_legacyCarrier && legacy::phase(*m_creature)==legacy::Wounded;
    const bool bearing=m_creature->m_legacyPassenger && m_creature->m_entityData.hp>0;
    const bool atCounter=legacy::memorial(*m_creature)==legacy::Retired &&
        (m_creature->m_entityData.questZone[1]&legacy::WorkingCounter) && ability==AbilityNone;
    const auto trade=atCounter?legacy::livelihood(*m_creature):legacy::Mentor;
    if(acrossShoulders) {
        creatureOffset={0,0,0};creatureRotation={13.f,78.f,-5.f};
        headRotation={6.f,8.f,-12.f};bodyRotation={7.f,3.f,0};
        leftHandOffset={2.f,3.3f,1.2f};rightHandOffset={-1.5f,4.5f,-.8f};
        leftFootSwing=-16.f;rightFootSwing=5.f;
        m_rightWeaponSprite=m_leftWeaponSprite=nullptr;
    } else if(bearing && (ability==AbilityNone || ability==AbilitySneak)) {
        bodyRotation[0]+=11.f;bodyRotation[1]-=6.f;headRotation[0]-=7.f;
        rightHandOffset={-1.5f,-2.2f,5.1f};leftHandOffset={1.8f,-1.2f,4.1f};
        rightHandRotation={-13.f,-4.f,14.f};leftHandRotation={-9.f,7.f,-16.f};
        m_rightWeaponSprite=m_leftWeaponSprite=nullptr;
    } else if(m_creature->m_downPatient && ability==AbilityNone && m_creature->m_entityData.hp>0.f) {
        const float breath=.5f+.5f*std::sin(float(m_animationTime%1400)*.004488f);
        creatureOffset[2]-=.26f;
        bodyRotation[0]+=23.f+2.f*breath;headRotation[0]+=15.f;
        leftFootSwing=27.f;rightFootSwing=-19.f;
        leftHandOffset={1.6f,4.7f,-2.6f};
        rightHandOffset={-1.3f,5.9f,-2.3f-.8f*breath};
        rightHandRotation={16.f,0.f,-8.f};leftHandRotation={12.f,0.f,7.f};
        m_rightWeaponSprite=m_leftWeaponSprite=nullptr;
    } else if(atCounter) {
        const float t=float(m_animationTime%4900)*.00128228f;
        const float lift=.5f+.5f*std::sin(t);
        if(trade==legacy::Innkeeper) {
            leftHandOffset={2.2f,5.2f,2.8f};
            rightHandOffset={-2.f+1.4f*std::cos(t),5.2f+2.2f*std::sin(t),2.5f+2.f*lift};
            rightHandRotation={8.f-27.f*lift,-3.f,9.f*std::cos(t)};
        } else if(trade==legacy::Trader) {
            leftHandOffset={3.f,4.3f,2.4f};rightHandOffset={-2.f+1.6f*lift,6.f,2.1f+.6f*lift};
        } else {
            leftHandOffset={1.5f,3.6f,2.1f};rightHandOffset={-1.f,4.5f+3.f*lift,3.f+1.5f*lift};
        }
        headRotation[0]+=8.f*(1.f-lift);bodyRotation[0]+=4.f*lift;
        m_rightWeaponSprite=m_leftWeaponSprite=nullptr;
    }
    if(urchinBody && denActor.stunTime<=0) {
        const float sway=std::sin(float(m_animationTime%1840)*.0034148f);
        bodyRotation[2]+=6.f*sway;
        bodyRotation[0]+=2.f*sway;
    }
    if(denBrute && ability==AbilityNone && denActor.stunTime<=0) {
        // Stand low behind the brass knuckles. The goblin still turns and
        // strides on the ordinary biped gait and swings from its real wrists.
        const float brace=1.f-std::clamp(float(m_creature->m_walkAmplitude)*3.f,0.f,1.f);
        const float breath=std::sin(float(m_animationTime%2060)*.00305f);
        bodyRotation[0]-=6.f+2.f*brace;
        bodyRotation[2]-=7.f*brace;
        rightHandOffset[1]+=1.65f*brace; rightHandOffset[2]+=(1.4f+.18f*breath)*brace;
        leftHandOffset[1]+=2.7f*brace; leftHandOffset[2]+=(2.f-.16f*breath)*brace;
        rightHandRotation[2]-=22.f*brace; leftHandRotation[2]+=16.f*brace;
        headOffset[1]+=.45f; headOffset[2]+=.14f*breath;
        leftFootPosition[1]+=.62f*brace;
        rightFootPosition[1]-=.42f*brace;
    }
    // Host-timed attacks layer their own silhouette over the race's Alpha gait and joint seats.
#include "FoePoses.inl"
#include "VigilRosterPoses.inl"
#include "BurrowGait.inl"

    // A signed throw is presentation only. Keep the character's actual
    // ability, aim, collision, cooldown and projectile in their native paths.
    Sprite *thrownItem=nullptr;
    float throwSize=0,throwGrip=0;
    bool throwing=false;
    if(vigil::drawingCampaign && !vigil::throwing.empty() &&
       vigilActor.hostilityType==HostilityPlayer && vigilActor.hp>0 &&
       !downed::isDowned(*m_creature) && vigilActor.stunTime<=0 && !vigilActor.rollTime &&
       vigilActor.currentAbility!=AbilityDrink && vigilActor.currentAbility!=AbilityEat &&
       vigilActor.currentAbility!=AbilityOfferPetFood && !vigilActor.binaryToggles.climbing &&
       !vigilActor.binaryToggles.gliding) {
        const auto it=vigil::throwing.find(m_creature->m_id);
        if(it!=vigil::throwing.end() && it->second.remaining>0 && vigil::goods::projectile(it->second.item)) {
            using Arm=plasma::Vector<3,float>;
            using Form=vigil::goods::Form;
            const int n=it->second.item;
            const auto shape=vigil::goods::book[n].shape;
            const bool blade=shape==Form::Knife;
            const bool spear=shape==Form::Spear;
            const bool drop=n==vigil::goods::RopeBlack || n==vigil::goods::Rope || n==vigil::goods::Stalk;
            // The host advances the flight after this same windup.
            const float release=blade?120.f:265.f;
            const float elapsed=(std::clamp)(500.f-it->second.remaining,0.f,500.f);
            auto smooth=[&](float a,float b) {
                const float t=(std::clamp)((elapsed-a)/(b-a),0.f,1.f);
                return t*t*(3.f-2.f*t);
            };
            const float cock=smooth(0.f,.56f*release);
            const float drive=smooth(.52f*release,.99f*release);
            const float follow=smooth(.99f*release,release+74.f);
            const float draw=cock-drive;
            const float weight=smooth(0.f,blade?34.f:67.f)*(1.f-smooth(release+67.f,blade?362.f:496.f));
            const float lift=std::sin((std::min)(1.f,elapsed/(release+64.f))*3.14159265f);
            throwing=weight>.001f;
            // Use the race's shoulder seats but remove the running arm swing
            // while the missile is in hand. The legs keep their normal gait.
            const auto &seat=vigilActor.appearance.handsPosition;
            const float x=seat[0],z=seat[2]-4.1f;
            const Arm rightSeat(x,seat[1]+2.1f,z),leftSeat(-x,seat[1]+2.1f,z);
            rightHandPosition+=(rightSeat-rightHandPosition)*weight;
            leftHandPosition+=(leftSeat-leftHandPosition)*weight;
            const float cross=blade?1.f:spear?.54f:drop?-.75f:.83f;
            Arm right,grip;
            if(blade) {
                // Side-arm cut, wrist whipping past the other shoulder.
                right=Arm(4.f*draw-7.f*drive-3.f*follow,-1.f*draw+10.f*drive-4.f*follow,
                          5.f+3.5f*lift-3.9f*follow);
                grip=Arm(26.f*draw-71.f*drive,-48.f*draw-24.f*drive,33.f*draw-32.f*drive);
            } else if(spear) {
                // Lift the fragment and drive its point down the ground line.
                right=Arm(1.f-4.f*drive,-5.f*draw+10.f*drive,3.8f+9.f*draw-5.5f*drive);
                grip=Arm(-22.f*draw-112.f*drive,18.f*draw,11.f-15.f*drive);
            } else if(drop) {
                // The rope bomb or stalk leaves the trailing hand behind the hip.
                right=Arm(3.f*draw-1.f*drive,3.f*draw-10.f*drive+3.f*follow,
                          1.8f+2.f*lift-4.5f*drive);
                grip=Arm(8.f*draw+50.f*drive,14.f,-16.f*drive);
            } else {
                // An overhand lob starts behind the ear, the empty hand
                // counterbalances, and the throwing arm breaks below the eye.
                right=Arm(1.f*draw-5.f*drive-3.f*follow,-5.f*draw+11.5f*drive-4.f*follow,
                          4.f+8.f*lift+3.f*draw-5.f*follow);
                grip=Arm(33.f*draw-47.f*drive-35.f*follow,8.f*draw,-14.f*drive);
            }
            const Arm off(1.f-2.f*draw,4.5f*draw-3.f*drive,3.5f*draw+1.7f*lift);
            const Arm twist((drop?-5.f:11.f)*draw-(spear?28.f:14.f)*drive,
                            4.f*draw-6.f*drive,cross*(-26.f*draw+21.f*drive));
            rightHandOffset+=(right-rightHandOffset)*weight;
            rightHandRotation+=(grip-rightHandRotation)*weight;
            leftHandOffset+=(off-leftHandOffset)*weight;
            leftHandRotation+=(Arm(22.f*draw,-16.f,11.f)-leftHandRotation)*weight;
            bodyRotation+=(twist-bodyRotation)*weight;
            headRotation+=(Arm(4.f*draw-8.f*drive,0.f,-twist[2]*.57f)-headRotation)*weight;
            bodyOffset[1]+=1.25f*drive*weight;
            bodyOffset[2]-=(.55f*draw+(spear?1.8f:.5f)*drive)*weight;
            blendRate=blade?.056f:.037f;
            // Keep stowed weapons where Nova seats them. Hide only a
            // drawn item which would occupy the same palm as the throw.
            const auto active=vigilActor.currentAbility;
            if(throwing && ((active!=AbilityNone && active!=AbilitySneak && active!=AbilitySit) ||
               vigilActor.equipment.weaponRight.id==WeaponBracelet || vigilActor.equipment.weaponRight.id==WeaponFist))
                m_rightWeaponSprite=nullptr;
            if(elapsed<release && m_handsSprite) {
                thrownItem=vigil::supplySprite(m_handsSprite->m_device,n);
                throwSize=(spear?.88f:blade?.60f:.44f)*handsScale;
                throwGrip=spear?5.7f:blade?4.9f:0.f;
            }
        }
    }

    // --- The blend --- The share of the way from the current pose to the target that milliseconds at
    // blendRate cover; the angles turn the shorter way.
    float poseBlend = 0.0f;
    blend(poseBlend, 1.0f, milliseconds, blendRate);
    // 2.2.18: the combo hand point ages (ComboPoses.inl reads how fresh it is).
    if (milliseconds > 0)
        m_novaSwing.sinceMs = (std::min)(1000000, m_novaSwing.sinceMs + milliseconds),
        m_novaSwing.airSinceMs = (std::min)(1000000, m_novaSwing.airSinceMs + milliseconds);
    m_rightHandRotation += poseBlend * (rightHandRotation - m_rightHandRotation);
    m_leftHandRotation += poseBlend * (leftHandRotation - m_leftHandRotation);
    m_rightHandOffset += poseBlend * (rightHandOffset - m_rightHandOffset);
    m_leftHandOffset += poseBlend * (leftHandOffset - m_leftHandOffset);
    m_bodyRotation += poseBlend * (bodyRotation - m_bodyRotation);
    m_creatureOffset += poseBlend * (creatureOffset - m_creatureOffset);
    m_glideLift = (glideLift - m_glideLift) * poseBlend + m_glideLift;
    m_creatureRotation[0] = interpolateAngle(m_creatureRotation[0], creatureRotation[0], poseBlend);
    m_creatureRotation[1] = interpolateAngle(m_creatureRotation[1], creatureRotation[1], poseBlend);
    if(customBody || warriorPair) {
        // A wide turn can cover over 90 degrees between two received
        // poses. Use the signed angle around the vertical axis, including
        // the back half of a spin and the last turn into the idle stance.
        const float arc=std::remainder(creatureRotation[2]-m_creatureRotation[2],360.f);
        m_creatureRotation[2]=std::remainder(m_creatureRotation[2]+arc*poseBlend,360.f);
    } else m_creatureRotation[2] = interpolateAngle(m_creatureRotation[2], creatureRotation[2], poseBlend);
    m_headRotation[0] = interpolateAngle(m_headRotation[0], headRotation[0], poseBlend);
    m_headRotation[1] = interpolateAngle(m_headRotation[1], headRotation[1], poseBlend);
    m_headRotation[2] = interpolateAngle(m_headRotation[2], headRotation[2], poseBlend);
    m_tailRotation[0] = interpolateAngle(m_tailRotation[0], tailRotation[0], poseBlend);
    m_tailRotation[1] = interpolateAngle(m_tailRotation[1], tailRotation[1], poseBlend);
    m_tailRotation[2] = interpolateAngle(m_tailRotation[2], tailRotation[2], poseBlend);
    m_bodyTurn = (bodyTurn - m_bodyTurn) * poseBlend + m_bodyTurn;
    m_handsTurn += poseBlend * (handsTurn - m_handsTurn);
    m_bodyOffset += poseBlend * (bodyOffset - m_bodyOffset);
    m_headOffset += poseBlend * (headOffset - m_headOffset);
    // The support ray's facing follows the aim (unit length) at its own rate; otherwise it is cleared.
    if (m_creature->m_entityData.currentAbility == AbilitySupportRay) {
        plasma::Vector<3, float> facing = m_creature->m_entityData.attackRotation;
        if (facing.squaredLength() > 0.0f)
            facing.normalize();
        float facingShare = 0.0f;
        blend(facingShare, 1.0f, milliseconds, 0.01f);
        m_blendedFacing += facingShare * (facing - m_blendedFacing);
    } else {
        m_blendedFacing = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    // The pose adds to the rest pose; the shoulders follow the hands a little.
    rightHandAngles += m_rightHandRotation;
    leftHandAngles += m_leftHandRotation;
    rightHandPosition += m_rightHandOffset;
    leftHandPosition += m_leftHandOffset;
    rightShoulderPosition += 0.4f * m_rightHandOffset;
    leftShoulderPosition += 0.4f * m_leftHandOffset;

    // --- Hidden parts ---
    if (hiddenParts & (1 << HiddenCreatureHead))
        m_headSprite = 0;
    if (hiddenParts & (1 << HiddenCreatureHair))
        m_hairSprite = 0;
    if (hiddenParts & (1 << HiddenCreatureChest))
        m_chestSprite = 0;
    if (hiddenParts & (1 << HiddenCreatureShoulders))
        m_shoulderArmorSprite = 0;
    if (!servingMeal && (hiddenParts & (1 << HiddenCreatureWeapons))) {
        m_rightWeaponSprite = 0;
        m_leftWeaponSprite = 0;
    }
    shader->setMaterialColor(color);

    // --- The creature's matrix --- At the drawn position relative to the origin, lowered by the step
    // still to climb (m_stepOffset) and raised by the creature offset.
    plasma::Matrix<float> creatureMatrix;
    creatureMatrix.identity();
    creatureMatrix.translate((float)(m_creature->m_drawnPosition[0] + originX),
                             (float)(m_creature->m_drawnPosition[1] + originY),
                             (float)(m_creature->m_drawnPosition[2] - m_creature->m_stepOffset + m_creatureOffset[2]));
    if(vigilBody && vigilBody->aperture && vigilActor.speechExpression==1 &&
       vigilActor.buildingModel==int(vigil::Pose::Waken)) {
        const float t=vigilPhase/255.f;
        const float open=std::clamp((.89f-t)*2.65f,0.f,1.f);
        if(open>.01f) {
            const float size=.223f*open*open*(3.f-2.f*open);
            const auto &spot=vigil::sites[2];
            plasma::Matrix<float> veil;
            veil.identity();
            veil.translate(float(Fixed(spot.x())+.5f+originX),float(Fixed(spot.y()-33)+.5f+originY),spot.z+3.5f);
            veil.rotateY(-85.f*t);
            veil.scale(size,size,size);veil.translate(-26.5f,-3.5f,-26.5f);
            shader->setMatrices(veil,view,projection);vigilBody->aperture->draw();
        }
    }
    if(cast.pose==journey::BladeTornado && cast.poseMs>0 && cast.poseLength==journey::TurnDuration) {
        static const int slot=nova::modelSlot("zzz-nova-motion","14-turning-blade.cub",-1);
        auto *arc=slot>=0?spriteManager->sprite(slot):nullptr;
        if(arc)for(int band=0;band<2;++band) {
            const int age=cast.poseLength-cast.poseMs;
            if(age<journey::arcStart(band) || age>journey::arcEnd(band))continue;
            const float t=journey::arcProgress(band,age);
            const float breath=std::sin(t*3.14159f);
            auto blade=creatureMatrix;
            blade.translate(0,0,m_creature->m_entityData.appearance.size[2]*(band?.68f:.22f));
            blade.rotateZ(cast.twinYaw+journey::arcAngle(band,t));
            blade.rotateY(band?168.f:9.f);
            const float size=(3.35f+.58f*breath)/15.5f;
            blade.scale(size,size,.10f+.08f*breath);
            blade.translate(-16.5f,-16.5f,-2.2f);
            const auto pigment=band?plasma::Vector<4,float>(.94f,1.f,1.f,1.f):plasma::Vector<4,float>(.28f,.84f,.88f,1.f);
            shader->setMaterialColor(pigment*color);
            shader->setMatrices(blade,view,projection);arc->draw();
        }
        shader->setMaterialColor(color);
    }
    // Rolling: a full turn over the roll's 600 ms about the axis across the velocity (along it for
    // race 101), except during the dashes of a rogue of specialization 1. The hands come up while
    // rolling or gliding.
    if (m_creature->m_entityData.rollTime != 0 &&
        !(m_creature->m_entityData.classType == ClassRogue &&
          m_creature->m_entityData.specialization == SpecializationNinja &&
          m_creature->m_entityData.timeSinceAbility < m_creature->attackDuration() &&
          (m_creature->m_entityData.currentAbility == AbilityAmbush ||
           m_creature->m_entityData.currentAbility == AbilityPerforate ||
           m_creature->m_entityData.currentAbility == AbilityKick))) {
        float rollAngle = (1.0f - (float)m_creature->m_entityData.rollTime / 600.0f) * -360.0f;
        handsTurn = m_creature->m_entityData.velocity.cross(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
        if (m_creature->m_entityData.race == RaceDragon)
            handsTurn = m_creature->m_entityData.velocity;
        if (handsTurn.squaredLength() > 0.01f) {
            handsTurn.normalize();
            creatureMatrix.rotate(rollAngle, handsTurn);
        }
        leftHandPosition[2] +=
            m_creature->m_entityData.appearance.size[2] * 5.0f / m_creature->m_entityData.appearance.size[0];
        rightHandPosition[2] +=
            m_creature->m_entityData.appearance.size[2] * 5.0f / m_creature->m_entityData.appearance.size[0];
    }
    if (m_creature->m_entityData.binaryToggles.gliding) {
        leftHandPosition[2] +=
            m_creature->m_entityData.appearance.size[2] * 5.0f / m_creature->m_entityData.appearance.size[0];
        rightHandPosition[2] +=
            m_creature->m_entityData.appearance.size[2] * 5.0f / m_creature->m_entityData.appearance.size[0];
    }
    // A stationary cast faces the cork. Movement and combat retain their simulation heading.
    const float bodyYaw=m_creature->m_drawnRotation[2];
    creatureMatrix.rotateZ(angler?angling::rodYaw(m_creature->m_rodCue.aim,bodyYaw):bodyYaw);
    if(vigilBody) {
        // Aim and collision use this same perch in the paired encounters.
        const auto perch=vigil::head::perch(*m_creature);
        creatureMatrix.translate(0.f,perch[1],perch[2]);
    }
    creatureMatrix.translate(0.0f, 0.0f, m_glideLift);
    creatureMatrix.rotateY(m_creature->m_drawnRotation[1]);
    creatureMatrix.rotateX(m_creature->m_drawnRotation[0]);
    creatureMatrix.translate(m_creatureOffset[0], m_creatureOffset[1], 0.0f);
    creatureMatrix.rotateZ(m_creatureRotation[2]);
    creatureMatrix.rotateY(m_creatureRotation[1]);
    creatureMatrix.rotateX(m_creatureRotation[0]);
    creatureMatrix.translate(0.0f, 0.0f, -m_glideLift);
    if (specialSquash != 0.f) {
        const float halfHeight = m_creature->m_entityData.appearance.size[2] * .5f;
        creatureMatrix.translate(0.f, 0.f, -halfHeight);
        creatureMatrix.scale(1.f + specialSquash * .45f, 1.f + specialSquash * .45f, 1.f - specialSquash);
        creatureMatrix.translate(0.f, 0.f, halfHeight);
    }
    // Model units: 11.2 to the creature's width.
    float modelScale = m_creature->m_entityData.appearance.size[0] / 11.2f;
    creatureMatrix.scale(modelScale, modelScale, modelScale);
    // The body bobs with the walk (more while sneaking).
    float strideSize = rodent ? 0.f : fabsf(swing) * (flightPose ? 1.f - flight.airborne : 1.f);
    float bob = strideSize * 4.0f;
    if (m_creature->m_entityData.currentAbility == AbilitySneak)
        bob *= combat_moves::crawling(*m_creature) ? 1.5f : 4.0f; // 2.2.16: a crawl stays low

    // --- The body ---
    m_bodyMatrix = creatureMatrix;
    m_bodyMatrix.translate(0.0f, 0.0f, bob);
    m_bodyMatrix.translate(m_bodyOffset[0], m_bodyOffset[1], m_bodyOffset[2]);
    m_bodyMatrix.rotateZ(m_bodyRotation[2]);
    m_bodyMatrix.rotateY(m_bodyRotation[1]);
    m_bodyMatrix.rotateX(m_creature->m_entityData.appearance.chestRotation + m_bodyRotation[0]);

    // The fitted cloth travels from the open spars to the upper back.
    const auto &special=m_creature->m_entityData.equipment.special;
    const bool diveWing=cast.pose==journey::GliderDive && cast.poseMs>0 &&
        special.category==ItemCategorySpecial && special.id==SpecialItemHangGlider;
    if (m_creature->m_entityData.binaryToggles.gliding || diveWing) {
        Sprite *glider = spriteManager->itemSprite(&m_creature->m_entityData.equipment.special);
        if (glider) {
            plasma::Matrix<float> gliderMatrix = m_bodyMatrix;
            const float fold=diveWing?std::clamp(float(cast.poseLength-cast.poseMs)/240.f,0.f,1.f):0.f;
            const float lift=m_creature->m_entityData.appearance.size[2]*8.f /
                             m_creature->m_entityData.appearance.size[0];
            gliderMatrix.translate(chestPosition+plasma::Vector<3,float>(0,-4.4f*fold,lift*(1.f-.68f*fold)));
            gliderMatrix.rotateX(-m_creatureRotation[0]*(1.f-fold)+73.f*fold);
            gliderMatrix.scale(chestScale*(2.f-1.58f*fold),chestScale*(2.f-.82f*fold),chestScale*(2.f-1.16f*fold));
            gliderMatrix.translate(glider->sizeX() * -0.5f, glider->sizeY() * -0.5f, glider->sizeZ() * -0.5f);
            shader->setMatrices(gliderMatrix, view, projection);
            glider->draw();
        }
    }
    // The boat (the special item) under the body while sailing.
    if (m_creature->m_entityData.currentAbility == AbilitySailBoat) {
        Sprite *boat = spriteManager->itemSprite(&m_creature->m_entityData.equipment.special);
        if (boat) {
            plasma::Matrix<float> boatMatrix = m_bodyMatrix;
            boatMatrix.translate(chestPosition +
                                 plasma::Vector<3, float>(0.0f, 0.0f,
                                                          m_creature->m_entityData.appearance.size[2] * -9.0f /
                                                              m_creature->m_entityData.appearance.size[0]));
            boatMatrix.rotateX(-m_bodyRotation[0]);
            boatMatrix.rotateZ(-m_creatureRotation[2]);
            boatMatrix.scale(chestScale * 2.0f, chestScale * 2.0f, chestScale * 2.0f);
            boatMatrix.translate(1.0f, 2.0f, 0.0f);
            boatMatrix.translate(boat->sizeX() * -0.5f, boat->sizeY() * -0.5f, 0.0f);
            shader->setMatrices(boatMatrix, view, projection);
            boat->draw();
        }
    }
    // Animation 72, for its first five seconds: sprite 2566 turning between the hands (last frame's
    // hands matrix).
    if (m_animation == AnimationPresentItem && m_animationTime < 5000 &&
        m_creature->m_entityData.currentAbility == AbilityPresentItem) {
        Sprite *item = spriteManager->sprite(SpriteManacube);
        if (item) {
            plasma::Matrix<float> itemMatrix = m_handsMatrix;
            itemMatrix.translate(0.5f * (leftHandPosition + rightHandPosition) +
                                 plasma::Vector<3, float>(0.0f, 0.0f, 8.0f));
            itemMatrix.rotateZ(m_animationTime * 0.02f);
            itemMatrix.rotateY(45.0f);
            itemMatrix.rotateX(45.0f);
            itemMatrix.scale(1.0f, 1.0f, 1.0f);
            itemMatrix.translate(item->sizeX() * -0.5f, item->sizeY() * -0.5f, item->sizeZ() * -0.5f);
            shader->setMatrices(itemMatrix, view, projection);
            item->draw();
        }
    }

    const auto drawGarment=[&](Sprite *sprite,const Item &gear,float moisture) {
        const float stain=moisture*ecology::clothAbsorption(gear.material);
        if (stain<=0.f || !gear.category) { sprite->draw(); return; }
        auto fabric=color;
        fabric[0]*=1.f-.26f*stain; fabric[1]*=1.f-.21f*stain; fabric[2]*=1.f-.13f*stain;
        shader->setMaterialColor(fabric);
        sprite->draw();
        shader->setMaterialColor(color);
    };

    // --- The chest --- Turned with half the body turn and half the arm swing.
    if (m_chestSprite) {
        m_chestMatrix = m_bodyMatrix;
        m_chestMatrix.translate(chestPosition);
        double swingDegrees = (armSwing * 0.5f * 180.0f) / 3.141592653589793;
        m_chestMatrix.rotateZ((float)(m_bodyTurn * 0.5f + swingDegrees));
        m_chestMatrix.scale(chestScale, chestScale, chestScale);
        m_chestMatrix.translate(m_chestSprite->sizeX() * -0.5f, m_chestSprite->sizeY() * -0.5f,
                                m_chestSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_chestMatrix, view, projection);
        shader->setShininess(m_creature->m_entityData.equipment.chest.shininess());
        const auto &coat=m_creature->m_entityData.equipment.chest;
        const bool cloth=coat.material==ItemMaterialFilament;
        const bool panels=cloth || coat.material==ItemMaterialRivet || coat.material==ItemMaterialMail;
        if(panels) {
            const float step=sinf(float(m_creature->m_walkPhase))*float(m_creature->m_walkAmplitude);
            const float yaw=float(m_creature->m_entityData.rotation[2])*.017453293f;
            const float crosswind=m_creature->m_fabricWindX*cosf(yaw)+m_creature->m_fabricWindY*sinf(yaw);
            const float yield=cloth?1.f:coat.material==ItemMaterialRivet?.36f:.20f;
            const float weight=(1.f-.32f*m_creature->m_ecoWet)*yield;
            shader->setHemMotion({weight*(step*1.65f+.60f*crosswind),
                -weight*(.8f*float(m_creature->m_walkAmplitude)+.24f*std::abs(step)),
                cloth?8.f:4.f,cloth?.90f:0.f});
        }
        drawGarment(m_chestSprite,coat,m_creature->m_ecoWet);
        if(panels)shader->setHemMotion({0,0,0,0});
        shader->setShininess(0.0f);
        if(vigilBody && vigilBody->growth) {
            // The pale arm sprouts from the wound in the lower trunk. Its
            // reach and closing arc follow the same clock as the host grasp.
            const auto &e=m_creature->m_entityData;
            const float t=vigilPhase/255.f;
            const bool rise=e.buildingModel==int(vigil::Pose::Transform);
            const float open=rise?.05f+.95f*t*t*(3.f-2.f*t):1.f;
            const float span=(std::clamp)(1.f-std::abs(t-.62f)*3.1f,0.f,1.f);
            const float reach=e.xp==vigil::fight::Grasp?span:e.xp==vigil::fight::Talons?span*.65f:0.f;
            auto sprout=m_chestMatrix;
            sprout.translate(13.5f,22.f,9.5f);
            sprout.rotateY(20.f-29.f*reach+8.f*std::sin(t*6.2831853f));
            sprout.rotateX(-21.f-58.f*reach);
            sprout.scale(open,open,open);
            sprout.translate(-10.5f,-7.5f,-1.5f);
            shader->setMatrices(sprout,view,projection);vigilBody->growth->draw();
        }
        if(vigilBody && vigilBody->choir)for(int side:{-1,1}) {
            auto friar=creatureMatrix;
            friar.translate(14.f*side,side>0?-9.f:-15.f,-5.1f);
            friar.rotateZ(side>0?17.f:-28.f);friar.rotateX(m_bodyRotation[0]*.45f);
            friar.translate(-8.5f,-8.5f,-12.5f);
            shader->setMatrices(friar,view,projection);vigilBody->choir->draw();
        }
        // While recovering (revivalPenalty below zero): sprite 2550 on the chest, upside down.
        if (0.0f > m_creature->m_entityData.revivalPenalty) {
            Sprite *sign = spriteManager->sprite(SpritePlaster);
            if (sign) {
                plasma::Matrix<float> signMatrix = m_bodyMatrix;
                signMatrix.translate(rightHandAngles);
                signMatrix.rotateZ((float)(m_bodyTurn * 0.5f + swingDegrees));
                signMatrix.scale(chestScale, chestScale, chestScale);
                signMatrix.translate(0.0f, m_chestSprite->sizeY() * -0.5f, 0.0f);
                signMatrix.scale(0.5f, 0.5f, 0.5f);
                signMatrix.rotateY(45.0f);
                signMatrix.rotateZ(180.0f);
                signMatrix.translate(sign->sizeX() * -0.5f, 0.0f, sign->sizeZ() * -0.5f);
                shader->setMatrices(signMatrix, view, projection);
                sign->draw();
            }
        }
    }

    // --- The neck item --- Hangs at the chest's front and swings forwards with the arms.
    if (m_neckSprite) {
        // Alpha's necklace frames include the whole chain (11/12 x 4 x 10): two strands run back over the
        // shoulders from a pendant that lies on the chest.
        // Patch 725 (the player, of a quest's Plains Plume: "it's a neck item, but when I put it on, it's on my
        // chin ... This is clearly just an icon that got slapped on"): a neck piece with its own model was
        // shrunk whole and hung under the chin. It is worn the way Alpha's amulets are now: on a leather
        // cord, the piece itself as the pendant on the chest, where Alpha's pendants lie. A guild keepsake
        // hangs without the loop of its inventory picture (quest-charm-*-worn.cub,
        // .nova-work/races/neckwear725.py).
        const Item &necklace=m_creature->m_entityData.equipment.neck;
        const int nx=m_neckSprite->sizeX(),ny=m_neckSprite->sizeY(),nz=m_neckSprite->sizeZ();
        // Anything that is not one of Alpha's chain frames is a pendant for the cord, the small models too
        // (they used to be drawn as if they were a frame, their top at the chin).
        const bool pendant=!((nx==11 || nx==12) && ny==4 && nz==10);
        plasma::Matrix<float> hang = m_bodyMatrix;
        hang.translate(chestPosition + plasma::Vector<3, float>(0.f,3.f,6.05f));
        hang.rotateZ((float)((armSwing * 0.5f * 180.0f) / 3.141592653589793 + m_bodyTurn * 0.5f));
        hang.rotateX((float)(armSwing * 0.7 * armSwing * 180.0 / 3.141592653589793));
        hang.scale(chestScale,chestScale,chestScale);
        Sprite *worn=m_neckSprite;
        if(pendant) {
            if(const auto *told=quests::scenario(quests::keepsakeScenario(necklace))) {
                static int slots[quests::CharmCount];
                static bool looked[quests::CharmCount];
                const int charm=int(told->charm);
                if(charm>=0 && charm<quests::CharmCount) {
                    if(!looked[charm]) {
                        looked[charm]=true;slots[charm]=-1;
                        if(const char *file=quests::charmFile(charm)) {
                            std::string name(file);
                            if(name.size()>4)name.insert(name.size()-4,"-worn");
                            slots[charm]=nova::modelSlot("zz-nova-fieldcraft",name,-1);
                        }
                    }
                    if(slots[charm]>=0)if(Sprite *own=spriteManager->sprite(slots[charm]))worn=own;
                }
            }
        }
        const int wx=(std::max)(1,worn->sizeX()),wy=(std::max)(1,worn->sizeY()),wz=(std::max)(1,worn->sizeZ());
        // Alpha's pendants are 4 wide and 5 tall on the frame's front layer, their top at height 5 of 10.
        const float fit=pendant?(std::min)({1.f,4.4f/wx,2.f/wy,5.4f/wz}):1.f;
        // Patch 738 (the player: "the string that goes around the character isn't actually attached to the
        // amulet, so it's just floating in front of the player"): the cord used to be two fixed ends in
        // Alpha's chain frame, drawn for Alpha's four-wide pendants on Alpha's bare body. It is laid for
        // the body or coat that is worn and for this pendant's own top voxel now (NeckCord.h): round the
        // neck, down the front in a V and into a knot the pendant hangs from, its back on the surface.
        // The loop stays on the shoulders; the V and the pendant swing about the collar's front edge.
        const neckwear::Fitted *cord=pendant && m_chestSprite?neckwear::fitted(m_chestSprite,worn):nullptr;
        if(cord) {
            const auto &laid=cord->layout;
            const float thread=1.f/neckwear::Fine;
            if(cord->collar) {
                plasma::Matrix<float> loop=m_chestMatrix;
                loop.scale(thread,thread,thread);
                loop.translate((float)laid.collar.origin[0],(float)laid.collar.origin[1],(float)laid.collar.origin[2]);
                shader->setMatrices(loop, view, projection);
                cord->collar->draw();
            }
            plasma::Matrix<float> hung=m_chestMatrix;
            hung.translate(0.f,laid.pivot[0],laid.pivot[1]);
            hung.rotateX((float)(armSwing * 0.7 * armSwing * 180.0 / 3.141592653589793));
            hung.translate(0.f,-laid.pivot[0],-laid.pivot[1]);
            if(cord->strands) {
                plasma::Matrix<float> strands=hung;
                strands.scale(thread,thread,thread);
                strands.translate((float)laid.strands.origin[0],(float)laid.strands.origin[1],(float)laid.strands.origin[2]);
                shader->setMatrices(strands, view, projection);
                cord->strands->draw();
            }
            m_neckMatrix = hung;
            m_neckMatrix.translate(laid.pendant[0],laid.pendant[1],laid.pendant[2]);
            m_neckMatrix.scale(laid.scale,laid.scale,laid.scale);
        } else if(pendant) {
            // No body model to lay a cord on (the chest is hidden): the pendant alone, at Alpha's place.
            m_neckMatrix = hang;
            m_neckMatrix.translate(0.f,1.5f,-4.4f);
            m_neckMatrix.scale(fit,fit,fit);
            m_neckMatrix.translate(wx * -0.5f, 0.f, (float)-wz);
        } else {
            m_neckMatrix = hang;
            m_neckMatrix.translate(nx * -0.5f, -1.5f, (float)-nz);
        }
        shader->setMatrices(m_neckMatrix, view, projection);
        shader->setShininess(necklace.shininess());
        worn->draw();
        shader->setShininess(0.0f);
    }

    // --- The shoulder armour --- Rises with the walk cycle's weight.
    if (m_shoulderArmorSprite) {
        m_shoulderArmorMatrix = m_bodyMatrix;
        m_shoulderArmorMatrix.translate(0.0f, 0.0f, m_creature->m_walkAmplitude * 2.0f + 4.0f);
        m_shoulderArmorMatrix.translate(chestPosition);
        m_shoulderArmorMatrix.rotateZ((float)((armSwing * 0.5f * 180.0f) / 3.141592653589793));
        const auto cloth=m_creature->m_entityData.equipment.shoulder.material;
        if (ecology::clothAbsorption(cloth)>0.f) {
            const float facing=m_creature->m_drawnRotation[2]*.0174532925f;
            const float west=m_creature->m_fabricWindX,north=m_creature->m_fabricWindY;
            const float front=-west*std::sin(facing)+north*std::cos(facing);
            const float side=west*std::cos(facing)+north*std::sin(facing);
            const float ripple=2.8f+.95f*std::sin(m_animationTime*.004f);
            m_shoulderArmorMatrix.rotateX(front*ripple);
            m_shoulderArmorMatrix.rotateY(-side*ripple);
        }
        m_shoulderArmorMatrix.scale(shoulderArmorScale, shoulderArmorScale, shoulderArmorScale);
        m_shoulderArmorMatrix.scale(chestScale + 0.1f, chestScale + 0.1f, chestScale + 0.1f);
        m_shoulderArmorMatrix.translate(m_shoulderArmorSprite->sizeX() * -0.5f, m_shoulderArmorSprite->sizeY() * -0.5f,
                                        m_shoulderArmorSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_shoulderArmorMatrix, view, projection);
        shader->setShininess(m_creature->m_entityData.equipment.shoulder.shininess());
        drawGarment(m_shoulderArmorSprite,m_creature->m_entityData.equipment.shoulder,m_creature->m_ecoWet);
        shader->setShininess(0.0f);
    }

    // --- The tail --- Swings against the arms, then the pose's tail rotation.
    if (m_tailSprite) {
        m_tailMatrix = m_bodyMatrix;
        m_tailMatrix.translate(chestPosition);
        m_tailMatrix.translate(tailPosition);
        m_tailMatrix.rotateX(m_creature->m_entityData.appearance.tailRotation);
        m_tailMatrix.rotateZ((float)((armSwing * -180.0f) / 3.141592653589793));
        m_tailMatrix.rotateZ(m_tailRotation[2]);
        m_tailMatrix.rotateY(m_tailRotation[1]);
        m_tailMatrix.rotateX(m_tailRotation[0]);
        m_tailMatrix.scale(tailScale, tailScale, tailScale);
        m_tailMatrix.scale(chestScale, chestScale, chestScale);
        m_tailMatrix.translate(m_tailSprite->sizeX() * -0.5f, (float)-m_tailSprite->sizeY(),
                               m_tailSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_tailMatrix, view, projection);
        m_tailSprite->draw();
    }

    // Only this draw uses the hat's hair cut. The appearance and shared
    // hair remain intact for portraits, other wearers and unequipping.
    Sprite *wornHair=m_hairSprite;
    // --- The head --- On the body, lowered by half the bob, turned back by the body's own rotation
    // and then by the head's: the aim's pitch (EntityData: headRotation) less the drawn pitch, plus
    // the pose.
    if (m_headSprite) {
        m_headMatrix = m_bodyMatrix;
        // Patch 753 (the player, 2026-12-11, of Old Burrowroot: "the voxels on this boss are glitching out because
        // they're intersecting with other voxels that're a part of his body"): a treant's head is the upper half
        // of its trunk, half of it seated inside the chest. Held level on a neck three units under its middle
        // while the chest leaned and twisted under it, the two halves cut through each other. It rides with the
        // chest instead, as one trunk (BodyFit.h trunkHead).
        if (m_chestSprite && body_fit::trunkHead(*m_creature)) {
            m_headMatrix.translate(chestPosition);
            m_headMatrix.rotateZ((float)(m_bodyTurn * 0.5f + (armSwing * 0.5f * 180.0f) / 3.141592653589793));
            m_headMatrix.translate(headPosition - chestPosition);
        } else {
            m_headMatrix.translate(m_headOffset[0] + headPosition[0], m_headOffset[1] + headPosition[1],
                                   m_headOffset[2] + headPosition[2] - bob * 0.5f);
            m_headMatrix.translate(0.0f, 0.0f, -3.0f);
            m_headMatrix.rotateX(-m_bodyRotation[0] - m_creature->m_entityData.appearance.chestRotation);
            m_headMatrix.rotateY(-m_bodyRotation[1]);
            m_headMatrix.rotateZ(m_headRotation[2] - m_bodyRotation[2]);
            m_headMatrix.rotateY(m_headRotation[1]);
            m_headMatrix.rotateX(m_creature->m_entityData.headRotation - m_creature->m_drawnRotation[0] +
                                 m_headRotation[0]);
            m_headMatrix.translate(0.0f, 0.0f, 3.0f);
        }
        m_headMatrix.scale(headScale, headScale, headScale);
        // The native dragon socket is at the back of its face. The roost
        // meshes are centered on the joint, including the separate jaw.
        if (!customBody && m_creature->m_entityData.race == RaceDragon)
            m_headMatrix.translate(m_headSprite->sizeX() * -0.5f, m_headSprite->sizeY() * -0.2f,
                                   m_headSprite->sizeZ() * -0.5f);
        else
            m_headMatrix.translate(m_headSprite->sizeX() * -0.5f, m_headSprite->sizeY() * -0.5f,
                                   m_headSprite->sizeZ() * -0.5f);
        const foe_jaw::Jaws *jaws = !customBody && jawGape > 1.5f ? foe_jaw::of(m_headSprite) : nullptr;
        if (jaws) {
            shader->setMatrices(m_headMatrix, view, projection);
            jaws->skull->draw();
            plasma::Matrix<float> jawMatrix = m_headMatrix;
            jawMatrix.translate(0.0f, jaws->hingeY, jaws->hingeZ);
            jawMatrix.rotateX(-jawGape);
            jawMatrix.translate(0.0f, -jaws->hingeY, -jaws->hingeZ);
            shader->setMatrices(jawMatrix, view, projection);
            jaws->jaw->draw();
        } else {
            shader->setMatrices(m_headMatrix, view, projection);
            m_headSprite->draw();
        }
        // The lower jaw was carved separately. Both pieces use the same
        // head-space origin, and pivot just behind the teeth.
        if(auto *jaw=sabreBody?sabreBody->lower.get():ratBody?ratBody->lower.get():vigilBody?vigilBody->lower.get():nullptr) {
            if(sabreBody && m_animation==AnimationClawStrike)
                jawGape=foe_jaw::gape(m_animationTime,m_creature->anticipationTime(),m_creature->strikeTime());
            auto hinge=m_headMatrix;
            const float cx=.5f*m_headSprite->sizeX(),cy=.5f*m_headSprite->sizeY(),cz=.5f*m_headSprite->sizeZ();
            hinge.translate(cx,cy+1.5f,cz-2.5f);
            hinge.rotateX(-jawGape);
            hinge.translate(-cx,-cy-1.5f,-cz+2.5f);
            shader->setMatrices(hinge,view,projection);
            jaw->draw();
        }
        if(auto *halo=vigilBody?vigilBody->halo.get():nullptr) {
            // The host's phase clock drives the turn, including for a late joiner.
            const auto &e=m_creature->m_entityData;
            const bool third=e.speechExpression>2;
            const int change=int(vigil::Pose::Transform);
            const float t=e.buildingModel==change?vigilPhase/255.f:1.f;
            const float spin=(third?64.f:0.f)+(third?-135.f:64.f)*t*t*(3.f-2.f*t);
            auto ring=m_headMatrix;
            ring.translate(.5f*m_headSprite->sizeX(),.5f*m_headSprite->sizeY()-8.5f,.5f*m_headSprite->sizeZ()+2.f);
            ring.rotateY(spin);
            ring.translate(-.5f*halo->sizeX(),-.5f*halo->sizeY(),-.5f*halo->sizeZ());
            shader->setMatrices(ring,view,projection);
            halo->draw();
        }
        const Item &hat = m_creature->m_entityData.equipment.head;
        if (hat.category == ItemCategoryHeadgear && wollay::fitsHead(hat.id,m_creature->m_entityData.race)) {
            Sprite *model = spriteManager->itemSprite(&hat);
            if (model && model->sizeX() > 0 && model->sizeY() > 0) {
                // HatFitting measures the skull and trims hair under the crown.
                plasma::Matrix<float> fitted = m_headMatrix;
                if (wollay::fitHat(hat.id, m_creature->m_entityData.race, m_headSprite, wornHair, model, fitted)) {
                    shader->setMatrices(fitted,view,projection);
                    model->draw();
                }
            }
        }
    }

    // --- The hair --- Placed like the head, in the appearance's hair colour (unlit by the draw colour
    // with AppearanceFlagSuppressHairDebris).
    if (wornHair) {
        m_hairMatrix = m_bodyMatrix;
        m_hairMatrix.translate(m_headOffset[0] + headPosition[0], m_headOffset[1] + headPosition[1],
                               m_headOffset[2] + headPosition[2] - bob * 0.5f);
        m_hairMatrix.translate(0.0f, 0.0f, -3.0f);
        m_hairMatrix.rotateX(-m_bodyRotation[0] - m_creature->m_entityData.appearance.chestRotation);
        m_hairMatrix.rotateY(-m_bodyRotation[1]);
        m_hairMatrix.rotateZ(m_headRotation[2] - m_bodyRotation[2]);
        m_hairMatrix.rotateY(m_headRotation[1]);
        m_hairMatrix.rotateX(m_creature->m_entityData.headRotation - m_creature->m_drawnRotation[0] +
                             m_headRotation[0]);
        m_hairMatrix.translate(0.0f, 0.0f, 3.0f);
        m_hairMatrix.scale(headScale, headScale, headScale);
        m_hairMatrix.translate(m_hairSprite->sizeX() * -0.5f, m_hairSprite->sizeY() * -0.5f,
                               m_hairSprite->sizeZ() * -0.5f);
        shader->setMaterialColor(
            (m_creature->m_entityData.appearance.appearanceFlags & ((1 << AppearanceFlagSuppressHairDebris)))
                ? plasma::Vector<4, float>(m_creature->m_entityData.appearance.hairColor[0] / 255.0f,
                                           m_creature->m_entityData.appearance.hairColor[1] / 255.0f,
                                           m_creature->m_entityData.appearance.hairColor[2] / 255.0f, 1.0f)
                : color * plasma::Vector<4, float>(m_creature->m_entityData.appearance.hairColor[0] / 255.0f,
                                                   m_creature->m_entityData.appearance.hairColor[1] / 255.0f,
                                                   m_creature->m_entityData.appearance.hairColor[2] / 255.0f, 1.0f));
        shader->setMatrices(m_hairMatrix, view, projection);
        wornHair->draw();
        shader->setMaterialColor(color);
    }

    // --- The hands' matrix --- Bobs with the body; pitched with the aim (not while climbing a wall or
    // in animations 2, 3 and 37), further while sneaking; the hands' turn about a point four units
    // down, then the body's rotation.
    m_handsMatrix = creatureMatrix;
    m_handsMatrix.translate(0.0f, 0.0f, bob);
    m_handsMatrix.translate(m_bodyOffset[0], m_bodyOffset[1], m_bodyOffset[2]);
    // The crab's pincer already aimed in local space, including target height.
    if (!clawAim && !throwing && !(m_creature->m_entityData.binaryToggles.climbing &&
          (m_creature->m_entityData.flags & (1 << CreatureFlagAtWall))) &&
        m_animation != AnimationTwoHandedSweep && m_animation != AnimationTwoHandedThrust &&
        m_animation != AnimationTwoHandedSwing)
        m_handsMatrix.rotateX(pairedStrike?(std::clamp)(m_creature->m_entityData.headRotation*.18f,-4.f,4.f):
                              m_creature->m_entityData.headRotation*2.f);
    if (!throwing && !pairedStrike && m_creature->m_entityData.binaryToggles.sneaking)
        m_handsMatrix.rotateX(60.0f);
    m_handsMatrix.translate(0.0f, 0.0f, -4.0f);
    m_handsMatrix.rotateY(m_handsTurn[1]);
    m_handsMatrix.translate(0.0f, 0.0f, 4.0f);
    m_handsMatrix.rotateZ(m_bodyRotation[2]);
    m_handsMatrix.rotateY(m_bodyRotation[1]);
    m_handsMatrix.rotateX(m_bodyRotation[0]);

    // This is the pivot used by the right fist, including the actual race, stride and hand pose.
    if(angler) m_creature->m_rodWrist=m_handsMatrix*rightHandPosition;

    // --- The shoulders --- The appearance's shoulder model at each shoulder.
    // The Red Watch warder and fletcher are humanlike bodies: their insignia is a
    // pauldron seated on the torso's own shoulder, never a segment between the body
    // and the hand, so Alpha's open air around each detached hand remains.
    const int watchRole=redwatch::role(m_creature->m_entityData.questZone[2]);
    if (m_shouldersSprite && (watchRole==0 || watchRole==1) && m_chestSprite) {
        const float half=m_chestSprite->sizeX()*chestScale*.5f,top=m_chestSprite->sizeZ()*chestScale*.5f;
        const float seat=(chestScale+.1f)*.5f;
        const float width=m_shouldersSprite->sizeX()*seat,height=m_shouldersSprite->sizeZ()*seat;
        for(int side:{-1,1}) {
            auto &pauldron=side<0?m_leftShoulderMatrix:m_rightShoulderMatrix;
            pauldron=m_bodyMatrix;
            pauldron.translate(chestPosition);
            pauldron.rotateZ((float)(m_bodyTurn*.5f+(armSwing * 0.5f * 180.0f) / 3.141592653589793));
            // Overlap the torso edge by most of the plate; its crown sits just above the chest.
            pauldron.translate(side*(half-width*.3f),0.f,top-height*.32f+m_creature->m_walkAmplitude*.6f);
            pauldron.rotateY(side*14.f);
            pauldron.scale(seat,seat,seat);
            pauldron.translate(m_shouldersSprite->sizeX()*-.5f,m_shouldersSprite->sizeY()*-.5f,
                               m_shouldersSprite->sizeZ()*-.5f);
            shader->setMatrices(pauldron,view,projection);
            m_shouldersSprite->draw();
        }
    } else if (m_shouldersSprite) {
        m_leftShoulderMatrix = m_handsMatrix;
        m_leftShoulderMatrix.translate(leftShoulderPosition[0], leftShoulderPosition[1], leftShoulderPosition[2]);
        m_leftShoulderMatrix.scale(shouldersScale, shouldersScale, shouldersScale);
        m_leftShoulderMatrix.translate(m_shouldersSprite->sizeX() * -0.5f, m_shouldersSprite->sizeY() * -0.5f,
                                       m_shouldersSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_leftShoulderMatrix, view, projection);
        m_shouldersSprite->draw();
        m_rightShoulderMatrix = m_handsMatrix;
        m_rightShoulderMatrix.translate(rightShoulderPosition[0], rightShoulderPosition[1], rightShoulderPosition[2]);
        m_rightShoulderMatrix.scale(shouldersScale, shouldersScale, shouldersScale);
        m_rightShoulderMatrix.translate(m_shouldersSprite->sizeX() * -0.5f, m_shouldersSprite->sizeY() * -0.5f,
                                        m_shouldersSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_rightShoulderMatrix, view, projection);
        m_shouldersSprite->draw();
    }

    if(atCounter && trade!=legacy::Mentor) {
        static const int servingBowl=nova::modelSlot("zzz-nova-motion","36-keepers-bowl.cub",-1);
        static const int ladle=nova::modelSlot("zzz-nova-motion","57-hazel-serving-spoon.cub",-1);
        static const int weighingBoard=nova::modelSlot("zzz-nova-motion","31-receiving-weighboard.cub",-1);
        auto handProp=[&](int slot,const plasma::Vector<3,float> &hand,float angle,float scale,bool handle) {
            auto *prop=spriteManager->sprite(slot);if(!prop)return;
            auto grip=m_handsMatrix;grip.translate(hand);grip.rotateX(angle);
            grip.scale(scale,scale,scale);
            grip.translate(-prop->sizeX()*.5f,handle?-2.f:-prop->sizeY()*.5f,handle?0.f:1.7f);
            shader->setMatrices(grip,view,projection);prop->draw();
        };
        if(trade==legacy::Innkeeper) {
            handProp(ladle,rightHandPosition,rightHandAngles[0]-13.f,.44f,true);
            handProp(servingBowl,leftHandPosition,2.f,.36f,false);
        } else handProp(weighingBoard,leftHandPosition,-4.f,.30f,false);
    }
    if(thrownItem && m_handsSprite) {
        auto hand=m_handsMatrix;
        hand.translate(rightHandPosition);
        hand.rotateZ(rightHandAngles[2]);
        hand.rotateY(rightHandAngles[1]);
        hand.rotateX(rightHandAngles[0]);
        if(!throwGrip)hand.translate(0.f,1.6f*handsScale,2.9f*handsScale);
        hand.scale(throwSize,throwSize,throwSize);
        hand.translate(-.5f*thrownItem->sizeX(),-.5f*thrownItem->sizeY(),throwGrip-.5f*thrownItem->sizeZ());
        shader->setMatrices(hand,view,projection);
        shader->setMaterialColor(color);
        thrownItem->draw();
    }
    // --- The item in use --- Drinking or eating: the action item between the hands while its cooldown
    // runs.
    if ((m_creature->m_entityData.currentAbility == AbilityDrink ||
         m_creature->m_entityData.currentAbility == AbilityEat) &&
        m_creature->m_entityData.timeSinceAbility < m_creature->m_entityData.actionItem.cooldown()) {
        const auto &action=m_creature->m_entityData;
        Sprite *ordinary = spriteManager->itemSprite(&m_creature->m_entityData.actionItem);
        Sprite *item = vigilFlask?vigil::heldCordial(ordinary,vigil::flask(vigilActor.actionItem,true)):ordinary;
        if(!item)item=ordinary;
        if (item) {
            plasma::Matrix<float> itemMatrix = m_handsMatrix;
            itemMatrix.translate(0.5f * (leftHandPosition + rightHandPosition));
            itemMatrix.rotateX(leftHandAngles[0]);
            // The belt mesh has fifteen glass voxels across. Fit it between
            // the palms, leaving its long neck free to tip towards the mouth.
            const float itemScale=item!=ordinary?
                (std::clamp)((action.appearance.handsPosition[0]-1.f-2.45f*handsScale)/7.5f,
                             .41f*handsScale,.59f*handsScale):handsScale;
            itemMatrix.scale(itemScale,itemScale,itemScale);
            itemMatrix.translate(item->sizeX() * -0.5f, item->sizeY() * -0.5f, item->sizeZ() * -0.5f);
            shader->setMatrices(itemMatrix, view, projection);
            item->draw();
        }
    }
    // Ability 82: the pet item (pet food) held out between the hands.
    if (m_creature->m_entityData.currentAbility == AbilityOfferPetFood) {
        Sprite *food = spriteManager->itemSprite(&m_creature->m_entityData.equipment.pet);
        if (food) {
            plasma::Matrix<float> foodMatrix = m_handsMatrix;
            foodMatrix.translate(0.5f * (leftHandPosition + rightHandPosition));
            foodMatrix.rotateX(leftHandAngles[0]);
            foodMatrix.scale(handsScale, handsScale, handsScale);
            foodMatrix.translate(food->sizeX() * -0.5f, food->sizeY() * -0.5f, 0.0f);
            shader->setMatrices(foodMatrix, view, projection);
            food->draw();
        }
    }
    // A bow or crossbow in either hand: the quiver (sprite 839) on the back, slanted to that side.
    if (m_creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon &&
        (m_creature->m_entityData.equipment.weaponLeft.id == WeaponBow ||
         m_creature->m_entityData.equipment.weaponLeft.id == WeaponCrossbow)) {
        Sprite *quiver = spriteManager->sprite(SpriteQuiver);
        if (quiver) {
            // The copy of the hands' matrix is overwritten at once (as in the code).
            plasma::Matrix<float> quiverMatrix = m_handsMatrix;
            quiverMatrix = m_bodyMatrix;
            quiverMatrix.rotateZ((float)((armSwing * 0.25f * 180.0f) / 3.141592653589793));
            quiverMatrix.translate(0.0f, -7.1f, 0.1f);
            quiverMatrix.rotate(45.0f, 0.0f, 1.0f, 0.0f);
            quiverMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
            quiverMatrix.scale(rightWeaponScale + 0.01f, rightWeaponScale + 0.01f, rightWeaponScale + 0.01f);
            quiverMatrix.translate(quiver->sizeX() * -0.5f, quiver->sizeY() * -0.5f, quiver->sizeZ() * -0.5f);
            shader->setMatrices(quiverMatrix, view, projection);
            quiver->draw();
        }
    }
    if (m_creature->m_entityData.equipment.weaponRight.category == ItemCategoryWeapon &&
        (m_creature->m_entityData.equipment.weaponRight.id == WeaponBow ||
         m_creature->m_entityData.equipment.weaponRight.id == WeaponCrossbow)) {
        Sprite *quiver = spriteManager->sprite(SpriteQuiver);
        if (quiver) {
            plasma::Matrix<float> quiverMatrix = m_handsMatrix;
            quiverMatrix = m_bodyMatrix;
            quiverMatrix.rotateZ((float)((armSwing * 0.25f * 180.0f) / 3.141592653589793));
            quiverMatrix.translate(0.0f, -7.1f, 0.1f);
            quiverMatrix.rotate(-45.0f, 0.0f, 1.0f, 0.0f);
            quiverMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
            quiverMatrix.scale(rightWeaponScale + 0.01f, rightWeaponScale + 0.01f, rightWeaponScale + 0.01f);
            quiverMatrix.translate(quiver->sizeX() * -0.5f, quiver->sizeY() * -0.5f, quiver->sizeZ() * -0.5f);
            shader->setMatrices(quiverMatrix, view, projection);
            quiver->draw();
        }
    }

    const bool readySpear=cast.pose==journey::Windup && cast.windupArt==journey::ThrownSpear && cast.poseMs>0;
    if(readySpear) {
        static const int slot=nova::modelSlot("zzz-nova-motion","02-reed-spear.cub",-1);
        if(Sprite *spear=slot>=0?spriteManager->sprite(slot):nullptr) {
            auto grip=m_handsMatrix;
            grip.translate(rightHandPosition);
            grip.rotateZ(rightHandAngles[2]);
            grip.rotateY(rightHandAngles[1]);
            grip.rotateX(rightHandAngles[0]+m_creature->m_entityData.headRotation*.5f);
            grip.scale(rightWeaponScale,rightWeaponScale,rightWeaponScale);
            grip.translate(-spear->sizeX()*.5f,-spear->sizeY()*.43f,-spear->sizeZ()*.5f);
            shader->setMatrices(grip,view,projection);
            spear->draw();
        }
    }
    // --- The right weapon --- Outside combat (no ability, or one of the peaceful ones, or gliding) a
    // weapon other than fists and bracelets hangs on the back; otherwise it is held in the right hand,
    // offset per weapon kind. Its tip and base start trails 0 and 1.
    if (m_rightWeaponSprite && !(m_creature->m_boomerangFlight && boomerang::equipped(*m_creature))) {
        m_rightWeaponMatrix = m_handsMatrix;
        // A charged weapon pulses brighter.
        if (m_creature->m_entityData.charge > 0.0f)
            shader->setMaterialColor(color * ((cosf(m_animationTime * 0.01f) + 1.0f) * 0.25f + 1.0f));
        // 2.2.39: an unfolded kindred weapon wears its spirit's colours; a weapon art's charge brightens the
        // weapon as it fills (a slow swell, never a flash), quicker once it is full.
        bool artTinted=false;
        {
            float r=1.f,g=1.f,b=1.f;
            spirits::tint(m_creature->m_entityData.equipment.weaponRight,r,g,b);
            float swell=1.f;
            if(cast.pose==journey::Windup && cast.poseMs>0 && cast.poseLength>0) {
                const int held=cast.poseLength-cast.poseMs;
                const float fill=std::clamp(float(held)/float(journey::FullCharge),0.f,1.f);
                const float beat=held>=journey::FullCharge?.5f+.5f*std::sin(float(held)*.012f):0.f;
                swell=1.f+.22f*fill+.10f*beat;
            }
            if(r!=1.f || g!=1.f || b!=1.f || swell!=1.f) {
                const float k=m_creature->m_entityData.charge>0.f?(cosf(m_animationTime*0.01f)+1.f)*.25f+1.f:1.f;
                shader->setMaterialColor(plasma::Vector<4,float>(color[0]*r*swell*k,color[1]*g*swell*k,color[2]*b*swell*k,color[3]));
                artTinted=true;
            }
        }
        unsigned char currentAbility = m_creature->m_entityData.currentAbility;
        const bool drawnArt=cast.poseMs>0 && ((cast.pose==journey::Windup && cast.windupArt!=journey::None && !readySpear) || cast.pose==journey::SwordBeam ||
            cast.pose==journey::HolyHammer || cast.pose==journey::AwakenedWave || cast.pose==journey::BladeTornado || cast.pose==journey::EarthPillar || cast.pose==journey::AirCombo ||
            cast.pose==journey::FormShift || cast.pose==journey::Fusion || cast.pose==journey::FollowUp || cast.pose==journey::Finisher ||
            cast.pose==journey::CometShot || cast.pose==journey::GreatOrb || cast.pose==journey::SpiritArt); // 2.2.39
        const bool staffRaised=wollay::groveCaster(m_creature->m_entityData.questZone[2]) &&
            m_creature->m_groveRayUntil>GetTickCount64();
        if (!customBody && !servingMeal && !working && !drawnArt && !staffRaised && !skillArmed && (currentAbility == AbilityNone || currentAbility == AbilityRangerKick ||
             currentAbility == AbilityPresentItem || currentAbility == AbilityRidePet ||
             currentAbility == AbilitySailBoat || currentAbility == AbilityTeleportToCity ||
             currentAbility == AbilityQuake || currentAbility == AbilityShuriken || currentAbility == AbilityDrink ||
             currentAbility == AbilityOfferPetFood || currentAbility == Ability85 || currentAbility == AbilitySneak ||
             currentAbility == AbilitySit || currentAbility == AbilityEat || currentAbility == AbilitySleep ||
             m_creature->m_entityData.binaryToggles.gliding) &&
            m_creature->m_entityData.equipment.weaponRight.id != WeaponFist &&
            m_creature->m_entityData.equipment.weaponRight.id != WeaponBracelet) {
            m_rightWeaponMatrix = m_bodyMatrix;
            m_rightWeaponMatrix.rotateZ((float)((armSwing * 0.25f * 180.0f) / 3.141592653589793));
            m_rightWeaponMatrix.translate(0.0f, -7.1f, 0.1f);
            // A staff hangs the other way.
            if (m_creature->m_entityData.equipment.weaponRight.id == WeaponStaff)
                m_rightWeaponMatrix.rotate(-45.0f, 0.0f, 1.0f, 0.0f);
            else
                m_rightWeaponMatrix.rotate(-135.0f, 0.0f, 1.0f, 0.0f);
            m_rightWeaponMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
            m_rightWeaponMatrix.scale(rightWeaponScale, rightWeaponScale, rightWeaponScale);
            m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f, m_rightWeaponSprite->sizeY() * -0.5f,
                                          m_rightWeaponSprite->sizeZ() * -0.5f);
        } else {
            m_rightWeaponMatrix.translate(rightHandPosition[0], rightHandPosition[1], rightHandPosition[2]);
            m_rightWeaponMatrix.rotateZ(rightHandAngles[2]);
            m_rightWeaponMatrix.rotateY(rightHandAngles[1]);
            m_rightWeaponMatrix.rotateX(rightHandAngles[0]);
            m_rightWeaponMatrix.rotate(rightWeaponTurn[2], 0.0f, 0.0f, 1.0f);
            m_rightWeaponMatrix.rotate(rightWeaponTurn[1], 0.0f, 1.0f, 0.0f);
            m_rightWeaponMatrix.rotate((pairedStrike?0.f:m_creature->m_entityData.headRotation*.5f) + rightWeaponTurn[0], 1.0f, 0.0f,
                                       0.0f);
            m_rightWeaponMatrix.scale(rightWeaponScale, rightWeaponScale, rightWeaponScale);
            // Where the hand grips each kind of weapon.
            if (vigilBody && m_rightWeaponSprite==vigilBody->right.get()) {
                m_rightWeaponMatrix.translate(-.5f*m_rightWeaponSprite->sizeX(),
                                              -.5f*m_rightWeaponSprite->sizeY(),-.5f*m_rightWeaponSprite->sizeZ());
            } else if (servingMeal) {
                // The center of the dish rests over the two palms, clear of the wrists.
                m_rightWeaponMatrix.translate(1.7f/rightWeaponScale-m_rightWeaponSprite->sizeX()*.5f,
                    -m_rightWeaponSprite->sizeY()*.5f,1.4f/rightWeaponScale);
            } else if (m_rightWeaponSprite == spriteManager->sprite(SpriteArrow)) {
                m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f - 1.0f, 0.5f, 1.0f);
            } else {
                unsigned char weapon = m_creature->m_entityData.equipment.weaponRight.id;
                if (weapon == WeaponStaff) {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f,
                                                  m_rightWeaponSprite->sizeY() * -0.5f, -10.0f);
                } else if (weapon == WeaponBracelet) {
                    m_rightWeaponMatrix.scale(0.6f, 0.6f, 0.6f);
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f,
                                                  (float)(1 - m_rightWeaponSprite->sizeY()),
                                                  m_rightWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponBow) {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f,
                                                  1.5f - m_rightWeaponSprite->sizeY(),
                                                  m_rightWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponCrossbow) {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f, 0.0f,
                                                  m_rightWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponBoomerang) {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f, -2.0f, -4.0f);
                } else if (weapon == WeaponFist) {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f,
                                                  m_rightWeaponSprite->sizeY() * -0.5f,
                                                  m_rightWeaponSprite->sizeZ() * -0.5f);
                } else {
                    m_rightWeaponMatrix.translate(m_rightWeaponSprite->sizeX() * -0.5f,
                                                  m_rightWeaponSprite->sizeY() * -0.5f, -4.0f);
                }
            }
        }
        shader->setMatrices(m_rightWeaponMatrix, view, projection);
        shader->setShininess(m_creature->m_entityData.equipment.weaponRight.shininess());
        const auto &weapon=m_creature->m_entityData.equipment.weaponRight;
        const bool changing=cast.pose==journey::FormShift && cast.poseMs>0 && cast.poseLength>0 &&
            (weapon.flags&journey::Awake) && cast.formGear==journey::fingerprint(weapon);
        const float elapsed=changing?1.f-float(cast.poseMs)/cast.poseLength:0.f;
        const float open=(weapon.flags&journey::Form)?elapsed:1.f-elapsed;
        Sprite *hilt=changing?spriteManager->spiritSection(weapon,0):nullptr;
        if(hilt && open>=.06f) {
            auto joint=m_rightWeaponMatrix;
            joint.translate(m_rightWeaponSprite->sizeX()*.5f,m_rightWeaponSprite->sizeY()*.5f,0);
            float before=0;
            for(int band=0;band<4;++band) {
                auto *section=spriteManager->spiritSection(weapon,band);
                // Each actual voxel section pivots at the tip of its parent.
                const float travel=binding::smooth((open-.07f*(band-1))/.77f);
                const float angle=band?(1.f-travel)*(band%2?64.f:-69.f):0.f;
                joint.rotateY(angle-before);before=angle;
                auto placed=joint;placed.translate(-section->sizeX()*.5f,-section->sizeY()*.5f,0);
                shader->setMatrices(placed,view,projection);section->draw();
                joint.translate(0,0,float(section->sizeZ()));
            }
        } else if(hilt) {
            Item resting=weapon;resting.flags&=~journey::Form;
            auto *closed=spriteManager->itemSprite(&resting);
            if(closed) {
                auto placed=m_rightWeaponMatrix;
                placed.translate((m_rightWeaponSprite->sizeX()-closed->sizeX())*.5f,
                                 (m_rightWeaponSprite->sizeY()-closed->sizeY())*.5f,0);
                shader->setMatrices(placed,view,projection);closed->draw();
            } else m_rightWeaponSprite->draw();
        } else m_rightWeaponSprite->draw();
        shader->setShininess(0.0f);
        if (m_creature->m_entityData.charge > 0.0f || artTinted)
            shader->setMaterialColor(color);
        m_trails[1][0] = m_rightWeaponMatrix * plasma::Vector<3, float>(m_rightWeaponSprite->sizeX() * 0.5f,
                                                                        m_rightWeaponSprite->sizeY() * 0.5f, 0.0f);
        m_trails[0][0] = m_rightWeaponMatrix * plasma::Vector<3, float>(m_rightWeaponSprite->sizeX() * 0.5f,
                                                                        m_rightWeaponSprite->sizeY() * 0.5f,
                                                                        (float)m_rightWeaponSprite->sizeZ());
    }

    // --- The left weapon --- As the right one, on the other side of the back (a shield upright, bows
    // and crossbows steeper), but gliding alone does not put it there; torches stay in the hand.
    // Animation 71 holds it between the hands. Its tip and base start trails 2 and 3.
    if (m_leftWeaponSprite) {
        m_leftWeaponMatrix = m_handsMatrix;
        unsigned char currentAbility = m_creature->m_entityData.currentAbility;
        const bool twinInHand=cast.poseMs>0 && (cast.pose==journey::BladeTornado ||
            (cast.pose==journey::Windup && cast.windupArt==journey::BladeTornado));
        if (!customBody && !twinInHand && !skillArmed && (currentAbility == AbilityNone || currentAbility == AbilityRangerKick ||
             currentAbility == AbilityPresentItem || currentAbility == AbilityRidePet ||
             currentAbility == AbilitySailBoat || currentAbility == AbilityTeleportToCity ||
             currentAbility == AbilityQuake || currentAbility == AbilityShuriken || currentAbility == AbilityDrink ||
             currentAbility == AbilityOfferPetFood || currentAbility == Ability85 || currentAbility == AbilitySneak ||
             currentAbility == AbilitySit || currentAbility == AbilityEat || currentAbility == AbilitySleep) &&
            m_creature->m_entityData.equipment.weaponLeft.id != WeaponTorch &&
            m_creature->m_entityData.equipment.weaponLeft.id != WeaponFist &&
            m_creature->m_entityData.equipment.weaponLeft.id != WeaponBracelet) {
            m_leftWeaponMatrix = m_bodyMatrix;
            m_leftWeaponMatrix.translate(0.5f, -0.65f, 0.5f);
            m_leftWeaponMatrix.rotateZ((float)((armSwing * 0.25f * 180.0f) / 3.141592653589793));
            unsigned char weapon = m_creature->m_entityData.equipment.weaponLeft.id;
            if (weapon == WeaponShield) {
                m_leftWeaponMatrix.translate(0.0f, -8.2f, 0.0f);
                m_leftWeaponMatrix.rotate(180.0f, 0.0f, 0.0f, 1.0f);
            } else if (weapon == WeaponBow || weapon == WeaponCrossbow) {
                m_leftWeaponMatrix.translate(0.0f, -6.2f, 0.0f);
                m_leftWeaponMatrix.rotate(-45.0f, 0.0f, 1.0f, 0.0f);
                m_leftWeaponMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
            } else {
                m_leftWeaponMatrix.translate(0.0f, -7.2f, 0.0f);
                m_leftWeaponMatrix.rotate(-225.0f, 0.0f, 1.0f, 0.0f);
                m_leftWeaponMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
            }
            m_leftWeaponMatrix.scale(leftWeaponScale, leftWeaponScale, leftWeaponScale);
            m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f, m_leftWeaponSprite->sizeY() * -0.5f,
                                         m_leftWeaponSprite->sizeZ() * -0.5f);
            shader->setMatrices(m_leftWeaponMatrix, view, projection);
            shader->setShininess(m_creature->m_entityData.equipment.weaponLeft.shininess());
            m_leftWeaponSprite->draw();
            shader->setShininess(0.0f);
        } else {
            if (m_animation == AnimationThrowRock)
                m_leftWeaponMatrix.translate(0.5f * (leftHandPosition + rightHandPosition) +
                                             plasma::Vector<3, float>(0.0f, 0.0f, 8.0f));
            else
                m_leftWeaponMatrix.translate(leftHandPosition[0], leftHandPosition[1], leftHandPosition[2]);
            m_leftWeaponMatrix.rotateZ(leftHandAngles[2]);
            m_leftWeaponMatrix.rotateY(leftHandAngles[1]);
            m_leftWeaponMatrix.rotateX(leftHandAngles[0]);
            m_leftWeaponMatrix.rotate(leftWeaponTurn[2], 0.0f, 0.0f, 1.0f);
            m_leftWeaponMatrix.rotate(leftWeaponTurn[1], 0.0f, 1.0f, 0.0f);
            m_leftWeaponMatrix.rotate((pairedStrike?0.f:m_creature->m_entityData.headRotation*.5f) + leftWeaponTurn[0], 1.0f, 0.0f,
                                      0.0f);
            m_leftWeaponMatrix.scale(leftWeaponScale, leftWeaponScale, leftWeaponScale);
            if (vigilBody && m_leftWeaponSprite==vigilBody->left.get()) {
                const bool shield=m_creature->m_entityData.equipment.weaponLeft.id==WeaponShield;
                m_leftWeaponMatrix.translate(-.5f*m_leftWeaponSprite->sizeX(),
                                             shield?0.f:-.5f*m_leftWeaponSprite->sizeY(),-.5f*m_leftWeaponSprite->sizeZ());
            } else if (m_leftWeaponSprite == spriteManager->sprite(SpriteArrow)) {
                m_leftWeaponMatrix.translate(1.0f - m_leftWeaponSprite->sizeX() * 0.5f, 0.5f, 1.0f);
            } else if (m_animation == AnimationThrowRock) {
                m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f, m_leftWeaponSprite->sizeY() * -0.5f,
                                             m_leftWeaponSprite->sizeZ() * -0.5f);
            } else {
                unsigned char weapon = m_creature->m_entityData.equipment.weaponLeft.id;
                if (weapon == WeaponBow) {
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f,
                                                 1.5f - m_leftWeaponSprite->sizeY(),
                                                 m_leftWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponCrossbow) {
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f, 0.0f,
                                                 m_leftWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponBracelet) {
                    m_leftWeaponMatrix.scale(0.6f, 0.6f, 0.6f);
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f,
                                                 (float)(1 - m_leftWeaponSprite->sizeY()),
                                                 m_leftWeaponSprite->sizeZ() * -0.5f);
                } else if (weapon == WeaponShield) {
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f, (vigilBody && vigilBody->left) ? 0.f : 3.f,
                                                 m_leftWeaponSprite->sizeZ() * -0.5f);
                } else if (m_creature->m_entityData.equipment.weaponRight.id == WeaponBoomerang) {
                    // The right weapon's kind decides here.
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f, -2.0f, -4.0f);
                } else if (weapon == WeaponFist) {
                    m_leftWeaponMatrix.rotateY(180.0f);
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f,
                                                 m_leftWeaponSprite->sizeY() * -0.5f,
                                                 m_leftWeaponSprite->sizeZ() * -0.5f);
                } else {
                    m_leftWeaponMatrix.translate(m_leftWeaponSprite->sizeX() * -0.5f,
                                                 m_leftWeaponSprite->sizeY() * -0.5f, -4.0f);
                }
            }
            if (m_creature->m_entityData.charge > 0.0f)
                shader->setMaterialColor(color * ((cosf(m_animationTime * 0.01f) + 1.0f) * 0.25f + 1.0f));
            shader->setMatrices(m_leftWeaponMatrix, view, projection);
            shader->setShininess(m_creature->m_entityData.equipment.weaponLeft.shininess());
            m_leftWeaponSprite->draw();
            shader->setShininess(0.0f);
            if (m_creature->m_entityData.charge > 0.0f)
                shader->setMaterialColor(color);
        }
        m_trails[3][0] = m_leftWeaponMatrix * plasma::Vector<3, float>(m_leftWeaponSprite->sizeX() * 0.5f,
                                                                       m_leftWeaponSprite->sizeY() * 0.5f, 0.0f);
        m_trails[2][0] = m_leftWeaponMatrix * plasma::Vector<3, float>(m_leftWeaponSprite->sizeX() * 0.5f,
                                                                       m_leftWeaponSprite->sizeY() * 0.5f,
                                                                       (float)m_leftWeaponSprite->sizeZ());
    }

    // Arrows in the left hand: on the back, at the left shoulder.
    if (arrowsSprite) {
        plasma::Matrix<float> arrowsMatrix = m_handsMatrix;
        arrowsMatrix = m_bodyMatrix;
        arrowsMatrix.translate(0.65f, -0.5f, 0.3f);
        arrowsMatrix.rotateZ((float)((armSwing * 0.25f * 180.0f) / 3.141592653589793));
        arrowsMatrix.translate(0.0f, -6.2f, 0.0f);
        arrowsMatrix.rotate(-45.0f, 0.0f, 1.0f, 0.0f);
        arrowsMatrix.rotate(90.0f, 0.0f, 0.0f, 1.0f);
        arrowsMatrix.scale(m_creature->m_entityData.appearance.weaponScale,
                           m_creature->m_entityData.appearance.weaponScale,
                           m_creature->m_entityData.appearance.weaponScale);
        arrowsMatrix.translate(arrowsSprite->sizeX() * -0.5f, arrowsSprite->sizeY() * -0.5f,
                               arrowsSprite->sizeZ() * -0.5f);
        shader->setMatrices(arrowsMatrix, view, projection);
        arrowsSprite->draw();
    }

    // --- The weapon trails --- The four trails' first points were just placed at the weapons, in
    // drawing space; this moves them by the creature's position against the origin, then the rest of
    // each trail follows: a circle for the spin of animation 69, a lag behind the first point while an
    // attack swings, else the first point repeated.
    plasma::Vector<3, float> shift((float)(-m_creature->m_drawnPosition[0] - m_originX),
                                   (float)(-m_creature->m_drawnPosition[1] - m_originY), 0.0f);
    m_trails[3][0] += shift;
    m_trails[2][0] += shift;
    m_trails[1][0] += shift;
    m_trails[0][0] += shift;
    if (m_animation == AnimationBlockStrike && m_animationTime > m_creature->anticipationTime() &&
        m_animationTime < m_creature->anticipationTime() + m_creature->strikeTime()) {
        // A circle around the creature that widens with the strike.
        plasma::Matrix<float> spinMatrix;
        spinMatrix.identity();
        spinMatrix.translate((float)(m_creature->m_drawnPosition[0] + originX),
                             (float)(m_creature->m_drawnPosition[1] + originY),
                             (float)(m_creature->m_drawnPosition[2] - m_creature->m_stepOffset + m_creatureOffset[2]));
        spinMatrix.rotateZ(m_creature->m_drawnRotation[2]);
        float outerTrailRadius = (float)(m_animationTime - m_creature->anticipationTime()) * 20.0f /
                                 (float)(m_creature->anticipationTime() + m_creature->strikeTime());
        float innerTrailRadius = outerTrailRadius * 0.5f;
        for (int i = 0; i < 16; i++) {
            float angle = (float)(i * 3.141592653589793 * 0.0625 - 1.5707963267948966);
            float cosine = cosf(angle);
            float sine = sinf(angle);
            m_trails[1][i] = spinMatrix * (innerTrailRadius * plasma::Vector<3, float>(sine, cosine, 0.0f)) + shift;
            m_trails[0][i] = spinMatrix * (outerTrailRadius * plasma::Vector<3, float>(sine, cosine, 0.0f)) + shift;
        }
    } else if (attackTrail || (!warriorPair && !attackMotion && (m_animation == AnimationLeftSweep || m_animation == AnimationRightSweep ||
                m_animation == AnimationOverheadChop || m_animation == 14 || m_animation == 12 ||
                m_animation == AnimationBlockJab || m_animation == AnimationParry ||
                m_animation == AnimationSwirlStrike || m_animation == AnimationSmash ||
                m_animation == AnimationCrossedWeaponSweep || m_animation == AnimationTwoHandedSweep ||
                m_animation == AnimationTwoHandedThrust || m_animation == AnimationTwoHandedSpin ||
                m_animation == AnimationGuardianCrushStrike || m_animation == AnimationAmbush ||
                m_animation == AnimationComboRising || m_animation == AnimationComboAerial ||
                m_animation == AnimationComboSlam || m_animation == AnimationComboShieldBash ||
                m_animation == AnimationComboCleave || m_animation == AnimationNovaCombo) &&
               m_animationTime > m_creature->anticipationTime() && m_animationTime < m_creature->attackDuration()) ||
               // Patch 749: the Hamstring cut leaves the blade's trail too, from the end of its draw-back through
               // the sweep and the hold (its own clock: the case above in the switch).
               (m_animation == AnimationHamstring && m_animationTime > 100 && m_animationTime < 430)) {
        // Both weapons swing: every point follows the one before it.
        float share = 0.0f;
        blend(share, 1.0f, milliseconds, 0.05f);
        for (int i = 1; i < 16; i++) {
            m_trails[1][i] += share * (m_trails[1][i - 1] - m_trails[1][i]);
            m_trails[0][i] += share * (m_trails[0][i - 1] - m_trails[0][i]);
            m_trails[3][i] += share * (m_trails[3][i - 1] - m_trails[3][i]);
            m_trails[2][i] += share * (m_trails[2][i - 1] - m_trails[2][i]);
        }
    } else if (!warriorPair && (m_animation == AnimationLeftSlash || m_animation == AnimationRightBackhand ||
                m_animation == AnimationLeftStab) &&
               m_creature->m_entityData.timeSinceAbility > m_creature->anticipationTime()) {
        // The left weapon swings; the right one's trail collapses.
        float share = 0.0f;
        blend(share, 1.0f, milliseconds, 0.05f);
        m_trails[3][0] = m_trails[3][0];
        m_trails[2][0] += 0.0f * (m_trails[2][0] - m_trails[3][0]);
        for (int i = 1; i < 16; i++) {
            m_trails[1][i] = m_trails[1][0];
            m_trails[0][i] = m_trails[1][0];
            m_trails[3][i] += share * (m_trails[3][i - 1] - m_trails[3][i]);
            m_trails[2][i] += share * (m_trails[2][i - 1] - m_trails[2][i]);
        }
    } else if (!warriorPair && (m_animation == AnimationRightSlash || m_animation == AnimationLeftBackhand ||
                m_animation == AnimationRightStab || m_animation == AnimationKick) &&
               m_creature->m_entityData.timeSinceAbility > m_creature->anticipationTime() &&
               m_creature->m_entityData.timeSinceAbility <
                   m_creature->holdTime() / 2 + m_creature->anticipationTime() + m_creature->strikeTime()) {
        // The right weapon swings (animation 50, the kick: from the foot).
        float share = 0.0f;
        blend(share, 1.0f, milliseconds, 0.075f);
        if (m_animation == AnimationKick) {
            m_trails[0][0] = creatureMatrix * plasma::Vector<3, float>(20.0f, 0.0f, -12.0f);
            m_trails[1][0] = creatureMatrix * plasma::Vector<3, float>(8.0f, 0.0f, -12.0f);
        } else {
            m_trails[1][0] = 0.5f * m_trails[1][0] + 0.5f * m_trails[0][0];
            m_trails[0][0] += 0.0f * (m_trails[0][0] - m_trails[1][0]);
        }
        for (int i = 1; i < 16; i++) {
            m_trails[1][i] += share * (m_trails[1][i - 1] - m_trails[1][i]);
            m_trails[0][i] += share * (m_trails[0][i - 1] - m_trails[0][i]);
            m_trails[3][i] = m_trails[3][0];
            m_trails[2][i] = m_trails[3][0];
        }
    } else {
        for (int i = 1; i < 16; i++) {
            m_trails[1][i] = m_trails[1][0];
            m_trails[0][i] = m_trails[0][0];
            m_trails[3][i] = m_trails[3][0];
            m_trails[2][i] = m_trails[2][0];
        }
    }
    shader->setMaterialColor(color);

    // --- The hands --- The left hand, with the lamp when it is lit; the right hand is the left sprite
    // mirrored (drawn with the opposite culling). A four-legged creature's hands swing like feet (the
    // other side's foot swing).
    if (m_handsSprite) {
        if (!(hiddenParts & (1 << HiddenCreatureLeftHand))) {
            m_leftHandMatrix = m_handsMatrix;
            // Patch 725 (MeadowGait.h): a long leg hangs from its top, which stays where it stands.
            const bool hipLeg = meadow_gait::jointed(m_creature->m_entityData.appearance);
            const float hipRise = hipLeg ? m_handsSprite->sizeZ() * 0.5f * handsScale : 0.0f;
            if (!hipLeg && (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped)))
                m_leftHandMatrix.rotate(rightFootSwing*vigilGait, 1.0f, 0.0f, 0.0f);
            m_leftHandMatrix.translate(leftHandPosition[0], leftHandPosition[1], leftHandPosition[2] + hipRise);
            m_leftHandMatrix.rotateZ(leftHandAngles[2]);
            m_leftHandMatrix.rotateY(leftHandAngles[1]);
            if (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))
                m_leftHandMatrix.rotate((hipLeg ? meadow_gait::swing(rightFootSwing) : rightFootSwing)*vigilGait, 1.0f, 0.0f, 0.0f);
            m_leftHandMatrix.rotateX(leftHandAngles[0]);
            m_leftHandMatrix.scale(handsScale, handsScale, handsScale);
            m_leftHandMatrix.translate(m_handsSprite->sizeX() * -0.5f, m_handsSprite->sizeY() * -0.5f,
                                       m_handsSprite->sizeZ() * (hipLeg ? -1.0f : -0.5f));
            crown_footing::settle(*m_creature,m_leftHandMatrix,m_handsSprite,originX,originY,1.f);
            shader->setMatrices(m_leftHandMatrix, view, projection);
            shader->setShininess(m_creature->m_entityData.equipment.hands.shininess());
            drawGarment(m_handsSprite,m_creature->m_entityData.equipment.hands,m_creature->m_ecoWet);
            if (m_creature->m_entityData.binaryToggles.lampOn) {
                Sprite *lamp = spriteManager->itemSprite(&m_creature->m_entityData.equipment.lamp);
                if (lamp) {
                    plasma::Matrix<float> lampMatrix = m_handsMatrix;
                    if (starter::stub(m_creature->m_entityData.equipment.lamp)) {
                        // 2.2.15: a candle in its dish stands upright on the palm. Alpha's lantern
                        // below hangs from the hand by its ring (its top at the hand).
                        lampMatrix.translate(leftHandPosition[0], leftHandPosition[1] + 1.0f,
                                             leftHandPosition[2] + 1.5f * handsScale);
                        lampMatrix.scale(0.8f, 0.8f, 0.8f);
                        lampMatrix.translate(lamp->sizeX() * -0.5f, lamp->sizeY() * -0.5f, 0.0f);
                    } else {
                    lampMatrix.translate(leftHandPosition[0], leftHandPosition[1] + 2.0f, leftHandPosition[2] - 2.0f);
                    lampMatrix.scale(0.8f, 0.8f, 0.8f);
                    lampMatrix.translate(lamp->sizeX() * -0.5f, 1.0f - lamp->sizeY() * 0.5f,
                                         (float)(2 - lamp->sizeZ()));
                    }
                    shader->setMatrices(lampMatrix, view, projection);
                    shader->setShininess(0.0f);
                    shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                    lamp->draw();
                    shader->setMaterialColor(color);
                }
            }
        }
        if (!(hiddenParts & (1 << HiddenCreatureRightHand))) {
            m_rightHandMatrix = m_handsMatrix;
            const bool hipLeg = meadow_gait::jointed(m_creature->m_entityData.appearance);
            const float hipRise = hipLeg ? m_handsSprite->sizeZ() * 0.5f * handsScale : 0.0f;
            if (!hipLeg && (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped)))
                m_rightHandMatrix.rotate(leftFootSwing*vigilGait, 1.0f, 0.0f, 0.0f);
            m_rightHandMatrix.translate(rightHandPosition[0], rightHandPosition[1], rightHandPosition[2] + hipRise);
            m_rightHandMatrix.rotateZ(rightHandAngles[2]);
            m_rightHandMatrix.rotateY(rightHandAngles[1]);
            if (m_creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))
                m_rightHandMatrix.rotate((hipLeg ? meadow_gait::swing(leftFootSwing) : leftFootSwing)*vigilGait, 1.0f, 0.0f, 0.0f);
            m_rightHandMatrix.rotateX(rightHandAngles[0]);
            m_rightHandMatrix.scale(-handsScale, handsScale, handsScale);
            m_rightHandMatrix.translate(m_handsSprite->sizeX() * -0.5f, m_handsSprite->sizeY() * -0.5f,
                                        m_handsSprite->sizeZ() * (hipLeg ? -1.0f : -0.5f));
            shader->getDevice()->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
            crown_footing::settle(*m_creature,m_rightHandMatrix,m_handsSprite,originX,originY,-1.f);
            shader->setMatrices(m_rightHandMatrix, view, projection);
            drawGarment(m_handsSprite,m_creature->m_entityData.equipment.hands,m_creature->m_ecoWet);
            if(vigilBody && vigilBody->bracelet) {
                auto band=m_rightHandMatrix;
                band.translate(0.f,1.f,1.f);
                shader->setMatrices(band,view,projection);vigilBody->bracelet->draw();
            }
            shader->getDevice()->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
        }
        shader->setShininess(0.0f);
    }

    if(m_bookOpening>0.f && m_handsSprite && !(hiddenParts&((1<<HiddenCreatureLeftHand)|(1<<HiddenCreatureRightHand)))) {
        static const int left=nova::modelSlot("wollay-quests","chronicle-left-gathering.cub",-1);
        static const int right=nova::modelSlot("wollay-quests","chronicle-right-gathering.cub",-1);
        const float lift=m_bookOpening*m_bookOpening*(3.f-2.f*m_bookOpening);
        const float angle=82.f-74.f*lift;
        auto spine=m_handsMatrix;
        spine.translate((leftHandPosition+rightHandPosition)*.5f);
        spine.translate(0.f,0.f,1.1f);
        spine.rotateX(29.f);
        spine.scale(.54f,.54f,.54f);
        shader->setMaterialColor(color);
        for(int side=0;side<2;++side) {
            const int slot=side?right:left;
            auto *leaf=slot>=0?spriteManager->sprite(slot):nullptr;
            if(!leaf)continue;
            auto model=spine;
            model.rotateY(side?-angle:angle);
            model.translate(side?0.f:-float(leaf->sizeX()),-.5f*leaf->sizeY(),-1.f);
            shader->setMatrices(model,view,projection);
            leaf->draw();
        }
    }
    // --- The wings --- Flapping with the walk cycle, mirrored by the flap's sign.
    if (canopyOpen) {
        // The single canopy and its eight cords hang from the troop harness,
        // independent of the soldier's hair and the pair of animated wing bones.
        m_leftWingMatrix=creatureMatrix;
        m_leftWingMatrix.translate(0.f,-1.f,3.5f);
        m_leftWingMatrix.rotateY(3.5f*std::sin(float(m_animationTime)*.0028f));
        m_leftWingMatrix.scale(1.22f,1.22f,1.22f);
        m_leftWingMatrix.translate(-.5f*m_wingsSprite->sizeX(),-.5f*m_wingsSprite->sizeY(),0.f);
        shader->setMatrices(m_leftWingMatrix,view,projection);
        m_wingsSprite->draw();
    } else if (m_wingsSprite) {
        const float stroke = winged.race==RaceOwl ? .70f : 1.f;
        const float center = -9.f-78.f*flight.airborne;
        const float flap = customBody ? (std::clamp)(-55.f+vigilWing,-101.f,-43.f) : flightPose ? center+(flight.wingOpening-center)*stroke :
            cosf(m_creature->m_walkPhase * 0.5f) * (m_creature->m_walkAmplitude * 90.0f) - 45.0f;
        const float sweep = flightPose ? flight.wingSweep : m_creature->m_entityData.appearance.wingsRotation;
        m_leftWingMatrix = customBody ? m_bodyMatrix : flightPose ? creatureMatrix : m_handsMatrix;
        m_leftWingMatrix.translate(-m_creature->m_entityData.appearance.wingsPosition[0],
                                   m_creature->m_entityData.appearance.wingsPosition[1],
                                   m_creature->m_entityData.appearance.wingsPosition[2]);
        m_leftWingMatrix.rotateX(sweep);
        m_leftWingMatrix.rotateY(flap);
        m_leftWingMatrix.rotateZ(-90.0f);
        m_leftWingMatrix.rotateX(90.0f);
        m_leftWingMatrix.scale(m_creature->m_entityData.appearance.wingScale,
                               m_creature->m_entityData.appearance.wingScale,
                               m_creature->m_entityData.appearance.wingScale);
        m_leftWingMatrix.translate(m_wingsSprite->sizeX() * -0.5f, 0.0f, m_wingsSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_leftWingMatrix, view, projection);
        m_wingsSprite->draw();
        m_rightWingMatrix = customBody ? m_bodyMatrix : flightPose ? creatureMatrix : m_handsMatrix;
        m_rightWingMatrix.translate(m_creature->m_entityData.appearance.wingsPosition[0],
                                    m_creature->m_entityData.appearance.wingsPosition[1],
                                    m_creature->m_entityData.appearance.wingsPosition[2]);
        m_rightWingMatrix.rotateX(sweep);
        m_rightWingMatrix.rotateY(-flap);
        m_rightWingMatrix.rotateZ(-90.0f);
        m_rightWingMatrix.rotateX(90.0f);
        m_rightWingMatrix.scale(m_creature->m_entityData.appearance.wingScale,
                                m_creature->m_entityData.appearance.wingScale,
                                m_creature->m_entityData.appearance.wingScale);
        m_rightWingMatrix.translate(m_wingsSprite->sizeX() * -0.5f, 0.0f, m_wingsSprite->sizeZ() * -0.5f);
        shader->setMatrices(m_rightWingMatrix, view, projection);
        m_wingsSprite->draw();
    }

    // --- The feet --- On the creature's matrix (not the body's), turned with the body turn, swung and
    // rolled by the walk cycle and lifted by the stride.
    if (m_feetSprite) {
        // Patch 725 (MeadowGait.h): a long leg hangs from its top, which stays where it stands.
        const bool hipLeg = meadow_gait::jointed(m_creature->m_entityData.appearance);
        const float hipRise = hipLeg ? m_feetSprite->sizeZ() * 0.5f * feetScale : 0.0f;
        const float hipDrop = m_feetSprite->sizeZ() * (hipLeg ? -1.0f : -0.5f);
        if (!(hiddenParts & (1 << HiddenCreatureLeftFoot))) {
            m_leftFootMatrix = creatureMatrix;
            m_leftFootMatrix.rotateZ(m_bodyTurn);
            float leftSwing = feetTurn + leftFootSwing;
            if (!hipLeg)
                m_leftFootMatrix.rotate(m_creature->m_entityData.appearance.feetRotation + leftSwing, 1.0f, 0.0f, 0.0f);
            m_leftFootMatrix.rotateY(footRoll);
            m_leftFootMatrix.translate(leftFootPosition[0], leftFootPosition[1],
                                       strideSize * 3.0f + leftFootPosition[2] + leftFootLift + hipRise);
            if (m_creature->m_entityData.currentAbility == AbilitySneak)
                m_leftFootMatrix.rotateX(leftFootSwing * -1.5f);
            m_leftFootMatrix.scale(feetScale, feetScale, feetScale);
            if (leftFootTurnedOut)
                m_leftFootMatrix.rotateZ(60.0f);
            else
                m_leftFootMatrix.rotate(hipLeg ? meadow_gait::swing(leftSwing) : leftSwing*vigilGait, 1.0f, 0.0f, 0.0f);
            // Each Thimble Spider foot drives four legs. The opposite fan
            // turns out from the body, with the two banks alternating.
            if(gladeKind==glade::Spider)m_leftFootMatrix.rotateZ(180.f);
            m_leftFootMatrix.translate(m_feetSprite->sizeX() * -0.5f, m_feetSprite->sizeY() * -0.5f, hipDrop);
            crown_footing::settle(*m_creature,m_leftFootMatrix,m_feetSprite,originX,originY,-1.f);
            shader->setMatrices(m_leftFootMatrix, view, projection);
            shader->setShininess(m_creature->m_entityData.equipment.feet.shininess());
            drawGarment(m_feetSprite,m_creature->m_entityData.equipment.feet,m_creature->m_ecoBootWet);
            shader->setShininess(0.0f);
        }
        if (!(hiddenParts & (1 << HiddenCreatureRightFoot))) {
            m_rightFootMatrix = creatureMatrix;
            m_rightFootMatrix.rotateZ(m_bodyTurn);
            float rightSwing = feetTurn + rightFootSwing;
            if (!hipLeg)
                m_rightFootMatrix.rotate(rightSwing, 1.0f, 0.0f, 0.0f);
            m_rightFootMatrix.rotateY(-footRoll);
            m_rightFootMatrix.translate(rightFootPosition[0], rightFootPosition[1],
                                        strideSize * 3.0f + rightFootPosition[2] + rightFootLift + hipRise);
            if (m_creature->m_entityData.currentAbility == AbilitySneak)
                m_rightFootMatrix.rotateX(rightFootSwing * -1.5f);
            m_rightFootMatrix.scale(feetScale, feetScale, feetScale);
            m_rightFootMatrix.rotate(hipLeg ? meadow_gait::swing(rightSwing)
                                            : m_creature->m_entityData.appearance.feetRotation + rightSwing*vigilGait, 1.0f, 0.0f, 0.0f);
            m_rightFootMatrix.translate(m_feetSprite->sizeX() * -0.5f, m_feetSprite->sizeY() * -0.5f, hipDrop);
            crown_footing::settle(*m_creature,m_rightFootMatrix,m_feetSprite,originX,originY,1.f);
            shader->setMatrices(m_rightFootMatrix, view, projection);
            shader->setShininess(m_creature->m_entityData.equipment.feet.shininess());
            drawGarment(m_feetSprite,m_creature->m_entityData.equipment.feet,m_creature->m_ecoBootWet);
            shader->setShininess(0.0f);
        }
    }
    if (frame.afterDraw)
        frame.afterDraw(frame, m_headSprite, m_headMatrix, m_handsSprite, m_leftHandMatrix, m_rightHandMatrix);
}
#endif

}
