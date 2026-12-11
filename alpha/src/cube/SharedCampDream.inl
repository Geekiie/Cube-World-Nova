// The first shared dream with each traveler survives the moving tent.
struct DreamPartner { CampOwnerSeal partner{}; legacy::NamedPlace leaf{}; };
static_assert(sizeof(DreamPartner)==48,"Saved dream partner");
static std::string dreamBook(const Creature &who) {
    return traveler::key("nova/travel-camp/shared-dreams/v1/",who.m_legacySeal.data());
}
static bool readDreams(Database &db,const std::string &key,std::vector<DreamPartner> &entries) {
    BytesIO bytes;bool found=false;
    if(key.empty() || !db.readOptional(key,bytes,found)) return false;
    if(!found) return true;
    if(bytes.size()%sizeof(DreamPartner) || bytes.size()/sizeof(DreamPartner)>4096) return false;
    entries.resize(bytes.size()/sizeof(DreamPartner));
    if(!entries.empty()) std::memcpy(entries.data(),bytes.data(),bytes.size());
    for(const auto &entry:entries) if(entry.partner==CampOwnerSeal{} || !entry.leaf.valid()) return false;
    return true;
}
static void sendDream(const DreamPartner &record,int index,const Creature &who,int seed,ServerUpdates &out) {
    auto reply=legacy::namedPlacePage(record.leaf,who.m_id,seed,CampDreamPage);
    reply.archiveDone=index+1;
    out.scarPassages.push_back(reply);
}
static void reopenDreams(World &world,Creature &player,ServerUpdates &out) {
    if(player.m_campDreamReplayIndex<0 || player.m_legacySeal==CampOwnerSeal{}) return;
    std::vector<DreamPartner> entries;
    if(!readDreams(world.m_database,dreamBook(player),entries)) return;
    const int end=(std::min)(int(entries.size()),player.m_campDreamReplayIndex+8);
    while(player.m_campDreamReplayIndex<end) {
        const int i=player.m_campDreamReplayIndex++;
        sendDream(entries[i],i,player,world.getSeed(),out);
    }
    if(end==int(entries.size())) player.m_campDreamReplayIndex=-1;
}
static bool recordDreamFor(World &world,const Creature &sleeper,const Creature &partner,
                          const Zone::ObjectState &fire,DreamPartner &added,int &ordinal) {
    const auto key=dreamBook(sleeper);
    std::vector<DreamPartner> entries;
    if(!readDreams(world.m_database,key,entries)) return false;
    for(const auto &entry:entries) if(entry.partner==partner.m_legacySeal) return true;
    if(entries.size()>=4096) return false;
    added.partner=partner.m_legacySeal;
    std::memcpy(added.leaf.name,partner.m_entityData.name,sizeof(added.leaf.name)-1);
    added.leaf.x=int(fire.position[0]);added.leaf.y=int(fire.position[1]);added.leaf.z=int(fire.position[2]);added.leaf.day=world.m_day;
    if(!added.leaf.valid()) return false;
    ordinal=int(entries.size());entries.push_back(added);
    return world.m_database.write(key,reinterpret_cast<const char *>(entries.data()),int(entries.size()*sizeof(DreamPartner)));
}
static bool finishSharedDream(World &world,Zone &zone,Creature &first,Creature &second,ServerUpdates &out) {
    if(first.m_legacySeal==CampOwnerSeal{} || second.m_legacySeal==CampOwnerSeal{} ||
       first.m_legacySeal==second.m_legacySeal || !first.m_entityData.name[0] || !second.m_entityData.name[0]) return false;
    std::vector<Camp> camps;
    if(!readCamps(world,camps,false)) return false;
    Camp *camp=placed(camps,zone);
    if(!camp) return false;
    const bool firstAtCamp=!camp->dreamed;
    DreamPartner a,b;int ai=-1,bi=-1;
    const auto &fire=zone.m_objects[zone.m_travelCampBase+Hearth];
    if(!world.m_database.writeAtomically([&]{
        if(firstAtCamp) {
            if(camp->revision>=0xfffff) return false;
            camp->dreamed=1;++camp->revision;
            if(!saveCamps(world,zone,camps)) return false;
        }
        return recordDreamFor(world,first,second,fire,a,ai) && recordDreamFor(world,second,first,fire,b,bi);
    })) return false;
    if(firstAtCamp) { showCamp(world,zone,*camp,&out);chime(out,first,1.35f); }
    if(ai>=0) sendDream(a,ai,first,world.getSeed(),out);
    if(bi>=0) sendDream(b,bi,second,world.getSeed(),out);
    return true;
}
