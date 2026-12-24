// Directions come from this street's present occupants. The quiet fallback
// never assigns a landmark to a town that lacks it.
static const wchar_t *nearbyTrade(const Creature &person) {
    if(const wchar_t *counter=wollay::householdShopName(person))return counter;
    if(person.m_entityData.appearance.appearanceFlags&(1<<AppearanceFlagClassMaster)) {
        switch(person.m_entityData.classType) {
            case ClassWarrior:return L"The warrior trainer";
            case ClassRanger:return L"The ranger trainer";
            case ClassMage:return L"The mage trainer";
            case ClassRogue:return L"The rogue trainer";
            case ClassRunekeeper:return L"The Runekeeper trainer";
            default:break;
        }
    }
    switch(person.m_entityData.classType) {
        case ClassWeaponVendor:return L"The weapon seller";
        case ClassArmorVendor:return L"The armour seller";
        case ClassItemVendor:return L"The supplies seller";
        case ClassAnalyzer:return L"The identifier"; // 2.2.17: Alpha's own name for the trade
        case ClassInnkeeper:return L"The innkeeper";
        case ClassTailor:return L"The tailor";
        case ClassSmith:return L"The smith";
        case ClassCarpenter:return L"The carpenter";
        case ClassArchaeologist:return L"The archaeologist";
        case ClassAdapter:return L"The equipment adapter";
        default:break;
    }
    switch(wollay::wardRole(person)) {
        case wollay::Smith:return L"The smith";
        case wollay::Baker:return L"The baker";
        case wollay::Guard:return L"The watch";
        case wollay::Keeper:return L"The innkeeper";
        default:return nullptr;
    }
}
// Face-to-face directions stay valid when the camera or regional map is rotated.
static const wchar_t *streetHeading(const Creature &listener,const Creature &speaker,const Creature &worker) {
    const auto across=plasma::Vector<3,float>(speaker.m_entityData.position-listener.m_entityData.position);
    const auto there=plasma::Vector<3,float>(worker.m_entityData.position-listener.m_entityData.position);
    float x=across[0],y=across[1];
    if(x*x+y*y<.25f) {
        const float yaw=listener.m_entityData.rotation[2]*.01745329252f;
        x=-std::sin(yaw);y=std::cos(yaw);
    }
    const float ahead=x*there[0]+y*there[1],right=y*there[0]-x*there[1];
    if(std::abs(right)*1.4f<std::abs(ahead))return ahead>0.f?L"past me":L"behind you";
    return right>0.f?L"to your right as you face me":L"to your left as you face me";
}
std::wstring nearbyDirection(World &world,const Creature &speaker) {
    auto *listener=world.m_localPlayer;
    if(!listener)return {};
    const auto &feet=speaker.m_entityData.position;
    auto eye=feet;eye[2]+=Fixed((std::max)(.8f,speaker.m_entityData.appearance.size[2]*.8f));
    Creature *found=nullptr;
    float nearest=48.f*48.f;
    // 2.2.17 (freezes): the nearest one in sight. The candidates are sorted by distance first and the sight
    // rays (each walks every object of the zones it crosses) cast nearest first until one is seen; before,
    // every worker of a busy street within 48 blocks was ray-tested on the talk's frame.
    std::vector<std::pair<float,Creature *>> nearby;
    for(const auto &entry:world.m_creatures) {
        auto *other=entry.second;
        if(!other || other==&speaker)continue;
        const auto &e=other->m_entityData;
        if(e.hp<=0 || e.hostilityType!=HostilityFriendlyNpc || e.currentAbility==AbilitySleep ||
           other->m_opponentId || e.binaryToggles.fastMovement || !nearbyTrade(*other))continue;
        const plasma::Vector<3,float> delta(e.position-feet);
        if(std::abs(delta[2])>5.f || delta.squaredLength()>=nearest)continue;
        nearby.push_back({delta.squaredLength(),other});
    }
    std::stable_sort(nearby.begin(),nearby.end(),[](const std::pair<float,Creature *> &a,const std::pair<float,Creature *> &b){return a.first<b.first;});
    for(const auto &candidate:nearby) {
        Creature *other=candidate.second;
        const auto aim=other->sightPosition();
        const plasma::Vector<3,float> ray(aim-eye);
        const float length=ray.length();
        if(length>.25f && world.rayLength(eye,ray/length,length,false,true)<length-.8f)continue;
        if(!world.inRange(listener->sightPosition(),aim,true,50.f))continue;
        found=other;nearest=candidate.first;
        break;
    }
    if(!found)return {};
    std::wstring line=nearbyTrade(*found);
    if(nearest<6.f*6.f)return line+L" is right here.";
    line+=L" is ";line+=streetHeading(*listener,speaker,*found);
    const int blocks=(std::max)(5,int((std::sqrt(nearest)+2.5f)/5.f)*5);
    return line+L", about "+std::to_wstring(blocks)+L" steps.";
}
// What one of Alpha's own villagers is about, by trade; empty for most (the greeting stands).
std::wstring villagerSituation(World &world,const Creature &speaker) {
    switch(speaker.m_entityData.classType) {
        case ClassWeaponVendor:return L"Looking for a weapon? Let me show you.";
        case ClassArmorVendor:return L"Looking for armour? Try it on here.";
        case ClassInnkeeper:return L"Come in. There's room to rest.";
        case ClassAnalyzer:return L"Found something strange? Let me see.";
        default:return {};
    }
}
// ---- Everyday conversation (2.2.8) ---------------------------------------------------------
// People talk like people: a greeting that fits their voice and how well they know the
// traveler, then their own life, work, weather and real local news. Generic townsfolk give one
// or two short turns and a goodbye. People who actually know something (keepers, guards,
// scouts, shopkeepers, the Crown warden) open the choice dialog instead, offering only topics
// they truly have an answer for. Directions are given only when asked for.

// 2.2.11 (the player: "NPC's say you again when I haven't even seen them before"): how many
// conversations this traveler has had with this one person, kept per character and world in the
// character database. It used to count every conversation in the whole town, so after three
// people the rest of the town greeted a stranger with "You again". Returns the count before this
// conversation (0 the first time they ever speak) and, with bump, records this one.
static int personAcquaintance(GameController &g,long long person,bool bump) {
    static std::map<std::string,int> known;
    std::string key="session/"+std::to_string(person);
    const bool stored=g.m_player && g.m_player->m_entityData.name[0] && g.m_charactersDatabase.isOpen();
    if(stored) {
        const auto &name=g.m_player->m_entityData.name;
        key="nova/npc-met/v1/"+std::string(name,strnlen(name,sizeof(name)))+"/"+std::to_string(g.m_world.getSeed())+
            (g.m_connected?"/server/"+g.m_serverAddress:"/local/"+g.m_worldName)+"/"+std::to_string(person);
    }
    auto it=known.find(key);
    int count=0;
    if(it!=known.end())count=it->second;
    else if(stored) {
        unsigned char *raw=nullptr;int size=0;
        if(g.m_charactersDatabase.read(key,raw,size)) {
            std::unique_ptr<unsigned char[]> hold(raw);
            if(size==int(sizeof(int)))std::memcpy(&count,raw,sizeof(int));
        }
        if(count<0 || count>100000)count=0;
    }
    const int before=count;
    if(bump && count<9999) {
        ++count;
        // 2.2.17 (freezes): queued, not waited for (Database::writeLater); the count above is the memory.
        if(stored)g.m_charactersDatabase.writeLater(key,reinterpret_cast<const char*>(&count),int(sizeof(count)));
    }
    if(known.size()>512)known.clear();
    known[key]=count;
    return before;
}
struct ChatMemory {
    ULONGLONG at=0,saidAt=0;
    int turn=0,talks=0,level=0;
    unsigned topics=0;
    unsigned long long heard=0; // 2.2.223: what they have already told in this conversation (by ChatAsk)
    int subject=-1,idle=0; // 2.2.224: the subject of their last line, and the lines said after they ran out
    std::wstring said,event,gossip;
};
static std::map<long long,ChatMemory> &chatMemories() {static std::map<long long,ChatMemory> book;return book;}
// Starts or continues a conversation; returns this person's memory of it.
static ChatMemory &chatMemory(GameController &g,const Creature &speaker,const wollay::ChatVoice &v,bool &fresh) {
    auto &book=chatMemories();
    if(book.size()>384)book.clear();
    auto &m=book[speaker.m_id];
    const ULONGLONG now=GetTickCount64();
    fresh=!m.at || now-m.at>45000;
    m.at=now;
    if(fresh) {
        // Strangers until they have really spoken; known after that; friends (greeted by name)
        // after six conversations with this same person.
        (void)v;
        const int met=personAcquaintance(g,speaker.m_id,true);
        m.level=met>=6?2:met>=1?1:0;
        if(m.talks>0 && m.level<1)m.level=1;
        ++m.talks;m.turn=0;m.heard=0;
    }
    return m;
}
static std::wstring chatSmallTalk(World &world,const Creature &speaker,const wollay::ChatVoice &v,ChatMemory &m) {
    const unsigned spin=m.topics++ + unsigned(world.m_day)*7u;
    static const int order[]={wollay::TopicTrade,wollay::TopicLife,wollay::TopicWeather,wollay::TopicLife};
    const wchar_t *line=wollay::chatTopic(world,speaker,v,order[spin%4u],spin/4u+spin);
    return line?line:L"";
}
// 2.2.223: news brought up after something else gets a lead-in of its own ("Have you heard?"), unless it
// already opens as a question or as news.
static std::wstring newsLine(const std::wstring &news) {
    if(news.empty())return news;
    for(const wchar_t *opener:{L"Did you",L"Have you",L"Heard",L"They say",L"There's talk"})
        if(news.rfind(opener,0)==0)return news;
    const size_t ask=news.find(L'?');
    if(ask!=std::wstring::npos && ask<48)return news;
    return L"Have you heard? "+news;
}
// Generic townsfolk: greeting with what they are doing, one more turn, then goodbye.
std::wstring converse(GameController &g,const Creature &speaker,const std::wstring &situation,const std::wstring &event) {
    World &world=g.m_world;
    const auto v=wollay::chatVoice(world,speaker);
    if(v.voice<0)return situation.empty()?event:situation;
    bool fresh=false;
    auto &m=chatMemory(g,speaker,v,fresh);
    const ULONGLONG now=m.at;
    std::wstring line;
    if(m.turn==0) {
        line=wollay::chatGreeting(world,v,m.level,g.m_player?g.m_player->m_entityData.name:nullptr,unsigned(m.talks));
        std::wstring body;
        const bool repeat=situation==m.said && now-m.saidAt<600000;
        if(!situation.empty() && !repeat) {body=situation;m.said=situation;m.saidAt=now;}
        else if(!event.empty() && event!=m.event) {body=event;m.event=event;}
        else body=chatSmallTalk(world,speaker,v,m);
        if(!body.empty())line+=L" "+body;
    } else if(m.turn==1) {
        // 2.2.223 (the player: townsfolk "keep changing the subject mid sentence"): news is brought up as news,
        // with a lead-in of its own, never run on straight after what they were saying.
        if(!event.empty() && event!=m.event) {line=newsLine(event);m.event=event;}
        else {
            const auto news=(m.talks+v.key)&1u?wollay::chatGossip(world,speaker,v,unsigned(m.talks)):std::wstring();
            if(!news.empty() && news!=m.gossip) {line=newsLine(news);m.gossip=news;}
            else line=chatSmallTalk(world,speaker,v,m);
        }
    } else {
        line=wollay::chatFarewell(v,unsigned(m.talks));
    }
    if(m.turn<2)++m.turn;
    return line;
}

// ---- People who know something, and people with a trade --------------------------------------
// 2.2.224 (the player: "Talking to npc's isn't supposed to bring up like a menu of options. If the npc serves a purpose,
// just have talking to them open up that purpose menu"): a person with a trade opens it at once. The innkeeper's
// inn screen (a room, a meal, the night desk), a carter's wagons and a stall that both sells and cooks are a
// small screen of their own (the menus' glass card); a single trade (a closed counter, a cook's order) opens
// straight away. Everyone else talks: each press of the interact key is their next line in their bubble, the
// news and leads first, then their work, then the way about town, with a word of their own when the subject
// changes. A lead they tell as a story or a whisper asks "I'll look into it" / "Not now" in the small strip
// under the bubble; that strip (and the road stories' answers) is the only choice list left in conversation.
enum ChatAsk { AskNews, AskStrange, AskWhere, AskStory, AskTrouble, AskWares, AskWork, AskBed, AskEntry, AskWay, AskRent, AskGive, AskRumor, AskBye, AskBench,
               AskLookInto, AskNotNow, AskShop,
               AskWagon, AskRide, AskRide1, AskRide2, AskRide3, AskRideNo, AskToken, AskDrover, AskPassBy, AskOtherRepair, AskSponsorRepair, AskRace, AskFenceWork, AskRivalAlong, AskRivalStay, AskRoadTale, // 2.2.40: the carter's wagons (TravelWaysClient.inl)
               AskChat, AskMore, AskService, AskBack, AskGuildWay }; // 2.2.223: the strip's own steps
enum ChatStage { ChatStageCustom, ChatStageTop, ChatStageChat, ChatStageService };
struct ChatChoice { int ask=-1; std::wstring label,answer,note; };
struct ChatMenu {
    long long speaker=0;
    int droverOffer=0,repairDay=-1,raceDay=-1,roadPlace=0;
    roadstory::TaleTopic tale=roadstory::NoTale;
    bool open=false;
    int role=-1;
    std::vector<ChatChoice> choices;
    legends::Sighting seen;

    // 2.2.16: every line is spoken above the speaker's head (speakNearby); 2.2.223: the choices stand in the
    // strip under it (NovaDialogMenu.h drawStrip, drawn by rumors::drawTalk). A lead told as a story or a
    // whisper turns the strip into its offer (I'll look into it, Not now).
    dialog_menu::Menu ui;
    int pendingPick=-1;   // from rumors::talkKey: a choice by Enter, or -2 for Esc
    bool offering=false;  // the lead's offer is up
    int offerX=-1,offerY=-1;
    std::wstring offerTitle,offerWhere,offerTold,offerFrom;
    // 2.2.223: the stages of a conversation with someone who knows things (ChatStageCustom: a road story,
    // a repair, a race or another fixed exchange sets its own choices).
    int stage=ChatStageCustom;
    std::wstring situation,serviceLine;
    bool situationUsed=false,smallTalkDone=false;
    ChatChoice service,followUp;
    std::vector<ChatChoice> serviceRows,extraTop,pool;
    int subject=-1; // the subject of the last chat line (chatSubject)
    // 2.2.224: the person's own screen (the inn, the wagons, a stall): the glass card under a banner.
    bool card=false,waitCook=false; // waitCook: a cook's order screen opened straight away; ends with it
    int picture=-1;
    skin::Color tint{.42f,.27f,.14f,.84f};
    std::wstring cardTitle,cardSub;
    // This strip refers to one live campaign speaker. Keep the offered
    // choices and the host state they refer to for the life of this menu.
    int vigilTag=0,split=0,giftPage=0;
    unsigned vigilStory=0,vigilQuests=0,vigilBosses=0;
    std::wstring parting;
};
static ChatMenu &chatMenu() {static ChatMenu menu;return menu;}
static bool innkeeperOf(const Creature &c) {
    const wchar_t *shop=wollay::householdShopName(c);
    return wollay::wardRole(c)==wollay::Keeper || c.m_entityData.classType==ClassInnkeeper ||
           (shop && std::wcscmp(shop,L"The inn")==0);
}
static bool shopkeeperOf(const Creature &c) {
    const int role=wollay::wardRole(c),tag=c.m_entityData.questZone[2];
    if(role==wollay::Merchant || role==wollay::Baker || role==wollay::Smith)return true;
    if(wollay::householdShopName(c))return true;
    if((tag&0xffff0000)==wollay::CrownTravelerTag) {
        const int job=tag&255;
        return (job>=wollay::Provisioner && job<=wollay::Courier) || job==33 || job==36 || job==38 || job==40;
    }
    return wollay::crownHouseTag(tag);
}
// True for people with something to tell: they get the conversation strip.
bool knowsThings(const Creature &c) {
    const int role=wollay::wardRole(c),tag=c.m_entityData.questZone[2];
    if(role==wollay::Guard || role==wollay::Scout || role==wollay::Wayfarer)return true;
    if(tag==(wollay::CrownTravelerTag|20))return true;
    return innkeeperOf(c) || shopkeeperOf(c);
}
static bool namesRoute(const std::wstring &line) {
    for(const wchar_t *word:{L"pier",L"arch",L"split"}) {
        const size_t at=line.find(word);
        if(at!=std::wstring::npos && (at==0 || !iswalpha(line[at-1])))return true;
    }
    return false;
}
// 2.2.223: what a chat line is about: 0 what's been happening (leads, news, trouble, stories), 1 their own
// work, 2 finding one's way about town.
static int chatSubject(int ask) {
    switch(ask) {
        case AskWork:case AskWares:case AskBench:return 1;
        case AskWay:case AskGuildWay:return 2;
        default:return 0;
    }
}
// A new subject is brought in with a word of its own, so a line never runs on from another subject.
static std::wstring chatTurnTo(int subject,const std::wstring &line,unsigned turn) {
    if(line.empty())return line;
    if(subject==0)return newsLine(line);
    if(subject==1) {
        static const wchar_t *const work[]={L"As for me, I keep busy. ",L"Me? Work keeps me going. ",L"Business, since you ask. "};
        return std::wstring(work[turn%3u])+line;
    }
    static const wchar_t *const way[]={L"If you're finding your way around: ",L"While you're in town: "};
    return std::wstring(way[turn%2u])+line;
}
// Lays out the strip (a lead's offer, a road story's answers) or the person's own screen (menu.card).
static void rebuildChat(GameController &g,Creature &speaker) {
    (void)g;(void)speaker;
    auto &menu=chatMenu();
    auto &ui=menu.ui;
    if(!ui.open){ui.open=true;ui.openedAt=GetTickCount64();ui.hovered=0;}
    ui.speaker=menu.speaker;ui.badge=nullptr;ui.glyphs=nullptr;ui.extra=nullptr;ui.slot=false;ui.body.clear();
    if(menu.card) {
        ui.strip=false;ui.style=4;ui.banner=true;ui.choicesOnly=false;ui.picture=menu.picture;ui.tint=menu.tint;
        ui.title=menu.cardTitle;ui.subtitle=menu.cardSub;
    } else {
        ui.strip=true;ui.style=4;ui.banner=false;ui.choicesOnly=true;ui.title.clear();ui.subtitle.clear();
    }
    ui.choices.clear();
    for(const auto &c:menu.choices) {
        dialog_menu::Choice row;
        row.id=c.ask;row.label=c.label;row.note=c.note;
        if(menu.card) {
            switch(c.ask) {
            case AskRent:row.glyph=pixel_art::Bed;break;
            case AskGive:row.glyph=pixel_art::Speech;break;
            case AskShop:row.glyph=pixel_art::Coin;break;
            case AskToken:row.glyph=pixel_art::Crest;break;
            case AskBye:case AskRideNo:row.glyph=pixel_art::Door;break;
            default:if(c.ask>=AskRide && c.ask<AskRideNo)row.glyph=pixel_art::Chart;break;
            }
        }
        ui.choices.push_back(row);
    }
    // A lead's offer keeps its name and where it lies over the two answers.
    if(menu.offering)
        ui.body=(menu.offerTitle.empty()?std::wstring(L"A lead to look into"):menu.offerTitle)+
                (menu.offerWhere.empty()?std::wstring():L"\n"+menu.offerWhere);
    if(ui.hovered>=int(ui.choices.size()))ui.hovered=0;
}
// The speaker says text above their head, and the strip or screen shows what may be chosen next.
static void showChatPage(GameController &g,Creature &speaker,const std::wstring &text) {
    if(!text.empty())g.speakNearby(speaker.m_id,text,true);
    rebuildChat(g,speaker);
}
void askCompany(GameController &g,Creature &speaker,int request,int day) {
    const auto id=static_cast<unsigned long long>(speaker.m_id);
    Interaction action;action.type=InteractionTalk;action.homeRevision=request;
    action.position={int(id),int(id>>32),day};
    if(wollay::signHomeAction(g,action))g.m_player->m_interactions.push_back(action);
}
void hearCompany(GameController &g,const ServerUpdates::ScarPassage &e) {
    const auto town=g.m_world.randomName(unsigned(e.deepest),-1);
    if(e.move==country::Won) {
        g.speakNearby(g.m_player->m_id,L"The gate of "+town+L". We beat the company here.",true);
        return;
    }
    auto *speaker=g.m_world.creatureByID(e.anchor);
    if(!speaker || !g.m_dialogWidget || !g.m_world.interactionLine(g.m_player->sightPosition(),speaker->sightPosition(),7.f))return;
    const auto greeting=country::line(g.m_world,*speaker,e.layer);
    if(e.move==country::Invitation) {
        auto &menu=chatMenu();
        if(menu.open && menu.speaker!=speaker->m_id)return;
        menu=ChatMenu{};menu.open=true;menu.speaker=speaker->m_id;menu.raceDay=int(e.depth);
        menu.choices={{AskRace,L"I'll race you there.",L""},{AskPassBy,L"I'll walk at my own pace.",L""}};
        showChatPage(g,*speaker,greeting+L" Care to see who reaches the gate of "+town+L" first?");
    } else {
        std::wstring text=greeting;
        if(e.move==country::Started)text=L"Then it's a race. See you at the gate of "+town+L"!";
        if(e.move==country::AlreadyEntered)text=L"The race is still on. I'll see you at "+town+L".";
        if(e.move==country::TooLate)text=L"We've left it too late for a race today.";
        g.speakNearby(speaker->m_id,text,true);
    }
}
bool openRepairTalk(GameController &g,Creature &speaker) {
    if(!g.m_player || !g.m_dialogWidget || !wollay::repairPartner(g.m_world,speaker) ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),4.f))return false;
    auto &menu=chatMenu();menu=ChatMenu{};menu.open=true;menu.speaker=speaker.m_id;
    menu.role=wollay::wardRole(speaker);menu.repairDay=g.m_world.m_day;
    const bool axle=menu.role==wollay::PitPorter;
    menu.choices={{AskOtherRepair,axle?L"What about the inn lamp?":L"What about the mine cart?",L""},
                  {AskSponsorRepair,axle?L"Put my name to the axle repair.":L"Put my name to the lamp repair.",L""},
                  {AskPassBy,L"I'll leave it with the ward.",L""}};
    showChatPage(g,speaker,axle?L"The cart is down an axle. I can have it rolling if we use the bench today.":
                                L"The lamp at the inn is out. Give me the bench and I'll have it lit by supper.");
    return true;
}
bool openFenceTalk(GameController &g,Creature &speaker) {
    const int tag=speaker.m_entityData.questZone[2];
    if(!g.m_player || !roadstory::actor(tag) || roadstory::kindOf(tag)!=roadstory::Carpenter ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),5.f))return false;
    auto &menu=chatMenu();menu=ChatMenu{};menu.open=true;menu.speaker=speaker.m_id;
    // 2.2.222 (polish): the carpenter mends the fence on their own. Steadying one post at a time for them was a
    // small chore, so it is no longer offered; old fence records still load and still count.
    menu.choices={{AskFenceWork,L"How is the fence coming?",L""},{AskPassBy,L"I'll leave you to it.",L""}};
    showChatPage(g,speaker,L"I'm working my way along the field edge. Give that timber a little room.");return true;
}
bool openRoadTale(GameController &g,Creature &speaker) {
    const int tag=speaker.m_entityData.questZone[2];
    if(!roadstory::actor(tag) || roadstory::kindOf(tag)!=roadstory::Wanderer || (roadstory::auxOf(tag)&3)!=2)return false;
    if(!g.m_player || !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),5.f))return false;
    const auto topic=roadstory::taleTopic(g.m_charactersDatabase,g.m_cameraBookmarkKey,speaker);
    if(topic==roadstory::NoTale)return false;
    auto &menu=chatMenu();menu=ChatMenu{};menu.open=true;menu.speaker=speaker.m_id;
    const auto &q=speaker.m_entityData.questZone;menu.tale=topic;menu.droverOffer=q[2];menu.roadPlace=q[1];
    const wchar_t *ask=topic==roadstory::CampOpening?L"Tell me the fireside story.":
        topic==roadstory::TownEnding?L"How did the well story end?":
        topic==roadstory::HeardEnding?L"Tell me about the bell again.":L"Where will you hear the ending?";
    menu.choices={{AskRoadTale,ask,L""},{AskPassBy,L"Until next time.",L""}};
    speakRoad(g,speaker,true);rebuildChat(g,speaker);return true;
}
bool openCompanyTalk(GameController &g,Creature &speaker) {
    if(!g.m_player || !g.m_dialogWidget || !roadstory::offersCompany(speaker,g.m_player->m_id) ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),5.f))return false;
    auto &menu=chatMenu();menu=ChatMenu{};menu.open=true;menu.speaker=speaker.m_id;
    menu.droverOffer=speaker.m_entityData.questZone[2];
    menu.choices={{AskRivalAlong,L"Walk with me to the next town.",L""},
                  {AskRivalStay,L"Your company could use you here.",L""}};
    showChatPage(g,speaker,roadstory::line(g.m_world,speaker,true));return true;
}
bool openDroverTalk(GameController &g,Creature &speaker) {
    const int offer=speaker.m_entityData.questZone[2];
    if(!g.m_player || !roadstory::offersWalk(offer) ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),5.f))return false;
    auto &menu=chatMenu();menu=ChatMenu{};
    menu.open=true;menu.speaker=speaker.m_id;menu.droverOffer=offer;
    menu.choices={{AskDrover,L"I'll walk with you.",L""},{AskPassBy,L"Safe travels.",L""}};
    showChatPage(g,speaker,roadstory::line(g.m_world,speaker,true));
    return true;
}
void closeChatMenu(GameController &g) {
    auto &menu=chatMenu();
    if(!menu.open)return;
    menu=ChatMenu{};
    SpeechWidget *d=g.m_dialogWidget;
    if(!d || g.m_conversationWidget!=d)return;
    d->m_choices.clear();d->m_dialogs.clear();d->m_creature=0;
    d->getNode()->setVisible(false);
    g.m_conversationWidget=0;
}
// 2.2.15 (CustomizationBench.h): what the ward smith says of the customization bench in the forge
// (empty where the forge has none, as in an older world).
static std::wstring benchTalk(World &world,const Creature &smith) {
    const auto &at=smith.m_entityData.position;
    const int zx=int(at[0])/BlocksPerZone,zy=int(at[1])/BlocksPerZone;
    int found=-1;
    for(int dx=-1;dx<=1 && found<0;++dx) for(int dy=-1;dy<=1 && found<0;++dy) {
        Zone *z=world.zone(zx+dx,zy+dy);
        if(!z)continue;
        for(const auto &o:z->m_objects) {
            if(o.type!=StaticObjectCustomizationBench || !::cube::bench::is(o.unused38))continue;
            if(plasma::Vector<3,float>(o.position-at).squaredLength()<24.f*24.f) {found=o.unused38;break;}
        }
    }
    if(found<0)return L"";
    std::wstring line=L"That's my customization bench. A cube of a blade's own metal, or a spirit cube off an elite beast, "
        L"sets onto a weapon there, and every one makes it a little stronger. A spirit carries its element into "
        L"the combo strikes: fire burns, unholy drinks, ice slows, wind quickens. I keep a few spirits on the rack.";
    if(::cube::bench::adapts(found))line+=L" And old gear can be adapted there too, brought up to its owner's strength, for platinum.";
    return line;
}
// 2.2.223: the person's one main service, what folds under it, and anything else that stands beside it at
// the top (a carter's counter, the oath token). Planned again whenever the service is opened, so its rows
// (a room already paid for, a counter that has opened) are current.
static void planService(GameController &g,Creature &speaker,ChatMenu &menu) {
    World &world=g.m_world;
    menu.service=ChatChoice{};menu.serviceRows.clear();menu.serviceLine.clear();menu.extraTop.clear();
    menu.situationUsed=false;
    const std::wstring &situation=menu.situation;
    const int tag=speaker.m_entityData.questZone[2];
    const bool counterClosed=night_service::closed(world,speaker);
    const bool shutForNight=night_service::shutForNight(world,speaker); // Patch 727: home for the night
    // 2.2.11 (CookGive.h): a village cook at work takes an ingredient through the give slot.
    const wchar_t *cookAsk=wollay::cookorders::offer(menu.role);
    const bool cooks=cookAsk && cook_give::canOffer(g,speaker);
    // Patch 733: the cook sells house specials for coin (CookOrders.h); nothing is handed over.
    const std::wstring cookAnswer=menu.role==wollay::Baker?L"Here's what the oven has today.":
                                  menu.role==wollay::Keeper?L"Here's what the kitchen has on.":L"Here's what's on the grill.";
    auto row=[&](int ask,const std::wstring &label,const std::wstring &answer,const std::wstring &note=std::wstring()) {
        ChatChoice c;c.ask=ask;c.label=label;c.answer=answer;c.note=note;menu.serviceRows.push_back(c);
    };
    if(innkeeperOf(speaker)) {
        menu.service={AskService,L"Room for the night",L""};
        if(inn_rental::lets(world,speaker)) {
            // 2.2.11 (InnRental.inl): the keeper lets a room for the night at the front desk; the price stands
            // beside "Take a room" here, not in the first choices.
            const std::wstring label=inn_rental::label(g,speaker);
            std::wstring take=label,note;
            const size_t open=label.find(L" (");
            if(label.rfind(L"Rent a room",0)==0 && open!=std::wstring::npos && label.size()>open+3 && label.back()==L')') {
                take=L"Take a room";note=label.substr(open+2,label.size()-open-3);
                menu.serviceLine=L"I've a room free tonight. The stair's at the back.";
            } else menu.serviceLine=L"Your room's ready for you.";
            row(AskRent,take,L"-",note);
        } else {
            std::wstring bed=situation;
            if(bed.find(L"bed")==std::wstring::npos)bed=L"Rooms are upstairs. Come and see me of an evening and I'll find you a bed.";
            else menu.situationUsed=true;
            menu.serviceLine=bed;
        }
        if(cooks)row(AskGive,L"Something to eat?",cookAnswer);
        // 2.2.17 (NightService.h): the night desk sells a meal and buys a guest's goods.
        if(counterClosed || night_service::vendorClass(speaker.m_entityData.classType))row(AskShop,L"Buy or sell",L"-"); // 2.2.224: day or night
    } else if(travel_ui::carter(world,speaker)) {
        // 2.2.40 (TravelWaysClient.inl): the wagons first; a carter who keeps a counter still trades.
        menu.service={AskWagon,L"Wagons",L"-"};
        if((shopkeeperOf(speaker) && counterClosed) || speaker.m_entityData.classType==ClassItemVendor)
            menu.extraTop.push_back({AskShop,L"Trade",L"-"});
    } else if(tag==(wollay::CrownTravelerTag|20)) {
        menu.service={AskEntry,L"How do I get in?",situation};menu.situationUsed=true;
    } else if(shopkeeperOf(speaker)) {
        // What they really sell, whether or not the counter is open just now.
        std::wstring wares;
        if(const wchar_t *goods=wollay::householdWares(speaker))wares=goods;
        else if(menu.role==wollay::Baker)wares=wollay::cookorders::dropsRetired(world.m_livingGeography,world.m_marketTerritories)?
            L"Bread, mostly, and a few bakes of my own, made to order.":
            L"Bread, mostly. Set a pumpkin by my oven and I'll bake it into a muffin.";
        else if(menu.role==wollay::Smith)wares=benchTalk(world,speaker).empty()?L"Weapons, made here. The forge is open by day.":
            L"Weapons, made here, and a few spirit cubes for the bench by the door. The forge is open by day."; // 2.2.15
        else if(menu.role==wollay::Merchant)wares=wollay::cookorders::dropsRetired(world.m_livingGeography,world.m_marketTerritories)?
            L"Hot food off the grill, made to order.":L"Roast mushrooms. Set one at my feet and speak to me.";
        else {wares=situation;menu.situationUsed=true;}
        const bool smith=menu.role==wollay::Smith;
        menu.service={AskService,smith?L"Smithing":L"Trade",L""};
        menu.serviceLine=wares;
        // Patch 727: at home for the night, they say when they open instead (NightService.h shutForNight).
        if(shutForNight)menu.serviceLine=smith?L"The forge is banked for the night. Come by after six.":
                                               L"We're shut for the night. I open up again at six.";
        // 2.2.17 (NightService.h): a seller whose window is not open just now still opens the counter when asked.
        if(counterClosed || (cooks && g.m_player && shopping::canServe(*g.m_player,speaker)))row(AskShop,smith?L"Browse the forge":L"Have a look",L"-");
        if(cooks)row(AskGive,cookAsk,cookAnswer);
        if(smith) {
            const auto bench=benchTalk(world,speaker);
            if(!bench.empty())row(AskBench,L"The bench by the door",bench); // 2.2.15 (CustomizationBench.h)
        }
        // A closed counter and nothing else: Trade opens it straight away.
        if(menu.serviceRows.size()==1 && menu.serviceRows[0].ask==AskShop) {
            menu.service=menu.serviceRows[0];menu.service.label=smith?L"Smithing":L"Trade";menu.serviceRows.clear();
        }
    } else if(cooks) {
        menu.service={AskGive,cookAsk,cookAnswer};
    }
    if(g.m_player && legacy::choices(world,*g.m_player,speaker,true).count)
        menu.extraTop.push_back({AskToken,L"I brought my oath token.",L"-"});
}
// 2.2.224: what a person's trade offers to do now (a room, a meal, the counter, the wagons, the oath token), from
// planService. Lines about their work (the bench by the door) are not actions; they are said in talk.
static std::vector<ChatChoice> serviceActions(const ChatMenu &menu) {
    std::vector<ChatChoice> out;
    for(const auto &c:menu.serviceRows)if(c.ask!=AskBench)out.push_back(c);
    if(out.empty() && menu.service.ask>=0 && menu.service.ask!=AskService && menu.service.ask!=AskEntry)out.push_back(menu.service);
    for(const auto &c:menu.extraTop)out.push_back(c);
    return out;
}
static std::wstring personName(const Creature &c) {
    const auto &n=c.m_entityData.name;
    std::wstring name=widenString(std::string(n,strnlen(n,sizeof(n))));
    if(!name.empty())return name;
    const wchar_t *trade=nearbyTrade(c);
    std::wstring t=trade?trade:L"";
    if(t.rfind(L"The ",0)==0){t=t.substr(4);if(!t.empty())t[0]=wchar_t(std::towupper(t[0]));}
    return t;
}
// The carter's wagons as the screen's rows (with the counter and the oath token beside them).
static void wagonScreen(GameController &g,Creature &speaker,ChatMenu &menu,const std::wstring &before) {
    std::vector<std::wstring> labels;
    const std::wstring words=travel_ui::offers(g,speaker,labels);
    menu.card=true;menu.picture=pixel_art::Chart;menu.tint=skin::rgba(.22f,.34f,.20f,.84f);
    menu.cardTitle=personName(speaker);menu.cardSub=L"Wagons";
    menu.choices.clear();
    for(size_t i=0;i<labels.size() && i<4;++i)menu.choices.push_back({AskRide+int(i),labels[i],L"-"});
    for(const auto &c:menu.extraTop)menu.choices.push_back(c);
    menu.choices.push_back({AskRideNo,labels.empty()?L"Close":L"Not today",L""});
    menu.ui.hovered=0;
    const std::wstring said=words.empty()?std::wstring(L"You've a wagon under you already, friend."):words;
    showChatPage(g,speaker,before.empty()?said:before+L" "+said);
}
// Talking to someone who knows things or keeps a trade. situation is what they would have said.
bool openChatMenu(GameController &g,Creature &speaker,const std::wstring &situation,const std::wstring &event) {
    World &world=g.m_world;
    const auto v=wollay::chatVoice(world,speaker);
    // 2.2.15: someone who knows of a real place out in the country (TownRumors.h) has something to
    // say too, whatever their trade.
    std::wstring rumorAnswer;
    int rumorX=-1,rumorY=-1;
    const bool rumor=rumors::topic(g,speaker,rumorAnswer,rumorX,rumorY);
    // 2.2.40: an ostler or a hauler sends wagons down the roads to towns the traveler knows (TravelWaysClient.inl).
    const bool wagons=v.voice>=0 && travel_ui::carter(world,speaker);
    if(!g.m_dialogWidget)return false;
    // A sign above a speaker promises an offer on the very first interaction.
    // News, the greeting rotation and the "heard" flags must never consume it.
    if(rumorX>=0 && !wagons && !cook_give::canOffer(g,speaker) && !innkeeperOf(speaker)) {
        std::wstring title,where;
        if(rumors::offerOf(g,speaker,rumorX,rumorY,title,where)) {
            auto &menu=chatMenu();menu=ChatMenu{};
            menu.speaker=speaker.m_id;menu.role=wollay::wardRole(speaker);
            menu.open=true;menu.offering=true;menu.offerX=rumorX;menu.offerY=rumorY;
            menu.offerTitle=title;menu.offerWhere=where;menu.offerTold=rumorAnswer;
            menu.choices={{AskLookInto,L"I'll look into it",L""},{AskNotNow,L"Not now",L""}};
            menu.ui.hovered=0;
            showChatPage(g,speaker,rumorAnswer);
            return true;
        }
    }
    if(v.voice<0 || !(knowsThings(speaker) || rumor || wagons || cook_give::canOffer(g,speaker)))return false;
    bool fresh=false;
    auto &m=chatMemory(g,speaker,v,fresh);
    auto &menu=chatMenu();
    menu=ChatMenu{};
    menu.speaker=speaker.m_id;
    menu.role=wollay::wardRole(speaker);
    menu.situation=situation;
    planService(g,speaker,menu);
    const std::wstring greeting=wollay::chatGreeting(world,v,m.level,g.m_player?g.m_player->m_entityData.name:nullptr,unsigned(m.talks));
    // ---- a trade: its screen, or the one thing it does, at once ----
    if(wagons) {
        menu.open=true;
        wagonScreen(g,speaker,menu,fresh?greeting:std::wstring());
        return true;
    }
    auto actions=serviceActions(menu);
    const bool tokenOnly=actions.size()==1 && actions[0].ask==AskToken;
    if(!actions.empty() && !tokenOnly) {
        menu.open=true;
        if(innkeeperOf(speaker) || actions.size()>1) {
            menu.card=true;
            menu.cardTitle=personName(speaker);
            if(innkeeperOf(speaker)){menu.cardSub=L"The inn";menu.picture=pixel_art::Bed;menu.tint=skin::rgba(.42f,.27f,.14f,.84f);}
            else if(menu.role==wollay::Smith){menu.cardSub=L"The forge";menu.picture=pixel_art::Sword;menu.tint=skin::rgba(.36f,.22f,.16f,.84f);}
            else {
                const wchar_t *shop=wollay::householdShopName(speaker);
                menu.cardSub=shop?shop:L"The stall";menu.picture=pixel_art::Coin;menu.tint=skin::rgba(.40f,.30f,.12f,.84f);
            }
            menu.choices=actions;
            menu.choices.push_back({AskBye,L"Close",L""});
            const std::wstring said=menu.serviceLine.empty()?greeting:greeting+L" "+menu.serviceLine;
            showChatPage(g,speaker,said);
            return true;
        }
        const ChatChoice only=actions[0];
        if(only.ask==AskGive) {
            // A cook at work: the order screen, straight away (CookGive.h).
            menu.waitCook=true;
            g.speakNearby(speaker.m_id,only.answer,true);
            cook_give::open(g,speaker);
            return true;
        }
        if(only.ask==AskShop) {
            // A counter not open just now opens for the traveler (NightService.h serve).
            closeChatMenu(g);
            g.m_player->m_interactions.push_back(shopping::browse(speaker.m_id));
            night_service::expect(speaker.m_id,GetTickCount64());
            g.speakNearby(speaker.m_id,L"Go on, then. Have a look.",true);
            return true;
        }
        menu.choices={only,{AskBye,L"Close",L""}};menu.card=true;menu.cardTitle=personName(speaker);
        menu.picture=pixel_art::Coin;
        showChatPage(g,speaker,greeting);
        return true;
    }
    // ---- no trade to open: they talk, one line for each press ----
    bool situationUsed=false;
    auto tell=[&](int ask,const std::wstring &answer) {
        if(!answer.empty() && !(m.heard&(1ull<<unsigned(ask))))menu.pool.push_back({ask,L"",answer});
    };
    if(menu.role==wollay::Guard) {
        const int flags=wollay::wardActions(speaker);
        if(flags&(wollay::InDispute|wollay::HasLoad|wollay::HasStock)) {tell(AskTrouble,situation);situationUsed=true;}
        else tell(AskTrouble,L"Quiet, for now. Let's keep it that way.");
    }
    if((menu.role==wollay::Scout || menu.role==wollay::Wayfarer) && namesRoute(situation)) {tell(AskStory,situation);situationUsed=true;}
    if(innkeeperOf(speaker)) {
        menu.seen=legends::innReport(world,speaker);
        if(menu.seen.species>=0)tell(AskStrange,legends::rumor(menu.seen));
    }
    std::wstring news=event;
    if(news.empty())news=wollay::chatGossip(world,speaker,v,unsigned(m.talks));
    if(!news.empty() && news!=situation)tell(AskNews,news);
    if(rumor && rumorX<0)tell(AskRumor,rumorAnswer); // "That's all I've heard lately": after the news
    if(menu.service.ask==AskService && !menu.serviceLine.empty() && menu.serviceLine!=situation)tell(AskWares,menu.serviceLine);
    if(shopkeeperOf(speaker) && !innkeeperOf(speaker)) {
        const wchar_t *work=wollay::chatTopic(world,speaker,v,wollay::TopicTrade,unsigned(m.talks));
        tell(AskWork,work?work:L"");
    }
    if(menu.role==wollay::Smith)tell(AskBench,benchTalk(world,speaker));
    tell(AskWay,nearbyDirection(world,speaker));
    // Directions to the guild hall only for a traveler not yet on its roll (2.2.8).
    if(guild_board::rank()<0)tell(AskGuildWay,guild_board::way(g,speaker,v.townX,v.townY));
    const unsigned turn=unsigned(GetTickCount64()/1000)+unsigned(speaker.m_id);
    const bool first=m.turn==0;
    std::wstring line;
    if(first) {
        m.turn=1;m.subject=-1;m.idle=0;
        line=greeting;
        if(!situationUsed && !situation.empty() && !(situation==m.said && m.at-m.saidAt<600000)) {
            line+=L" "+situation;m.said=situation;m.saidAt=m.at;
            g.speakNearby(speaker.m_id,line,true);
            if(tokenOnly) {
                menu.open=true;menu.choices={actions[0],{AskPassBy,L"Not now",L""}};
                rebuildChat(g,speaker);
            }
            return true;
        }
    }
    if(menu.pool.empty()) {
        // Nothing left to tell: a word about their day, then goodbye, then their day again.
        std::wstring more;
        if(m.idle%3u==1u){const wchar_t *bye=wollay::chatFarewell(v,unsigned(m.talks));more=bye?bye:L"";}
        if(more.empty())more=chatSmallTalk(world,speaker,v,m);
        if(more.empty())more=L"That's about all I know, I'm afraid.";
        ++m.idle;
        line+=(line.empty()?L"":L" ")+more;
        g.speakNearby(speaker.m_id,line,true);
        return true;
    }
    const ChatChoice told=menu.pool.front();
    m.heard|=1ull<<unsigned(told.ask);
    const int subject=chatSubject(told.ask);
    std::wstring said=told.answer;
    const bool news_=told.ask==AskNews || told.ask==AskRumor || told.ask==AskStrange;
    if(news_ && (first || m.subject!=0))said=newsLine(said);
    else if(!first && m.subject>=0 && subject!=m.subject && subject!=0)said=chatTurnTo(subject,said,turn);
    m.subject=subject;
    const auto &pos=g.m_player->m_entityData.position;
    if(told.ask==AskStrange && menu.seen.species>=0) {
        // Heard from the keeper: the same field record the inn's spoken rumour wrote.
        std::string words=narrowString(told.answer);
        nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},
            {{"record","report"},{"layer",menu.seen.species},{"rx",menu.seen.zx},{"ry",menu.seen.zy},
             {"words",words.c_str()},{"day",g.m_world.m_day},{"px",int(pos[0])},{"py",int(pos[1])},{"pz",int(pos[2])}});
        const int steps=(std::max)(100,int(std::sqrt(float(menu.seen.dx)*menu.seen.dx+float(menu.seen.dy)*menu.seen.dy)/100.f+.5f)*100);
        said+=L" A long walk, maybe "+std::to_wstring(steps)+L" steps, if you go straight.";
    }
    if(told.ask==AskStory && (menu.role==wollay::Scout || menu.role==wollay::Wayfarer)) {
        g.livingRumor(menu.role,told.answer);
        const auto &home=speaker.m_entityData.questZone;
        std::string heard=narrowString(told.answer);
        nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},
            {{"record","ward-bell-direction"},{"rx",home[0]},{"ry",home[1]},{"words",heard.c_str()}});
    }
    line+=(line.empty()?L"":L" ")+said;
    g.speakNearby(speaker.m_id,line,true);
    if(first && tokenOnly) {
        menu.open=true;menu.choices={actions[0],{AskPassBy,L"Not now",L""}};
        rebuildChat(g,speaker);
    }
    return true;
}
// Per frame, only while the conversation is open. Returns true while it is (the caller skips the
// ordinary interact prompt). The interact key picks the highlighted choice; the arrow keys (or the wheel)
// move the highlight, the pointer highlights and a click picks, Esc says goodbye. 2.2.16: while the
// speaker's line is still being said above their head, the interact key first finishes it and then turns to
// its next part.
#include "VigilConversation.inl"
bool updateChatMenu(GameController &g,bool interactPressed) {
    auto &menu=chatMenu();
    if(!menu.open)return false;
    // 2.2.11 (CookGive.h): once the ingredient is handed over, the cook goes to work.
    long long cookId=0;
    if(cook_give::consumeGiven(cookId)) {
        closeChatMenu(g);
        return true;
    }
    if(cook_give::isOpen()) {g.m_crosshair->setText(L"");return true;}
    if(menu.waitCook){closeChatMenu(g);return false;} // 2.2.224: the cook's order screen closed without an order
    Creature *speaker=g.m_world.creatureByID(menu.speaker);
    if(menu.vigilTag&&(!g.m_world.m_vigil||!g.m_player||!speaker||
       speaker->m_entityData.questZone[2]!=menu.vigilTag||g.m_world.m_vigil->localScene==5||
       plasma::Vector<3,float>(speaker->m_entityData.position-g.m_player->m_entityData.position).squaredLength()>64.f)) {
        closeChatMenu(g);
        return true;
    }
    if(!g.m_player || !speaker || speaker->m_entityData.hp<=0 || g.m_player->m_entityData.hp<=0 || g.m_mapOpen ||
       menu.choices.empty() ||
       plasma::Vector<3,float>(speaker->m_entityData.position-g.m_player->m_entityData.position).squaredLength()>100.f) {
        closeChatMenu(g);
        return false;
    }
    if(menu.repairDay>=0 && (menu.repairDay!=g.m_world.m_day || !(wollay::wardActions(*speaker)&wollay::InDispute) ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker->sightPosition(),4.f))){
        closeChatMenu(g);return true;
    }
    if(menu.droverOffer && (speaker->m_entityData.questZone[2]!=menu.droverOffer ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),speaker->sightPosition(),5.f))){
        closeChatMenu(g);return true;
    }
    auto sayBye=[&] {
        if(menu.vigilTag){ash_talk::leave(g,*speaker);return;}
        if(menu.droverOffer){closeChatMenu(g);return;}
        const auto v=wollay::chatVoice(g.m_world,*speaker);
        const wchar_t *bye=wollay::chatFarewell(v,unsigned(GetTickCount64()/1000));
        const long long id=speaker->m_id;
        closeChatMenu(g);
        if(bye)g.speakNearby(id,bye,true);
    };
    if(menu.pendingPick==-2){menu.pendingPick=-1;sayBye();return true;}
    // The speaker's words above their head: a long answer is said in parts (whole sentences, StreetTurns.inl);
    // a finished part gives way to the next by itself after a little while, and the interact key hurries it.
    SpeechWidget *voice=g.m_speechWidgets.empty()?nullptr:g.m_speechWidgets.back();
    const bool speaking=voice && voice->m_creature==speaker && g.m_livingSpeaker==speaker->m_id &&
                        voice->m_dialogIndex<int(voice->m_dialogs.size());
    const bool typing=speaking && !voice->isDialogFinished();
    const bool morePages=speaking && voice->m_dialogIndex+1<int(voice->m_dialogs.size());
    if(morePages && !typing && voice->m_readTime>voice->getDialogDuration()+2400) {
        ++voice->m_dialogIndex;voice->m_readTime=voice->m_textUncovered=0;
    }
    auto &ui=menu.ui;
    const int n=int(ui.choices.size());
    // The pointer is shown while the strip is open (isCursorVisible), and the left button is not
    // an attack then: hovering a choice highlights it and a click picks it.
    static bool clickWasDown=false;
    const bool click=g.m_inputs[InputMouseLeft] && !clickWasDown;
    clickWasDown=g.m_inputs[InputMouseLeft];
    int over=-1;
    for(int i=0;i<int(ui.rows.size()) && i<n;++i)if(dialog_menu::pointerIn(g,ui.rows[size_t(i)])){over=i;break;}
    g.m_crosshair->setText(controls::prompt("interact",typing || morePages?L"Listen":L"Choose"));
    int pick=-1;
    if(menu.pendingPick>=0){pick=menu.pendingPick;menu.pendingPick=-1;}
    else if(click && over>=0)pick=over;
    else if(interactPressed) {
        if(typing){voice->m_readTime=voice->getDialogDuration();return true;}
        if(menu.card && GetTickCount64()-ui.openedAt<600)return true; // 2.2.224: a double press never buys on a screen just opened
        if(morePages){++voice->m_dialogIndex;voice->m_readTime=voice->m_textUncovered=0;return true;}
        pick=ui.hovered;
    }
    if(pick<0 || pick>=int(menu.choices.size()) || pick>=n)return true;
    ChatChoice chosen=menu.choices[pick];
    if(menu.vigilTag){ash_talk::choose(g,*speaker,chosen);return true;}
    if(chosen.ask==AskRoadTale) {
        const auto words=speaker->m_entityData.questZone[1]==menu.roadPlace?
            roadstory::tellTale(g.m_world,g.m_charactersDatabase,g.m_cameraBookmarkKey,*speaker,g.m_world.m_day,menu.tale):std::wstring{};
        if(words.empty()){closeChatMenu(g);return true;}
        menu.choices.erase(menu.choices.begin()+pick);menu.ui.hovered=0;
        showChatPage(g,*speaker,words);return true;
    }
    if(chosen.ask==AskRace) {
        askCompany(g,*speaker,country::CompanyAccept,menu.raceDay);closeChatMenu(g);return true;
    }
    if(chosen.ask==AskPassBy){closeChatMenu(g);return true;}
    if(chosen.ask==AskOtherRepair) {
        showChatPage(g,*speaker,menu.role==wollay::PitPorter?
            L"The lampwright wants the bench for the inn. It's a dark walk from the door to the road.":
            L"The porter's hauling by hand till the axle's mended. I know why he wants the bench.");
        return true;
    }
    if(chosen.ask==AskSponsorRepair) {
        Interaction sign;sign.type=InteractionTalk;sign.position=speaker->m_entityData.spawnSlot;
        sign.homeRevision=wollay::RepairSponsor;sign.unused12a=short(menu.role);sign.pickupKey=unsigned(menu.repairDay);
        if(wollay::signHomeAction(g,sign))g.m_player->m_interactions.push_back(sign);
        closeChatMenu(g);return true;
    }
    if(chosen.ask==AskFenceWork) {
        showChatPage(g,*speaker,L"The cart comes away first. The new posts go in before the long rails. We're keeping a spot beyond the fence for the ranger.");
        return true;
    }
    if(chosen.ask==AskRivalAlong || chosen.ask==AskRivalStay) {
        const auto id=static_cast<unsigned long long>(speaker->m_id);
        Interaction ask;ask.type=InteractionTalk;ask.homeRevision=roadstory::CompanyOffer;
        ask.position={int(id),int(id>>32),menu.droverOffer};ask.unused12a=chosen.ask==AskRivalAlong?1:2;
        if(wollay::signHomeAction(g,ask))g.m_player->m_interactions.push_back(ask);
        closeChatMenu(g);return true;
    }
    if(chosen.ask==AskDrover) {
        const auto id=static_cast<unsigned long long>(speaker->m_id);
        Interaction ask;ask.type=InteractionTalk;ask.homeRevision=roadstory::EscortOffer;
        ask.position={int(id),int(id>>32),menu.droverOffer};
        g.m_player->m_interactions.push_back(ask);
        closeChatMenu(g);return true;
    }
    if(chosen.ask==AskBye) {sayBye();return true;}
    // Keep the person facing the traveler while the conversation goes on (host, TalkHold.h).
    Interaction hold;
    hold.type=InteractionTalkHold;
    hold.position=speaker->m_entityData.spawnSlot;
    g.m_player->m_interactions.push_back(hold);
    if(chosen.ask==AskWagon || (chosen.ask>=AskRide && chosen.ask<=AskRideNo)) {
        // 2.2.40 (TravelWaysClient.inl): the carter's wagons, the roads on offer as the screen's rows; a booked
        // ride ends the talk at the yard.
        if(chosen.ask==AskWagon){wagonScreen(g,*speaker,menu,std::wstring());return true;}
        if(chosen.ask==AskRideNo){const long long id=speaker->m_id;closeChatMenu(g);g.speakNearby(id,L"Suit yourself. There's always another wagon.",true);return true;}
        bool booked=false;
        const std::wstring words=travel_ui::book(g,*speaker,chosen.ask-AskRide,booked);
        if(booked) {
            const long long id=speaker->m_id;
            closeChatMenu(g);
            g.speakNearby(id,words,true);
            return true;
        }
        showChatPage(g,*speaker,words);
        return true;
    }
    if(chosen.ask==AskLookInto || chosen.ask==AskNotNow) {
        // 2.2.16: the lead's offer answered. Taken, it goes in the journal with its marker (TownRumorsView.inl);
        // turned down, it stays untold, to be asked of them again.
        const unsigned turn=unsigned(GetTickCount64()/1000)+unsigned(speaker->m_id);
        static const wchar_t *const yes[]={L"If you find them, tell me what you saw.",L"Take a light. And come back.",
                                           L"Good. Somebody ought to know what's out there.",L"Watch the ground as well as the trees."};
        static const wchar_t *const no[]={L"Suit yourself. It's not going anywhere.",L"Can't say I blame you.",
                                          L"Another time, then. It'll keep."};
        const wchar_t *reply=chosen.ask==AskLookInto?rumors::lookInto(g,*speaker,menu.offerX,menu.offerY,menu.offerTold):nullptr;
        if(chosen.ask==AskNotNow)chatMemories()[speaker->m_id].heard&=~(1ull<<unsigned(AskRumor));
        const long long id=speaker->m_id;
        closeChatMenu(g); // 2.2.224: the lead's two answers were the only choices; the talk goes on press by press
        g.speakNearby(id,reply?reply:chosen.ask==AskLookInto?yes[turn%4u]:no[turn%3u],true);
        return true;
    }
    if(chosen.ask==AskRent) {
        // 2.2.11 (InnRental.inl): pays for the night and names the room; asked again, the room.
        const std::wstring words=inn_rental::rent(g,*speaker);
        planService(g,*speaker,menu);
        const auto rows=serviceActions(menu);
        if(!rows.empty()){menu.choices=rows;menu.choices.push_back({AskBye,L"Close",L""});} // the inn screen, current
        showChatPage(g,*speaker,words.empty()?std::wstring(L"Not tonight."):words);
        return true;
    }
    if(chosen.ask==AskToken) {
        closeChatMenu(g);legacy::showToken(g,*speaker);
        return true;
    }
    if(chosen.ask==AskShop) {
        // 2.2.17: the host opens the counter (NightService.h serve); the trade window follows its answer.
        // 2.2.224: a counter already open (the inn's by day) opens its window at once.
        const long long id=speaker->m_id;
        if(shopping::canServe(*g.m_player,*speaker)) {
            closeChatMenu(g);
            g.m_interactionCreatureId=id;g.openInteraction();
            return true;
        }
        g.m_player->m_interactions.push_back(shopping::browse(speaker->m_id));
        night_service::expect(speaker->m_id,GetTickCount64());
        closeChatMenu(g);
        g.speakNearby(id,L"Go on, then. Have a look.",true);
        return true;
    }
    if(chosen.ask==AskGive) {
        // 2.2.11: the give slot opens over the conversation; the choice stays for another go.
        showChatPage(g,*speaker,chosen.answer);
        cook_give::open(g,*speaker);
        return true;
    }
    // A plain answer: said, and the screen stays as it is.
    showChatPage(g,*speaker,chosen.answer);
    return true;
}
