#include "cube/WorldDimensions.h"
// CompanionBehavior controls pets following their owners.
#include "cube/CompanionBehavior.h"

#include "cube/Creature.h"
#include "cube/WorldBlocks.h"
#include "cube/LivingCompanions.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include <cmath>

namespace cube {
// A pet walking straight to its owner accelerates by OwnerFollowGain times the horizontal offset
// (at most 30) (anonymous: this file's own).
namespace {
enum {
    OwnerFollowGain = 5
};
}

namespace wollay {
using HeelPoint=plasma::Vector<3,Fixed>;
using HeelVec=plasma::Vector<3,float>;
bool calledPet(Creature &pet) {
    if(pet.m_entityData.hostilityType!=HostilityPet || !pet.m_entityData.ownerId)return false;
    auto *call=pet.findBuff(CalledToHeel);
    return call && call->timeRemaining>0 && call->sourceId==pet.m_entityData.ownerId;
}
static bool heelLanding(World &w,Creature &owner,Creature &pet,HeelPoint &place) {
    const auto &at=owner.m_entityData.position;
    const int feet=int(at[2]-Fixed(owner.m_entityData.appearance.size[2]*.5f));
    const auto size=pet.m_entityData.appearance.size;
    if(owner.m_awaitingField || owner.isGliding())return false;
    const int gap=(std::max)(2,int(std::ceil((size[0]+owner.m_entityData.appearance.size[0])*.5f)));
    const int sides[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
    for(auto &side:sides) {
        const int x=int(at[0])+side[0]*gap,y=int(at[1])+side[1]*gap;
        if(x<0 || y<0)continue;
        auto *field=w.getField(x,y);
        if(!field || !field->m_size)continue;
        for(int z=feet;z>=feet-3;--z) {
            const auto block=w.getBlock(x,y,z,nullptr);
            if(!block.isSolid())continue;
            if(block.blockType()>BlockRock || block.blockType()==BlockLeaves)break;
            if(w.getBlock(x,y,z+1,nullptr).blockType()!=BlockAir)break;
            HeelPoint candidate(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1)+Fixed(size[2]*.5f+.08f));
            if(!w.isBlocked(candidate,size,true) && w.interactionLine(owner.sightPosition(),candidate,12.f)){
                place=candidate;return true;
            }
            break;
        }
    }
    return false;
}
bool callPet(World &w,Creature &owner,ServerUpdates &out) {
    auto *pet=w.creatureByID(owner.m_companionId);
    if(w.m_client || !pet || owner.m_entityData.hostilityType!=HostilityPlayer || owner.m_entityData.hp<=0 ||
       owner.m_entityData.currentAbility==AbilityRidePet || pet->m_entityData.ownerId!=owner.m_id ||
       pet->m_entityData.hostilityType!=HostilityPet || pet->m_entityData.hp<=0 || calledPet(*pet))return false;
    auto &e=pet->m_entityData;
    pet->m_aggro.clear();pet->m_opponentId=0;pet->m_hitCounts.clear();pet->clearPath();e.currentAbility=AbilityNone;
    auto offset=HeelVec(owner.m_entityData.position-e.position);
    bool stranded=offset.squaredLength()>40000.f;
    HeelPoint place;
    if(stranded && heelLanding(w,owner,*pet,place)){
        e.position=place;e.velocity={0,0,0};e.acceleration={0,0,0};stranded=false;
        offset=HeelVec(owner.m_entityData.position-e.position);
    }
    if(offset[0]*offset[0]+offset[1]*offset[1]>.09f)e.rotation[2]=std::atan2(-offset[0],offset[1])*57.29578f;
    BuffPacket cue{};cue.sourceId=cue.buff.sourceId=owner.m_id;cue.targetId=pet->m_id;
    cue.buff.type=CalledToHeel;cue.buff.timeRemaining=HeelMs;cue.buff.strength=stranded?1.f:0.f;
    pet->setBuff(cue.buff);out.buffs.push_back(cue);
    if(offset.squaredLength()<32.f*32.f) {
        ServerUpdates::SoundPacket step;step.position=e.position;step.volume=.18f;
        step.sound=slimeRace(e.race)?SoundStepWater2:SoundStep2;step.pitch=slimeRace(e.race)?1.25f:1.15f;
        out.sounds.push_back(step);
    }
    return true;
}
}

CompanionBehavior::CompanionBehavior()
    : m_ownerId(0)
{}

CompanionBehavior::CompanionBehavior(long long ownerId)
    : m_ownerId(ownerId)
{}

// Follows the owner: runs (fast movement) beyond 8 blocks, stops within 4. A creature of hostility
// type 5 regains a tenth of its hit points per second. Where it can walk straight to the owner it
// does, at up to 30 blocks per second; otherwise a path search runs towards the ground below the
// owner (at most 20 blocks down, then up out of solid blocks). Does not apply while the owner is
// unknown, close, or above no ground.
bool CompanionBehavior::Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates)
{
    Creature *owner = world->creatureByID(m_ownerId);
    if (!owner)
        return false;
    Creature::EntityData &entity = creature->m_entityData;
    if(!world->m_client && wollay::calledPet(*creature)) {
        auto *call=creature->findBuff(wollay::CalledToHeel);
        if(call->strength>0 && plasma::Vector<3,float>(entity.position-owner->m_entityData.position).squaredLength()<16.f)
            call->strength=0;
        if(call->strength>0 && owner->m_entityData.hp>0) {
            if(world->getClock()/500!=(world->getClock()-elapsed)/500) {
                wollay::HeelPoint place;
                if(wollay::heelLanding(*world,*owner,*creature,place)) {
                    entity.position=place;entity.velocity={0,0,0};entity.acceleration={0,0,0};call->strength=0;
                }
            }
            if(call->strength>0)call->timeRemaining=(std::max)(call->timeRemaining,1500);
        }
        const auto to=plasma::Vector<3,float>(owner->m_entityData.position-entity.position);
        if(to.squaredLength()<16.f && to[0]*to[0]+to[1]*to[1]>.09f)
            entity.rotation[2]=std::atan2(-to[0],to[1])*57.29578f;
    }
    entity.binaryToggles.fastMovement = (owner->m_entityData.position - entity.position).squaredLength() > 8 * 8;
    if (entity.hostilityType == HostilityPet) {
        entity.hp += creature->maxHP() * (elapsed * 0.001f * 0.1f);
        if (entity.hp > creature->maxHP())
            entity.hp = creature->maxHP();
    }
    plasma::Vector<3, float> offset(owner->m_entityData.position - entity.position);
    entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    // 2.2.39 (campfire rest): while a traveller sits by a fire (or sleeps on a bedroll beside one), a companion within a few steps
    // settles there too, facing the flames: a pet lies down (FiresideSettled, a pose the host
    // keeps fresh while the rest lasts) and a hired guild companion sits. Standing ends it.
    if (owner->m_entityData.hostilityType == HostilityPlayer) {
        plasma::Vector<3, Fixed> fire;
        const int resting = owner->m_entityData.currentAbility;
        const bool settle = (resting == AbilitySit || resting == AbilitySleep) && owner->m_entityData.hp > 0 &&
                            entity.hp > 0 && offset.squaredLength() < 7.0f * 7.0f &&
                            (resting == AbilitySit ? wollay::companionFire(*world, *owner, fire)
                                                   : wollay::fireWithin(*world, owner->m_entityData.position, 8.0f, &fire)) &&
                            wollay::sharesHearth(*world,*creature,fire,10.f);
        Creature::Buff *pose = creature->findBuff(wollay::FiresideSettled);
        const bool hired = owner->m_paidGuildCompanion == creature->m_id;
        if (settle) {
            creature->clearPath();
            entity.velocity[0] = entity.velocity[1] = 0.0f;
            const float fx = float(fire[0] - entity.position[0]), fy = float(fire[1] - entity.position[1]);
            if (fx * fx + fy * fy > 0.25f)
                entity.rotation[2] = std::atan2(-fx, fy) * 57.29578f;
            if (hired) {
                if (entity.currentAbility == AbilityNone) {
                    entity.currentAbility = AbilitySit;
                    entity.timeSinceAbility = 0;
                }
            } else if (entity.hostilityType == HostilityPet && (!pose || pose->timeRemaining < wollay::SettledMs - 1000)) {
                BuffPacket cue{};
                cue.sourceId = owner->m_id;
                cue.targetId = creature->m_id;
                cue.buff.sourceId = owner->m_id;
                cue.buff.type = wollay::FiresideSettled;
                cue.buff.timeRemaining = wollay::SettledMs;
                // Alpha's buff list appends unknown types: keep one pose and refresh it in place.
                if (pose)
                    pose->timeRemaining = wollay::SettledMs;
                else
                    creature->setBuff(cue.buff);
                if (updates)
                    updates->buffs.push_back(cue);
            }
            return true;
        }
        if (hired && entity.currentAbility == AbilitySit)
            entity.currentAbility = AbilityNone;
        if (pose && pose->timeRemaining > 0) {
            BuffPacket cue{};
            cue.sourceId = cue.buff.sourceId = owner->m_id;
            cue.targetId = creature->m_id;
            cue.buff.type = wollay::FiresideSettled;
            cue.buff.timeRemaining = 0;
            pose->timeRemaining = 0;
            if (updates)
                updates->buffs.push_back(cue);
        }
    }
    if (offset.squaredLength() < 4.0f * 4.0f)
        return false;
    if (world->canWalkStraight(creature, entity.position, owner->m_entityData.position,
                               entity.appearance.size[0] + owner->m_entityData.appearance.size[0])) {
        creature->clearPath();
        plasma::Vector<3, float> direction = plasma::Vector<3, float>(offset[0], offset[1], 0.0f) * OwnerFollowGain;
        if (direction.squaredLength() > 30.0f * 30.0f) {
            direction.normalize();
            direction *= 30.0f;
        }
        entity.acceleration = direction;
        return true;
    }
    plasma::Vector<3, Fixed> point = owner->m_entityData.position;
    int count = 0;
    while (!world->getBlock(point[0], point[1], point[2], 0).isSolid()) {
        point[2] = point[2] - 1;
        if (++count > 20)
            return false;
    }
    count = 0;
    do {
        if (!world->getBlock(point[0], point[1], point[2], 0).isSolid())
            break;
        point[2] = point[2] + 1;
    } while (++count <= 20);
    if (count > 20)
        return false;
    plasma::Vector<3, float> halfHeight(0.0f, 0.0f, entity.appearance.size[2] * 0.5f);
    plasma::Vector<3, float> remaining(entity.position - plasma::Vector<3, Fixed>(halfHeight) - point);
    if (remaining.squaredLength() < 4.0f * 4.0f) {
        creature->clearPath();
        entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        return false;
    }
    if (creature->m_path.size() == 0) {
        creature->clearPath();
        plasma::Vector<3, float> lift(0.0f, 0.0f, 0.1f - entity.appearance.size[2] * 0.5f);
        creature->m_pathStart = entity.position + plasma::Vector<3, Fixed>(lift);
        creature->m_pathGoal = point;
        if (!world->zone((int)creature->m_pathGoal[0] / BlocksPerZone, (int)creature->m_pathGoal[1] / BlocksPerZone))
            return false;
        world->beginPathSearch(creature);
        creature->m_pathRadius = PathGoalRadius;
        world->continuePathSearch(creature);
        world->finishPathSearch(creature);
        entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    if (creature->m_pathNodes.size() != 0) {
        for (int step = 0; step < PathSearchRoundsPerUpdate; step++) {
            if (creature->m_path.size() > PathSearchLengthLimit)
                break;
            if (creature->m_path.size() != 0) {
                plasma::Vector<3, int> blockOffset = creature->m_path.back() - toBlock(creature->m_pathGoal);
                if (creature->m_pathRadius * creature->m_pathRadius > (float)blockOffset.squaredLength())
                    break;
            }
            world->continuePathSearch(creature);
            world->finishPathSearch(creature);
        }
    }
    return true;
}

Behavior *CompanionBehavior::clone()
{
    return new CompanionBehavior(*this);
}

}
