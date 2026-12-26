// 2.2.8 guild notice board, client side (GuildBoardView.h). Included at the end of
// GameControllerRender.cpp, at file scope. Everything here runs only on the traveler's own client: the board's
// contents arrive as Notice passages from the host; nothing is saved here.
#include "cube/NovaFrame.h"
#include "cube/NovaDialogMenu.h" // 2.2.16: wrapText and the pixel pictures for the card
#include "cube/SupplyRunView.h" // patch 733
#include "cube/GuildContracts.h"
#include "cube/QuestScenarios.h"
#include "cube/WollayControls.h"
#include "cube/Interaction.h"
#include "cube/GuildBoardView.h"
#include "cube/GameController.h"
#include "cube/TownGuild.h"
#include "cube/WollayLands.h"
#include "cube/WollayHome.h"
#include <map>
#include <memory>
#include <cmath>
#include <vector>

namespace cube {
namespace guild_board {
namespace {
struct Paper { bool valid=false; ServerUpdates::ScarPassage e{}; };
struct Board { Paper papers[guild::NoticeCount]; };
std::map<long long,Board> boards;              // by town centre (x<<32|y)
std::map<long long,std::pair<int,int>> standing; // town -> {1+rank or 0, jobs done}
struct Card {
    bool open=false;
    plasma::Vector<3,int> id{-1,-1,-1};
    long long town=0;int slot=0;
    plasma::Vector<3,Fixed> at;
    unsigned long long openedAt=0,acceptedAt=0;
    float ax=0,ay=0,aw=0,ah=0,cx=0,cy=0,cw=0,ch=0;
    // 2.2.11: opened from a hall's talk menu (GuildMenuView.inl): Accept is asked of that person.
    bool viaMenu=false;
    plasma::Vector<3,int> speaker{-1,-1,-1};
    // 2.2.16: a quest offered face to face (the messenger's own plea, GuildMenuView.inl): Accept and
    // Decline, and the card gives way at once so the answer is heard above the speaker's head.
    bool offer=false;
    bool fromWall=false; // 2.2.226: opened from the board's quest wall, which comes back when it closes
};
Card card;
// 2.2.226 (the player: the quest list "should be a full inventory-sized job-poster-wall pop-up with an icon and name per
// quest"; "the same window serves the poster board, the guild receptionist and the guild keeper"): the quest
// wall. Its layout (cells, buttons) is kept here for the clicks; open is only the physical board's own wall (the
// hall people's walls are their talk menu's PageBoard and PageDepths, GuildMenuView.inl).
struct Wall {
    bool open=false,reopen=false;
    long long town=0;
    plasma::Vector<3,Fixed> at;
    plasma::Vector<3,int> ids[guild::NoticeCount];
    unsigned long long openedAt=0;
    int hovered=-1,count=0;
    int slots[guild::NoticeCount]={};
    skin::Rect box,cells[guild::NoticeCount],close,hand;
    float pointerX=-1.f,pointerY=-1.f;
};
Wall wall;
// 2.2.11: the traveler's record on the one guild roll (every Standing passage carries it), and their
// journal: the held jobs as the host last sent them (JournalEntry ... JournalEnd).
struct Roll { bool known=false; int rank=-1,done=0,joined=-1,hallX=0,hallY=0; };
Roll mine;
std::vector<ServerUpdates::ScarPassage> journal,journalIncoming;
bool journalKnown=false;
struct Destination {int x,y,z;bool ready;std::wstring title;};
std::vector<Destination> destinations;
bool searching=false;
unsigned long long searchUntil=0;
int waypointZ(const ServerUpdates::ScarPassage &e) {
    const int height=int((e.depth>>32)&0xffff);
    return height?height-32768:-100000;
}
const wchar_t *wayLabel(guild::JournalWay way) {
    switch(way) {
    case guild::JournalWay::Entrance:return L"Tower entrance";
    case guild::JournalWay::Down:return L"Stairs down";
    case guild::JournalWay::Up:return L"Stairs up";
    default:return L"";
    }
}
long long townKey(int x,int y){return (static_cast<long long>(x)<<32)|static_cast<long long>(unsigned(y));}
unsigned state(const ServerUpdates::ScarPassage &e){return unsigned((e.anchor>>32)&255);}
int reward(const ServerUpdates::ScarPassage &e){return int(e.anchor&0xffffffff);}
int needed(const ServerUpdates::ScarPassage &e){return int((e.anchor>>40)&255);}
const Paper *paperFor(long long town,int slot) {
    auto it=boards.find(town);
    if(it==boards.end() || slot<0 || slot>=guild::NoticeCount)return nullptr;
    const auto &p=it->second.papers[slot];
    return p.valid?&p:nullptr;
}
// 2.2.9: from the board data (TownGuildSpeech.cpp), so a scenario notice shows its own pips.
int difficulty(const ServerUpdates::ScarPassage &e) {
    return guild::noticeDifficulty(e);
}
void write(GameController &g,float x,float y,const std::wstring &s,float size,const float *colour) {
    const float black[]={0,0,0,.9f},clear[]={0,0,0,0};
    auto *fonts=g.m_engine->getFontEngine();
    fonts->renderText(L"resource1.dat",s,0,0,x,y,size,1,colour,black,clear,0,-1,true);
    fonts->renderText(L"resource1.dat",s,0,0,x,y,size,0,colour,clear,clear,0,-1,true);
}
float measure(GameController &g,const std::wstring &s,float size) {
    auto *font=g.m_engine->getFontEngine()->getFont(L"resource1.dat");
    if(!font || s.empty())return 0;
    plasma::Matrix<float> m;m.identity();
    plasma::Vector<2,float> lo,hi;
    font->measure(s,m,size,1.f,0.f,0.f,-1.f,lo,hi,0,true,-1,false);
    return hi[0]-(std::min)(0.f,lo[0]);
}
std::vector<std::wstring> wrap(GameController &g,const std::wstring &s,float size,float width) {
    // Wrapped in the player's language (plasma/Language.h): translated whole, then cut.
    return plasma::lang::wrap(plasma::lang::plain(s),width,[&](const std::wstring &line){return measure(g,line,size);});
}
std::wstring townName(GameController &g,long long town) {
    const int x=int(town>>32),y=int(town&0xffffffff);
    if(auto *record=g.m_world.getRecord(x/2048,y/2048))
        if(record->kind==Region::Record::SceneryCity)return g.m_world.m_speech.regionName(&g.m_world,record);
    return L"";
}
bool inside(GameController &g,float x,float y,float w,float h) {
    const auto p=g.m_engine->getPointer();
    return p[0]>=x && p[0]<x+w && p[1]>=y && p[1]<y+h;
}
// 2.2.224: a notice about work below ground: the depths below the town's tower (gathering, surveys, the lost
// scouts, the fever herb, a commission from a floor's own beasts) and the expeditions into a dungeon nearby.
bool belowGround(const ServerUpdates::ScarPassage &e) {
    switch (e.layer) {
    case guild::Delve: case guild::Survey: case guild::Rescue: case guild::Remedy: return true;
    case guild::Supply: return guild::mineSpecimen(int(e.discoveries & ~guild::SurveyQuestion)) >= 0;
    case guild::ScenarioLayer: {
        const int id = int(e.discoveries & 255);
        return id >= quests::FirstExpedition && id < quests::FirstExpedition + quests::ExpeditionKinds;
    }
    default: return false;
    }
}
// 2.2.224 (the player: "the poster board is for like overworld quests"): the board shows the work out in the country;
// The board and clerk show the same papers, including the hall's underground work.
bool onBoard(const Paper *p) {
    return p && p->valid && p->e.layer;
}
// Patch 712 (the player, 2026-12-07: "she told me the thing where I need to drop it beside her. I told you to fix this.
// It should be me talking to them and they have a slot for me to hand them the item for the quest, or just like a
// finish quest button when I have the item in my inventory when I talk to them"): the card of a job the traveler
// already holds, opened from one of the hall's people, has Finish quest in place of Accept. It lights when the
// pack holds what the job still lacks (or the work is done); pressing it hands exactly that over and asks to be
// paid. The host credits goods their sender lets go beside the hall's people (guild::consignUnits), so nothing
// touches the ground. (The earlier fix, 2.2.16, only made the request a card; the hand-over was never changed.)
const ServerUpdates::ScarPassage *heldJob(long long town,int slot) {
    for(const auto &j:journal)
        if(townKey(int(j.position[0]),int(j.position[1]))==town && int((j.anchor>>48)&255)==slot &&
           int((static_cast<unsigned long long>(j.anchor)>>56)&255)==255 && j.layer!=guild::ScenarioLayer)return &j;
    return nullptr;
}
int lacking(const ServerUpdates::ScarPassage &j){return (std::max)(0,int(j.depth&0xffffffff));}
inline int oldSubject(const ServerUpdates::ScarPassage &j) {
    return (j.move>>16)&0x7ff;
}
bool requested(const ServerUpdates::ScarPassage &j,const Item &item) {
    const int subject=guild::materialSubject(item);
    return subject>=0 && (subject==guild::noticeMaterial(j) || (subject && subject==oldSubject(j)));
}
int carried(GameController &g,const ServerUpdates::ScarPassage &j) {
    const int want=guild::noticeMaterial(j);
    if(want<0 || !g.m_player)return 0;
    int n=0;
    for(const auto &tab:g.m_player->m_inventory.m_inventoryTabs)for(const auto &s:tab)
        if(s.quantity>0 && s.item.category!=ItemCategoryNone && requested(j,s.item))n+=s.quantity;
    return n;
}
int handOver(GameController &g,const ServerUpdates::ScarPassage &j) {
    const int want=guild::noticeMaterial(j);
    int left=lacking(j),given=0;
    if(want<0 || !g.m_player)return 0;
    for(auto &tab:g.m_player->m_inventory.m_inventoryTabs)for(auto &s:tab)
        while(left>0 && s.quantity>0 && s.item.category!=ItemCategoryNone && requested(j,s.item)) {
            Interaction drop;drop.type=InteractionDrop;drop.item=s.item;
            g.m_player->m_interactions.push_back(drop);
            s.removeOne();--left;++given;
        }
    return given;
}
// Patch 750 (the player: the quest "doesn't tell you how many you have on hand"; its list row said "0 of 2 done" with
// one in the pack): a goods job is counted by what has been found so far, in the pack or already handed over.
std::wstring gatheredWords(GameController &g,const ServerUpdates::ScarPassage &j) {
    const int need=needed(j);
    const int have=(std::min)(need,(std::max)(0,need-lacking(j))+carried(g,j));
    return std::to_wstring(have)+L" of "+std::to_wstring(need)+(guild::noticeGathered(j)?L" gathered":L" cooked");
}
// The person the card was opened from, when they stand close enough to be handed something.
bool speakerInReach(GameController &g) {
    if(!g.m_player)return false;
    for(const auto &entry:g.m_world.m_creatures) {
        const auto *c=entry.second;
        if(!c || c->m_entityData.hp<=0 || !(c->m_entityData.spawnSlot==card.speaker) || !guild::actor(c->m_entityData.questZone[2]))continue;
        return plasma::Vector<3,float>(c->m_entityData.position-g.m_player->m_entityData.position).squaredLength()<=4.8f*4.8f;
    }
    return false;
}
// 0: the card is not a held job opened from a person; 1: held, something still lacking; 2: can be finished now.
struct Finish { int stage=0,have=0,lack=0;bool goods=false,inReach=false,done=false; };
Finish finishing(GameController &g,const ServerUpdates::ScarPassage &paper) {
    Finish f;
    if(!card.viaMenu || !(state(paper)&guild::NoticeYours))return f;
    const auto *held=heldJob(card.town,card.slot);
    if(!held)return f;
    f.goods=guild::noticeMaterial(*held)>=0;
    f.lack=lacking(*held);f.have=f.goods?carried(g,*held):0;
    f.done=(state(paper)&guild::NoticeReady) || (state(*held)&guild::NoticeReady) || f.lack==0;
    f.inReach=speakerInReach(g);
    f.stage=f.inReach && (f.done || (f.goods && f.have>=f.lack))?2:1;
    return f;
}
// What Accept would do, or why it cannot be pressed.
const wchar_t *blocked(const ServerUpdates::ScarPassage &e) {
    const unsigned s=state(e);
    if(s&guild::NoticeYours)return (s&guild::NoticeReady)?L"Done. Report to the clerk to be paid.":L"This job is yours.";
    if(s&64)return L"Another traveler has seen to this."; // 2.2.9: a scenario resolved by someone else
    if(s&guild::NoticeDoneToday)return L"You saw to this one today.";
    if(s&guild::NoticeUnsigned)return L"Sign the roll with the clerk inside first.";
    if(s&guild::NoticeLocked)return (s&guild::NoticeHard)?L"Hard work: Iron rank and up.":L"You carry this desk's work from another hall.";
    return nullptr;
}
void accept(GameController &g) {
    const auto now=GetTickCount64();
    if(!card.open || now-card.openedAt<300 || now-card.acceptedAt<600)return;
    const auto *p=paperFor(card.town,card.slot);
    if(!p || !p->e.layer)return;
    if(const Finish f=finishing(g,p->e);f.stage) {
        if(f.stage!=2)return;
        card.acceptedAt=now;
        if(!f.done)if(const auto *held=heldJob(card.town,card.slot))handOver(g,*held);
        Interaction ask;ask.type=InteractionGuildMenu;ask.position=card.speaker;
        ask.homeRevision=guild::menuChoice(guild::MenuHandIn,0);
        if(wollay::signHomeAction(g,ask))g.m_player->m_interactions.push_back(ask);
        card.open=false;
        return;
    }
    if(blocked(p->e))return;
    card.acceptedAt=now;
    if(card.viaMenu) {
        Interaction ask;ask.type=InteractionGuildMenu;ask.position=card.speaker;
        ask.homeRevision=guild::menuChoice(guild::MenuAccept,card.slot);
        if(wollay::signHomeAction(g,ask))g.m_player->m_interactions.push_back(ask);
        if(card.offer)card.open=false;
        return;
    }
    Interaction use;use.position=card.id;use.type=InteractionUseObject;use.homeRevision=guild::NoticeAccept;
    g.m_player->m_interactions.push_back(use);
}
}

bool fixture(int tag){return guild::notice(tag) || guild::guildPost(tag);}

// Patch 739 (the player: "you made up a currency called "marks" when there's literally copper, silver, and gold
// currency"): the guild's pay goes into the traveler's own purse, and a hire's fee or a lot won at the
// capital's auction comes out of it. The host says how much (copper); the purse is this game's to keep.
void purseCoin(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player || e.anchor<=0 || e.anchor>2000000000ll)return;
    int &purse=g.m_player->m_inventory.m_copperBalance;
    const int copper=int(e.anchor);
    if(e.reply-guild::Reply==guild::CoinPaid) {
        purse=Inventory::creditFits(purse,copper)?purse+copper:(std::numeric_limits<int>::max)();
        if(e.layer==1)
            ui_feel::raven(L"From the guild hall",L"The guild keeps no marks any more. Yours are paid out in coin: "+guild::coinWords(copper)+L".");
    } else purse=(std::max)(0,purse-copper);
    g.playSound(SoundDropCoin,g.m_player->m_entityData.position,.75f,1.f);
}
bool receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!guild::message(e.reply))return false;
    const int words=e.reply-guild::Reply;
    if(words==guild::CoinPaid || words==guild::CoinCharged){purseCoin(g,e);return true;}
    const long long town=townKey(int(e.position[0]),int(e.position[1]));
    if(words==guild::Notice) {
        const int slot=int((e.anchor>>48)&15);
        if(slot<guild::NoticeCount){auto &p=boards[town].papers[slot];p.valid=true;p.e=e;}
        if(boards.size()>64)boards.clear();
        return true;
    }
    if(words==guild::Standing) {
        standing[town]={e.layer,int(e.discoveries&~guild::SurveyQuestion)};
        // 2.2.11: one roll for every hall: the same standing shows at every branch.
        mine.known=true;mine.rank=e.layer-1;mine.done=int(e.discoveries&~guild::SurveyQuestion);
        mine.joined=int(e.anchor);mine.hallX=int(e.depth>>32);mine.hallY=int(e.depth&0xffffffff);
        for(auto &other:standing)other.second=standing[town];
        return true;
    }
    if(words==guild::JournalEntry) {
        if(journalIncoming.size()<16)journalIncoming.push_back(e);
        return true;
    }
    if(words==guild::JournalEnd) {
        journal.swap(journalIncoming);journalIncoming.clear();journalKnown=true;
        refreshMarkers(g);
        return true;
    }
    return false;
}

void refreshMarkers(GameController &g) {
    {
        std::vector<plasma::Vector<4,int>> markers;
        destinations.clear();
        bool search=false;
        auto add=[&](int x,int y,int z,bool ready,const std::wstring &title){
            markers.push_back({x,y,z,ready?1:0});
            destinations.push_back({x,y,z,ready,title});
        };
        for(const auto &j:journal) {
            const int mx=int(j.deepest>>32),my=int(j.deepest&0xffffffff);
            const auto way=guild::journalWay(j.depth);
            if(way==guild::JournalWay::Search){search=true;continue;}
            if(way==guild::JournalWay::Waiting)continue;
            const unsigned st=unsigned((j.anchor>>32)&255);
            bool ready=(st&guild::NoticeReady)!=0;
            // Patch 750: goods to be found in the wild have no sign while they are looked for. Once the pack
            // holds them, the sign stands where they are to be brought, green as for finished work.
            if(!ready && guild::noticeGathered(j)){if(carried(g,j)<lacking(j))continue;ready=true;}
            if(mx<=0 || my<=0)continue;
            auto title=guild::noticeTitle(j);
            if(*wayLabel(way))title=std::wstring(wayLabel(way))+L" - "+title;
            add(mx,my,waypointZ(j),ready,title);
        }
        if(search && !searching)searchUntil=GetTickCount64()+5200;
        searching=search;
        // 2.2.16: the leads the traveler is looking into, gold like work under way.
        for(const auto &lead:rumors::investigations())
            add(lead.x,lead.y,lead.z>0?lead.z:-100000,false,lead.title);
        for(const auto &m:supply_view::markers())
            add(m[0],m[1],m[2],m[3]!=0,m[3]?L"Deliver supplies":L"Collect supplies");
        g.m_worldMap.setGuildMarkers(markers);
    }
}

std::wstring label(GameController &g,const Zone::Object &o) {
    if(guild::guildPost(o.unused38))return L"Read the signpost";
    const auto *p=paperFor(o.occupantId,o.unused38-guild::NoticeTag);
    if(!onBoard(p))return L"Read the notice board";
    std::wstring text=L"Read the notice: "+guild::noticeTitle(p->e);
    if(state(p->e)&guild::NoticeYours)text+=L" (yours)";
    return text;
}

void use(GameController &g,const Zone::Object &o,const plasma::Vector<3,int> &id) {
    if(guild::guildPost(o.unused38)) {
        const int x=int(o.occupantId>>32),y=int(o.occupantId&0xffffffff);
        auto *record=g.m_world.getRecord(x/2048,y/2048);
        if(!record)return;
        const auto t=wollay::townPlan(record->seed,x,y,record->radius);
        const double u=wollay::townGuildU+3.5,v=wollay::townGuildV+9.5;
        const double dx=t.cx+(t.turn?v:u)-double(o.position[0]),dy=t.cy+(t.turn?u:v)-double(o.position[1]);
        static const wchar_t *const compass[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
        const int way=int(std::lround(std::atan2(dx,-dy)*4./3.14159265358979)+8)&7;
        const int steps=(std::max)(10,int((std::sqrt(dx*dx+dy*dy)+5)/10)*10);
        g.speakNearby(g.m_player->m_id,L"Adventurers' Guild: about "+std::to_wstring(steps)+L" steps "+compass[way]+
            (t.turn?L", on the south street off the square. Look for the blue crest and flag.":L", on the west street off the square. Look for the blue crest and flag."),true);
        return;
    }
    const int slot=o.unused38-guild::NoticeTag;
    const auto now=GetTickCount64();
    if(card.open && card.id==id){accept(g);return;}
    const auto *p=paperFor(o.occupantId,slot);
    if(!onBoard(p)) {
        g.speakNearby(g.m_player->m_id,!p?L"The papers are too far to read from here.":
                      p->e.layer?L"Nothing out in the country on this one. The desks inside keep the work below ground.":
                      L"Nothing posted on this one today. The papers change at dawn.",true);
        return;
    }
    // 2.2.226: the board opens its quest wall, every paper on it as a poster; the clicked one is lit. A poster's
    // Accept is still the use of its own paper, so the wall finds each paper's object on the board.
    wall=Wall{};
    wall.open=true;wall.town=o.occupantId;wall.at=o.position;wall.openedAt=now;wall.hovered=slot;
    for(auto &other:wall.ids)other={-1,-1,-1};
    wall.ids[slot]=id;
    for(int zx=id[0]-1;zx<=id[0]+1;++zx)
        for(int zy=id[1]-1;zy<=id[1]+1;++zy) {
            Zone *zone=g.m_world.zone(zx,zy);
            if(!zone)continue;
            for(size_t i=0;i<zone->m_objects.size();++i) {
                const auto &paper=zone->m_objects[i];
                if(paper.occupantId!=o.occupantId || !guild::notice(paper.unused38))continue;
                const int n=paper.unused38-guild::NoticeTag;
                if(n>=0 && n<guild::NoticeCount && wall.ids[n][2]<0)wall.ids[n]={zx,zy,int(i)};
            }
        }
}
// 2.2.226: a poster on the board's wall was picked: its notice card, over the wall.
void openFromWall(int slot) {
    if(slot<0 || slot>=guild::NoticeCount || wall.ids[slot][2]<0)return;
    card.open=true;card.id=wall.ids[slot];card.town=wall.town;card.slot=slot;card.at=wall.at;card.openedAt=GetTickCount64();
    card.viaMenu=false;card.offer=false;card.fromWall=true;
    wall.open=false;wall.reopen=true;
}

bool cardOpen(){return card.open;}

std::wstring way(GameController &g,const Creature &speaker,int townX,int townY) {
    if(!guild::frontDesk(g.m_world,townX,townY))return L"";
    auto *record=g.m_world.getRecord(townX/2048,townY/2048);
    if(!record)return L"";
    const auto t=wollay::townPlan(record->seed,townX,townY,record->radius);
    const double u=wollay::townGuildU+3.5,v=wollay::townGuildV+9.5;
    const double dx=t.cx+(t.turn?v:u)-double(speaker.m_entityData.position[0]);
    const double dy=t.cy+(t.turn?u:v)-double(speaker.m_entityData.position[1]);
    const double d=std::sqrt(dx*dx+dy*dy);
    if(d<14)return L"The guild? You're standing at its door. The clerk at the front desk keeps the roll.";
    static const wchar_t *const compass[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
    const int dir=int(std::lround(std::atan2(dx,-dy)*4./3.14159265358979)+8)&7;
    const int steps=(std::max)(10,int((d+5)/10)*10);
    return L"The Adventurers' Guild is about "+std::to_wstring(steps)+L" steps "+compass[dir]+
           (t.turn?L", on the south street off the square. Blue crest over the door, and a flag you can see over the roofs.":
                   L", on the west street off the square. Blue crest over the door, and a flag you can see over the roofs.");
}

bool key(GameController &g,unsigned char k) {
    if(!card.open)return false;
    if(k==VK_ESCAPE){card.open=false;return true;}
    if(k==VK_RETURN || k==controls::binding("interact")){accept(g);return true;}
    // 2.2.222: the notice holds the keys while it is up, as it holds the clicks (M, I and the rest
    // opened the map or the bag under it).
    return true;
}

bool click(GameController &g) {
    if(!card.open)return false;
    if(inside(g,card.ax,card.ay,card.aw,card.ah)){accept(g);return true;}
    if(inside(g,card.cx,card.cy,card.cw,card.ch)){card.open=false;return true;}
    return true; // the card is modal: a click elsewhere does nothing
}

bool drawFixture(GameController &g,const Zone::ObjectState &o,float distanceSquared,float fadeEnd,float fadeStart,
                 const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,const plasma::Vector<4,float> &tint) {
    if(!fixture(o.unused38))return false;
    if(!guild::notice(o.unused38))return true; // a fingerpost is its blocks
    const auto *p=paperFor(o.occupantId,o.unused38-guild::NoticeTag);
    if(!onBoard(p) || distanceSquared>48.f*48.f)return true;
    const unsigned s=state(p->e);
    const int light=(std::max)(70,g.m_world.cubeLight(int(o.position[0]),int(o.position[1]),int(o.position[2])+1,nullptr,0));
    const float alpha=distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f;
    g.m_shader->setAlpha((std::max)(0.f,alpha));
    g.m_shader->setShininess(0.f);
    plasma::Matrix<float> frame;frame.identity();
    frame.translate(float(g.m_drawOriginX+o.position[0]),float(g.m_drawOriginY+o.position[1]),float(o.position[2]));
    frame.rotateZ(float(o.rotation*90));
    // Local frame: the paper's face looks toward -y; the board's face is at y = -0.08.
    auto box=[&](float x0,float y0,float z0,float w,float d,float h,float r,float gr,float b) {
        plasma::Matrix<float> m=frame;
        m.translate(x0,y0,z0);m.scale(w,d,h);
        g.m_shader->setMaterialColor({r*tint[0],gr*tint[1],b*tint[2],light/255.f*tint[3]});
        g.m_shader->setMatrices(m,view,projection);
        g.m_cubeSprite->draw();
    };
    const bool yours=(s&guild::NoticeYours)!=0,done=(s&guild::NoticeDoneToday)!=0;
    const float pr=done?.70f:yours?.86f:.94f,pg=done?.68f:yours?.92f:.90f,pb=done?.62f:yours?.80f:.77f;
    box(-.575f,-.13f,0.f,1.15f,.05f,1.3f,pr,pg,pb);
    // A brass pin, and a red one for hard work.
    const bool hard=(s&guild::NoticeHard)!=0;
    box(-.05f,-.17f,1.17f,.1f,.05f,.08f,hard?.78f:.80f,hard?.18f:.64f,hard?.14f:.28f);
    // Lines of writing under the picture, and the difficulty marks at the foot.
    for(int i=0;i<3;++i)box(-.42f+(i==2?.0f:.0f),-.14f,.40f-i*.1f,i==2?.5f:.84f,.012f,.035f,.30f,.25f,.22f);
    const int marks=difficulty(p->e);
    for(int i=0;i<marks;++i)box(-.33f+i*.14f,-.14f,.07f,.09f,.012f,.09f,.62f,.20f,.16f);
    // A taken paper carries the guild's red seal; finished work a gold one.
    if(yours)box(.24f,-.15f,.06f,.2f,.03f,.2f,(s&guild::NoticeReady)?.92f:.72f,(s&guild::NoticeReady)?.74f:.12f,(s&guild::NoticeReady)?.22f:.12f);
    if(done)box(-.5f,-.145f,.58f,1.f,.012f,.1f,.45f,.12f,.10f);
    // The picture: the job's trophy, specimen, herb or lamp, as its own model, standing on the paper.
    const Item picture=guild::noticePicture(p->e);
    if(picture.category!=ItemCategoryNone) {
        if(auto *model=g.m_world.m_spriteManager.itemSprite(&picture)) {
            const float longest=float((std::max)({model->sizeX(),model->sizeY(),model->sizeZ()}));
            if(longest>0) {
                const float fit=.58f/longest;
                plasma::Matrix<float> m=frame;
                m.translate(0.f,-.16f,.84f);
                // 2.2.225 (the player: the pinned models showed "only as thin edge-on strips"): the model is turned
                // so its thinnest side lies against the paper and its broad face looks at the reader. The
                // fixed quarter turn about x stood the flat item models (thin in y) on their edges.
                const int sx=model->sizeX(),sy=model->sizeY(),sz=model->sizeZ();
                if(sz<sy && sz<=sx) m.rotateX(90.f);       // thin in z: tip the top toward the reader
                else if(sx<sy && sx<sz) m.rotateZ(90.f);   // thin in x: turn it a quarter about the upright
                m.scale(fit,fit,fit);
                m.translate(-model->sizeX()*.5f,-model->sizeY()*.5f,-model->sizeZ()*.5f);
                const float dim=done?.6f:1.f;
                g.m_shader->setMaterialColor({dim*tint[0],dim*tint[1],dim*tint[2],light/255.f*tint[3]});
                g.m_shader->setMatrices(m,view,projection);
                model->draw();
            }
        }
    }
    return true;
}

// 2.2.9 (the player: the card "doesn't match the game's art style"; the turning picture covered the
// details, and the details were tiny): the card is drawn with the menus' own pieces (NovaSkin.h
// card, section labels, wells, buttons and outlined text) at the menus' scale (skin::state().scale,
// about 1.7 at 1080p), like the bag, the vendor and the map frame. The subject's model sits small
// in a well at the left; the details run beside it. Everything comes from the board passage
// (title, picture, where, asks, reward), so any posting the board carries reads the same way.
// 2.2.226 (the player: "the description at the top, written like a real posted request, with the details below";
// "a 3D model of the target, and an Accept button at the bottom"; "slightly transparent backgrounds like the old
// inventory"): the request in the asker's own words first, signed by the hall that posted it; the details on
// their grid below with the subject's model turning in a large well beside them; standing, why Accept is closed
// if it is, and the buttons along the foot. The card is the see-through glass of the guild menus.
// 2.2.228 (the player: a quest shows "the model of the enemy that needs to be killed, or whoever needs to be saved"):
// the living subject of a notice (guild::noticeSubject) standing in the given window rectangle, turned by yaw.
// The figure is a client-only creature dressed as the host dresses the real one (QuestScenarios.inl bring: its
// size and its colouring), kept by subject so its looks hold still while the window is open. False when the
// notice is about a thing, which keeps its item picture.
// The figure faces the reader and sways a little to each side; it never turns its back (the player, 2026-12-07: a
// picture caught the girl to be rescued from behind, and nobody could tell who she was).
float subjectYaw(unsigned long long now){return 20.f+30.f*std::sin(float(now%8000ull)*(6.2831853f/8000.f));}
bool drawSubject(GameController &g,const ServerUpdates::ScarPassage &e,float left,float top,float width,float height,float yaw) {
    guild::NoticeSubject s;
    if(width<16.f || height<16.f || !guild::noticeSubject(e,s) || s.race<0)return false;
    struct Figure { std::unique_ptr<Creature> body; guild::NoticeSubject of; };
    static Figure figures[8];
    static unsigned turn=0;
    Figure *f=nullptr;
    for(auto &q:figures)if(q.body && q.of.race==s.race && q.of.scale==s.scale && q.of.rat==s.rat)f=&q;
    if(!f) {
        f=&figures[turn++%8u];
        f->of=s;
        f->body.reset(new Creature(-52070-static_cast<long long>(f-figures)));
        auto &d=f->body->m_entityData;
        d.race=s.race;
        fillAppearance(d.race,d.appearance,nullptr);
        if(s.rat) {   // a city's rats wear their own model on the mole rig (CityQuarters.inl ratLook)
            d.appearance.headModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-head.cub",d.appearance.headModel);
            d.appearance.chestModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-body.cub",d.appearance.chestModel);
            d.appearance.feetModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-foot.cub",d.appearance.feetModel);
            d.appearance.handsModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-hand.cub",d.appearance.handsModel);
        }
        const float grow=s.scale;
        d.appearance.size*=grow;d.appearance.chestScale*=grow;d.appearance.headScale*=grow;d.appearance.feetScale*=grow;
        d.appearance.handsScale*=grow;d.appearance.tailScale*=grow;d.appearance.wingScale*=grow;
        d.appearance.shoulderModelScale*=grow;d.appearance.weaponScale*=grow;
        d.hp=f->body->maxHP();
    }
    Creature &figure=*f->body;
    auto &d=figure.m_entityData;
    d.position=plasma::Vector<3,Fixed>(Fixed(0),Fixed(0),Fixed(0));
    d.velocity=plasma::Vector<3,float>(0.f,0.f,0.f);
    d.acceleration=plasma::Vector<3,float>(0.f,0.f,0.f);
    figure.m_drawnPosition=d.position;
    figure.m_drawnRotation=plasma::Vector<3,float>(0.f,0.f,yaw);
    figure.m_walkAmplitude=0.f;
    figure.m_walkPhase+=g.m_engine->getFrameTime()*.0075f;
    // Everything the figure changes on the device is handed back (CharacterWidget::drawFigure).
    IDirect3DStateBlock9 *interfaceState=nullptr;
    if(FAILED(g.m_device->CreateStateBlock(D3DSBT_ALL,&interfaceState)))interfaceState=nullptr;
    else interfaceState->Capture();
    const float viewportWidth=float(g.m_engine->viewportWidth()),viewportHeight=float(g.m_engine->viewportHeight());
    D3DRECT area={LONG((std::max)(0.f,left)),LONG((std::max)(0.f,top)),LONG((std::min)(viewportWidth,left+width)),
                  LONG((std::min)(viewportHeight,top+height))};
    if(area.x2>area.x1 && area.y2>area.y1)g.m_device->Clear(1,&area,D3DCLEAR_ZBUFFER,0,1.0f,0);
    g.m_device->SetRenderState(D3DRS_ZENABLE,TRUE);
    g.m_device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESS);
    plasma::Vector<4,float> lights[16];plasma::Vector<3,float> colours[16];
    for(int i=0;i<16;++i){lights[i]={0,0,0,0};colours[i]={0,0,0};}
    g.m_shader->apply();
    g.m_shader->setPointLights(lights,colours);
    g.m_shader->setAlpha(1.0f);
    g.m_shader->setShininess(0.0f);
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,1.f));
    g.m_shader->setCameraPosition(plasma::Vector<3,float>(0.f,0.f,0.f));
    g.m_shader->setLight(plasma::Vector<4,float>(1.f,1.f,1.f,1.f),plasma::Vector<4,float>(.2f,.3f,.4f,1.f),
                         plasma::Vector<3,float>(.5f,1.f,1.5f).normalized(),plasma::Vector<4,float>(.4f,.4f,.4f,1.f));
    g.m_shader->setFogScale(1.0e9f);
    // Seen as the character list sees its people, from the distance at which the body (the taller of its
    // height and its length: a wolf is long, an ogre tall) fills about four fifths of the rectangle.
    const auto &size=d.appearance.size;
    const float body=(std::max)(.9f,(std::max)(size[2]*1.15f,(std::max)(size[0],size[1])*1.5f));
    const float fill=(std::min)(height,width*1.1f)*.80f;
    const float distance=body*viewportHeight*1.2071f/fill;
    plasma::Matrix<float> view;
    view.identity();
    view.translate(0.f,0.f,distance);
    view.rotateX(-95.f);
    view.rotateZ(45.f);
    const float focal=1.f/std::tan(.39269909f);
    plasma::Matrix<float> projection;
    for(int i=0;i<16;++i)projection.m_elements[i]=0.f;
    projection.m_elements[0]=-(focal/(viewportWidth/viewportHeight));
    projection.m_elements[5]=focal;
    projection.m_elements[10]=1.0001f;
    projection.m_elements[11]=1.f;
    projection.m_elements[14]=-.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((left+width*.5f-viewportWidth*.5f)/viewportWidth*2.f,
                        (top+height*.5f-viewportHeight*.5f)/viewportHeight*-2.f,0.f);
    projection=placement*projection;
    figure.m_animationState.addSprites(g.m_shader,view,projection,&g.m_world.m_spriteManager,g.m_engine->getFrameTime(),
                                       plasma::Vector<4,float>(s.r/255.f,s.g/255.f,s.b/255.f,1.f),Fixed(0),Fixed(0),0,nullptr);
    g.m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
    if(interfaceState){interfaceState->Apply();interfaceState->Release();}
    return true;
}
void drawCard(GameController &g) {
    if(!card.open)return;
    const auto *p=paperFor(card.town,card.slot);
    const auto &body=g.m_player->m_entityData;
    if(!p || !p->e.layer || body.hp<=0 || g.m_mapOpen || plasma::Vector<3,float>(body.position-card.at).squaredLength()>6.5f*6.5f ||
       (!card.viaMenu && !g.m_world.object(card.id))){card.open=false;return;}
    const auto &e=p->e;
    const unsigned s=state(e);
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    skin::useEngine(g.m_engine);
    st.k=(std::min)(st.k,(std::max)(.55f,(float(g.m_windowHeight)-16.f)/452.f));
    const float k=st.k;
    float W=560.f*k;
    if(W>float(g.m_windowWidth)-24.f){W=float(g.m_windowWidth)-24.f;}
    const float pad=16.f*k,headerH=46.f*k,lineStep=16.f*k;
    const std::wstring town=townName(g,card.town);
    // The request, as it was posted.
    auto words=e;words.reply=guild::Reply+guild::Notice;
    const float paperIn=12.f*k;
    const auto request=dialog_menu::wrapText(guild::line(words),10.f,W-2*pad-2*paperIn,7);
    std::wstring sign=card.offer?std::wstring(L"Asked of you face to face"):std::wstring(L"Posted by the Adventurers' Guild");
    if(!town.empty())sign+=L", "+town;
    if(guild::noticeGathered(e)) {
        const auto source=guild::noticeWhere(e);
        if(!source.empty())sign=L"Gather in "+source;
    }
    const float paperTop=headerH+12.f*k;
    const float paperH=paperIn+lineStep*float(request.size())+20.f*k;
    // The details on a grid: the label column as wide as its widest label, each value wrapping under itself.
    const float well=124.f*k;
    const float detailsTop=paperTop+paperH+14.f*k;
    float labelW=0.f;
    for(const wchar_t *name:{L"WHERE",L"BRING TO",L"ASKS",L"DIFFICULTY",L"REWARD",L"TIME"})labelW=(std::max)(labelW,skin::textWidth(name,9.f));
    labelW+=14.f*k;
    const float textX=pad,valueX=textX+labelW,valueW=W-pad-well-16.f*k-valueX,lineH=14.f*k,rowGap=8.f*k;
    std::wstring hardness;const int marks=difficulty(e);guild::noticeDifficulty(e,&hardness);
    const float pip=9.f*k,pipStep=13.f*k,pipsW=pipStep*3.f+6.f*k;
    struct Row{const wchar_t *name;std::vector<std::wstring> lines;skin::Color colour;bool pips=false;float top=0;};
    // Patch 750: goods to be found in the wild say where they are to be brought, never where they are found;
    // a goods job already held counts what the pack holds.
    const bool wild=guild::noticeGathered(e);
    const std::wstring place=!wild?guild::noticeWhere(e):
        std::wstring(card.offer || card.slot==4?L"The one who asked":L"The guild hall")+(town.empty()?std::wstring():L" in "+town);
    std::wstring asks=guild::noticeAsk(e);
    if((s&guild::NoticeYours) && !(s&guild::NoticeReady))
        if(const auto *held=heldJob(card.town,card.slot);held && guild::noticeMaterial(*held)>=0)asks=gatheredWords(g,*held);
    Row rows[5]={{wild?L"BRING TO":L"WHERE",dialog_menu::wrapText(place,10.f,valueW,3),skin::pal::ink},
                 {L"ASKS",dialog_menu::wrapText(asks,10.f,valueW,3),skin::pal::ink},
                 {L"DIFFICULTY",dialog_menu::wrapText(hardness,10.f,valueW-pipsW,2),marks==3?skin::pal::bad:skin::pal::ink,true},
                 {L"REWARD",dialog_menu::wrapText(guild::coinWords(guild::coin(reward(e))),10.f,valueW,1),skin::pal::gold},
                 {L"TIME",dialog_menu::wrapText(guild::noticeTime(e),10.f,valueW,2),skin::pal::muted}};
    float at=detailsTop+4.f*k;
    for(auto &r:rows){r.top=at;at+=float((std::max)(size_t(1),r.lines.size()))*lineH+rowGap;}
    // Under the well: who the figure is, and what is asked of the reader about them.
    guild::NoticeSubject who;
    const bool captioned=guild::noticeSubject(e,who) && who.race>=0 && !who.name.empty();
    const float captionH=captioned?27.f*k:0.f;
    const float detailsBottom=(std::max)(at,detailsTop+well+captionH);
    const float footTop=detailsBottom+12.f*k;
    const float H=footTop+70.f*k;
    const float x=std::floor((float(g.m_windowWidth)-W)*.5f),y=std::floor((std::max)(8.f,(float(g.m_windowHeight)-H)*.42f));
    skin::card(skin::Rect{x,y,W,H},0,4);
    const float b=float(skin::kr(1.5f));
    const float titleX=pixel_art::banner(skin::Rect{x+b,y+b,W-2*b,headerH-b},
        card.offer?skin::rgba(.46f,.22f,.18f,.84f):skin::rgba(.16f,.30f,.62f,.84f),pixel_art::Scroll);
    // The posted request: a pale sheet of glass, a brass pin at its head.
    const skin::Rect paper{x+pad,y+paperTop,W-2*pad,paperH};
    skin::rounded(paper,skin::kr(4),skin::rgba(.96f,.90f,.74f,.13f),skin::rgba(.96f,.90f,.74f,.07f));
    skin::outline(paper,skin::kr(4),skin::rgba(1.f,.92f,.70f,.26f));
    skin::rounded(paper.cx()-4.f*k,paper.y-3.f*k,8.f*k,8.f*k,skin::kr(4),skin::rgba(.95f,.78f,.36f),skin::rgba(.70f,.50f,.20f));
    // Buttons along the foot (their boxes are also the click targets, see click()).
    const Finish finish=finishing(g,e);
    const bool can=finish.stage?finish.stage==2:!blocked(e);
    card.aw=132.f*k;card.ah=28.f*k;card.cw=card.offer?104.f*k:96.f*k;card.ch=28.f*k;
    card.cx=x+W-pad-card.cw;card.cy=y+H-pad-card.ch;
    card.ax=card.cx-10.f*k-card.aw;card.ay=card.cy;
    const bool overAccept=inside(g,card.ax,card.ay,card.aw,card.ah),overClose=inside(g,card.cx,card.cy,card.cw,card.ch);
    skin::button(skin::Rect{card.ax,card.ay,card.aw,card.ah},can && overAccept,false,can);
    skin::button(skin::Rect{card.cx,card.cy,card.cw,card.ch},overClose,false,false);
    // The subject's well, and the difficulty pips on their own line's text height.
    const skin::Rect pictureWell{x+W-pad-well,y+detailsTop,well,well};
    skin::well(pictureWell,false,0,false);
    {
        const float base=y+rows[2].top+11.f*k;
        for(int i=0;i<3;++i) {
            const float px=x+valueX+float(i)*pipStep;
            skin::rounded(px,base-8.f*k,pip,pip,skin::kr(2),
                i<marks?skin::rgba(.92f,.46f,.30f):skin::rgba(.25f,.28f,.36f,.85f),i<marks?skin::rgba(.80f,.34f,.22f):skin::rgba(.20f,.22f,.30f,.85f));
        }
    }
    for(int i=1;i<5;++i)skin::fill(x+textX,y+rows[i].top-rowGap*.5f-2.f*k,valueX+valueW-textX,1.f,skin::rgba(.55f,.70f,.90f,.12f));
    skin::divider(x+pad,y+footTop-2.f*k,W-2*pad);
    skin::flush(true,true);
    // Text: white with the black outline, as in every other menu.
    const skin::Color white=skin::pal::ink,muted=skin::pal::muted,gold=skin::pal::gold,
                      red=skin::pal::bad,green=skin::pal::good;
    {
        std::wstring title=guild::noticeTitle(e);
        const float room=x+W-pad-titleX;
        float size=12.f;
        if(skin::textWidth(title,size)>room)size=10.f;
        const auto titleLines=dialog_menu::wrapText(title,size,room,2);
        if(titleLines.size()>1) {
            skin::text(titleLines[0],titleX,y+17.f*k,size,white,0,true,2.f);
            skin::text(titleLines[1],titleX,y+29.f*k,size,white,0,true,2.f);
        } else skin::text(title,titleX,y+21.f*k,size,white,0,true,2.f);
        if(titleLines.size()<=1)
            skin::text(belowGround(e)?L"Work below ground":L"Work in the country",titleX,y+36.f*k,9.f,skin::rgba(1.f,.88f,.58f),0,true,2.f);
    }
    for(size_t i=0;i<request.size();++i)
        skin::text(request[i],paper.x+paperIn,paper.y+paperIn+lineStep*float(i)+6.f*k,10.f,white,0,true,2.f);
    skin::text(sign,paper.x+paper.w-paperIn,paper.y+paper.h-8.f*k,8.f,skin::rgba(1.f,.88f,.58f),2,true,2.f);
    for(const auto &r:rows) {
        const float base=y+r.top+11.f*k;
        skin::text(r.name,x+textX,base,9.f,skin::pal::label,0,true,2.f);
        const float vx=x+valueX+(r.pips?pipsW:0.f);
        for(size_t i=0;i<r.lines.size();++i)skin::text(r.lines[i],vx,base+float(i)*lineH,10.f,r.colour,0,true,2.f);
    }
    if(captioned) {
        skin::text(who.role,pictureWell.cx(),pictureWell.y+well+11.f*k,8.f,skin::pal::label,1,true,2.f);
        const float nameSize=skin::textWidth(who.name,9.f)>well+8.f*k?8.f:9.f;
        skin::text(who.name,pictureWell.cx(),pictureWell.y+well+22.f*k,nameSize,white,1,true,2.f);
    }
    // Standing, and why Accept is closed if it is.
    std::wstring rank=L"Not on the guild roll";
    skin::Color rankColour=muted;
    auto it=standing.find(card.town);
    if(it!=standing.end() && it->second.first>0) {
        rank=std::wstring(guild::rankName(it->second.first-1))+L" rank, "+std::to_wstring(it->second.second)+L" jobs done";
        rankColour=gold;
    }
    if(!card.offer)skin::text(rank,x+pad,y+footTop+16.f*k,10.f,rankColour,0,true,2.f); // a plea is not the guild's paper
    {
        const wchar_t *fixed=blocked(e);
        std::wstring why=fixed?fixed:L"";
        bool good=(s&guild::NoticeReady)!=0;
        if(finish.stage) {
            good=finish.stage==2;
            if(finish.done)why=finish.inReach?L"The work is done. Finish it here.":L"The work is done. Step closer to finish it.";
            else if(!finish.goods)why=L"This job is yours.";
            else if(finish.have>=finish.lack)why=finish.inReach?L"You carry what was asked. Hand it over.":L"You carry what was asked. Step closer to hand it over.";
            else why=L"You carry "+std::to_wstring(finish.have)+L" of the "+std::to_wstring(finish.lack)+L" still wanted.";
        }
        if(!why.empty()) {
            const auto reason=dialog_menu::wrapText(why,9.f,card.ax-x-pad-8.f*k,2);
            for(size_t i=0;i<reason.size();++i)
                skin::text(reason[i],x+pad,y+H-pad-8.f*k-float(reason.size()-1-i)*12.f*k,9.f,good?green:finish.stage?muted:red,0,true,2.f);
        }
    }
    const std::string keyName=controls::label(controls::binding("interact"));
    const std::wstring acceptWord=finish.stage?L"Finish quest":L"Accept";
    const std::wstring acceptText=gamepad::hint(acceptWord+L"  "+std::wstring(keyName.begin(),keyName.end()),acceptWord+L"  X");
    skin::text(acceptText,card.ax+card.aw*.5f,card.ay+card.ah*.5f+4.f*k,10.f,can?white:muted,1,true,2.f);
    const wchar_t *closeKey=finish.stage?L"Close":card.offer?L"Decline":card.fromWall||card.viaMenu?L"Back":L"Close";
    skin::text(gamepad::hint(std::wstring(closeKey)+L"  Esc",std::wstring(closeKey)+L"  B"),card.cx+card.cw*.5f,card.cy+card.ch*.5f+4.f*k,10.f,white,1,true,2.f);
    st.alpha=keepAlpha;st.k=keepK;
    // The subject's own model, large in its well, facing the reader: the creature to be fought or saved where
    // the work is about one (2.2.228), the thing to be brought otherwise (that one turns).
    const Item picture=guild::noticePicture(e);
    if(drawSubject(g,e,pictureWell.x+3.f*k,pictureWell.y+3.f*k,pictureWell.w-6.f*k,pictureWell.h-6.f*k,
                   subjectYaw(GetTickCount64()))) {
    } else if(picture.category!=ItemCategoryNone) {
        g.m_device->Clear(0,0,D3DCLEAR_ZBUFFER,0xffffffff,1.0f,0);
        g.m_shader->apply();
        g.m_shader->setLight(plasma::Vector<4,float>(1,1,1,1),plasma::Vector<4,float>(.2f,.3f,.4f,1),
                             plasma::Vector<3,float>(.5f,.4f,-.6f).normalized(),plasma::Vector<4,float>(.4f,.4f,.4f,1));
        plasma::Vector<4,float> lights[16];plasma::Vector<3,float> colours[16];
        for(int i=0;i<16;++i){lights[i]={0,0,0,0};colours[i]={0,0,0};}
        g.m_shader->setPointLights(lights,colours);
        g.m_shader->setMaterialColor({1,1,1,1});
        const float spin=float(GetTickCount64()%12000)*.03f;
        g.drawItem(pictureWell.cx(),pictureWell.cy(),plasma::Vector<3,float>(-110.f,0.f,spin),.036f*k*(well/(64.f*k)),&picture,0.f);
    }
}

// Test harness only (PlaytestUi.h "board"): the nearest notice paper with work on it is used as the
// traveler's own use of it would be (the quest wall opens); with `cardToo` its own card is opened over
// the wall. Returns what it did.
const char *playtestBoard(GameController &g,bool cardToo) {
    if(!g.m_player)return "no-player";
    const auto &at=g.m_player->m_entityData.position;
    const int zx0=int(at[0])/256,zy0=int(at[1])/256;
    const Zone::Object *best=nullptr;plasma::Vector<3,int> bestId{-1,-1,-1},anyId{-1,-1,-1};double bestD=1e18;bool papers=false;
    for(int zx=zx0-1;zx<=zx0+1;++zx)for(int zy=zy0-1;zy<=zy0+1;++zy) {
        Zone *zone=g.m_world.zone(zx,zy);
        if(!zone)continue;
        for(size_t i=0;i<zone->m_objects.size();++i) {
            const auto &o=zone->m_objects[i];
            if(!guild::notice(o.unused38))continue;
            if(!papers)anyId={zx,zy,int(i)};
            papers=true;
            if(!onBoard(paperFor(o.occupantId,o.unused38-guild::NoticeTag)))continue;
            const double dx=double(o.position[0])-double(at[0]),dy=double(o.position[1])-double(at[1]),d=dx*dx+dy*dy;
            if(d<bestD){bestD=d;best=&o;bestId={zx,zy,int(i)};}
        }
    }
    if(!best && papers) {
        // The first reading asks the host for the board, as the traveler's own use of a paper does.
        Interaction ask;ask.position=anyId;ask.type=InteractionUseObject;ask.homeRevision=0;
        g.m_player->m_interactions.push_back(ask);
        return "no-work-on-the-board-asked-the-host";
    }
    if(!best)return "no-board-here";
    card.open=false;
    use(g,*best,bestId);
    if(!wall.open)return "wall-not-open";
    if(cardToo){openFromWall(best->unused38-guild::NoticeTag);return card.open?"card":"card-not-open";}
    return "wall";
}
}
}
