// A forbidden cast seeks the exposed earth beneath the caster, then runs
// through shallow neighboring beds. Structures, deep drops and water stop it.
void scar(World &world,const Point &place,ServerUpdates &out,std::set<Zone*> &changed) {
    const auto center=toBlock(place);
    unsigned grain=unsigned(world.getSeed())^unsigned(center[0])*0x85ebca6bu^unsigned(center[1])*0xc2b2ae35u;
    auto sample=[&](int x,int y,int above,int drop,int strength,int &top) {
        Zone *zone=world.zone(x/256,y/256);
        if(!zone)return false;
        for(int z=above;z>=above-drop;--z) {
            Block b=world.getBlock(x,y,z,zone);
            const int material=b.blockType();
            if(material==BlockAir)continue;
            if((material!=BlockGround && material!=BlockGrass && material!=BlockRock) ||
               world.getBlock(x,y,z+1,zone).blockType()!=BlockAir)return false;
            top=z;
            // Honor the old center dye and each new stable charcoal shade.
            if(b.color[0]==66 && b.color[1]==50 && b.color[2]==74)return true;
            const unsigned noise=(unsigned(x)*73856093u^unsigned(y)*19349663u^grain)%9;
            const unsigned char soot=static_cast<unsigned char>(strength==3?66:52+noise+(strength==1?16:6));
            const unsigned char rust=static_cast<unsigned char>(strength==3?50:soot-15);
            const unsigned char plum=static_cast<unsigned char>(strength==3?74:soot+8);
            if(b.color[0]==soot && b.color[1]==rust && b.color[2]==plum)return true;
            b.color={soot,rust,plum};
            Zone::CubeChange cell;cell.position={x,y,z};cell.day=-1;cell.block=b;
            world.setBlock(x,y,z,b,zone);zone->recordBlock(cell);zone->m_modified=true;
            changed.insert(zone);out.blocks.push_back(cell);
            if(strength>1) {
                const Point seam(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1)+.025f);
                chips(out,seam,Vec(0,0,1.3f),Tint(.79f,.36f,.20f,.88f),.075f,2,ParticleGlow);
            }
            return true;
        }
        return false;
    };
    int height=center[2];
    if(!sample(center[0],center[1],height+1,4,3,height))return;
    static constexpr int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
    const int turn=grain&3;
    for(int branch=0;branch<3;++branch) {
        int x=center[0],y=center[1],z=height,dir=(turn+branch+(branch==2))&3;
        const int length=branch==0?4:branch==1?3:2;
        for(int i=0;i<length;++i) {
            if(i==2)dir=(dir+((grain&8)?1:3))&3;
            x+=dx[dir];y+=dy[dir];
            if(!sample(x,y,z+1,2,i+1==length?1:2,z))break;
        }
    }
}
