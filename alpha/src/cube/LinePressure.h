#pragma once
#include "cube/WollayAngling.h"
namespace cube::angling {
// Rod fights only. An overhead net retains the original timed draw.
inline int biteDelay(unsigned fish,unsigned owner,bool bait) {
    return (bait?1350:2350)+int(((fish*2654435761u)^(owner*0x9e3779b1u))%1450u);
}
struct LakeGauge {float fish,bar,radius,progress;};
inline float fishDepth(int kind,int ms,unsigned seed) {
    const float t=ms*.001f;
    const float period=kind==Perch?2.25f:kind==Deep?1.76f:kind==Storm?1.05f:kind==Leviathan?1.23f:1.48f;
    int leg=int(t/period);
    auto point=[&](int i){
        if(i==0)return .32f;
        unsigned v=seed*0x85ebca6bu+unsigned(i)*0x9e3779b9u;
        v^=v>>16;v*=0xc2b2ae35u;v^=v>>14;
        float y=float(v%1000)/999.f;
        if(kind==Deep || kind==Abyss)y*=y;
        if(kind==Storm)y=std::sqrt(y);
        if(kind==Leviathan)y=(i&1)?.64f+.36f*y:.36f*y;
        return .08f+y*.84f;
    };
    float f=std::clamp((t/period-leg)*(kind==Storm?1.9f:1.28f),0.f,1.f);
    float y=point(leg)+(point(leg+1)-point(leg))*f*f*(3.f-2.f*f);
    if(kind==Lantern)y+=.07f*std::sin(t*4.f);
    // Fish that favor one edge still change depth. This gives the player
    // a readable turn and makes parking the band at either stop unreliable.
    const float phase=std::fmod(t,4.1f);
    float turn=std::clamp((1.3f-std::abs(phase-2.75f))/.75f,0.f,1.f);
    turn*=turn*(3.f-2.f*turn);
    y+=(.5f-y)*turn;
    return std::clamp(y,.055f,.945f);
}
inline float band(int kind,bool braided,bool giant){
    return (giant?.118f:kind==Perch?.182f:.147f)+(braided?.023f:0.f);
}
// The existing per-line state stores band center, vertical velocity and remaining catch effort.
// Substeps keep acceleration and bounce independent of packet cadence.
inline bool track(Fight &f,int ms,float dt,int kind,unsigned seed,bool lift,bool braid,bool giant){
    float r=band(kind,braid,giant);
    int ticks=std::clamp(int(std::ceil(dt*120)),1,60);
    float step=dt/ticks;
    for(int i=0;i<ticks && f.stamina>0 && f.stamina<1;++i){
        f.overload=std::clamp(f.overload+(lift?3.6f:-3.15f)*step,-1.25f,1.25f);
        f.strain+=f.overload*step;
        if(f.strain<r){f.strain=r;f.overload*=f.overload<-.42f?-.47f:0.f;}
        if(f.strain>1-r){f.strain=1-r;f.overload=0;}
        int age=std::max(0,ms-int((ticks-i-1)*step*1000));
        float target=fishDepth(kind,age,seed);
        const bool hit=std::abs(target-f.strain)<=r;
        f.stamina=std::clamp(f.stamina+step*(hit?(giant?-.107f:-.148f):age<800?0.f:giant?.139f:.105f),0.f,1.f);
        if(hit)f.line=std::max(1.35f,f.line-step*(giant?3.f:5.f));
    }
    return std::abs(fishDepth(kind,ms,seed)-f.strain)<=r;
}
// Age stays in its low 18 bits (casts time out at 150 s). The upper 13 bits
// carry fish height and band size. Hooked lines never use the cork-height bits.
template<class T> inline void packGauge(T &c,LakeGauge a){
    auto digit=[](float n,int max){return int(std::clamp(n,0.f,1.f)*max+.5f);};
    c.age=(c.age&0x3ffff)|(digit(a.fish,255)<<18)|(digit(a.radius*4,31)<<26);
    c.flags=(c.flags&~(31<<10))|(digit(a.progress,31)<<10);
    c.strain=a.bar;
}
template<class T> inline LakeGauge gauge(const T &c) {
    return {((c.age>>18)&255)/255.f,c.strain,((c.age>>26)&31)/124.f,((c.flags>>10)&31)/31.f};
}
}
