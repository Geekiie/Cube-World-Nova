#pragma once
// 2.2.9 mining of ore blocks (OreBlocks.h), revision-7 worlds.
//
// A strike: the striking player's own process finds the ore voxel its swing meets (swing(),
// called from the melee strike in World::update, only when the swing struck no creature). The
// host resolves it at once; a guest sends it to the host as a HitPacket aimed at Target (no
// creature has that id) holding the voxel's position. The host takes such packets out of the
// hit lists before anything else reads them (take()), checks the striker is a player within
// reach of the voxel and that the voxel still holds ore, and applies Alpha's 2.2.8 pick tiers
// (MiningStrike.h) to it: a matched pick breaks an ore voxel in three strikes, each tier above
// the stone one fewer, a pick short of the stone in about twenty, any other weapon not at all
// (it only rings off the stone). The voxel's wear is kept on the host for twenty seconds.
//
// A broken voxel is an ordinary block edit (setBlock + a BlockPacket), so it reaches every
// peer, is recorded with the zone's block changes (regrown, like Alpha's own deposits, when
// the zone forgets edits after SavedZoneDays) and is laid in again when a town's floors are
// carved anew (depth residency). Its yield rests by the miner using the normal reserved pickup.
// A bomb blows ore out
// like any destructible block; its ore is left as pickups resting on the crater's floor.
// 2.2.222: only ore the bomb is strong enough for (MiningStrike.h bombTier, on the pick's scale);
// harder ore stays in the rock with a clink of pale sparks (blastHeld).
#include "cube/OreBlocks.h"
#include "cube/MineralBook.h"
#include "cube/OreGlints.h"
#include "cube/Field.h"
#include "cube/MiningStrike.h"
#include "cube/HitPacket.h"
#include "cube/Creature.h"
#include "cube/SkillTreeFx.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Zone.h"
#include <climits>
#include <cmath>
#include <set>
#include <vector>

namespace cube { namespace ore_mining {
constexpr long long Target = LLONG_MIN + 0x4f5245;
constexpr int WearPacket=0x4f5245;

// Guests mirror the host's confirmed wear. No prediction from button presses.
inline void mirror(World &w,const ServerUpdates::ParticlePacket &p) {
    if(!w.m_client || p.count!=1 || !(p.size>0.f && p.size<1.f))return;
    const int x=toBlock(p.position[0]),y=toBlock(p.position[1]),z=toBlock(p.position[2]);
    auto *zone=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    if(!zone || !zone->m_fields)return;
    const int kind=ore_blocks::kind(w.getBlock(x,y,z,zone));
    if(kind<0)return;
    auto &wear=zone->m_oreWear;
    const unsigned now=unsigned(w.getClock());
    wear.erase(std::remove_if(wear.begin(),wear.end(),[&](const auto &e){
        return (e.x==x && e.y==y && e.z==z) || now-e.when>20000u;
    }),wear.end());
    if(wear.size()>=256)wear.erase(wear.begin());
    wear.push_back({x,y,z,kind,p.size,now});
}
inline bool active(const World &w) { return w.m_livingGeography && w.m_marketTerritories >= 7; }
inline unsigned keyOf(int x, int y, int z)
{
    unsigned h = unsigned(x) * 0x8da6b343u ^ unsigned(y) * 0xd8163841u ^ unsigned(z) * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
    return h;
}
// Alpha's piece of each ore (World::dropLoot's deposit table).
inline Item piece(int kind)
{
    Item item;
    item.category = ItemCategoryMaterial;
    item.id = MaterialItemNugget;
    item.level = 1;
    switch (kind) {
    case ore_blocks::Silver: item.material = ItemMaterialSilver; break;
    case ore_blocks::Gold: item.material = ItemMaterialGold; break;
    case ore_blocks::Sandstone: item.material = ItemMaterialSandstone; break;
    case ore_blocks::Emerald: item.material = ItemMaterialEmerald; item.rarity = ItemRarityGreen; break;
    case ore_blocks::Sapphire: item.material = ItemMaterialSapphire; item.rarity = ItemRarityBlue; break;
    case ore_blocks::Ruby: item.material = ItemMaterialRuby; item.rarity = ItemRarityPurple; break;
    case ore_blocks::Diamond: item.material = ItemMaterialDiamond; item.rarity = ItemRarityYellow; break;
    case ore_blocks::IceCrystal: item.id = MaterialItemCrystal; item.material = ItemMaterialIce; break;
    case ore_blocks::SunOpal: item.id = 88; item.material = 0; break; // the sky islands' Sun opal (WollayGoods.h)
    default: item.material = ItemMaterialIron; break;
    }
    return item;
}
// Pieces one voxel gives: metal three times in five, gems and ice two in five (a vein of about
// ten voxels gives four to six pieces, a deposit gave one to three), plus the smith's Prospect
// temper as for deposits. Decided by the voxel's position, so no rand() is drawn.
inline int pieces(int kind, int x, int y, int z, const Creature *miner)
{
    const unsigned h = keyOf(x, y, z);
    const bool metal = kind <= ore_blocks::Sandstone;
    int n = int(h % 100u) < (metal ? 60 : 40) ? 1 : 0;
    if (miner) n += smithy::prospectExtra(miner->m_entityData.equipment, (unsigned long long)h * 0x9e3779b97f4a7c15ull);
    // 2.2.18: Prospector, Rich Veins, Motherlode (SkillTreeFx.h): one more piece now and then, also decided by
    // the voxel's position (no rand() is drawn).
    if (miner && float((h >> 9) % 1000u) < 1000.f * std::clamp(skill_tree::fx(*miner, skill_tree::FxOreYield), 0.f, .9f)) ++n;
    return n;
}
// The open block beside a voxel (to take its air, and its light, when the voxel goes).
inline Block openBeside(World &w, int x, int y, int z)
{
    static const int d[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const auto &o : d) {
        const Block &b = w.getBlock(x + o[0], y + o[1], z + o[2], nullptr);
        if (b.blockType() == BlockAir) return b;
    }
    return Block(plasma::Vector<3, unsigned char>(0, 0, 0), BlockAir | (1 << BlockFlagInterior));
}
inline bool exposed(World &w, int x, int y, int z)
{
    static const int d[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const auto &o : d)
        if (!w.getBlock(x + o[0], y + o[1], z + o[2], nullptr).isSolid()) return true;
    return false;
}
// Touch an open face from the miner's own side. Aim slightly outside so the ray
// stops before the ore surface while intervening terrain and furniture still count.
inline bool reachableFace(World &w,Creature &miner,int x,int y,int z) {
    using Point=plasma::Vector<3,Fixed>;
    const Point eye=miner.sightPosition(),centre(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+.5f);
    const plasma::Vector<3,float> offset(eye-centre);
    for(int axis=0;axis<3;++axis) {
        if(std::abs(offset[axis])<.5f)continue;
        const int sign=offset[axis]>0.f?1:-1;
        int cell[3]={x,y,z};cell[axis]+=sign;
        if(w.getBlock(cell[0],cell[1],cell[2],nullptr).isSolid())continue;
        Point face=centre;
        for(int i=0;i<3;++i)face[i]+=Fixed(i==axis?.52f*sign:(std::clamp)(offset[i],-.42f,.42f));
        if(w.interactionLine(eye,face,7.f))return true;
    }
    return false;
}
// Journal the emptied seam and its loose pieces before showing the break.
inline bool breakOut(World &w, int x, int y, int z, int kind, Creature &miner, ServerUpdates &out)
{
    Block open = openBeside(w, x, y, z);
    open.type |= (1 << BlockFlagInterior);   // stays dry below sea level, as the cavern air does
    Zone *seam=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    if(!seam || ore_blocks::kind(w.getBlock(x,y,z,seam))!=kind || kind<0 || kind>=ore_blocks::KindCount)return false;
    ServerUpdates::BlockPacket change;
    change.position = plasma::Vector<3, int>(x, y, z);
    change.day = w.m_day;
    change.block = open;
    const size_t history=seam->m_blockChanges.size();
    std::map<Zone*,std::pair<size_t,bool>> prior;
    prior.emplace(seam,std::make_pair(seam->m_items.size(),seam->m_modified));
    std::set<Zone*> drops;
    const int count=pieces(kind,x,y,z,&miner);
    const auto feet=miner.m_entityData.position-plasma::Vector<3,Fixed>(0,0,Fixed(miner.m_entityData.appearance.size[2]*.5f));
    auto rollback=[&] {
        seam->m_blockChanges.resize(history);seam->m_blockIndex={};
        for(const auto &entry:prior){entry.first->m_items.resize(entry.second.first);entry.first->m_modified=entry.second.second;}
    };
    bool saved=false,fresh=false;mineral_book::Book book;
    try {
        saved=w.m_database.writeAtomically([&] {
            seam->recordBlock(change);
            for(int i=0;i<count;++i) {
                std::set<Zone*> placed;
                w.dropReservedItem(piece(kind),feet,0.f,1.f,&placed,&miner,false);
                if(placed.empty())return false;
                auto *z=*placed.begin();prior.emplace(z,std::make_pair(z->m_items.size()-1,z->m_modified));drops.insert(z);
            }
            for(const auto &entry:prior){entry.first->m_modified=true;if(!w.saveZone(entry.first))return false;}
            return mineral_book::record(w.m_database,miner,kind,{x,y,z,w.m_day},book,fresh);
        });
    } catch(...){rollback();throw;}
    if(!saved){rollback();return false;}
    w.setBlock(x,y,z,open,seam);
    if(fresh)out.scarPassages.push_back(mineral_book::page(w,miner,book,kind));
    for(auto *z:drops)out.items.emplace_back(*z);
    out.blocks.push_back(change);
    const auto &c = ore_blocks::palette[kind][0];
    ServerUpdates::ParticlePacket debris;
    debris.position = plasma::Vector<3, Fixed>(Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(z) + Fixed(.5f));
    debris.size = .35f;
    debris.color = plasma::Vector<4, float>(c[0] / 255.f, c[1] / 255.f, c[2] / 255.f, 1.f);
    debris.acceleration = plasma::Vector<3, float>(0.f, 0.f, 6.f);
    debris.count = 9;
    debris.spread = .6f;
    out.particles.push_back(debris);
    ServerUpdates::SoundPacket crack;
    crack.position = plasma::Vector<3, float>(debris.position);
    crack.sound = SoundDestroy2;
    crack.pitch = 1.15f;
    crack.volume = .7f;
    out.sounds.push_back(crack);
    if (!w.m_localPlayer) w.computeLight(x - 8, y - 8, x + 8, y + 8, 8, nullptr);
    return true;
}
// Host: the wear on struck ore voxels, forgotten twenty seconds after the last strike.

inline void strike(World &w, const HitPacket &hit, ServerUpdates &out)
{
    if (w.m_client || !active(w)) return;
    Creature *miner = w.creatureByID(hit.attackerId);
    if (!miner || miner->m_entityData.hostilityType != HostilityPlayer || miner->m_entityData.hp <= 0.f) return;
    const int x = toBlock(hit.position[0]), y = toBlock(hit.position[1]), z = toBlock(hit.position[2]);
    const int kind = ore_blocks::kind(w.getBlock(x, y, z, nullptr));
    if (kind < 0) return;
    const auto &p = miner->m_entityData.position;
    const float dx = float(p[0]) - (x + .5f), dy = float(p[1]) - (y + .5f), dz = float(p[2]) - (z + .5f);
    if (dx * dx + dy * dy + dz * dz > 7.f * 7.f || !reachableFace(w,*miner,x,y,z)) return;
    auto *zone=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    if(!zone)return;
    const int race = ore_blocks::race(kind);
    const auto s = mining::strike(miner->m_entityData.equipment, race, hit.critical != 0);
    // A deposit's strikes, halved for one voxel of the vein: three with the matched pick.
    float bite = s.skid ? s.fraction * 2.f : (std::min)(1.f, 2.f / float((std::max)(1, s.strikes)) + .001f);
    if (!s.skid && hit.critical) bite *= 1.5f;
    if (!s.skid) bite *= 1.f + (std::max)(0.f, skill_tree::fx(*miner, skill_tree::FxMineSpeed)); // 2.2.18: Pickwork
    if(bite<=0.f) {
        mining::feedback(out,plasma::Vector<3,Fixed>(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)-.4f),race,s,1.f);
        return;
    }
    auto &held=zone->m_oreWear;const unsigned now=unsigned(w.getClock());
    held.erase(std::remove_if(held.begin(),held.end(),[&](const Zone::OreWear &e) {
        return now-e.when>20000u || (e.x==x && e.y==y && e.z==z && e.kind!=kind);
    }),held.end());
    auto it = std::find_if(held.begin(), held.end(), [&](const Zone::OreWear &e) { return e.x == x && e.y == y && e.z == z; });
    if (it == held.end()) {
        if (held.size() >= 256) held.erase(held.begin());
        held.push_back({x, y, z, kind, 0.f, now});
        it = held.end() - 1;
    }
    it->done += bite;
    it->when = now;
    const float left = (std::max)(0.f, 1.f - it->done);
    mining::feedback(out, plasma::Vector<3, Fixed>(Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(z) - Fixed(.4f)),
                     race, s, left);
    skill_tree::practice(*miner, skill_tree::PracticeCraft, skill_tree::pace::Strike); // 2.2.19: mining is Crafting & Gathering practice (2.2.20: pace)
    if(left>0.f) {
        ServerUpdates::ParticlePacket wear;
        wear.position=hit.position;wear.type=WearPacket;wear.size=it->done;wear.count=1;
        wear.spread=0.f;wear.acceleration={0.f,0.f,0.f};wear.color={1.f,1.f,1.f,1.f};
        out.particles.push_back(wear);
        return;
    }
    if(!breakOut(w,x,y,z,kind,*miner,out)) {it->done=.99f;return;}
    held.erase(it);
    skill_tree::practice(*miner, skill_tree::PracticeCraft, skill_tree::pace::Ore);
}
// Host: ore strikes among a list of hits are resolved and taken out of it.
inline void take(World &w, std::list<HitPacket> &hits, ServerUpdates &out)
{
    if (w.m_client) return;
    for (auto it = hits.begin(); it != hits.end();) {
        if (it->targetId != Target) { ++it; continue; }
        const HitPacket hit = *it;
        it = hits.erase(it);
        strike(w, hit, out);
    }
}
// The striker's own process: the exposed ore voxel the swing meets, nearest the strike's centre.
inline bool meets(World &w, Creature &c, const plasma::Vector<3, Fixed> &center, float reach, int at[3])
{
    const float r = (std::max)(1.6f, reach) + .6f;
    const float cx = float(center[0]), cy = float(center[1]);
    const auto &body = c.m_entityData;
    const float mid = float(body.position[2]);
    const float half = body.appearance.size[2] * .5f;
    const int z0 = int(std::floor(mid - half - 1.f)), z1 = int(std::floor(mid + half + 1.5f));
    float best = 1e9f;
    for (int y = int(std::floor(cy - r)); y <= int(std::floor(cy + r)); ++y)
        for (int x = int(std::floor(cx - r)); x <= int(std::floor(cx + r)); ++x) {
            const float ex = x + .5f - cx, ey = y + .5f - cy;
            if (ex * ex + ey * ey > r * r) continue;
            for (int z = z0; z <= z1; ++z) {
                if (ore_blocks::kind(w.getBlock(x, y, z, nullptr)) < 0 || !exposed(w, x, y, z)) continue;
                const float ez = z + .5f - mid;
                const float d = ex * ex + ey * ey + ez * ez * .5f;
                if (d < best && reachableFace(w,c,x,y,z)) { best = d; at[0] = x; at[1] = y; at[2] = z; }
            }
        }
    return best < 1e8f;
}
// The striker's own process, once per swing that struck no creature.
inline void swing(World &w, Creature &c, const plasma::Vector<3, Fixed> &center, float reach, ServerUpdates &out)
{
    if (!active(w) || c.m_struckCreatures.count(Target)) return;
    int at[3];
    if (!meets(w, c, center, reach, at)) return;
    c.m_struckCreatures.insert(Target);
    HitPacket hit;
    hit.attackerId = c.m_id;
    hit.targetId = Target;
    hit.damage = 1.f;
    hit.critical = c.m_criticalStrike;
    hit.hitType = HitTypeDamage;
    hit.position = plasma::Vector<3, Fixed>(Fixed(at[0]) + Fixed(.5f), Fixed(at[1]) + Fixed(.5f), Fixed(at[2]) + Fixed(.5f));
    if (!w.m_client) strike(w, hit, out);
    else out.hits.push_back(hit);
}
// Host: ore a bomb blew out lies as pickups on the crater's floor (called after the blast's
// blocks are gone, so each piece rests on what is left).
struct Blasted { int x, y, z, kind; };
inline void blastYields(World &w, const std::vector<Blasted> &ore, std::set<Zone *> *changed)
{
    if (w.m_client) return;
    for (const auto &o : ore) {
        const int n = pieces(o.kind, o.x, o.y, o.z, nullptr);
        for (int i = 0; i < n; ++i)
            w.dropItem(piece(o.kind), plasma::Vector<3, Fixed>(Fixed(o.x) + Fixed(.5f), Fixed(o.y) + Fixed(.5f), Fixed(o.z) + Fixed(.5f)),
                       0.f, 3.f, changed);
    }
}
// Host: ore too hard for the bomb stays put. A few of its open faces throw the pale sparks of
// a pick that cannot bite, with one clank, so the blast reads as "not strong enough".
inline void blastHeld(World &w, const std::vector<Blasted> &ore, ServerUpdates &out)
{
    if (w.m_client) return;
    int shown = 0;
    for (const auto &o : ore) {
        if (!exposed(w, o.x, o.y, o.z)) continue;
        mining::Strike skid;
        skid.skid = true;
        const plasma::Vector<3, Fixed> at(Fixed(o.x) + Fixed(.5f), Fixed(o.y) + Fixed(.5f), Fixed(o.z) - Fixed(.4f));
        if (shown == 0) {
            mining::feedback(out, at, ore_blocks::race(o.kind), skid, 1.f);
        } else {
            ServerUpdates::ParticlePacket spark;
            spark.position = at + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(.9f));
            spark.type = ParticleGlow;
            spark.color = {1.f, .93f, .70f, .9f};
            spark.count = 3;
            spark.size = .07f;
            spark.spread = .35f;
            spark.acceleration = {0, 0, 1.6f};
            out.particles.push_back(spark);
        }
        if (++shown == 4) break;
    }
}
// Five rows per tick; an empty or out-of-height column has no ore to inspect.
inline void scanBand(World &w,Survey &s) {
    const auto nearer=[](const Glint &a,const Glint &b){return a.distance<b.distance;};
    const int firstY=s.y-20+s.band*5;
    for(int y=firstY;y<(std::min)(s.y+21,firstY+5);++y)for(int x=s.x-20;x<=s.x+20;++x) {
        auto *zone=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
        auto *f=zone && zone->m_fields?w.getField(x,y,zone):nullptr;if(!f || !f->m_size)continue;
        const int bottom=(std::max)(s.z-6,f->m_baseZ),top=(std::min)(s.z+12,f->m_baseZ+f->m_size);
        for(int z=bottom;z<top;++z) {
            const int kind=ore_blocks::kind(f->getBlock(z-f->m_baseZ));if(kind<0)continue;
            const int dx=x-s.x,dy=y-s.y,dz=z-s.z,d=dx*dx+dy*dy+dz*dz;
            if((s.next.size()==96 && s.next.front().distance<=d) || !exposed(w,x,y,z))continue;
            if(s.next.size()==96){std::pop_heap(s.next.begin(),s.next.end(),nearer);s.next.pop_back();}
            s.next.push_back({x,y,z,kind,d});std::push_heap(s.next.begin(),s.next.end(),nearer);
        }
    }
    if(++s.band==9){s.band=0;s.seen.swap(s.next);s.next.clear();}
}
inline void surveyFaces(World &w,Survey &s,const plasma::Vector<3,Fixed> &eye,int clock) {
    if(!active(w))return;
    const int tick=clock/120,px=toBlock(eye[0]),py=toBlock(eye[1]),pz=toBlock(eye[2]);
    if(s.lastTick<0 || tick<s.lastTick || tick-s.lastTick>12 ||
       std::abs(s.x-px)>8 || std::abs(s.y-py)>8 || std::abs(s.z-pz)>6) {
        s.seen.clear();s.next.clear();s.band=0;s.lastTick=-1;
    }
    if(tick==s.lastTick)return;
    s.lastTick=tick;if(!s.band){s.x=px;s.y=py;s.z=pz;}
    scanBand(w,s);
}
}} // namespace cube::ore_mining
