// The stored guardian clear drives both the solid winding gear and the lower
// chain. Moving cells use the ordinary zone block stream for late arrivals.
Block liftMaterial(scar_gear::Part part,int district,int x,int y,int h) {
    const int interior=1<<BlockFlagInterior;
    if(part==scar_gear::Air)return Block({150,0,0},BlockAir|interior);
    static const Color trade[]={{158,117,73},{111,133,127},{133,158,155},{176,109,62},{160,143,117},
        {142,132,167},{117,134,91},{147,128,92},{128,137,143},{169,116,79}};
    Color color{};
    switch(part){
    case scar_gear::Timber:color={105,77,54};break;
    case scar_gear::Iron:color={95,101,110};break;
    case scar_gear::Bronze:color=trade[district];break;
    case scar_gear::Stone:color={111,110,115};break;
    case scar_gear::Lamp:return Block({241,183,85},13|interior);
    case scar_gear::Weight:color={74,72,73};break;
    case scar_gear::Stripe:color={173,137,64};break;
    default:break;
    }
    const int shade=((x+2*y+3*h+384)%5)-2;
    for(int i=0;i<3;++i)color[i]=static_cast<unsigned char>(int(color[i])+shade*2);
    return Block(color,BlockBuilding|interior);
}

void raiseLift(World &w,Zone &z,ServerUpdates *out) {
    if(w.m_client || z.m_scarBasin<=0 || z.m_scarGate!=1 && z.m_scarGate!=2)return;
    if(vaultDoor(z)){raiseSanctum(w,z,out);return;}
    const bool cold=z.m_scarLiftFrame<0;
    if(cold && z.m_scarGate==1){z.m_scarLiftFrame=0;return;}
    if(z.m_scarGate!=2 || z.m_scarLiftFrame==scar_gear::rise)return;
    const unsigned now=unsigned(w.getClock());
    if(!cold && z.m_scarLiftAt && now-z.m_scarLiftAt<170u)return;
    const auto area=caverns::scar(z.m_scarKey,z.m_scarBasin,z.m_scarLandscape);
    const int wx=z.m_position[0]*256+128+scar_gear::gateX,cy=z.m_position[1]*256+128;
    const int ground=z.m_scarBed+caverns::scarColumn(area,scar_gear::stationX,0).ground;
    const int next=cold?scar_gear::rise:z.m_scarLiftFrame+1;
    // The weight descends in its open-sided guide. A guest or companion
    // climbing there can get out before iron occupies its next block.
    for(const auto &entry:w.m_creatures){
        const Creature *who=entry.second;
        if(!who || who->m_entityData.hp<=0)continue;
        const auto &e=who->m_entityData;
        const double dx=std::abs(e.position[0].raw/65536.-wx-.5);
        if(dx>e.appearance.size[0]*.5+.5 || std::abs(e.position[1].raw/65536.-cy)>12.)continue;
        for(int y=-3;y<=6;++y){
            if(std::abs(e.position[1].raw/65536.-cy-y-.5)>e.appearance.size[1]*.5+.5)continue;
            for(int h=1;h<=13;++h){
                if(scar_gear::moving(scar_gear::gateX,y,h,next)==scar_gear::Air)continue;
                const int index=ground+h-z.m_fields[(128+y)*256+128+scar_gear::gateX].m_baseZ;
                const auto &field=z.m_fields[(128+y)*256+128+scar_gear::gateX];
                if(index<0 || index>=field.m_size || field.m_blocks[index].isSolid())continue;
                const double feet=e.position[2].raw/65536.-e.appearance.size[2]*.5;
                if(feet<ground+h+1.01 && feet+e.appearance.size[2]>ground+h-.01)return;
            }
        }
    }
    for(int y=-3;y<=6;++y)for(int h=1;h<=13;++h) {
        if(!scar_gear::machinery(scar_gear::gateX,y) || scar_gear::frame(scar_gear::gateX,y,h)!=scar_gear::Air)continue;
        // Only replace the material in the known moving sweep. Leave adjacent
        // rock, permanent lintels and historical player excavation alone.
        auto part=scar_gear::moving(scar_gear::gateX,y,h,next);
        if(part==scar_gear::Air){
            bool swept=false;
            for(int frame=0;frame<=scar_gear::rise;++frame)
                if(scar_gear::moving(scar_gear::gateX,y,h,frame)!=scar_gear::Air){swept=true;break;}
            if(!swept)continue;
        }
        auto &field=z.m_fields[(128+y)*256+128+scar_gear::gateX];
        int index=ground+h-field.m_baseZ;
        if(index<0 || index>=field.m_size)continue;
        auto block=liftMaterial(part,area.district,scar_gear::gateX,y,h);
        auto &previous=field.m_blocks[index];
        if(previous.type==block.type && (part==scar_gear::Air || previous.color==block.color))continue;
        previous=block;
        Zone::CubeChange change{};change.position={wx,cy+y,ground+h};change.block=block;change.day=-1;
        z.recordBlock(change);z.m_modified=true;
        if(out)out->blocks.push_back(change);
    }
    z.m_scarLiftFrame=next;z.m_scarLiftAt=now;
    if(!cold && out && (next==1 || next==scar_gear::rise)) {
        ServerUpdates::SoundPacket noise{};
        noise.position={float(wx)+.5f,float(cy)+.5f,float(ground)+4.f};
        noise.sound=next==1?SoundLever:SoundSmash1;noise.pitch=next==1?.76f:.64f;noise.volume=.62f;
        out->sounds.push_back(noise);
        ServerUpdates::ParticlePacket grit{};
        grit.position={Fixed(wx)+.5f,Fixed(cy+5)+.5f,Fixed(ground)+(next==1?8.f:2.4f)};
        grit.type=ParticleLitCube;grit.size=.14f;grit.spread=.9f;
        grit.count=next==1?5:13;grit.acceleration={0,.20f,-1.1f};grit.color={.57f,.52f,.46f,.84f};
        out->particles.push_back(grit);
    }
}
