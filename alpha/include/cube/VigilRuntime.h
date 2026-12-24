#pragma once
#include "cube/VigilRules.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include <array>
#include <list>
#include <map>
#include <set>
namespace cube {
class GameController;
namespace vigil {
// The legacy dedicated configuration accepts signed integers, including
// the reserved catalog number. A numeric configuration always stays ordinary.
// Only the setup thread reads this flag, before any listeners start.
inline thread_local bool numericConfiguration=false;
using Point=plasma::Vector<3,Fixed>;
enum Fixture { Flame=128, Coffer, Stone, Wheel, Shard, Trophy, Trail, Trail2, Ritual, Find,
               Beacon, Beacon2, Beacon3, Throne, Throne2, Throne3, Gate=144, Lift=176, Passage=208, Throne4=240 };
constexpr int Request=0x56510000, Receipt=0x56520000;
enum Notice { Sync, Rested, Travelled, Spoken, Read, Locked, Busy, Granted, Empty, Carriage,
              Failed, Opened, Ascend, Dismount, Remember, Sealed, Arrival, Pack, Drank, Reinforced,
              Found, Invoked, Missing, Pouch, Smith, Dry, Sated };
constexpr int Drink=Request+0xfffd,Pocket=Request+0xfffc;
constexpr int Andre=FirstNPC+1,Secondary=FirstNPC+2,Tertiary=FirstNPC+3;
constexpr bool hearth(int k){return k==Flame||k==Trophy||k==Trail||k==Trail2;}
constexpr int fireId(int i,int k){return i+Count*(k==Trophy?1:k==Trail?2:k==Trail2?3:0);}
Point arrival(int fire);
bool drink(GameController &);
constexpr bool vault(int i){return i==7||i==11||i==28;}

struct Session {
    Passport book;
    std::string key;
    std::array<unsigned char,16> seal{};
    int retry=0, drinking=0;bool dead=false;
    int blocked=0, transit=0, road=-1, destination=-1;
    bool loaded=false;
    Point from{},to{};
};
struct State {
    Record record;
    std::map<long long,Session> party;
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
    unsigned seated=0;
    int offeredFire=0;
    int holding=0,offer=-1,choice=0,offeredAt=-1;
    bool pressing=false;
    std::map<long long,std::pair<int,int>> riders;
    float oldYaw=0,oldPitch=0,oldDistance=0;
    bool camera=false;
    int giant=-1;
    float zoomOffset=0, zoomAnchor=0;
};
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
    const int x=int(p[0])/256,y=int(p[1])/256;
    for(int i=0;i<Count;++i)if(sites[i].x()/256==x&&sites[i].y()/256==y)return i;
    return -1;
}
inline Point camp(int i) {
    const auto &s=sites[valid(i)?i:0];
    return {Fixed(s.x()-8)+.5f,Fixed(s.y()+56)+.5f,Fixed(s.z)+.1f};
}
inline bool fixture(int t){return marked(t)&&valid(area(t))&&slot(t)>=Flame;}
inline bool speaker(int t){return marked(t)&&valid(area(t))&&slot(t)>=FirstNPC&&slot(t)<=Tertiary;}
void tick(World &,const std::list<Creature *> &,int,ServerUpdates &,std::set<Zone *> &);
void interact(World &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> &);
int experience(World &,int tag,Creature &);

const wchar_t *verb(int tag);
void receive(GameController &,const ServerUpdates::ScarPassage &);
bool input(GameController &,Creature *,Zone::Object *,bool pressed,bool wasDown,int elapsed);
void view(GameController &,int elapsed);
const char *music(const World &,const Creature &);
}
}
