#pragma once
#include "cube/Interaction.h"
#include "cube/WollayLands.h"
#include "cube/Zone.h"
#include <string>

namespace cube {
class World; class GameController; class Creature; struct ServerUpdates;
namespace wollay {
enum HomeRole { Deed=1, Deposit, Withdraw, Trophy, Berth };
inline bool isHome(const Zone::ObjectState &o) { return (o.unused38 & 0xffff0000) == 0x484f0000; }
inline int homeRole(const Zone::ObjectState &o) { return o.unused38 & 255; }
inline int homeTier(const Zone::ObjectState &o) { return (o.unused38 >> 8) & 255; }
inline int exhibited(const Zone::ObjectState &o) { return int(o.occupantId & 255); }
inline bool occupiedDisplay(const Zone::ObjectState &o) {return (o.occupantId&0x1ff)!=0;}
constexpr unsigned HomeDeliveryFlag = 32;
inline int homeX(const TownPlan &p) { return p.cx + (p.turn ? -innerExtent(p)+62 : 47); }
inline int homeY(const TownPlan &p) { return p.cy + (p.turn ? 47 : -innerExtent(p)+62); }
constexpr int HearthX=-5, HearthY=5, HearthHeight=2;
inline plasma::Vector<3,unsigned char> cottageEmbers() { return {198,100,48}; }
void installHome(World &,Zone &,const Region::Record &);
void restoreHome(World &,Zone &,ServerUpdates *updates=nullptr);
void operateHome(World &,Zone &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> &);
bool privateDelivery(World &,const Interaction &);
#define NOVA_COTTAGE_DURABLE_PICKUP 1
bool takeHomeDelivery(World &,Zone &,int index);
#ifndef CUBE_SERVER
bool signHomeAction(GameController &,Interaction &);
std::wstring homeLabel(const Zone::ObjectState &);
#endif
} }
