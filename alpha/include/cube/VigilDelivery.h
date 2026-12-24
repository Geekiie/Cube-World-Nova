#pragma once
#include "cube/CreatureIds.h"
#include "cube/Creature.h"
#include "cube/HitPacket.h"
#include "cube/BulletPacket.h"
#include <cstdint>

namespace cube {
class Creature;
namespace vigil::affinity {
// Only the call delivering this contact can supply its originating motion.
// Scope by both participants and restore the previous value on nested hits.
// No changes to the size or layout of any native message.
struct Origin {
    const Creature *source,*target;
    int motion,ability;
    static const Origin *get(const Creature &from,const Creature &to) {
        return current && current->source==&from && current->target==&to?current:nullptr;
    }
    Origin(const Creature *from,const Creature *to,int move,int skill=AbilityNone):
        source(from),target(to),motion(move),ability(skill),previous(current){current=this;}
    ~Origin(){current=previous;}
    Origin(const Origin &)=delete;
    Origin &operator=(const Origin &)=delete;
private:
    inline static thread_local const Origin *current=nullptr;
    const Origin *previous;
};

// Preserve a delayed bracelet's casting hand in the owner's simulation
// copy only. SpellCraft reserves the low 31 bits for shapes and jumps.
// Never set this bit on outgoing bullets, arrows, boomerangs or NPC shots.
constexpr unsigned LeftCast=0x80000000u;
inline bool bracelets(const Creature &c) {
    const auto &e=c.m_entityData;
    const auto &a=e.equipment.weaponRight,&b=e.equipment.weaponLeft;
    return e.hostilityType==HostilityPlayer && (e.classType==ClassMage || e.classType==ClassRunekeeper) &&
           a.category==ItemCategoryWeapon && a.id==WeaponBracelet &&
           b.category==ItemCategoryWeapon && b.id==WeaponBracelet;
}
constexpr bool leftCast(int ability) {
    return ability==AbilityFirebolt || ability==AbilityWaterDrop;
}
constexpr bool rightCast(int ability) {
    return ability==AbilityBraceletFirebolt || ability==AbilityBraceletWaterDrop;
}
inline void markLeft(BulletPacket &shot) {
    shot.unused30=int(unsigned(shot.unused30)|LeftCast);
}
inline bool fromLeft(const BulletPacket &shot) {
    return shot.projectileType==ProjectileMagic && (unsigned(shot.unused30)&LeftCast)!=0;
}
inline int hand(const Creature &c,const BulletPacket *shot,int skill) {
    if(shot && shot->projectileType==ProjectileMagic && bracelets(c))
        return fromLeft(*shot)?AbilityFirebolt:AbilityBraceletFirebolt;
    return skill;
}

// The support-ray lamp is 0 or 1. A positive campaign weapon request
// cannot light a support ray. Reserve its high bit only between the owner
// and the host's incoming queue. Replies always carry the native flag.
// No item, damage, infusion or status is taken from this hint.
constexpr unsigned char handFlag(int id) {
    switch(id) {
    case AbilityLeftSlash:case AbilityRightSlash:case AbilityLeftStab:case AbilityRightStab:
    case AbilityLeftSweep:case AbilityRightSweep:case AbilityLeftDaggerPierce:case AbilityRightDaggerPierce:
    case Ability3:case Ability4:case AbilityShieldAttack:case AbilityBlockJab:case AbilityBlockStrike:
    case AbilityFirebolt:case AbilityBraceletFirebolt:case AbilityWaterDrop:case AbilityBraceletWaterDrop:
    case AbilityShoot:return static_cast<unsigned char>(128+id);
    default:return 0;
    }
}
inline int takeHand(HitPacket &h) {
    const int flag=h.supportRayLight;
    if(flag<128)return AbilityNone;
    h.supportRayLight=0;
    return handFlag(flag-128)==flag?flag-128:AbilityNone;
}
struct CastTrace {
    std::uint64_t until[2]{};
    void launch(const Creature &p,std::uint64_t now) {
        const auto a=p.m_entityData.currentAbility;
        if(bracelets(p) && (leftCast(a) || rightCast(a)))until[leftCast(a)]=now+5000;
    }
    void receive(HitPacket &h,const Creature &p,std::uint64_t now) const {
        const int requested=takeHand(h);
        const auto &e=p.m_entityData;
        if(h.supportRayLight || !(h.damage>0) ||
           (h.hitType!=HitTypeDamage && h.hitType!=HitTypeBlock) ||
           e.equipment.weaponLeft.category!=ItemCategoryWeapon ||
           e.equipment.weaponRight.category!=ItemCategoryWeapon)return;
        int id=e.currentAbility;
        // Melee uses only the last entity update preceding the strike.
        // A delayed cast must match a real paired cast on this connection
        // and remain inside its five-second native projectile lifetime.
        if((leftCast(requested) || rightCast(requested)) && bracelets(p)) {
            const auto expiry=until[leftCast(requested)];
            if(expiry && now<=expiry)id=requested;
        }
        h.supportRayLight=handFlag(id);
    }
};
}
}
