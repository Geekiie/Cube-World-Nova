#pragma once
#include <algorithm>
#include <cstdlib>
namespace cube { namespace mine_light {
struct Socket {int x,y;};
// Glass forks, gear posts, cistern floats, root caps, iron braziers and book lamps.
constexpr Socket sockets[][2]={
    {{-17,-5},{-5,-5}}, {{2,-26},{16,-26}}, {{-7,-28},{13,-28}},
    {{5,17},{21,17}}, {{12,-6},{25,-6}}, {{-11,17},{3,17}}
};
constexpr int wick[]={4,3,3,3,3,4};
constexpr int radii[]={16,13,15,13,16,12};
enum Part {Empty,Foot,Stand,Collar,Pane,Cap};
inline Part part(int kind,int dx,int dy,int h) {
    if(h<=0 || h>wick[kind]+1)return Empty;
    if(!dx && !dy) {
        if(h==1)return Foot;
        if(h==wick[kind])return Pane;
        if(h==wick[kind]+1)return kind==0 || kind==4?Empty:Cap;
        return h==wick[kind]-1?Collar:Stand;
    }
    if(std::abs(dx)+std::abs(dy)!=1)return Empty;
    if(kind==0 && !dy && h==(dx<0?2:3))return Pane;
    if(kind==1 && !dy && h==2)return Collar;
    if(kind==2 && !dx && h==1)return Stand;
    if(kind==3 && h==4)return Cap;
    if(kind==4 && h==2)return Collar;
    if(kind==5 && !dy && dx<0 && h==1)return Foot;
    return Empty;
}
inline int lampByte(int kind,int dx,int dy,int h) {
    // Native meshes sample the red light byte of neighboring air voxels.
    const int distance=std::abs(dx)+std::abs(dy)+std::abs(h-wick[kind]);
    return std::max(0,222-9*distance);
}
}}
