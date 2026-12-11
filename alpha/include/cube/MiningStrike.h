#pragma once
// 2.2.8 mining: Alpha's ore and gem deposits (RaceGoldDeposit..RaceIceCrystalDeposit, attackable
// objects that drop nuggets in World::dropLoot) now answer to the tool that strikes them. A pick's
// tier is its rarity (white 1 .. legendary 5); a deposit's hardness rises from soft iron and
// sandstone to diamond. A pick at or above the hardness breaks the deposit in a fixed number of
// strikes (fewer with a better pick and with the smith's Prospect temper); a pick below it, or any
// other weapon on anything harder than iron, only skids off. The rules are applied by the host in
// World::applyHit, so every peer sees the same count of strikes.
#include "cube/Equipment.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/SmithTempers.h"
#include "cube/ServerUpdates.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <iterator>
#include <map>

namespace cube { namespace mining {
inline bool deposit(int race) { return race>=RaceGoldDeposit && race<=RaceIceCrystalDeposit; }
inline int hardness(int race) {
    switch(race) {
    case RaceIronDeposit: case RaceSandstoneDeposit: return 0;
    case RaceSilverDeposit: case RaceGoldDeposit: return 1;
    case RaceEmeraldDeposit: case RaceIceCrystalDeposit: return 2;
    case RaceSapphireDeposit: case RaceRubyDeposit: return 3;
    case RaceDiamondDeposit: return 4;
    default: return 0;
    }
}
inline bool pick(const Item &i) { return i.category==ItemCategoryWeapon && i.id==WeaponIronPickaxe; }
// 0 for no pick in hand; a pick is tier 1 (white) to 5 (legendary).
inline int tier(const Equipment &e) {
    if(pick(e.weaponRight))return 1+(std::min)(int(e.weaponRight.rarity),int(ItemRarityYellow));
    if(pick(e.weaponLeft))return 1+(std::min)(int(e.weaponLeft.rarity),int(ItemRarityYellow));
    return 0;
}
// The pick tier a stone needs: white iron and sandstone, green silver and gold (and the sky's sun
// opal, gold's race), blue emerald and ice crystal, purple sapphire, ruby and diamond.
inline int need(int race) { return (std::min)(hardness(race)+1,4); }
// 2.2.222 (the player: "collect ores with bombs too ... depending on the rarity of the ore, you need
// stronger bombs"): a bomb's strength is its rarity, on the pick's scale (white 1 .. legendary 5).
// A bomb at or above a stone's need blows it out; a weaker one only rings off it.
inline bool bomb(const Item &i) { return i.category==ItemCategoryConsumable && i.id==ConsumableBomb; }
inline int bombTier(const Item &i) { return 1+(std::clamp)(int(i.rarity),0,int(ItemRarityYellow)); }
// The bomb's tooltip line: the hardest ore it takes out.
inline const wchar_t *bombReach(const Item &i) {
    switch(bombTier(i)) {
    case 1: return L"Blasts out iron and sandstone ore";
    case 2: return L"Blasts out ore up to silver and gold";
    case 3: return L"Blasts out ore up to emerald and ice crystal";
    default: return L"Blasts out any ore";
    }
}
// Host: the strength of each lit bomb (race 144) by its creature id, from the item thrown
// (World::update, InteractionUseConsumable) until it bursts. A bomb the host did not light here
// (none in practice) counts as white. Kept to a few dozen; ids count down, so the oldest is last.
inline std::map<long long,unsigned char> &litBombs() { static std::map<long long,unsigned char> lit; return lit; }
inline void lightBomb(long long id,const Item &i) {
    auto &lit=litBombs();
    if(lit.size()>=64)lit.erase(std::prev(lit.end()));
    lit[id]=(unsigned char)bombTier(i);
}
inline int litBombTier(long long id) {
    const auto &lit=litBombs();const auto it=lit.find(id);
    return it==lit.end()?1:int(it->second);
}
inline void spendBomb(long long id) { litBombs().erase(id); }
inline bool bombBreaks(int bombTier,int race) { return bombTier>=need(race); }
// The colour of the chips a strike knocks off (and of the seam in the rock face).
inline void chips(int race,float &r,float &g,float &b) {
    switch(race) {
    case RaceGoldDeposit: r=.96f;g=.78f;b=.30f;break;
    case RaceSilverDeposit: r=.82f;g=.84f;b=.88f;break;
    case RaceSandstoneDeposit: r=.82f;g=.70f;b=.48f;break;
    case RaceEmeraldDeposit: r=.32f;g=.88f;b=.46f;break;
    case RaceSapphireDeposit: r=.30f;g=.48f;b=.96f;break;
    case RaceRubyDeposit: r=.94f;g=.24f;b=.30f;break;
    case RaceDiamondDeposit: r=.86f;g=.97f;b=1.f;break;
    case RaceIceCrystalDeposit: r=.66f;g=.90f;b=.98f;break;
    default: r=.62f;g=.46f;b=.36f;break; // iron: rust-brown rock
    }
}
struct Strike {
    float fraction=0.f;  // of the deposit's full health this strike takes
    bool skid=false;     // the tool is too soft for this stone
    int strikes=0;       // strikes a fresh deposit needs with this tool (0: it will not break)
};
// blast: the strength of the bomb that struck (bombTier), 0 for a blow in hand.
// body: the stone is a deposit standing in the open (a creature with health), not ore in a rock face.
inline Strike strike(const Equipment &e,int race,bool critical,int blast=0,bool body=false) {
    Strike s;
    // 2.2.9: a bomb blows ore out at once; 2.2.222: only a bomb strong enough for the stone.
    if(blast>0) {
        if(bombBreaks(blast,race)){s.fraction=1.f;s.strikes=1;}
        else s.skid=true;
        return s;
    }
    // A pick must reach the stone's need: white iron, green silver and gold, blue emerald and
    // ice crystal, purple sapphire, ruby and diamond (the smith's best; a legendary find is quicker).
    const int t=tier(e),h=hardness(race),need=(std::min)(h+1,4);
    if(body && t<need) {
        // Patch 725 (the player: "Make it so the ore deposit entities (the ones with health) you can still break
        // with regular weapons."): a deposit standing in the open breaks under any weapon, as Alpha's did:
        // eight blows for iron and sandstone and two more for each step of hardness, up to sixteen for
        // diamond. A pick fit for the stone stays the quick way (six strikes or fewer, below); a pick too
        // soft for it works as any other weapon does. Ore in a rock face still needs the pick or a bomb.
        s.strikes=8+2*h;
        s.fraction=1.f/float(s.strikes)+.001f;
        if(critical)s.fraction*=1.5f;
        return s;
    }
    if(t==0) {
        // 2.2.9 (the player: "you can still attack an iron ore with weapons"): only a pick or a bomb
        // takes ore out. Any other weapon rings off the stone and leaves it whole.
        s.skid=true;s.fraction=0.f;return s;
    } else if(t<need) {
        // A pick short of the stone still bites a little: the stone wins, but it can be done.
        s.skid=true;s.fraction=1.f/40.f;s.strikes=40;return s;
    } else {
        // A matched pick takes six strikes, each tier above the stone one fewer, never under two.
        // The smith's Prospect ("ore-biting") temper takes one more strike off per worn grade.
        const int prospect=(std::min)(smithy::MaxGrade,smithy::worn(e,smithy::Prospect));
        // Diamond with a purple pick is the hardest matched work: seven strikes.
        s.strikes=(std::max)(2,6-(t-need)-prospect+(h==4 && t==4?1:0));
    }
    s.fraction=1.f/float(s.strikes)+.001f;
    if(critical)s.fraction*=1.5f;
    return s;
}
// What a strike looks and sounds like: chips in the ore's colour and a pick's ring for a good
// strike (lower and heavier as the deposit cracks through), pale sparks and a clank off stone the
// tool cannot bite. left is the share of health the deposit keeps after this strike.
inline void feedback(ServerUpdates &out,const plasma::Vector<3,Fixed> &at,int race,const Strike &s,float left) {
    float r,g,b;chips(race,r,g,b);
    ServerUpdates::ParticlePacket chip;
    chip.position=at+plasma::Vector<3,Fixed>(Fixed(0),Fixed(0),Fixed(.9f));
    ServerUpdates::SoundPacket ring;
    ring.position=plasma::Vector<3,float>(chip.position);
    if(s.skid) {
        chip.type=ParticleGlow;chip.color={1.f,.93f,.70f,.9f};chip.count=3;chip.size=.07f;chip.spread=.35f;
        chip.acceleration={0,0,1.6f};
        ring.sound=SoundBlock;ring.pitch=1.32f;ring.volume=.55f;
        out.particles.push_back(chip);out.sounds.push_back(ring);
        return;
    }
    const bool cracking=left<=.34f;
    chip.type=ParticleLitCube;chip.color={r,g,b,1.f};chip.count=cracking?11:6;chip.size=cracking?.16f:.12f;
    chip.spread=cracking?.75f:.5f;chip.acceleration={0,0,cracking?2.8f:2.2f};
    out.particles.push_back(chip);
    ring.sound=SoundHit2;ring.pitch=.96f-.22f*(1.f-(std::max)(0.f,left));ring.volume=.7f;
    out.sounds.push_back(ring);
    if(cracking && left>0.f) {
        // The deposit splits: a deeper crack under the ring, and a puff of rock dust.
        ServerUpdates::SoundPacket crack;crack.position=ring.position;crack.sound=SoundSmashHit2;crack.pitch=.62f;crack.volume=.5f;
        out.sounds.push_back(crack);
        ServerUpdates::ParticlePacket dust=chip;dust.type=ParticleLitCube;dust.color={.55f,.52f,.50f,.8f};
        dust.count=5;dust.size=.2f;dust.spread=.9f;dust.acceleration={0,0,.9f};
        out.particles.push_back(dust);
    }
}
}} // namespace cube::mining
