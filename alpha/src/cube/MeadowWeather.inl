// Included in WollayEcology.cpp. Only loaded columns can host a fleeing
// animal, a night perch or meadow insects. No request is made for more terrain.
namespace {
bool dryStep(World &world,int x,int y,int lastFoot,int &foot) {
    if(!world.getField(x,y))return false;
    for(int h=lastFoot+1;h>=lastFoot-1;--h) {
        const auto ground=world.getBlock(x,y,h-1,nullptr);
        if(!ground.isSolid() || ground.isInterior() || ground.blockType()==BlockLeaves ||
           ground.blockType()==BlockTree || world.getBlock(x,y,h,nullptr).blockType()!=BlockAir)continue;
        foot=h;return true;
    }
    return false;
}
int escapeLane(World &world,const Creature &animal,float angle,Pos &goal) {
    const auto &body=animal.m_entityData;
    const float dx=std::cos(angle),dy=std::sin(angle);
    int foot=voxelFloor(body.position[2]-Fixed(body.appearance.size[2]*.5f)),length=0;
    const float shoulder=.44f*(std::max)(body.appearance.size[0],body.appearance.size[1]);
    for(int step=1;step<=7;++step) {
        const Fixed x=body.position[0]+Fixed(dx*step),y=body.position[1]+Fixed(dy*step);
        int next=foot,left=foot,right=foot;
        if(!dryStep(world,voxelFloor(x),voxelFloor(y),foot,next) ||
           !dryStep(world,voxelFloor(x-Fixed(dy*shoulder)),voxelFloor(y+Fixed(dx*shoulder)),foot,left) ||
           !dryStep(world,voxelFloor(x+Fixed(dy*shoulder)),voxelFloor(y-Fixed(dx*shoulder)),foot,right))break;
        const int high=(std::max)(next,(std::max)(left,right));
        if(high-(std::min)(next,(std::min)(left,right))>1)break;
        const Pos feet(x,y,Fixed(high)+.08f);
        if(world.isBlocked(feet+Pos(0,0,body.appearance.size[2]*.5f),body.appearance.size,true))break;
        goal=feet;foot=next;length=step;
    }
    return length;
}
void fleeMeadow(World &world,Creature &animal,int elapsed,ServerUpdates &out) {
    auto &body=animal.m_entityData;
    if(!animal.m_wildRunning) {animal.clearPath();animal.m_escapePlanMs=0;animal.m_wildRunning=true;}
    animal.m_escapePlanMs-=elapsed;
    if(animal.m_escapePlanMs<=0) {
        animal.m_escapePlanMs=620+int(static_cast<unsigned>(animal.m_id)%180);
        const float first=(animal.m_id&1)?1.f:-1.f;
        Pos bestGoal;int best=0;
        for(float bend:{0.f,first*.52f,-first*.52f,first*1.12f,-first*1.12f}) {
            Pos goal;const int steps=escapeLane(world,animal,animal.m_wildEscapeYaw+bend,goal);
            if(steps>best) {best=steps;bestGoal=goal;}
            if(steps>=6)break;
        }
        if(best>=2) {
            if(!animal.m_path.empty() && distance(animal.m_pathGoal,bestGoal)>16.f)animal.clearPath();
            WalkPathBehavior flight(.65f);flight.m_timer=0;flight.m_path.push_back(bestGoal);
            flight.Update(&animal,&world,elapsed,&out);
        } else {animal.clearPath();body.acceleration={0,0,0};}
    }
    body.binaryToggles.fastMovement=!animal.m_path.empty();
}
// Flight behaviors supply a target speed. Native swept collision integrates the actual motion.
void steerBird(Creature &bird, const Vec &desired, int elapsed) {
    auto &body = bird.m_entityData;
    const float share = 1.f - std::exp(-.006f * (std::max)(0, elapsed));
    body.velocity += (desired - body.velocity) * share;
    const bool floating = (body.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) != 0;
    body.acceleration = {0, 0, floating ? 3.f : 30.f};
    if (body.velocity[0] * body.velocity[0] + body.velocity[1] * body.velocity[1] > .09f)
        body.rotation[2] = std::atan2(-body.velocity[0], body.velocity[1]) * 57.29578f;
}
bool nightPerch(World &world,Creature &bird,int elapsed) {
    auto &body=bird.m_entityData;
    const auto half=Fixed(body.appearance.size[2]*.5f);
    const int foot=voxelFloor(body.position[2]-half);
    const int x=voxelFloor(body.position[0]),y=voxelFloor(body.position[1]);
    if(!world.getField(x,y))return false;
    const auto support=world.getBlock(x,y,foot-1,nullptr);
    if(support.isSolid() && float(body.position[2]-half-Fixed(foot))<.23f &&
       world.getBlock(x,y,foot,nullptr).blockType()==BlockAir) {
        bird.m_perchGoalSet=false;body.velocity={0,0,0};return true;
    }
    if(!bird.m_path.empty())bird.clearPath();
    auto approach = [&]() {
        const Vec direction(bird.m_perchGoal - body.position);
        const float length = direction.length();
        if (length < .1f) {
            bird.m_perchGoalSet = false;
            body.velocity = {0,0,0};
            return false;
        }
        steerBird(bird, direction * ((std::min)(3.6f, length * 2.f) / length), elapsed);
        return false;
    };
    bird.m_escapePlanMs-=elapsed;
    if(bird.m_perchGoalSet && bird.m_escapePlanMs>0)return approach();
    bird.m_perchGoalSet=false;
    bird.m_escapePlanMs=280+int(static_cast<unsigned>(bird.m_id)%140);
    // A startled bird lands before folding its wings. Open water is never
    // a sleeping place. A low, neighbouring branch or bank offers an exit.
    const float sign=(bird.m_id&1)?1.f:-1.f;
    constexpr int rays[][2]={{0,0},{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
    for(int radius:{0,3,7})for(int k=radius?1:0;k<(radius?9:1);++k) {
        const int rx=x+int(sign)*rays[k][0]*radius,ry=y+rays[k][1]*radius;
        if(!world.getField(rx,ry))continue;
        for(int z=foot;z>=foot-24;--z) {
            const auto landing=world.getBlock(rx,ry,z,nullptr);
            if(landing.blockType()==BlockAir)continue;
            if(!landing.isSolid())break;
            const Pos goal(Fixed(rx)+.5f,Fixed(ry)+.5f,Fixed(z+1)+half+.08f);
            if(world.isBlocked(goal,body.appearance.size,true))break;
            bird.m_perchGoal=goal;bird.m_perchGoalSet=true;
            return approach();
        }
    }
    bird.m_perchGoal=body.position+Pos(sign*2.f,1.f,0);bird.m_perchGoalSet=true;return approach();
}
void meadowLights(World &world,const Creature &viewer,const sky::Sky &season,int tick,ServerUpdates &out) {
    if(tick%4 || season.season==sky::Season::Winter || !roosting(season.minute))return;
    const int x=voxelFloor(viewer.m_entityData.position[0]),y=voxelFloor(viewer.m_entityData.position[1]);
    const int feet=voxelFloor(viewer.m_entityData.position[2]-Fixed(viewer.m_entityData.appearance.size[2]*.5f));
    for(int ay=y/16-1;ay<=y/16+1;++ay)for(int ax=x/16-1;ax<=x/16+1;++ax) {
        const unsigned colony=wollay::landHash(world.m_generationSeed^0x71f1549au,ax,ay);
        // 2.2.9: one 16-block cell in nine holds a colony (was two in five), so fireflies are a
        // sight of some meadows, not a glitter over all grass at night.
        if(colony%9!=0)continue;
        const unsigned blink=wollay::landHash(colony,world.m_day,tick/4);
        const int px=ax*16+2+int((colony/13)%10)+int(blink%3),py=ay*16+2+int((colony/131)%10)+int((blink>>8)%3);
        if(blink%3==0 || (px-x)*(px-x)+(py-y)*(py-y)>20*20)continue;
        auto *zone=world.zone(px/256,py/256);auto *field=world.getField(px,py);
        if(!zone || !field || !insects(false,sky::rainfall(season,world.m_generationSeed,px,py)>=.22f,
               true,false,true,field->temperature,field->humidity) || field->humidity<.42f)continue; // wet meadows, fen and stream sides
        const int cell=((py&255)/16)*16+(px&255)/16;
        if(zone->m_fireflyBeat!=tick) {
            zone->m_fireflyBeat=tick;for(auto &word:zone->m_fireflyVisited)word=0;
        }
        const auto bit=1ull<<(cell%64);auto &visited=zone->m_fireflyVisited[cell/64];
        if(visited&bit)continue;
        for(int h=feet+4;h>=feet-4;--h) {
            auto soil=world.getBlock(px,py,h-1,zone);
            if(soil.isInterior() || (soil.blockType()!=BlockWet && soil.blockType()!=BlockGrass))continue;
            if(world.getBlock(px,py,h,zone).blockType()!=BlockAir || world.getBlock(px,py,h+1,zone).blockType()!=BlockAir ||
               sheltered(world,px,py,h) || wollay::wagonCover(world,px,py,h))continue;
            const float height=.6f+.65f*((blink>>14)&255)/255.f;
            const Pos center(Fixed(px)+.5f,Fixed(py)+.5f,Fixed(h)+height);
            if(world.isBlocked(center,Vec(.21f,.21f,.21f),true))continue;
            ServerUpdates::ParticlePacket light;light.type=Firefly;light.count=1;light.size=.105f;light.spread=0;
            light.position=center;light.color={.81f,.91f,.39f,.8f};
            light.acceleration={(blink&1)?.14f:-.14f,(blink&2)?.11f:-.11f,.08f};
            out.particles.push_back(light);visited|=bit;break;
        }
    }
}
}
