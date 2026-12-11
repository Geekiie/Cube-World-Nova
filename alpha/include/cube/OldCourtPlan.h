#pragma once
#include "cube/WollayOldVoices.h"
#include <algorithm>
#include <cstdlib>

namespace cube { namespace voices {
// Measurements use the original approach, inscription and offering as their datum.
// Every streamed zone derives the same complete plan before clipping its own cells.
struct OldCourtPlan {
    unsigned key;
    int bank, shoulder, course, offset;
};
inline OldCourtPlan oldCourtPlan(const CrownPlan &p,int culture)
{
    const unsigned key=wollay::landHash(p.key^0x5255494eu,culture,73);
    return {key,(key&1)?1:-1,19+int((key>>1)%6),2+int((key>>5)%4),int((key>>9)%15)-7};
}
inline int courtSideDistance(const OldCourtPlan &p,int x,int y)
{
    // A stepped bend on the selected flank opens into a wider pocket toward the back.
    const int bend=std::min(4,std::abs(y-p.offset)/5);
    return x*p.bank-(p.shoulder+bend);
}
inline int courtExcavation(const OldCourtPlan &p,int k,int x,int y)
{
    if(k==Dwarven || std::abs(x)<=21 || y<=-19 || y>=21)return 0;
    const int side=courtSideDistance(p,x,y);
    if(side<=0)return 0;
    // Intersect two one-block gradients to make the ledge enter and leave gently,
    // including where it meets the existing southern entrance and northern path.
    const int rim=std::min({30-std::abs(x),std::abs(x)-21,y+19,21-y});
    return std::max(0,std::min({2,side,rim}));
}
inline int loweredMeridianRib(const OldCourtPlan &p,int k,int x,int y)
{
    const int end=y*(p.offset<0?-1:1);
    return k==Celestial && x*p.bank==21 && end>=4 && end<=4+p.course?1:0;
}
inline Stone weatheredCourtStone(const OldCourtPlan &p,int k,int x,int y,int z,Stone original)
{
    if(original==Empty)return Empty;
    const int side=x*p.bank;
    if(k==Engine && side>=13 && side<=20 && std::abs(y-11)<=2 && z>=8) {
        // The rail above one outer winding drum has lost one or two top courses.
        if(z>=9-(p.course==5) && side>=p.shoulder-5 && side<=p.shoulder-1)return Empty;
    } else if(k==Giants && side>=18 && side<=20 && z>=21) {
        const int end=std::abs(y-p.offset);
        if(end<=p.course && z>=21+int(end>p.course/2))return Empty;
    } else if(k==Dwarven && side>=22 && side<=24 && std::abs(y-p.offset)<=p.course && z<=4) {
        // A walk-in work bay in one old stone bench. Preserve its back and end brackets.
        return Empty;
    }
    return original;
}
inline bool courtInlay(const OldCourtPlan &p,int k,int x,int y)
{
    const int side=x*p.bank;
    switch(k) {
    case Engine: return (side>=14 && side<=25 && y==p.offset) ||
                        (side==25 && y>=p.offset-p.course && y<=p.offset);
    case Giants: return side>=22 && side<=26 && y>=p.offset-6 && y<=p.offset+6 &&
                        (y-p.offset+7)%3==0 && side-22<=3-std::abs(y-p.offset)/3;
    case Celestial: {
        // A partial meridian arc on the outer broken side, flush with the original pavement.
        int dx=side-12,dy=y-p.offset,radial=dx*dx+dy*dy;
        return side>=15 && radial>=138 && radial<=166;
    }
    case Dwarven: return side>=18 && side<=25 && (y==p.offset-p.course || y==p.offset+p.course);
    default: return false;
    }
}
} }
