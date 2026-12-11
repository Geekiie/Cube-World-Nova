#pragma once
#include "cube/WollayWard.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace cube { namespace wollay {

// Survey the country road at the edge of a town's grading area. Each contiguous
// run has a real outside road at one end and an avenue through the wall at the other.
constexpr int TownRoadApron = 24;
constexpr int TownRoadCollar = 104;
inline WardPoint gatePoint(int side, int out, int across)
{
    switch (side) {
    case 0: return {-out, across};
    case 1: return {out, across};
    case 2: return {across, -out};
    default: return {across, out};
    }
}
inline int avenueFor(const TownPlan &town, int across)
{
    // Revision 7 towns have no avenue gates; their gates face their roads (organic::Gate).
    if (organic::active(town)) return 0;
    if (across < -town.spacing / 2) return -town.spacing;
    if (across > town.spacing / 2) return town.spacing;
    return 0;
}
struct EntranceBranch {
    int side, across, width, avenue, outsideHeight;
};
struct TownApproaches {
    std::vector<EntranceBranch> branches;
    // Revision 7: no fans toward Alpha's old street lines. Only the gates that a
    // real cart road or Crown lane leaves through keep their level cart apron;
    // the road itself carries on from the apron with its own graded verge.
    bool exitsOnly = false;
    std::vector<std::pair<int,int>> exits; // (side, avenue)
    void exitAt(const TownPlan &town, WardPoint gate)
    {
        exitsOnly = true;
        const int au = magnitude(gate.u), av = magnitude(gate.v);
        const int side = au>=av ? (gate.u<0 ? 0:1) : (gate.v<0 ? 2:3);
        const int avenue = avenueFor(town, au>=av ? gate.v : gate.u);
        for (const auto &e : exits) if (e.first==side && e.second==avenue) return;
        exits.push_back({side,avenue});
    }

    template<class Road, class Height>
    void survey(const TownPlan &town, Road road, Height height)
    {
        const int rim = town.extent + TownRoadCollar;
        for (int side = 0; side < 4; ++side) {
            int first = -rim;
            while (first <= rim) {
                auto touches = [&](int lateral) {
                    const auto p = gatePoint(side, rim, lateral);
                    return road(wardX(town,p), wardY(town,p));
                };
                if (!touches(first)) { ++first; continue; }
                int last = first;
                while (last < rim && touches(last+1)) ++last;
                int across = (first+last)/2;
                const auto p = gatePoint(side, rim, across);
                branches.push_back({side,across,(last-first+1)/2+2,avenueFor(town,across),
                    height(wardX(town,p),wardY(town,p))});
                first = last+1;
            }
        }
    }

    // Returns the road surface, or -1 outside the approaches. The first part is a
    // common, level apron wide enough for a cart. Branches share this before
    // fanning naturally towards the observed entrances on the edge of the survey.
    int floor(const TownPlan &town, WardPoint p, int base) const
    {
        if (exitsOnly && organic::active(town)) {
            // Revision 7: every gate has a road (organic::planGates), and its level cart apron
            // runs 24 blocks out from the frame's edge along that gate's own bearing.
            const auto &gates = organic::net(town).gates;
            const auto &edge = organic::outline(town);
            for (size_t gi = 0; gi < gates.size(); ++gi) {
                const auto &g = gates[gi];
                const auto foot = organic::gateFrame(town,g,0,0);
                const float du = float(p.u-foot.u), dv = float(p.v-foot.v);
                const float along = du*g.du+dv*g.dv, across = std::fabs(dv*g.du-du*g.dv);
                // 2.2.39: the apron leaves the gate as wide as the street that runs out through
                // it and narrows to the cart road's 4.5 over its 24 blocks, so a city's broad
                // main street no longer pinches into a cart track at the gate foot.
                const float street = gi < edge.gates.size() && edge.gates[gi].valid ? float(edge.gates[gi].half)+.5f : 4.5f;
                const float t = std::clamp(along/float(TownRoadApron),0.f,1.f);
                const float half = (std::max)(4.5f, street+(4.5f-street)*t);
                if (along >= -1.f && along <= float(TownRoadApron) && across <= half)
                    return base + terraceAt(town,foot.u,foot.v);
            }
            return -1;
        }
        const int au = magnitude(p.u), av = magnitude(p.v);
        const int out = largest(au,av), along = out-town.extent;
        if (along < -1 || along > TownRoadCollar) return -1;
        const int side = au>=av ? (p.u<0 ? 0:1) : (p.v<0 ? 2:3);
        const int lateral = au>=av ? p.v : p.u;
        const int avenue = avenueFor(town,lateral);
        const auto gate = gatePoint(side,town.extent,avenue);
        if (exitsOnly) {
            if (along > TownRoadApron || magnitude(lateral-avenue) > 4) return -1;
            for (const auto &e : exits)
                if (e.first==side && e.second==avenue) return base + terraceAt(town,gate.u,gate.v);
            return -1;
        }
        if (along <= TownRoadApron && magnitude(lateral-avenue) <= 4)
            return base + terraceAt(town,gate.u,gate.v);
        if (along <= TownRoadApron) return -1;
        const float t = float(along-TownRoadApron)/(TownRoadCollar-TownRoadApron);
        int best = -1;
        float nearest = 1e9f;
        for (const auto &b : branches) {
            if (side != b.side) continue;
            const float center = b.avenue+(b.across-b.avenue)*t;
            // A lane crossing a column obliquely needs the same physical width as
            // an axial lane. Include the swept width between consecutive rows.
            const float sweep = float(magnitude(b.across-b.avenue))/(TownRoadCollar-TownRoadApron);
            const float width = (4.f*(1.f-t)+b.width*t)*(1.f+(1.f-t)*sweep);
            const float d = std::abs(lateral-center);
            if (d > width || d >= nearest) continue;
            nearest = d;
            const auto foot = gatePoint(side,town.extent,b.avenue);
            int start = base+terraceAt(town,foot.u,foot.v);
            best = (std::max)(1, int(std::floor(start+(b.outsideHeight-start)*t+.5f)));
        }
        return best;
    }
};

} }
