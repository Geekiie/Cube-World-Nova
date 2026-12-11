#pragma once
#include "cube/ImpactFracture.h"

namespace cube { namespace sky { namespace fracture {
enum class Room { Outside, Barrow, Stair, UpperGallery, MinersLedge, EastRift, VesperBasin };
inline Room roomAt(const Feature &f,int x,int y,int z) {
    if(!f.fracture)return Room::Outside;
    const int dx=x-f.x,dy=y-f.y,h=z-f.z;
    const int u=dx*sign(f.x),v=dy*sign(f.y);
    if(std::abs(dx)<=3 && dy>=-2 && dy<=2 && h>=1 && h<=3)return Room::Barrow;
    if(std::abs(dx)<=1 && dy==-3 && h>=1 && h<=3)return Room::Barrow;
    const Section c=section(u,v);
    if(!c.open() || h<=c.floor || h>=c.roof)return Room::Outside;
    if(u<23 && std::abs(v)<=2)return Room::Stair;
    if(v<11)return Room::UpperGallery;
    if(v<20)return u<24?Room::MinersLedge:Room::EastRift;
    return Room::VesperBasin;
}
inline const wchar_t *roomName(Room room) {
    switch(room) {
        case Room::Barrow:return L"Fallen Star Barrow";
        case Room::Stair:return L"The Meteor Stair";
        case Room::UpperGallery:return L"The Shard Gallery";
        case Room::MinersLedge:return L"Miners' Ledge";
        case Room::EastRift:return L"The Eastern Rift";
        case Room::VesperBasin:return L"The Vesper Basin";
        default:return L"";
    }
}
struct Lamp {
    int u,v,above,faceU,faceV,radius;
    unsigned char red,green,blue;
};
// Coordinates follow the strike as it turns inward from the surface. Each
// pool is attached to exposed glass on a wall, a rib, or the existing hot seam.
constexpr Lamp lamps[]={
    {12,2,3,12,3,8,153,211,224},
    {29,6,4,31,6,10,103,200,229},
    {20,14,3,21,14,6,183,192,221},
    {19,27,1,19,27,9,250,139,65},
    {29,21,4,32,21,8,183,147,235}
};
inline int lampHeight(const Lamp &lamp) {return section(lamp.u,lamp.v).floor+lamp.above;}
inline int brightness(int u,int v,int height) {
    int value=88;
    for(const auto &lamp:lamps) {
        const int d=std::abs(u-lamp.u)+std::abs(v-lamp.v)+std::abs(height-lampHeight(lamp));
        if(d<lamp.radius)value=std::max(value,221-(128*d)/lamp.radius);
    }
    return value;
}
inline float exposure(int v,plasma::Vector<4,float> &front,
                      plasma::Vector<4,float> &back,plasma::Vector<4,float> &fog) {
    const float deep=std::clamp((v-8)/14.f,0.f,1.f);
    front={.72f+.10f*deep,.80f-.09f*deep,.89f-.09f*deep,1.f};
    back={.33f+.07f*deep,.40f-.08f*deep,.47f-.06f*deep,1.f};
    fog={.081f+.057f*deep,.109f-.026f*deep,.151f-.035f*deep,1.f};
    return .76f;
}
} } }
