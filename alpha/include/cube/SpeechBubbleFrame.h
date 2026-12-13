#pragma once
#include <algorithm>

namespace cube::speech_frame {
constexpr float width=250.f, height=200.f;
constexpr float tipX=125.f, tipY=170.f;

#define NOVA_WORLD_SPEECH_PAGES 1
// Native speech art gives text seven baselines above the tail and bottom rail.
inline bool placeWord(int &x,int &y,int wordWidth,int limit,bool punctuation,bool noSpace,bool bubble)
{
    if(!noSpace)x+=punctuation?3:(bubble?10:14);
    if(!punctuation && x+wordWidth>limit && (x || !bubble)) {
        x=0;y+=18;
    }
    return !bubble || y<=6*18;
}

#define NOVA_MERCHANT_SPEECH_FRAME 1
struct Origin { float x,y; };

// Keep the native speaker, text reveal, paging and voice. Trading moves its
// anchor into the free space beside the bag, or below the bag on narrow screens.
inline Origin merchantOrigin(float screenWidth,float screenHeight,float bagX,float bagY,float bagWidth,float bagHeight) {
    constexpr float gap=10.f;
    const float centered=bagX+(bagWidth-width)*.5f;
    Origin result;
    if(bagY>=height+58.f) result={centered,bagY-height-50.f};
    else if(bagX>=width+gap*2.f) result={bagX-width-gap,bagY+18.f};
    else result={centered,bagY+bagHeight+gap};
    result.x=std::clamp(result.x,0.f,(std::max)(0.f,screenWidth-width));
    result.y=std::clamp(result.y,0.f,(std::max)(0.f,screenHeight-height));
    return result;
}

inline float readableOrigin(float anchor,float tip,float size,float viewport)
{
    const float spare=(std::max)(0.f,viewport-size);
    const float inset=(std::min)(6.f,spare*.5f);
    return (std::max)(inset,(std::min)(anchor-tip,spare-inset));
}
}
