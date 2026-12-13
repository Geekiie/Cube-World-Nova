#pragma once

namespace cube::wollay {
// Rune Grove story 2, node 4. The authority replicates this tag, the floor
// anchor and sprite slot. Picking uses the same 57 x 9 x 48 model as drawing.
constexpr int runePortalNode = 0x51540204;
constexpr bool groveScenery(int tag) {
    return tag==runePortalNode-3 || tag==runePortalNode-1 || tag==runePortalNode || tag==runePortalNode+3;
}
// The old y=1, z=5 put the rider's eyes inside the front wall of the trunk.
constexpr float groveSaddleForward=2.75f, groveSaddleHeight=9.75f;
// Arrivals prefer the druids' (-y) side, in front of the arch. Landing on the
// far face put the way back to Kendu straight through the open field, which
// crossed the threshold again and returned the traveler to the far grove.
constexpr int groveArrivalPads[][2]={{0,-5},{-3,-3},{3,-3},{0,-10},{-8,-6},{8,-6},
    {-6,-4},{6,-4},{0,4},{2,4},{-2,4},{-7,1},{7,1},{-9,7},{9,7}};
inline bool groveLandingOccupied(float dx,float dy,float feet,float center,float width,float height,bool rider) {
    if (feet+2.5f<center-height*.5f || feet>center+height*.5f+1.f) return false;
    const float clearance=rider?width*.74f+3.f:width*.5f+1.f;
    return dx*dx+dy*dy<clearance*clearance;
}
// The tagged portal uses one synchronized appearance bit for its open field.
constexpr unsigned short runePortalLit = 1u<<14;
constexpr float runePortalVoxel = 0.20f;
// Native 57 x 9 x 48 carving, its seven floor stones and both casting paths.
constexpr int groveRayPacket=0x6755;
inline bool groveCaster(int tag) { return tag==runePortalNode+1 || tag==runePortalNode+2; }
inline bool groveStep(double dx,double height) {
    return dx>=-3.45 && dx<=3.45 && height>=-.4 && height<=6.5;
}
struct GroveStone { int x,z; };
constexpr GroveStone easternGlyphs[]={{29,6},{35,7},{40,11},{43,16},{44,22},{44,28},{41,34},{36,38},{30,40}};
constexpr GroveStone westernGlyphs[]={{29,6},{23,7},{17,10},{13,15},{11,21},{11,27},{12,32},{15,36},{24,40}};
constexpr float runePortalVisibilityRadius = 10.5f;
constexpr float portalWidth = 57*runePortalVoxel, portalDepth = 9*runePortalVoxel, portalHeight = 48*runePortalVoxel;
}
