namespace {
bool glides(int race) {
    return race==RaceBat || race==RaceCrow || race==RaceSeagull || race==RaceHornet ||
           race==RaceFly || race==RaceMidge || race==RaceOwl;
}
bool wades(int race) {return race==RaceFrog || race==RaceTurtle || race==RaceCrab || race==RaceSpitter;}
void prepareVisitor(World &w,Spawn &s,const caverns::Plan &geology,int biome) {
    const int home=fieldcraft::kind(s.questZone);
    if(home<0 || home>=60)return;
    const int visitor=cavern_bands::arrival(geology.seed,biome,w.m_day,w.m_time,s.creatureId);
    if(visitor<0 || visitor==home)return;
    // Equip a fresh native spawn. Reusing its old socket scales or move list
    // would stack bonuses, carry a former species' attacks and misfit the rig.
    Spawn next;
    next.creatureId=s.creatureId;next.hostilityType=s.hostilityType;next.level=s.level;
    next.rarity=s.rarity;next.questZone=s.questZone;
    fieldcraft::identify(next,visitor);
    fillAppearance(next.race,next.appearance,nullptr);
    w.equip(&next,false);
    if(marked(next.questZone[2]))dress(next);
    else wollay::dressScar(next);
    fieldcraft::dress(next);
    s.race=next.race;s.classType=next.classType;s.specialization=next.specialization;
    s.questZone=next.questZone;s.appearance=next.appearance;s.multipliers=next.multipliers;
    s.equipment=next.equipment;s.specialSkills.swap(next.specialSkills);
    s.summonAppearanceMode=next.summonAppearanceMode;s.summonRaces.swap(next.summonRaces);
    s.setName(fieldcraft::species[visitor].name);
}
void observePatrol(const World &w,const Zone &z,const Spawn &s,int floor,int biome,int water,int clear,bool flight) {
    static const wchar_t *probe=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(!probe || !*probe)return;
    static std::ofstream log(std::filesystem::path(std::wstring(probe)+L".patrols.tsv"),std::ios::app);
    if(log.tellp()==0)log<<"tick_ms\tday\tworld_ms\tzone_x\tzone_y\tfloor\tbiome\tid\tcatalogue\trace\tx\ty\tz\twater_depth\trequired_clear_height\tflying\n";
    log<<GetTickCount64()<<'\t'<<w.m_day<<'\t'<<w.m_time<<'\t'<<z.m_position[0]<<'\t'<<z.m_position[1]
       <<'\t'<<floor<<'\t'<<biome<<'\t'<<s.creatureId<<'\t'<<fieldcraft::kind(s.questZone)<<'\t'<<s.race
       <<'\t'<<int(s.position[0])<<'\t'<<int(s.position[1])<<'\t'<<int(s.position[2])<<'\t'<<water
       <<'\t'<<clear<<'\t'<<flight<<'\n';log.flush();
}
std::vector<cavern_social::Neighbor> nearbyResidents(World &w,const Spawn &s) {
    std::vector<cavern_social::Neighbor> out;
    const int x=int(s.position[0]),y=int(s.position[1]);
    for(const auto &entry:w.m_creatures) {
        if(!entry.second)continue;
        const auto &e=entry.second->m_entityData;
        if(e.hp<=0 || e.ownerId || e.hostilityType!=HostilityEnemy || !wildResident(e.questZone[2]) ||
           e.questZone[0]!=s.questZone[0] || e.questZone[1]!=s.questZone[1] ||
           floorOf(e.questZone[2])!=floorOf(s.questZone[2]))continue;
        const int nx=int(e.position[0]),ny=int(e.position[1]);
        if(std::abs(nx-x)>108 || std::abs(ny-y)>108)continue;
        out.push_back({nx,ny,cavern_social::group(e.name)});
    }
    return out;
}
bool patrolPlace(World &w,Zone &z,Spawn &s) {
    const bool deep=s.questZone[2]==wollay::ScarDenizen;
    const int f=deep?z.m_scarBasin:floorOf(s.questZone[2]);
    const int biome=deep?z.m_scarBiome:z.m_depthPlan.themes[f];
    const int centerX=deep?z.m_position[0]*256+128:z.m_depthTownX;
    const int centerY=deep?z.m_position[1]*256+128:z.m_depthTownY;
    const int floorBase=deep?z.m_scarBed:base(z,f);
    const auto basin=caverns::scar(z.m_scarKey,deep?f:1,z.m_scarLandscape);
    auto geology=deep?basin.rock:relief(z,f);
    auto terrain=[&](int x,int y){return deep?caverns::scarColumn(basin,x,y):caverns::townColumn(geology,x,y);};
    const auto *living=!deep && geology.landscape && geology.look>=0?&habitat_land::grid(geology,false):nullptr;
    if(living && living->ecology.empty())living=nullptr;
    if(!living)prepareVisitor(w,s,geology,biome);
    const auto neighbors=living?nearbyResidents(w,s):std::vector<cavern_social::Neighbor>();
    const auto social=cavern_social::group(s.name);
    unsigned wanted=living?preferredHabitat(s):0;
    const bool flight=living?wanted==habitat_land::HabitatFlight:glides(s.race);
    const bool shore=living?wanted==habitat_land::HabitatBank:biome==2 && wades(s.race);
    unsigned now=unsigned(w.getClock());
    unsigned band=caverns::hash(geology.seed,int(now/20000u),w.m_day);
    unsigned key=caverns::hash(band,unsigned(s.creatureId),int(now/73u));
    int span=deep?76:42,side=deep?61:32;
    // A band uses the same scouting ground during this visit. Each member
    // rolls its own valid perch, shore or dry footing around that ground.
    const int groupShift=fieldcraft::kind(s.questZone)>=0?2:1;
    int group=int((unsigned(s.creatureId)>>groupShift)%5u);
    unsigned camp=caverns::hash(band,group,f);
    int anchorX=int(camp%unsigned(span*2))-span,anchorY=int((camp>>10)%unsigned(side*2))-side;
    // 2.2.8: a nest's beasts (spawnRadius 52) keep about the nest nearest their spawn point.
    const bool habitat=!deep && z.m_cavernLandscape && s.spawnRadius==52.f;
    // 2.2.17: a beast kept at a designed floor's foe post (TownDepths PostRadius) gathers about the post
    // nearest its spawn point, as a nest's beasts do about their nest.
    const bool post=!deep && z.m_cavernLandscape && s.spawnRadius==PostRadius;
    const bool outerBand=!deep && (s.spawnRadius==47.f || habitat || post);
    if(living) {
        anchorX=(int(s.position[0])-centerX)*sign(f);anchorY=int(s.position[1])-centerY;
        if(!habitatFoot(*living,anchorX,anchorY,wanted))wanted=habitat_land::HabitatDry;
    } else if(post){
        const auto &G=caverns::landscape::grid(geology,false);
        const int u=(int(s.position[0])-centerX)*sign(f),v=int(s.position[1])-centerY;
        long long best=1ll<<40;anchorX=u;anchorY=v;
        for(const auto &q:G.spots)if(q.kind==caverns::landscape::Post) {
            const long long d=caverns::districts::square(q.x-u,q.y-v);
            if(d<best){best=d;anchorX=q.x;anchorY=q.y;}
        }
    }
    else if(habitat){
        const auto &G=caverns::landscape::grid(geology,false);
        const int u=(int(s.position[0])-centerX)*sign(f),v=int(s.position[1])-centerY;
        long long best=1ll<<40;anchorX=u;anchorY=v;
        for(const auto &q:G.spots)if(q.kind==caverns::landscape::Nest) {
            const long long d=caverns::districts::square(q.x-u,q.y-v);
            if(d<best){best=d;anchorX=q.x;anchorY=q.y;}
        }
    }
    else if(outerBand){
        const auto &land=caverns::countryOf(geology);
        const int u=(int(s.position[0])-centerX)*sign(f),v=land.depthY(int(s.position[1])-centerY);
        int nearest=2,best=10000;
        for(int node:{2,3,4,5,6,7,8,10}){
            const auto p=land.nodes[node].p;
            const int distance=std::abs(u-p.x)+std::abs(v-p.y);
            if(distance<best){best=distance;nearest=node;}
        }
        anchorX=land.nodes[nearest].p.x;anchorY=land.worldY(land.nodes[nearest].p.y);
    }
    else if(!deep && biome!=2 && (s.creatureId&3u) && (group+f)%2==0) {
        // The outer shift beds use actual habitat columns. Agents still test
        // their full footprint against the revised local scenery below.
        const auto campBed=caverns::chamberLamp(biome,group&1);
        anchorX=caverns::fromWingX(geology,campBed.u);
        anchorY=campBed.v+geology.offset/4;
    }
    for(int i=0;i<130;++i) {
        key=caverns::hash(key,i,f);
        int x=i<30?anchorX+int(key%17)-8:int(key%(2*span+1))-span;
        int y=i<30?anchorY+int((key>>9)%17)-8:int((key>>9)%(2*side+1))-side;
        if(outerBand && i>=30){
            x=anchorX+int(key%35)-17;y=anchorY+int((key>>9)%35)-17;
            if(post){x=anchorX+int(key%23)-11;y=anchorY+int((key>>9)%23)-11;}
        }
        if(living) {
            // First try the established site, then nearby cells with the same physical habitat.
            // Keep a vetted territory as the first choice. A newly loaded adjoining sector can
            // already have living residents; search real habitat farther out when they occupy it.
            const bool watch=s.spawnRadius==CampWatchRadius && geology.look==24;
            const int spread=watch?(i<40?3:7):i<40?7:i<85?18:i<112?34:52;
            x=i==0?anchorX:anchorX+int(key%unsigned(2*spread+1))-spread;
            y=i==0?anchorY:anchorY+int((key>>10)%unsigned(2*spread+1))-spread;
            if(watch && stairAlong(z,f,y)<caverns::grand_stair::Foot+caverns::grand_stair::Reach+12)continue;
            if(!habitatFoot(*living,x,y,wanted) && (i<80 || !habitatFoot(*living,x,y,habitat_land::HabitatDry)))continue;
        }
        const int u=deep?x/2:x,v=deep?y/2:y;
        if((!deep && biome==2 && stairfoot::camp(x,y)) ||
           caverns::station(u,v) || caverns::landing(u,v) ||
           (deep && ((x+76)*(x+76)+(y-42)*(y-42)<260 || (x-76)*(x-76)+y*y<450)) ||
           (!deep && (caverns::refugeApproach(x,y) || (f==0 && box(x,y,0,0,16,12)))))continue;
        auto c=terrain(x,y);
        if(!c.open || c.roof-c.ground<6)continue;
        int wx=centerX+(deep?x:sign(f)*x),wy=centerY+y;
        if(!living && !outerBand && !owns(z,wx,wy))continue;
        if(living && (!cavern_social::fits(neighbors,wx,wy,social) ||
                      std::abs(wx/256-z.m_position[0])>1 || std::abs(wy/256-z.m_position[1])>1))continue;
        int water=c.water-c.ground,height=c.ground+1;
        if(flight) height=std::max(c.ground,c.water)+2+int(key%4);
        else if(shore) {
            if(water>2)continue;
            bool damp=water>0;
            for(auto delta:{wollay::WardPoint{4,0},wollay::WardPoint{-4,0},wollay::WardPoint{0,4},wollay::WardPoint{0,-4}}) {
                auto bank=terrain(x+delta.u,y+delta.v);
                damp|=bank.open && bank.water-bank.ground>=1;
            }
            if(!living && !damp)continue;
        } else if(water>0)continue;
        if(height+3>=c.roof)continue;
        int h=floorBase+height;
        auto size=s.appearance.size;
        if(s.appearance.appearanceFlags&(1<<AppearanceFlagTinted))size*=2.f;
        const int halfX=int(std::floor(size[0]*.5f+.499f)),halfY=int(std::floor(size[1]*.5f+.499f));
        const int overhead=std::max(3,int(std::ceil(size[2])));
        auto sample=[&](int dx,int dy,int zAt)->const Block* {
            Zone *sector=owns(z,wx+dx,wy+dy)?&z:w.zone((wx+dx)/256,(wy+dy)/256);
            if(!sector || (!deep && (sector->m_depthTownX!=centerX || sector->m_depthTownY!=centerY ||
                                      sector->m_depthTrimmed)))return nullptr;
            return &w.getBlock(wx+dx,wy+dy,zAt,sector);
        };
        if(!dungeon_habitat::stance(h,halfX,halfY,overhead,flight,shore,sample))continue;
        s.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(h)};
        observePatrol(w,z,s,f,biome,water,overhead,flight);
        return true;
    }
    return false;
}
}
