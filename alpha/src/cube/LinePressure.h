#pragma once
#include <algorithm>
namespace cube::angling {
// Anglers gain ground by pulsing the reel and steering against the fish.
// The very same tension sent to the HUD drives exhaustion and breakage.
template<class Fight> inline void windLine(Fight &f,float seconds,float distance,float counter,float surge,
                                           bool pull,bool feed,bool giant) {
    const float resistance=std::clamp(surge,0.f,1.35f);
    const float stretch=std::clamp(distance-f.line,0.f,4.f);
    if(pull) {
        f.strain+=seconds*((giant?.53f:.46f)+resistance*.82f+.13f*stretch-.23f*counter);
        float turn=std::clamp(1.04f-.66f*resistance+.16f*counter,.18f,1.15f);
        if(f.strain>=1.f)turn*=.12f;
        f.line=std::max(1.35f,f.line-seconds*turn*(giant?3.f:4.6f));
    } else {
        f.strain-=seconds*(feed?1.6f:1.f-.36f*resistance);
        f.line=std::min(44.f,f.line+seconds*(feed?6.f:resistance*1.6f));
    }
    f.strain=std::clamp(f.strain,0.f,1.30f);
    f.overload=f.strain>=1.f?f.overload+seconds:std::max(0.f,f.overload-2.f*seconds);
    if(f.strain>=.25f && f.strain<.93f)
        f.stamina=std::max(0.f,f.stamina-seconds*(giant?.09f:.20f)*(.64f+.56f*counter)*(pull?1.f:.30f));
    else if(f.strain<.12f && !pull)f.stamina=std::min(1.f,f.stamina+seconds*.038f);
}
inline int biteDelay(unsigned fish,unsigned owner,bool bait) {
    return (bait?1350:2350)+int(((fish*2654435761u)^(owner*0x9e3779b1u))%1450u);
}
}
