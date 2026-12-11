#pragma once
#include <array>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>
#include <string>

namespace cube {
class Creature; class World; class Zone; class GameController;
struct Interaction; struct BuffPacket; struct ServerUpdates; struct Item;
namespace legacy {
constexpr int FloatingMarker=1<<30;
constexpr float FloatingJournalHeight=.94f;
constexpr unsigned NotebookLimit=100000;
constexpr unsigned NotebookTag=0x4c4a0000u;
inline unsigned notebookReport(std::size_t pages) {
    return NotebookTag|static_cast<unsigned>(pages<NotebookLimit?pages:NotebookLimit);
}
inline int notebookPages(unsigned report) {
    const unsigned pages=report&0x1ffffu;
    return (report&0xfffe0000u)==NotebookTag && pages<=NotebookLimit?static_cast<int>(pages):-1;
}
enum Phase { Regular, Vowed, Wounded, Dead, Retired };
enum Memory { Rescued=1, LastStand=2, Inherited=4, Parted=8, Mentored=16 };
enum Command { Sync=228, Oath, Retire, Carry, Treat, Stand, Visit, Farewell, Yield }; // Yield: patch 715
enum Occupation { Mentor, Innkeeper, Trader };
inline int profession(int formerClass,Occupation job) { return (formerClass&255)|(int(job)<<8); }
inline Occupation occupation(int saved) { return static_cast<Occupation>(saved>>8); }
static_assert(sizeof(int)==4,"Native journal uses x86 32-bit words");
constexpr int OathItem=212, Ribbon=213, Signal=238;
using Seal=std::array<unsigned char,16>;
struct Life {
    Seal owner{};
    char name[16]{};
    int phase=Regular, memories=0, race=0, level=1, x=0, y=0, z=0, ancestor=0, expiryDay=0, expiryTime=0;
    unsigned int partingSignature=0;
};
struct Journal {
    int day=-1, companion=-1, profession=0, notebooks=0;
};
static_assert(sizeof(Journal)==16,"Life-history journal size must stay compatible");
struct Book {
    bool loaded=false;
    std::vector<Journal> journals;
    std::vector<Life> lives;
    std::map<std::pair<int,int>,std::vector<int>> sites;
};
constexpr int LocalVigilReach=384;
const Life *regionalLoss(const Book &,int day,int townX,int townY);
Phase phase(const Creature &);
Phase memorial(const Creature &);
Occupation livelihood(const Creature &);
bool stockCounter(Creature &,int day,Creature *guest=nullptr);
bool travelersBowl(const Item &item);
inline bool witness(int tag) {return tag==0x4c480006;}
int memories(const Creature &);
void stream(World &,Zone &);
void tick(World &,Creature &,int,ServerUpdates &);
void command(World &,Creature &,const Interaction &,ServerUpdates &);
void receive(World &,const BuffPacket &);
constexpr int WorkingCounter=1<<29;
constexpr int SlingCloth=0x4c4341;
bool carriesPatient(World &,Creature &);
bool immobilized(const Creature &);
void lockPosition(World &,Creature &);
#ifndef CUBE_SERVER
// pressed: R this frame. usePressed: the special-item key this frame; the oath token answers it
// and offers its use through *toolOffer while R keeps talking to the keeper.
bool controls(GameController &,Creature *,bool pressed,bool usePressed=false,std::wstring *toolOffer=nullptr);
void handshake(GameController &);
#endif
} }
