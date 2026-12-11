#pragma once
#include "cube/Fixed.h"
#include "cube/WollaySky.h"

namespace cube { namespace sky {
using StarPoint=plasma::Vector<3,Fixed>;
inline constexpr float shardColors[][3]={{1.f,.46f,.20f},{.43f,.82f,1.f},{.90f,.80f,.46f}};
inline int untilImpact(const Sky &s,int worldTime,int impact)
{
    return (impact-showerMinute(s))*60000-worldTime%60000;
}
inline StarPoint fragmentPath(const StarPoint &ground,int part,int left,int tail)
{
    const float t=(std::max)(left,0)/180000.f+tail*.017f;
    return ground+StarPoint((part==Glass?-42.f:38.f)*t,(-18.f+part*15.f)*t,68.f*t);
}
inline float coolingLight(int left)
{
    return left>0?0.f:(std::max)(0.f,1.f+left/600000.f);
}
inline bool nearFallVault(const StarPoint &p,const Feature &site)
{
    return std::abs(int(p[0])-site.x)<=128 && std::abs(int(p[1])-site.y)<=128 &&
           std::abs(int(p[2])-site.z)<=128;
}
struct FallWitness {
    unsigned long long lastSight=0;
    bool watching=false;
    void see(unsigned long long now){lastSight=now;watching=true;}
    bool impact(int left,unsigned long long now) {
        if(left>0)return false;
        const bool heard=watching && left>=-60000 && now>=lastSight && now-lastSight<=3000;
        watching=false;
        return heard;
    }
};
bool fragmentSeat(World &,Zone &,int part,StarPoint &);
bool craterGlow(World &,Zone &,int x,int y,int &surface);
}}
