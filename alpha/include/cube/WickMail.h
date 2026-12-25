#pragma once
#include "cube/WickRuntime.h"
#include <cstring>
namespace cube::wick {
// Existing native item packets have room for 32 spirits. The last two slots
// on freshly rolled gifts are empty. Use them only in transit and remove
// the receipt before the item reaches an inventory, tooltip or save.
struct Stamp {
    unsigned begin=0x574b4d31,lo=0,hi=0,end=0x574b4d32;
    // A v1 world can still owe an award from the original host. Only
    // a standalone valley may accept the earlier pair of transit words.
    bool legacy() const {return standalone()&&begin==0x56474d31&&end==0x56474d32;}
    bool valid() const {return (lo||hi)&&((begin==0x574b4d31&&end==0x574b4d32)||legacy());}
};
static_assert(sizeof(Stamp)==sizeof(Spirit)*2);
constexpr int Acknowledge=Request+0xfffe;
inline Stamp ticket(const Item &item) {
    Stamp id;
    if(item.spiritCount<0||item.spiritCount>Item::SpiritCapacity-2)return id;
    std::memcpy(&id,item.spirits+Item::SpiritCapacity-2,sizeof(id));
    return id;
}
inline Interaction confirm(const Stamp &id) {
    Interaction ack;ack.type=InteractionUseObject;ack.homeRevision=Acknowledge;
    ack.position={int(id.lo),int(id.hi),int(id.begin)};return ack;
}
bool deliver(GameController &,Item &);
}
