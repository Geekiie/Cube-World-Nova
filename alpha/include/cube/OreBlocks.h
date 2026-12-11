#pragma once
// 2.2.9 ore blocks (the player on 2.2.8: "Ores must not be entities with health bars; they should be
// actual blocks in walls and floor that stand out, destroyed with bombs or the pickaxe").
// In the town lands (revision-7 worlds, Zone::m_cavernLandscape) a vein is no longer a deposit
// creature at the foot of a seam: the seam's core is ore itself, voxels of a fixed palette in the
// face and the floor (CavernLandscapeRender.inl veinSeam). An ore voxel is an ordinary rock block
// (BlockRock, the interior flag the cavern stone carries, and the destructible flag so a bomb
// blows it out) whose colour is exactly one of the palette's 27 entries; nothing else in the game
// paints those colours with that type, so the block itself says what it holds, on every peer.
// Mining (strikes, yield, glints) is OreMining.h.
#include "cube/Block.h"
#include "cube/RaceIds.h"

namespace cube { namespace ore_blocks {
// 2.2.40: SunOpal, the seams of the sky islands' upper reaches only (WollayHeights SkyReaches.inl).
enum Kind { Iron, Silver, Gold, Sandstone, Emerald, Sapphire, Ruby, Diamond, IceCrystal, SunOpal, KindCount };
// Three shades of each: the body, a lighter grain, and a bright glint.
constexpr unsigned char palette[KindCount][3][3] = {
    {{139, 93, 69}, {163, 113, 85}, {219, 199, 181}},   // iron: rust brown, pale metal glint
    {{177, 183, 193}, {201, 207, 215}, {241, 245, 251}},// silver
    {{205, 161, 53}, {227, 187, 73}, {255, 233, 141}},  // gold
    {{197, 165, 113}, {215, 185, 131}, {237, 215, 171}},// sandstone
    {{41, 171, 87}, {63, 201, 111}, {151, 253, 191}},   // emerald
    {{45, 85, 201}, {65, 111, 231}, {151, 191, 253}},   // sapphire
    {{191, 31, 49}, {221, 53, 71}, {253, 151, 161}},    // ruby
    {{171, 227, 241}, {201, 241, 251}, {249, 253, 253}},// diamond
    {{131, 201, 231}, {157, 219, 241}, {221, 247, 253}},// ice crystal
    {{229, 151, 99}, {241, 181, 127}, {255, 227, 173}}, // sun opal: sunset peach, a pale warm fire
};
constexpr unsigned char OreType = BlockRock | (1 << BlockFlagDestructible) | (1 << BlockFlagInterior);
inline Block block(int kind, int shade)
{
    const auto &c = palette[kind][shade];
    return Block(plasma::Vector<3, unsigned char>(c[0], c[1], c[2]), OreType);
}
// The ore a block holds, or -1.
inline int kind(const Block &b)
{
    if ((b.type & ~(1 << BlockFlagUnderwater)) != OreType) return -1;
    for (int k = 0; k < KindCount; ++k)
        for (int s = 0; s < 3; ++s)
            if (b.color[0] == palette[k][s][0] && b.color[1] == palette[k][s][1] && b.color[2] == palette[k][s][2])
                return k;
    return -1;
}
inline bool glint(const Block &b) { const int k = kind(b); return k >= 0 && b.color[0] == palette[k][2][0] && b.color[2] == palette[k][2][2]; }
// Alpha's deposit race of an ore (its hardness, chips and nuggets follow the race).
inline int race(int kind)
{
    constexpr int races[KindCount] = {RaceIronDeposit, RaceSilverDeposit, RaceGoldDeposit, RaceSandstoneDeposit,
                                      RaceEmeraldDeposit, RaceSapphireDeposit, RaceRubyDeposit, RaceDiamondDeposit,
                                      RaceIceCrystalDeposit, RaceGoldDeposit /* sun opal: gold's hardness and warm chips */};
    return races[kind < 0 || kind >= KindCount ? 0 : kind];
}
inline int ofRace(int race)
{
    for (int k = 0; k < KindCount; ++k)
        if (ore_blocks::race(k) == race) return k;
    return Iron;
}
}} // namespace cube::ore_blocks
