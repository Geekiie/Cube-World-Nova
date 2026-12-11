#pragma once

namespace cube::keeper_tools {
enum class Mount { Head, Chest, LeftHand, RightHand, Hands };
struct Tool {
    Mount mount;
    const char *filename;
    float side, fore, lift, width, depth, height;
};
// Offsets and extents are fractions of the visible original bone, in its
// own animated coordinate system. Single-volume animals carry dorsal tools.
inline constexpr Tool tools[]={
    {Mount::RightHand,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-mason.cub",0.00f,0.04f,0.33f,1.14f,0.90f,0.79f},
    {Mount::Hands,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-rivet.cub",0.00f,0.08f,0.28f,1.18f,1.03f,0.69f},
    {Mount::Chest,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-sill.cub",0.00f,-0.22f,0.40f,0.79f,0.61f,0.37f},
    {Mount::Chest,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-wax-choir.cub",0.00f,-0.20f,0.43f,0.72f,0.61f,0.57f},
    {Mount::Head,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-clinker.cub",0.00f,-0.25f,0.42f,0.73f,0.55f,0.63f},
    {Mount::Head,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-veils.cub",0.00f,-0.29f,0.36f,0.79f,0.46f,0.53f},
    {Mount::LeftHand,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-lap.cub",0.00f,0.10f,0.40f,1.05f,0.77f,1.13f},
    {Mount::Hands,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-turner.cub",0.00f,-0.02f,0.30f,1.26f,1.20f,0.71f},
    {Mount::Chest,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-inlet.cub",0.24f,-0.11f,0.31f,0.59f,0.73f,0.56f},
    {Mount::Head,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-auger.cub",0.00f,-0.21f,0.43f,0.64f,0.76f,0.49f},
    {Mount::Head,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-antler.cub",0.00f,-0.23f,0.31f,0.92f,0.43f,0.65f},
    {Mount::LeftHand,"zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-lower-court-scribe.cub",0.00f,0.08f,0.48f,0.94f,0.81f,1.73f},
};
static_assert(sizeof(tools)/sizeof(*tools)==12,"Every later work has a fitted tool");
}
