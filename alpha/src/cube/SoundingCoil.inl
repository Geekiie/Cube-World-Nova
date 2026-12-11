// The actor's replicated center follows the water. The rendered crest can break
// the surface while the mouth and the advancing body remain in the sea.
bool swimCoil(World &world,Pos &position,const Pos &goal,float travel) {
    if(!openWater(world,nullptr,int(position[0]),int(position[1])))return false;
    if(position[2]>Fixed(0))
        position[2]=Fixed(-2.f);  // Also recovers cohorts created with Alpha's shark-height origin.
    Vec delta(goal-position);
    const float distance=std::sqrt(delta.squaredLength());
    if(distance<.001f)return true;
    const Pos start=position;
    const float span=(std::min)(travel,distance);
    const int count=(std::max)(1,int(std::ceil(span/.65f)));
    for(int i=1;i<=count;++i) {
        Pos next=start+Pos(delta*(span*i/(distance*count)));
        if(!openWater(world,nullptr,int(next[0]),int(next[1])) ||
           world.getBlock(next[0],next[1],next[2],nullptr).blockType()!=BlockWater)return false;
        position=next;
    }
    return true;
}
#include "CoilWaterline.inl"
void turnCoil(float &yaw,float heading,float limit) {
    const float d=std::remainder(heading-yaw,360.f);
    yaw+=(std::max)(-limit,(std::min)(limit,d));
}
void coilFoam(ServerUpdates &out,const Pos &head,float dx,float dy,float width,int count) {
    ServerUpdates::ParticlePacket wake{};
    wake.position=head;wake.position[2]=Fixed(1);wake.acceleration={dx,dy,0.f};
    wake.type=ParticleCoilWake;wake.count=1;wake.size=1.f;out.particles.push_back(wake);
    for(float side:{-1.f,1.f}) {
        ServerUpdates::ParticlePacket foam{};
        foam.position=head;
        foam.position[0]+=Fixed(dy*width*side);
        foam.position[1]-=Fixed(dx*width*side);
        foam.position[2]=Fixed(1.24f);
        foam.acceleration={dy*side*.8f,-dx*side*.8f,1.9f};foam.type=ParticleGlow;
        foam.count=count;foam.size=.13f;foam.spread=.45f;foam.color={.61f,.83f,.86f,.78f};
        out.particles.push_back(foam);
    }
}
void observeCoil(World &w,const Creature &body,const Creature *boat,const char *event) {
    static const wchar_t *source=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!source || !*source)return;
    static std::ofstream log(std::filesystem::path(std::wstring(source)+L".sounding-coil.tsv"),std::ios::app);
    if(!log)return;
    if(log.tellp()==0)log<<"world_ms\tseed\tserpent\tevent\tx\ty\tz\ttraveler\thp\n";
    const auto &p=body.m_entityData.position;
    log.precision(12);
    log<<w.getClock()<<'\t'<<w.getSeed()<<'\t'<<body.m_id<<'\t'<<event<<'\t'<<(p[0].raw/65536.)<<'\t'
       <<(p[1].raw/65536.)<<'\t'<<(p[2].raw/65536.)<<'\t'<<(boat?boat->m_id:0)<<'\t'<<(boat?boat->m_entityData.hp:0.f)<<std::endl;
}
class CoilDefense {
    enum Phase {Cruising,Warning,Striking,Diving};
    Phase phase=Cruising;
    float elapsed=0,rest=0,dx=0,dy=1,reach=0,heading=0;
    Pos start{};
    std::set<long long> touched;
    static bool atSea(const Creature &p) {
        const auto &e=p.m_entityData;
        return e.hostilityType==HostilityPlayer && e.hp>0 && e.position[2]<Fixed(4.3f) && e.position[2]>Fixed(-1.5f);
    }
    bool begin(World &w,Creature &coil,ServerUpdates &out) {
        auto &e=coil.m_entityData;
        Creature *nearest=nullptr;float best=13.f*13.f;
        for(const auto id:w.m_fieldTravelers) {
            Creature *p=w.creatureByID(id);
            if(!p || !atSea(*p) || p->m_entityData.currentAbility!=AbilitySailBoat)continue;
            const Vec away(p->m_entityData.position-e.position);
            const float range=away[0]*away[0]+away[1]*away[1];
            if(range<best) {nearest=p;best=range;}
        }
        if(!nearest)return false;
        start=e.position;const auto &boat=nearest->m_entityData.position;
        const float dist=std::sqrt(best);
        if(dist>.01f){dx=float(boat[0]-start[0])/dist;dy=float(boat[1]-start[1])/dist;}
        else {const float a=e.rotation[2]*.0174532925f;dx=-std::sin(a);dy=std::cos(a);}
        reach=(std::min)(16.f,dist+3.2f);
        for(int i=0;i<=int(std::ceil(reach));++i)
            if(!openWater(w,nullptr,int(start[0]+Fixed(dx*i)),int(start[1]+Fixed(dy*i))))return false;
        heading=std::atan2(-dx,dy)*57.2957795f;phase=Warning;elapsed=0;touched.clear();
        ServerUpdates::SoundPacket wash{};wash.position=Vec(start);wash.sound=CoilBowwash;wash.pitch=1.f;wash.volume=.65f;
        out.sounds.push_back(wash);observeCoil(w,coil,nearest,"bowwash");coilFoam(out,start,dx,dy,2.65f,5);
        return true;
    }
    void strike(World &w,Creature &coil,ServerUpdates &out,const Pos &previous) {
        const auto &end=coil.m_entityData.position;
        for(const auto id:w.m_fieldTravelers) {
            Creature *p=w.creatureByID(id);
            if(!p || !atSea(*p) || p->m_entityData.binaryToggles.dodge || touched.count(p->m_id))continue;
            const auto &pos=p->m_entityData.position;
            if(!sounding::swept(float(pos[0]-previous[0]),float(pos[1]-previous[1]),float(pos[2]),float(end[0]-previous[0]),float(end[1]-previous[1])))continue;
            touched.insert(p->m_id);
            HitPacket hit{};hit.attackerId=coil.m_id;hit.targetId=p->m_id;hit.position=pos;
            const float blow=(std::max)(3.f,coil.attackPower()*1.15f-p->armor()*.14f);
            hit.damage=(std::min)(p->maxHP()*.18f,blow);hit.stunTime=175;hit.direction={dx*5.5f,dy*5.5f,2.8f};
            std::set<Zone*> changed;const float before=p->m_entityData.hp;w.applyHit(hit,&out,&changed);
            if(p->m_entityData.hp<before)observeCoil(w,coil,p,"struck");
            for(Zone *zone:changed)zone->m_modified=true;
        }
    }
public:
    bool update(World &w,Creature &coil,ServerUpdates &out,const Pos &route,float dt) {
        auto &e=coil.m_entityData;
        if(phase==Cruising) {
            if(e.position[2]>Fixed(0)) swimCoil(w,e.position,route,.6f);
            rest=(std::max)(0.f,rest-dt);
            if(rest>0 || e.position[2]<Fixed(-3.3f) || !begin(w,coil,out))return false;
        }
        const float prev=elapsed;elapsed+=dt;
        turnCoil(e.rotation[2],heading,135.f*dt);
        if(phase==Warning) {
            Pos rise=start;rise[2]=Fixed(-.56f);
            swimCoil(w,e.position,rise,2.2f*dt);
            if(int(prev/.7f)!=int(elapsed/.7f))coilFoam(out,e.position,dx,dy,1.8f+elapsed*.35f,4);
            if(elapsed>=sounding::WarningSeconds){phase=Striking;elapsed=0;start=e.position;observeCoil(w,coil,nullptr,"surge");}
        } else if(phase==Striking) {
            const Pos previous=e.position;
            const float forward=reach*sounding::ease(elapsed/sounding::StrokeSeconds);
            Pos target=start;target[0]+=Fixed(dx*forward);target[1]+=Fixed(dy*forward);target[2]=Fixed(-.55f);
            const bool clear=swimCoil(w,e.position,target,28.f*dt);
            strike(w,coil,out,previous);coilFoam(out,e.position,dx,dy,2.4f,6);
            if(!clear || elapsed>=sounding::StrokeSeconds) {
                ServerUpdates::SoundPacket splash{};splash.position=Vec(e.position);splash.sound=SoundWatersplash;
                splash.pitch=.64f;splash.volume=.57f;out.sounds.push_back(splash);
                phase=Diving;elapsed=0;start=e.position;observeCoil(w,coil,nullptr,"dive");
            }
        } else {
            Pos dive=start;const float t=sounding::ease(elapsed/sounding::DiveSeconds);
            dive[0]+=Fixed(dx*4.f*t);dive[1]+=Fixed(dy*4.f*t);dive[2]=Fixed(-.55f-5.1f*t);
            swimCoil(w,e.position,dive,6.f*dt);
            if(elapsed>=sounding::DiveSeconds){phase=Cruising;rest=sounding::RestSeconds;elapsed=0;}
        }
        return true;
    }
};
