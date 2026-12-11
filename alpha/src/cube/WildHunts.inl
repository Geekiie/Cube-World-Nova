// Included after MeadowWeather.inl so fleeing animals use the native swept
// flight controller or a loaded, walkable escape lane on the same floor.
namespace {
bool freeAnimal(Creature &c) {
    const auto &e=c.m_entityData;
    const int tag=e.questZone[2];
    if(e.hp<=0 || e.ownerId || e.hostilityType!=HostilityEnemy || e.stunTime>0 ||
       (e.appearance.appearanceFlags&(1<<AppearanceFlagSummoned)) ||
       c.m_combatAboveTravelers || !c.m_aggro.empty() || c.m_foodCalmMs>0 || c.isBoss())return false;
    if(tag==-1 || tag==0)
        return !(e.appearance.appearanceFlags&((1<<AppearanceFlagMissionResident)|(1<<AppearanceFlagMissionLevel)));
    if(!town_depths::combatActor(tag) || town_depths::roleOf(tag)!=town_depths::Wanderer)return false;
    const auto *body=dungeon_bosses::bodyOf(c);
    if(!body)return true;
    // A clockwork or fossil body can share an animal rig. Select ordinary
    // authored wildlife by its species name, and leave elites and guards alone.
    if(body->role!=dungeon_bosses::Swarm && body->role!=dungeon_bosses::Hunter &&
       body->role!=dungeon_bosses::Ambusher && body->role!=dungeon_bosses::Ranged)return false;
    const auto *name=body->foe.name;
    for(auto word:{"Clockwork","Fossil","Automaton","Construct","Sentinel","Golem","Statue"})
        if(std::strstr(name,word))return false;
    for(auto word:{"Wolf","Hound","Panther","Owl"," Bat","Pipistrelle","Frog","Toad","Duckbill","Spitter","Newt",
                   "Crocodile","Biter","Runner","Midge","Fly","fly","Mosquito","Beetle","Mole","Bunny","Hare","Squirrel"})
        if(std::strstr(name,word))return true;
    return false;
}
bool sameAnimalLand(const Creature &hunter,const Creature &prey) {
    const auto &a=hunter.m_entityData.questZone,&b=prey.m_entityData.questZone;
    const bool deep=town_depths::marked(a[2]);
    return deep==town_depths::marked(b[2]) && (!deep ||
        (a[0]==b[0] && a[1]==b[1] && town_depths::floorOf(a[2])==town_depths::floorOf(b[2])));
}
bool witnessed(World &w,const Creature &c,const std::list<Creature *> &players) {
    bool seen=false;
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0)continue;
        const float d=distance(p->m_entityData.position,c.m_entityData.position);
        if(d>72.f*72.f || w.ceilingBetween(c.m_entityData.position,p->m_entityData.position))continue;
        if(d<18.f*18.f)return false;
        seen=true;
    }
    return seen;
}
bool animalTruce(World &w,Creature &hunter,Creature &prey) {
    const auto &home=hunter.m_entityData.questZone;
    auto sanctuary=[&](const Creature &c) {
        const auto &p=c.m_entityData.position;
        if(!town_depths::marked(home[2])) {
            auto *site=w.getRecord(int(p[0])/BlocksPerSceneryRecord,int(p[1])/BlocksPerSceneryRecord);
            return (site && site->kind==Region::Record::SceneryCity && site->shapeDistance(p[0],p[1])<1.f) ||
                   wollay::beacon_boundary::playingSurface(w,c);
        }
        auto *z=w.zone(int(p[0])/256,int(p[1])/256);
        if(!z || z->m_depthTrimmed)return true;
        const auto land=town_depths::environmentAt(*z,town_depths::floorOf(home[2]),int(p[0]),int(p[1]));
        return land.look<0 || (land.habitat&64)!=0; // the reserved stair, settlement or camp
    };
    return sanctuary(hunter) || sanctuary(prey) || town_depths::campTruce(w,&hunter,&prey);
}
void leaveHunt(Creature &c) {
    auto &h=c.m_hunt;
    if(h.windup>=0 && c.m_entityData.currentAbility==AbilityBite)c.m_entityData.currentAbility=AbilityNone;
    c.clearPath();c.m_entityData.binaryToggles.fastMovement=false;
    c.m_wildRunning=false;
    h={};h.rest=95000+int(static_cast<unsigned>(c.m_id)%37001u);
}
bool huntWildlife(World &w,Creature &c,const std::list<Creature *> &players,int elapsed,ServerUpdates &out) {
    auto &state=c.m_hunt;
    if(!state.quarry && !state.hunter) {
        if(state.rest>0){state.rest=(std::max)(0,state.rest-elapsed);return false;}
        const int diet=animalDiet(c.m_entityData.race);
        if(!diet)return false;
        if(state.scan>0){state.scan=(std::max)(0,state.scan-elapsed);return false;}
        if(!freeAnimal(c))return false;
        const unsigned clock=static_cast<unsigned>(w.getClock());
        const unsigned seed=(static_cast<unsigned>(c.m_id)*2654435761u)^(clock/30000u*2246822519u);
        const bool first=state.scan<0;
        state.scan=(first?8000:35000)+int(seed%31001u);
        if(first || c.m_entityData.currentAbility!=AbilityNone || !witnessed(w,c,players))return false;
        Creature *prey=nullptr;
        float closest=14.f*14.f;
        for(const auto &entry:w.m_creatures) {
            auto *p=entry.second;
            if(!p || p==&c || p->m_hunt.quarry || p->m_hunt.hunter || p->m_hunt.rest>0 ||
               !(diet&animalFood(p->m_entityData.race)))continue;
            if(p->m_entityData.currentAbility!=AbilityNone && p->m_entityData.currentAbility!=AbilitySleep)continue;
            const Vec delta(p->m_entityData.position-c.m_entityData.position);
            const float d=delta.squaredLength();
            if(d>=closest || std::abs(delta[2])>5.f || !freeAnimal(*p) || !sameAnimalLand(c,*p) ||
               !witnessed(w,*p,players) || animalTruce(w,c,*p) ||
               w.ceilingBetween(c.m_entityData.position,p->m_entityData.position) ||
               !w.inRange(c.sightPosition(),p->sightPosition(),true,15.f))continue;
            closest=d;prey=p;
        }
        if(!prey)return false;
        state.quarry=prey->m_id;state.left=4800;state.plan=0;state.windup=-1;
        prey->m_hunt.hunter=c.m_id;
    }
    const bool pursuing=state.quarry!=0;
    Creature *partner=w.creatureByID(pursuing?state.quarry:state.hunter);
    const bool reserved=partner && (pursuing?partner->m_hunt.hunter:partner->m_hunt.quarry)==c.m_id;
    if(!reserved || !freeAnimal(c) || !freeAnimal(*partner) || !witnessed(w,c,players) ||
       w.ceilingBetween(c.m_entityData.position,partner->m_entityData.position) || animalTruce(w,c,*partner)) {
        if(reserved)leaveHunt(*partner);
        leaveHunt(c);return false;
    }
    auto &e=c.m_entityData;
    Vec delta(partner->m_entityData.position-e.position);
    const float gap=delta.length();
    if(!pursuing) {
        if(e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
        c.m_wildAsleep=false;
        c.m_wildEscapeYaw=std::atan2(-delta[1],-delta[0]);
        if(e.appearance.appearanceFlags&(1<<AppearanceFlagFlying)) {
            if(!c.m_path.empty())c.clearPath();
            steerBird(c,{5.f*std::cos(c.m_wildEscapeYaw),5.f*std::sin(c.m_wildEscapeYaw),.8f},elapsed);
        } else fleeMeadow(w,c,elapsed,out);
        return true;
    }
    state.left-=elapsed;
    if(state.left<=0 || gap>19.f) {
        leaveHunt(*partner);leaveHunt(c);return false;
    }
    const float reach=(std::clamp)(e.appearance.size[0]+partner->m_entityData.appearance.size[0]+.6f,1.8f,3.7f);
    if(state.windup>=0) {
        const int before=state.windup;
        state.windup+=elapsed;
        if(before<330 && state.windup>=330 && state.windup<900 && gap<=reach && w.inRange(c.sightPosition(),partner->sightPosition(),true,reach+.7f)) {
            std::set<Zone *> changed;
            const float bite=(std::min)(partner->maxHP()*.42f,(std::max)(1.f,c.attackPower()*.7f));
            state.biting=true;
            w.attackCreature(partner,&c,bite,false,false,0,partner->m_entityData.position,
                             gap>.01f?delta*(1.f/gap):Vec(0,0,0),&out,&changed,false,HuntBite,nullptr,true);
            state.biting=false;
            // 2.2.39: what the hunter leaves lies a while; crows find it (WildStories.h).
            if(partner->m_entityData.hp<=0)wildstories::remains(w,*partner);
            for(auto *zone:changed){zone->m_modified=true;out.items.emplace_back(*zone);}
        }
        if(state.windup>=750){leaveHunt(*partner);leaveHunt(c);}
        return true;
    }
    if(gap<=reach && w.inRange(c.sightPosition(),partner->sightPosition(),true,reach+.7f)) {
        halt(c);e.binaryToggles.fastMovement=false;
        e.rotation[2]=std::atan2(-delta[0],delta[1])*57.29578f;
        e.currentAbility=AbilityBite;e.timeSinceAbility=0;state.windup=0;
    } else if(e.appearance.appearanceFlags&(1<<AppearanceFlagFlying)) {
        if(gap>.01f)steerBird(c,delta*(5.5f/gap),elapsed);
    } else {
        state.plan-=elapsed;
        if(state.plan<=0){state.plan=500;walk(w,c,partner->m_entityData.position,out);}
        e.binaryToggles.fastMovement=true;
    }
    return true;
}
} // namespace
