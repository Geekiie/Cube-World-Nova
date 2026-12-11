bool inDeepScar(const Zone &z,int x,int y,int h) {
    if(!z.m_scarInstance)return false;
    const int dx=x-z.m_position[0]*256-128,dy=y-z.m_position[1]*256-128;
    // A hillside, riverbed, or other grounded object above this chamber
    // belongs to the original physical zone even after this floor moves.
    return std::abs(dx)<=105 && std::abs(dy)<=89 && h<=z.m_scarBed+z.m_scarCeiling;
}

bool saveDeepScar(World &w,const Zone &z) {
    if(!z.m_scarInstance || !z.m_scarPageLoaded)return false;
    const auto origin=pageOrigin(z);
    SavedCourse page;
    for(const auto &it:z.m_items) {
        if(!inDeepScar(z,int(it.position[0]),int(it.position[1]),int(it.position[2])))continue;
        SavedDrop s{};s.item=it.item;s.offset=it.position-origin;
        s.rotation=it.rotation;s.scale=it.scale;s.flags=it.flags;s.dropTime=it.dropTime;
        s.hiddenTime=it.hiddenTimeRemaining;s.day=it.dropDay;page.drops.push_back(s);
        DropClaim claim{};claim.owner=it.reservedId;claim.remaining=(std::max)(0,it.reservationMs);claim.day=w.m_day;
        std::memcpy(claim.name,it.reservedName,sizeof(claim.name));page.claims.push_back(claim);
    }
    for(const auto &cut:z.m_blockChanges) {
        if(!inDeepScar(z,cut.position[0],cut.position[1],cut.position[2]))continue;
        SavedCut s{};s.offset=cut.position-plasma::Vector<3,int>(origin);s.day=cut.day;
        s.block=cut.block;page.cuts.push_back(s);
    }
    BytesIO bytes;
    putPage(bytes,pageMagic);putPage(bytes,z.m_scarInstance);
    putPage(bytes,int(page.drops.size()));putPage(bytes,int(page.cuts.size()));
    putPage(bytes,z.m_scarPeopleCount);putPage(bytes,z.m_scarStationsCount);
    for(const auto &it:page.drops)putPage(bytes,it);
    for(const auto &claim:page.claims)putPage(bytes,claim);
    for(const auto &cut:page.cuts)putPage(bytes,cut);
    for(int i=0;i<z.m_scarPeopleCount;++i) {
        const auto *spawn=z.m_spawns[z.m_scarPeopleFirst+i];
        putPage(bytes,spawn->respawnTimeRemaining);putPage(bytes,spawn->deathDay);
    }
    for(int i=0;i<z.m_scarStationsCount;++i)putPage(bytes,z.m_objects[z.m_scarStationsFirst+i].active);
    return w.m_database.write(pageKey(z),bytes);
}

void installDeepScar(World &w,Zone &z) {
    if(!w.m_livingGeography || !w.m_hasMarketWard || z.m_scarInstance)return;
    const auto p=crownPlan(w.m_generationSeed,true);
    const auto base=scarZoneAt(p,1);
    const int berth=scar_atlas::berthAt(base.u,base.v,z.m_position[0],z.m_position[1]);
    if(berth<0)return;
    Depth floor=0;
    {
        std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
        if(!readAtlas(w))return;
        floor=w.m_scarAtlas.depths[berth];
    }
    if(floor<=ScarSlots)return;
    z.m_scarInstance=floor;
    const auto geology=scar_atlas::stratigraphy(p.key,floor);
    const int recipe=30001+10*geology.district+geology.stratum;
    z.m_scarStationsFirst=int(z.m_objects.size());
    const int old=int(z.m_spawns.size());
    basin(w,z,p,recipe);
    z.m_scarStationsCount=int(z.m_objects.size())-z.m_scarStationsFirst;
    z.m_scarPeopleCount=int(z.m_spawns.size())-old;
    z.m_scarPeopleFirst=z.m_baseSpawnCount;
    const auto zoneId=(static_cast<long long>(z.m_position[1])*65536+z.m_position[0])*256;
    for(int i=old;i<int(z.m_spawns.size());++i) {
        auto &s=*z.m_spawns[i];
        s.creatureId=INT64_C(0x5341000000000000)+zoneId+i-old;
        fillAppearance(s.race,s.appearance,nullptr);
        w.equip(&s,false);dressScar(s,floor);fieldcraft::dress(s);
    }
    std::rotate(z.m_spawns.begin()+z.m_baseSpawnCount,z.m_spawns.begin()+old,z.m_spawns.end());
    z.m_baseSpawnCount+=z.m_scarPeopleCount;
    z.m_scarPageLoaded=w.m_client || restorePage(w,z);
}
bool receiveDeepScar(World &w,int x,int y,Depth depth) {
    if(!w.m_client || !w.m_livingGeography || depth<=ScarSlots)return false;
    const auto base=scarZoneAt(crownPlan(w.m_generationSeed,true),1);
    const int berth=scar_atlas::berthAt(base.u,base.v,x,y);
    std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
    auto &chart=w.m_scarAtlas;
    if(berth<0 || chart.depths[berth]==depth)return false;
    // This is a fresh snapshot from the authority. An old peer-side binding
    // can linger after its final visit while the corresponding zone is gone.
    const auto old=chart.at.find(depth);
    if(old!=chart.at.end()) {
        const auto prior=scar_atlas::approach(base.u,base.v,old->second);
        w.m_scarRestream.emplace(prior);chart.depths[old->second]=0;chart.at.erase(old);
    }
    if(!chart.assign(berth,depth))return false;
    w.m_scarAtlasReady=true;
    w.m_scarRestream.emplace(x,y);w.m_scarRefreshPending.store(true);
    return true;
}
bool currentDeepScar(World &w,const Zone &zone) {
    if(!w.m_client || !w.m_livingGeography)return true;
    const auto base=scarZoneAt(crownPlan(w.m_generationSeed,true),1);
    const auto &p=zone.m_position;
    const int i=scar_atlas::berthAt(base.u,base.v,p[0],p[1]);
    if(i<0)return true;
    std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
    return zone.m_scarInstance==w.m_scarAtlas.depths[i];
}
void restreamDeepScars(World &w) {
    if(!w.m_scarRefreshPending.load())return;
    std::set<std::pair<int,int>> changed;
    {
        std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
        changed.swap(w.m_scarRestream);w.m_scarRefreshPending.store(false);
    }
    if(changed.empty())return;
    // The zone generation worker is the only client thread which recreates a streamed page.
    // A blocked world update never waits for a second worker to finish a carve.
    // 2.2.17 (freezes): the stale pages are found under the regions and removed after them. removeZone
    // takes the regions and the zones itself (enterRegionsAndZones), and nested inside this lock its
    // release of the regions did not release them: this thread then waited for the zones (the mesher, the
    // map thread) while still holding the regions, and the frame's update and render waited for it.
    std::vector<std::pair<int,int>> stale;
    w.enterRegions();
    for(const auto &p:changed) {
        auto *old=w.zone(p.first,p.second);
        if(old && !currentDeepScar(w,*old))stale.push_back(p);
    }
    w.leaveRegions();
    if(stale.empty())return;
    for(const auto &p:stale)w.removeZone(p.first,p.second);
    w.enterRegions(); // the render chunk list is the frame's, kept under the regions
    for(const auto &p:stale)
        for(int dy=0;dy<8;++dy)for(int dx=0;dx<8;++dx)
            w.m_journey.renderChunks.emplace(8*p.first+dx,8*p.second+dy);
    w.leaveRegions();
}
bool resumeDeepScar(World &w,Creature &hero,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || hero.m_legacySeal==traveler::Seal{})return false;
    const auto crown=crownPlan(w.m_generationSeed,true);const auto base=scarZoneAt(crown,1);
    auto &e=hero.m_entityData;
    const int x=int(e.position[0])/256,y=int(e.position[1])/256;
    const int berth=scar_atlas::berthAt(base.u,base.v,x,y);
    const int legacy=scarZoneSlot(crown,x,y,true);
    if(berth<0 && legacy<=0)return false;
    ScarLedger book;
    if(!traveler::load(w.m_database,traveler::key("nova/living-world/scar/",hero.m_legacySeal.data()),book) ||
        book.active<=ScarSlots || (berth<0 && legacy!=scarSlot(book.active)))return false;
    if(berth<0 && town_depths::canChartSurface(w,e.position))return false;
    WardPoint target;
    if(!deepPosition(w,crown,book.active,target))return false;
    if(target.u!=x || target.v!=y) {
        Point threshold;
        if(!landing(w,crown,book.active,false,threshold,&hero))return false;
        e.position=threshold;e.velocity={0,0,0};e.acceleration={0,0,0};
    }
    ServerUpdates::ScarPassage event{};event.player=hero.m_id;event.depth=book.active;
    event.worldSeed=w.getSeed();event.reply=ScarAtlasSheet;event.position=e.position;
    // This location is an independent authoritative correction when an
    // inactive page has since received a different physical zone.
    event.move=target.u!=x || target.v!=y;out.scarPassages.push_back(event);
    return true;
}
