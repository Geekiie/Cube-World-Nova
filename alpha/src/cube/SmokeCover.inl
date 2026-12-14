// Host-owned fixed areas. Only the cast travels upstream. Never trust a client-supplied
// center, list of allies, or request to grant stealth to another creature.
namespace smoke_cover {
struct Cloud {
    long long owner;
    plasma::Vector<3, Fixed> at;
    int remaining, puff;
};
struct Field {
    World *world = nullptr;
    int clock = 0, seed = 0;
    std::vector<Cloud> clouds;
};
static Field &field(World &w)
{
    static thread_local Field f;
    if (f.world != &w || f.seed != w.getSeed() || f.clock > w.getClock()) {
        f.clouds.clear();
        f.world = &w;
        f.seed = w.getSeed();
    }
    f.clock = w.getClock();
    return f;
}

void release(World &w, Creature &c, int duration, ServerUpdates &out)
{
    if (c.m_entityData.hp <= 0 || c.m_downState || c.m_entityData.hostilityType != HostilityPlayer) return;
    if (w.m_client) {
        BuffPacket cast{};
        cast.sourceId = cast.targetId = cast.buff.sourceId = c.m_id;
        cast.buff.type = Cast;
        cast.buff.timeRemaining = duration;
        out.buffs.push_back(cast);
        return;
    }
    auto &clouds = field(w).clouds;
    for (const auto &f : clouds) if (f.owner == c.m_id) return;
    clouds.push_back({c.m_id, c.m_entityData.position, std::clamp(duration, Duration, Duration * 2), 0});
}

static void step(World &w, int ms, ServerUpdates &out, ServerUpdates *incoming)
{
    auto take = [&](ServerUpdates &packets) {
        for (auto i = packets.buffs.begin(); i != packets.buffs.end();) {
            if (i->buff.type != Cast) { ++i; continue; }
            Creature *who = w.creatureByID(i->sourceId);
            if (who && who->m_entityData.classType == ClassRogue && i->targetId == who->m_id)
                release(w, *who, i->buff.timeRemaining, out);
            i = packets.buffs.erase(i);
        }
    };
    take(out);
    if (incoming && incoming != &out) take(*incoming);
    auto &clouds = field(w).clouds;
    if (clouds.empty()) return;
    for (auto i = clouds.begin(); i != clouds.end();) {
        if ((i->remaining -= ms) <= 0 || !w.creatureByID(i->owner)) {
            i = clouds.erase(i);
            continue;
        }
        if ((i->puff -= ms) <= 0) {
            i->puff = 220;
            ServerUpdates::ParticlePacket p;
            p.position = i->at;
            p.type = Puff;
            p.size = Radius;
            p.color = {.26f,.23f,.34f,1.f};
            p.acceleration = {0.f,0.f,0.f};
            p.count = 1;
            p.spread = float(i->remaining);
            out.particles.push_back(p);
        }
        ++i;
    }
    // Visit even when the final cloud just expired, so departure is authoritative on this tick.
    for (const auto &entry : w.m_creatures) {
        Creature *player = entry.second;
        if (!player || player->m_entityData.hostilityType != HostilityPlayer) continue;
        const auto &e = player->m_entityData;
        long long source = 0;
        if (e.hp > 0 && !player->m_downState) for (const auto &f : clouds) {
            const auto d = e.position - f.at;
            if (!contains(float(d[0]), float(d[1]), float(d[2]))) continue;
            Creature *caster = w.creatureByID(f.owner);
            if (caster && allied(nova::teamRelation(w, caster, player))) {
                source = f.owner;
                break;
            }
        }
        const auto *old = player->findBuff(Veil);
        if (!source && !old) continue;
        if (source && old && old->sourceId == source && old->timeRemaining > 450) continue;
        Creature::Buff b;
        b.type = Veil;
        b.sourceId = source ? source : player->m_id;
        b.timeRemaining = source ? 850 : 0;
        w.applyBuff(player, b, &out);
    }
}
}
