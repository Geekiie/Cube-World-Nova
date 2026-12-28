// Add these after the original Crown households, before the permanent range
// is rotated ahead of daily patrols. The offsets do not depend on zone order.
void populateMarket(World &w,Zone &zone,const CrownPlan &p) {
    if(!w.m_livingGeography || !w.m_hasMarketWard || p.span!=CrownApproach)return;
    // The four Crown professions also have a server-side daily shelf. Each
    // physical booth gets its own stock record and the normal purchase receipts.
    struct Trade { int role,shop; const char *title; };
    static constexpr Trade trades[]={
        {38,StockBakery,"Baker"},{36,settlement::Herbalist,"Herbalist"},
        {33,settlement::Materials,"Smith"},{40,settlement::Grocer,"Chandler"}
    };
    static constexpr int races[]={RaceDwarfMale,RaceHumanFemale,RaceElfFemale,RaceGoblinMale,
                                  RaceFrogmanFemale,RaceOrcMale,RaceHumanMale,RaceLizardmanFemale};
    int land=-1;
    bool cold=false;
    for(int gy=-6;gy<=5;++gy)for(int gx=-6;gx<=5;++gx) {
        const int cx=64*gx+32,cy=64*gy+32;
        const auto centre=crownWorld(p,cx,cy);
        // A market is entirely inside one aligned 64-block cell.
        if(centre.u/256!=zone.m_position[0] || centre.v/256!=zone.m_position[1])continue;
        const auto lot=royalLot(p,gx,gy);
        if(!lot.garden || largest(magnitude(lot.x),magnitude(lot.y))<90 ||
           magnitude(lot.y-canalBank(lot.x))<50)continue;
        if(land<0) {
            land=int(landAt(w.m_generationSeed,p.cx,p.cy,w.m_compactSettlements,true).biome);
            cold=w.blendedTemperature(p.cx,p.cy)<.3f;
        }
        const unsigned key=landHash(p.key^0x4d4b5453u,gx,gy);
        auto at=[&](int i,int j){return crownWorld(p,cx+i,cy+j);};
        auto place=[&](int seat,int role,int job,WardPoint home,WardPoint next,const std::string &name) -> Spawn * {
            // Existing shops use FirstResident + lot.index. Reserve 0x8000
            // onward within that ledger for stalls and keep visitors outside.
            const long long id=(seat<4?0x435240008000LL:0x435260000000LL)+8*lot.index+seat;
            for(const auto *old:zone.m_spawns)if(old && old->creatureId==id)return nullptr;
            auto *resident=addResident(w,zone,p,home,next,role,races[(key+seat*3)&7u],job,name.c_str());
            if(!resident)return nullptr;
            resident->creatureId=id;
            fillAppearance(resident->race,resident->appearance,nullptr);
            w.equip(resident,false);
            return resident;
        };
        for(int seat=0;seat<4;++seat) {
            const int sx=(seat&1)?1:-1,sy=(seat&2)?1:-1;
            const auto &trade=trades[seat];
            const auto counter=at(sx*14,sy*11);
            const auto name=wardKinName(key,seat,true)+" "+trade.title;
            auto *vendor=place(seat,trade.role,ClassItemVendor,counter,counter,name);
            if(!vendor)continue;
            vendor->rotation=sy<0?0.f:180.f;
            vendor->questZone[2]=CrownTravelerTag|trade.role|(int(HouseDuty::AtCounter)<<8);
            stockShop(w,*vendor,trade.shop,int(settlement::SeatTier),land,cold,
                      (std::max)(1,vendor->level),landHash(key,lot.index,seat));
        }
        // A weaver and a cooper from the relays browse opposite rows. Each
        // stops near the counter, then returns along its own side of the well.
        const int pair=key&8u?1:-1;
        for(int n=0;n<2;++n) {
            const int sx=n?1:-1,sy=sx*pair;
            auto *shopper=place(4+n,70+(n?RingCooper:RingWeaver),n?ClassCarpenter:ClassTailor,
                                at(sx*9,sy*6),at(sx*14,sy*6),wardKinName(key,4+n));
            if(!shopper)continue;
            auto *walk=static_cast<WalkPathBehavior *>(shopper->m_behavior);
            const auto end=at(sx*18,sy*6);
            const Position counter=walk->m_path[1];
            walk->m_path.emplace_back(Fixed(end.u)+.5f,Fixed(end.v)+.5f,Fixed(crownTravelGrade(w,p,end.u,end.v)+1));
            walk->m_path.push_back(counter);
        }
        // This short watch route crosses neither the fountain nor a stall.
        const int watch=(key&16u)?20:-20;
        place(6,20,ClassWarrior,at(watch,6),at(watch,-6),"Market Warden");
    }
}
