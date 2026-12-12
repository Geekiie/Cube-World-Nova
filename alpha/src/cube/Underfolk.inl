// 2.2.6 underlands (included by TownDepths.cpp after GalleryShift.inl, inside
// namespace town_depths). The people of the first floor's settlement walk their
// rounds between home, work, the market and the inn; expedition parties on every
// floor walk between the land's camps and its far chambers, fight whatever they
// meet on the way and sit at the camp fire between legs.
namespace underfolk {
namespace L=caverns::landscape;
// A walking point on a floor, local x,y to world, on the land's own ground.
inline bool groundPoint(const Zone &z,int floor,const caverns::Plan &p,int x,int y,Point &out) {
    const auto c=caverns::townColumn(p,x,y);
    if(!c.open || c.water>c.ground)return false;
    out={Fixed(ax(z,floor,x))+.5f,Fixed(z.m_depthTownY+y)+.5f,Fixed(base(z,floor)+c.ground+1)};
    return true;
}
// The player near enough to talk to: the walker stops and turns to face them.
inline bool attend(Creature *person,World *world) {
    auto &e=person->m_entityData;
    Creature *guest=nullptr;
    float nearest=9.f;
    for(const auto &entry:world->m_creatures) {
        auto *other=entry.second;
        if(!other || other->m_entityData.hostilityType!=HostilityPlayer || other->m_entityData.hp<=0)continue;
        const auto offset=plasma::Vector<3,float>(other->m_entityData.position-e.position);
        if(offset.squaredLength()>=nearest)continue;
        nearest=offset.squaredLength();guest=other;
    }
    if(!guest)return false;
    person->clearPath();e.acceleration={0,0,0};
    e.binaryToggles.faceAim=1;e.attackRotation=guest->m_entityData.position-e.position;
    return true;
}
// 2.2.8: why they stood still. Each resident's round was four stops (home, work, market, inn)
// 40-120 blocks apart and each party leg ~30 blocks, handed straight to the block A* search,
// which gives up beyond 500 open nodes. Round the settlement's houses, ridges and pools it
// often did: the walker kept its spot and asked again next update. A stop in a zone not yet
// loaded returned without moving on, so that walker never went anywhere again. Every arrival
// also waited 2-6 s, and the parties sat 40-70 s for each walk.
// Now each leg is found once on the land's own grid (dry, headroom, steps of one, round the
// buildings) and laid as points 6 blocks apart; the walker passes through those without
// stopping, pauses only at its real stops, and steps on to the next point when it makes no
// headway for 7 s.
inline bool dry(const L::Cell &c) {
    return (c.flags&L::Open) && !(c.flags&(L::Wet|L::Lair)) && c.roof-c.ground>=4;
}
class Walkway {
public:
    Walkway(const L::Grid &grid,int ax,int ay,int bx,int by,int margin):G(grid) {
        x0=std::max(G.x0,std::min(ax,bx)-margin);y0=std::max(G.y0,std::min(ay,by)-margin);
        const int x1=std::min(G.x0+G.w-1,std::max(ax,bx)+margin),y1=std::min(G.y0+G.h-1,std::max(ay,by)+margin);
        w=std::max(0,x1-x0+1);h=std::max(0,y1-y0+1);
        blocked.assign(std::size_t(w)*std::size_t(h),0);
        for(const auto &m:G.marks) {
            if(m.kind==L::Leavings)continue;
            const int hx=m.radius,hy=m.kind>=L::House?m.stalk:m.radius;
            if(m.x+hx<x0 || m.x-hx>=x0+w || m.y+hy<y0 || m.y-hy>=y0+h)continue;
            for(int y=m.y-hy;y<=m.y+hy;++y)for(int x=m.x-hx;x<=m.x+hx;++x)
                if(inside(x,y))blocked[index(x,y)]=1;
        }
    }
    bool inside(int x,int y)const{return x>=x0 && y>=y0 && x<x0+w && y<y0+h;}
    std::size_t index(int x,int y)const{return std::size_t(y-y0)*std::size_t(w)+std::size_t(x-x0);}
    bool open(int x,int y)const{return inside(x,y) && !blocked[index(x,y)] && dry(G.at(x,y));}
    // The nearest open cell within five blocks (a camp's fire, a stall's counter).
    bool settle(int &x,int &y)const {
        for(int r=0;r<=5;++r)for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx) {
            if(std::max(std::abs(dx),std::abs(dy))!=r || !open(x+dx,y+dy))continue;
            x+=dx;y+=dy;return true;
        }
        return false;
    }
    // A walk of open cells from a to b (both settled), as points `spacing` apart.
    bool find(int ax,int ay,int bx,int by,int spacing,std::vector<std::pair<int,int>> &out)const {
        if(!open(ax,ay) || !open(bx,by))return false;
        std::vector<int> from(std::size_t(w)*std::size_t(h),-1);
        std::vector<int> queue;queue.reserve(4096);
        const int start=int(index(ax,ay)),goal=int(index(bx,by));
        from[std::size_t(start)]=start;queue.push_back(start);
        constexpr int steps[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
        bool reached=start==goal;
        for(std::size_t q=0;q<queue.size() && !reached;++q) {
            const int c=queue[q],cx=x0+c%w,cy=y0+c/w;
            const auto &here=G.at(cx,cy);
            for(int k=0;k<8;++k) {
                const int nx=cx+steps[k][0],ny=cy+steps[k][1];
                if(!open(nx,ny))continue;
                const int n=int(index(nx,ny));
                if(from[std::size_t(n)]>=0)continue;
                const auto &there=G.at(nx,ny);
                if(std::abs(int(there.ground)-int(here.ground))>1 || there.roof-here.ground<4 || here.roof-there.ground<4)continue;
                // A diagonal step needs both sides open (no corner cutting round a wall).
                if(k>=4 && (!open(cx+steps[k][0],cy) || !open(cx,cy+steps[k][1])))continue;
                from[std::size_t(n)]=c;queue.push_back(n);
                if(n==goal){reached=true;break;}
            }
        }
        if(!reached)return false;
        std::vector<int> chain;
        for(int c=goal;c!=start;c=from[std::size_t(c)])chain.push_back(c);
        std::reverse(chain.begin(),chain.end());
        for(std::size_t i=0;i<chain.size();++i)
            if((i+1)%std::size_t(spacing)==0 || i+1==chain.size())
                out.emplace_back(x0+chain[i]%w,y0+chain[i]/w);
        return true;
    }
private:
    const L::Grid &G;
    int x0=0,y0=0,w=0,h=0;
    std::vector<unsigned char> blocked;
};
// A walked round: points in order; pause (ms) is how long the walker stays at a point
// (0 passes through; negative sits for that long).
class Route {
public:
    std::vector<Point> points;
    std::vector<int> pause;
    int next=1,timer=0,hold=0,stall=0;
    float best=1e9f;
    bool sitting=false,busy=false;   // busy: a long stand at a work stop (bench, stall, lift)
    void add(const Point &p,int ms){points.push_back(p);pause.push_back(ms);}
    // One leg: from a to b on the grid, through points 6 apart; b keeps `ms`.
    void leg(const Zone &z,int floor,const caverns::Plan &plan,const L::Grid &G,int ax,int ay,int bx,int by,int ms) {
        std::vector<std::pair<int,int>> cells;
        Walkway way(G,ax,ay,bx,by,std::min(48,24+(std::abs(ax-bx)+std::abs(ay-by))/4));
        int sx=ax,sy=ay,tx=bx,ty=by;
        Point at;
        if(way.settle(sx,sy) && way.settle(tx,ty) && way.find(sx,sy,tx,ty,6,cells)) {
            for(std::size_t i=0;i<cells.size();++i)
                if(groundPoint(z,floor,plan,cells[i].first,cells[i].second,at))add(at,i+1==cells.size()?ms:0);
            return;
        }
        // No walk found: straight points 8 apart; the stall rule moves the walker on.
        const float dx=float(bx-ax),dy=float(by-ay);
        const int n=std::max(1,int(std::sqrt(dx*dx+dy*dy)/8.f));
        for(int k=1;k<=n;++k)
            if(groundPoint(z,floor,plan,ax+int(dx*float(k)/float(n)),ay+int(dy*float(k)/float(n)),at))add(at,k==n?ms:0);
    }
    void stand(Creature::EntityData &e) {
        if(sitting && e.currentAbility==AbilitySit){e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
        sitting=false;
    }
    bool walk(Creature *person,World *world,int elapsed,float radius) {
        auto &e=person->m_entityData;
        const int n=int(points.size());
        if(n<2)return false;
        if(hold>0) {
            hold=std::max(0,hold-elapsed);
            e.acceleration={0,0,0};
            if(sitting && e.currentAbility!=AbilitySit){e.currentAbility=AbilitySit;e.timeSinceAbility=0;}
            if(!hold)stand(e);
            return true;
        }
        stand(e);
        next=((next%n)+n)%n;
        const int before=next;
        WalkPathBehavior::advance(person,world,elapsed,points.data(),n,next,timer,radius);
        if(next!=before) {
            // Reached (or passed) a point: no native 2-6 s wait; only real stops pause.
            timer=0;best=1e9f;stall=0;
            const int ms=pause[std::size_t(before)];
            if(ms!=0) {
                const int spread=int(((unsigned(person->m_id)*2654435761u)>>20)%1000u);
                hold=std::abs(ms)+std::abs(ms)*spread/2500;
                sitting=ms<0;busy=ms>=10000;
                person->clearPath();e.acceleration={0,0,0};
            }
            return true;
        }
        const plasma::Vector<3,float> to(points[std::size_t(next)]-e.position);
        const float d=std::sqrt(to[0]*to[0]+to[1]*to[1]);
        if(d<best-.75f){best=d;stall=0;}
        else if((stall+=elapsed)>7000) {
            // No headway for 7 s (an unloaded zone, a blocked search): go on to the next point.
            next=(next+1)%n;best=1e9f;stall=0;timer=0;person->clearPath();e.acceleration={0,0,0};
        }
        return true;
    }
};
class TownRound : public Behavior {
public:
    Route route;
    Behavior *clone() override {return new TownRound(*this);}
    bool Update(Creature *person,World *world,int elapsed,ServerUpdates *out) override {
        auto &e=person->m_entityData;
        if(attend(person,world)){route.stand(e);return true;}
        e.binaryToggles.faceAim=0;
        const bool moving=route.walk(person,world,elapsed,1.3f);
        // 2.2.8: at a work stop they work: a few flecks every ~2 s (host only). 2.2.9: silent. The
        // tap was Alpha's crafting-window sound at a per-worker pitch, played every 2.1 s by every
        // worker in earshot, often through rock: the player heard "the crafting sound at varying pitches"
        // with nothing to tie it to.
        if(out && route.hold>0 && route.busy && !route.sitting) {
            beat+=elapsed;
            if(beat>=2100) {
                beat=0;
                const float yaw=e.rotation[2]*.0174533f;
                const Point hand=e.position+Point(-std::sin(yaw)*.45f,std::cos(yaw)*.45f,.35f);
                ServerUpdates::ParticlePacket flecks{};
                flecks.position=hand;flecks.acceleration={0,0,.65f};
                flecks.color={.72f,.62f,.48f,.45f};flecks.size=.065f;flecks.count=3;flecks.spread=.28f;
                out->particles.push_back(flecks);
            }
        } else beat=0;
        return moving;
    }
private:
    int beat=0;
};
// Patch 755 (the player: "Friendly npc's in the dungeon feel very useless. They sit at the campsites and don't do
// anything at all. If I'm fighting near them, they should come help"): a camp's healthy adventurers answer a
// fight near their fire the way a hired hand answers one beside its employer (guild::companyThreat). A foe that
// has set on a traveler or a traveler's companion within Reach of the fire, on the fire's own level, brings
// them out; they fight it with Alpha's own combat and whatever else is still on the traveler after it. They
// never go farther than Leash from the fire, give a foe up when they cannot get to it for ApartMs, and turn
// back under two fifths of their health. Back at the fire the camp's truce covers them again (campTruce), so
// nothing follows them home, and they sit down and mend. A floor keeper is the traveler's own fight.
namespace aid {
constexpr float Reach=34.f,Leash=46.f,Storey=11.f;
constexpr int ScanMs=450,ApartMs=14000,HomeMs=30000;
inline float flat(const Point &a,const Point &b) {
    const plasma::Vector<3,float> d(a-b);
    return std::sqrt(d[0]*d[0]+d[1]*d[1]);
}
inline bool travelerSide(World &w,long long id) {
    const auto *c=id?w.creatureByID(id):nullptr;
    if(!c || c->m_entityData.hp<=0)return false;
    if(c->m_entityData.hostilityType==HostilityPlayer)return true;
    // One of the camp who is already out there (nothing sets on an adventurer at the fire).
    if(c->m_entityData.hostilityType==HostilityFriendlyNpc)
        return marked(c->m_entityData.questZone[2]) && roleOf(c->m_entityData.questZone[2])==Adventurer;
    if(c->m_entityData.hostilityType!=HostilityPet)return false;
    const auto *owner=w.creatureByID(c->m_entityData.ownerId);
    return owner && owner->m_entityData.hostilityType==HostilityPlayer;
}
// A living foe within `reach` of the fire that is on a traveler, a traveler's companion or one of the camp.
inline bool pressing(World &w,Creature *foe,const Creature &helper,const Point &home,float reach) {
    if(!foe)return false;
    const auto &f=foe->m_entityData;
    if(f.hostilityType!=HostilityEnemy || f.hp<=0 || townSentinel(f.questZone[2]) || foe->m_combatAboveTravelers)return false;
    if(flat(f.position,home)>reach || std::abs(float(f.position[2]-home[2]))>Storey)return false;
    const long long quarry=foe->maxAggroTarget();
    return foe->m_opponentId==helper.m_id || quarry==helper.m_id ||
           travelerSide(w,foe->m_opponentId) || travelerSide(w,quarry);
}
// Patch 760 (the player: "When adventurers were fighting an enemy that targeted me, after the enemy lost aggro on me,
// they stopped attacking that enemy"): a foe they are already fighting stays their fight while it lives near the
// fire, whoever it is on now; they no longer walk off and leave it standing at their backs.
inline bool standing(const Creature *foe,const Point &home,float reach) {
    if(!foe)return false;
    const auto &f=foe->m_entityData;
    if(f.hostilityType!=HostilityEnemy || f.hp<=0 || townSentinel(f.questZone[2]) || foe->m_combatAboveTravelers)return false;
    return flat(f.position,home)<=reach && std::abs(float(f.position[2]-home[2]))<=Storey;
}
inline Creature *threat(World &w,Creature &helper,const Point &home) {
    Creature *best=nullptr;
    float nearest=1e12f;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!pressing(w,foe,helper,home,Reach))continue;
        const float gap=plasma::Vector<3,float>(foe->m_entityData.position-helper.m_entityData.position).squaredLength();
        if(gap<nearest){nearest=gap;best=foe;}
    }
    return best;
}
inline bool beside(World &w,const Creature &helper,float reach) {
    for(const auto &entry:w.m_creatures) {
        const auto *p=entry.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0)continue;
        if(plasma::Vector<3,float>(p->m_entityData.position-helper.m_entityData.position).squaredLength()<=reach*reach)return true;
    }
    return false;
}
// What they call out, to every traveler near enough to read it.
inline void call(World &w,const Creature &helper,ServerUpdates &out,int cue) {
    for(const auto &entry:w.m_creatures) {
        const auto *p=entry.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0)continue;
        if(plasma::Vector<3,float>(p->m_entityData.position-helper.m_entityData.position).squaredLength()>14.f*14.f)continue;
        ServerUpdates::ScarPassage e{};
        e.player=p->m_id;e.worldSeed=w.getSeed();e.reply=camp_aid::Reply;e.anchor=helper.m_id;e.move=cue;
        e.layer=int(((unsigned(helper.m_id)*2654435761u)^(unsigned(w.getClock())*40503u))>>9&0x7fffu);
        e.position=helper.m_entityData.position;
        out.scarPassages.push_back(e);
    }
}
}
class Expedition : public Behavior {
public:
    Route route;   // points[0] is beside the camp fire
    bool stay=false;   // a wounded party keeps to its fire until someone helps
    // Patch 755: out helping a traveler's fight, or walking back from one (lend).
    CombatBehavior fight{0.f};   // no notice of its own: it fights only what lend gives it
    long long quarry=0;
    bool helping=false,homing=false,greeted=false,mending=false;
    int scan=0,rest=0,apart=0,homeMs=0,homeTimer=0;
    Behavior *clone() override {return new Expedition(*this);}
    void leave(Creature *person,World *world,ServerUpdates *out,bool spent) {
        auto &e=person->m_entityData;
        helping=false;homing=true;homeMs=homeTimer=apart=0;quarry=0;
        rest=spent?20000:5000;
        if(spent)mending=true;
        person->m_aggro.clear();person->m_opponentId=0;person->clearPath();
        e.acceleration={0,0,0};e.binaryToggles.faceAim=0;e.binaryToggles.fastMovement=0;
        if(e.currentAbility!=AbilityDrink)e.currentAbility=AbilityNone;
        if(greeted)aid::call(*world,*person,*out,spent?camp_aid::Spent:camp_aid::Done);
        greeted=false;
    }
    // A helper held in talk (TalkHold.h: no behaviour runs then) still hears a fight at the fire. A grudge of
    // its own ends the talk at once, and lend takes it from there (town_depths::step, every update).
    void rouse(Creature &person,World &world,int elapsed) {
        auto &e=person.m_entityData;
        if(helping || e.hp<=0 || roleOf(e.questZone[2])!=Adventurer)return;
        rest=std::max(0,rest-elapsed);
        scan=std::max(0,scan-elapsed);
        if(scan>0)return;
        scan=aid::ScanMs;
        if(rest || mending || e.hp<person.maxHP()*.5f)return;
        if(auto *foe=aid::threat(world,person,e.origin)){person.m_aggro[foe->m_id]=1.f;scan=0;}
    }
    // True while the helper is out at a fight, walking home from one or mending after it.
    bool lend(Creature *person,World *world,int elapsed,ServerUpdates *out) {
        auto &e=person->m_entityData;
        if(!out || world->m_client || !world->m_livingGeography || e.hp<=0 || roleOf(e.questZone[2])!=Adventurer)return false;
        const Point home=e.origin;   // their own place at the fire (the spawn's)
        const float full=person->maxHP();
        rest=std::max(0,rest-elapsed);
        scan=std::max(0,scan-elapsed);
        if(helping) {
            Creature *foe=world->creatureByID(quarry);
            const bool spent=e.hp<full*.4f,strayed=aid::flat(e.position,home)>aid::Leash;
            bool held=!spent && !strayed && (aid::pressing(*world,foe,*person,home,aid::Leash+6.f) ||
                                             aid::standing(foe,home,aid::Leash+6.f)); // patch 760
            if(!held && !spent && !strayed && (foe=aid::threat(*world,*person,home))!=nullptr) {
                // That one is down or gone: whatever else is still on the traveler.
                quarry=foe->m_id;apart=0;held=true;
            }
            if(held) {
                const auto &there=foe->m_entityData.position;
                const float gap=plasma::Vector<3,float>(there-e.position).squaredLength();
                const bool ranged=e.classType==ClassRanger || e.classType==ClassMage;
                const bool engaged=gap<=8.f*8.f || (ranged && gap<=45.f*45.f && world->inRange(e.position,there,true,45.f));
                apart=engaged?0:apart+elapsed;
                if(apart>aid::ApartMs)held=false;
            }
            if(held) {
                auto &grudge=person->m_aggro[quarry];
                if(grudge<1.f)grudge=1.f;
                if(!greeted && aid::beside(*world,*person,11.f)){greeted=true;aid::call(*world,*person,*out,camp_aid::Joined);}
                fight.Update(person,world,elapsed,out);
                return true;
            }
            leave(person,world,out,spent);
        } else if(scan<=0) {
            scan=aid::ScanMs;
            if(!rest && !mending && e.hp>=full*.5f)if(auto *foe=aid::threat(*world,*person,home)) {
                helping=true;homing=false;greeted=false;quarry=foe->m_id;apart=0;
                route.stand(e);
                if(e.currentAbility==AbilitySit){e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
                person->clearPath();
                return true;
            }
            // Not going out: nobody at the fire holds a grudge (rouse may have left one).
            if(!person->m_aggro.empty()){person->m_aggro.clear();person->m_opponentId=0;}
        }
        if(homing) {
            if(aid::flat(e.position,home)>2.6f || std::abs(float(e.position[2]-home[2]))>5.f) {
                homeMs+=elapsed;
                // Half a minute without getting back, and no traveler there to see: they are at the fire.
                if(homeMs<aid::HomeMs || !WalkPathBehavior::unseen(world,e.position,40.f) || !WalkPathBehavior::unseen(world,home,40.f)) {
                    int next=0;
                    WalkPathBehavior::advance(person,world,elapsed,&home,1,next,homeTimer,2.f);
                    return true;
                }
                e.position=home;e.position[2]+=Fixed(e.appearance.size[2]*.5f+.1f);
                e.velocity={0,0,0};
            }
            homing=false;homeMs=homeTimer=0;
            person->clearPath();e.acceleration={0,0,0};
            route.timer=0;route.best=1e9f;route.stall=0;
            route.hold=std::max(route.hold,2500);route.sitting=true;
        }
        // Mending by the fire: Alpha's own soup for a worn fighter, a bowl at a time, until they are fit to
        // go out again.
        if(e.hp<full*.5f)mending=true;
        if(!mending)return false;
        if(e.hp>=full*.85f){mending=false;return false;}
        e.acceleration={0,0,0};
        if(e.currentAbility!=AbilityDrink || e.timeSinceAbility>=3000) {
            e.currentAbility=AbilityDrink;e.timeSinceAbility=0;
            e.actionItem.category=ItemCategoryConsumable;e.actionItem.id=ConsumableGinsengSoup;
            e.actionItem.level=short(e.level);
        }
        return true;
    }
    bool Update(Creature *person,World *world,int elapsed,ServerUpdates *out) override {
        auto &e=person->m_entityData;
        if(lend(person,world,elapsed,out))return true;
        if(stay)route.hold=std::max(route.hold,60000);
        if(route.hold>0 && route.sitting && attend(person,world)) {
            // Seated at the fire: stand to face a traveler who comes close.
            if(e.currentAbility==AbilitySit){e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
            route.hold=std::max(0,route.hold-elapsed);
            return true;
        }
        return route.walk(person,world,elapsed,1.8f);
    }
};
struct Folk {int race;const char *name;int job;};
// Settlement people: jobs pick the work stop (0 any, 1 workshop, 2 market, 3 inn, 4 guild, 5 lift).
constexpr Folk folk[]={
    {RaceDwarfMale,"Ore Hauler",5},{RaceHumanFemale,"Lamp Tender",0},{RaceDwarfFemale,"Smelter",1},
    {RaceGoblinMale,"Cart Wright",1},{RaceHumanMale,"Stallholder",2},{RaceElfFemale,"Herb Seller",2},
    {RaceDwarfMale,"Innkeeper",3},{RaceHumanFemale,"Cook",3},{RaceElfMale,"Guild Clerk",4},
    {RaceFrogmanMale,"Shaft Keeper",5},{RaceGoblinFemale,"Tinker",1},{RaceHumanMale,"Miner",0},
    {RaceDwarfFemale,"Miner",0},{RaceLizardmanMale,"Porter",2}};
constexpr int scouts[]={RaceHumanMale,RaceElfFemale,RaceDwarfMale,RaceGoblinFemale,RaceLizardmanFemale,RaceFrogmanMale,
                        RaceHumanFemale,RaceElfMale,RaceOrcMale};
constexpr const char *scoutNames[]={"Wren Dalloway","Ilse Marrow","Tobin Grist","Pell Varn","Saska Rook","Aldo Fenn",
                                    "Kit Halloran","Bryn Ashgrove","Gorrum Vale","Neve Corrin","Hale Burrow","Mott Linden"};
constexpr int classes[]={ClassWarrior,ClassRanger,ClassMage,ClassRogue};
}
