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
    // The working anvil occupies the far end of the inspection shelf.
    // Its entry has a physical grate, roof and side jambs while the sump is full.
    Zone::Object anvil;
    anvil.type=StaticObjectAnvil;anvil.rotation=1;
    anvil.position={Fixed(p.x)+.5f,Fixed(p.y)-11.5f,Fixed(p.bed-2)};
    anvil.size={2.4f,1.15f,1.35f};
    zone.m_objects.push_back(anvil);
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
