#pragma once
#include "cube/AttackMotion.h"
#include <set>

namespace cube::attack_motion {
// Local movement uses the world's regular collision steps. Only the owner
// applies the technique, as for all other skill-tree attacks.
struct ChargeTravel {
    const Creature *owner=nullptr;
    int elapsed=0;
    float x=0,y=0,power=0;
    plasma::Vector<3,Fixed> last;
    std::set<long long> struck;
};
inline ChargeTravel &chargeTravel(){static ChargeTravel travel;return travel;}
inline void advanceCharge(Creature &c,int ms,plasma::Vector<3,float> &step) {
    auto &run=chargeTravel();
    if(run.owner!=&c)return;
    const auto *book=skill_tree::bookOf(c);
    if(!book || book->poseAnimation!=skill_tree::tid(skill_tree::TkCharge) ||
       c.m_entityData.hp<=0 || c.m_entityData.stunTime>0) {run.owner=nullptr;return;}
    const int next=run.elapsed+ms;
    const float advance=14.f*(chargeFraction(next)-chargeFraction(run.elapsed));
    run.elapsed=next;
    if(advance>0){step[0]=run.x*advance;step[1]=run.y*advance;}
}
}
