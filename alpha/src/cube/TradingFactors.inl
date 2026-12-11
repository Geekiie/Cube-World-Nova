constexpr int FactorSeat=1500,CarrierSeat=1501;
constexpr WardPoint freightCounter{-63,-18},freightBooks{-64,-22},freightDoor{-55,-11};

class TradeDesk final : public Behavior {
public:
    TradeDesk(const TownPlan &plan,int floor):town(plan),grade(floor) {}
    Behavior *clone() override { return new TradeDesk(town,grade); }
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override {
        const bool trading=marketHours(w->m_time);
        auto target=place(town,grade,trading?freightCounter:freightBooks);
        const bool there=beside(c->m_entityData.position,target,1.15f);
        c->m_entityData.classType=trading && there ? ClassItemVendor : ClassNone;
        if(there) {
            c->m_entityData.acceleration={0,0,0};
            return true;
        }
        WalkPathBehavior approach(1.f);approach.m_timer=0;approach.m_path.push_back(target);
        return approach.Update(c,w,elapsed,out);
    }
private:
    TownPlan town;
    int grade;
};

static void freightStock(Spawn &s,Biome land) {
    for(const auto &lot:tradingCargo(land)) {
        Item item;
        item.category=ItemCategoryMaterial;item.id=static_cast<unsigned char>(lot.item);
        item.material=static_cast<unsigned char>(lot.material);
        // Inventory::add reads the stack quantity from the level of ordinary materials.
        item.level=static_cast<short>(lot.count);
        s.inventory.add(item,0);
    }
}
static void spawnFreight(World &w,Zone &z,const TownPlan &town,int grade) {
    const unsigned key=wardKinKey(w.m_generationSeed,town.cx,town.cy);
    const auto land=landAt(w.m_generationSeed,town.cx,town.cy,w.m_compactSettlements,w.m_livingGeography).biome;
    for(int i=0;i<2;++i) {
        const bool carrier=i!=0;
        const auto p=place(town,grade,carrier?freightDoor:marketHours(w.m_time)?freightCounter:freightBooks);
        if(int(p[0])/256!=z.m_position[0] || int(p[1])/256!=z.m_position[1])continue;
        auto *worker=new Spawn;
        const auto name=wardKinName(key,carrier?CarrierSeat:FactorSeat);
        worker->setName((name+(carrier?", Freight Carrier":", Market Factor")).c_str());
        worker->position=p;worker->spawnRadius=MarketSpawnRadius;worker->hostilityType=HostilityFriendlyNpc;
        constexpr int races[]={RaceHumanFemale,RaceElfMale,RaceDwarfFemale,RaceOrcMale,RaceFrogmanFemale,RaceGoblinMale};
        worker->race=races[((key>>(i*7))%6)];worker->level=(std::max)(1,w.levelAt(p[0],p[1]));
        worker->questZone={town.cx,town.cy,FreightMark|i};
        if(carrier) {
            // Follow the public avenue, then turn along the native freight
            // lane to the weigh yard. All legs fit the native pathfinder.
            auto *route=new WalkPathBehavior(1.15f);route->m_timer=0;
            const WardPoint outward[]={freightDoor,{-55,-5},{-31,-5},{-4,-5},{0,8},{0,28},{24,28},{46,28},{72,28},{96,28},wardDepot};
            for(const auto &p:outward)route->m_path.push_back(place(town,grade,p));
            for(int j=int(sizeof(outward)/sizeof(outward[0]))-2;j>0;--j)route->m_path.push_back(place(town,grade,outward[j]));
            worker->m_behavior=route;
        } else {
            worker->classType=marketHours(w.m_time)?ClassItemVendor:ClassNone;
            freightStock(*worker,land);worker->m_behavior=new TradeDesk(town,grade);
        }
        z.m_spawns.push_back(worker);
    }
}
static const wchar_t *freightLine(const World &w,const Creature &speaker,bool direct) {
    const auto &home=speaker.m_entityData.questZone;
    if(freightRole(home[2])<0)return nullptr;
    const bool carrier=(home[2]&1)!=0;
    if(!direct && w.m_time/100%8000>480)return nullptr;
    if(carrier) {
        const auto name=wardKinName(wardKinKey(w.m_generationSeed,home[0],home[1]),FactorSeat,true);
        thread_local std::wstring line;line.assign(name.begin(),name.end());
        line+=L" weighs the load. I take it along the square to the depot.";
        // 2.2.9: revision-7 living worlds have no dispatch scales (freight::retired).
        if(direct && w.m_marketTerritories>=3 && !(w.m_livingGeography && w.m_marketTerritories>=7))line+=L" Set three of our local goods on the dispatch scales. The waybill names the city that pays for them.";
        return line.c_str();
    }
    // After hours the desk is stowed: nothing to remark on unasked.
    if(!marketHours(w.m_time))return direct?L"The scales are stowed. Come back after the first carts arrive.":nullptr;
    const auto land=landAt(w.m_generationSeed,home[0],home[1],w.m_compactSettlements,w.m_livingGeography);
    switch(land.biome) {
    case Savanna:return L"Dry cotton by the bale. The loom is under the awning.";
    case DeadLands:return L"Silver for the bench, iron for the smith. Both lots were weighed this morning.";
    case Swamp:return L"Keep the roots in the wet cloth until you get them to the kettle.";
    case Mushroom:return L"Shimmer caps go in the shaded baskets. The pale ones go to the cook.";
    default:return L"The timber came in before dawn. The cart is loading for the depot.";
    }
}
