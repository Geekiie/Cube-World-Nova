#pragma once
#include "cube/VigilRules.h"
#include "cube/VigilAffinity.h"
#include "cube/VigilLand.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include <array>
#include <bitset>
#include <list>
#include <map>
#include <set>
#include <vector>
namespace cube {
class GameController;
namespace vigil {
// The legacy dedicated configuration accepts signed integers, including
// the reserved catalog number. A numeric configuration always stays ordinary.
// Only the setup thread reads this flag, before any listeners start.
inline thread_local bool numericConfiguration=false;
using Point=plasma::Vector<3,Fixed>;
enum Fixture { Flame=128, Coffer, Stone, Wheel, Shard, Trophy, Trail, Trail2, Ritual, Find,
               Beacon, Beacon2, Beacon3, Throne, Throne2, Throne3, Gate=144, Lift=176, Passage=208, Throne4=240, BasinDoor=241, Cache=242, CacheEnd=255 };
constexpr int Request=0x56510000, Receipt=0x56520000;
enum Notice { Sync, Rested, Travelled, Spoken, Read, Locked, Busy, Granted, Empty, Carriage,
              Failed, Opened, Ascend, Dismount, Remember, Sealed, Arrival, Pack, Drank, Reinforced,
              Found, Invoked, Missing, Pouch, Smith, Dry, Sated, Observer, Stores, Used, Handed, Purchased, Prepared, Tempered, Rejected, Changed };
constexpr int Spend=Request+0x8000,Order=Request+0x9000,Forge=Request+0xa000;
constexpr int Drink=Request+0xfffd,Pocket=Request+0xfffc;
constexpr int Andre=FirstNPC+1,Secondary=FirstNPC+2,Tertiary=FirstNPC+3;
constexpr bool pickup(int k){return k==Find||k==Shard||k==Coffer||(k>=Cache&&k<=CacheEnd);}
// Physics and signed interaction addresses never need a stand-in mesh.
// Only named scenery that actually occupies the location gets a model.
constexpr bool scenery(int i,int k) {
    return (k==BasinDoor&&i==2)||(k>=Gate&&k<Gate+Roads&&door(k-Gate))||
        (k==Ritual&&(i==7||i==19||i==27));
}
constexpr bool hearth(int k){return k==Flame||k==Trophy||k==Trail||k==Trail2;}
// Access to an action, light or travel address never implies a mesh.
// Only material goods project a rotating bag model. The two discoveries
// made at bodies use a loot glint and retain their normal inventory card.
constexpr bool represented(int i,int k){return scenery(i,k)||hearth(k)||pickup(k);}
constexpr bool pickupModel(int i,int k){return pickup(k)&&!(k==Find&&(i==16||i==25));}
constexpr int fireId(int i,int k){return i+Count*(k==Trophy?1:k==Trail?2:k==Trail2?3:0);}
Point arrival(int fire);
void openTalk(GameController &,Creature &);
bool drink(GameController &);
bool observing(GameController &);
// Resolve under the world lock. Input events queue a direction in State.
Creature *watchTarget(GameController &,int step=0,int *count=nullptr);
constexpr bool vault(int i){return i==7||i==11||i==28;}

struct Session {
    Passport book;
    Supplies lastSent;
    // Session-only delivery history, never part of a saved passport.
    std::bitset<(sizeof(Supplies)+31)/32> posted{};
    int repeatIn=0;
    bool full=true;
    unsigned offered=0;
    int boost[goods::Total]={},dose=0,healing=0;
    int coating=0,crystal=0,ember=0,prayer=0,undead=0;
    std::string key;
    std::array<unsigned char,16> seal{};
    int retry=0, drinking=0;bool dead=false;
    int spectator=-1;
    long long spectatorTarget=0;
    bool deathDecided=false;
    int blocked=0, transit=0, road=-1, destination=-1;
    bool loaded=false,relocate=false;
    Point from{},to{};
};
struct Flight {
    Point at{};
    plasma::Vector<3,float> velocity{};
    long long owner=0,target=0;
    std::array<unsigned char,16> seal{};
    int kind=0,delay=0,life=0,tint=0;
    unsigned serial=0;
    int nextFrame=0;
    std::set<long long> hit;
};
// A temporary copy for drawing a thrown supply. Only Flight can collide,
// apply damage, change a status or consume a charge.
struct ThrownModel {
    Point at{};
    plasma::Vector<3,float> velocity{};
    int kind=0,life=0,age=0;
    bool drawn=false;
};
struct State {
    std::list<Flight> shots;
    unsigned nextShot=0;
    std::map<unsigned,ThrownModel> airborne;
    std::map<long long,int> silence,dispel;
    int effects[goods::Total]={},sip=0,sipId=0;
    Record record;
    std::map<long long,Session> party;
    std::map<long long,affinity::Ailment> ailments;
    std::map<long long,Point> lures;
    // Encounter-local exclusions survive a socket change, but never a wipe.
    std::map<std::array<unsigned char,16>,int> fallen;
    // The host permits a fight. Each viewer chooses a survivor independently.
    long long watching=0,watchFocus=0;
    int watchingSite=-1,watchStep=0;
    bool writable=false,dirty=false;
    std::uint64_t phases=0;
    int beat=0,grace[Count]={},director[Count]={},scene[Count]={};
    int cooldown=0;
    // Fall projection is sent even to a party member outside the court.
    bool lowerCourt=false,courtApplied=false;
    int courtPoll=0;
    std::map<long long,Point> falling;
    // Client-only projection of the last host receipt. No host decisions read these.
    int checkpoint=0,localScene=0,localSite=-1,age=0;
    std::uint64_t viewPhases=0;
    Passport carried;
    Item beltChoice=goods::stack(goods::Estus),preview;
    bool inventoryDirty=true,personalReady=true;
    unsigned inventoryStamp=0,settled=0;
    // The draft is local to this player. Only a host receipt changes carried.
    int allot=0,allotPendingMs=0;
    long long allotSmith=0;
    plasma::Vector<3,int> allotAddress{-1,-1,-1};
    bool allotFailed=false;
    enum Panel { Closed, TravelList, KeyItems, Allotment } panel=Closed;
    bool fromFire=false;
    int row=0,top=0,details=0,flash=0;
    plasma::Vector<3,int> fireAddress{-1,-1,-1};
    Point seatedAt{};
    struct Hit {float x,y,w,h;int action;};
    std::vector<Hit> buttons;
    unsigned seated=0;
    int offeredFire=0;
    int holding=0,offer=-1,choice=0,offeredAt=-1;
    bool pressing=false;
    std::map<long long,std::pair<int,int>> riders;
    float oldYaw=0,oldPitch=0,oldDistance=0;
    bool camera=false;
    int conversationMs=0;
    bool showingReply=false;
    float ceremonyX=0,ceremonyY=0,ceremonyZ=0;
    float turnYaw=0,turnPitch=0,shiftYaw=0,shiftPitch=0;
    int giant=-1;
    float zoomOffset=0, zoomAnchor=0;
};
inline float weather(const State &v,int i) {
    return i==21?.54f:i==22?.34f:i==6?.27f:
        i==19&&((v.viewPhases>>(2*19))&3u)?.84f:0.f;
}
constexpr std::uint64_t LowerCourtFlag=std::uint64_t(1)<<60;
static_assert(2*Count<=60);
inline bool brokenCourt(const State &v) {
    return v.lowerCourt || (v.record.bosses&bit(3)) ||
        (((v.phases>>6)&3)>=2 && v.director[3]<=1300);
}
inline bool courtFalling(const State &v) {
    return v.scene[3]==2 && v.director[3]>300 && v.director[3]<=1300;
}
inline int courtBase(const State &v,int i) {
    return i==3 && brokenCourt(v)?sites[3].z-36:sites[i].z;
}
inline int phase(std::uint64_t bits,int i){return valid(i)?int((bits>>(2*i))&3):0;}
inline int where(const Point &p) {
    return district(int(p[0])/256,int(p[1])/256);
}
inline Point grave() {
    const int x=sites[0].x()-238,y=sites[0].y()+320;
    return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground(x,y))+.1f};
}
inline Point camp(int i) {
    if(!valid(i))i=0;
    const auto &s=sites[i];const auto pos=campPad(i);
    const int x=s.x()+pos.x+4,y=s.y()+pos.y;
    return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground(x,y))+.1f};
}
inline bool fixture(int t){return marked(t)&&valid(area(t))&&slot(t)>=Flame;}
inline bool speaker(int t){return marked(t)&&valid(area(t))&&slot(t)>=FirstNPC&&slot(t)<=FirstNPC+6;}
bool spectatorCandidate(const State &,const Creature &,int site);
void tick(World &,const std::list<Creature *> &,int,ServerUpdates &,std::set<Zone *> &);
void interact(World &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> &);
int experience(World &,int tag,Creature &);
int discovery(World &,Creature *);

const wchar_t *verb(int tag);
void receive(GameController &,const ServerUpdates::ScarPassage &);
bool input(GameController &,Creature *,Zone::Object *,bool pressed,bool wasDown,bool pick,int elapsed);
void view(GameController &,int elapsed);
const char *music(const World &,const Creature &);
}
}
