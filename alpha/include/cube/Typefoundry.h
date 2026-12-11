#pragma once
#include <algorithm>
#include <cmath>

namespace cube { namespace foundry {
constexpr int sector=-36;
constexpr int warningMs=1350, runMs=1700, fallMs=560, pinnedMs=3600, liftMs=1750;
enum Stage { Waiting, Warning, Running, Falling, Pinned, Lifting };
struct Attempt {
    int first=-1,post=-1,stage=Waiting,age=0,quiet=1100;
    long long bait=0;
    float dx=0.f,dy=0.f;
};
inline int x(int post){return post&1?84:58;}
inline int y(int post){return post&2?11:-11;}
inline float sq(float a){return a*a;}
inline int offer(float bx,float by,float px,float py) {
    int best=-1;float score=60.f;
    for(int p=0;p<4;++p) {
        const float ax=x(p)-bx,ay=y(p)-by,len=std::sqrt(ax*ax+ay*ay);
        if(len<4.2f || len>29.f)continue;
        const float vx=px-bx,vy=py-by,along=(vx*ax+vy*ay)/len;
        const float dist=sq(px-x(p))+sq(py-y(p));
        if(dist>45.f || along<1.f || along>len+1.7f || std::abs(vx*ay-vy*ax)/len>4.f)continue;
        if(dist<score){score=dist;best=p;}
    }
    return best;
}
inline float drop(int stage,int age) {
    const float t=std::clamp(float(age)/fallMs,0.f,1.f);
    if(stage==Falling)return t*t;
    if(stage==Pinned)return 1.f;
    if(stage==Lifting){const float u=std::clamp(float(age)/liftMs,0.f,1.f);return 1.f-u*u*(3.f-2.f*u);}
    return 0.f;
}
inline bool strike(int p,float bx,float by,float radius) {
    return p>=0 && sq(bx-x(p))+sq(by-y(p))<=sq(std::clamp(radius,2.5f,5.f));
}
}}
