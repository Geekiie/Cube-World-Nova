// A leashed floor keeper's answer to a traveler who strikes it from beyond its hollow
// (included by TownDepths.cpp inside namespace town_depths, before campTruce).
//
// The leash keeps a keeper from hunting the whole floor, but an attacker outside the
// hollow must not be able to shoot it for free. A struck keeper is roused against that
// attacker for QuarryMs after each blow:
//  - within ChaseRadius of its post it leaves the hollow and fights as usual (native
//    pursuit, its telegraphed ground strokes and contact rules);
//  - an attacker in line of sight beyond its strokes, up to AnswerRange from its post, draws
//    a slow telegraphed bolt: a rising glow and a low cast note for BoltWindupMs, then
//    a bolt at BoltSpeed blocks/s that a dodge roll or cover avoids, every BoltPeriodMs;
//  - past ChaseRadius it turns back. Once nothing roused it for CalmMs and no traveler holds
//    its attention, it walks home (folding back onto its post in a burst of embers if
//    the way back stays blocked for HomeStuckMs) and mends RegenPerSecond of its health each second.
// 2.2.8 town lands (rev-7 underlands): the hollow is the keeper's whole range round its den
// (Grid::territory); it hunts anywhere in it, chases 10 past its edge, falls back to the
// den once per fight below 30% health, and its idle life is KeeperRange.inl.
// 2.2.18 (the player: "Their agro range is also super fucking bad, there are so many times during the fight that they
// walk out of the area and regen full health ... If an enemy loses aggro, instead of instantly getting full
// health, it should start slowly regenerating health"): a keeper never leaves its arena and never drops a fight
// while the traveler is still in it or near its edge (within 30 blocks of where it stops chasing): past the edge
// it turns back and holds it, facing the traveler. It no longer falls back to its den when hurt. Chases reach
// further (40, a ranging keeper its range + 22), and once the fight is really over it mends 2 % a second after
// 5 s (Alpha's instant full heal is gone, WorldUpdate / FoeTelegraph.h tell::mend).
namespace {
constexpr int QuarryMs=30000,CalmMs=5000,BoltWindupMs=1100,BoltPeriodMs=3800,HomeStuckMs=7000;
constexpr float ChaseRadius=40.f,AnswerRange=60.f,BoltNear=13.f,BoltSpeed=17.f,RegenPerSecond=.02f;
constexpr float EdgeHold=30.f; // a traveler this far past the chase edge still holds the fight
float flatDistance(const Point &a,const Point &b) {
    const plasma::Vector<3,float> d(a-b);
    return std::sqrt(d[0]*d[0]+d[1]*d[1]);
}
}
// 2.2.8: a keeper on a town land (rev-7 underlands) keeps a range round its den rather
// than a walled hollow: how far from the den it hunts (0 elsewhere).
int territoryOf(World &w,const plasma::Vector<3,int> &home,const Point &position) {
    if(!townSentinel(home[2]))return 0;
    const auto *z=w.zone(int(position[0])/256,int(position[1])/256);
    if(!z || !z->m_cavernLandscape || z->m_depthTownX!=home[0] || z->m_depthTownY!=home[1])return 0;
    const int f=floorOf(home[2]);
    if(f>=z->m_depthPlan.count)return 0;
    const auto plan=relief(*z,f);
    return plan.landscape?caverns::landscape::grid(plan,false).territory:0;
}
// 2 off the keeper's floor or town, 1 beyond its hollow (its range on a town land), 0 inside
// (or no walled floor).
int beyondHollow(World &w,const plasma::Vector<3,int> &home,const Point &p) {
    if(!w.m_livingGeography || !townSentinel(home[2]))return 0;
    const int f=floorOf(home[2]);
    const auto *zone=w.zone(int(p[0])/256,int(p[1])/256);
    if(!zone || zone->m_depthTownX!=home[0] || zone->m_depthTownY!=home[1] ||
       !zone->m_cavernRelief || f>=zone->m_depthPlan.count || elevationFloor(*zone,p)!=f)return 2;
    const auto plan=relief(*zone,f);
    const int u=(int(p[0])-home[0])*sign(f),v=int(p[1])-home[1];
    if(plan.landscape) {
        const auto &rock=caverns::landscape::grid(plan,false);
        const int range=rock.territory>0?rock.territory:rock.lairR+4;
        return !caverns::landscape::inLair(rock,u,v) && caverns::landscape::distanceToLair(rock,u,v)>range?1:0;
    }
    const auto &land=caverns::countryOf(plan);
    const auto floor=mine_country::column(land,u,v);
    return floor.region!=mine_country::Den && (land.depthY(v)<land.nodes[9].p.y-19 ||
           floor.region==mine_country::None)?1:0;
}
bool roused(World &w,const Creature &keeper,const Creature &visitor) {
    // A ranging keeper answers from anywhere in its range, so the reach runs from its den.
    const float reach=(std::max)(AnswerRange,float(territoryOf(w,keeper.m_entityData.questZone,keeper.m_entityData.origin))+24.f);
    return keeper.m_keeperQuarry!=0 && keeper.m_keeperQuarry==visitor.m_id && keeper.m_keeperQuarryMs>0 &&
           flatDistance(visitor.m_entityData.position,keeper.m_entityData.origin)<=reach;
}
void provoke(World &w,Creature &keeper,const Creature &attacker) {
    const auto &q=keeper.m_entityData.questZone;
    if(w.m_client || !w.m_livingGeography || !townSentinel(q[2]))return;
    const int side=attacker.m_entityData.hostilityType;
    if(side!=HostilityPlayer && side!=HostilityPet)return;
    keeper.m_keeperCalmMs=0;
    if(beyondHollow(w,q,attacker.m_entityData.position)!=1)return;
    keeper.m_keeperQuarry=attacker.m_id;
    keeper.m_keeperQuarryMs=QuarryMs;
}
int keeperBoltAbility(int mark) {return foe::bolt::keeper(mark)?guard::GroundPulse:0;}
bool keeperHomeward(World &w,Creature &keeper,int elapsed,ServerUpdates &out) {
    auto &e=keeper.m_entityData;
    if(w.m_client || !w.m_livingGeography || !townSentinel(e.questZone[2]) || e.hp<=0)return false;
    keeper.m_keeperCalmMs=(std::min)(60000,keeper.m_keeperCalmMs+elapsed);
    keeper.m_keeperQuarryMs=(std::max)(0,keeper.m_keeperQuarryMs-elapsed);
    Creature *quarry=keeper.m_keeperQuarry?w.creatureByID(keeper.m_keeperQuarry):nullptr;
    if(!keeper.m_keeperQuarryMs || !quarry || quarry->m_entityData.hp<=0 || !roused(w,keeper,*quarry)) {
        keeper.m_keeperQuarry=0;keeper.m_keeperQuarryMs=0;quarry=nullptr;
    }
    const float away=flatDistance(e.position,e.origin);
    // 2.2.8: on a town land the keeper ranges over its territory round the den (its origin):
    // it chases a little past the edge (2.2.18: and holds that edge; it no longer falls back to its
    // den when hurt), holds where it stands (not at a post) to answer a traveler beyond reach, and takes longer
    // over the walk home before folding back.
    const int range=territoryOf(w,e.questZone,e.origin);
    const float chase=range>0?float(range)+22.f:ChaseRadius;
    const int homeStuck=range>0?24000:HomeStuckMs;
    auto standDown=[&]{
        keeper.m_aggro.clear();keeper.m_hitCounts.clear();keeper.m_opponentId=0;keeper.clearPath();
        if(e.currentAbility!=AbilityNone && e.timeSinceAbility>keeper.attackDuration())e.currentAbility=AbilityNone;
    };
    if(!keeper.m_keeperReturning) {
        // Too far from its post, or out of its hollow with no traveler left to answer.
        bool wanted=false;
        const Creature *held=nullptr;
        for(const auto &mark:keeper.m_aggro) {
            const auto *other=w.creatureByID(mark.first);
            if(!other || other->m_entityData.hp<=0 || mark.second<=0.f)continue;
            const int where=beyondHollow(w,e.questZone,other->m_entityData.position);
            if(where==0 || roused(w,keeper,*other)) {wanted=true;held=other;break;}
            // 2.2.18: just past the edge, on its own floor, a traveler still holds the fight.
            if(where==1 && flatDistance(other->m_entityData.position,e.origin)<=chase+EdgeHold) {wanted=true;held=other;}
        }
        if(away>chase && wanted && held) {
            // 2.2.18: at the edge of its arena it turns back in, facing the traveler; the fight stays on.
            keeper.clearPath();
            plasma::Vector<3,float> toward(e.origin-e.position);toward[2]=0;
            const float length=std::sqrt(toward.squaredLength());
            if(length>.01f)toward*=1.f/length;
            e.acceleration=toward*36.f;
            const plasma::Vector<3,float> look(held->m_entityData.position-e.position);
            if(look[0]*look[0]+look[1]*look[1]>.01f)
                e.rotation[2]=std::atan2(-look[0],look[1])*57.29577951f;
            return true;
        } else if(away>chase || (away>4.f && !quarry && !wanted &&
           beyondHollow(w,e.questZone,e.position)!=0)) {
            keeper.m_keeperReturning=true;keeper.m_keeperVolley=0;standDown();
        } else if(quarry && flatDistance(quarry->m_entityData.position,e.origin)>chase+4.f) {
            // Beyond pursuit: keep to the post (ranging: where it stands) and answer with the bolt alone.
            if(away>3.f && range<=0){keeper.m_keeperReturning=true;standDown();}
            else {
                standDown();
                e.acceleration={0,0,0};
                const plasma::Vector<3,float> look(quarry->m_entityData.position-e.position);
                if(look[0]*look[0]+look[1]*look[1]>.01f)
                    e.rotation[2]=std::atan2(-look[0],look[1])*57.29577951f;
                return true;
            }
        }
    }
    if(keeper.m_keeperReturning) {
        standDown();
        if(away<=3.f) {
            keeper.m_keeperReturning=false;keeper.m_keeperVolley=0;e.acceleration={0,0,0};
        } else {
            // While walking home the bolt clock counts how long the way back has taken.
            keeper.m_keeperVolley+=elapsed;
            if(keeper.m_keeperVolley>homeStuck) {
                // The way back is walled off: it folds back onto its own post in a burst of embers.
                Point seat;
                if(!sentinelLanding(w,e.questZone,e.appearance.size,e.origin,seat))seat=e.origin;
                for(const Point &at:{e.position,seat}) {
                    ServerUpdates::ParticlePacket fold;
                    fold.position=at;fold.acceleration={0,0,1.4f};fold.color={1.f,.62f,.28f,.85f};
                    fold.count=14;fold.size=.26f;fold.type=ParticleGlow;fold.spread=e.appearance.size[0]*.45f;
                    out.particles.push_back(fold);
                }
                e.position=seat;e.velocity={0,0,0};e.acceleration={0,0,0};
                keeper.m_keeperReturning=false;keeper.m_keeperVolley=0;
            } else {
                plasma::Vector<3,float> toward(e.origin-e.position);toward[2]=0;
                const float length=std::sqrt(toward.squaredLength());
                if(length>.01f)toward*=1.f/length;
                e.acceleration=toward*40.f;
                e.rotation[2]=std::atan2(-toward[0],toward[1])*57.29577951f;
            }
            return true;
        }
    }
    // Mending: nobody has hurt it for a while and nobody holds its attention.
    if(keeper.m_keeperCalmMs>=CalmMs && keeper.m_aggro.empty() && !quarry)keeper.m_keeperRetreated=false;
    if(keeper.m_keeperCalmMs>=CalmMs && keeper.m_aggro.empty() && !quarry && e.hp<keeper.maxHP())
        e.hp=(std::min)(keeper.maxHP(),e.hp+keeper.maxHP()*RegenPerSecond*elapsed*.001f);
    return false;
}
void keeperAnswer(World &w,Creature &keeper,int elapsed,ServerUpdates &out) {
    auto &e=keeper.m_entityData;
    // 2.2.18: a stunned keeper (a parry knockdown, a broken guard) casts nothing until it recovers.
    if(w.m_client || !w.m_livingGeography || e.hp<=0 || !keeper.m_keeperQuarryMs || keeper.m_keeperReturning ||
       e.stunTime>0) {
        keeper.m_keeperVolley=0;return;
    }
    Creature *quarry=w.creatureByID(keeper.m_keeperQuarry);
    if(!quarry || quarry->m_entityData.hp<=0) {keeper.m_keeperVolley=0;return;}
    const Point from=keeper.sightPosition(),to=quarry->sightPosition();
    const float reach=flatDistance(from,to);
    if(reach<BoltNear || reach>AnswerRange+8.f || !w.inRange(from,to,false,AnswerRange+12.f)) {
        keeper.m_keeperVolley=0;return;
    }
    const int before=keeper.m_keeperVolley,after=before+elapsed;
    keeper.m_keeperVolley=after>=BoltPeriodMs?0:after;
    const plasma::Vector<3,float> look(to-from);
    e.rotation[2]=std::atan2(-look[0],look[1])*57.29577951f;
    if(before>=BoltWindupMs) return;
    int material=foe::bolt::source(w,keeper);
    if(!material) {
        // Named keepers without a material epithet take the colour of their actual gallery.
        const auto *zone=w.zone(int(from[0])/256,int(from[1])/256);
        const int floor=floorOf(e.questZone[2]);
        plasma::Vector<3,float> pigment{.91f,.58f,.28f};
        if(zone && floor>=0 && floor<zone->m_depthPlan.count) {
            const auto &paint=paletteOf(relief(*zone,floor)).glow;
            for(int i=0;i<3;++i) pigment[i]=float(paint[i])/255.f;
        }
        material=foe::bolt::pack(pigment,foe::bolt::Magic);
    }
    const auto ink=foe::bolt::rgb(material);
    if(before==0) {
        tell::bodyMotion(&out,keeper,foe::bolt::surface(material)==foe::bolt::Mineral?tell::HurlStone:
                                  foe::bolt::surface(material)==foe::bolt::Liquid?tell::SpitGlob:tell::Channel,BoltWindupMs);
        ServerUpdates::SoundPacket note;
        note.position=plasma::Vector<3,float>(from);note.sound=SoundMagic02;note.pitch=.62f;note.volume=.9f;
        out.sounds.push_back(note);
    }
    if (before < BoltWindupMs-tell::FlashLeadMs && after >= BoltWindupMs-tell::FlashLeadMs)
        tell::flashBody(&out,keeper,w.getClock());
    if(after<BoltWindupMs && before/150!=after/150) {
        ServerUpdates::ParticlePacket glow;
        glow.position=from;glow.acceleration={0,0,1.1f};
        glow.color={ink[0],ink[1],ink[2],.9f};glow.count=1;glow.size=.1f+.08f*float(after)/BoltWindupMs;
        glow.type=ParticleGlow;glow.spread=e.appearance.size[0]*.35f;
        out.particles.push_back(glow);
    }
    if(before<BoltWindupMs && after>=BoltWindupMs) {
        BulletPacket bolt;
        bolt.ownerId=keeper.m_id;bolt.home=e.spawnSlot;bolt.position=from;
        bolt.projectileType=ProjectileMagic;bolt.element=ElementFire;bolt.powered=0;
        bolt.velocity=look*(BoltSpeed/(std::max)(.01f,std::sqrt(look.squaredLength())));
        bolt.damage=keeper.attackPower()*1.25f;bolt.knockback=.6f;
        bolt.sizeInBlocks=.45f;bolt.visualSize=2.2f;bolt.unused38=material | foe::bolt::KeeperBit;
        w.m_projectiles.push_back(bolt);
        out.projectiles.push_back(bolt);
        ServerUpdates::SoundPacket cast;
        cast.position=plasma::Vector<3,float>(from);cast.sound=foe::bolt::surface(material)==foe::bolt::Mineral?SoundArrowDestroy:
            foe::bolt::surface(material)==foe::bolt::Liquid?SoundDrop:SoundMagic02;cast.pitch=.8f;
        out.sounds.push_back(cast);
    }
}
