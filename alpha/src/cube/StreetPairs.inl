// Included inside cube::rumors after the verified lead and sight helpers.
namespace neighbours {
using street_exchange::Subject;
struct Candidate {
    Creature *person;
    float distance;
    int work;
    bool guild, chatting, underground;
};

inline bool ready(unsigned now, unsigned next) { return !next || int(now-next)>=0; }
inline bool eligible(const Creature &c) {
    const auto &e=c.m_entityData;
    const auto &v=e.velocity;
    return e.hostilityType==HostilityFriendlyNpc && ((e.race>=RaceElfMale && e.race<=RaceUndeadFemale) || (e.race>=RaceVulpinMale && e.race<=RacePlumekinFemale)) &&
        e.race!=RaceBullterrier && e.hp>0 && !c.m_opponentId && c.m_aggro.empty() && !e.stunTime &&
        (e.currentAbility==AbilityNone || e.currentAbility==AbilitySit) && v[0]*v[0]+v[1]*v[1]<.08f &&
        !c.m_talkHoldMs && !c.m_shopServiceMs && !c.m_streetActive &&
        (e.questZone[2]&0xffff0000)!=0x51540000;
}
inline bool visible(World &w,Creature &a,Creature &b) {
    const auto start=a.sightPosition(), end=b.sightPosition();
    const plasma::Vector<3,float> ray(end-start);
    const int steps=(std::max)(1,int(std::ceil(std::sqrt(ray.squaredLength())*2.f)));
    for(int i=1;i<steps;++i) {
        const auto at=start+plasma::Vector<3,Fixed>(ray*(float(i)/steps));
        if(w.getBlock(at[0],at[1],at[2],nullptr).isSolid()) return false;
    }
    return true;
}

int script(Subject subject,unsigned key) {
    int chosen=0, count=0;
    for(int i=0;i<street_exchange::Count;++i) if(street_exchange::stories[i].subject==subject) {
        if(mix(key+unsigned(i))%unsigned(++count)==0) chosen=i;
    }
    return chosen;
}

Subject dayStory(World &w,const Candidate &speaker,const Candidate &listener,unsigned key) {
    using namespace street_exchange;
    const auto &c=*speaker.person;
    const bool seated=c.m_entityData.currentAbility==AbilitySit && listener.person->m_entityData.currentAbility==AbilitySit;
    const unsigned theme=key%100u;
    if(seated && theme<44) return Table;
    if(speaker.guild && theme<50) return Guild;
    if(theme<48) {
        static constexpr Subject work[]={Everyday,Grower,Weaver,Wood,Baker,Stable,Smith,Herbal,Trader,Inn,Guard,Road,Lamp,Young};
        static_assert(sizeof(work)/sizeof(work[0])==wollay::ChatWorkCount);
        return work[speaker.work];
    }
    const auto &at=c.m_entityData.position;
    const int x=int(at[0]), y=int(at[1]), hour=int(w.m_time/World::MillisecondsPerHour)%24;
    if(theme<72) {
        if(wollay::wardRaining(w.m_generationSeed,w.m_day,w.m_time,x,y)) return Rain;
        if(hour>=21 || hour<5) return Night;
        if(hour<9) return Morning;
        if(w.blendedTemperature(x,y)<.3f) return Cold;
        const auto biome=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography).biome;
        if((biome==wollay::Savanna || biome==wollay::DeadLands) && hour>=11 && hour<17) return Heat;
    }
    return Everyday;
}

void start(World &w,Creature &watcher,const std::list<Creature *> &players,ServerUpdates &out) {
    const unsigned now=unsigned(w.getClock());
    if(!ready(now,watcher.m_nextStreetTalk)) return;
    watcher.m_nextStreetTalk=now+1800;
    struct Match { unsigned a,b; float score; };
    std::vector<Candidate> crowd;
    for(const auto &entry:w.m_creatures) {
        Creature *c=entry.second;
        if(!c || !eligible(*c) || !ready(now,c->m_nextStreetTalk) || !closeBy(*c,watcher,20.f,6.f)) continue;
        const int tag=c->m_entityData.questZone[2];
        const bool hall=guild::actor(tag);
        const bool expedition=town_depths::expeditionSpeaker(tag);
        const auto voice=hall || expedition ? wollay::ChatVoice{} : wollay::chatVoice(w,*c);
        if(!hall && !expedition && voice.voice<0) continue;
        const auto gap=plasma::Vector<3,float>(c->m_entityData.position-watcher.m_entityData.position);
        const int activity=(tag>>8)&255;
        const bool chat=(tag&0xffff0000)==wollay::orders::FamilyTag &&
            (activity==wollay::orders::Chatting || activity==wollay::orders::ChatListening);
        crowd.push_back({c,gap.squaredLength(),(hall || expedition) ? wollay::WorkRoad : voice.work,hall,chat,expedition});
    }
    if(crowd.size()>24) {
        std::partial_sort(crowd.begin(),crowd.begin()+24,crowd.end(),[](const Candidate &a,const Candidate &b){return a.distance<b.distance;});
        crowd.resize(24);
    }
    std::vector<Match> matches;
    for(unsigned a=0;a<crowd.size();++a) for(unsigned b=a+1;b<crowd.size();++b) {
        const auto &first=*crowd[a].person, &second=*crowd[b].person;
        if(crowd[a].underground!=crowd[b].underground)continue;
        if(!closeBy(first,second,crowd[a].underground?5.7f:4.2f,1.6f)) continue;
        const auto d=plasma::Vector<3,float>(first.m_entityData.position-second.m_entityData.position);
        if(d[0]*d[0]+d[1]*d[1]<.36f) continue;
        float score=crowd[a].distance+crowd[b].distance+4*d.squaredLength();
        if(crowd[a].chatting && crowd[b].chatting) score-=400;
        if(first.m_entityData.currentAbility==AbilitySit && second.m_entityData.currentAbility==AbilitySit) score-=120;
        matches.push_back({a,b,score});
    }
    std::sort(matches.begin(),matches.end(),[](const Match &a,const Match &b){return a.score<b.score;});
    for(size_t i=0;i<(std::min)(size_t(8),matches.size());++i) {
        Candidate a=crowd[matches[i].a], b=crowd[matches[i].b];
        if(!visible(w,*a.person,*b.person) || !visible(w,watcher,*a.person)) continue;
        unsigned key=mix(now ^ unsigned(w.m_generationSeed) ^ unsigned(a.person->m_id) ^ unsigned(b.person->m_id)*37u);
        if(key&1) std::swap(a,b);
        Subject subject=a.underground?street_exchange::Everyday:dayStory(w,a,b,mix(key+1));
        Lead place;
        int bearing=0, paces=0;
        unsigned flags=0;
        for(const Candidate *candidate:{&a,&b}) if(wollay::wardRole(*candidate->person)==wollay::Guard)
            flags|=wollay::wardActions(*candidate->person);
        int expeditionStory=-1;
        if(a.underground) {
            int look=-1,tier=0;
            town_depths::floorMusic(w,a.person->m_entityData.position,look,tier);
            const bool wounded=town_depths::roleOf(a.person->m_entityData.questZone[2])==town_depths::Wounded ||
                town_depths::roleOf(b.person->m_entityData.questZone[2])==town_depths::Wounded;
            expeditionStory=deepway_voices::scene(look,mix(key+3),wounded);
        } else if(flags&wollay::HasLoad) subject=street_exchange::Alarm;
        else if((flags&wollay::HasStock) && key%4==0) subject=street_exchange::AfterRaid;
        else if(mix(key+2)%100<62) {
            std::vector<Lead> leads;
            if(!leadsOf(w,*a.person,leads,false) && leadsOf(w,*b.person,leads,false)) std::swap(a,b);
            if(!leads.empty()) {
                place=leads[mix(key+3)%leads.size()];
                static constexpr Subject themes[]={street_exchange::Dungeon,street_exchange::Camp,street_exchange::Falls,
                    street_exchange::Port,street_exchange::Sky};
                subject=place.kind==Falls && place.detail ? street_exchange::HiddenFalls : themes[place.kind];
                const auto &from=a.person->m_entityData.position;
                const int dx=place.x-int(from[0]), dy=place.y-int(from[1]);
                bearing=legends::bearing(dx,-dy);
                paces=(std::max)(50,50*int((std::hypot(double(dx),double(dy))+25)/50));
            } else if(mix(key+4)%8==0) {
                const auto heard=legends::innReport(w,*a.person);
                if(heard.species>=0 && heard.species<6) {
                    subject=street_exchange::Legend; place.detail=heard.species;
                    bearing=legends::bearing(heard.dx,-heard.dy);
                }
            }
        }
        // 2.2.39 the Abyss (Abyss.h): now and then an ordinary exchange turns to the Scar under the Crown.
        // Far off, the way is only pointed; in the Crown it is the floor under them, and talked of more.
        if(!a.underground && place.kind<0 && subject!=street_exchange::Legend && subject!=street_exchange::Alarm &&
           subject!=street_exchange::AfterRaid && w.m_hasMarketWard && wollay::abyss::world(w)) {
            const auto mouth=wollay::crownWorld(wollay::crownPlan(w.m_generationSeed,true),0,0);
            const auto &from=a.person->m_entityData.position;
            const int dx=mouth.u-int(from[0]), dy=mouth.v-int(from[1]);
            const bool crown=(std::max)(std::abs(dx),std::abs(dy))<400;
            if(mix(key+6)%(crown?6u:16u)==0) {
                subject=crown?street_exchange::AbyssBelow:street_exchange::Abyss;
                if(!crown) bearing=legends::bearing(dx,-dy);
            }
        }
        // 2.2.40 the Endless Tower (EndlessTower.h): within about six kilometres an ordinary exchange now and then turns
        // to the needle on the skyline (a direction at most); within sight of it, to the tower itself.
        if(!a.underground && place.kind<0 && subject!=street_exchange::Legend && subject!=street_exchange::Alarm &&
           subject!=street_exchange::AfterRaid && subject!=street_exchange::Abyss && subject!=street_exchange::AbyssBelow &&
           w.m_hasMarketWard && endless_tower::world(w)) {
            const auto tower=endless_tower::site(w);
            const auto &from=a.person->m_entityData.position;
            const int dx=tower.x-int(from[0]), dy=tower.y-int(from[1]);
            const int reach=(std::max)(std::abs(dx),std::abs(dy));
            if(tower.on && reach<6000 && mix(key+7)%(reach<2600?10u:22u)==0) {
                subject=reach<2600?street_exchange::TowerNear:street_exchange::Tower;
                if(reach>=2600) bearing=legends::bearing(dx,-dy);
            }
        }
        const auto story=expeditionStory>=0?street_exchange::Count+expeditionStory:script(subject,mix(key+5));
        const auto duration=street_exchange::Duration;
        talkhold::pair(*a.person,*b.person,duration+750);
        a.person->m_nextStreetTalk=b.person->m_nextStreetTalk=now+duration+150000u;
        ServerUpdates::ScarPassage cue{};
        cue.worldSeed=w.getSeed(); cue.reply=street_exchange::Begin;
        cue.deepest=a.person->m_id; cue.anchor=b.person->m_id;
        cue.move=story; cue.layer=place.kind; cue.archiveDone=place.detail;
        cue.discoveries=unsigned(bearing); cue.depth=paces;
        for(Creature *p:players) if(p && p->m_entityData.hp>0 && closeBy(*p,*a.person,26.f,8.f) &&
                (p==&watcher || visible(w,*p,*a.person))) {
            cue.player=p->m_id; out.scarPassages.push_back(cue);
            p->m_nextStreetTalk=now+duration+4000u+key%5000u;
        }
        break;
    }
}
void step(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    for(Creature *p:players) if(p && p->m_entityData.hp>0 && p->m_entityData.hostilityType==HostilityPlayer)
        start(w,*p,players,out);
}
}
