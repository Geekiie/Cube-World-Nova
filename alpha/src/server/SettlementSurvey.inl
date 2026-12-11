// The unattended server samples the same generated plots and spawn slots a client
// streams. Actor counts here describe placed residents, not a simulated visit.
inline bool settlement(World &w,int zx,int zy,Location hint,std::ostream &towns,std::ostream &people) {
    if(!insideRange(hint.x,zx) || !insideRange(hint.y,zy))return false;
    w.generateZone(zx,zy);
    auto *center=w.zone(zx,zy);
    auto *record=w.getRecord(hint.x/BlocksPerSceneryRecord,hint.y/BlocksPerSceneryRecord);
    if(!center || !record || record->kind!=Region::Record::SceneryCity ||
       int(record->center[0])!=hint.x || int(record->center[1])!=hint.y ||
       center->m_depthTownX!=hint.x || center->m_depthTownY!=hint.y) return false;
    const auto plan=wollay::townPlan(record->seed,hint.x,hint.y,record->radius);
    if(!plan.compact)return false;
    const int grade=center->m_depthGrade,levels=center->m_depthPlan.count,extent=plan.extent+12;
    std::string sequence;
    for(int i=0;i<levels;++i)sequence+=char('0'+center->m_depthPlan.themes[i]);
    // Hold the centre only until its depth data has been copied. A host can
    // inspect large cities without retaining nine fully populated zones at once.
    const int radius=int(record->radius);
    w.removeZone(zx,zy);
    int residents=0,workers=0,guildMembers=0,schedules=0,tiles=0;
    int factors=0,carriers=0,materials=0,routeStops=0;
    for(int x=(hint.x-extent)/256;x<=(hint.x+extent)/256;++x) {
        for(int y=(hint.y-extent)/256;y<=(hint.y+extent)/256;++y) {
            w.generateZone(x,y);
            auto *ward=w.zone(x,y);if(!ward)return false;
            ++tiles;
            for(const Spawn *s:ward->m_spawns) {
                if(!s || s->spawnRadius<=0 || s->hostilityType!=HostilityFriendlyNpc ||
                   (s->questZone[2]&~255)==angling::FishTag)continue;
                int px=int(s->position[0]),py=int(s->position[1]),pz=int(s->position[2]);
                if(std::abs(px-hint.x)>extent || std::abs(py-hint.y)>extent || std::abs(pz-grade)>29 ||
                   town_depths::marked(s->questZone[2]))continue;
                const int freight=wollay::freightRole(s->questZone[2]);
                if(freight==0) {
                    ++factors;
                    for(const auto &tab:s->inventory.m_inventoryTabs)for(const auto &stack:tab)
                        if(stack.quantity>0 && stack.item.category==ItemCategoryMaterial)materials+=stack.quantity;
                } else if(freight==1) {
                    ++carriers;
                    const auto *route=dynamic_cast<const WalkPathBehavior *>(s->m_behavior);
                    if(route)routeStops+=int(route->m_path.size());
                }
                bool member=guild::actor(s->questZone[2]);
                const auto &name=s->fullTitle.empty()?std::string(s->name,strnlen_s(s->name,sizeof(s->name))):s->fullTitle;
                people<<w.getSeed()<<'\t'<<hint.x<<'\t'<<hint.y<<'\t'<<s->creatureId<<'\t'<<name<<'\t'
                    <<int(s->classType)<<'\t'<<int(s->race)<<'\t'<<member<<'\t'<<s->schedule.size()
                    <<'\t'<<px<<'\t'<<py<<'\t'<<pz<<'\n';
                ++residents;workers+=s->classType!=ClassNone;guildMembers+=member;schedules+=!s->schedule.empty();
            }
            w.removeZone(x,y);
        }
    }
    towns<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<hint.x<<'\t'<<hint.y<<'\t'<<radius<<'\t'<<plan.extent
         <<'\t'<<grade<<'\t'<<levels<<'\t'<<sequence<<'\t'<<tiles<<'\t'<<residents<<'\t'<<workers
         <<'\t'<<guildMembers<<'\t'<<schedules
         <<'\t'<<(plan.size==wollay::Capital?"city":plan.size==wollay::City?"fortified-town":
             plan.size==wollay::TradingVillage?"trading-village":"hamlet")
         <<'\t'<<factors<<'\t'<<carriers<<'\t'<<materials<<'\t'<<routeStops<<std::endl;
    people.flush();return bool(towns)&&bool(people);
}
