#pragma once
#include "cube/WollayWard.h"

namespace cube::wollay {
// Both yards face the original first approach. One stands outside the crossroad,
// the other inside it. Across grows away from the central carriageway.
struct GateYard {
    int station, hand;
    bool garden;
    WardPoint at(int along,int across) const { return {station+along,hand*(9+across)}; }
};
inline GateYard gateYard(const TownPlan &town,bool garden) {
    return {garden ? -town.spacing-14 : -town.spacing+12,garden?1:-1,garden};
}
// The old avenue lamps stand on the kerb every 48 blocks. Bend the
// worn entrance around their posts before straightening toward the tool.
inline int gatePathAlong(const GateYard &lot,int across) {
    const int residual=magnitude(lot.station)%48-12;
    if(magnitude(residual)>2 || across>=3)return 0;
    const int width=across<=0?3:3-across;
    return residual>0?-width:width;
}
constexpr int GateYardSaw=0x47595357, GateYardStore=0x47594752;
inline bool gateYardFixture(int tag) { return tag==GateYardSaw || tag==GateYardStore; }
}
