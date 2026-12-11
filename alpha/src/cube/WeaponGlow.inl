// 2.2.39 weapon spirits, the client's light (WeaponSpirits.h). Included by GameControllerRender.cpp (as WeaponGlow.inl) inside
// namespace cube, after NovaFx.inl (it uses fx::add and fx::flashLight). Client only: no packet, no save, no
// rand(). For every creature in sight that wields a kindred weapon:
//   stage 1-3, after dark (or underground): a few faint motes of the spirit's colour drift up from it, and a
//            very small pool of its light (a candle's reach) now and then;
//   stage 4:  the same by night, and a sparser drift by day, its aura.
// Nothing at the "Original" particle level, nothing for a hidden (stealthed) creature.
namespace spirit_glow {
namespace {
std::unordered_map<long long, float> g_motes;
unsigned g_turn = 0x2545f491u;
float wobble()
{
    g_turn ^= g_turn << 13; g_turn ^= g_turn >> 17; g_turn ^= g_turn << 5;
    return float(g_turn >> 8) * (1.f / 16777216.f) * 2.f - 1.f;
}
}
void tick(GameController &g, float daylight, bool cavern)
{
    if (g.m_options.particles <= 0 || !g.m_player) return;
    static unsigned long long last = 0;
    const unsigned long long now = GetTickCount64();
    const float seconds = last ? (std::min)(.1f, float(now - last) * .001f) : 0.f;
    last = now;
    if (seconds <= 0.f) return;
    const bool dark = cavern || daylight < .38f;
    const float level = g.m_options.particles >= 3 ? 1.f : g.m_options.particles == 2 ? .7f : .4f;
    if (g_motes.size() > 64) g_motes.clear();
    for (const auto &entry : g.m_world.m_creatures) {
        Creature *c = entry.second;
        if (!c || c->m_entityData.hp <= 0.f || c->m_stealth > 0.f) continue;
        const Item *blade = spirits::wielded(c->m_entityData.equipment);
        if (!blade) continue;
        const int stage = spirits::stage(*blade);
        if (stage < 1 || (!dark && stage < spirits::MaxStage)) continue;
        const plasma::Vector<3, float> gap(c->m_entityData.position - g.m_player->m_entityData.position);
        if (gap.squaredLength() > 48.f * 48.f) continue;
        const auto &sp = spirits::spirit(spirits::identity(*blade));
        const float rate = (dark ? (stage == 1 ? 1.1f : stage < 4 ? 1.8f : 2.6f) : 1.f) * level;
        float &due = g_motes[c->m_id];
        due += rate * seconds;
        const fx::V3 chest(float(c->sightPosition()[0]), float(c->sightPosition()[1]), float(c->sightPosition()[2]) - .45f);
        while (due >= 1.f) {
            due -= 1.f;
            const fx::V3 at = chest + fx::V3(.55f * wobble(), .55f * wobble(), .35f * wobble());
            const fx::V3 drift(.12f * wobble(), .12f * wobble(), .35f + .15f * wobble());
            // Alpha above 1: self-lit, so it reads in the dark without lighting the world white.
            const float soft = stage == 1 ? .55f : .8f;
            fx::add(g, fx::Mote, at, drift, plasma::Vector<4, float>(sp.r * soft, sp.g * soft, sp.b * soft, 2.f),
                    stage == 1 ? .045f : .06f, 1300);
            if (dark && wobble() > .2f)
                fx::flashLight(g, chest, fx::V3(sp.r, sp.g, sp.b) * (stage == 1 ? .10f : .16f), 2.4f + .3f * float(stage), 420);
        }
    }
}
}
