// Authored ford effect packets use a single positional cue per visible part.
void fordCue(ServerUpdates &out,int kind,const Point &place,const Vec &direction,
             float size,const Tint &color,float delay=0.f) {
    ServerUpdates::ParticlePacket p;
    p.type=kind;p.position=place;p.acceleration=direction;p.size=size;
    p.count=1;p.spread=delay;p.color=color;out.particles.push_back(p);
}
struct FordSurface {
    Point position;
    int material;
    Tint tint;
};
bool fordSurface(World &w,const Point &p,float drop,FordSurface &result) {
    const auto cell=toBlock(p);
    auto *zone=w.zone(cell[0]/256,cell[1]/256);
    if(!zone)return false;
    for(int z=cell[2]+1;z>=cell[2]-int(std::ceil(drop));--z) {
        const auto &block=w.getBlock(cell[0],cell[1],z,zone);
        const auto material=block.blockType();
        if(material==BlockAir || material==BlockLeaves || material==BlockTree)continue;
        if(material!=BlockWater && !block.isSolid())continue;
        if(w.getBlock(cell[0],cell[1],z+1,zone).blockType()!=BlockAir)continue;
        result.position={p[0],p[1],Fixed(z+1)+.025f};
        result.material=material;
        result.tint=Tint(std::clamp(block.color[0]/255.f,.12f,1.f),
                         std::clamp(block.color[1]/255.f,.12f,1.f),
                         std::clamp(block.color[2]/255.f,.12f,1.f),1.f);
        return true;
    }
    return false;
}
int plateType(int material) {
    if(material==BlockGrass || material==BlockGround || material==BlockWet)return SodPlate;
    if(material==BlockSnow)return FrostPlate;
    if(material==BlockSand)return SandPlate;
    return ShalePlate;
}
void hammerBlow(World &w,ServerUpdates &out,const Point &place,const Vec &aim) {
    Vec direction(aim[0],aim[1],0);
    if(direction.squaredLength()>.01f)direction.normalize();else direction={0,1,0};
    FordSurface center;
    if(!fordSurface(w,place+Point(direction*.82f),3.3f,center))return;
    fordCue(out,HammerFlash,center.position,Vec(0,0,1),1.f,Tint(1,.72f,.27f,1));
    noise(out,center.position,HammerWeight,.95f);
    // Vary radial lift, range and delay together; the far plates start after
    // the head strikes. Never fracture a wall through a floor above the caster.
    constexpr float angles[]={.08f,.72f,1.57f,2.13f,2.95f,3.59f,4.04f,4.84f,5.53f};
    const float turn=std::atan2(direction[1],direction[0]);
    for(int i=0;i<9;++i) {
        const float a=turn+angles[i],radius=1.25f+float((i*7)%8)*.31f;
        const Vec radial(std::cos(a),std::sin(a),0);
        FordSurface ground;
        if(!fordSurface(w,center.position+Point(radial*radius),2.6f,ground) ||
           std::abs(float(ground.position[2]-center.position[2]))>2.2f)continue;
        if(ground.material==BlockWater) {
            fordCue(out,WaterWing,ground.position,radial,1.05f,Tint(.58f,.81f,.93f,1),radius*20.f);
        } else {
            const float lift=1.12f-.11f*radius;
            fordCue(out,plateType(ground.material),ground.position,Vec(radial[0],radial[1],lift),
                    .76f+.12f*float(i%4),ground.tint,radius*22.f);
            chips(out,ground.position,radial*2.f+Vec(0,0,2.4f),ground.tint,.14f,3,ParticleLitCube);
        }
    }
}
