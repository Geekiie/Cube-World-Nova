#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>

namespace cube::pack_hunt {
// The synced name is at most fifteen bytes. Some Alpha biters and wolves
// carry a rat label. A ratchet, crater mob or a player's name is not one.
enum Rat { Other, Cog, Warren, Crypt, Pit, Labyrinth, Roost, King };
constexpr Rat rat(std::string_view name) {
    if(name=="Cog Rat")return Cog;
    if(name=="Warren Rat")return Warren;
    if(name=="Crypt Rat")return Crypt;
    if(name=="Pit Rat")return Pit;
    if(name=="Labyrinth Rat")return Labyrinth;
    if(name=="Roost Rat")return Roost;
    if(name.substr(0,15)=="Squeakmaw the R")return King;
    return Other;
}
inline Rat rat(const char *name) {
    if(!name)return Other;
    int len=0;
    while(len<15 && name[len])++len;
    return rat(std::string_view(name,len));
}
template<class Appearance> inline void seat(Appearance &a,float width) {
    a.size={width,1.27f*width,1.01f*width};
    a.chestPosition={0.f,-.8f,-.68f};
    a.headPosition={0.f,4.75f,-.12f};
    a.handsPosition={2.55f,3.52f,-4.02f};
    a.feetPosition={3.08f,-4.69f,-3.93f};
    a.tailPosition={0.f,-5.74f,-.42f};
    a.headScale=.714f;a.chestScale=.782f;a.feetScale=.68f;a.handsScale=.636f;
    a.tailScale=.89f;a.tailRotation=a.chestRotation=a.feetRotation=0.f;
}
constexpr float width(Rat r) {
    return r==King?4.5f:r==Labyrinth?1.06f:r==Pit?.97f:r==Warren?.92f:r==Roost?.8f:.88f;
}
constexpr int WindupMs=520, CommitMs=175;
constexpr float CallRadius=26.f;
constexpr unsigned QuietMs=12000u;
constexpr bool ready(unsigned now,unsigned last) {return !last || now-last>=QuietMs;}
constexpr bool audible(float dx,float dy,float dz,float radius) {
    return dz>=-5.f && dz<=5.f && dx*dx+dy*dy+dz*dz<=radius*radius;
}
struct Launch { float dx,dy; int ms; };
inline Launch launch(float dx,float dy,float halfWidths,bool low) {
    const float d=std::sqrt(dx*dx+dy*dy);
    const float run=std::clamp(d-halfWidths*.87f,0.f,11.f);
    const float ratio=d>.001f?run/d:0.f;
    return {dx*ratio,dy*ratio,int((low?175.f:205.f)+(low?22.f:25.f)*run)};
}
inline float along(float t) {
    // Fast off the hind feet, then brake just before landing.
    t=std::clamp(t,0.f,1.f);
    return t*(1.24f-.24f*t);
}
inline float height(float t,bool low) {
    t=std::clamp(t,0.f,1.f);
    return (low?.46f:.92f)*4.f*t*(1.f-t);
}
inline bool reaches(float dx,float dy,float dz,float widths,float heights,bool low) {
    const float nose=widths+(low?.42f:.62f);
    return dx*dx+dy*dy<=nose*nose && std::abs(dz)<=heights+.12f;
}
// A slow server may advance the whole action between two snapshots.
// Resolve all contact in travel order, never at the end of an unchecked jump.
template<class Visit> inline void sweep(float dx,float dy,float dz,Visit visit) {
    const int n=(std::max)(1,int(std::ceil(std::sqrt(dx*dx+dy*dy+dz*dz)/.23f)));
    for(int i=1;i<=n;++i)if(!visit(float(i)/n))break;
}
}
