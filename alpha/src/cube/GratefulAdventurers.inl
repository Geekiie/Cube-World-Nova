#include "cube/GratefulAdventurers.h"
#include "cube/WildStories.h"
#include <map>
#include <set>
#include <vector>
// Grateful adventurers (2.2.225; GratefulAdventurers.h). Included at the end of WollayEcology.cpp after
// RoadStories.inl; ticked from ambush::tick after the road stories. Host only, no rand(): every choice
// is a hash of the world seed, the day and the fighter.
namespace cube { namespace grateful {
namespace {
using APos = plasma::Vector<3, Fixed>;
using AVec = plasma::Vector<3, float>;
constexpr unsigned Salt = 0x67726174u; // "grat"
constexpr int CalmMs = 3000;           // the last foe down this long before the thanks
constexpr int ForgetMs = 60000;        // a watch with no foes and no thanks due is dropped

struct Watch {
    bool hard = false;
    int calmMs = 0, quietMs = 0;
    std::set<long long> helpers;
    // Patch 760 (the player: after a camp's adventurers broke off a fight whose foe still lived, "for some reason the
    // adventurers dropped money"): the foes of the fight. The watch ended when no foe had threat on the fighter
    // any more, so a fight broken off (the foe lost interest, or the fighter walked back to a camp's truce) was
    // thanked as if it had been won. Only a fight whose every foe is down is thanked now.
    std::set<long long> foes;
};
struct Book {
    std::map<long long, Watch> watches;
    std::map<long long, int> thankedDay; // one thanks a day per fighter
    int lastClock = 0;
};
Book &book() { static Book b; return b; }

bool keepsOwnThanks(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    return (unsigned(tag) & 0xffff0000u) == 0x52530000u || wildstories::actor(tag) ||
           c.m_entityData.ownerId != 0;
}
bool fighter(const Creature &c)
{
    const auto &e = c.m_entityData;
    return e.hostilityType == HostilityFriendlyNpc && e.hp > 0 && !keepsOwnThanks(c);
}
bool foe(Creature &c)
{
    const auto &e = c.m_entityData;
    return e.hostilityType == HostilityEnemy && e.hp > 0 && !c.isPeaceful();
}

void thank(World &w, Creature &npc, Creature &helper, unsigned h, ServerUpdates &out)
{
    const int level = (std::max)(1, int(npc.m_entityData.level));
    const bool gear = h % 3u == 0u;
    std::set<Zone *> changed;
    const APos at = npc.m_entityData.position;
    if (gear) {
        const int cls = int(helper.m_entityData.classType);
        Item thing = (h >> 4) & 1 ? w.randomWeapon((std::max)(1, int(helper.m_entityData.level)), 1, cls)
                                  : w.randomArmor((std::max)(1, int(helper.m_entityData.level)), 1, cls);
        w.dropReservedItem(thing, at, 0.f, 1.f, &changed, &helper);
    } else {
        const int copper = 40 + level * 30 + int((h >> 8) % 60u);
        const int amounts[] = {copper % 100, copper / 100 % 100, copper / 10000};
        const int metals[] = {ItemMaterialCopper, ItemMaterialSilver, ItemMaterialGold};
        for (int i = 0; i < 3; ++i)
            if (amounts[i] > 0) {
                Item coin;
                coin.category = ItemCategoryCoin;
                coin.id = CoinCoin;
                coin.material = (unsigned char)metals[i];
                coin.level = (short)amounts[i];
                w.dropReservedItem(coin, at, 0.f, 1.f, &changed, &helper);
            }
    }
    for (auto *z : changed) {
        z->m_modified = true;
        out.items.emplace_back(*z);
    }
    ServerUpdates::ScarPassage e{};
    e.player = helper.m_id;
    e.worldSeed = w.getSeed();
    e.reply = Reply;
    e.anchor = npc.m_id;
    e.move = gear ? Gear : Coins;
    e.layer = int((h >> 12) % 6u);
    e.position = at;
    out.scarPassages.push_back(e);
}
}

void tick(World &w, const std::list<Creature *> &players, ServerUpdates &out)
{
    if (w.m_client)
        return;
    auto &b = book();
    const int elapsed = (std::max)(0, (std::min)(5000, w.getClock() - b.lastClock));
    b.lastClock = w.getClock();
    if (!elapsed)
        return;
    // The foes on each friendly fighter, and the travelers with threat on those foes.
    std::map<long long, std::vector<Creature *>> foesOn;
    for (auto &entry : w.m_creatures) {
        Creature *f = entry.second;
        if (!f || !foe(*f))
            continue;
        for (const auto &a : f->m_aggro) {
            if (a.second <= 0.f)
                continue;
            Creature *t = w.creatureByID(a.first);
            if (t && fighter(*t))
                foesOn[t->m_id].push_back(f);
        }
    }
    for (auto &fight : foesOn) {
        Creature *npc = w.creatureByID(fight.first);
        if (!npc)
            continue;
        auto &watch = b.watches[fight.first];
        watch.calmMs = 0;
        watch.quietMs = 0;
        const auto &e = npc->m_entityData;
        int strongest = 0;
        for (auto *f : fight.second) {
            watch.foes.insert(f->m_id); // patch 760
            strongest = (std::max)(strongest, int(f->m_entityData.level));
            for (const auto &a : f->m_aggro) {
                Creature *p = w.creatureByID(a.first);
                if (p && p->m_entityData.hostilityType == HostilityPlayer && a.second > 0.f)
                    watch.helpers.insert(p->m_id);
            }
        }
        // Friends beside the fighter who are in the fight too.
        int friends = 1;
        for (auto &other : foesOn)
            if (other.first != fight.first)
                if (Creature *o = w.creatureByID(other.first))
                    if (AVec(o->m_entityData.position - e.position).squaredLength() < 14.f * 14.f)
                        ++friends;
        const bool outnumbered = int(fight.second.size()) >= 2 && int(fight.second.size()) > friends;
        const bool outlevelled = strongest >= int(e.level) + 2;
        const bool worn = e.hp < npc->maxHP() / 3.f;
        if (outnumbered || outlevelled || worn)
            watch.hard = true;
    }
    for (auto it = b.watches.begin(); it != b.watches.end();) {
        if (foesOn.count(it->first)) {
            ++it;
            continue;
        }
        Watch &watch = it->second;
        Creature *npc = w.creatureByID(it->first);
        if (!npc || npc->m_entityData.hp <= 0 || !watch.hard || watch.helpers.empty()) {
            watch.quietMs += elapsed;
            if (!npc || npc->m_entityData.hp <= 0 || watch.quietMs >= ForgetMs || !watch.hard) {
                it = b.watches.erase(it);
                continue;
            }
            ++it;
            continue;
        }
        watch.calmMs += elapsed;
        if (watch.calmMs < CalmMs) {
            ++it;
            continue;
        }
        // Patch 760: a foe of the fight still alive: it was broken off, not won. Nothing to thank anyone for.
        bool won = true;
        for (long long id : watch.foes) {
            const Creature *f = w.creatureByID(id);
            if (f && f->m_entityData.hp > 0) {
                won = false;
                break;
            }
        }
        if (!won) {
            it = b.watches.erase(it);
            continue;
        }
        // The fight is over and was hard: the nearest helper still about is thanked, about half the time.
        const unsigned h = wollay::landHash(unsigned(w.m_generationSeed) ^ Salt, int(it->first & 0x7fffffff),
                                            w.m_day * 31 + int((it->first >> 32) & 0xffff));
        auto day = b.thankedDay.find(it->first);
        const bool already = day != b.thankedDay.end() && day->second == w.m_day;
        Creature *best = nullptr;
        float nearest = 40.f * 40.f;
        for (auto *p : players) {
            if (!p || p->m_entityData.hp <= 0 || p->m_entityData.hostilityType != HostilityPlayer ||
                !watch.helpers.count(p->m_id))
                continue;
            const float d = AVec(p->m_entityData.position - npc->m_entityData.position).squaredLength();
            if (d < nearest) {
                nearest = d;
                best = p;
            }
        }
        if (best && !already && (h & 1u)) {
            b.thankedDay[it->first] = w.m_day;
            thank(w, *npc, *best, h >> 1, out);
        }
        it = b.watches.erase(it);
    }
    if (b.thankedDay.size() > 512)
        b.thankedDay.clear();
}
} }
