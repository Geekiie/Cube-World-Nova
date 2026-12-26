void furnishFoundryPump(World &w,Zone &zone) {
    if(zone.m_pumpAxisY<0 || zone.m_pumpIndex>=0)return;
    const auto p=PumpBay::from(zone);
    Zone::Object hand;
    hand.type=StaticObjectLever;hand.unused38=FoundryPump;
    hand.position={Fixed(p.x)+.5f,Fixed(p.y)+3.75f,Fixed(p.bed)+4.75f};
    hand.size={3.5f,1.25f,3.5f};hand.rotation=0;hand.active=StaticObjectInactive;
    bool drained=false;
    if(!w.m_client && readPump(w,zone,drained) && drained) {
        hand.active=StaticObjectActive;hand.transitionTime=PumpRunMs;
        zone.m_pumpStage=3;movePumpWater(w,zone,3,nullptr);
    }
    zone.m_pumpIndex=int(zone.m_objects.size());
    zone.m_objects.push_back(hand);
}

// The reservoir follows the last historic fixed slots. Both caches use
// normal stocked chest persistence and the ordinary co-op spill path.
void stockReservoir(World &w,Zone &zone) {
    const auto bay=PumpBay::from(zone);
    for(int i=0;i<2;++i) {
        const auto p=reservoir::caches[i];
        const int x=bay.x+p.x,y=bay.y-p.d;
        const int level=encounterLevel(w.m_generationSeed,x,y,i?3:1,w.m_compactSettlements,w.m_livingGeography);
        Zone::Object chest;
        chest.type=StaticObjectChest;chest.unused38=0x52535652;
        chest.active=StaticObjectStockedChest;chest.rotation=i?1:3;
        chest.size={3.f,2.f,2.f};
        chest.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(bay.bed+reservoir::grade(p.d)+1)};
        chest.inventory.m_inventoryTabs.resize(5);
        chest.inventory.add(w.randomItem(level,i?ItemRarityPurple:ItemRarityBlue));
        chest.inventory.add(w.randomItem(level,i?ItemRarityBlue:ItemRarityGreen));
        zone.m_objects.push_back(chest);
    }
}

// Splitting the patrols between the two banks lets a traveler choose
// a route. No surface or upper-floor residents are converted.
void furnishReservoir(World &w,Zone &zone) {
    const auto bay=PumpBay::from(zone);
    struct Post {int x,d,race;};
    constexpr Post watch[]={
        {-6,51,RaceBat},{-13,58,RaceBat},{-19,67,RaceBarkBeetle},
        {-25,77,RaceInsectGuard},{-14,90,RaceSpitter},{11,98,RaceCrab},
        {18,61,RaceRockling},{33,73,RaceRockling},{44,81,RaceGolem},
        {62,65,RaceSkeleton},{69,64,RaceSkeleton},{94,78,RaceSpitter},
        {72,106,RaceSeaCrab},{87,102,RaceSeaCrab},{102,82,RaceCyclops}
    };
    for(const auto &guard:watch) {
        const int x=bay.x+guard.x,y=bay.y-guard.d;
        auto *s=new Spawn;
        s->race=guard.race;s->hostilityType=HostilityEnemy;s->spawnRadius=55.f;
        s->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(bay.bed+reservoir::grade(guard.d)+1)};
        s->level=encounterLevel(w.m_generationSeed,x,y,guard.race==RaceCyclops?3u:unsigned(guard.d%4),
                                w.m_compactSettlements,w.m_livingGeography);
        zone.m_spawns.push_back(s);
    }
}

void useFoundryPump(World &w,Zone &zone,Creature &player,const Interaction &action,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || player.m_entityData.hp<=0 ||
       player.m_entityData.hostilityType!=HostilityPlayer || zone.m_pumpAxisY<0 ||
       action.position[0]!=zone.m_position[0] || action.position[1]!=zone.m_position[1] ||
       action.position[2]!=zone.m_pumpIndex || zone.m_pumpIndex<0 ||
       zone.m_pumpIndex>=int(zone.m_objects.size()))return;
    auto &hand=zone.m_objects[zone.m_pumpIndex];
    if(hand.unused38!=FoundryPump || hand.active==StaticObjectActive ||
       !w.canTouch(player.sightPosition(),hand,5.f))return;
    traveler::Seal signer{};
    std::copy_n(action.homeOwner,signer.size(),signer.begin());
    if(signer==traveler::Seal{} || signer!=player.m_legacySeal)return;
    bool already=false;
    const auto p=PumpBay::from(zone);
    const PumpReceipt stamp{w.m_generationSeed,p.x,p.y,p.bed,signer};
    if(!w.m_database.writeAtomically([&] {
        if(!readPump(w,zone,already))return false;
        return already || w.m_database.write(pumpKey(zone),reinterpret_cast<const char*>(&stamp),sizeof(stamp));
    }))return;
    hand.active=StaticObjectActive;
    hand.transitionTime=already?PumpRunMs:0;
    if(already){zone.m_pumpStage=3;movePumpWater(w,zone,3,&out);}
    out.objects.emplace_back(action.position,hand);
    if(!already){
        ServerUpdates::SoundPacket sound;
        sound.position=hand.position;sound.position[2]+=1.75f;
        sound.volume=.84f;sound.pitch=1.f;sound.sound=FoundryPumpStroke;out.sounds.push_back(sound);
    }
}
void stepFoundryPump(World &w,Zone &zone,const Zone::Object &hand,ServerUpdates &out) {
    if(w.m_client || hand.active!=StaticObjectActive || zone.m_pumpStage==3)return;
    const int t=hand.transitionTime;
    const int stage=t>=2530?3:t>=1540?2:t>=720?1:0;
    if(stage<=zone.m_pumpStage)return;
    zone.m_pumpStage=stage;
    movePumpWater(w,zone,stage,&out);
}
void snapshotFoundryPump(World &w,Zone &zone,ServerUpdates &out) {
    if(zone.m_pumpIndex>=0)movePumpWater(w,zone,zone.m_pumpStage,&out,true);
}
