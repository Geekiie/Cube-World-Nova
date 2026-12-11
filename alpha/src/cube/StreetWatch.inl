#include "cube/WollayResidents.h"
#include "cube/WollayCrown.h"
#include "cube/WollayPilgrims.h"
#include "cube/HouseholdOrders.h"
#include "cube/WalkPathBehavior.h"
#include "cube/RaceIds.h"
#include <array>
namespace cube::street_watch {
using Pos=plasma::Vector<3,Fixed>;
enum Role { Outside, Civilian, Defender };
inline bool civicFamily(int tag) {
    const int family=tag&0xffff0000;
    return family==wollay::CrownTravelerTag || family==wollay::CrossworkTag || family==0x57440000 ||
           family==wollay::orders::FamilyTag || family==wollay::orders::FieldhandTag ||
           wollay::portResident(tag);
}
inline int classify(int profession) {return profession>=ClassWarrior && profession<=ClassRunekeeper ? Defender : Civilian;}
inline int duty(const Spawn &s,const Region::Record *seat) {
    const bool residentRace=(s.race<=RaceUndeadFemale && s.race!=RaceBullterrier) || s.race==RaceOldMan ||
        s.race==RaceSylphMale || s.race==RaceSylphFemale || (s.race>=RaceVulpinMale && s.race<=RacePlumekinFemale);
    if(s.hostilityType!=HostilityFriendlyNpc || !residentRace || s.missionResident)return Outside;
    const bool town=seat && seat->kind==Region::Record::SceneryCity &&
        std::abs(int(s.position[0])-int(seat->center[0]))<seat->radius &&
        std::abs(int(s.position[1])-int(seat->center[1]))<seat->radius &&
        std::abs(int(s.position[2])-int(seat->height))<18;
    return town || civicFamily(s.questZone[2]) ? classify(s.classType) : Outside;
}
inline bool due(unsigned now,unsigned end){return !end || int(now-end)>=0;}
inline float distance(const Pos &a,const Pos &b){return plasma::Vector<3,float>(a-b).squaredLength();}
// Share actual live enemy IDs across nearby residents. No pointers survive a despawn.
inline Creature *visible(World &w,Creature &c,float radius,bool *direct=nullptr) {
    const unsigned now=unsigned(w.m_clock);
    if(direct)*direct=false;
    if(due(now,w.m_streetThreatRefresh)) {
        w.m_streetThreatRefresh=now+550;w.m_streetEnemies.clear();
        for(auto alarm=w.m_streetAlarms.begin();alarm!=w.m_streetAlarms.end();)
            alarm=due(now,alarm->second.second)?w.m_streetAlarms.erase(alarm):std::next(alarm);
        for(const auto &entry:w.m_creatures) {
            auto *mob=entry.second;
            if(!mob || mob->m_entityData.hp<=0 || mob->m_entityData.hostilityType!=HostilityEnemy ||
               (mob->isPeaceful() && !mob->m_opponentId && mob->m_aggro.empty()))continue;
            const auto &p=mob->m_entityData.position;
            w.m_streetEnemies[{int(p[0])/32,int(p[1])/32}].push_back(entry.first);
        }
    }
    Creature *found=nullptr;float closest=radius*radius;
    const auto &at=c.m_entityData.position;const int bx=int(at[0])/32,by=int(at[1])/32;
    for(int x=bx-1;x<=bx+1;++x)for(int y=by-1;y<=by+1;++y) {
        auto group=w.m_streetEnemies.find({x,y});if(group==w.m_streetEnemies.end())continue;
        for(auto id:group->second) {
            auto *mob=w.creatureByID(id);if(!mob || mob->m_entityData.hp<=0)continue;
            const auto &to=mob->m_entityData.position;const float d=distance(at,to);
            if(std::abs(float(to[2]-at[2]))>7 || d>=closest || !w.areEnemies(&c,mob))continue;
            if(!w.inRange(c.sightPosition(),mob->sightPosition(),true,radius+2))continue;
            closest=d;found=mob;
        }
    }
    if(found) {
        if(direct)*direct=true;
        return found;
    }
    // A neighbour's warning carries round a corner or through a doorway. Only a
    // resident who saw the hostile raises it, so it never spreads beyond the street.
    const float heard=(radius+14.f)*(radius+14.f);
    for(int x=bx-1;x<=bx+1;++x)for(int y=by-1;y<=by+1;++y) {
        auto alarm=w.m_streetAlarms.find({x,y});
        if(alarm==w.m_streetAlarms.end() || due(now,alarm->second.second))continue;
        auto *mob=w.creatureByID(alarm->second.first);
        if(!mob || mob->m_entityData.hp<=0 || !w.areEnemies(&c,mob))continue;
        const auto &to=mob->m_entityData.position;
        if(std::abs(float(to[2]-at[2]))>9 || distance(at,to)>heard)continue;
        return mob;
    }
    return nullptr;
}
inline bool ground(World &w,Pos &p) {
    const int x=int(p[0]),y=int(p[1]),z=int(p[2]);
    if(!w.zone(x/256,y/256))return false;
    for(int h=z;h>=z-4;--h)if(w.getBlock(x,y,h,nullptr).isSolid() &&
        w.getBlock(x,y,h+1,nullptr).blockType()==BlockAir && w.getBlock(x,y,h+2,nullptr).blockType()==BlockAir) {
        p[2]=Fixed(h+1);return true;
    }
    return false;
}
// Sample a connected patch of walkable ground. A distant doorstep beyond a solid
// wall, or the roof immediately above a worker, must never win by distance alone.
inline Pos refuge(World &w,Creature &c,const Pos &enemy) {
    const Pos start=c.m_entityData.position;
    Pos footing=start;
    if(!ground(w,footing))return start;
    constexpr int radius=8, width=2*radius+1;
    struct Step { int x,y,z; };
    std::array<Step,width*width> queue{};
    bool reached[width][width]{};
    const int sx=int(start[0]),sy=int(start[1]);
    queue[0]={sx,sy,int(footing[2])};reached[radius][radius]=true;
    int count=1;
    const float initial=distance(footing,enemy);
    const auto &home=c.m_schedule.empty()?c.m_entityData.origin:c.m_schedule.front().position;
    const auto body=c.m_entityData.appearance.size;
    const float half=(std::max)(.35f,body[2]*.5f);
    struct Candidate { Pos p; float score=-1.f; };
    // Keep alternatives in each quadrant, so cover beside the enemy can compete
    // with an open field farther away. Only these four points need sight rays.
    std::array<Candidate,4> choices{};
    constexpr int steps[][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(int index=0;index<count;++index) {
        const auto node=queue[index];
        for(const auto &step:steps) {
            const int x=node.x+step[0],y=node.y+step[1],dx=x-sx,dy=y-sy;
            if(std::abs(dx)+std::abs(dy)>radius || reached[dx+radius][dy+radius])continue;
            auto *zone=w.zone(x/256,y/256);
            if(!zone)continue;
            for(int z=node.z+1;z>=node.z-1;--z) {
                if(!w.getBlock(x,y,z-1,zone).isSolid() ||
                   w.getBlock(x,y,z,zone).blockType()!=BlockAir ||
                   w.getBlock(x,y,z+1,zone).blockType()!=BlockAir)continue;
                const Pos p{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)};
                auto center=p;center[2]+=Fixed(half+.02f);
                if(w.isBlocked(center,body,true))continue;
                reached[dx+radius][dy+radius]=true;
                queue[count++]={x,y,z};
                const float away=distance(p,enemy);
                // A lateral exit behind a counter can be safer without gaining ground.
                if(away+1.f<initial)break;
                const float homeBias=(std::max)(0.f,80.f-distance(p,home));
                const float score=away+homeBias;
                auto &choice=choices[(dx>=0?1:0)+(dy>=0?2:0)];
                if(score>choice.score)choice={p,score};
                break;
            }
        }
    }
    Pos best=start;float value=initial;
    auto eyes=enemy;eyes[2]+=Fixed(1);
    for(const auto &choice:choices) {
        if(choice.score<0)continue;
        auto eyesAtCover=choice.p;eyesAtCover[2]+=Fixed(half*1.5f);
        const float score=choice.score+(w.inRange(eyes,eyesAtCover,true,64.f)?0.f:420.f);
        if(score>value){value=score;best=choice.p;}
    }
    return best;
}
inline void walk(Creature &c,World &w,const Pos &p,int ms) {
    int next=0,wait=0;WalkPathBehavior::advance(&c,&w,ms,&p,1,next,wait,1.3f);
}
inline bool respond(World &w,Creature &c,int ms,ServerUpdates &out) {
    if(!c.m_streetDuty || c.m_entityData.hp<=0)return false;
    const unsigned now=unsigned(w.m_clock);
    Creature *danger=c.m_streetThreat?w.creatureByID(c.m_streetThreat):nullptr;
    if(danger && (danger->m_entityData.hp<=0 || distance(c.m_streetStation,danger->m_entityData.position)>48*48 ||
       !w.areEnemies(&c,danger)))danger=nullptr;
    if(due(now,c.m_streetLook)) {
        c.m_streetLook=now+560+(unsigned(c.m_id)&255u);
        bool sighted=false;
        auto *seen=visible(w,c,c.m_streetDuty==Defender?28.f:20.f,&sighted);
        if(seen && sighted) {
            // Warn this street cell; neighbours who cannot see it yet still react.
            const auto &at=c.m_entityData.position;
            w.m_streetAlarms[{int(at[0])/32,int(at[1])/32}]={seen->m_id,now+6000};
        }
        if(seen && (!c.m_streetActive || distance(c.m_streetStation,seen->m_entityData.position)<48*48)) {
            if(!c.m_streetActive){
                c.m_shopServiceMs=0;
                c.m_streetStation=c.m_entityData.position;c.m_streetActive=true;c.clearPath();
                if(c.m_streetDuty==Defender && due(now,w.m_streetCallAt)) {
                    ServerUpdates::SoundPacket alarm;alarm.position=c.m_entityData.position;alarm.sound=SoundShieldSwing;
                    alarm.volume=.55f;alarm.pitch=.88f;out.sounds.push_back(alarm);w.m_streetCallAt=now+6500;
                }
            }
            if(c.m_streetThreat!=seen->m_id || due(now,c.m_streetCoverAt)) {
                if(c.m_streetDuty==Civilian) {
                    const Pos next=refuge(w,c,seen->m_entityData.position);
                    if(c.m_streetThreat!=seen->m_id || distance(next,c.m_streetCover)>1.f)c.clearPath();
                    c.m_streetCover=next;
                }
                c.m_streetCoverAt=now+4200;
            }
            danger=seen;c.m_streetThreat=seen->m_id;c.m_streetCalm=now+3300;
        }
    }
    if(!c.m_streetActive)return false;
    auto &e=c.m_entityData;
    if(danger && !due(now,c.m_streetCalm)) {
        if(e.currentAbility==AbilitySleep || e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
        if(c.m_streetDuty==Defender) {
            if(c.m_aggro.find(danger->m_id)==c.m_aggro.end()){
                c.m_aggro[danger->m_id]=1.f;w.onAttack(danger,&c,&out);
            }
            return c.m_streetCombat.Update(&c,&w,ms,&out);
        }
        e.binaryToggles.fastMovement=true;
        if(distance(e.position,c.m_streetCover)>3.f)walk(c,w,c.m_streetCover,ms);
        else {c.clearPath();e.acceleration={0,0,0};}
        return true;
    }
    if(c.m_streetThreat) {
        c.m_aggro.erase(c.m_streetThreat);if(c.m_opponentId==c.m_streetThreat)c.m_opponentId=0;
        c.m_streetThreat=0;c.clearPath();e.binaryToggles.fastMovement=false;c.m_streetReturnUntil=now+11000;
    }
    if(distance(e.position,c.m_streetStation)>3.f && !due(now,c.m_streetReturnUntil)) {
        walk(c,w,c.m_streetStation,ms);return true;
    }
    c.m_streetActive=false;c.clearPath();return false;
}
}
