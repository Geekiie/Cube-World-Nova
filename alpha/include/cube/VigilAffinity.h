#pragma once
#include <array>
#include <set>

namespace cube {
class World;
class Creature;
class Zone;
struct Item;
struct ServerUpdates;
struct HitPacket;
namespace vigil::affinity {
enum class Type : unsigned char {
    Standard, Strike, Slash, Thrust, Magic, Fire, Lightning, Dark,
    Bleed, Poison, Toxic, Frost, Sleep, Curse, Count
};
// Elemental share is in [0,1]. A neutral target needs 100 buildup.
// Status is independent of damage, so a knife and a cloud can use the same call.
struct Channel {
    Type element=Type::Standard, status=Type::Standard;
    float share=0.f, buildup=0.f, scale=1.f;
};
struct Exposure {
    long long source=0;
    float amount=0.f;
    int hold=0, active=0, next=0;
};
struct Ailment {
    std::array<Exposure,int(Type::Count)-int(Type::Bleed)> effects{};
};
// Item/consumable integration, owned by the campaign inventory.
Channel attuned(World &,Creature &,const Item &);
float received(World &,Creature &,Type);
bool allowHealing(World &,Creature &);
// Authoritative combat. Use Type::Count to cleanse every ailment.
Type native(const Creature &);
bool cast(World &,Creature &source,Creature &target,Channel,float raw,ServerUpdates &,std::set<Zone *> &);
void afflicted(World &,Creature &,Type,float);
void cleanse(World &,Creature &,Type);
// Called only by authoritative hit resolution. A rejected or blocked
// contact must not advance a buildup meter.
Channel outgoing(World &,Creature &,Creature *,float &);
void landed(World &,Creature &,Creature *,Channel);
void incoming(World &,Creature &,Creature &,float &);
bool acceptsVenom(const Creature &,const Creature *);
void update(World &,int,ServerUpdates &,std::set<Zone *> &);
}
}
