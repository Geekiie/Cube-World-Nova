namespace {
using zone_identity::Key;
using zone_identity::Word;
bool identifiedZone(const Zone &z) {
    return z.m_cavernLandscape && !z.m_depthTrimmed && z.m_depthTownX>=0 && z.m_depthPlan.count>0;
}
std::array<Word,4> locationKey(const Zone &z) {
    return {Word(z.m_position[0]),Word(z.m_position[1]),Word(z.m_depthTownX),Word(z.m_depthTownY)};
}
Key spawnIdentity(const Spawn &s) {
    const auto id=static_cast<std::uint64_t>(s.creatureId);
    return {Word(id),Word(id>>32),Word(s.questZone[0]),Word(s.questZone[1]),Word(s.questZone[2]),Word(s.race),
            zone_identity::checksum(s.name,strnlen(s.name,sizeof s.name)),0};
}
Key fixtureIdentity(const Zone::Object &o) {
    Key k{Word(o.type),Word(o.unused38)};
    if(town_depths::expeditionFixture(o.unused38))return k;
    for(int i=0;i<3;++i){auto n=static_cast<std::uint64_t>(o.position[i].raw);k[2+i*2]=Word(n);k[3+i*2]=Word(n>>32);}
    return k;
}
void writeIdentities(BytesIO &stream,const Zone &z,int fixed) {
    if(!identifiedZone(z))return;
    const auto loc=locationKey(z);
    std::vector<Word> payload(loc.begin(),loc.end());payload.resize(6);
    auto entry=[&](const Key &k,Word a,Word b) {
        payload.insert(payload.end(),k.begin(),k.end());payload.push_back(a);payload.push_back(b);
    };
    for(int i=0;i<int(z.m_spawns.size());++i) {
        if((i>=z.m_scarPeopleFirst && i<z.m_scarPeopleFirst+z.m_scarPeopleCount) ||
           (i>=z.m_redWatch.first && i<z.m_redWatch.first+z.m_redWatch.count))continue;
        const auto &s=*z.m_spawns[i];entry(spawnIdentity(s),Word(s.respawnTimeRemaining),Word(s.deathDay));++payload[4];
    }
    z.m_shopSlots.visit(fixed,[&](int i) {
        if(i<0 || (i>=z.m_scarStationsFirst && i<z.m_scarStationsFirst+z.m_scarStationsCount))return;
        const auto &o=z.m_objects[i];entry(fixtureIdentity(o),o.active,0);++payload[5];
    });
    const auto bytes=Word(payload.size()*sizeof(Word));
    const Word footer[]={zone_identity::Stamp,bytes,zone_identity::checksum(payload.data(),bytes),~zone_identity::Stamp};
    stream.write(payload.data(),int(bytes));stream.write(footer,sizeof footer);
}
void restoreIdentities(Zone &z,zone_identity::Saved &saved) {
    zone_identity::Status state;
    for(auto *s:z.m_spawns)if(s && zone_identity::take(saved.spawns,spawnIdentity(*s),state)){
        s->respawnTimeRemaining=static_cast<int>(state[0]);s->deathDay=static_cast<int>(state[1]);
    }
    for(auto &o:z.m_objects){
        if(!zone_identity::take(saved.objects,fixtureIdentity(o),state))continue;
        if(town_depths::expeditionFixture(o.unused38) && (o.unused38&255)!=12)continue;
        o.active=static_cast<unsigned char>(state[0]);
    }
}
zone_identity::Legacy legacyExpedition(const Zone &z,const unsigned char *data,int size,int prefix,int fixed) {
    std::array<zone_identity::VaultSlots,zone_identity::Floors> vaults{};
    for(int i=prefix;i<fixed;++i) {
        const int tag=z.m_objects[i].unused38;if(!town_depths::expeditionFixture(tag))continue;
        const int f=(tag>>8)&15,role=tag&255;
        if(role==12)vaults[f].chest=true;
        else if(role>=13 && role<=15)++vaults[f].following;
    }
    return zone_identity::legacy(data,size,z.m_shopSlots.storedCount(prefix),vaults,z.m_depthPlan.count);
}
}
