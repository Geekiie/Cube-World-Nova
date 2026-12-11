// A window gives a traveler a view through the wall. A walking camera must
// still fit over its sill, under its lintel and between both sides.
inline bool overhead(World &w,const Point &p) {
    const int x=int(p[0]),y=int(p[1]),z=int(p[2]);
    auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);
    if(!zone)return false;
    for(int h=1;h<=12;++h)
        if(w.getBlock(x,y,z+h,zone).blockType()==BlockBuilding)return true;
    return false;
}
inline float windowClearance(World &w,const Point &from,const Direction &back,float distance,int floor) {
    if(distance<=.5f || std::abs(back[2])>.92f)return distance;
    int lastX=int(from[0]),lastY=int(from[1]);
    for(float d=.35f;d<=distance+.34f;d+=.35f) {
        const Point at=from+Point(back*(std::min)(d,distance));
        const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
        if(x==lastX && y==lastY)continue;
        const int dx=x-lastX,dy=y-lastY;
        lastX=x;lastY=y;
        auto built=[&](int a,int b,int h) {
            if(a<0 || b<0 || a>=BlocksPerWorld || b>=BlocksPerWorld)return false;
            auto *zone=w.zone(a/BlocksPerZone,b/BlocksPerZone);
            return zone && w.getBlock(a,b,h,zone).blockType()==BlockBuilding;
        };
        // An open doorway still reaches the walking floor. The two shoulders
        // of a wall distinguish a narrow window from a low table inside.
        if(!built(x,y,floor+1) && !built(x,y,floor+2))continue;
        bool lintel=false;
        for(int h=z+1;h<=z+5 && !lintel;++h)lintel=built(x,y,h);
        if(!lintel)continue;
        auto jamb=[&](int ax,int ay) {
            for(int sign:{-1,1}) {
                bool solid=false;
                for(int i=1;i<=4 && !solid;++i)solid=built(x+sign*ax*i,y+sign*ay*i,z);
                if(!solid)return false;
            }
            return true;
        };
        if((dx && jamb(0,1)) || (dy && jamb(1,0)))return (std::max)(0.f,d-.84f);
    }
    return distance;
}

struct CounterBodies {
    const World *world=nullptr;
    long long vendor=0;
    unsigned sampled=0;
    std::vector<long long> actors;
};
inline const std::vector<long long>& atCounter(World &w,long long vendor,const Point &body) {
    static thread_local CounterBodies last;
    const unsigned now=unsigned(w.m_clock);
    if(last.world!=&w || last.vendor!=vendor || now-last.sampled>=350) {
        last.world=&w;last.vendor=vendor;last.sampled=now;last.actors.clear();
        for(const auto &entry:w.m_creatures) {
            const auto *c=entry.second;
            if(c && c->m_entityData.hp>0 && Direction(c->m_entityData.position-body).squaredLength()<24.f*24.f)
                last.actors.push_back(entry.first);
        }
    }
    return last.actors;
}
inline float counterClearance(World &w,const std::vector<long long> &bodies,const Boom &boom,const Direction &back) {
    const Point lens=boom.focus+Point(back*boom.distance);
    float quality=(std::min)(boom.distance,7.f)*.23f;
    for(long long id:bodies) {
        const auto *c=w.creatureByID(id);
        if(!c)continue;
        const auto &e=c->m_entityData;
        const float tall=(std::max)(.55f,e.appearance.size[2]);
        const float broad=(std::max)(.36f,(std::max)(e.appearance.size[0],e.appearance.size[1])*.52f);
        Direction delta(e.position-lens);
        delta[2]+=tall*.54f;
        float depth=0;
        for(int i=0;i<3;++i)depth-=delta[i]*back[i];
        if(depth< -broad || depth>=5.f+broad)continue;
        const Direction off=delta+back*depth;
        const float side=std::sqrt(off[0]*off[0]+off[1]*off[1]);
        const float overlap=(std::min)(1.f-side/(broad+.65f),1.f-std::abs(off[2])/(tall*.55f+.32f));
        if(overlap>0.f)quality-=overlap*(5.f-(std::min)(4.8f,(std::max)(0.f,depth)));
    }
    return quality;
}
