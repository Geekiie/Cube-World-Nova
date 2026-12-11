#pragma once
#include "cube/Audio.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace cube::weather_audio {
constexpr int bedCount=4;
inline constexpr const char *names[]={"field-rain-open.wav","field-rain-eaves.wav","field-rain-heavy.wav","field-snow-hush.wav"};
struct Mix {
    Audio *device=nullptr;
    int seed=0,poll=0,coverHeld=0,lastThunder=-1,nextClip=0;
    bool active=false,wantsCover=false,first=true;
    float cover=0.f;
    std::array<int,bedCount> ids{};
    std::array<float,bedCount> gain{},target{};
    // 2.2.222 (polish): the beds are left to the engine's stale-loop fade (about 0.6 s) instead of a
    // hard ambience(...,0) stop, which clicked when the player died or a menu hid the game screen.
    void stop(Audio *) {
        *this={};
    }
    bool start(Audio *current,int worldSeed) {
        if(!current){stop(nullptr);return false;}
        if(active && device==current && seed==worldSeed)return true;
        stop(current);device=current;seed=worldSeed;active=true;return true;
    }
    void prepare() {
        if(device && nextClip<bedCount) {
            ids[nextClip]=device->soundId(names[nextClip]);++nextClip;
        }
    }
    void weather(float amount,float snow,bool roof,int ms) {
        if(first){cover=roof?1.f:0.f;wantsCover=roof;first=false;}
        if(roof!=wantsCover) {
            coverHeld+=std::clamp(ms,0,200);
            if(coverHeld>=600){wantsCover=roof;coverHeld=0;}
        } else coverHeld=0;
        amount=std::clamp(amount,0.f,1.f);snow=std::clamp(snow,0.f,1.f);
        const float level=amount>=.04f?std::pow(amount,.8f):0.f;
        const float wash=std::clamp((amount-.45f)/.55f,0.f,1.f);
        target={.34f*level*(1.f-snow),.30f*level*(1.f-snow),
                .26f*wash*wash*(3.f-2.f*wash)*(1.f-snow),.22f*level*snow};
    }
    void step(int ms,float master) {
        if(!device || !active)return;
        const float fade=1.f-std::exp(-std::clamp(ms,0,250)/900.f);
        cover+=((wantsCover?1.f:0.f)-cover)*fade;
        const float coverMix[]={1.f-cover,cover,1.f-.35f*cover,1.f-.55f*cover};
        for(int i=0;i<bedCount;++i) {
            gain[i]+=(target[i]*coverMix[i]-gain[i])*fade;
            const float heard=gain[i]*std::clamp(master,0.f,1.f);
            if(ids[i])device->ambience(i,ids[i],heard<.0006f?0.f:heard);
        }
    }
};
}
