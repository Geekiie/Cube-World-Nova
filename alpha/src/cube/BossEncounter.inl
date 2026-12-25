// Inside namespace cube. Store ids only, since actors are streamed in and out.
namespace boss_hud {
bool encounter(Creature &c) {
    const auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityEnemy)return false;
    const int tag=e.questZone[2];
    if (e.appearance.appearanceFlags & (1<<AppearanceFlagSummoned)) return false;
    // Rarity and tint also mark veteran packs. Only encounter roles and boss species own this HUD.
    return c.m_dungeonMissionTarget || (e.appearance.appearanceFlags & (1<<AppearanceFlagMissionResident)) ||
        tag==reef::Tag+reef::Sovereign || town_depths::confinedGuardian(e.questZone) ||
        tag==endless_tower::KeeperTag || legends::kind(c)>=0 || c.isBoss() ||
        town_depths::townSentinel(tag) || elites::legend(tag) || tag==wollay::ScarGuardian ||
        tag==wollay::ScarBoss || tag==hill::BossTag || (quests::actor(tag) && quests::roleOf(tag)==quests::Boss);
}

std::wstring name(World &w,Creature &c,bool personal) {
    const auto &e=c.m_entityData;
    const auto &slot=e.spawnSlot;
    std::string raw(e.name,strnlen_s(e.name,sizeof(e.name)));
    if(!raw.empty() && slot[2]>=0) {
        const auto *home=w.zone(slot[0],slot[1]);
        if(home && size_t(slot[2])<home->m_spawns.size()) {
            const auto *spawn=home->m_spawns[slot[2]];
            if(spawn && raw==spawn->name) {
                if(!spawn->fullTitle.empty())raw=spawn->fullTitle;
                // A named roaming chief already has a full title. Keep
                // its native boss gauge without a second generated name.
                if(slot[2]>=home->m_roamFirst && slot[2]<home->m_roamFirst+home->m_roamCount)
                    return widenString(raw);
            }
        }
    }
    auto given=widenString(raw);
    const int tag=e.questZone[2];
    if(wick::active(w) && wick::marked(tag))
        return wick::foe(tag)?widenString(wick::actorName(tag)):given;
    if(vigil::active(w) && vigil::marked(tag))
        return vigil::foe(tag)?widenString(vigil::actorName(tag)):given;
    const bool titled=c.isBoss() || town_depths::confinedGuardian(e.questZone) || tag==wollay::ScarGuardian ||
        tag==wollay::ScarBoss || tag==hill::BossTag || legends::kind(c)>=0;
    if(personal && titled && !c.m_dungeonMissionTarget && !(e.appearance.appearanceFlags & (1<<AppearanceFlagMissionResident)) &&
       e.questZone[2]!=reef::Tag+reef::Sovereign) {
        const unsigned key=unsigned(slot[0])*31u+unsigned(slot[1])*71u+unsigned(slot[2])*19u;
        const auto first=widenString(keeper_names::name(w.getSeed(),key));
        given=given.empty()?first:first+L" "+given;
    }
    return e.hostilityType==HostilityEnemy?plain_names::show(given):given;
}

struct Fight {
    unsigned epoch=0;
    long long last=0, shown=0;
    unsigned long long until=0, scan=0;
};
static Fight &fight(GameController &g) {
    static Fight f;
    const unsigned epoch=g.m_travelerEpoch.load();
    if(epoch!=f.epoch) {f=Fight{};f.epoch=epoch;}
    return f;
}

void hit(GameController &g,long long attacker,long long victim) {
    auto *a=g.m_world.creatureByID(attacker),*b=g.m_world.creatureByID(victim);
    if(!a || !b)return;
    if(b->m_entityData.hostilityType==HostilityEnemy)std::swap(a,b);
    if(!encounter(*a) || !playerSide(g.m_world,b))return;
    auto &f=fight(g);
    const auto now=GetTickCount64();
    if(b!=g.m_player && f.last && f.last!=a->m_id && now<f.until)return;
    f.last=a->m_id;f.until=now+6000;f.scan=0;
}

Creature *opponent(GameController &g) {
    auto &f=fight(g);
    auto &w=g.m_world;
    const auto now=GetTickCount64();
    auto *old=f.shown?w.creatureByID(f.shown):nullptr;
    if(old && old->m_entityData.hp>0 && now<f.scan)return old;
    if(!old && !f.shown && now<f.scan)return nullptr;
    if(now>=f.until)f.last=0;
    Creature *best=nullptr;
    float score=0.f;
    for(auto &pair:w.m_creatures) {
        auto *c=pair.second;
        if(!c || c->m_entityData.hostilityType!=HostilityEnemy || !(c->m_entityData.hp>0.f))continue;
        const auto &e=c->m_entityData;
        if(wick::active(w) && wick::marked(e.questZone[2])) {
            if(!e.speechExpression || wick::slot(e.questZone[2])!=wick::Boss)continue;
            const auto local=plasma::Vector<3,float>(g.m_player->m_entityData.position-e.origin);
            if(local.squaredLength()>35.f*35.f)continue;
        }
        if(vigil::active(w) && vigil::marked(e.questZone[2])) {
            if(!e.speechExpression || !vigil::principal(e.questZone[2]) || vigil::concealed(*c))continue;
            const auto local=plasma::Vector<3,float>(g.m_player->m_entityData.position-e.origin);
            if(local.squaredLength()>35.f*35.f)continue;
        }
        const bool recent=f.last && f.last==c->m_id;
        if(!recent && !(w.m_client ? (c->m_entityData.appearance.appearanceFlags & partyThreat) : engaged(w,*c)))continue;
        const float d=plasma::Vector<3,float>(c->m_entityData.position-g.m_player->m_entityData.position).squaredLength();
        if(d>112.f*112.f || !encounter(*c))continue;
        const float rank=d-(recent?30000.f:c==old?15000.f:0.f);
        if(!best || rank<score){best=c;score=rank;}
    }
    f.shown=best?best->m_id:0;f.scan=now+100;
    return best;
}
}
