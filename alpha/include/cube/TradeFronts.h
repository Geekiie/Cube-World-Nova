#pragma once
// Revision 7 (organic towns): each counter's building reads as its trade from the street.
// These are voxel rules in the house's own frame (x along the front, y toward the street,
// front wall at y==halfV), applied after the frontage and storey rules, plus a signboard
// painted on the wall above the door with the trade's emblem. The outdoor fittings (anvil
// and rack, stalls, crates, herb beds, cloth bolts, tables) are laid by the builder.
#include "cube/TownFrontage.h"
#include "cube/SettlementTier.h"

namespace cube::wollay::trade {
using M=WardMaterial;

// The wall board's emblem: three rows (top first) of five cells.
// . board, D dark frame, R red glass, G leaf, A amber, L leather, W wood, Y hay, S stone,
// B brass, E log end, b blue glass, 1 2 3 dyed cloth, C cream.
// 2.2.8: the trading bakery and stable lots (StreetParcels.h homeTradeLot) carry a board too.
constexpr int BakeryBoard=40, StableBoard=41;
// Inside every revision-7 counter (and trading bakery or stable) the counter stands across the
// back half of the room and the keeper works behind it (house frame, front +y):
// customers come in through the door and trade over the board.
inline int counterRow(const WardHouse &h) { return -(h.halfV/4); }
inline int keeperRow(const WardHouse &h) { return counterRow(h)-1; }
// 2.2.9: trades whose keeper sits on a stool behind the counter (the rest stand at their work).
inline bool seated(int shop) {
    using namespace settlement;
    return shop==Grocer || shop==Herbalist || shop==Apothecary || shop==Tailor || shop==Jeweller || shop==Identifier;
}
inline const char *const *emblem(int shop) {
    using namespace settlement;
    static const char *const potion[]={"..A..",".RRR.",".RRR."};
    static const char *const leaf[]={"..GG.",".GGG.",".W..."};
    static const char *const sack[]={"..W..",".LLL.",".LLL."};
    static const char *const sheaf[]={"Y.Y.Y",".YYY.","..Y.."};
    static const char *const bolt[]={"11111","22222","33333"};
    static const char *const sword[]={"..S..",".BSB.","..W.."};
    static const char *const shield[]={".SSS.",".SRS.","..S.."};
    static const char *const logs[]={".E.E.","E.E.E",".E.E."};
    static const char *const gem[]={"..b..",".bbb.","..b.."};
    static const char *const mug[]={".CC..",".WWW.",".WW.."};
    static const char *const loaf[]={".LLL.","LCCCL",".LLL."};
    static const char *const wheel[]={".BBB.","B.B.B",".BBB."};
    // 2.2.17: the identifier's lens on its brass ring, the handle down to the right.
    static const char *const lens[]={".BB..","BbbB.",".BB.W"};
    switch(shop) {
    case BakeryBoard: return loaf;
    case StableBoard: return wheel;   // patch 725: the wagon office
    case Apothecary: return potion;
    case Herbalist: return leaf;
    case Grocer: return sack;
    case FarmStall: return sheaf;
    case Tailor: return bolt;
    case Weaponsmith: return sword;
    case Armourer: return shield;
    case Materials: return logs;
    case Jeweller: return gem;
    case Innhouse: return mug;
    case Identifier: return lens;
    default: return nullptr;
    }
}
inline M emblemCell(char c) {
    switch(c) {
    case 'D': return M::DarkWood; case 'R': return M::GlassRed; case 'G': return M::Herb;
    case 'A': return M::GlassAmber; case 'L': return M::Leather; case 'W': return M::Wood;
    case 'Y': return M::Hay; case 'S': return M::Limestone; case 'B': return M::Brass;
    case 'E': return M::LogEnd; case 'b': return M::GlassBlue; case '1': return M::Cloth1;
    case '2': return M::Cloth2; case '3': return M::Cloth3; case 'C': return M::CanvasLight;
    default: return M::Board;
    }
}
// The board's top row: the upper wall of a two-storey shop, else just under a tall eave.
inline int boardTop(const WardHouse &h) { return h.lowEaves ? h.lowEaves+3 : h.eaves-1; }
inline bool smithy(int shop) { return shop==settlement::Weaponsmith || shop==settlement::Armourer; }
inline bool tower(const WardHouse &h,int x,int y) {
    const int cx=h.halfU-2,cy=h.halfV-2,dx=x-cx,dy=y-cy;
    return dx*dx+dy*dy<=7;
}

inline M voxel(const WardHouse &h,WardPoint at,int z,M m) {
    using namespace settlement;
    const int sign=h.shop>=0?h.shop:h.board;
    if(sign<0 || z<0) return m;
    const int x=at.u-h.u,y=(at.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV,e=h.eaves,low=h.lowEaves?h.lowEaves:h.eaves;
    if(ax>w+1 || ay>d+1) return m;
    // The emblem board over the door (also seen past the stall awnings). 2.2.8: the farm stall
    // hangs its sheaf from the barn eave too, so no counter is left without a sign.
    // 2.2.9: the flush pixel emblem read as random coloured squares on the facade (the player's
    // screenshot); the lettered board on its projecting bracket (OrganicFrontage.inl hangSign)
    // names the trade instead, so the emblem is no longer painted (kept for reference).
    constexpr bool paintEmblem=false;
    if(paintEmblem && y==d+1 && ax<=3) {
        const int top=boardTop(h),row=top-z;
        if(row>=0 && row<=2) {
            if(ax==3) return M::DarkWood;
            const auto *rows=emblem(sign);
            if(rows) return emblemCell(rows[row][x+2]);
        }
        if(z==top+1 && ax<=3) return M::DarkWood;
    }
    // 2.2.8: the buildings themselves (forge bay and stack, tower, thatch, barn, cloth, stone,
    // portico) are the trade's architectural family in TradeShells.h, laid before this; only
    // the interior dressing stays here.
    switch(h.shop) {
    case Herbalist:
        // 2.2.8: bundles hang from the beams inside, over the back of the room.
        if(m==M::Air && ax<w-1 && y>-d+1 && y<keeperRow(h)-1 && z==low-2 && ((y%3)+3)%3==0 && ((x+64)&1)==0) return (x&1) ? M::HerbDry : M::Herb;
        return m;
    case Grocer:
        // Goods stacked behind the open counter. 2.2.16: from x 4, clear of the door's right leaf.
        if(y==d-1 && x>=4 && x<=w-2 && z>=1 && z<=2) return (x&1) ? M::Leather : M::Hay;
        return m;
    default: return m;
    }
}
}
