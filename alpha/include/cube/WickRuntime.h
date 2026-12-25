#pragma once
#include "cube/WickRules.h"
#include "cube/WickLand.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include <array>
#include <list>
#include <map>
#include <set>
namespace cube {
class GameController;
namespace wick {
using Point=plasma::Vector<3,Fixed>;
enum Fixture { Flame=128, Coffer, Wheel=131, Gate=144, Lift=176 };
constexpr int Request=0x57510000, Receipt=0x57520000;
enum Notice { Sync, Rested, Travelled, Spoken, Locked=5, Busy, Granted, Empty, Carriage,
              Failed, Opened, Ascend, Dismount, Remember, Sealed, Arrival };
struct Session {
    Passport book;
    std::string key;
    std::array<unsigned char,16> seal{};
    int retry=0;
    int blocked=0, transit=0, road=-1, destination=-1;
    bool loaded=false,legacy=false;
    Point from{},to{};
};
struct State {
    Record record;
    std::map<long long,Session> party;
    bool writable=false,dirty=false,legacy=false;
    unsigned phases=0;
    int beat=0,grace[Count]={},director[Count]={},scene[Count]={};
    int cooldown=0;
    // Client-only projection of the last host receipt. No host decisions read these.
    int checkpoint=0,localScene=0,localSite=-1,age=0;
    unsigned viewPhases=0;
    unsigned lastStory=0,lastBosses=0;
    int lastSpeaker=-1;
    int holding=0,offer=-1,choice=0,offeredAt=-1;
    bool pressing=false;
    std::map<long long,std::pair<int,int>> riders;
    float oldYaw=0,oldPitch=0,oldDistance=0;
    bool camera=false;
    int giant=-1;
    float zoomOffset=0, zoomAnchor=0;
};
inline int phase(unsigned bits,int i){return valid(i)?int((bits>>(2*i))&3):0;}
inline int where(const Point &p) {return district(int(p[0])/256,int(p[1])/256);}
inline bool inside(const World &world,const Point &p){return active(world)&&valid(where(p));}
inline Point camp(int i) {
    const auto &s=sites[valid(i)?i:0];
    return {Fixed(s.x()-8)+.5f,Fixed(s.y()+56)+.5f,Fixed(s.z)+.1f};
}
inline bool fixture(int t){
    const int k=slot(t);
    return marked(t)&&valid(area(t))&&(k==Flame||k==Coffer||k==Wheel||
        (k>=Gate&&k<Gate+Roads)||k==Lift+6||k==Lift+7);
}
inline bool speaker(int t){return marked(t)&&valid(area(t))&&slot(t)==FirstNPC;}
void tick(World &,const std::list<Creature *> &,int,ServerUpdates &,std::set<Zone *> &);
void interact(World &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> &);
int experience(World &,int tag,Creature &);
const wchar_t *relicName(const Item &);
const wchar_t *verb(int tag);
void receive(GameController &,const ServerUpdates::ScarPassage &);
bool input(GameController &,Creature *,Zone::Object *,bool pressed,bool wasDown,int elapsed);
void view(GameController &,int elapsed);
const char *music(const World &,const Creature &);
}
}
