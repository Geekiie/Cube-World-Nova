// The host makes a single change to the layered court. It sends the state in
// an unused phase bit and carries the falling party by the existing lift
// receipts. Only the feet move. Equipment, threat, damage and entity IDs stay.
namespace {
static_assert(GreatwoodDrop==36 && sites[3].z==124);
float courtRadius(const Point &point) {
    return std::hypot(float(point[0]-Fixed(sites[3].x()))-.5f,
                      float(point[1]-Fixed(sites[3].y()-48))-.5f);
}
void courtTick(World &w,State &v,const std::list<Creature *> &party,int ms,
               ServerUpdates &out,bool refresh) {
    const auto &site=sites[3];
    const int low=site.z-GreatwoodDrop;
    const bool lower=brokenCourt(v);
    const bool edge=lower!=v.courtApplied;
    if(edge || (lower && refresh)) {
        setGreatwoodCourt(w,lower);
        v.courtApplied=lower;
    }
    if(!lower) {
        if(edge || refresh) {
            // No new trip to a sealed basement after a wipe. The upper
            // landing is clear of both the boss leash and the exit.
            for(auto *p:party) {
                auto &b=p->m_entityData;
                const float dx=float(b.position[0]-Fixed(site.x())),dy=float(b.position[1]-Fixed(site.y()));
                const bool inStair=dx>=25 && dx<46 && dy>=-68 && dy<=-25;
                if(where(b.position)==3 && (courtRadius(b.position)<=33 || inStair) &&
                   float(b.position[2])<site.z-2 && (b.hp>0 || downed::holds(*p)))
                    move(w,*p,out,Point(Fixed(site.x())+.5f,Fixed(site.y()-11)+.5f,
                                         Fixed(site.z)+.12f),3,Dismount);
            }
            if(edge)notify(w,out,3);
        }
        v.falling.clear();
        return;
    }
    const bool inMotion=courtFalling(v);
    const int remaining=v.director[3];
    const bool landing=v.scene[3]==2 && remaining<=300 && remaining+ms>300;
    const float t=inMotion?std::clamp((1300-remaining)*.001f,0.f,1.f):1.f;
    const float floorZ=float(site.z)-float(GreatwoodDrop)*t*t;
    if(edge && v.scene[3]==2) {
        const auto overSlab=[](const BulletPacket &b) {
            return courtRadius(b.position)<=33 && float(b.position[2])>sites[3].z-3;
        };
        w.m_projectiles.remove_if(overSlab);
        out.projectiles.remove_if(overSlab);
        notify(w,out,3);
        fx(out,Point(site.x(),site.y()-48,site.z+1),SoundGate,45);
    }
    const auto place=[&](Creature &c,const Point &anchor,float h) {
        auto &b=c.m_entityData;
        b.position=anchor;
        b.position[2]=Fixed(h+b.appearance.size[2]*.5f+.12f);
        b.velocity=b.acceleration=b.retreat={0,0,0};
        c.m_fallStartHeight=float(b.position[2]);
        if(downed::isDowned(c))c.m_downAnchor=b.position;
    };
    if(inMotion || landing) {
        if(auto *tree=w.creatureByID(0x5647000000000000LL|tag(3,Boss))) {
            auto &b=tree->m_entityData;
            if(b.hp>0)place(*tree,b.position,floorZ);
        }
    }
    for(auto *p:party) {
        auto &b=p->m_entityData;
        if(where(b.position)!=3 || (b.hp<=0 && !downed::holds(*p))) {
            v.falling.erase(p->m_id);
            continue;
        }
        auto at=v.falling.find(p->m_id);
        if(at==v.falling.end()) {
            const float radius=courtRadius(b.position);
            const float feet=float(b.position[2])-b.appearance.size[2]*.5f;
            if(radius>33.f || feet<low+2 || feet>site.z+16)continue;
            // Catch the initial party and subsequent rim crossings. Preserve
            // jumps on the lower level and the whole climb out of the pit.
            if(!inMotion && !landing && feet<site.z-8)continue;
            Point start=b.position;
            if(radius>29.f) {
                const Point centre(Fixed(site.x())+.5f,Fixed(site.y()-48)+.5f,Fixed(low));
                for(int axis=0;axis<2;++axis)
                    start[axis]=centre[axis]+Fixed(float(start[axis]-centre[axis])*29.f/radius);
            }
            at=v.falling.emplace(p->m_id,start).first;
        }
        place(*p,at->second,floorZ);
        // Bring followers standing on this same slab down as well. Leave
        // distant pets, and the companions of a spectator, where they are.
        for(const auto id:{p->m_companionId,p->m_petId})if(id && id!=p->m_id) {
            auto *pet=w.creatureByID(id);
            if(!pet || (pet->m_entityData.hp<=0 && !downed::holds(*pet)))continue;
            auto &f=pet->m_entityData;
            if(f.hostilityType!=HostilityPet || f.ownerId!=p->m_id || courtRadius(f.position)>33.f)continue;
            place(*pet,courtRadius(f.position)>29.f?at->second:f.position,floorZ);
        }
        if(!inMotion) {
            send(w,*p,out,Dismount,3);
            v.falling.erase(at);
        } else if(edge || remaining/55!=(remaining+ms)/55)
            send(w,*p,out,Ascend,3);
    }
    if(landing) {
        v.falling.clear();
        fx(out,Point(site.x(),site.y()-48,low+1),SoundGate,25);
    }
}
} // namespace
