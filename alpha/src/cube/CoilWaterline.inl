void swimmingCrests(World &world,Creature &animal,ServerUpdates &out,float dt) {
    const auto &e=animal.m_entityData;
    const unsigned period=12400u;
    if((world.m_time+unsigned(animal.m_id&511)*10u)%period>=unsigned(dt*10000.f))return;
    const float depth=float(e.position[2]);
    const sounding::Swell swell(depth,world.m_time,animal.m_id);
    const float yaw=e.rotation[2]*.01745329252f;
    const float dx=-std::sin(yaw),dy=std::cos(yaw);
    auto waterAt=[&](float x,float y,float width) {
        Pos at=e.position;
        at[0]+=Fixed(dy*x+dx*y);at[1]+=Fixed(-dx*x+dy*y);
        if(!openWater(world,nullptr,int(at[0]),int(at[1])))return;
        ServerUpdates::ParticlePacket wake{};
        wake.position=at;wake.position[2]=Fixed(1);wake.acceleration={dx,dy,0};
        wake.type=ParticleCoilWake;wake.count=1;wake.size=width;out.particles.push_back(wake);
    };
    if(depth+swell.headLift()+1.44f>=1.f)waterAt(0,.82f,1.09f);
    auto prev=swell.at(0);
    for(int j=1;j<=sounding::SpineLinks;++j) {
        const auto next=swell.at(j);
        const float a=depth+prev.z+.38f*prev.width,b=depth+next.z+.38f*next.width;
        if(a<1.f && b>=1.f) {
            const float t=(1.f-a)/(b-a);
            waterAt(prev.x+t*(next.x-prev.x),prev.y+t*(next.y-prev.y),.55f+.07f*next.width);
        }
        prev=next;
    }
}
