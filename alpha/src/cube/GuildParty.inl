// A posting can be accepted independently by different groups on the same day.
// Persist the participants with their accepted copy. Disconnects do not split it.
static std::string partyKey(bool story,int x,int y,int day,int slot,int kind) {
    return std::string("nova/guild/party/v1/")+(story?"story/":"job/")+std::to_string(x)+"_"+
        std::to_string(y)+"/"+std::to_string(day)+"/"+std::to_string(slot)+"/"+std::to_string(kind);
}
static std::string jobParty(const Job &j,int slot) {
    return partyKey(false,j.x,j.y,j.day,slot,j.kind);
}
static bool readParty(World &w,const std::string &key,party::Roster &r) {
    BytesIO bytes;bool found=false;
    if(!w.m_database.readOptional(key,bytes,found))return false;
    if(!found)return true;
    if(bytes.size()%sizeof(party::Link))return false;
    r.resize(bytes.size()/sizeof(party::Link));
    if(!r.empty())std::memcpy(r.data(),bytes.data(),bytes.size());
    return true;
}
template<class Save>
bool acceptTogether(World &w,const std::string &key,const Creature &lead,const Creature &who,Save save) {
    if(lead.m_legacySeal==party::Id{} || who.m_legacySeal==party::Id{})return false;
    return w.m_database.writeAtomically([&] {
        party::Roster roster;
        if(!readParty(w,key,roster))return false;
        party::join(roster,who.m_legacySeal,lead.m_legacySeal);
        return save() && w.m_database.write(key,reinterpret_cast<const char*>(roster.data()),
                                              int(roster.size()*sizeof(party::Link)));
    });
}
struct TurnIn {
    std::vector<party::Id> peers;
    std::vector<Creature*> refresh;
    bool prepare(World &w,Creature &owner,const std::string &key) {
        party::Roster roster;
        if(!readParty(w,key,roster))return false;
        std::vector<party::Id> online;
        for(auto &pair:w.m_creatures)if(partyPeer(w,owner,pair.second)) {
            online.push_back(pair.second->m_legacySeal);
            refresh.push_back(pair.second);
        }
        peers=party::others(roster,owner.m_legacySeal,online);
        return true;
    }
    void publish(World &w,ServerUpdates &out) {
        for(auto *p:refresh)
            if(std::find(peers.begin(),peers.end(),p->m_legacySeal)!=peers.end())sendJournal(w,*p,out);
    }
};
template<class T>
bool loadCopy(World &w,const std::string &key,T &copy) {
    BytesIO raw;bool found=false;
    if(!w.m_database.readOptional(key,raw,found))return false;
    if(!found)return true;
    if(raw.size()!=sizeof(T))return false;
    std::memcpy(&copy,raw.data(),sizeof(T));
    return copy.version==1;
}
static int payOrder(World &w,Creature &owner,Book &b,int n,const Job &done,ServerUpdates &out) {
    TurnIn party;
    if(!party.prepare(w,owner,jobParty(done,n)))return 0;
    auto close=[&] {
        for(const auto &id:party.peers) {
            const auto key=traveler::key("nova/guild/v1/",id.data());
            Book copy;
            if(key.empty() || !loadCopy(w,key,copy))return false;
            auto &held=copy.jobs[n];
            if(held.kind!=done.kind || held.day!=done.day || held.x!=done.x || held.y!=done.y)continue;
            held=Job{};
            if(!w.m_database.write(key,reinterpret_cast<const char*>(&copy),sizeof(copy)))return false;
        }
        return true;
    };
    const int result=pay(w,owner,b,done,out,close);
    if(result)party.publish(w,out);
    return result;
}
