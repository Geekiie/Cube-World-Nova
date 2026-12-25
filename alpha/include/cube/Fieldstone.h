#pragma once

namespace cube {
namespace fieldstone {

// Each rock uses a common voxel grid. Broad strata carry the mass, with an
// off-centre ridge and a seam of lighter exposed rock along one broken face.
// Extents are full widths in units of the stone's nominal diameter.
struct Piece {
    float x,y,z,w,d,h,shade;
};
struct Shape {
    const Piece *pieces;
    int count;
    float red,green,blue;
};
inline Shape boulder(unsigned variant)
{
    static constexpr Piece shale[] = {
        { .02f, .03f,-.36f,.58f,.47f,.19f,.70f},
        {-.06f, .01f,-.20f,.83f,.68f,.20f,.86f},
        {-.07f,-.07f, .01f,.84f,.74f,.29f,.97f},
        { .19f, .06f, .14f,.57f,.72f,.41f,1.03f},
        {-.15f,-.04f, .26f,.64f,.53f,.25f,1.09f},
        { .05f,-.01f, .41f,.51f,.39f,.16f,1.20f},
        {-.24f,-.44f,-.06f,.38f,.07f,.08f,1.48f},
        { .06f,-.45f, .01f,.24f,.07f,.08f,1.41f}};
    static constexpr Piece flint[] = {
        { .08f, .00f,-.35f,.54f,.52f,.23f,.68f},
        { .01f, .07f,-.17f,.82f,.64f,.22f,.79f},
        { .14f,-.08f,-.05f,.75f,.65f,.34f,.92f},
        {-.20f, .12f, .07f,.50f,.71f,.48f,1.02f},
        {-.28f,-.17f, .19f,.45f,.42f,.33f,1.17f},
        {-.06f,-.06f, .32f,.52f,.51f,.28f,1.08f},
        { .21f, .12f, .21f,.28f,.42f,.23f,1.25f},
        {-.14f,-.34f, .29f,.28f,.15f,.09f,1.53f}};
    static constexpr Piece ironstone[] = {
        {-.03f, .03f,-.31f,.65f,.51f,.23f,.72f},
        { .05f,-.05f,-.15f,.90f,.65f,.23f,.91f},
        {-.12f, .06f, .02f,.82f,.82f,.24f,.98f},
        { .24f,-.14f, .09f,.42f,.65f,.25f,.80f},
        { .02f, .04f, .21f,.69f,.57f,.23f,1.08f},
        { .12f, .00f, .37f,.46f,.37f,.17f,1.22f},
        {-.49f, .12f, .10f,.13f,.45f,.15f,1.34f},
        {-.34f, .08f, .19f,.24f,.41f,.11f,1.43f}};
    switch(variant%3u) {
    case 0: return {shale,8,.46f,.43f,.40f};
    case 1: return {flint,8,.39f,.38f,.39f};
    default: return {ironstone,8,.53f,.41f,.31f};
    }
}

// The titan's closed hand, with four stone knuckles at the lower end,
// thumb across the face and exposed bands at the wrist.
inline Shape fist()
{
    static constexpr Piece hand[] = {
        { .00f, .04f,.79f,.55f,.52f,.42f,.82f},
        { .00f, .03f,.72f,.67f,.59f,.09f,1.24f},
        { .00f, .01f,.46f,.95f,.67f,.45f,.94f},
        {-.24f,-.27f,.49f,.43f,.26f,.23f,1.12f},
        { .04f,-.35f,.40f,.38f,.19f,.18f,1.21f},
        {-.36f,-.02f,.19f,.23f,.71f,.31f,1.02f},
        {-.12f,-.02f,.17f,.23f,.75f,.35f,1.18f},
        { .12f,-.02f,.19f,.23f,.72f,.32f,1.06f},
        { .36f, .02f,.22f,.23f,.61f,.27f,.98f}};
    return {hand,9,.52f,.45f,.34f};
}

// Height runs from the embedded foot to the broken point. The two small
// daughter outcrops separate at the edges of the foot as it rises.
inline Shape crag()
{
    static constexpr Piece faces[] = {
        { .00f, .03f,.08f,.91f,.79f,.35f,.68f},
        {-.05f, .02f,.30f,.76f,.64f,.26f,.79f},
        {-.09f, .07f,.49f,.59f,.54f,.22f,.92f},
        {-.09f, .03f,.62f,.48f,.43f,.15f,1.02f},
        {-.13f, .02f,.76f,.36f,.32f,.20f,1.08f},
        {-.19f,-.03f,.91f,.18f,.19f,.18f,1.25f},
        {-.30f,-.22f,.43f,.21f,.20f,.41f,.74f},
        { .20f,-.24f,.36f,.24f,.24f,.37f,.89f},
        {-.02f,-.31f,.39f,.29f,.10f,.04f,1.41f},
        { .15f,-.33f,.43f,.15f,.10f,.05f,1.31f},
        {-.51f, .11f,.15f,.38f,.44f,.38f,.81f},
        {-.60f, .12f,.37f,.20f,.25f,.16f,1.01f},
        { .48f, .17f,.09f,.36f,.48f,.35f,.76f},
        { .56f, .23f,.30f,.23f,.24f,.20f,1.17f}};
    return {faces,14,.51f,.45f,.37f};
}

} // namespace fieldstone
} // namespace cube
