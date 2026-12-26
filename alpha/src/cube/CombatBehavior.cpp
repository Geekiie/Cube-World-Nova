// Combat behavior selects attacks and movement in response to nearby creatures.
#include "cube/ArenaGames.h"
#include "cube/DefaultBlocks.h"
#include "cube/CombatBehavior.h"
#include "cube/CrabStrike.h"
#include "cube/SmokeCover.h"
#include "BombBurst.h"
#include "BroodEgg.h"
#include "cube/CavernSocial.h"
#include "cube/WorldDifficulty.h"
#include "cube/CompanionBite.h"
#include "cube/LivingCompanions.h"
#include "cube/RoostCountry.h"
#include "cube/ShoalPredation.h"
#include "cube/LivingLegacy.h"
#include "cube/TownDepths.h"
#include "cube/TownGuild.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/SpriteIds.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/CombatMoves.h"
#include "cube/PartyDowned.h"
#include "cube/FoeTactics.h"
#include "cube/FoeTelegraph.h"
#include "cube/FoeCries.h"
#include "cube/PackCall.h"
#include "cube/QuestScenarios.h"
#include "cube/WildCamps.h"
#include "cube/WollayEcology.h"
#include "cube/MimicTells.h"
#include "cube/FoeArts.h"        // 2.2.19: the curated enemy abilities
#include "cube/Elixirs.h"        // patch 748: the ward potions know a zone's fire and frost
#include "cube/DungeonBossRuntime.h"
#include "cube/FoeLevelFloor.h"   // patch 712: every kind's least level
#include "cube/FleePace.h"        // patch 714: what runs away runs slower than a traveler walks
#include "cube/CombatCombos.h"
#include "cube/Mycology.h"
#include "cube/RareElites.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include "cube/SequentialBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/ReefResidents.h"
#include <stdlib.h>
#include <map>
#include <set>
#include <cstring>
#include <iterator>
#include <unordered_map>

namespace cube {

// 2.2.15: enemy tactics (spacing, strings, recovery, reactions, specials, target scoring).
#include "FoeTactics.inl"
// 2.2.18: the dungeon bosses' fights (DungeonBosses.h), on the tactics above.
#include "DungeonBossFight.inl"
// 2.2.19: the dungeon rosters' menders (group heals; notes2219\rosters.md).
#include "DungeonRoster.inl"
// 2.2.19: the curated enemy abilities (FoeArts.h), on the tactics above.
#include "FoeArts.inl"

namespace {
enum {
    AbilityIdleResetMs = 10000,
    PotionDrinkLockMs = 3000,
    PetFoodComboLimit = 5,
    TamingAngerDurationMs = 20000,
    CloseNotice = 10, // blocks: a traveler this near is always noticed (territory and group yields aside)
    SpecialSkillCooldownMs = 20000,
    GolemSmashHorizontalVelocityScale = 2,
    FlyingAttackDecisionDelayMs = 2000,
    DodgeRandomDivisor = 10,
};
enum DodgeDirection {
    DodgeForward = 0,
    DodgeBackward = 1,
    DodgeSidePositive = 2,
    DodgeSideNegative = 3,
    DodgeDirectionCount = 4
};
}

CombatBehavior::CombatBehavior(float distance)
    : m_specialSkillDelay(SpecialSkillCooldownMs),
      m_targetAcquisitionRadius(distance),
      m_pursuitTime(0),
      m_targetDelay(0)
{}

bool CombatBehavior::Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates)
{
    Creature::EntityData &entity = creature->m_entityData;
    entity.binaryToggles.faceAim = false;
    if(wollay::calledPet(*creature))return false;
    if (ecology::mimic(ecology::role(entity.questZone[2])) && (ecology::dormant(entity.questZone[2]) ||
                                                               ecology::mawCue(entity.questZone[2]) == ecology::MawGrabs ||
                                                               ecology::mawCue(entity.questZone[2]) == ecology::MawChomps ||
                                                               ecology::mawCue(entity.questZone[2]) == ecology::MawBraces ||
                                                               ecology::mawCue(entity.questZone[2]) == ecology::MawRears)) {
        entity.acceleration = {0.f,0.f,0.f};
        return true;
    }
    const bool roostGuard=entity.questZone[2]==legends::HighlandRoost && entity.race==RaceDragon;
    auto outsideRoost=[&](const Creature::EntityData &who,float limit) {
        const auto offset=plasma::Vector<3,float>(who.position-entity.origin);
        return offset[0]*offset[0]+offset[1]*offset[1]>limit*limit;
    };
    if(roostGuard) {
        if(outsideRoost(entity,legends::ChaseRadius) || float(entity.position[2]-entity.origin[2])>58.f) {
            if(!m_returningToRoost)creature->clearPath();
            m_returningToRoost=true;
        }
        if(m_returningToRoost) {
            // Fly back with native collision and steering. Damage may still land on the return.
            creature->m_aggro.clear();creature->m_opponentId=0;entity.currentAbility=AbilityNone;
            const plasma::Vector<3,Fixed> home=entity.origin+plasma::Vector<3,Fixed>(0,0,entity.appearance.size[2]*.5f+.15f);
            auto delta=plasma::Vector<3,float>(home-entity.position);
            if(delta.squaredLength()>16.f) {
                const float horizontal=std::hypot(delta[0],delta[1]);
                if(horizontal>4.f) {
                    const float reach=entity.appearance.size[0]*.5f+2.f;
                    const plasma::Vector<3,Fixed> probe=entity.position+
                        plasma::Vector<3,Fixed>(reach*delta[0]/horizontal,reach*delta[1]/horizontal,0);
                    delta[2]=world->isBlocked(probe,entity.appearance.size,false)?horizontal*.9f:
                        std::clamp(delta[2],-horizontal*.35f,horizontal*.55f);
                }
                delta.normalize();const auto desired=delta*7.f;
                entity.acceleration=desired;
                entity.velocity+=(desired-entity.velocity)*std::clamp(elapsed*.003f,0.f,1.f);
                return true;
            }
            m_returningToRoost=false;entity.acceleration={0,0,0};m_targetDelay=2200;
        }
    }
    // A floor keeper roused from beyond its hollow holds its post, turns back or walks home.
    if(updates && town_depths::keeperHomeward(*world,*creature,elapsed,*updates))
        return true;
    if (entity.currentAbility != AbilitySit && entity.currentAbility != AbilityOfferPetFood &&
        entity.currentAbility != AbilitySleep && entity.currentAbility != AbilitySneak &&
        entity.timeSinceAbility > AbilityIdleResetMs)
        entity.currentAbility = AbilityNone;
    if (entity.rollTime != 0 || (entity.currentAbility == AbilityDrink && entity.timeSinceAbility < PotionDrinkLockMs))
        return true;

    if (entity.hp < creature->maxHP() * 0.25f && entity.timeSinceAbility > creature->attackDuration()) {
        std::vector<std::vector<ItemStack>> &tabs = creature->m_inventory.m_inventoryTabs;
        for (std::vector<std::vector<ItemStack>>::iterator tab = tabs.begin(); tab != tabs.end(); ++tab) {
            for (std::vector<ItemStack>::iterator stack = tab->begin(); stack != tab->end(); ++stack) {
                if (stack->quantity && stack->item.category == ItemCategoryConsumable &&
                    stack->item.id == ConsumableLifePotion) {
                    entity.currentAbility = AbilityDrink;
                    entity.timeSinceAbility = 0;
                    entity.actionItem = stack->item;
                    stack->removeOne();
                    float x = rand() * 4.0f / float(RAND_MAX) - 2.0f;
                    float y = rand() * 4.0f / float(RAND_MAX) - 2.0f;
                    entity.acceleration = plasma::Vector<3, float>(x, y, 0);
                    return true;
                }
            }
        }
    }

    // Pets inherit their owner's target priorities.
    // Drop an existing lock before either the legacy AI or the tactics scorer reads it.
    if (entity.hostilityType == HostilityEnemy) {
        for (auto i = creature->m_aggro.begin(); i != creature->m_aggro.end();) {
            Creature *seen = world->creatureByID(i->first);
            if (!seen || !smoke_cover::hidden(*seen)) { ++i; continue; }
            if (creature->m_opponentId == i->first) {
                creature->m_opponentId = 0;
                creature->clearPath();
            }
            i = creature->m_aggro.erase(i);
        }
    }
    const bool leftFight = foe::disengaged(*creature);
    if (leftFight) {
        creature->m_aggro.clear();
        creature->m_opponentId = 0;
        m_obstructedMs = m_detourMs = m_pursuitTime = 0;
    }
    Creature *target = world->creatureByID(creature->maxAggroTarget());
    // 2.2.15: an enemy scores its targets (threat, distance, roles, taunts; FoeTactics.inl).
    const bool tactics = updates && foe::active(*world, *creature);
    if (tactics && !leftFight)
        target = foe::chooseTarget(*world, *creature, target, elapsed);
    if (entity.hostilityType == HostilityPet) {
        Creature *owner = world->creatureByID(entity.ownerId);
        if (owner) {
            // 2.2.15: a hired companion leaves the fight to kneel by its downed employer (PartyDowned.h).
            if (owner->m_paidGuildCompanion==creature->m_id && downed::isDowned(*owner)) {
                if (creature->m_opponentId || !creature->m_aggro.empty()) {
                    creature->m_aggro.clear();creature->m_opponentId=0;creature->clearPath();entity.currentAbility=AbilityNone;
                }
                return false;
            }
            if (owner->m_companionId==creature->m_id && owner->m_entityData.hostilityType==HostilityPlayer) {
                const float full=creature->maxHP();
                const bool wasReturning=creature->m_bondReturning;
                creature->m_bondReturning=entity.hp<(wasReturning?.60f:.28f)*full || legacy::phase(*owner)==legacy::Wounded;
                if(creature->m_bondReturning) {
                    if(!wasReturning){creature->m_aggro.clear();creature->m_opponentId=0;creature->clearPath();entity.currentAbility=AbilityNone;}
                    // Yield to the native follow path and recovery, even when the owner's target remains alive.
                    return false;
                }
            }
            target = 0;
            if (owner->m_entityData.currentAbility == AbilityRidePet)
                return false;
            float weight = 0;
            for (std::map<long long, float>::iterator it = owner->m_hitCounts.begin(); it != owner->m_hitCounts.end();
                 ++it) {
                if (it->second > weight && world->creatureByID(it->first)) {
                    target = world->creatureByID(it->first);
                    weight = it->second;
                }
            }
            // Patch 725: a pet answers whatever has set on its owner too, as a hired hand does (companyThreat).
            if((!target || target->m_entityData.hp<=0) &&
               (owner->m_paidGuildCompanion==creature->m_id || owner->m_companionId==creature->m_id))
                target=guild::companyThreat(*world,*owner,*creature);
        }
    }
    const bool territorial=entity.hostilityType==HostilityEnemy && !entity.ownerId && world->m_livingGeography &&
                           world->m_marketTerritories>=7 && town_depths::wildResident(entity.questZone[2]);
    const float territory=territorial?float(cavern_social::group(entity.name).chase):0.f;
    const bool huntsPlayer=target && entity.hostilityType==HostilityEnemy && target->m_entityData.hostilityType==HostilityPlayer;
    const float acquireBase = m_targetAcquisitionRadius * (tactics ? (foe::bossTier(*creature) ? 1.6f : 1.4f) : 1.f);
    const float acquire = acquireBase * (entity.hostilityType == HostilityEnemy ? difficulty::aggroScale() : 1.f);
    const float notice = entity.hostilityType == HostilityEnemy ? (std::max)(25.f, acquire) : acquire;
    auto &pursuit = creature->m_playerPursuit;
    auto &travelers = pursuit.travelers;
    travelers.erase(std::remove_if(travelers.begin(), travelers.end(), [&](PlayerPursuit::Track &track) {
        const auto *player = world->creatureByID(track.player);
        if (!player || player->m_entityData.hp <= 0) return true;
        if (!track.escaped) return false;
        const auto delta = plasma::Vector<3,float>(player->m_entityData.position - entity.position);
        const float gap = delta.squaredLength();
        const bool seen = gap <= notice * notice && world->inRange(entity.position, player->m_entityData.position, true, notice);
        return PlayerPursuit::leftEncounter(track, gap, notice, seen);
    }), travelers.end());
    // Polish pass: a traveler in sight within notice range has not escaped (PlayerPursuit), whether or not a blow
    // has landed lately; the contact is renewed twice a second.
    if (huntsPlayer) {
        const unsigned now = unsigned(world->getClock());
        auto *track = pursuit.find(target->m_id);
        const auto &there = target->m_entityData.position;
        if (track && !track->escaped && now - track->contact >= 500u &&
            plasma::Vector<3,float>(there - entity.position).squaredLength() <= notice * notice &&
            world->inRange(entity.position, there, true, notice))
            pursuit.landed(target->m_id, now);
    }
    const bool stale = huntsPlayer && !pursuit.follow(target->m_id, unsigned(world->getClock()));
    if(target && (stale || (roostGuard && outsideRoost(target->m_entityData,legends::HuntRadius)) ||
       (world->m_livingGeography && world->m_marketTerritories >= 7 &&
        entity.hostilityType == HostilityEnemy && target->m_entityData.hostilityType == HostilityEnemy) ||
       target->m_combatAboveTravelers || world->ceilingBetween(entity.position, target->m_entityData.position) ||
       town_depths::campTruce(*world,creature,target) || !angling::smellsShoal(*creature,*target))) {
        creature->m_aggro.erase(target->m_id);
        creature->m_hitCounts.erase(target->m_id);
        if(creature->m_opponentId==target->m_id)creature->m_opponentId=0;
        creature->clearPath();
        entity.acceleration={0,0,0};
        target=nullptr;
    }
    if (!target && entity.hp < creature->maxHP() * 0.5f && entity.hostilityType == HostilityFriendlyNpc) {
        entity.currentAbility = AbilityDrink;
        entity.timeSinceAbility = 0;
        entity.actionItem.category = ItemCategoryConsumable;
        entity.actionItem.id = ConsumableGinsengSoup;
        entity.actionItem.level = (short)entity.level;
        entity.acceleration = plasma::Vector<3, float>(0, 0, 0);
        return true;
    }
    // 2.2.20: an enemy's specials come round faster on harder worlds (WorldDifficulty.h specialRate).
    m_specialSkillDelay -= entity.hostilityType == HostilityEnemy ? int(float(elapsed) * difficulty::specialRate() + .5f) : elapsed;
    if (m_specialSkillDelay < 0)
        m_specialSkillDelay = 0;
    bool tamingAnger = false;
    for (std::list<Creature::Buff>::iterator it = creature->m_buffs.begin(); it != creature->m_buffs.end(); ++it) {
        if (it->type == BuffTamingAnger) {
            tamingAnger = true;
            break;
        }
    }
    if (!target && !(entity.hostilityType == HostilityPet && entity.ownerId != 0) && m_targetDelay <= 0) {
        float nearestDistance = notice * notice;
        for (std::map<long long, Creature *>::iterator it = world->m_creatures.begin(); it != world->m_creatures.end();
             ++it) {
            Creature *other = it->second;
            if (!other || other == creature || other->m_entityData.hp <= 0 ||
                other->m_entityData.hostilityType == HostilityPet)
                continue;
            const Creature::EntityData &candidate = other->m_entityData;
            if (candidate.hostilityType == HostilityPlayer) {
                if (entity.hostilityType == HostilityEnemy && smoke_cover::hidden(*other)) continue;
                const auto *track = pursuit.find(other->m_id);
                if (track && track->escaped) continue;
            }
            plasma::Vector<3, float> offset(candidate.position - entity.position);
            float distance = offset.squaredLength();
            if (other->m_stealth > 0) {
                float visibility = 1.0f - (float)pow(1.5, (float)(candidate.level - entity.level)) * other->m_stealth;
                if (visibility < 0.1f)
                    visibility = 0.1f;
                distance /= visibility * visibility;
            }
            // 2.2.15: a sneaking traveler is noticed only from nearer (class and level; CombatMoves.h).
            {
                const float noticed = combat_moves::detection(*creature, *other);
                distance /= noticed * noticed;
            }
            const bool offered=companion_bite::offering(*creature,*other);
            if (leftFight && !offered) continue;
            // Polish pass: a traveler who comes this close is met whatever the territory (a lurker, a beast off
            // its ground on the way home); a hostile body never just stands beside you.
            const bool close=offset.squaredLength()<=CloseNotice*CloseNotice;
            if ((!roostGuard || !outsideRoost(candidate,legends::HuntRadius)) &&
                (!territorial || close || (!outsideRoost(candidate,territory) && !outsideRoost(entity,territory+3.f))) &&
                !tamingAnger && distance < nearestDistance && angling::smellsShoal(*creature,*other) &&
                (world->areEnemies(creature, other) || (entity.hostilityType==HostilityPet && !entity.ownerId && offered)) &&
                world->inRange(entity.position, candidate.position, true, 200.0f) &&
                (!creature->isPeaceful() || offered)) {
                nearestDistance = distance;
                target = other;
            }
        }
        if(target && territorial &&
           plasma::Vector<3,float>(target->m_entityData.position-entity.position).squaredLength()>CloseNotice*CloseNotice) {
            // Only passive acquisition yields to a neighboring group's ongoing fight. Direct hits
            // and existing threat above still let a traveler deliberately engage several animals,
            // and (polish pass) one who comes within CloseNotice is met at once.
            const auto group=cavern_social::group(entity.name);
            for(const auto &entry:world->m_creatures) {
                auto *fighter=entry.second;
                if(!fighter || fighter==creature)continue;
                const auto &e=fighter->m_entityData;
                if(e.hp<=0 || e.ownerId || e.hostilityType!=HostilityEnemy || !town_depths::wildResident(e.questZone[2]) || e.questZone[0]!=entity.questZone[0] ||
                   e.questZone[1]!=entity.questZone[1] || town_depths::floorOf(e.questZone[2])!=town_depths::floorOf(entity.questZone[2]))continue;
                const auto threat=fighter->m_aggro.find(target->m_id);
                if(threat==fighter->m_aggro.end() || threat->second<=0.f ||
                   plasma::Vector<3,float>(e.position-target->m_entityData.position).squaredLength()>24.f*24.f)continue;
                if(cavern_social::sharesFight(group,cavern_social::group(e.name),
                       plasma::Vector<3,float>(e.origin-entity.origin).squaredLength()))continue;
                target=nullptr;m_targetDelay=700+int(unsigned(creature->m_id)%430u);
                break;
            }
        }
        if (target) {
            creature->m_aggro[target->m_id] = 1.0f;
            // A new encounter: its contact starts now (an older one's stale contact must not end it at once).
            if (target->m_entityData.hostilityType == HostilityPlayer)
                pursuit.landed(target->m_id, unsigned(world->getClock()));
            world->onAttack(target, creature, updates);
        }
    }
    entity.binaryToggles.fastMovement =
        target &&
        (entity.currentAbility == AbilityNone ||
         entity.timeSinceAbility > creature->holdTime() / 2 + creature->anticipationTime() + creature->strikeTime());
    creature->m_shoalQuarry = target && angling::schoolKind(target->m_entityData.questZone[2])>=0 ? target->m_id : 0;
    m_targetDelay -= elapsed;
    if (m_targetDelay < 0)
        m_targetDelay = 0;
    if (!target) {
        m_obstructedMs=m_detourMs=0;
        m_pursuitTime = 0;
        if (tactics)
            foe::calm(*creature);
        return false;
    }

    Creature::EntityData &enemy = target->m_entityData;
    plasma::Vector<3, float> offset(enemy.position - entity.position);
    float range = entity.appearance.size[0] * 2.0f + enemy.appearance.size[0];
    if (crab_strike::large(entity)) {
        // This pursuit compares centre distances in 3D. Account for the
        // different centre heights of two creatures on the same surface.
        const float planar=crab_strike::approach(entity.appearance.size[0],enemy.appearance.size[0]);
        range=std::hypot(planar,.5f*(entity.appearance.size[2]-enemy.appearance.size[2]));
    }
    bool inSight = world->inRange(entity.position, enemy.position, true, 200.0f);
    if(entity.questZone[2]==reef::Tag+reef::Sovereign && updates) {
        m_tideRest=(std::max)(0,m_tideRest-elapsed);
        if(!m_tideWindup && !m_tideRest && inSight && offset.squaredLength()>36.f && offset.squaredLength()<40.f*40.f &&
           (enemy.flags&(1<<CreatureFlagInWater))) {
            const auto dir=offset.normalized();
            for(int i=0;i<3;++i)m_tideAim[i]=dir[i];
            m_tideWindup=950;m_tideRest=8200;
            for(int side:{-1,1}) {
                ServerUpdates::ParticlePacket wake{};
                wake.position=entity.position+plasma::Vector<3,Fixed>(side*dir[1]*2.f,-side*dir[0]*2.f,0.f);
                wake.acceleration={-dir[0]*2.f,-dir[1]*2.f,.6f};
                wake.type=ParticleGlow;wake.color={.33f,.81f,.77f,.8f};
                wake.size=.17f;wake.count=9;wake.spread=.9f;updates->particles.push_back(wake);
            }
        }
        if(m_tideWindup) {
            m_tideWindup=(std::max)(0,m_tideWindup-elapsed);
            entity.acceleration={0,0,0};
            if(m_tideWindup)entity.velocity*=std::exp(-elapsed*.003f);
            else entity.velocity+=plasma::Vector<3,float>(m_tideAim[0],m_tideAim[1],m_tideAim[2])*23.f;
            return true;
        }
    }
    if(!inSight && (entity.flags&(1<<CreatureFlagMovementBlocked)))m_obstructedMs+=elapsed;
    else if(inSight)m_obstructedMs=m_detourMs=0;
    if(m_obstructedMs>=850 && !m_detourMs) {
        m_obstructedMs=0;
        const float length=std::hypot(offset[0],offset[1]);
        if(length>1.f)for(int side:{1,-1}) {
            const float dx=side*offset[1]/length,dy=-side*offset[0]/length;
            const auto probe=entity.position+plasma::Vector<3,Fixed>(dx*3.f,dy*3.f,0);
            if(world->isBlocked(probe,entity.appearance.size,false))continue;
            creature->clearPath();entity.currentAbility=AbilityNone;
            m_detourX=dx;m_detourY=dy;m_detourMs=900;break;
        }
    }
    if(m_detourMs>0) {
        m_detourMs=(std::max)(0,m_detourMs-elapsed);
        entity.acceleration={m_detourX*56.f,m_detourY*56.f,0.f};
        entity.binaryToggles.fastMovement=true;return true;
    }
    if (!crab_strike::large(entity) && creature->isAttackingFromRange() && inSight &&
        ((entity.currentAbility != AbilityExplosion && entity.currentAbility != AbilityCyclone &&
          entity.currentAbility != AbilityLava) ||
         entity.timeSinceAbility >= creature->anticipationTime()))
        range = 50.0f;
    if (entity.race == RaceRockling || entity.race == RaceGolem || entity.race == RaceSnowGolem ||
        entity.race == RaceEmberGolem)
        range = 20.0f;
    if (entity.currentAbility == AbilityFireRay || entity.currentAbility == AbilitySupportRay ||
        entity.currentAbility == AbilityThrowRock)
        range = 50.0f;
    if (entity.currentAbility == AbilityShellSpin)
        range = entity.appearance.size[0] + enemy.appearance.size[0];
    if ((entity.race == RaceCinderHart || entity.race == RaceMammothCalf) && inSight)
        range = 18.0f;
    int specialSkill = 0;
    if(huntsPlayer && range>=16.f) {
        const bool ranged=enemy.classType==ClassMage || enemy.classType==ClassRanger;
        range=ranged?10.f:(std::max)(range,22.f);
        if(ranged && inSight && offset.squaredLength()>14.f*14.f && entity.currentAbility==AbilityNone &&
           world->canWalkStraight(creature,entity.position,enemy.position,range)) {
            entity.acceleration=offset.normalized()*62.f;
            entity.binaryToggles.fastMovement=true;return true;
        }
        if(!ranged && inSight && entity.currentAbility==AbilityNone &&
           (entity.flags&(1<<CreatureFlagOnGround))) {
            plasma::Vector<3,float> retreat(-offset[0],-offset[1],0.f);
            const float separation=retreat.squaredLength();
            if(separation>1.f && separation<81.f) {
                retreat.normalize();
                const float side=(creature->m_id&1)?1.f:-1.f;
                const plasma::Vector<3,float> across(-retreat[1]*side,retreat[0]*side,0.f);
                const plasma::Vector<3,float> options[]={retreat,retreat*.6f+across*.8f,
                                                        retreat*.6f-across*.8f};
                for(const auto &escape:options) {
                    const auto next=entity.position+plasma::Vector<3,Fixed>(escape*4.f);
                    if(!world->canWalkStraight(creature,entity.position,next,.6f))continue;
                    entity.acceleration=escape*48.f;
                    return true;
                }
            }
        }
    }
    const float rangeBefore = range;
    if (m_specialSkillDelay == 0 && !creature->m_specialSkills.empty()) {
        specialSkill = creature->m_specialSkills[rand() % creature->m_specialSkills.size()];
        if (specialSkill == Ability93 || specialSkill == AbilityQuake || specialSkill == AbilityHeadbutt ||
            specialSkill == AbilityHornCharge)
            range = 20.0f;
        if (specialSkill == AbilityCyclone || specialSkill == AbilityLava)
            range = entity.appearance.size[0] * 2.0f + enemy.appearance.size[0];
        // 2.2.19 (the player: "too many enemies have aoe attacks, and they use them way too often"): a spawn's area art
        // (a quake, a stomp, a spin, an explosion) only from a body it fits, and on the shared area clock; otherwise
        // the turn passes as if it had been used (the same rand() draw, never more).
        // A legacy saved/imported ability is still drawn from the same RNG slot. Authored
        // guild, camp and Biter moves already run through their motion and contact controller.
        if (tactics && (creature->m_foe.surfaceSpecial || entity.race == RaceBiter ||
            (foe::areaAbility(specialSkill) && (!foe::aoeFits(*creature) || creature->m_foe.aoeCd > 0)))) {
            m_specialSkillDelay = SpecialSkillCooldownMs;
            specialSkill = 0;
            range = rangeBefore;
        }
    }
    if (!inSight)
        range = 1.0f;

    // 2.2.18: a boss never leaves its arena (tell::setArena); it holds the edge while its quarry is outside.
    if (tactics && foe::arenaHold(*world, *creature, *target, elapsed)) {
        m_pursuitTime = 0;
        return true;
    }
    // 2.2.15: enemy tactics. Hold: the tactics moved and attacked this tick; Pass: Alpha's own pursuit and
    // attack choice below (paced families attack only inside the windows the tactics open).
    if (tactics && enemy.currentAbility != AbilityOfferPetFood &&
        foe::drive(*world, *creature, *target, elapsed, updates, inSight) == foe::Hold) {
        m_pursuitTime = 0;
        creature->clearPath();
        return true;
    }

    // Stop to feed, aim or attack once the target is visible and in reach.
    if (!(offset.squaredLength() > range * range) && inSight) {
        m_pursuitTime = 0;
        creature->clearPath();
        creature->unused13e0 = 0;
        entity.acceleration = plasma::Vector<3, float>(0, 0, 0);
        if (!tamingAnger && companion_bite::inReach(*world,*creature,*target)) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                if (entity.currentAbility != AbilityPetFood || creature->m_opponentId!=target->m_id)
                    entity.hitCombo = 0;
                if (entity.hitCombo < PetFoodComboLimit) {
                    creature->m_opponentId=target->m_id;
                    entity.currentAbility = AbilityPetFood;
                    entity.timeSinceAbility = 0;
                } else {
                    bool found = false;
                    Creature::Buff buff;
                    for (std::list<Creature::Buff>::iterator it = creature->m_buffs.begin();
                         it != creature->m_buffs.end(); ++it) {
                        if (it->type == BuffTameness) {
                            buff = *it;
                            found = true;
                        }
                    }
                    if (found) {
                        buff.timeRemaining = 0;
                        buff.strength = 0;
                        world->applyBuff(creature, buff, updates);
                    }
                    buff.type = BuffTamingAnger;
                    buff.timeRemaining = TamingAngerDurationMs;
                    buff.strength = 0;
                    buff.sourceId = target->m_id;
                    world->applyBuff(creature, buff, updates);
                }
            }
            return true;
        }
        plasma::Vector<3, float> aim(enemy.position - entity.position);
        entity.binaryToggles.faceAim = true;
        float distance = aim.squaredLength();
        const plasma::Vector<3, float> velocityBefore = entity.velocity; // 2.2.19: for gateArea
        if (specialSkill) {
            m_specialSkillDelay = SpecialSkillCooldownMs;
            entity.currentAbility = (unsigned char)specialSkill;
            entity.timeSinceAbility = 0;
        } else if (entity.race == RaceCinderHart || entity.race == RaceMammothCalf ||
                   entity.race == RaceSeaCrab || entity.race == RaceMireOracle) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                int previous = entity.currentAbility;
                if (entity.race == RaceSeaCrab) {
                    entity.currentAbility = previous == AbilityShellBlock ? AbilityShellSpin :
                        previous == AbilityLeftStab ? AbilityRightStab :
                        previous == AbilityRightStab ? AbilityShellBlock : AbilityLeftStab;
                } else if (entity.race == RaceMireOracle) {
                    entity.currentAbility = distance < 49.f ? AbilitySmash :
                        previous == AbilityFireRay ? AbilityFireball : AbilityFireRay;
                } else if (distance > 36.f) {
                    entity.currentAbility = AbilityHornCharge;
                } else {
                    entity.currentAbility = previous == AbilityStomp ? AbilityBite : AbilityStomp;
                }
                entity.timeSinceAbility = 0;
            }
        } else if (entity.race == RaceMammoth) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                std::vector<int> abilities;
                abilities.push_back(AbilityHornCharge);
                abilities.push_back(AbilityStomp);
                abilities.push_back(AbilityScream);
                entity.currentAbility = (unsigned char)abilities[rand() % abilities.size()];
                entity.timeSinceAbility = 0;
            }
        } else if (entity.race == RaceRuneGiant) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                std::vector<int> abilities;
                abilities.push_back(AbilityLeftStab);
                abilities.push_back(AbilityRightStab);
                abilities.push_back(AbilityKick);
                if (entity.appearance.headModel == SpriteRuneGiantHeadLaser)
                    abilities.push_back(AbilityFireRay);
                else
                    abilities.push_back(AbilityCyclone);
                entity.currentAbility = distance > 100.f ? AbilityFireRay :
                    (unsigned char)abilities[rand() % abilities.size()];
                entity.timeSinceAbility = 0;
            }
            if (entity.currentAbility == AbilityFireRay)
                aim = plasma::Vector<3, float>(enemy.position - creature->sightPosition());
        } else if (entity.race == RaceRockling || entity.race == RaceGolem || entity.race == RaceSnowGolem ||
                   entity.race == RaceEmberGolem) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                std::vector<int> abilities;
                abilities.push_back(AbilityThrowRock);
                abilities.push_back(AbilitySmash);
                abilities.push_back(AbilityDashForward);
                entity.currentAbility = (unsigned char)abilities[rand() % abilities.size()];
                entity.timeSinceAbility = 0;
                // 2.2.16: with the tactics a golem or rockling rushes (Alpha's DashForward) only to close a
                // real distance; up close it throws or smashes (its sweep and leap are the tactics' specials).
                if (tactics && entity.currentAbility == AbilityDashForward && distance < 100.0f)
                    entity.currentAbility = AbilityThrowRock;
                if (entity.currentAbility == AbilitySmash) {
                    entity.velocity = plasma::Vector<3, float>((enemy.position - entity.position) *
                                                               Fixed(GolemSmashHorizontalVelocityScale));
                    entity.velocity[2] = 15.0f;
                }
            }
        } else if (entity.race == RaceSaurian) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                std::vector<int> abilities;
                if (entity.appearance.headModel == SpriteMonsterHeadReptileHorn1 ||
                    entity.appearance.headModel == SpriteMonsterHeadReptileHorn2 ||
                    entity.appearance.headModel == SpriteMonsterHeadReptileHorn3)
                    abilities.push_back(AbilityHornCharge);
                else
                    abilities.push_back(AbilityHeadbutt);
                if (entity.appearance.tailModel == SpriteMonsterTailReptileSpike1 ||
                    entity.appearance.tailModel == SpriteMonsterTailReptileSpike2)
                    abilities.push_back(AbilityTailStrike);
                if (entity.appearance.handsModel == SpriteMonsterFootReptileClaw1 ||
                    entity.appearance.handsModel == SpriteMonsterFootReptileClaw2)
                    abilities.push_back(AbilityBite);
                else
                    abilities.push_back(AbilityStomp);
                if (entity.appearance.chestModel == SpriteMonsterBodyReptileSpiked1 ||
                    entity.appearance.chestModel == SpriteMonsterBodyReptileSpiked2) {
                    abilities.push_back(AbilityDashLeft);
                    abilities.push_back(AbilityDashRight);
                }
                if (entity.appearance.chestModel == SpriteMonsterBodyReptileCrest1 ||
                    entity.appearance.chestModel == SpriteMonsterBodyReptileCrest2 ||
                    entity.appearance.chestModel == SpriteMonsterBodyReptileCrest3 ||
                    entity.appearance.chestModel == SpriteMonsterBodyReptileCrest4 ||
                    entity.appearance.chestModel == SpriteMonsterBodyReptileCrest5)
                    abilities.push_back(AbilityDashForward);
                if (entity.currentAbility != AbilityShellBlock && entity.currentAbility != AbilityShellSpin &&
                    entity.appearance.chestModel == SpriteMonsterBodyReptileShell && rand() % 2)
                    abilities.push_back(AbilityShellBlock);
                if (entity.currentAbility != AbilityShellBlock && entity.currentAbility != AbilityShellSpin &&
                    entity.appearance.chestModel == SpriteMonsterBodyReptileShellSpiked && rand() % 2)
                    abilities.push_back(AbilityShellSpin);
                if (entity.currentAbility != AbilityScream)
                    abilities.push_back(AbilityScream);
                if (!abilities.empty()) {
                    entity.currentAbility = (unsigned char)abilities[rand() % abilities.size()];
                    entity.timeSinceAbility = 0;
                }
            }
        } else if (creature->isCaster()) {
            if (distance < 3600.0f) {
                if (entity.mp > 0.5f && rand() % 2)
                    creature->performSpecialAttack();
                else
                    creature->performAttack();
                if (entity.currentAbility == AbilityFireSwirl || entity.currentAbility == AbilityFireVortex ||
                    entity.currentAbility == AbilityWaterSwirl || entity.currentAbility == AbilityWaterVortex) {
                    if (entity.timeSinceAbility - elapsed <= creature->anticipationTime())
                        creature->m_abilityTarget = target->m_drawnPosition;
                    else
                        aim = plasma::Vector<3, float>(creature->m_abilityTarget - entity.position);
                }
                if (entity.currentAbility == AbilitySupportRay && distance > 25.0f) {
                    float angle = entity.timeSinceAbility * 0.005f;
                    aim[0] += (float)cos(angle) * 1.5f;
                    aim[1] += (float)sin(angle) * 1.5f;
                }
            }
        } else if (entity.race == RaceDragon) {
            if (distance < 64.0f) {
                entity.attackRotation = plasma::Vector<3, float>(enemy.position - entity.position);
                entity.binaryToggles.faceAim = true;
                if (entity.timeSinceAbility > FlyingAttackDecisionDelayMs) {
                    if (rand() % 2 && !(entity.position[2] - enemy.position[2] > 8.0f)) {
                        // A wingbeat lift that tops out a few blocks over the quarry under
                        // the flier's light gravity (3 blocks/s^2). The former 30 blocks/s
                        // launch threw the animal some 150 blocks up and left it drifting.
                        const float over = std::clamp(float(enemy.position[2] - entity.position[2]) + 5.0f, 4.0f, 9.0f);
                        entity.velocity[2] = std::sqrt(6.0f * over);
                    } else {
                        entity.timeSinceAbility = 0;
                        entity.currentAbility = AbilityForwardRoll;
                        entity.velocity = plasma::Vector<3, float>(enemy.position - entity.position);
                        if (entity.velocity.squaredLength() > 0) {
                            entity.velocity.normalize();
                            entity.velocity *= 10.0f;
                        }
                    }
                }
            } else if (distance < 3600.0f && entity.timeSinceAbility > creature->attackDuration()) {
                entity.timeSinceAbility = 0;
                entity.currentAbility = AbilityFireball;
                entity.attackRotation = plasma::Vector<3, float>(
                    enemy.position - entity.position +
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0, 0, enemy.appearance.size[2] * 0.4f)));
            }
        } else if ((entity.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) &&
                   (entity.appearance.appearanceFlags & (1 << AppearanceFlagBiteAttack))) {
            entity.binaryToggles.faceAim = false;
            if (distance < 64.0f) {
                entity.attackRotation = plasma::Vector<3, float>(enemy.position - entity.position);
                entity.binaryToggles.faceAim = true;
                if (entity.timeSinceAbility > FlyingAttackDecisionDelayMs) {
                    if (rand() % 2 && !(entity.position[2] - enemy.position[2] > 2.0f)) {
                        entity.velocity[2] = 5.0f;
                    } else {
                        entity.timeSinceAbility = 0;
                        entity.currentAbility = AbilityForwardRoll;
                        entity.velocity = plasma::Vector<3, float>(enemy.position - entity.position);
                        if (entity.velocity.squaredLength() > 0) {
                            entity.velocity.normalize();
                            entity.velocity *= 10.0f;
                        }
                    }
                }
            }
        } else if (entity.race == RaceSnoutBeetle || entity.equipment.weaponRight.id == WeaponBow ||
                   entity.equipment.weaponRight.id == WeaponCrossbow ||
                   entity.equipment.weaponRight.id == WeaponBoomerang) {
            if (distance < 3600.0f) {
                if (entity.currentAbility != AbilityChargedShot && entity.currentAbility != AbilitySalvo &&
                    entity.currentAbility != AbilityChargeBoomerang && entity.rollTime == 0 &&
                    rand() % DodgeRandomDivisor == 0 && !tactics && !creature->isBoss() && entity.appearance.size[0] < 2.0f &&
                    entity.timeSinceAbility >= creature->attackDuration() &&
                    (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                    plasma::Vector<3, float> direction(enemy.position - entity.position);
                    direction[2] = 0;
                    if (direction.squaredLength() > 0) {
                        direction.normalize();
                        switch (rand() % DodgeDirectionCount) {
                        case DodgeForward:
                            entity.velocity = direction * 20.0f;
                            break;
                        case DodgeBackward:
                            entity.velocity = direction * -20.0f;
                            break;
                        case DodgeSidePositive:
                            entity.velocity = direction.cross(plasma::Vector<3, float>(0, 0, 1)) * 20.0f;
                            break;
                        case DodgeSideNegative:
                            entity.velocity = direction.cross(plasma::Vector<3, float>(0, 0, 1)) * -20.0f;
                            break;
                        }
                        entity.velocity[2] += 5.0f;
                        entity.rollTime = RollDurationMs;
                    }
                } else if (entity.mp < 0.8 && entity.currentAbility != AbilityChargedShot &&
                           entity.currentAbility != AbilitySalvo && entity.currentAbility != AbilityChargeBoomerang) {
                    creature->performAttack();
                } else if (entity.rollTime == 0 && entity.timeSinceAbility > creature->attackDuration()) {
                    if (entity.equipment.weaponRight.category && entity.equipment.weaponRight.id == WeaponCrossbow) {
                        if (entity.currentAbility == AbilityChargedShot && entity.charge >= entity.mp) {
                            entity.currentAbility = AbilityShoot;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilityChargedShot)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilityChargedShot;
                        }
                    } else if (entity.equipment.weaponRight.category &&
                               entity.equipment.weaponRight.id == WeaponBoomerang) {
                        if (entity.currentAbility == AbilityChargeBoomerang && entity.charge >= entity.mp) {
                            entity.currentAbility = AbilityThrowBoomerang;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilityChargeBoomerang)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilityChargeBoomerang;
                        }
                    } else if ((entity.equipment.weaponRight.category &&
                                entity.equipment.weaponRight.id == WeaponBow) ||
                               entity.race == RaceSnoutBeetle) {
                        if (entity.currentAbility == AbilitySalvo && entity.charge >= entity.mp) {
                            entity.currentAbility = AbilitySalvoRelease;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilitySalvo)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilitySalvo;
                        }
                    }
                }
            }
        } else if (entity.appearance.appearanceFlags & (1 << AppearanceFlagBiteAttack)) {
            if (entity.timeSinceAbility > creature->attackDuration()) {
                entity.currentAbility = entity.race == RaceTurtle && creature->canUseSkill(AbilityShellSpin)
                                            ? AbilityShellSpin
                                            : AbilityBite;
                entity.timeSinceAbility = 0;
            }
        } else if (entity.appearance.appearanceFlags & (1 << AppearanceFlagHandAttacks)) {
            creature->performAttack();
        } else {
            // The player, 2026-12-06: "He also did this slam attack that felt super fast, there was no build up or
            // indication that he was gonna do a big slam." Alpha lets an armed monster leap into its smash
            // the moment the skill is ready. In a living world it first holds its charge stance (weapon
            // drawn back) this long, so the slam is seen coming.
            constexpr int SmashBraceMs = 850;
            float meleeRange = (entity.appearance.size[0] + enemy.appearance.size[0]) * 3.0f;
            if (distance < meleeRange * meleeRange) {
                if (entity.currentAbility != AbilityCrush && entity.currentAbility != AbilitySwirl &&
                    entity.currentAbility != AbilityBlock && entity.rollTime == 0 && rand() % DodgeRandomDivisor == 0 &&
                    !tactics && !creature->isBoss() && entity.appearance.size[0] < 2.0f &&
                    entity.timeSinceAbility >= creature->attackDuration() &&
                    (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                    plasma::Vector<3, float> direction(enemy.position - entity.position);
                    direction[2] = 0;
                    if (direction.squaredLength() > 0) {
                        direction.normalize();
                        switch (rand() % DodgeDirectionCount) {
                        case DodgeForward:
                            entity.velocity = direction * 20.0f;
                            break;
                        case DodgeBackward:
                            entity.velocity = direction * -20.0f;
                            break;
                        case DodgeSidePositive:
                            entity.velocity = direction.cross(plasma::Vector<3, float>(0, 0, 1)) * 20.0f;
                            break;
                        case DodgeSideNegative:
                            entity.velocity = direction.cross(plasma::Vector<3, float>(0, 0, 1)) * -20.0f;
                            break;
                        }
                        entity.velocity[2] += 5.0f;
                        entity.rollTime = RollDurationMs;
                    }
                } else if (entity.mp < 0.8 && entity.currentAbility != AbilityCrush &&
                           entity.currentAbility != AbilitySwirl && entity.currentAbility != AbilityBlock) {
                    creature->performAttack();
                } else if (entity.rollTime == 0 && entity.timeSinceAbility > creature->attackDuration()) {
                    if (entity.equipment.weaponRight.id == WeaponLongsword) {
                        entity.currentAbility = AbilityPerforate;
                        entity.timeSinceAbility = 0;
                    } else if (entity.equipment.weaponRight.category && !entity.equipment.weaponLeft.category) {
                        if (entity.currentAbility == AbilityCrush && entity.charge >= entity.mp) {
                            if (entity.specialization == SpecializationGuardian) {
                                entity.currentAbility = AbilityGuardianCrushStrike;
                                entity.timeSinceAbility = 0;
                            } else {
                                entity.currentAbility = AbilityCrushStrike;
                                entity.timeSinceAbility = creature->anticipationTime();
                            }
                        } else if (creature->canUseSkill(AbilitySmash) &&
                                   (!tactics || (entity.currentAbility == AbilityCrush && entity.timeSinceAbility >= SmashBraceMs))) {
                            entity.velocity[2] += 20.0f;
                            entity.currentAbility = AbilitySmash;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilityCrush)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilityCrush;
                        }
                    } else if (entity.equipment.weaponLeft.id == WeaponShield) {
                        if (entity.currentAbility == AbilityBlock && entity.charge >= entity.mp) {
                            entity.currentAbility = AbilityBlockStrike;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilityBlock)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilityBlock;
                        }
                    } else if (entity.equipment.weaponLeft.id == WeaponDagger) {
                        entity.currentAbility = AbilityAmbush;
                        entity.timeSinceAbility = 0;
                    } else if (entity.equipment.weaponLeft.id == WeaponFist) {
                        entity.currentAbility = AbilityKick;
                        entity.timeSinceAbility = 0;
                    } else if (entity.equipment.weaponRight.category) {
                        if (entity.currentAbility == AbilitySwirl && entity.charge >= entity.mp) {
                            entity.currentAbility = AbilitySwirlStrike;
                            entity.timeSinceAbility = creature->anticipationTime();
                        } else if (creature->canUseSkill(AbilitySmash) &&
                                   (!tactics || (entity.currentAbility == AbilitySwirl && entity.timeSinceAbility >= SmashBraceMs))) {
                            entity.velocity[2] += 20.0f;
                            entity.currentAbility = AbilitySmash;
                            entity.timeSinceAbility = 0;
                        } else {
                            if (entity.currentAbility != AbilitySwirl)
                                entity.timeSinceAbility = 0;
                            entity.currentAbility = AbilitySwirl;
                        }
                    } else if (creature->canUseSkill(AbilitySmash)) {
                        entity.velocity[2] += 20.0f;
                        entity.currentAbility = AbilitySmash;
                        entity.timeSinceAbility = 0;
                    } else {
                        creature->performSpecialAttack();
                    }
                }
            }
        }
        // 2.2.19: an area attack Alpha chose (a stomp, a smash, a shell spin, a swirl) only where it fits and rarely;
        // otherwise the creature's basic attack (FoeTactics gateArea).
        if (tactics)
            foe::gateArea(*creature, velocityBefore);
        entity.attackRotation = aim;
        return true;
    }

    // Give up after a sustained failed pursuit, then delay target acquisition. 2.2.18: a living world's enemies
    // hold on 45 s (bosses 90 s); losing the fight no longer heals them at once (FoeTelegraph.h tell::mend).
    m_pursuitTime += elapsed;
    if (m_pursuitTime > (tactics ? (foe::bossTier(*creature) ? 90000 : 45000) : 20000)) {
        creature->m_aggro.clear();
        creature->clearPath();
        m_targetDelay = 3000;
        m_pursuitTime = 0;
        return false;
    }
    if (entity.currentAbility == AbilityFireRay || entity.currentAbility == AbilitySupportRay)
        entity.currentAbility = AbilityNone;
    if (!(entity.flags & (1 << CreatureFlagInWater)))
        offset[2] = 0;
    const float groundDistance2 = offset.squaredLength();
    if (groundDistance2 > 0)
        offset.normalize();
    const float acceleration = pursuitAcceleration(groundDistance2, range);
    entity.acceleration = offset * acceleration;
    if (inSight && world->canWalkStraight(creature, entity.position, enemy.position, range) &&
        !(entity.flags & (1 << CreatureFlagMovementBlocked))) {
        creature->clearPath();
        return true;
    }
    creature->m_aggro[target->m_id] *= 0.9f;
    if (creature->m_path.empty() &&
        (enemy.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater) | (1 << CreatureFlagAtWall)))) {
        creature->m_pathGoal = enemy.position;
        creature->m_pathGoal[2] -= Fixed(enemy.appearance.size[2] * 0.5f - 0.1f);
        creature->m_pathStart = entity.position;
        creature->m_pathStart[2] -= Fixed(entity.appearance.size[2] * 0.5f - 0.1f);
        creature->m_pathRadius = crab_strike::large(entity)
            ? crab_strike::approach(entity.appearance.size[0],enemy.appearance.size[0])*.9f
            : entity.appearance.size[0] + enemy.appearance.size[0];
        world->beginPathSearch(creature);
    }
    if (!creature->m_pathNodes.empty() && creature->m_pathStart != creature->m_pathGoal) {
        for (int step = 0; step < PathSearchRoundsPerUpdate; ++step) {
            if ((int)creature->m_path.size() > PathSearchLengthLimit)
                break;
            if (!creature->m_path.empty()) {
                plasma::Vector<3, int> delta = creature->m_path.back() - toBlock(creature->m_pathGoal);
                if (entity.appearance.size[0] * entity.appearance.size[0] >= (float)delta.squaredLength())
                    break;
            }
            world->continuePathSearch(creature);
            world->finishPathSearch(creature);
        }
    }
    return true;
}

// A clone keeps the countdown and distance, but starts fresh runtime state.
Behavior *CombatBehavior::clone()
{
    return new CombatBehavior(*this);
}

}
