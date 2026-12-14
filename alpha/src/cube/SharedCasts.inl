// Runs once on the authority, after every angler's inputs and line motion.
// Interest is a choice of course. Only a real bite or a swept net owns a fish.
struct BaitOffer {
    CastStep *cast;
    Creature *fish;
    Pos waypoint;
    float score,path;
    bool inMesh;
};

static bool wetReach(World &world,const Pos &from,const Pos &to) {
    const Vec movement(to-from);
    const int samples=(std::max)(1,int(std::ceil(movement.length()*3.f)));
    for(int i=1;i<=samples;++i)
        if(!water(world,from+Pos(movement*(float(i)/samples))))return false;
    return true;
}

// Fish hold to structure. A lure dropped under an overhanging branch, against
// a rock or bank face, over a drop-off or along a reed and weed margin draws
// fish from farther off than the same lure in open water. Counts 0 to 4.
static int lureCover(World &world,const Pos &lure) {
    const auto c=toBlock(lure);
    auto type=[&](int x,int y,int z){return world.getBlock(x,y,z,nullptr).blockType();};
    int surface=c[2];
    if(type(c[0],c[1],surface)!=BlockWater && type(c[0],c[1],surface-1)==BlockWater)--surface;
    while(surface<c[2]+12 && type(c[0],c[1],surface+1)==BlockWater)++surface;
    int features=0;
    bool branch=false;
    for(int dx=-1;dx<=1 && !branch;++dx)for(int dy=-1;dy<=1 && !branch;++dy)for(int dz=1;dz<=4 && !branch;++dz) {
        const int t=type(c[0]+dx,c[1]+dy,surface+dz);
        branch=t==BlockTree || t==BlockLeaves;
    }
    features+=branch;
    bool rock=false;
    static constexpr int ring[][2]={{-2,0},{2,0},{0,-2},{0,2},{-1,-1},{1,1},{-1,1},{1,-1}};
    for(const auto &o:ring) {
        for(int dz=0;dz>=-1 && !rock;--dz) {
            const auto b=world.getBlock(c[0]+o[0],c[1]+o[1],c[2]+dz,nullptr);
            const int t=b.blockType();
            rock=b.isSolid() && t!=BlockTree && t!=BlockLeaves && t!=BlockGrass;
        }
        if(rock)break;
    }
    features+=rock;
    auto bed=[&](int x,int y){int z=surface;while(z>surface-24 && type(x,y,z)==BlockWater)--z;return surface-z;};
    const int depth=bed(c[0],c[1]);
    bool drop=false;
    for(const auto &o:ring) if(std::abs(bed(c[0]+o[0]*2,c[1]+o[1]*2)-depth)>=3){drop=true;break;}
    features+=drop;
    features+=reedyWater(world,Pos(lure[0],lure[1],Fixed(surface)+Fixed(.9f)));
    return features;
}

static bool baitOffer(World &world,const sky::Sky &day,CastStep &cast,Creature &fish,BaitOffer &offer) {
    auto &p=*cast.owner;
    const auto &line=p.m_line;
    const int kind=species(fish);
    if(kind<0 || (kind==Sky)!=line.net)return false;
    const auto &position=fish.m_entityData.position;
    const float gap=distance(position,line.lure);
    const bool dawn=day.minute>=5*60 && day.minute<8*60;
    // Cave fish hunt by sound as well as by light: a line being worked, its
    // reel ticking in the still lake, carries six blocks farther to them.
    const bool rattling=kind==Abyss && line.commandMs>0 && line.command==Pull;
    if(!line.net && cast.cover<0)cast.cover=lureCover(world,line.lure);
    const int cover=line.net?0:cast.cover;
    const float reach=(day.season==sky::Season::Spring || dawn?24.f:21.f)+(line.luminous?3.f:0.f)+(rattling?6.f:0.f)+
        2.5f*float((std::min)(cover,2));
    if((gap>reach && !cast.swept) || (line.net && !netFlight(p)))return false;
    const auto &e=p.m_entityData;
    const bool boat=e.currentAbility==AbilitySailBoat;
    if(!line.net && !boat && e.velocity.squaredLength()>25.f)return false;
    WaterConditions conditions;
    conditions.home=WaterHome(fish.m_entityData.questZone[0]);
    conditions.afterDark=day.minute>=19*60 || day.minute<5*60;
    conditions.thunder=kind==Storm && stormAt(day,world.m_generationSeed,int(line.lure[0]),int(line.lure[1]));
    conditions.gliderNet=line.net;conditions.luminous=line.luminous;conditions.ice=line.ice;
    conditions.depth=line.depth;conditions.driftingBoat=boat && drifting(e.velocity[0],e.velocity[1]);
    if(!takesLure(Species(kind),conditions))return false;
    offer={&cast,&fish,line.lure,gap,gap,false};
    if(line.net) {
        if(cast.swept && line.age>=line.biteAt) {
            const float rim=sweptNetDistance(line.aim,Vec(line.lure-cast.from),Vec(position-cast.from));
            if(rim<1.f && world.inRange(position,line.lure,false,15.f)) {
                offer.inMesh=true;offer.score=rim;return true;
            }
        }
        return gap<=reach && world.inRange(position,line.lure,false,reach);
    }
    if(!wetReach(world,position,line.lure)) {
        // The terminal at an ice hole may be above the underside of its rim.
        // Swim under the lid, then rise through the actual wet column.
        const Pos beneath(line.lure[0],line.lure[1],position[2]);
        const float path=distance(position,beneath)+distance(beneath,line.lure);
        if(path>reach || !wetReach(world,position,beneath) || !wetReach(world,beneath,line.lure))return false;
        offer.path=path;offer.waypoint=beneath;
    }
    // A perch can prefer nearby plain tackle in daylight. After dark a
    // luminous morsel carries farther; a cave fish only takes glowing bait.
    float preference=0;
    if(line.luminous) {
        if(kind==Abyss || kind==Lantern)preference=1.8f;
        else if(conditions.afterDark || kind==Deep)preference=.95f;
        else if(kind==Perch && !dawn)preference=-.30f;
    }
    // Between two casts a fish favors the one laid against structure.
    preference+=.35f*float(cover);
    offer.score=offer.path-preference-(line.approaching==fish.m_id?.22f:0.f);
    return true;
}

void tick(World &world,const std::list<Creature *> &players,int elapsed,ServerUpdates &out,std::set<Zone*> &changed) {
    if(world.m_client)return;
    std::vector<CastStep> casts;
    bool due=false;
    for(auto *p:players) {
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || world.creatureByID(p->m_id)!=p)continue;
        if(!p->m_line.active) {
            p->m_line.cooldown=(std::max)(0,p->m_line.cooldown-elapsed);
            continue;
        }
        casts.push_back({p});
        auto &cast=casts.back();
        advanceLine(world,cast,elapsed,out,changed);
        auto &line=p->m_line;
        if(!line.active || line.hooked || line.biting || line.age<line.biteAt) {
            line.approaching=0;
            casts.pop_back();
        } else due=due || cast.swept || cast.seconds>0;
    }
    if(!due)return;
    const auto day=sky::at(world.m_generationSeed,world.m_day,world.m_time);
    std::vector<BaitOffer> offers;
    for(const auto &entry:world.m_creatures) {
        auto *fish=entry.second;
        if(!fish || fish->m_entityData.hp<=0 || species(*fish)<0)continue;
        if(fish->m_fishingOwner) {
            const auto *owner=world.creatureByID(fish->m_fishingOwner);
            if(owner && tendingLine(*owner,fish->m_id))continue;
            fish->m_fishingOwner=0;
        }
        if(const auto *school=schoolOf(*fish);school && school->wary())continue;
        for(auto &cast:casts) {
            BaitOffer offer;
            if(baitOffer(world,day,cast,*fish,offer))offers.push_back(offer);
        }
    }
    std::sort(offers.begin(),offers.end(),[](const BaitOffer &a,const BaitOffer &b) {
        if(a.inMesh!=b.inMesh)return a.inMesh;
        if(a.score!=b.score)return a.score<b.score;
        if(a.path!=b.path)return a.path<b.path;
        const auto &left=*a.cast->owner,&right=*b.cast->owner;
        if(left.m_line.age!=right.m_line.age)return left.m_line.age>right.m_line.age;
        if(left.m_id!=right.m_id)return left.m_id<right.m_id;
        return a.fish->m_id<b.fish->m_id;
    });
    std::set<long long> anglers,fishChosen;
    for(const auto &o:offers) {
        auto &p=*o.cast->owner;auto &fish=*o.fish;auto &line=p.m_line;
        if(anglers.count(p.m_id) || fishChosen.count(fish.m_id))continue;
        anglers.insert(p.m_id);fishChosen.insert(fish.m_id);
        if(line.approaching!=fish.m_id) {
            line.approaching=fish.m_id;fish.m_shoalTurnMs=0;
            observeLine(world,p,"approach");
        }
        const float step=o.cast->seconds;
        if(!o.inMesh && step<=0)continue;
        const Vec course(o.waypoint-fish.m_entityData.position);
        const float leg=course.length();
        fish.m_shoalLureMs=400;
        if(!o.inMesh && leg>.01f)steer(world,fish,course,(std::min)(leg,step*(o.cast->pulling?4.f:line.luminous?3.2f:2.5f)),int(step*1000));
        if(!o.inMesh && (line.net || o.path>=1.2f || line.age<biteDelay(unsigned(fish.m_id),unsigned(p.m_id),line.luminous)))continue;
        fish.m_fishingOwner=p.m_id;line.biting=fish.m_id;line.biteAt=line.age;line.approaching=0;
        observeLine(world,p,"bite");
        if(o.inMesh)sound(out,fish.m_entityData.position,field_sound::WingNet,.34f);
        else {
            // The float is pulled under: a plop and a ring that read from the bank (2.2.3: cork .36 alone).
            ripple(world,out,line.lure,1.06f,true,14.f);sound(out,line.lure,field_sound::Cork,.62f);
            sound(out,line.lure,SoundWaterSplash01,.30f);
        }
        broadcastRod(world,p,out);
    }
    for(auto &cast:casts)if(!anglers.count(cast.owner->m_id)){
        auto &line=cast.owner->m_line;
        line.approaching=0;
        if(!line.net && !line.ice && line.age>=5600 && cast.seconds>0 &&
           (line.age-5600)%7000<int(cast.seconds*1000+.5f))stockCast(world,line.lure);
    }
}
