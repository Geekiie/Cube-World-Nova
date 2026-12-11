// A shallow reach gets a bank-to-bank skin of winter ice. The road, dock
// and channels too deep to wade keep their existing navigation.
bool riverWater(World &world,Zone &zone,int x,int y,int level)
{
    const Block top=world.getBlock(x,y,level,&zone);
    return top.blockType()==BlockWater && !top.isInterior() &&
           world.getBlock(x,y,level+1,&zone).blockType()==BlockAir &&
           world.getBlock(x,y,level-4,&zone).isSolid();
}
bool lowRiverBank(World &world,Zone &zone,int x,int y,int level)
{
    const int ground=surface(zone,x,y);
    if (std::abs(ground-level)>1) return false;
    const auto block=world.getBlock(x,y,ground,&zone);
    return !block.isInterior() && (wildGround(block.blockType()) || block.blockType()==BlockWet) &&
           world.getBlock(x,y,ground+1,&zone).blockType()==BlockAir &&
           world.getBlock(x,y,ground+2,&zone).blockType()==BlockAir;
}
int endOfFord(World &world,Zone &zone,int x,int y,int level,int dx,int dy)
{
    for (int n=1;n<=12;++n) {
        const int cx=x+n*dx,cy=y+n*dy;
        if (riverWater(world,zone,cx,cy,level)) continue;
        return lowRiverBank(world,zone,cx,cy,level)?n:0;
    }
    return 0;
}
bool inlandFord(World &world,Zone &zone,unsigned key,int x,int y,int level)
{
    if (level<=0 || !riverWater(world,zone,x,y,level) || world.riverDistance(x,y,&zone)>.0201f) return false;
    for (int axis=0;axis<2;++axis) {
        const int dx=(key+axis)&1u,dy=1-dx;
        const int left=endOfFord(world,zone,x,y,level,-dx,-dy);
        const int right=endOfFord(world,zone,x,y,level,dx,dy);
        if (!left || !right || left+right<5 || left+right>19) continue;
        const int salt=int((key>>8)%11);
        for (int across=1-left;across<right;++across) {
            const int extent=2+int((unsigned(across+16)+key/4u)%5u==0);
            for (int side=-extent;side<=extent;++side) {
                const int cx=x+across*dx-side*dy,cy=y+across*dy+side*dx;
                if (!riverWater(world,zone,cx,cy,level)) continue;
                const auto water=world.getBlock(cx,cy,level,&zone);
                const auto color=angling::floeColor((across+22+salt)%11-5,side,key);
                Block ice(color,BlockSnow);
                ice.type|=water.type&BlockFlagMask;
                addCell(world,zone,cx,cy,level,water,ice);
            }
        }
        zone.m_skyFeature.kind=Site::Ford;
        zone.m_skyFeature.x=x;zone.m_skyFeature.y=y;zone.m_skyFeature.z=level;
        return true;
    }
    return false;
}
void findInlandFord(World &world,Zone &zone,unsigned key)
{
    // Walk a seeded lattice through the built columns. This samples narrow
    // river bends that the much sparser coastal-landmark probes skip.
    const int ox=zone.m_position[0]*256+16+int((key>>9)&3u);
    const int oy=zone.m_position[1]*256+16+int((key>>14)&3u);
    for (int j=0;j<56;++j) for (int i=0;i<56;++i) {
        const int x=ox+i*4,y=oy+j*4;
        const int bed=surface(zone,x,y);
        if (bed<1 || bed>1799 || world.getBlock(x,y,bed+1,&zone).blockType()!=BlockWater) continue;
        // Original inland rivers use five-block terraces; revision 7 rivers fall
        // a block at a time. Inspect the actual water surface and banks after
        // terrain and scenery generation.
        int level=(bed/5+1)*5;
        if (river::continuous(world)) {
            level=bed+1;
            while (level<bed+6 && world.getBlock(x,y,level+1,&zone).blockType()==BlockWater) ++level;
        }
        if (inlandFord(world,zone,key,x,y,level)) return;
    }
}
