// Included next to the hall's existing outdoor messenger. The crow follows
// the dated letter even after a zone unload, sleep, or a cold authority return.
// Shared dimensions for the hall display and the two ends of the delivery.
// The stand has 26 occupied layers at .08 per cell. The tray's floor
// ends at layer six (.05 per cell), below the brass rim at its back.
namespace roost {
    constexpr float standWidth=1.52f, rail=26.f*.08f, shelf=1.55f, offset=.51f;
    constexpr float trayWidth=1.10f, paper=shelf+6.f*.05f+.01f;
}
class DispatchFlight final:public Behavior {
public:
    DispatchFlight(Point hall,bool turned,Dispatch letter):home(hall),turned(turned),paper(letter) {}
    Behavior *clone() override{return new DispatchFlight(home,turned,paper);}
    static int phase(long long age) {
        if(age<RavenWait || age>=RavenEnd)return RavenGone;
        if(age<RavenLaunch)return RavenWaiting;
        if(age<RavenLand)return RavenFlying;
        return age<RavenLeave?RavenPerched:RavenDeparting;
    }
    Point paperStand() const {
        return home+Point(turned?(4.f+roost::offset):1.f,turned?1.f:(4.f+roost::offset),roost::paper);
    }
    Point paperPosition(long long age,const Point &bird) const {
        if(age<RavenLand)return bird;
        const Point tray=paperStand();
        if(age>=RavenLand+18000)return tray;
        // About two seconds between cease of wing travel and the page coming to rest in its slot.
        float f=float(age-RavenLand)/18000.f;f=f*f*(3.f-2.f*f);
        const Point talon=bird+Point(turned?.14f:.16f,turned?.16f:.14f,-.8f);
        return talon+Point(float(tray[0]-talon[0])*f,float(tray[1]-talon[1])*f,float(tray[2]-talon[2])*f);
    }
    Point location(long long age) const {
        // Offsets are relative to the messenger's outside post (hall i=11,j=1).
        // The approach starts south of the mine, banks around its southern
        // apron, then settles on the rail next to the hall's east door.
        struct Knot {int time;float u,v,z;};
        static const Knot route[]={
            {RavenLaunch,19,4,2.43f},{120000,23,1,6},{161000,18,-8,11},{210000,5,-11,9},
            {249000,1,-2,5.1f},{RavenLand,1,4,roost::rail},{RavenLeave,1,4,roost::rail},
            {2710000,9,-2,10},{2770000,35,-26,16},{RavenEnd,72,-51,23}};
        int k=0;while(k<8 && age>route[k+1].time)++k;
        const auto &a=route[k],&b=route[k+1];
        float t=std::clamp(float(age-a.time)/float(b.time-a.time),0.f,1.f);
        float u=a.u+(b.u-a.u)*t,v=a.v+(b.v-a.v)*t,z=a.z+(b.z-a.z)*t;
        return home+Point(turned?v:u,turned?u:v,z);
    }
    bool Update(Creature *bird,World *w,int elapsed,ServerUpdates *out) override {
        if(w->m_client)return true;
        auto &e=bird->m_entityData;const auto age=dispatchAge(paper,w->m_day,w->m_time);
        const bool down=age>=RavenLand && age<RavenLeave;
        const int old=e.questZone[2];
        e.questZone[2]=phase(age);
        const auto p=location(age);
        const auto direction=plasma::Vector<3,float>(location(age+300)-p);
        e.position=p;e.origin=paperPosition(age,p);e.acceleration={0,0,0};e.velocity={0,0,0};
        if (airborneDispatch(e.questZone[2])) {
            if (previousAge >= 0 && age >= previousAge && elapsed > 0)
                e.velocity = plasma::Vector<3,float>(p - location(previousAge)) * (1000.f / elapsed);
            if (direction.squaredLength() > .00001f)
                e.rotation[2]=std::atan2(-direction[0],direction[1])*57.2957795f;
        } else e.rotation[2]=turned?74.f:16.f;
        previousAge = age;
        if(old==RavenFlying && down && out) {
            // 2.2.9: the guild raven caws as it lands (it had a songbird chirp).
            ServerUpdates::SoundPacket rustle;rustle.position=e.position;rustle.sound=0x5263; /* ecology::CrowVoice (WollayEcology.h) */
            rustle.volume=.24f;rustle.pitch=.88f;out->sounds.push_back(rustle);
        }
        return true;
    }
private:
    Point home;bool turned;Dispatch paper;
    long long previousAge = -1;
};
static void tendDispatch(World &w,const Creature &messenger,const Point &home,bool turned,
                         int elapsed,int &untilRead,Dispatch &letter) {
    const auto &q=messenger.m_entityData.questZone;
    // No scan over regional halls or world actors. A loaded messenger checks
    // one SQLite row only while a player can reach this particular street.
    bool witness=false;
    for(const auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(p && p->m_entityData.hp>0 && withinReach(p->m_entityData.position,home,85.f)){witness=true;break;}
    }
    if(!witness)return;
    untilRead-=elapsed;if(untilRead<=0) {
        untilRead=5500;
        if(!dispatchFor(w,q[0],q[1],letter))return;
    }
    const auto age=dispatchAge(letter,w.m_day,w.m_time);
    if(!letter.page || age<RavenWait || age>=RavenEnd)return;
    const auto id=residentId(q[0],q[1],RavenRole);
    if(w.creatureByID(id))return;
    auto *bird=new Creature(id);bird->reset();
    Spawn outfit;outfit.race=RaceCrow;fillAppearance(outfit.race,outfit.appearance,nullptr);
    auto &e=bird->m_entityData;e.race=RaceCrow;e.appearance=outfit.appearance;
    e.level=1;e.classType=ClassNone;e.hostilityType=HostilityFriendlyNpc;
    e.questZone={q[0],q[1],DispatchFlight::phase(age)};
    auto *flight=new DispatchFlight(home,turned,letter);
    e.position=flight->location(age);e.origin=flight->paperPosition(age,e.position);
    e.spawnSlot={int(home[0])/256,int(home[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(e.name,"Hall Raven",_TRUNCATE);e.hp=bird->maxHP();
    bird->m_despawnDistance=96;bird->m_behavior=flight;w.m_creatures[id]=bird;
}
