#pragma once
#include "cube/WollayEcology.h"
#include <cmath>

namespace cube::ecology {
constexpr int MawWindupMs = 1500; // three half-second ecology updates
// 2.2.39: MawRears is the wind-up of a revealed maw's one big special (its ground mark is drawn by
// tell::strike); the client poses the slam itself once MawSpecialMs have passed.
enum MawCue { MawRest, MawStirs, MawOpens, MawBraces, MawStrikes, MawRears, MawGrabs, MawChomps };
constexpr int MawSpecialMs = 1800;
// A quiet disguise breathes very slowly, and holds its breath for a while after any stir or cue
// (a traveler has just come near). Client only (MawDraw.inl); the phase is the actor's own.
inline float mawBreath(unsigned clock,long long id,unsigned cueAge) {
    if(cueAge<7600u)return 0.f;
    const float phase=float(unsigned(id)%997u)*.0063f;
    const float t=float(clock%600000u)*.001f;
    const float slow=std::sin(t*1.3368f+phase); // one breath in about 4.7 s
    return slow>0.f?slow*slow:-.35f*slow*slow;   // a fuller swell than settle
}
inline MawCue mawCue(int tag) { return MawCue((unsigned(tag)>>11)&7); }
// World time is synchronized in both clients. At the normal clock rate one
// hundred in-world milliseconds take ten real milliseconds. Long resting
// actors clear the cue entirely so a wrapped timestamp cannot replay it.
inline unsigned mawStamp(int day,int time) {
    return unsigned((static_cast<unsigned long long>(unsigned(day))*86400000ull+unsigned(time))/100u)&65535u;
}
inline unsigned mawAge(int day,int time,unsigned high,unsigned low) {
    return ((mawStamp(day,time)-((high<<8)|low))&65535u)*10u;
}
constexpr float foldedMaw[8][3]={{4.f,3.6f,2.58f},{3.f,1.35f,3.1f},{3.05f,2.67f,3.94f},
                                  {2.65f,1.8f,2.54f},{5.f,3.83f,4.5f},{2.f,1.36f,1.52f},
                                  // 2.2.39: the deep floors' heaped coffer and stair-head arch.
                                  {2.9f,2.f,2.2f},{3.8f,1.7f,3.9f}};

// Coordinates are in blocks along and across the direction fixed at wind-up.
// The same shapes place the warnings and decide which travelers a strike can reach.
inline bool inMawSweep(Role form,float along,float across) {
    const float side=std::abs(across);
    switch(form) {
    case CampJaw: return along>=0 && along<=5.8f && std::abs(side-(.6f+along*.46f))<=.8f;
    case DoorJaw: return along>=1.f && along<=3.9f && side<=3.4f;
    case TreeJaw: return along>=0 && along<=6.8f && std::abs(across-1.3f*std::sin(along*.8f))<=1.1f;
    case PeddlerJaw: return along>=0 && along<=8.2f && side<=.95f;
    case HouseJaw: {
        const float radius2=along*along+across*across;
        return radius2>=4.f && radius2<=27.04f;
    }
    case HoardJaw: return along>=0 && along<=4.4f && side<=1.9f-along*.26f;
    case VaultJaw: return along>=0 && along<=5.2f && side<=2.5f-along*.28f;
    case StairJaw: return along>=1.f && along<=4.6f && side<=3.8f;
    default: return false;
    }
}
// 2.2.39: each form's one big special (MimicTells.inl workMaw, through tell::strike: a ground mark,
// the flash and the blow). Shape is a tell::Shape; at the quarry or round the maw itself.
struct MawSpecial {
    int shape; bool atQuarry; float size, extra, damage; int staggerMs, status, statusMs, linger, lingerMs;
    float r, g, b; float reach; bool pull;
};
inline const MawSpecial &mawSpecial(Role form) {
    // Circle 1, Ring 2, Arc 3, Line 4 (tell::Shape); status 1 slow (tell::StatusSlow); linger: tell::PropKind.
    static const MawSpecial table[MawForms]={
        {1,true, 3.2f,0.f,  1.7f, 900,0,0,    0,0,     .62f,.50f,.34f, 7.f,false}, // canvas: the pitch falls on you
        {4,false,7.f, 1.4f, 1.9f, 900,0,0,    0,0,     .58f,.57f,.52f, 6.f,false}, // lintel: its stones come down ahead
        {2,false,5.5f,2.2f, 1.5f, 600,1,1600, 0,0,     .40f,.47f,.25f, 5.f,false}, // pollard: the roots heave round it
        {1,true, 2.4f,0.f,  1.8f, 800,0,0,    0,0,     .78f,.60f,.30f, 9.f,false}, // toll collector: its weight drops
        {1,true, 2.6f,0.f,  1.6f, 700,0,0,    16,2600, .82f,.40f,.18f, 7.f,false}, // croft: its hearth spills
        {3,false,5.f, .75f, 1.7f, 700,0,0,    0,0,     .80f,.62f,.26f, 5.f,false}, // coffer: the lid slams
        {2,false,6.f, 1.8f, 1.9f, 800,1,1200, 23,3200, .86f,.68f,.26f, 6.f,false}, // hoard: the heap spills out
        {4,false,9.f, 1.6f, 1.4f, 500,0,0,    0,0,     .30f,.28f,.34f, 9.f,true},  // stair: it draws a breath in
    };
    return table[mawIndex(form)];
}
} // namespace cube::ecology
