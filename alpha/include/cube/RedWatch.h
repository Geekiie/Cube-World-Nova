#pragma once
#include <list>
#include "cube/WollayWard.h"
#include "cube/WollaySky.h"

namespace cube { class World; class Creature; class Zone; struct ServerUpdates;
namespace redwatch {
constexpr int FirstTag=0x52573010, Horn=0x4e6f;
constexpr int NoNight=-1000000000;
inline int role(int tag) {return tag>=FirstTag && tag<FirstTag+3?tag-FirstTag:-1;}
struct Memory {int version=1, night=NoNight, defeated=0, defenses=0;};
struct Watch {
    int first=0,count=0,cx=0,cy=0,x=0,y=0,z=0;
    bool loaded=false,available=true,open=false;
    Memory book;
};
inline bool valid(const Memory &m) {
    return m.version==1 && m.defeated>=0 && m.defeated<=7 && (!(m.defeated&4) || m.defeated==7) &&
        m.defenses>=0 && (m.night!=NoNight || (!m.defeated && !m.defenses));
}
inline bool called(const Watch &watch,int member) {
    if (!watch.open || member<0 || member>2 || (watch.book.defeated&(1<<member))) return false;
    return member!=2 || (watch.book.defeated&3)==3;
}
void furnish(World &,Zone &,const wollay::TownPlan &,int level);
void tick(World &,Zone &,const std::list<Creature *> &,const sky::Sky &,ServerUpdates &);
bool finish(World &,Creature &,ServerUpdates &);
int news(World &,const wollay::TownPlan &);
bool lit(World &,Zone &);
} }
