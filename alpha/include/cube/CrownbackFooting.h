#pragma once
#include "cube/World.h"
#include "cube/Sprite.h"
#include "cube/WollayLegendRoute.h"
#include <algorithm>
#include <cmath>

namespace cube::crown_footing {
// addSprites also draws portraits and inventory previews. The game-world
// drawing scope alone can supply terrain to the four sole matrices.
inline thread_local World *ground=nullptr;
struct View {
    World *previous=ground;
    explicit View(World *world) {ground=world;}
    ~View() {ground=previous;}
};
inline void settle(Creature &c,plasma::Matrix<float> &model,Sprite *paw,
                   Fixed originX,Fixed originY,float diagonal) {
    if(!ground || !paw || c.m_entityData.questZone[2]!=(legends::Tag|legends::Castle))return;
    const float step=std::sin(c.m_walkPhase)*diagonal;
    const float stance=1.f-(std::clamp)(step*(std::min)(1.f,c.m_walkAmplitude),0.f,1.f);
    float correction=-100.f;
    for(float along:{.29f,.71f}) {
        const auto sole=model*plasma::Vector<3,float>(paw->sizeX()*.5f,paw->sizeY()*along,0.f);
        const int x=int(Fixed(sole[0])-originX),y=int(Fixed(sole[1])-originY);
        auto *zone=ground->zone(x/256,y/256);
        if(!zone)continue;
        const int start=int(std::floor(sole[2]+.90f));
        for(int h=start;h>=start-3;--h)if(ground->getBlock(x,y,h,zone).isSolid()) {
            correction=(std::max)(correction,h+1.f-sole[2]);break;
        }
    }
    if(correction>-1.45f)
        model(2,3)+=(std::clamp)(correction,-1.1f,.94f)*(correction<0?stance:1.f);
}
}
