// Included after RareElites.inl, inside namespace cube. No extra slots or
// changed tags. The host assigns tactics as part of the same native spawn.
namespace frontier {

inline void temper(Spawn &s, const Passage &p)
{
    // Keep the regional level, loot band, animations and tells. This small
    // gradient continues beyond the ordinary 70-ring level ceiling.
    const float pressure = p.pressure();
    s.multipliers.hp *= 1.f + .12f * pressure;
    s.multipliers.damage *= 1.f + .16f * pressure;
}

inline void dressDay(Spawn &s, const Passage &p, const Trail *t, int member)
{
    if (!p.regions) return;
    temper(s, p);
    if (!t) return;
    const auto &f = formation(p.formation);
    s.frontierDuty = role(s.race, !member ? f.lead : member & 1 ? f.flank : f.tail, p.formation);
    if (!p.named) return;
    // Dawn migrations, midday drives and evening hunts. Every follower
    // shares the window. Native spawn timers and out-of-view checks apply.
    static constexpr int hours[][2] = {{5,11}, {10,16}, {14,20}};
    const auto &window = hours[(p.salt >> 16) % 3u];
    s.activeFrom = window[0] * night::Hour;
    s.activeUntil = window[1] * night::Hour;
    if (member) return;
    s.setName(t->name);
    s.rarity = ItemRarityGreen;
    elites::scaleBody(s, elites::grow(s,1.23f,1.14f,1.04f));
    s.multipliers.hp *= 1.20f;
    s.multipliers.damage *= 1.06f;
    s.inventory.add(elites::reward(p.salt ^ 0x37e5u, s.level,
                                   ((p.salt >> 18) & 3u) ? ItemRarityGreen : ItemRarityBlue));
}

// Night keeps its existing race selection and Alpha equipment rolls. Only
// after all base draws can a dusk ambush or midnight pursuit be assigned.
// All members use the leader's position for the route and guard checks.
inline void dressNight(Zone &z, unsigned seed)
{
    Passage groups[night::NightSlots]{};
    for (Spawn *s : z.m_spawns) {
        const int tag = s->questZone[2];
        if (!night::grouped(tag) || night::starterHostile(tag) || night::peaceful(s->race) ||
            s->hostilityType != HostilityEnemy || s->missionResident) continue;
        const int slot = tag & 63;
        if (slot >= night::NightSlots) continue;
        auto &p = groups[slot];
        const bool lead = night::leads(tag);
        if (lead)
            p = passage(seed, int(s->position[0]), int(s->position[1]), 0x4e490000u | unsigned(slot), true);
        if (!p.regions) continue;
        temper(*s, p);
        if (!p.mixed) continue;
        const bool dusk = s->activeFrom == night::DuskFrom;
        const auto &f = formation(p.formation);
        const Duty job = lead ? (dusk ? Duty::Lurk : p.regions >= 7 ? Duty::Press : Duty::Rally)
                              : (dusk ? f.flank : f.tail);
        s->frontierDuty = role(s->race, job, p.formation);
        if (lead && p.regions >= 7) {
            s->appearance.size *= 1.05f;
            s->multipliers.hp *= 1.07f;
        }
    }
}

} // namespace frontier
