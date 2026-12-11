// Built into LivingLegacy.cpp. All site searches use the active town's actual furniture.
bool sponsorFor(const Creature &resident,Occupation job) {
    const auto &e=resident.m_entityData;
    if(e.hostilityType!=HostilityFriendlyNpc || e.hp<=0 || memorial(resident)!=Regular || witness(e.questZone[2]))return false;
    const int role=wollay::wardRole(resident);
    switch(job) {
    case Mentor:return role==wollay::Keeper || role==wollay::Scout;
    case Innkeeper:return role==wollay::Keeper || e.classType==ClassInnkeeper;
    case Trader:return role==wollay::Merchant || e.classType==ClassItemVendor ||
        e.classType==ClassWeaponVendor || e.classType==ClassArmorVendor;
    }
    return false;
}

struct Furnishing { Zone::Object *object=nullptr; plasma::Vector<3,int> id{-1,-1,-1}; };
Furnishing closestFurniture(World &w,const Pos &point,int first,int second,bool vacancy,float range) {
    Furnishing found;
    const int reach=int(std::ceil(range/8.f)),cx=int(point[0])/8,cy=int(point[1])/8;
    float best=range*range;
    for(int y=cy-reach;y<=cy+reach;++y)for(int x=cx-reach;x<=cx+reach;++x) {
        auto *cell=w.getCellObjects(x,y);
        if(!cell)continue;
        for(const auto &entry:*cell) {
            auto *o=entry.object;
            if(!o || (o->type!=first && o->type!=second) || (vacancy && o->occupantId))continue;
            auto delta=plasma::Vector<3,float>(o->position-point);
            const float dist=delta.squaredLength();
            if(std::abs(delta[2])>3.f || dist>=best)continue;
            best=dist;found={o,entry.id};
        }
    }
    return found;
}

int workStation(Occupation job,int hour) {
    if(hour<6 || hour>=21)return StaticObjectBed;
    if(job==Innkeeper)return hour<10 || hour>=16?StaticObjectCampfire:StaticObjectTable;
    if(job==Trader)return hour<9 || hour>=18?StaticObjectCrate:StaticObjectTable;
    return hour<10 || hour>=17?StaticObjectBench:StaticObjectTable;
}

bool safeFooting(World &w,Creature &c,const Pos &nearby,Pos &aim) {
    int x=int(nearby[0]),y=int(nearby[1]),z=int(nearby[2]);
    auto *zone=w.zone(x/256,y/256);
    if(!zone)return false;
    for(int h=z+2;h>=z-3;--h) {
        if(!w.getBlock(x,y,h,zone).isSolid() || w.getBlock(x,y,h+1,zone).blockType()!=BlockAir ||
            w.getBlock(x,y,h+2,zone).blockType()!=BlockAir)continue;
        Pos p(x+.5f,y+.5f,h+1.05f);
        // The real walking search can go through a door or around a table.
        // Only the standing place has to be clear at this stage.
        const auto size=c.m_entityData.appearance.size;
        if(w.isBlocked(p+Pos(0,0,size[2]*.5f),size,true))continue;
        aim=p;return true;
    }
    return false;
}

void cue(ServerUpdates &out,const Pos &position,int sound,float pitch) {
    ServerUpdates::SoundPacket s;
    s.position=plasma::Vector<3,float>(position);s.sound=sound;s.volume=.55f;s.pitch=pitch;
    out.sounds.push_back(s);
}
