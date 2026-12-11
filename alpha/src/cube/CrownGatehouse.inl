namespace {
constexpr char gateRecord[]="nova/living-world/crown-grilles/v1";
using GateLedger=std::array<uint8_t,24>;
GateLedger gateLedger(const World &w) {
    GateLedger data{{'C','W','G',1}};
    const auto seed=uint32_t(w.m_generationSeed);
    for(int b=0;b<4;++b)data[4+b]=uint8_t(seed>>(b*8));
    for(int face=0;face<4;++face)for(int lane=0;lane<2;++lane) {
        const auto &g=w.m_journey.gatehouse[face][lane];
        const int i=8+4*face+2*lane;
        data[i]=crownentry::heightsOf(g);data[i+1]=crownentry::directionOf(g);
    }
    return data;
}
bool loadGates(World &w) {
    auto &state=w.m_journey;
    if(state.gateLoaded)return true;
    if(!w.m_database.isOpen() || GetTickCount64()<state.gateRetryAt)return false;
    BytesIO value;bool found=false;
    if(!w.m_database.readOptional(gateRecord,value,found)) {
        state.gateRetryAt=GetTickCount64()+2000;return false;
    }
    if(found) {
        const auto expected=gateLedger(w);
        GateLedger saved{};
        bool valid=value.size()==int(saved.size());
        if(valid)value.read(saved.data(),int(saved.size()));
        valid=valid && std::equal(saved.begin(),saved.begin()+8,expected.begin());
        crownentry::Lane decoded[4][2]{};
        for(int f=0;valid && f<4;++f)for(int l=0;valid && l<2;++l)
            valid=crownentry::unpackLane(saved[8+4*f+2*l],saved[9+4*f+2*l],decoded[f][l]);
        if(valid)for(int f=0;f<4;++f)for(int l=0;l<2;++l)state.gatehouse[f][l]=decoded[f][l];
        else state.gateReadOnly=true; // Preserve an unknown row; this session can still operate a safe gate.
    }
    state.gateLoaded=true;state.gateRetryAt=0;return true;
}
bool readRoadBook(World &w,const std::string &key,crownentry::RoadBook &book) {
    BytesIO bytes;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
    if(!found)return true;
    if(bytes.size()!=sizeof(book))return false;
    bytes.read(&book,sizeof(book));return book.valid();
}
void fileGateArrival(World &w,Creature &p,ServerUpdates &out,unsigned now) {
    auto &trip=p.m_gateTraveler;
    if(!trip.waiting || (trip.retry && now-trip.retry<2000u))return;
    trip.retry=now;
    const auto key=traveler::key("nova/crown/roads/v1/",p.m_legacySeal.data());
    crownentry::RoadBook book;
    if(!readRoadBook(w,key,book))return;
    unsigned added=0;
    for(int face=0;face<4;++face)if(trip.pending[face]>=0 && book.day[face]<0){
        book.day[face]=trip.pending[face];added|=1u<<face;
    }
    if(added && !w.m_database.write(key,reinterpret_cast<const char*>(&book),sizeof(book)))return;
    for(int face=0;face<4;++face)if(added&(1u<<face)){
        ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=crownentry::ArrivalPage;
        e.layer=face;e.archiveDone=book.day[face];e.position=p.m_entityData.position;
        out.scarPassages.push_back(e);
    }
    trip.book=book;trip.loaded=true;
    if(added)trip.offered=false;
    trip.pending.fill(-1);trip.waiting=false;trip.retry=0;
}
bool readHomecoming(World &w,Creature &p) {
    auto &trip=p.m_gateTraveler;
    if(trip.homeRead)return true;
    const auto key=traveler::key("nova/crown/homecoming/v1/",p.m_legacySeal.data());
    BytesIO bytes;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
    crownentry::GateTraveler::Homecoming home;
    if(found) {
        if(bytes.size()!=sizeof(home))return false;
        bytes.read(&home,sizeof(home));
        if(home.day<0 || std::abs(static_cast<long long>(home.x)-StarterX)>36 ||
           std::abs(static_cast<long long>(home.y)-(StarterY-166))>36)return false;
    }
    trip.home=home;trip.homeRead=true;return true;
}
void offerHomecoming(World &w,Creature &p,ServerUpdates &out) {
    if(!readHomecoming(w,p) || p.m_gateTraveler.home.day<0)return;
    const auto &home=p.m_gateTraveler.home;
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=crownentry::HomePage;
    e.archiveDone=home.day;e.discoveries=traveler::stamp(p.m_legacySeal.data());e.position={home.x,home.y,home.z};
    out.scarPassages.push_back(e);
}
void offerCrownRoads(World &w,Creature &p,ServerUpdates &out,unsigned now) {
    auto &trip=p.m_gateTraveler;
    if(p.m_legacySeal==traveler::Seal{} || (trip.offered && now-trip.offeredAt<30000u))return;
    trip.offered=true;trip.offeredAt=now;
    if(!trip.loaded) {
        if(!readRoadBook(w,traveler::key("nova/crown/roads/v1/",p.m_legacySeal.data()),trip.book))return;
        trip.loaded=true;
    }
    if(std::all_of(trip.book.day.begin(),trip.book.day.end(),[](int d){return d<0;}))return;
    const auto plan=crownPlan(w.m_generationSeed,true);
    for(int face=0;face<=4;++face) {
        const int date=face==4?trip.book.closingDay():trip.book.day[face];
        if(date<0)continue;
        const int offset=face==4?0:(face&1?-1:1)*CrownWallRadius;
        const auto point=crownWorld(plan,face<2?offset:0,face<2?0:offset);
        ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=crownentry::RoadPage;
        e.layer=face;e.archiveDone=date;e.discoveries=traveler::stamp(p.m_legacySeal.data());
        e.position={Fixed(point.u)+.5f,Fixed(point.v)+.5f,Fixed(crownGrade(plan,point.u,point.v)+1)};
        out.scarPassages.push_back(e);
    }
    if(trip.book.closingDay()>=0)offerHomecoming(w,p,out);
}
Block grilleBlock(crownentry::Material material) {
    switch(material) {
    case crownentry::Iron: return Block(Color(74,83,90),BlockBuilding);
    case crownentry::Rail: return Block(Color(91,70,55),BlockBuilding);
    case crownentry::Brass:return Block(Color(190,145,70),BlockBuilding);
    default:return Block(Color(0,0,0),BlockAir);
    }
}
void applyGrilles(World &world, Zone &zone, ServerUpdates &out) {
    if(zone.m_crownGateFace<0 || zone.m_crownSlats.empty())return;
    const auto &lanes=world.m_journey.gatehouse[zone.m_crownGateFace];
    bool changed[2][2]{};
    bool any=false;
    for(int lane=0;lane<2;++lane)for(int curtain=0;curtain<2;++curtain) {
        changed[lane][curtain]=zone.m_crownLift[lane][curtain]!=lanes[lane].raise[curtain];
        any|=changed[lane][curtain];
        zone.m_crownLift[lane][curtain]=lanes[lane].raise[curtain];
    }
    if(!any)return;
    for(const auto &cell:zone.m_crownSlats) {
        if(!changed[cell.lane][cell.curtain])continue;
        const auto target=grilleBlock(crownentry::sheet(cell.lateral,cell.height,lanes[cell.lane].raise[cell.curtain]));
        const auto current=world.getBlock(cell.x,cell.y,cell.z,&zone);
        if(current.blockType()==target.blockType() && (target.blockType()==BlockAir || current.color==target.color))continue;
        world.setBlock(cell.x,cell.y,cell.z,target,&zone);
        Zone::CubeChange update;
        update.position={cell.x,cell.y,cell.z};update.block=target;update.day=-1;
        out.blocks.push_back(update);
        if(world.m_localPlayer)world.m_journey.renderChunks.emplace(cell.x/BlocksPerChunk,cell.y/BlocksPerChunk);
    }
}
}
bool greetIria(World &w,Creature &p,Creature &iria,ServerUpdates &out) {
    const auto &guide=iria.m_entityData;const auto &pos=guide.position;
    if(w.m_client || !w.m_livingGeography || p.m_entityData.hostilityType!=HostilityPlayer ||
       guide.questZone[2]!=CrownTravelerTag || p.m_entityData.hp<=0 || guide.hp<=0 ||
       std::abs(int(pos[0])-StarterX)>36 || std::abs(int(pos[1])-(StarterY-166))>36 ||
       !w.interactionLine(p.sightPosition(),iria.sightPosition(),6.f))return false;
    auto &trip=p.m_gateTraveler;
    if(!trip.loaded) {
        if(!readRoadBook(w,traveler::key("nova/crown/roads/v1/",p.m_legacySeal.data()),trip.book))return false;
        trip.loaded=true;
    }
    if(trip.book.closingDay()<0 || !readHomecoming(w,p))return false;
    if(trip.home.day<0){
        const auto key=traveler::key("nova/crown/homecoming/v1/",p.m_legacySeal.data());
        const crownentry::GateTraveler::Homecoming meet{w.m_day,int(pos[0]),int(pos[1]),int(pos[2])};
        if(key.empty() || !w.m_database.write(key,reinterpret_cast<const char*>(&meet),sizeof(meet)))return false;
        trip.home=meet;
    }
    offerHomecoming(w,p,out);return true;
}
void saveCrownGatehouse(World &world) {
    auto &state=world.m_journey;
    if(world.m_client || !world.m_database.isOpen() || !state.gateLoaded || !state.gateDirty || state.gateReadOnly)return;
    const auto data=gateLedger(world);
    if(world.m_database.write(gateRecord,reinterpret_cast<const char*>(data.data()),int(data.size())))
        state.gateDirty=false;
    state.gateRetryAt=GetTickCount64()+1800;
}
void moveCrownGates(World &world,const std::list<Creature*> &players,const std::set<Zone*> &zones,ServerUpdates &out)
{
    if(world.m_client || !world.m_livingGeography)return;
    auto &state=world.m_journey;
    bool gateZoneLoaded=false;
    for(const auto *zone:zones)if(zone->m_crownGateFace>=0){gateZoneLoaded=true;break;}
    const unsigned now=unsigned(world.getClock());
    for(auto *p:players)if(p) {
        auto &trip=p->m_gateTraveler;
        if(trip.seed!=world.getSeed()){trip={};trip.seed=world.getSeed();}
        if(trip.waiting)fileGateArrival(world,*p,out,now);
        offerCrownRoads(world,*p,out,now);
        if(!gateZoneLoaded || p->m_entityData.hp<=0 || p->m_awaitingField)trip.crossing.reset();
    }
    if(!gateZoneLoaded)return;
    if(!loadGates(world))return;
    crownentry::Traffic traffic[4][2]{};
    bool attending[4]{};
    const auto plan=crownPlan(world.m_generationSeed,true);
    const int floor=crownGrade(plan,plan.cx,plan.cy);
    for(auto *player:players) {
        auto &body=player->m_entityData;
        if(body.hp<=0 || player->m_awaitingField)continue;
        const bool returning=!player->m_checkedCrownArrival;
        player->m_checkedCrownArrival=true;
        const int u=int(body.position[0])-plan.cx, v=int(body.position[1])-plan.cy;
        const int side=crownentry::edge(u,v), along=crownentry::lateral(u,v,side);
        const int radius=crownentry::distance(u,v,side,CrownWallRadius);
        const int lane=crownentry::wicket(along);
        if(lane<0 || radius<crownentry::Rear-7 || radius>crownentry::Front+8){
            player->m_gateTraveler.crossing.reset();continue;
        }
        attending[side]=true;
        const float cell=float(body.position[side<2?0:1]-Fixed(side<2?plan.cx:plan.cy))-.5f;
        float radial=cell*((side&1)?-1.f:1.f)-float(CrownWallRadius);
        const float size=body.appearance.size[2];
        const float feet=float(body.position[2])-size*.5f-floor-1;
        if(returning && feet<crownentry::Lift && feet+size>0) {
            // Another party may have moved this portcullis while this traveler was
            // away. A stored location strictly within a currently solid sheet is
            // returned to its own side of the sill. Nearby ordinary walkers stay put.
            const auto &g=state.gatehouse[side][lane];
            for(int i=0;i<2;++i) {
                const float sill=float(i==crownentry::Street?crownentry::Front:crownentry::Rear);
                if(std::abs(radial-sill)>=.49f)continue;
                bool blocked=false;
                for(int z=std::max(1,int(std::floor(feet))+1);z<=std::min(crownentry::Lift,int(std::ceil(feet+size)));++z)
                    if(crownentry::sheet(along,z,g.raise[i])!=crownentry::Clear){blocked=true;break;}
                if(!blocked)continue;
                const bool outside=radial>=sill || (i==crownentry::City && body.level<crownentry::Rank);
                radial=sill+(outside?1.75f:-1.75f);
                const int axis=side<2?0:1;
                body.position[axis]=Fixed(axis==0?plan.cx:plan.cy)+Fixed(.5f+(CrownWallRadius+radial)*((side&1)?-1.f:1.f));
                body.velocity[axis]=0;body.acceleration[axis]=0;
                break;
            }
        }
        auto &trip=player->m_gateTraveler;
        if(returning)trip.crossing.reset();
        if(trip.crossing.observe(side,lane,radial,feet,size,body.level,state.gatehouse[side][lane],now)){
            trip.arrive(side,world.m_day);fileGateArrival(world,*player,out,now);
        }
        crownentry::observe(traffic[side][lane],radial,feet,size,body.level);
    }
    if (attending[0] || attending[1] || attending[2] || attending[3]) {
        for (const auto &pair:world.m_creatures) {
            const auto *creature=pair.second;
            if (!creature) continue;
            const auto &e=creature->m_entityData;
            if (e.hp<=0 || e.hostilityType==HostilityPlayer) continue;
            const int u=int(e.position[0])-plan.cx,v=int(e.position[1])-plan.cy;
            const int face=crownentry::edge(u,v),lane=crownentry::wicket(crownentry::lateral(u,v,face));
            if (!attending[face] || lane<0) continue;
            const int axial=face<2?0:1;
            const float radial=(float(e.position[axial]-Fixed(axial==0?plan.cx:plan.cy))-.5f)*((face&1)?-1.f:1.f)-CrownWallRadius;
            const float feet=float(e.position[2])-e.appearance.size[2]*.5f-floor-1;
            if(feet>crownentry::Lift || feet+e.appearance.size[2]<0)continue;
            const float half=.55f+e.appearance.size[axial]*.5f;
            if(std::abs(radial-crownentry::Front)<=half)traffic[face][lane].standing[crownentry::Street]=true;
            if(std::abs(radial-crownentry::Rear)<=half)traffic[face][lane].standing[crownentry::City]=true;
        }
    }
    // Each wicket is an ordinary interlock. Both guests see the same two sheets.
    // Keep the returning street clear while an unadmitted traveler leaves the chamber.
    for(int face=0;face<4;++face)for(int lane=0;lane<2;++lane) {
        if(!attending[face])continue;
        auto &g=world.m_journey.gatehouse[face][lane];
        const auto before=g;
        crownentry::advance(g,traffic[face][lane]);
        if(crownentry::heightsOf(g)!=crownentry::heightsOf(before) ||
           crownentry::directionOf(g)!=crownentry::directionOf(before))state.gateDirty=true;
        if((before.raise[0]==crownentry::Lift && g.raise[0]<before.raise[0]) ||
           (before.raise[1]==crownentry::Lift && g.raise[1]<before.raise[1])) {
            const int cross=lane?6:-2;
            const int rim=(face&1?-1:1)*CrownWallRadius;
            const auto p=crownWorld(plan,face<2?rim:cross,face<2?cross:rim);
            ServerUpdates::SoundPacket chain;
            chain.position={Fixed(p.u)+.5f,Fixed(p.v)+.5f,Fixed(floor+9)};
            chain.sound=SoundGate;chain.pitch=lane?.94f:.79f;chain.volume=.49f;
            out.sounds.push_back(chain);
        }
    }
    for(auto *zone:zones)if(zone->m_crownGateFace>=0)applyGrilles(world,*zone,out);
    if(state.gateDirty && !state.gateReadOnly && GetTickCount64()>=state.gateRetryAt)saveCrownGatehouse(world);
}
void snapshotCrownGates(World &world,Zone &zone,ServerUpdates &out)
{
    for(const auto &cell:zone.m_crownSlats) {
        Zone::CubeChange update;
        update.position={cell.x,cell.y,cell.z};update.day=-1;
        update.block=world.getBlock(cell.x,cell.y,cell.z,&zone);
        out.blocks.push_back(update);
    }
}
