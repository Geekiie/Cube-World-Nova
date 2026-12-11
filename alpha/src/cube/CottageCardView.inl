namespace cottage_card {
// 2.2.223 (the player: the option card is for people only): the cottage's deed, crate, cupboard, trophy stand
// and pet berth have no card. A touch asks the host for the furnishing's page (its revision and what
// lies by it) and, on the answer, does the one thing at once: sign the deed or build the east wing
// with the logs laid by it, store the nearest item set beside the crate, take the last thing put in
// the cupboard, exhibit or take down the spirit, park or collect the companion. When there is nothing
// to do, the traveler says why.
namespace {
struct Ask {
    plasma::Vector<3,int> address{-1,-1,-1};
    plasma::Vector<3,Fixed> place{};
    long long player=0;
    int seed=0,role=0;
    unsigned ticket=0;
    decltype(Creature::m_legacySeal) owner{};
    unsigned long long at=0;
};
Ask &asked(){static Ask a;return a;}
bool current(GameController &g,const Ask &c) {
    if(!c.ticket || !g.m_player || g.m_mapOpen || g.m_player->m_entityData.hp<=0 || g.m_player->m_id!=c.player ||
       g.m_player->m_legacySeal!=c.owner || g.m_world.getSeed()!=c.seed || GetTickCount64()-c.at>8000)return false;
    const auto *o=g.m_world.object(c.address);
    return o && wollay::isHome(*o) && wollay::homeRole(*o)==c.role && o->position==c.place &&
        plasma::Vector<3,float>(o->position-g.m_player->m_entityData.position).squaredLength()<=49.f;
}
bool send(GameController &g,const Ask &c,short action,int revision) {
    Interaction a;a.type=InteractionUseObject;a.position=c.address;a.unused12a=action;a.pickupKey=c.ticket;a.homeRevision=revision;
    if(!wollay::signHomeAction(g,a))return false;
    g.m_player->m_interactions.push_back(a);return true;
}
}
void close(){asked()=Ask{};}
void open(GameController &g,const plasma::Vector<3,int> &address,const Zone::Object &o) {
    if(!g.m_player || !wollay::isHome(o))return;
    Interaction signature;if(!wollay::signHomeAction(g,signature))return;
    static unsigned next=0;if(++next==0)++next;
    auto &c=asked();c=Ask{};c.address=address;c.place=o.position;c.role=wollay::homeRole(o);
    c.player=g.m_player->m_id;c.seed=g.m_world.getSeed();c.owner=g.m_player->m_legacySeal;c.ticket=next;c.at=GetTickCount64();
    send(g,c,Read,0);
}
void reply(GameController &g,const ServerUpdates::ScarPassage &e) {
    const Ask c=asked();
    if(e.reply!=Page || e.discoveries!=c.ticket || e.position!=c.place || e.move!=c.role || !current(g,c))return;
    close();
    const bool keeper=e.archiveDone==Keeper;
    const int tier=e.layer,revision=int(e.depth);
    const long long filled=e.deepest,nearby=e.anchor;
    std::wstring why;
    bool act=false;
    if(e.archiveDone==Unavailable)why=L"I can't make out the deed just now.";
    else if(!keeper)why=L"This cottage bears another traveler's seal.";
    else if(c.role==wollay::Deed) {
        if(!tier)act=true;
        else if(tier==1) {
            act=nearby>=3;
            if(!act)why=L"Three logs laid by the deed would build the east wing.";
        } else why=L"My seal is on the deed. The east wing is complete.";
    } else if(!tier)why=L"The deed by the path is still unsigned.";
    else if(c.role==wollay::Deposit) {
        act=filled<24 && nearby>0;
        if(!act)why=filled>=24?L"The crate is full.":L"I'll set the item down beside the crate first.";
    } else if(c.role==wollay::Withdraw) {
        act=filled>0;
        if(!act)why=L"The cupboard is empty.";
    } else if(tier<2)why=L"This belongs in the east wing.";
    else {
        act=nearby!=0;
        if(!act)why=c.role==wollay::Trophy?L"A boss spirit laid beside the stand would rest here.":
            L"A companion set down beside the berth would shelter here.";
    }
    if(act)send(g,c,0,revision);
    else if(!why.empty())g.speakNearby(g.m_player->m_id,why,true);
}
}
