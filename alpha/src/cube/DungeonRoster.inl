// 2.2.19 (FEEDBACK DUNGEON ROSTERS E; the player: "There seams to only really be like 4 or 5 unique enemies for each dungeon
// biome. And they ALL fight pretty similar"): the roster duties that need more than a FoeTactics style. Included by
// CombatBehavior.cpp right after DungeonBossFight.inl, inside namespace cube. Host only; the state is a side table by
// creature id (never saved, never sent). No rand(): timings come from the creature's own Mind::rng.
//
// Menders (style SMender: a dungeon roster's support kinds, DungeonBosses.h role Support, and the Alpha water mages of
// a faction) hang back from the fight and, every 8-11 s while one of their group within MenderReach is hurt, stop
// for a short channel (green light gathering round them, a soft chime), then mend the four most hurt allies near them
// by a share of their health. A blow of any weight during the channel breaks it (kill or interrupt the healer first).
// Floor keepers and other bosses are never mended.

namespace foe {
namespace dungeon_roster {

constexpr float MenderReach = 16.f;  // blocks from the mender
constexpr int ChannelMs = 950;
constexpr float MendShare = .10f, EliteMendShare = .14f, SelfShare = .05f;

struct Mender {
    int cd = 0;
    int channel = -1;  // ms into the channel, -1 none
    float hurt0 = 0.f; // Mind::hurt when the channel began
    int seen = 0;      // world clock last driven
};
inline std::unordered_map<long long, Mender> &menders()
{
    static std::unordered_map<long long, Mender> table;
    return table;
}

inline bool mendable(const Creature &healer, const Creature &o)
{
    const auto &d = o.m_entityData;
    if (d.hostilityType != HostilityEnemy || d.hp <= 0.f || &o == &healer || bossTier(const_cast<Creature &>(o)))
        return false;
    if (town_depths::townSentinel(d.questZone[2]))
        return false;
    const auto &e = healer.m_entityData;
    const float dx = float(d.position[0] - e.position[0]), dy = float(d.position[1] - e.position[1]),
                dz = float(d.position[2] - e.position[2]);
    return dx * dx + dy * dy + dz * dz <= MenderReach * MenderReach;
}

Verdict drive(World &w, Creature &c, Creature &t, Mind &m, int elapsed, ServerUpdates *out)
{
    (void)t;
    auto &table = menders();
    const int clock = w.getClock();
    static int sweep = 0;
    if (++sweep >= 600) {
        sweep = 0;
        for (auto it = table.begin(); it != table.end();)
            it = (!w.creatureByID(it->first) || clock - it->second.seen > 120000) ? table.erase(it) : std::next(it);
    }
    Mender &h = table[c.m_id];
    if (h.seen == 0 || clock - h.seen > 15000) {
        // a new fight: the first mend comes a few seconds in
        h.cd = between(m, 4000, 7000);
        h.channel = -1;
    }
    h.seen = clock;
    auto &e = c.m_entityData;
    if (e.stunTime > 0) {
        h.channel = -1;
        return Pass;
    }
    const auto *body = dungeon_bosses::bodyOf(c);
    const float share = body && body->tier ? EliteMendShare : MendShare;
    Pos top = e.position;
    top[2] += Fixed(e.appearance.size[2] * .6f);
    if (h.channel >= 0) {
        if (m.hurt > h.hurt0 + .03f) {
            // broken: a puff of the light it was gathering
            tell::motesAt(out, top, .4f, .9f, .5f, 10, .2f, 1.1f, -1.f);
            h.channel = -1;
            h.cd = between(m, 3000, 4500);
            return Pass;
        }
        const int before = h.channel;
        h.channel += elapsed;
        halt(e);
        if (h.channel / 160 != before / 160)
            tell::motesAt(out, top, .45f, 1.f, .55f, 6, .22f, .9f, 1.6f);
        if (h.channel < ChannelMs)
            return Hold;
        h.channel = -1;
        h.cd = between(m, 8000, 11000);
        // the four most hurt allies in reach
        Creature *best[4] = {nullptr, nullptr, nullptr, nullptr};
        float need[4] = {0.f, 0.f, 0.f, 0.f};
        for (auto &entry : w.m_creatures) {
            Creature *o = entry.second;
            if (!o || !mendable(c, *o))
                continue;
            const float lack = 1.f - o->m_entityData.hp / (std::max)(1.f, o->maxHP());
            if (lack <= .02f)
                continue;
            for (int i = 0; i < 4; ++i) {
                if (!best[i] || lack > need[i]) {
                    for (int j = 3; j > i; --j) {
                        best[j] = best[j - 1];
                        need[j] = need[j - 1];
                    }
                    best[i] = o;
                    need[i] = lack;
                    break;
                }
            }
        }
        for (Creature *o : best) {
            if (!o)
                continue;
            auto &d = o->m_entityData;
            const float full = o->maxHP();
            d.hp = (std::min)(full, d.hp + full * share);
            Pos at = d.position;
            at[2] += Fixed(d.appearance.size[2] * .5f);
            tell::motesAt(out, at, .45f, 1.f, .55f, 14, .26f, d.appearance.size[0] * .5f + .5f, 2.2f);
        }
        const float self = c.maxHP();
        e.hp = (std::min)(self, e.hp + self * SelfShare);
        tell::motesAt(out, top, .55f, 1.f, .65f, 18, .3f, 1.4f, 2.4f);
        cue(out, e.position, SoundMagic02, 1.35f, .8f);
        return Pass;
    }
    h.cd -= elapsed;
    if (h.cd > 0)
        return Pass;
    bool wounded = false;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (o && mendable(c, *o) && o->m_entityData.hp < o->maxHP() * .8f) {
            wounded = true;
            break;
        }
    }
    if (!wounded && e.hp >= c.maxHP() * .6f) {
        h.cd = 1500;
        return Pass;
    }
    dropPose(e);
    halt(e);
    h.channel = 0;
    tell::bodyMotion(out,c,tell::Channel,ChannelMs);
    h.hurt0 = m.hurt;
    cue(out, e.position, SoundMagic02, .8f, .6f);
    return Hold;
}

}
}
