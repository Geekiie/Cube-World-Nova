#pragma once
#define NOVA_JOURNEY_ARENA 1
#include <algorithm>
#include "cube/Item.h"
#include "cube/CreatureIds.h"

namespace cube { namespace journey {
// 2.2.39 (weapon spirits & charge attacks): CometShot (a bow's piercing comet), GreatOrb (a staff's great
// orb) and SpiritArt (an awakened spirit's hidden signature) follow Windup, so old builds ignore them.
enum Art { None, SwordBeam, ThrownSpear, EarthPillar, BladeTornado, HolyHammer,
           AirDash, GliderDive, AirCombo, Grapple, WingSurge, AwakenedWave, FormShift,
           Limit, Forbidden, Link, Fusion, FollowUp, Finisher, Revive, Windup,
           CometShot, GreatOrb, SpiritArt,
           // 2.2.40 co-op concords (CoopConcord.h): two travelers' blows meet on one foe. Old builds drop them.
           ConcordCircle, ConcordSkyfall, ConcordCross, ConcordRiposte };
constexpr int LastArt=ConcordRiposte;
enum Signal { Begin, Release, Cancel };
constexpr int Hook=18, Wing=19;
// Item::flags on a weapon. Kindred (2.2.39, WeaponSpirits.h) marks a weapon that carries a spirit of its
// own; on such a weapon the ProgressMask bits hold its stage (0..4) instead of the old witness count.
constexpr unsigned ProgressMask=0x1c, Kindred=0x20, Form=0x40, Awake=0x80;
// 2.2.39: the charged art follows the weapon in the hand, not the class. Blades cut a beam, a spear
// (pitchfork) or boomerang is hurled, axes and fists split the ground, maces and hammers bring the holy
// slam, paired one-handed blades spin, bows loose a comet and the mage's staves, wands and bangles a great
// orb. A legacy awakened weapon in its unfolded form keeps its wave.
inline Art grounded(int job,int right,int left,bool awakened,bool transformed) {
    if(awakened && transformed) return AwakenedWave;
    const bool pairedBlades=(right==WeaponDagger || right==WeaponSword || right==WeaponAxe) &&
                            (left==WeaponDagger || left==WeaponSword || left==WeaponAxe);
    if(pairedBlades || right==WeaponDagger) return BladeTornado;
    if(right==WeaponMace || right==WeaponGreatmace) return HolyHammer;
    if(right==WeaponAxe || right==WeaponGreataxe || right==WeaponFist) return EarthPillar;
    if(right==WeaponStaff || right==WeaponWand || right==WeaponBracelet) return GreatOrb;
    if(right==WeaponBow || right==WeaponCrossbow) return CometShot;
    if(right==WeaponPitchfork || right==WeaponBoomerang) return ThrownSpear;
    if(right==WeaponSword || right==WeaponLongsword || right==WeaponGreatsword || right==WeaponShield) return SwordBeam;
    // Bare hands or an odd tool: the class's old art.
    if(job==ClassMage || job==ClassRunekeeper) return GreatOrb;
    if(job==ClassRanger) return CometShot;
    if(job==ClassRogue) return BladeTornado;
    return EarthPillar;
}
inline Art equippedArt(int job,const Item &right,const Item &left) {
    const bool weapon=right.category==ItemCategoryWeapon;
    return grounded(job,weapon?int(right.id):-1,left.category==ItemCategoryWeapon?int(left.id):-1,
                    weapon && (right.flags&Awake),weapon && (right.flags&Form));
}
// 2.2.39: the long charge. Released before MinCharge nothing goes off (the weapon only lets the gathered
// light go); from MinCharge to FullCharge the art grows; past SignatureCharge a stage-3 spirit answers with
// its own art; held past MaxHold the charge spills away. An art then runs a short commit (its swing or
// throw) during which a stun or a hard blow breaks it (WollayJourney.cpp commit).
constexpr int MinCharge=700, FullCharge=1600, SignatureCharge=2500, MaxHold=4200, WindupPoseMs=4200;
inline float chargeShare(int held) {
    const float t=float(held-MinCharge)/float(FullCharge-MinCharge);
    return t<0.f?0.f:t>1.f?1.f:t;
}
// What a charged art costs, paid when it commits: a share of the stamina bar (Creature::m_stamina) and of
// the mana bar (EntityData::mp). The weapon arts lean on stamina, the mage's orb on mana.
struct Cost { float stamina=0.f, mana=0.f; };
inline Cost costOf(int art) {
    switch(art) {
    case SwordBeam: return {.45f,0.f};
    case ThrownSpear: return {.40f,0.f};
    case EarthPillar: return {.45f,0.f};
    case BladeTornado: return {.45f,0.f};
    case HolyHammer: return {.50f,0.f};
    case CometShot: return {.35f,.15f};
    case GreatOrb: return {.10f,.40f};
    case AwakenedWave: return {.40f,0.f};
    case SpiritArt: return {.55f,.30f};
    default: return {};
    }
}
inline bool chargedArt(int art) {
    return (art>=SwordBeam && art<=HolyHammer) || art==AwakenedWave || art==CometShot || art==GreatOrb || art==SpiritArt;
}
inline Art aerial(bool shift,int tool,bool glider,int held,bool closeEnemy,int combo) {
    if(shift && tool==Hook) return Grapple;
    if(shift && tool==Wing) return WingSurge;
    if(glider && held>=360) return GliderDive;
    // 2.2.222 (polish, one system per action): the weapon-art key no longer makes a second air combo or a second
    // air dash; the attack button's air string (CombatCombos aerialStep) and the dash key's air dash
    // (CombatMoves) are the ones. AirCombo/AirDash stay in the enum for old peers' cues.
    (void)closeEnemy; (void)combo;
    return None;
}
inline unsigned deepen(unsigned flags,bool finalWitness) {
    if(flags&Awake) return flags;
    const unsigned progress=(flags&ProgressMask)>>2;
    if(progress>=2) return finalWitness ? ((flags&~ProgressMask)|Awake) : flags;
    return (flags&~ProgressMask)|((progress+1)<<2);
}
inline Art together(Art first,Art next,int separationMs,bool sameTarget,bool lowHP,bool airborne) {
    if(!sameTarget || separationMs<0) return None;
    if(separationMs<=280 && lowHP && (first==SwordBeam||first==ThrownSpear||first==HolyHammer) &&
                                      (next==SwordBeam||next==ThrownSpear||next==HolyHammer)) return Finisher;
    if(separationMs<=1300 && first==HolyHammer && (next==AirCombo||next==GliderDive) && airborne) return FollowUp;
    if(separationMs<=850 && ((first==EarthPillar && next==BladeTornado)||(first==BladeTornado && next==EarthPillar))) return Fusion;
    return None;
}
// 2.2.40 (CoopConcord.inl): two charged arts released together on one foe that together() has no name for
// still meet: a spell's light opens a rune circle, a heavy blow throws the foe up for the other to bring
// down, two blades cross. Charged arts only, within ConcordChargeMs of each other.
constexpr int ConcordChargeMs=700;
inline Art chargedConcord(Art first,Art next,int separationMs) {
    if(separationMs<0 || separationMs>ConcordChargeMs || !chargedArt(first) || !chargedArt(next)) return None;
    auto spell=[](Art a){return a==GreatOrb || a==CometShot || a==SpiritArt;};
    auto heavy=[](Art a){return a==HolyHammer || a==EarthPillar;};
    if(spell(first) || spell(next)) return ConcordCircle;
    if(heavy(first) || heavy(next)) return ConcordSkyfall;
    return ConcordCross;
}
inline unsigned fingerprint(const Item &i) {
    unsigned sig=2166136261u;
    for(unsigned value:{unsigned(i.category),unsigned(i.id),unsigned(i.material),unsigned(i.level),unsigned(i.rarity),i.modifier})
        sig=(sig^value)*16777619u;
    return sig;
}
// A short-lived fitting check. Keep the original fingerprint for saved legacy blades.
inline unsigned long long grip(const Item &i) {
    unsigned long long h=fingerprint(i);
    auto fold=[&](unsigned v){h=(h^v)*1099511628211ull;};
    fold(i.flags);fold(unsigned(i.formulaCategory));fold(unsigned(i.spiritCount));
    for(int n=0;n<i.spiritCount && n<Item::SpiritCapacity;++n) {
        const auto &s=i.spirits[n];fold(unsigned(s.level));
        fold(unsigned(static_cast<unsigned char>(s.position[0])) | unsigned(static_cast<unsigned char>(s.position[1]))<<8 |
             unsigned(static_cast<unsigned char>(s.position[2]))<<16 | unsigned(s.material)<<24);
    }
    return h;
}
inline bool nightSpirit(unsigned signature) { return (signature&1u)!=0; }
} }

