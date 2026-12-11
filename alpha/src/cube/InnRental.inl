// The character's paid slip and purse move together. The host assigns the numbered room.
namespace inn_rental {
using wollay::inns::Night;
using wollay::inns::Booking;
struct Wallet {
    unsigned format=2,book=0,serial=0;
    Booking held;
    Night waiting;
};
struct Desk {
    std::string owner;Wallet wallet;
    unsigned long long next=0;
    bool readable=false;
};
Desk &desk(GameController &g) {
    static Desk state;
    if(state.owner==g.m_cameraBookmarkKey && (state.readable || GetTickCount64()<state.next))return state;
    state={};state.owner=g.m_cameraBookmarkKey;state.next=GetTickCount64()+3000;
    if(state.owner.empty())return state;
    BytesIO b;bool found=false;
    if(!g.m_charactersDatabase.readOptional(state.owner+"/inn-night/v2",b,found))return state;
    if(found) {
        Wallet saved;
        if(b.size()!=sizeof(saved) || !b.take(saved) || saved.format!=2 || !saved.book ||
           (saved.waiting.number && (!saved.waiting.sane() || saved.waiting.number!=saved.serial || saved.waiting.book!=saved.book)) ||
           (saved.held.room && (saved.held.room<1 || saved.held.room>wollay::inns::Rooms || saved.held.night.day<0)))return state;
        state.wallet=saved;
    } else {
        if(!g.m_charactersDatabase.readOptional(state.owner+"/inn-night/v1",b,found))return state;
        if(found) {
            int paper[5]{};
            if(b.size()!=sizeof(paper) || !b.take(paper) || paper[2]<1 || paper[2]>wollay::inns::Rooms ||
               paper[3]<0 || paper[4]<paper[3] || static_cast<long long>(paper[4])-paper[3]>1)return state;
            auto &held=state.wallet.held;held.room=paper[2];
            held.night.x=paper[0];held.night.y=paper[1];held.night.day=paper[3];held.night.checkout=paper[4];
        }
        try {std::random_device entropy;state.wallet.book=entropy();}catch(...){return state;}
        if(!state.wallet.book)return state;
    }
    state.readable=true;return state;
}
bool store(GameController &g,Desk &s,const Wallet &next,int balanceChange) {
    auto &coins=g.m_player->m_inventory.m_copperBalance;
    const auto after=static_cast<long long>(coins)+balanceChange;
    if(after<0 || after>2147483647)return false;
    BytesIO data;data.write(&next,sizeof(next));const int before=coins;coins=int(after);
    if(!g.persistCharacter(g.m_selectedCharacter,g.m_player,false,s.owner+"/inn-night/v2",&data)){coins=before;return false;}
    s.wallet=next;return true;
}
// The ward resident's own town (their questZone carries its centre).
bool townOf(World &w,const Creature &c,wollay::TownPlan &out) {
    const auto &id=c.m_entityData.questZone;
    auto *record=w.getRecord(id[0]/2048,id[1]/2048);
    if(!record || record->kind!=Region::Record::SceneryCity) return false;
    out=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
    return true;
}
// This keeper lets rooms: the ward innkeeper of a revision-7 town.
bool lets(World &w,const Creature &keeper,wollay::TownPlan *town=nullptr) {
    if(wollay::wardRole(keeper)!=wollay::Keeper) return false;
    wollay::TownPlan t;
    if(!townOf(w,keeper,t) || !wollay::inns::applies(t)) return false;
    if(town) *town=t;
    return true;
}
bool mine(GameController &g,const Zone::ObjectState &o) {
    auto &s=desk(g);const auto &held=s.wallet.held;
    if(!held.room || !wollay::inns::current(g.m_world,held.night) || held.room!=wollay::inns::room(o.unused38))return false;
    auto *rec=g.m_world.getRecord(held.night.x/2048,held.night.y/2048);
    if(!rec || rec->kind!=Region::Record::SceneryCity)return false;
    const auto t=wollay::townPlan(rec->seed,held.night.x,held.night.y,rec->radius);
    const auto tile=wollay::inns::at(wollay::inns::rooms[held.room-1].bedX,8);
    return int(o.position[0])==wollay::wardX(t,tile) && int(o.position[1])==wollay::wardY(t,tile);
}
std::wstring price(int copper) { return death_toll::coinText(copper); }
std::wstring label(GameController &g,const Creature &keeper) {
    World &w=g.m_world;
    wollay::TownPlan t;
    if(!lets(w,keeper,&t)) return L"";
    const auto &held=desk(g).wallet.held;
    if(held.room && wollay::inns::current(w,held.night) && held.night.x==t.cx && held.night.y==t.cy)
        return held.night.book?L"About my room":L"Show my paid room slip";
    return L"Rent a room ("+price(wollay::inns::fee(t))+L")";
}
void poll(GameController &g) {
    if(!g.m_player || g.m_cameraBookmarkKey.empty())return;
    auto &s=desk(g);const auto &n=s.wallet.waiting;
    if(!s.readable || !n.number || GetTickCount64()<s.next)return;
    s.next=GetTickCount64()+3000;
    auto action=wollay::inns::bookingAction(n);
    if(wollay::signHomeAction(g,action))g.m_player->m_interactions.push_back(action);
}
std::wstring rent(GameController &g,const Creature &keeper) {
    wollay::TownPlan t;if(!g.m_player || !lets(g.m_world,keeper,&t))return {};
    auto &s=desk(g);if(!s.readable)return L"Give me a moment to find the guest book.";
    const auto &old=s.wallet.held;
    const bool already=old.room && wollay::inns::current(g.m_world,old.night) && old.night.x==t.cx && old.night.y==t.cy;
    if(already && old.night.book)return L"Room "+std::to_wstring(old.room)+L" is yours until ten. The stair is by the side wall.";
    if(s.wallet.waiting.number){poll(g);return L"One moment. I'm checking the room book.";}
    Wallet next=s.wallet;
    if(next.serial==0xffffffffu || g.m_world.m_day>=2147483647)return L"I can't enter another night in the book.";
    const int checkout=g.m_world.m_day+(g.m_world.m_time>=7*3600000);
    const int cost=already?0:wollay::inns::fee(t);
    if(g.m_player->m_inventory.m_copperBalance<cost)return L"A room is "+price(cost)+L" for the night.";
    next.waiting={next.book,++next.serial,t.cx,t.cy,already?old.night.day:g.m_world.m_day,
                  already?old.night.checkout:checkout,cost,already?old.room:0};
    if(!store(g,s,next,-cost))return L"I couldn't enter your name. Keep your coin a moment.";
    s.next=0;poll(g);return L"Let me see which room is yours.";
}
void reply(GameController &g,const ServerUpdates::ScarPassage &e) {
    auto &s=desk(g);auto next=s.wallet;const auto n=next.waiting;
    if(!s.readable || !n.number || n.book!=e.discoveries || n.number!=e.depth)return;
    Booking answer{n,e.layer,e.move};if(!wollay::inns::validBooking(answer))return;
    if(answer.room)next.held=answer;
    next.waiting={};
    if(!store(g,s,next,e.move==wollay::inns::Booked?0:n.fee))return;
    std::wstring words;
    if(answer.room)words=L"Room "+std::to_wstring(answer.room)+L", up the stair by the side wall. The number is by the door. Checkout is at ten.";
    else if(e.move==wollay::inns::Full)words=n.fee?L"Every room is spoken for tonight. Here's your fare back.":L"Every room is spoken for. Hold on to your old slip.";
    else words=n.fee?L"I couldn't put that night in the book. Here's your fare back.":L"Bring your slip to the keeper before checkout.";
    auto *keeper=g.m_world.creatureByID(e.anchor);
    g.speakNearby(keeper && g.m_world.interactionLine(g.m_player->sightPosition(),keeper->sightPosition(),7.f)?keeper->m_id:g.m_player->m_id,words,true);
}
// Patch 737 (InnRegister.h roomDoor): a shut guest room door the traveller cannot open from where they stand: any
// room but the one their slip is for tonight (the host has the last word, lockedTo).
bool lockedRoom(GameController &g,const Zone::ObjectState &door) {
    if(!g.m_player || !house_doors::is(door) || !(door.unused38&house_doors::GuestRoom) ||
       door.active==StaticObjectInactive)return false;
    const auto r=wollay::inns::roomDoor(g.m_world,door,g.m_player->m_entityData.position);
    if(r.inside)return false;
    return !r.bed || !mine(g,*r.bed) || !desk(g).wallet.held.night.book;
}
// The crosshair line over an inn's bed: the guest's own room offers sleep; another room shows its
// number; the keeper's bed nothing.
bool bedPrompt(GameController &g,const Zone::Object &o,std::wstring &text) {
    if(!wollay::inns::bed(o.unused38)) return false;
    const int room=wollay::inns::room(o.unused38);
    if(!room) text=L"";
    else if(mine(g,o) && !o.occupantId) text=controls::prompt("interact",L"Sleep");
    else if(o.occupantId==(g.m_player?g.m_player->m_id:0)) text=L"";
    else text.clear();
    return true;
}
// The token the host wants with the use of the guest's own bed (0 for any other).
int token(GameController &g,const Zone::Object &o) {
    if(mine(g,o) && !desk(g).wallet.held.night.book) {
        g.speakNearby(g.m_player->m_id,L"I should show the keeper my old room slip.",true);return 0;
    }
    return mine(g,o) ? (wollay::inns::RentToken|wollay::inns::room(o.unused38)) : 0;
}
}
