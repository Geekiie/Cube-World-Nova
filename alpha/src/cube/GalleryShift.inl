// Permanent camp workers keep their work inside the refuge. The waypoints are
// in the same signed local coordinates as the actual furnishing and stair.
class GalleryShift : public Behavior {
public:
    GalleryShift(Zone &zone,int floor,Role role,int theme) : job(role),rock(theme) {
        const auto plan=mineShift(role);
        for(size_t i=0;i<plan.stops.size();++i) {
            const auto &spot=plan.stops[i];
            const int x=ax(zone,floor,spot[0]),y=zone.m_depthTownY+spot[1];
            const int z=base(zone,floor)+surface(zone,floor,spot[0],spot[1])+1;
            m_path[i]={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)};
        }
        direction={float(sign(floor)*(plan.facing[0]-plan.stops[2][0])),
                   float(plan.facing[1]-plan.stops[2][1]),0.f};
    }

    Behavior *clone() override {return new GalleryShift(*this);}

    bool Update(Creature *person,World *world,int elapsed,ServerUpdates *out) override {
        auto &e=person->m_entityData;
        // The service timer is handled by WorldUpdate. A traveler at normal
        // talking distance can also stop the worker while approaching a bench.
        Creature *guest=nullptr;
        float nearest=7.f;
        for(const auto &entry:world->m_creatures) {
            auto *other=entry.second;
            if(!other || other->m_entityData.hostilityType!=HostilityPlayer || other->m_entityData.hp<=0)continue;
            const auto offset=plasma::Vector<3,float>(other->m_entityData.position-e.position);
            if(offset.squaredLength()>=nearest || !world->interactionLine(other->sightPosition(),person->sightPosition(),4.f))continue;
            nearest=offset.squaredLength();guest=other;
        }
        auto pose=[&](int phase){e.questZone[2]=mineShiftTag(e.questZone[2],job,phase);};
        if(guest) {
            pose(0);person->clearPath();e.acceleration={0,0,0};
            e.binaryToggles.faceAim=1;e.attackRotation=guest->m_entityData.position-e.position;
            return true;
        }
        const int index=(m_next+int(m_path.size())-1)%int(m_path.size());
        const auto toWork=plasma::Vector<3,float>(m_path[index]-e.position);
        const bool atWork=m_timer>0 && index==2 && toWork[0]*toWork[0]+toWork[1]*toWork[1]<3.f;
        if(atWork) {
            e.binaryToggles.faceAim=1;e.attackRotation=direction;
            const int beat=m_timer>1700?1:m_timer>930?2:3;
            pose(beat);
            if(out && m_timer>1700 && m_timer-elapsed<=1700) {
                const auto hand=e.position+Point(direction[0]*.43f,direction[1]*.43f,.45f);
                ServerUpdates::SoundPacket sound;
                sound.position=plasma::Vector<3,float>(hand);
                sound.sound=job==LakeCook?SoundWaterSplash01:job==LakeGuide?SoundPickup:
                    job==Quartermaster?SoundDropItem:rock==2?SoundWaterSplash01:SoundCraft;
                sound.volume=job==Surveyor?.32f:.19f;sound.pitch=.86f+.045f*(rock%5);
                out->sounds.push_back(sound);
                if(job!=Quartermaster) {
                    ServerUpdates::ParticlePacket flecks{};
                    const auto &tint=galleries[rock].vein;
                    flecks.position=hand;flecks.acceleration={0,0,job==LakeCook?1.8f:.65f};
                    flecks.color={tint[0]/255.f,tint[1]/255.f,tint[2]/255.f,.46f};
                    flecks.size=job==LakeCook?.11f:.065f;flecks.count=job==LakeGuide?1:3;
                    flecks.spread=.28f;out->particles.push_back(flecks);
                }
            }
            m_timer=(std::max)(0,m_timer-elapsed);
            return true;
        }
        pose(0);e.binaryToggles.faceAim=0;
        if(m_timer<=0) {
            const Point &next=m_path[m_next%int(m_path.size())];
            auto shape=e.appearance.size;
            Point center=next+Point(0,0,shape[2]*.5f+.02f);
            const auto &foot=world->getBlock(int(next[0]),int(next[1]),int(next[2])-1,nullptr);
            const auto &air=world->getBlock(int(next[0]),int(next[1]),int(next[2]),nullptr);
            if(!foot.isSolid() || air.blockType()!=BlockAir || world->isBlocked(center,shape,true)) {
                person->clearPath();e.acceleration={0,0,0};
                m_next=(m_next+1)%int(m_path.size());m_timer=1300;
                return true;
            }
        }
        return WalkPathBehavior::advance(person,world,elapsed,m_path.data(),int(m_path.size()),m_next,m_timer,1.05f);
    }
private:
    std::array<Point,4> m_path{};
    int m_next=0,m_timer=0;
    Role job;
    int rock;
    plasma::Vector<3,float> direction;
};
