#pragma once
#include "cube/BulletPacket.h"
#include "cube/Creature.h"
#include "cube/ItemIds.h"
#include "cube/SpriteManager.h"
#include "cube/WollayJourney.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace boomerang {
// Only the host resolves contact. Peers use the same model, trajectory and flight number.
constexpr int Requested=0x42525251, Flight=0x42524e47, Legacy=0x42524c47, Caught=0x42524348;
constexpr int TurnMs=800;
inline bool equipped(const Creature &owner) {
    const Item &weapon=owner.m_entityData.equipment.weaponRight;
    return weapon.category==ItemCategoryWeapon && weapon.id==WeaponBoomerang;
}
inline int nextFlight(int previous) {
    return previous>=0x7fffffff || previous<=0 ? 1 : previous+1;
}
inline void launch(BulletPacket &shot,Creature &owner,int number) {
    const auto &weapon=owner.m_entityData.equipment.weaponRight;
    owner.m_boomerangFlight=number;
    shot.ownerId=owner.m_id;
    shot.position=owner.m_entityData.position;
    shot.projectileType=ProjectileBoomerang;
    shot.unused30=Flight;
    shot.unused34=number;
    shot.unused38=weaponSpriteIndex(weapon.id,weapon.modifier,weapon.rarity,weapon.material);
    shot.currentTime=0;
}
inline journey::Cue receipt(long long owner,int number,int worldSeed) {
    journey::Cue notice;
    notice.actor=owner;notice.art=Caught;notice.time=number;notice.worldSeed=worldSeed;
    return notice;
}
inline bool same(const BulletPacket &p,long long owner,int number) {
    return p.projectileType==ProjectileBoomerang && p.ownerId==owner && p.unused34==number;
}
// The returning blade advances toward the owner's current hand. It is caught only inside
// hand reach or when this step traverses the remaining distance. No elapsed-time unlock.
inline bool recall(BulletPacket &shot,const plasma::Vector<3,Fixed> &hand,float seconds) {
    const plasma::Vector<3,float> remaining(hand-shot.position);
    const float distance=remaining.length();
    const float reach=.42f;
    const float speed=(std::max)(48.f,distance*3.f);
    if(distance<=reach+seconds*speed) {
        shot.position=hand;
        return true;
    }
    shot.velocity=remaining*(speed/distance);
    return false;
}
}}
