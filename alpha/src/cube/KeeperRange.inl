// 2.2.8: the floor keeper's life on a town land (included by TownDepths.cpp, after
// KeeperAnswer.inl, inside namespace town_depths). Revision-7 underlands only.
//
// The keeper no longer stands in a walled arena. It keeps a range round its den
// (Grid::territory, Grid::haunt, CavernLandscape.inl) and, while nobody holds its
// attention, lives in it: it walks between its favourite places (the water where it
// drinks, a high lookout, the mouth of the trail that leads in), lingers at each, and
// at the end of a round goes back to its den and sleeps (the native Zzz pose). It hears
// a traveler fighting or moving close within its range and comes to look; it notices and
// hunts any traveler in its range (native CombatBehavior, acquisition 26 blocks; the
// leash in KeeperAnswer.inl lets it hunt anywhere in that range). After it loses its
// quarry it goes back to its den. A sleeping keeper wakes when struck, when a traveler
// comes close (closer when sneaking) or when its sleep runs out.
//
// Host only (behaviours run where creatures are simulated). The state lives in the
// behaviour; nothing is saved. Cost: the native combat scan, plus one player scan every
// 1.5 s and one grid lookup when a new place is chosen.
namespace {
constexpr float KeeperNotice=26.f,KeeperHearFight=48.f,KeeperHearStep=20.f;
// Where a town keeper's places are: local (u,v) to world blocks.
struct KeeperLand {
    int haunts=0,territory=0,dir=1,townX=0,townY=0,bed=0;
    caverns::landscape::Spot haunt[4]{};
    int ground[4]{};
    int denX=0,denY=0;
};
bool keeperLand(World &w,const plasma::Vector<3,int> &home,const Point &origin,KeeperLand &land) {
    if(!townSentinel(home[2]))return false;
    const auto *z=w.zone(int(origin[0])/256,int(origin[1])/256);
    if(!z || !z->m_cavernLandscape || z->m_depthTownX!=home[0] || z->m_depthTownY!=home[1])return false;
    const int f=floorOf(home[2]);
    if(f>=z->m_depthPlan.count)return false;
    const auto plan=relief(*z,f);
    if(!plan.landscape)return false;
    const auto &G=caverns::landscape::grid(plan,false);
    if(G.territory<=0 || G.haunts<=0)return false;
    land.haunts=G.haunts;land.territory=G.territory;land.dir=sign(f);
    land.townX=home[0];land.townY=home[1];land.bed=base(*z,f);
    land.denX=G.lairX;land.denY=G.lairY;
    for(int i=0;i<G.haunts;++i){land.haunt[i]=G.haunt[i];land.ground[i]=G.at(G.haunt[i].x,G.haunt[i].y).ground;}
    return true;
}
plasma::Vector<3,Fixed> keeperPlace(const KeeperLand &land,int i) {
    const auto &h=land.haunt[i];
    return {Fixed(land.townX+land.dir*h.x)+.5f,Fixed(land.townY+h.y)+.5f,Fixed(land.bed+land.ground[i]+1)};
}
// The keeper hears a recent swing or a real stride. Holding a pose is quiet.
float keeperNoise(const Creature::EntityData &e) {
    const int ability=e.currentAbility;
    const bool blow=(ability>=AbilityRightSlash && ability<=AbilityDashRight &&
                     ability!=AbilityBlock && ability!=AbilityShellBlock &&
                     ability!=AbilityChargeBoomerang && ability!=AbilityChargedShot &&
                     ability!=AbilityChargeFireball) ||
                    (ability>=AbilityCyclone && ability<=AbilityShuriken) ||
                    ability==AbilityBlockStrike || ability==AbilityThrowRock ||
                    (ability>=AbilityAssassinate && ability<=AbilityShadowBind);
    if(blow && e.timeSinceAbility<1800)return KeeperHearFight;
    if(ability==AbilitySit || ability==AbilitySleep || ability==AbilitySailBoat ||
       !(e.flags&((1u<<CreatureFlagOnGround)|(1u<<CreatureFlagInWater))))return 0.f;
    const float speed2=e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1];
    if(speed2<.55f*.55f)return 0.f;
    if(ability==AbilitySneak)return 6.f;
    if(e.flags&(1u<<CreatureFlagInWater))return 12.f;
    return speed2>16.f?KeeperHearStep:12.f;
}
bool keeperArrived(const Creature::EntityData &e,const Point &goal) {
    const auto feet=e.position-Point(0,0,e.appearance.size[2]*.5f);
    return flatDistance(feet,goal)<4.5f && std::abs(float(feet[2]-goal[2]))<3.5f;
}
// A shore in the cave plan can change after generation. Find a drink at the bank as it exists now.
bool keeperDrink(World &w,Creature &c,ServerUpdates *out) {
    auto &e=c.m_entityData;
    const int x=int(e.position[0]),y=int(e.position[1]);
    const int foot=int(std::floor(float(e.position[2]-Fixed(e.appearance.size[2]*.5f))));
    const float reach=std::clamp(e.appearance.size[0]*.65f+1.5f,2.f,5.f);
    const int r=int(std::ceil(reach));
    float best=reach*reach;
    Point water;
    bool found=false;
    for(int by=y-r;by<=y+r;++by)for(int bx=x-r;bx<=x+r;++bx) {
        const float dx=float(Fixed(bx)+.5f-e.position[0]),dy=float(Fixed(by)+.5f-e.position[1]);
        const float d=dx*dx+dy*dy;
        if(d>=best)continue;
        for(int z=foot;z>=foot-3;--z) {
            if(w.getBlock(bx,by,z,nullptr).blockType()!=BlockWater ||
               w.getBlock(bx,by,z+1,nullptr).blockType()!=BlockAir)continue;
            const Point surface(Fixed(bx)+.5f,Fixed(by)+.5f,Fixed(z+1)+.06f);
            if(w.inRange(c.sightPosition(),surface,false,e.appearance.size[2]+reach+4.f)) {
                found=true;water=surface;best=d;
            }
            break;
        }
    }
    if(!found)return false;
    const auto facing=plasma::Vector<3,float>(water-e.position);
    if(facing[0]*facing[0]+facing[1]*facing[1]>.05f)
        e.rotation[2]=std::atan2(-facing[0],facing[1])*57.29577951f;
    if(out) {
        ServerUpdates::ParticlePacket splash{};
        splash.position=water;splash.acceleration={0,0,-2.f};splash.color={.55f,.72f,.86f,.8f};
        splash.count=4;splash.size=.09f;splash.spread=.35f;splash.type=ParticleLitCube;
        out->particles.push_back(splash);
    }
    return true;
}
class KeeperRange : public Behavior {
public:
    enum Phase {Choose,Walk,Linger,Sleep,Look};
    CombatBehavior combat{KeeperNotice};
    int phase=Choose,place=0,legs=0,walkTimer=0,walkNext=0,walkMs=0,linger=0,listen=0,pulse=0;
    float sleptHp=0.f,lastHp=-1.f;
    int warn=0;long long warned=0;
    bool fought=false;
    plasma::Vector<3,Fixed> goal;
    Behavior *clone() override {return new KeeperRange;}
    void head(Creature &c,const plasma::Vector<3,Fixed> &to,int ms) {
        goal=to;phase=Walk;walkTimer=0;walkNext=0;walkMs=ms;c.clearPath();
    }
    void wake(Creature &c) {
        auto &e=c.m_entityData;
        if(e.currentAbility==AbilitySleep){e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
        phase=Choose;
    }
    Creature *listenFor(World &w,Creature &c,const KeeperLand &land,bool sleeping) {
        const auto &e=c.m_entityData;
        Creature *best=nullptr;
        float nearest=KeeperHearFight+1.f;
        for(const auto &entry:w.m_creatures) {
            Creature *other=entry.second;
            if(!other || other==&c)continue;
            const auto &o=other->m_entityData;
            if(o.hostilityType!=HostilityPlayer || o.hp<=0)continue;
            const float distance=plasma::Vector<3,float>(o.position-e.position).length();
            const float noise=keeperNoise(o);
            const float reach=sleeping?(std::max)(e.appearance.size[0]*.5f+1.f,noise*.55f):noise;
            if(distance>=reach || distance>=nearest || flatDistance(o.position,e.origin)>land.territory ||
               beyondHollow(w,e.questZone,o.position)!=0)continue;
            // An adjoining passage muffles a disturbance. A different floor is outside the range.
            if(!w.inRange(c.sightPosition(),other->sightPosition(),false,reach+4.f) &&
               (noise<=0.f || distance>=reach*.38f))continue;
            best=other;nearest=distance;
        }
        return best;
    }
    bool Update(Creature *creature,World *world,int elapsed,ServerUpdates *updates) override {
        Creature &c=*creature;World &w=*world;
        auto &e=c.m_entityData;
        if(e.hp<=0)return false;
        KeeperLand land;
        const bool ranging=keeperLand(w,e.questZone,e.origin,land);
        if(phase==Sleep) {
            listen-=elapsed;linger-=elapsed;
            bool woken=e.hp<sleptHp-.5f || !c.m_aggro.empty() || c.m_keeperQuarryMs>0 || linger<=0 || !ranging;
            if(!woken && listen<=0) {
                listen=500;
                woken=listenFor(w,c,land,true)!=nullptr;
            }
            if(!woken) {
                e.acceleration={0,0,0};
                if(e.currentAbility!=AbilitySleep){e.currentAbility=AbilitySleep;e.timeSinceAbility=0;}
                return true;
            }
            wake(c);
        }
        const bool struck=lastHp>=0.f && e.hp<lastHp-.5f;
        lastHp=e.hp;
        if(warn>0) {
            // The warning: it stops, faces the traveler and roars before it comes on.
            Creature *target=w.creatureByID(warned);
            warn=struck || !target || target->m_entityData.hp<=0?0:warn-elapsed;
            if(warn>0) {
                e.acceleration={0,0,0};
                const plasma::Vector<3,float> look(target->m_entityData.position-e.position);
                if(look[0]*look[0]+look[1]*look[1]>.01f)e.rotation[2]=std::atan2(-look[0],look[1])*57.29577951f;
                return true;
            }
        }
        const long long before=c.m_aggro.empty()?0:c.maxAggroTarget();
        if(combat.Update(creature,world,elapsed,updates)) {
            if(!c.m_aggro.empty() || c.m_keeperReturning || c.m_keeperQuarryMs>0)fought=true;
            if(phase==Sleep)wake(c);
            // It has just noticed a traveler it was not already fighting, and nobody struck it.
            const long long now=c.m_aggro.empty()?0:c.maxAggroTarget();
            Creature *noticed=now && now!=before && now!=warned?w.creatureByID(now):nullptr;
            if(noticed && noticed->m_entityData.hostilityType==HostilityPlayer && !struck && !c.m_keeperReturning) {
                warned=now;warn=1100;
                e.acceleration={0,0,0};c.clearPath();
                if(e.currentAbility!=AbilityNone && e.timeSinceAbility>c.attackDuration())e.currentAbility=AbilityNone;
                if(updates) {
                    // A stamp: dust kicked up round its feet. 2.2.14: silent, as Alpha's
                    // creatures are; the pitched-down monster groan (a roar here and a
                    // growl when it heard a traveler) is gone (FEEDBACK 11).
                    ServerUpdates::ParticlePacket dust;
                    dust.position=e.position-plasma::Vector<3,Fixed>(0.f,0.f,e.appearance.size[2]*.45f);
                    dust.acceleration={0,0,1.2f};dust.color={.55f,.5f,.45f,.8f};dust.count=16;dust.size=.22f;
                    dust.spread=e.appearance.size[0]*.7f;dust.type=ParticleLitCube;
                    updates->particles.push_back(dust);
                }
            }
            return true;
        }
        if(c.m_aggro.empty())warned=0;
        if(!ranging)return false;
        if(fought) {
            // The quarry is gone: back to the den.
            fought=false;legs=0;place=0;head(c,keeperPlace(land,0),40000);
        }
        listen-=elapsed;
        if(listen<=0 && phase!=Look) {
            listen=1500;
            if(Creature *noise=listenFor(w,c,land,false)) {
                // Something moving or fighting in its range: it comes to look.
                head(c,noise->m_entityData.position,15000);phase=Look;
            }
        }
        switch(phase) {
        case Choose: {
            // A round: two or three of its places, then home to sleep.
            if(legs>=2+int(unsigned(c.m_id)%2u) || land.haunts<2) {
                legs=0;place=0;head(c,keeperPlace(land,0),40000);break;
            }
            int next=1+rand()%(land.haunts-1);
            if(next==place && land.haunts>2)next=1+(next%(land.haunts-1));
            place=next;++legs;head(c,keeperPlace(land,place),30000);
            break;
        }
        case Walk: case Look: {
            walkMs-=elapsed;
            const bool walking=WalkPathBehavior::advance(creature,world,elapsed,&goal,1,walkNext,walkTimer,2.5f);
            if(walking && walkMs>0)return true;
            e.acceleration={0,0,0};c.clearPath();
            if(phase==Look){phase=Linger;linger=4000+rand()%3000;pulse=0;place=-1;break;}
            if(!keeperArrived(e,goal)) {
                // WalkPathBehavior can also finish when it cannot reach a point.
                phase=Linger;linger=1800;place=-1;pulse=0;break;
            }
            phase=Linger;pulse=0;
            const int kind=place>=0 && place<land.haunts?land.haunt[place].kind:caverns::landscape::MouthHaunt;
            if(kind==caverns::landscape::DenHaunt && flatDistance(e.position,keeperPlace(land,0))<8.f) {
                // Home: it lies down in the back of its den for a minute or so.
                phase=Sleep;linger=45000+rand()%45000;listen=2000;sleptHp=e.hp;
                e.currentAbility=AbilitySleep;e.timeSinceAbility=0;
                return true;
            }
            linger=kind==caverns::landscape::WaterHaunt?9000+rand()%6000:
                   kind==caverns::landscape::LookoutHaunt?10000+rand()%8000:6000+rand()%4000;
            break;
        }
        case Linger: {
            linger-=elapsed;pulse-=elapsed;
            e.acceleration={0,0,0};
            const int kind=place>=0 && place<land.haunts?land.haunt[place].kind:-1;
            if(kind==caverns::landscape::LookoutHaunt || kind<0) {
                // It looks out over its range, turning slowly.
                e.rotation[2]+=float(elapsed)*.012f*((unsigned(c.m_id)&1u)?1.f:-1.f);
            } else if(kind==caverns::landscape::WaterHaunt && pulse<=0) {
                pulse=2600;
                keeperDrink(w,c,updates);
            }
            if(linger<=0)phase=Choose;
            break;
        }
        default:phase=Choose;break;
        }
        return true;
    }
};
}
