// Read only when a real charged blow could advance this particular weapon.
unsigned rememberBlow(World &world,Creature &owner,Item &blade,Creature &foe) {
    const unsigned prior=blade.flags;
    // 2.2.39: a kindred weapon wakes its own way (WeaponSpirits.inl), and no new ordinary weapon begins the
    // old three-day witness: spirits belong to the rare weapons that carry one. A weapon already one or two
    // witnesses along may still finish (Dawncleft and Nightskein stay in the world).
    if((prior&Kindred) || !(prior&ProgressMask))return prior;
    const unsigned next=deepen(prior,foe.isBoss() || world.m_time>=20*3600000 || world.m_time<5*3600000);
    if(next==prior)return prior;
    const std::string root=traveler::key("nova/weapon-witness/v1/",owner.m_legacySeal.data());
    // Old solo and synthetic worlds can lack a traveler seal. Retain their
    // native item flags and the original in-session distinct-foe rule.
    if(root.empty() || !world.m_database.isOpen()) {
        if(owner.m_journey.witness==foe.m_id)return prior;
        owner.m_journey.witness=foe.m_id;return next;
    }
    const std::string key=root+"/"+std::to_string(fingerprint(blade));
    // This function is the only writer of both records, so a read-through copy per
    // world session stands in for the database once a weapon has been read: after the
    // daily gate closes, further charged blows that day no longer cost two SQLite reads
    // on the host step. The copy is dropped when another world or save is opened.
    struct Witness { long long witnessed[3]{}; int lastDay=-1; };
    struct Ledger { const World *world=nullptr; int seed=0; std::map<std::string,Witness> entries; };
    static Ledger ledger;
    if(ledger.world!=&world || ledger.seed!=world.getSeed() || ledger.entries.size()>512) {
        ledger.world=&world;ledger.seed=world.getSeed();ledger.entries.clear();
    }
    const std::string dayKey=key+"/day";
    auto cached=ledger.entries.find(key);
    if(cached==ledger.entries.end()) {
        Witness read;
        BytesIO bytes;bool found=false;
        if(!world.m_database.readOptional(key,bytes,found))return prior;
        if(found) {
            if(bytes.size()!=sizeof(read.witnessed))return prior;
            bytes.read(read.witnessed,sizeof(read.witnessed));
        }
        BytesIO stamp;bool stamped=false;
        if(!world.m_database.readOptional(dayKey,stamp,stamped))return prior;
        if(stamped && stamp.size()==int(sizeof(read.lastDay)))stamp.read(&read.lastDay,sizeof(read.lastDay));
        cached=ledger.entries.emplace(key,read).first;
    }
    long long witnessed[3];
    for(int i=0;i<3;++i)witnessed[i]=cached->second.witnessed[i];
    const int lastDay=cached->second.lastDay;
    const unsigned step=(std::min)(2u,(prior&ProgressMask)>>2);
    for(unsigned i=0;i<step;++i)if(witnessed[i]==foe.m_id)return prior;
    // A disconnect after the evidence was saved but before the individual
    // item-flag packet arrived can re-apply that step on another legal hit.
    if(witnessed[step]==foe.m_id)return next;
    // The spirit stirs at most once per in-game day. A weapon cannot wake in a
    // single fight; its three witnessed blows span three separate days.
    if(step>0 && lastDay>=0 && world.m_day<=lastDay)return prior;
    witnessed[step]=foe.m_id;
    const int today=world.m_day;
    const bool saved=world.m_database.writeAtomically([&] {
        return world.m_database.write(key,reinterpret_cast<const char*>(witnessed),sizeof(witnessed)) &&
               world.m_database.write(dayKey,reinterpret_cast<const char*>(&today),sizeof(today));
    });
    if(!saved) { ledger.entries.erase(key); return prior; }
    for(int i=0;i<3;++i)cached->second.witnessed[i]=witnessed[i];
    cached->second.lastDay=today;
    return next;
}
bool takeLastWard(World &world,Creature &actor) {
    if(actor.m_journey.limit)return false;
    // The last ward is a rare reprieve, not a combat cooldown: at most once
    // per in-game day for each traveler, kept across reloads and reconnects.
    const auto key=traveler::key("nova/last-ward/v2/",actor.m_legacySeal.data());
    if(!key.empty() && world.m_database.isOpen()) {
        int lastDay=-1;BytesIO packet;bool found=false;
        if(!world.m_database.readOptional(key,packet,found))return false;
        if(found) {
            if(packet.size()!=sizeof(lastDay))return false;
            packet.read(&lastDay,sizeof(lastDay));
            if(lastDay>=world.m_day)return false;
        }
        const int today=world.m_day;
        if(!world.m_database.write(key,reinterpret_cast<const char*>(&today),sizeof(today)))return false;
        // The saved world day is the only gate. A short hold covers the ward
        // itself, so a night's sleep and a reconnect agree with the record.
        actor.m_journey.limit=6500;return true;
    }
    // A world without a traveler seal keeps an in-session day of real time.
    actor.m_journey.limit=8640000;return true;
}
bool takeForbiddenRite(World &world,Creature &actor) {
    // The forbidden rite scars the land for good and costs the caster blood.
    // It answers at most once per in-game day for each traveler, never as a
    // repeatable attack.
    if(actor.m_journey.forbiddenRest)return false;
    const auto key=traveler::key("nova/forbidden-rite/v1/",actor.m_legacySeal.data());
    if(!key.empty() && world.m_database.isOpen()) {
        int lastDay=-1;BytesIO packet;bool found=false;
        if(!world.m_database.readOptional(key,packet,found))return false;
        if(found) {
            if(packet.size()!=sizeof(lastDay))return false;
            packet.read(&lastDay,sizeof(lastDay));
            if(lastDay>=world.m_day)return false;
        }
        const int today=world.m_day;
        if(!world.m_database.write(key,reinterpret_cast<const char*>(&today),sizeof(today)))return false;
        actor.m_journey.forbiddenRest=3600;return true;
    }
    actor.m_journey.forbiddenRest=8640000;return true;
}
void spiritVoice(World &world,Creature &owner,unsigned signature,ServerUpdates &out) {
    Cue cue{};cue.actor=owner.m_id;cue.worldSeed=world.getSeed();
    cue.art=SpiritSpeechCue;cue.before=nightSpirit(signature)?1u:0u;
    out.journeyCues.push_back(cue);
    ServerUpdates::SoundPacket words;words.position=owner.sightPosition();
    words.sound=cue.before?NightWhisper:DawnWhisper;words.volume=.72f;
    out.sounds.push_back(words);
}
bool companyLeaf(World &world,Creature &owner,Art result,legacy::NamedPlace &leaf,Creature *other=nullptr,
                 Creature *target=nullptr) {
    const auto root=traveler::key("nova/party-arts/v1/",owner.m_legacySeal.data());
    if(root.empty() || !world.m_database.isOpen())return false;
    const auto key=root+"/"+std::to_string(int(result));
    BytesIO bytes;bool found=false;
    if(!world.m_database.readOptional(key,bytes,found))return false;
    if(found) {
        if(bytes.size()!=sizeof(leaf))return false;
        bytes.read(&leaf,sizeof(leaf));
        return leaf.valid();
    }
    if(!other || !target)return false;
    std::memcpy(leaf.name,other->m_entityData.name,sizeof(leaf.name)-1);
    const auto site=toBlock(target->m_entityData.position);
    leaf.x=site[0];leaf.y=site[1];leaf.z=site[2];leaf.day=world.m_day;
    return leaf.valid() && world.m_database.write(key,reinterpret_cast<const char*>(&leaf),sizeof(leaf));
}
void sendCompany(World &world,Creature &owner,Art result,const legacy::NamedPlace &leaf,ServerUpdates &out) {
    auto page=legacy::namedPlacePage(leaf,owner.m_id,world.getSeed(),CompanyArtPage);
    page.archiveDone=int(result);out.scarPassages.push_back(page);
}
void recordCompany(World &world,Creature &first,Creature &answer,Creature &target,Art result,ServerUpdates &out) {
    legacy::NamedPlace a,b;
    if(!world.m_database.isOpen() || !world.m_database.writeAtomically([&]{
        return companyLeaf(world,first,result,a,&answer,&target) && companyLeaf(world,answer,result,b,&first,&target);
    }))return;
    sendCompany(world,first,result,a,out);sendCompany(world,answer,result,b,out);
}
void recallCompany(World &world,Creature &owner,ServerUpdates &out) {
    for(Art result:{Fusion,FollowUp,Finisher,ConcordCircle,ConcordSkyfall,ConcordCross,ConcordRiposte}) { // 2.2.40: concords
        legacy::NamedPlace leaf;
        if(companyLeaf(world,owner,result,leaf))sendCompany(world,owner,result,leaf,out);
    }
}
