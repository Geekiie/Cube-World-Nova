#pragma once
#include <memory>
#include <string>
#include <vector>
namespace cube {
class World; class Creature; class Zone; struct ServerUpdates; struct Interaction;
namespace roads {struct Route;}
namespace country {
constexpr int Receiver=0x43524301,Receipt=0x43524311;
constexpr int TollBeam=0x43524302,HaulStone=0x43524303,CharcoalHearth=0x43524304,Rubbing=0x43524312;
inline bool relic(int tag){return tag>=TollBeam && tag<=CharcoalHearth;}
inline bool fitting(int tag){return tag==Receiver || relic(tag);}
std::wstring oldWords(int tag);
std::wstring author(unsigned salt);
struct Fixture {int index;long long route;float mile;};
void planFittings(World &,Zone &);
void furnish(World &,Zone &);
void use(World &,Zone &,Creature &,int index,bool copy,ServerUpdates &);
constexpr int Tag=0x43570000;
enum Job {Carrier=1,Reader,Guide,RivalLead,RivalSecond,RivalThird};
inline bool rival(int job){return job>=RivalLead && job<=RivalThird;}
enum Watch {AtFirstGate,Outward,AtSecondGate,Homeward,AtRemains};
inline bool traveller(int tag){return (tag&0xffff0000)==Tag;}
inline int job(int tag){return tag&15;}
inline int watch(int tag){return (tag>>4)&7;}
inline bool loaded(int tag){return traveller(tag) && job(tag)==Carrier && (tag&0x100)!=0;}
struct Knot {int x,y,z;float mile;};
struct Road {
    int ax,ay,bx,by,firstSeed,secondSeed,firstSize,secondSize;
    unsigned salt;long long identity;float length;
    std::vector<Knot> knots;
};
using Roads=std::vector<std::shared_ptr<const Road>>;
void retain(Roads &,const roads::Route &,int seed,int baseX,int baseY);
constexpr int CompanyAsk=0x43525701,CompanyAccept=0x43525702,CompanyReply=0x43525703;
enum RaceReply { Greeting, Invitation, Started, AlreadyEntered, Won, TooLate, Unreadable };
void stream(World &,Zone &,ServerUpdates *out=nullptr);
void companyTalk(World &,Creature &,const Interaction &,ServerUpdates &);
void sharedFoe(World &,Creature &attacker,Creature &foe);
std::wstring line(World &,const Creature &,int personalStanding=0);
}
}
