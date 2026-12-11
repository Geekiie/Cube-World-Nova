namespace reedwake {
namespace {
struct Visit {
    dialog_menu::Menu menu;long long traveler=0,speaker=0;int role=0,seed=0;unsigned ticket=0;
    bool direct=false; // 2.2.223: an object asked without a card; its answer is acted on at once
    plasma::Vector<3,int> address{-1,-1,-1};plasma::Vector<3,Fixed> spot{};cube::traveler::Seal seal{};
};
Visit &visit(){static Visit s;return s;}
bool present(GameController &g,const Visit &s) {
    if(!g.m_player || g.m_mapOpen || g.m_player->m_id!=s.traveler || g.m_player->m_legacySeal!=s.seal ||
       g.m_player->m_entityData.hp<=0 || g.m_world.getSeed()!=s.seed)return false;
    if(s.speaker) {
        auto *npc=g.m_world.creatureByID(s.speaker);
        return npc && npc->m_entityData.hp>0 && npc->m_entityData.spawnSlot==s.address &&
            local::resident(npc->m_entityData.questZone[2]) && Speaker+(npc->m_entityData.questZone[2]&255)==s.role &&
            plasma::Vector<3,float>(npc->m_entityData.position-g.m_player->m_entityData.position).squaredLength()<=25.f;
    }
    auto *o=g.m_world.object(s.address);return o && o->unused38==(local::Marker|s.role) && o->position==s.spot &&
        plasma::Vector<3,float>(o->position-g.m_player->m_entityData.position).squaredLength()<=25.f;
}
void send(GameController &g,int mark,int action) {
    auto &s=visit();Interaction a;a.type=s.speaker?InteractionTalk:InteractionUseObject;a.position=s.address;
    a.homeRevision=mark;a.unused12a=short(action);a.pickupKey=s.ticket;
    if(wollay::signHomeAction(g,a))g.m_player->m_interactions.push_back(a);
}
void row(dialog_menu::Menu &m,int id,const std::wstring &text) {
    dialog_menu::Choice c;c.id=id;c.label=text;m.choices.push_back(c);
}
void open(GameController &g,int role,const plasma::Vector<3,int> &address,const plasma::Vector<3,Fixed> &place,long long speaker) {
    Interaction proof;if(!wollay::signHomeAction(g,proof))return;
    static unsigned next=0;if(++next==0)++next;auto &s=visit();s=Visit{};s.ticket=next;s.speaker=speaker;
    s.role=role;s.address=address;s.spot=place;s.traveler=g.m_player->m_id;s.seal=g.m_player->m_legacySeal;s.seed=g.m_world.getSeed();
    auto &m=s.menu;m.open=true;m.banner=true;m.style=4;m.picture=role==local::ReedPipe || role==Speaker+local::Minstrel?pixel_art::Quill:pixel_art::Lantern;
    m.openedAt=GetTickCount64();m.subtitle=L"Alder mineral spring";
    const wchar_t *names[]={L"",L"Ro's broth fire",L"The reed pipe",L"The bath stone",L"Wen's loom"};
    const wchar_t *people[]={L"",L"Ro Candlepot",L"Aven Reed",L"Wen Moss"};
    m.title=speaker?people[role-Speaker]:names[role];row(m,20,speaker?L"Goodbye":L"Leave");send(g,Read,0);
    // 2.2.224 (the player: "Talking to npc's isn't supposed to bring up like a menu of options"): a resident shows no
    // choices. The host's page says what they offer this traveler now; talking does the next of it (reply).
    if(speaker){m.open=false;s.direct=true;}
}
void select(GameController &g,int id) {
    if(id==-1)return;
    if(id>=Recipe && id<=Play && present(g,visit()))send(g,Confirm,id);
    close();
}
}
bool isOpen(){return visit().menu.open;}
namespace {
int objectAction(int role){return role==local::Pot?Simmer:role==local::Bath?Bathe:role==local::ReedPipe?Play:Weave;}
}
void close(){visit()=Visit{};}
void person(GameController &g,Creature &c){int who=c.m_entityData.questZone[2]&255;
    if(who>=local::Cook && who<=local::WeaverGuest)open(g,Speaker+who,c.m_entityData.spawnSlot,c.m_entityData.position,c.m_id);}
// 2.2.223 (the player: the option card is for people only): Ro's broth fire, the reed pipe, the bath stone
// and Wen's loom are asked without a card. The host's page says what they offer this traveler now;
// the one thing each does is done at once (simmer, play, soak, weave), or its line is said if not.
void object(GameController &g,const plasma::Vector<3,int> &address,const Zone::Object &o){int role=o.unused38&255;
    if(role<local::Pot || role>local::Weaver)return;
    open(g,role,address,o.position,0);auto &s=visit();s.menu.open=false;s.direct=true;}
void reply(GameController &g,const ServerUpdates::ScarPassage &e) {
    auto &s=visit();
    if((!isOpen() && !s.direct) || e.discoveries!=s.ticket || e.layer!=s.role || e.deepest!=s.speaker || (!s.speaker && e.position!=s.spot) || !present(g,s))return;
    auto &m=s.menu;m.choices.clear();m.rows.clear();m.hovered=0;
    switch(s.role) {
    // 2.2.222: the three residents speak for themselves (their cards narrated them in the third person).
    case Speaker+local::Cook:m.body=e.move&1?L"The Reedwake pot's on. Pull up a bowl.":L"I keep the broth fire going. It wants watching.";break;
    case Speaker+local::Minstrel:m.body=e.depth?L"I've a verse for you, if you'll sit a moment.":L"I play in the Dipper after five. Come and listen.";break;
    case Speaker+local::WeaverGuest:m.body=(e.move&3)==3?L"I've brought the loom work in out of the rain.":L"I'm folding the green and amber cloth. Mind the corners.";break;
    case local::Pot:m.body=!(e.archiveDone&local::Recipe)?L"Ro knows the broth recipe.":
        !(e.move&16)?L"The broth takes a mushroom and a water flask beside the hearth.":L"The mushroom and water flask are ready.";break;
    case local::Bath:m.body=e.move&8?L"Rest here for a few moments. The water is warm.":L"The quiet soaking shelf is in the water beside this stone.";break;
    case local::ReedPipe:m.body=(e.move&64)?L"Someone is playing the pipe.":e.depth?L"Six finger holes, worn smooth.":L"Aven knows the six notes that sound over the water.";break;
    case local::Weaver:m.body=e.move&2?L"Wen has moved inside the Dipper.":!(e.move&1)?L"Wen works this loom at Reedwake.":
        !(e.move&32)?L"Lay a bundle of fiber beside the loom.":L"The fiber is ready for the loom.";break;
    }
    if(s.direct && s.speaker) {
        // Each talk does the next thing the resident offers now (Ro: a bowl, the recipe; Aven: the verse,
        // Springfriend; Wen: the mantle, Reedwake), in turn; with nothing to offer, their line is said.
        static const int order[3][2]={{Recipe+1,Recipe},{Recipe+3,Recipe+2},{Recipe+5,Recipe+4}};
        const int who=s.role-Speaker==local::Cook?0:s.role-Speaker==local::Minstrel?1:2;
        static unsigned turn[3]={0,0,0};
        int action=-1;
        for(int k=0;k<2 && action<0;++k) {
            const int a=order[who][(turn[who]+unsigned(k))%2u];
            if(e.depth&(1u<<a))action=a;
        }
        ++turn[who];
        if(action>=0)send(g,Confirm,action);
        else if(!m.body.empty())g.speakNearby(s.speaker,m.body,true);
        close();return;
    }
    if(s.direct) {
        const int action=objectAction(s.role);
        if(e.depth&(1u<<action))send(g,Confirm,action);
        else if(!m.body.empty())g.speakNearby(g.m_player->m_id,m.body,true);
        close();return;
    }
    const wchar_t *labels[]={L"",L"Ask for the broth recipe",L"Take a festival bowl",L"Ask about Springfriend",L"Listen to the verse",
        L"Ask about Reedwake",L"Trade fiber for a mantle",L"Simmer the broth",L"Soak at the stone",L"Play Aven's tune"};
    for(int action=Recipe;action<=Play;++action)if(e.depth&(1u<<action))row(m,action,labels[action]);
    row(m,20,s.speaker?L"Goodbye":L"Leave");
    if(s.speaker && !m.body.empty()){g.speakNearby(s.speaker,m.body,true);m.body.clear();}
}
bool key(GameController &g,unsigned char k){if(!isOpen())return false;select(g,dialog_menu::key(visit().menu,k,controls::binding("interact")));return true;}
void click(GameController &g){if(isOpen() && !visit().menu.rows.empty())select(g,dialog_menu::click(g,visit().menu));}
void draw(GameController &g){if(isOpen()){if(!present(g,visit()))close();else dialog_menu::draw(g,visit().menu);}}
}
