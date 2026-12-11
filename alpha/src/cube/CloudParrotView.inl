// Patch 726: the choir's bird, the traveler's side (ChoirBird.h; the host's side is ChoirBird.inl). Included by
// GameController.cpp inside namespace cube.
//
// Talking to the Cloud Parrot asks it what it wants of you; the host answers with what it says and an offer,
// and a strip (the calm answer, NovaDialogMenu.h) lets you take it along or send it home: no second talk to
// accept (the player: an offer opens a choice on the screen). What it says on the way and where it sings arrive as
// notices and are spoken in its own bubble. A traveler who has heard the whole song finds an animal again.
namespace choir {
namespace {
struct Known { int seed=0; long long player=0; int stage=-1; };
Known &known() { static Known k; return k; }
struct Strip {
    dialog_menu::Menu menu;
    long long traveler=0,bird=0; int seed=0;
    plasma::Vector<3,int> address{-1,-1,-1};
};
Strip &strip() { static Strip s; return s; }
long long &asked() { static long long id=0; return id; }
void send(GameController &g,const plasma::Vector<3,int> &address,int code) {
    if(!g.m_player) return;
    Interaction a; a.type=InteractionTalk; a.position=address; a.homeRevision=code;
    if(wollay::signHomeAction(g,a)) g.m_player->m_interactions.push_back(a);
}
bool present(GameController &g,const Strip &s) {
    if(!g.m_player || g.m_mapOpen || g.m_player->m_id!=s.traveler || g.m_player->m_entityData.hp<=0 ||
       g.m_world.getSeed()!=s.seed) return false;
    const Creature *bird=g.m_world.creatureByID(s.bird);
    return bird && bird->m_entityData.hp>0 && bird->m_entityData.spawnSlot==s.address &&
           plasma::Vector<3,float>(bird->m_entityData.position-g.m_player->m_entityData.position).squaredLength()<=10.f*10.f;
}
void select(GameController &g,int id) {
    if(id==-1) return;
    auto &s=strip();
    if((id==Carry || id==Release) && present(g,s)) send(g,s.address,id);
    close();
}
}
void forget() { known()=Known{}; asked()=0; close(); }
bool callable(const Creature &c) {
    const auto &e=c.m_entityData;
    if(!bird(e.race,e.questZone[2],e.hostilityType,e.name)) return false;
    return known().stage<Verses;
}
void ask(GameController &g,Creature &bird) {
    if(!g.m_player) return;
    auto &k=known();
    if(k.seed!=g.m_world.getSeed() || k.player!=g.m_player->m_id) k=Known{g.m_world.getSeed(),g.m_player->m_id,-1};
    asked()=bird.m_id;
    send(g,bird.m_entityData.spawnSlot,Ask);
}
void receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player || e.player!=g.m_player->m_id) return;
    auto &k=known();
    if(k.seed!=g.m_world.getSeed() || k.player!=g.m_player->m_id) k=Known{g.m_world.getSeed(),g.m_player->m_id,-1};
    if(e.reply==Stage) {
        k.stage=std::clamp(int(e.layer),0,Verses);
        if(k.stage>=Verses) close();
        return;
    }
    if(e.reply==Say) {
        const wchar_t *words=line(int(e.layer));
        if(*words) g.speakNearby(e.anchor,words,true);
        return;
    }
    if(e.reply==Answer) {
        legends::choirAnswer(e.position);
        return;
    }
    if(e.reply!=Offer) return;
    Creature *bird=g.m_world.creatureByID(e.anchor);
    if(!bird || e.anchor!=asked()) return;
    k.stage=std::clamp(int(e.layer),0,Verses-1);
    auto &s=strip(); s=Strip{};
    s.traveler=g.m_player->m_id; s.bird=bird->m_id; s.seed=g.m_world.getSeed(); s.address=bird->m_entityData.spawnSlot;
    auto &m=s.menu; m.open=true; m.openedAt=GetTickCount64(); m.strip=true; m.speaker=bird->m_id;
    const bool carried=e.depth==1;
    // The strip keeps the bird's bubble up while it shows; say so before it speaks, or the first frame's
    // speech pass (pointer shown, nobody being heard yet) clears the bubble at once.
    dialog_menu::listening().speaker=bird->m_id; dialog_menu::listening().at=GetTickCount64();
    // Asked again while it rides with you, it tells the way; otherwise it says what it wants.
    g.speakNearby(bird->m_id,line(carried?Way0+k.stage:Offer0+k.stage),true);
    if(carried) m.choices={{Release,L"Send it home"},{20,L"Keep it with you"}};
    else m.choices={{Carry,L"Take it along"},{20,L"Not now"}};
    m.choices[0].primary=true;
}
bool isOpen() { return strip().menu.open; }
void close() { strip()=Strip{}; }
bool key(GameController &g,unsigned char k) {
    if(!isOpen()) return false;
    const int id=dialog_menu::key(strip().menu,k,controls::binding("interact"));
    if(id==-2) { close(); return true; }
    select(g,id); return true;
}
void click(GameController &g) {
    if(!isOpen() || strip().menu.rows.empty()) return;
    const int id=dialog_menu::click(g,strip().menu);
    if(id==-2) close(); else select(g,id);
}
void draw(GameController &g) {
    if(!isOpen()) return;
    if(!present(g,strip())) { close(); return; }
    dialog_menu::draw(g,strip().menu);
}
}
