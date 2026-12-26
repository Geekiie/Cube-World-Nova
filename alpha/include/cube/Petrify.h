#pragma once
#include "cube/CreatureIds.h"
#include <algorithm>
#include <memory>

namespace cube {class World;class Creature;struct ServerUpdates;}
namespace cube::petrify {
void impact(World &,Creature &,Creature &,int,int,ServerUpdates &);
// Separate from the ordinary knockdown and frost clocks. A single
// host-owned buff runs through the stone hold and its softer aftermath.
constexpr unsigned char Cast=180,Stone=181;
constexpr int Hold=2800,Slow=4000,Extra=1500;

// A guest sends hits before the individual cast links. A lethal hit can
// therefore be processed before its cast request, and a valid previous
// link can die while the following packet is in flight. Keep only host
// observations for the duration of one chain, independent of stone buffs.
constexpr unsigned LinkMs=600;
template<class Point> struct Trail {
    struct Fall {long long target=0;unsigned when=0;Point eye{};bool valid=false;};
    Fall falls[3]{};
    int next=0,links=0,rank=0;
    unsigned started=0;
    long long seen[3]{};
    Point previous{};

    void killed(long long id,unsigned now,const Point &at) {
        falls[next]={id,now,at,true};
        next=(next+1)%3;
    }
    bool recent(long long id,unsigned now,Point &at) const {
        for(const auto &f:falls)if(f.valid && f.target==id && now-f.when<=LinkMs) {
            at=f.eye;return true;
        }
        return false;
    }
    template<class Range>
    bool advance(long long target,unsigned now,int hop,int level,int &gate,
                 const Point &eye,const Point &at,Range inRange) {
        if(level<0 || level>2 || hop<0 || hop>level)return false;
        if(!hop) {
            if(gate>0 || !inRange(eye,at,20.f))return false;
            gate=3000;started=now;rank=level;links=0;
        } else {
            if(links!=hop || level!=rank || gate<2400 || now-started>LinkMs)return false;
            for(int i=0;i<links;++i)if(seen[i]==target)return false;
            if(!inRange(previous,at,10.f))return false;
        }
        seen[links++]=target;previous=at;
        return true;
    }
};
template<class Point> inline Trail<Point> &path(std::shared_ptr<Trail<Point>> &slot) {
    if(!slot)slot=std::make_shared<Trail<Point>>();
    return *slot;
}
inline int tail(int rank) {return Slow+std::clamp(rank,0,2)*Extra;}
template<class Actor> inline const typename Actor::Buff *status(const Actor &c) {
    if(c.m_entityData.hostilityType!=HostilityEnemy || c.m_entityData.hp<=0.f)return nullptr;
    for(const auto &b:c.m_buffs)if(b.type==Stone && b.timeRemaining>0)return &b;
    return nullptr;
}
template<class Actor> inline int remaining(const Actor &c) {
    const auto *b=status(c);
    return b?(std::max)(0,b->timeRemaining-int(b->strength)):0;
}
template<class Actor> inline int duration(const Actor &c) {
    const auto *b=status(c);
    return b?int(b->visualId):0;
}
template<class Actor> inline float cover(const Actor &c) {
    const int left=remaining(c);
    if(!left)return 0.f;
    const float t=std::clamp((std::min)((duration(c)-left)/210.f,left/280.f),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
template<class Actor> inline float pace(const Actor &c) {
    const auto *b=status(c);
    if(!b)return 1.f;
    if(b->timeRemaining>int(b->strength))return 0.f;
    const float weight=std::clamp(float(b->timeRemaining)/600.f,0.f,1.f);
    return 1.f-(b->visualId?.40f:.15f)*weight;
}
template<class Buff> inline Buff effect(long long source,int rank,bool resistant) {
    Buff b{};
    b.type=Stone;
    b.sourceId=source;
    b.visualId=resistant?0:Hold;
    b.strength=float(resistant?tail(rank)/2:tail(rank));
    b.timeRemaining=b.visualId+int(b.strength);
    return b;
}
// Recasts replace the existing timer. Network snapshots and late joins
// preserve the original duration so they cannot replay the onset.
template<class Actor> inline void replace(Actor &c,const typename Actor::Buff &b) {
    if(c.m_entityData.hostilityType!=HostilityEnemy ||
       (b.visualId && b.visualId!=Hold) || !(b.strength>=Slow/2 && b.strength<=tail(2)) ||
       b.timeRemaining<=0 || b.timeRemaining>b.visualId+int(b.strength))return;
    for(auto &old:c.m_buffs)if(old.type==Stone){old=b;return;}
    c.m_buffs.push_back(b);
}
template<class Actor> inline void stop(Actor &c) {
    auto &e=c.m_entityData;
    e.velocity=e.acceleration=e.retreat={0.f,0.f,0.f};
    e.currentAbility=AbilityNone;
    e.timeSinceAbility=(std::max)(e.timeSinceAbility,1000);
    e.rollTime=0;
    e.charge=0.f;
    e.binaryToggles.dodge=false;
    c.m_art.active=false;
    c.m_foe.staggered=true; // use the normal, short recovery on regaining motion
    c.m_foe.poseGesture=c.m_foe.poseLead=c.m_foe.chargeTime=0;
    c.m_hunt.biting=false;
    c.m_hunt.windup=-1;
    c.m_behaviorTime=0;
    c.m_walkAmplitude=c.m_stepOffset=0.f;
    c.m_drawnPosition=e.position;
    c.m_drawnRotation=e.rotation;
}
}
