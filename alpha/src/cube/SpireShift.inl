// Both routes use the same treads and clear public street as the traveler.
// A returning court porter and the register clerk have different destinations.
class SpireShift final:public Behavior {
public:
    SpireShift(CrownPlan p,bool isClerk):plan(p),clerk(isClerk),stop(isClerk?7:0) {}
    Behavior *clone() override {return new SpireShift(plan,clerk);}
    bool Update(Creature *actor,World *world,int elapsed,ServerUpdates *out) override {
        if(world->m_client)return true;
        tick+=elapsed;
        if(tick<220)return true;
        const int dt=tick;tick=0;
        const int hour=world->m_time/World::MillisecondsPerHour;
        const bool closed=hour<6 || hour>=20;
        const int role=clerk?CourtClerk:CourtPorter;
        const auto &points=clerk?clerkRun:porterRun;
        if(closed!=resting){resting=closed;stop=0;waiting=0;actor->clearPath();}
        if(audit<=0) {
            if(clerk) {
                seals=courtCharters(*world);
                if(seals>=0 && seals!=posted && postSeals(*world,out,seals))posted=seals;
            }else if(parcelSide!=posted && setParcel(*world,out,parcelSide))posted=parcelSide;
            audit=4100;
        }
        audit=(std::max)(0,audit-dt);
        const bool bearing=!clerk && !closed && stop>=2 && stop<=7;
        const int facts=closed?4:bearing?1:clerk && (stop==0 || stop==1)?2:0;
        auto &e=actor->m_entityData;
        e.questZone[2]=CrownTravelerTag|role|((facts|((std::max)(0,seals)<<3))<<8);
        const auto point=closed?(clerk?WardPoint{18,-1}:WardPoint{-44,26}):points[stop];
        const auto q=crownWorld(plan,point.u,point.v);
        Position at{Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(crownGrade(plan,q.u,q.v)+1)};
        auto feet=e.position;feet[2]-=Fixed(e.appearance.size[2]*.5f);
        if(plasma::Vector<3,float>(feet-at).squaredLength()>1.9f) {
            if(e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
            WalkPathBehavior::advance(actor,world,dt,&at,1,pathStep,walkRest,1.3f);
            return true;
        }
        actor->clearPath();e.acceleration={0,0,0};
        if(closed) {
            if(e.currentAbility!=AbilitySit){e.currentAbility=AbilitySit;e.timeSinceAbility=0;}
            return true;
        }
        if(e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
        const bool workstation=stop==0 || stop==7;
        const int dwell=workstation?(clerk?19700:4200):stop==1?2600:350;
        waiting+=dt;
        if(waiting>=dwell) {
            if(!clerk && out && (stop==1 || stop==7)) {
                parcelSide=stop==7?1:0;
                if(setParcel(*world,out,parcelSide))posted=parcelSide;
                ServerUpdates::SoundPacket sound{};sound.position=e.position;
                sound.sound=stop==1?SoundPickup:SoundDropItem;sound.volume=.26f;sound.pitch=.81f;
                out->sounds.push_back(sound);
            }
            waiting=0;walkRest=0;stop=(stop+1)%int(points.size());
        }
        return true;
    }
private:
    static void paint(World &world,Zone &zone,WardPoint at,int height,Block block,ServerUpdates &out) {
        const auto &was=world.getBlock(at.u,at.v,height,&zone);
        if(was.type==block.type && (block.type==BlockAir || was.color==block.color))return;
        world.setBlock(at.u,at.v,height,block,&zone);
        Zone::CubeChange change{};change.position={at.u,at.v,height};change.block=block;change.day=-1;
        zone.recordBlock(change);zone.m_modified=true;out.blocks.push_back(change);
    }
    bool setParcel(World &world,ServerUpdates *out,int &side) {
        // The intake skid is outside the five-wide public through street.
        // The material on the handcart agrees with the load in the porter's palms.
        const auto center=crownWorld(plan,20,11);
        auto *zone=world.zone(center.u/256,center.v/256);
        if(!zone || !out)return false;
        if(side<0) {
            const auto &stack=world.getBlock(center.u,center.v,crownGrade(plan,center.u,center.v)+2,zone);
            side=stack.blockType()==BlockBuilding && stack.color==Color(137,105,70)?1:0;
        }
        for(int dx=0;dx<3;++dx)for(int dy=0;dy<2;++dy) {
            auto at=crownWorld(plan,20+dx,11+dy);
            const int base=crownGrade(plan,at.u,at.v);
            paint(world,*zone,at,base+1,Block(Color(106,79,57),BlockBuilding),*out);
            const Color bag=dx==1?Color(158,136,90):Color(137,105+dy*4,70);
            paint(world,*zone,at,base+2,side?Block(bag,BlockBuilding):Block(Color(0,0,0),BlockAir),*out);
            if(dx==1)paint(world,*zone,at,base+3,side?Block(Color(160,130,85),BlockBuilding):
                Block(Color(0,0,0),BlockAir),*out);
        }
        return true;
    }
    bool postSeals(World &world,ServerUpdates *out,int bits) {
        // The two hanging tablets face the register. Each receives its own wax
        // only after its actual council has completed the road charter.
        auto center=crownWorld(plan,15,3);
        auto *zone=world.zone(center.u/256,center.v/256);
        if(!zone || !out)return false;
        for(int site=0;site<2;++site)for(int dx=0;dx<2;++dx)for(int h=4;h<=6;++h) {
            auto at=crownWorld(plan,14+site*4+dx,3);
            const int height=crownGrade(plan,at.u,at.v)+h;
            Color color=h==6?Color(111,81,58):Color(196,181,143);
            if(h==4 && (bits&(1<<site)))color=site?Color(73,125,157):Color(158,78,65);
            paint(world,*zone,at,height,Block(color,BlockBuilding),*out);
        }
        return true;
    }
    static constexpr std::array<WardPoint,13> porterRun{{
        {-45,24},{-45,20},{-45,14},{-45,8},{-24,8},{-4,8},{8,8},{18,8},
        {8,8},{-4,8},{-24,8},{-45,8},{-45,14}}};
    static constexpr std::array<WardPoint,13> clerkRun{{
        {18,1},{18,-1},{18,8},{7,8},{-5,8},{-24,8},{-45,14},{-46,27},
        {-45,14},{-45,8},{-24,8},{-5,8},{18,8}}};
    CrownPlan plan;
    bool clerk,resting=false;
    int stop=0,tick=0,waiting=0,pathStep=0,walkRest=0,audit=0,seals=-1,posted=-2,parcelSide=-1;
};
