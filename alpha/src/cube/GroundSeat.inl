// Revision 7 ("polish") worlds: everything standing in the open country rests on the zone's
// finished ground. Included by WorldGeneration.cpp inside namespace cube, before generateZone.
//
// Plants, pickups, props, harvestable bushes and trees are placed while the zone is being
// built, and later passes still change the ground under them: cart-road cuts, street
// diversions, Crown roads, ponds and fords, landmarks, caves, the hill and scar builders and
// town works. ground_seat::finish runs once, after the last generator and before saved edits
// are applied, and reads only the freshly generated blocks, so the host, the dedicated server
// and every guest reach the same result.
//  - Trees: a later pass that replaces trunk or foliage marks its column (CanopyWatch in
//    WorldBlocks.h). Every tree whose envelope holds a marked column is flood-filled from the
//    ground; trunk and foliage left without any connection to the ground are taken down.
//  - Ground plants: a plant over open air drops onto the ground below it (at most 16 blocks),
//    a plant inside a bank rises out of it (at most 6); one with no ground, or that would end
//    on a road, in a canopy or over water, is taken up.
//  - Generated pickups (mushrooms, heartflowers): lifted out of a bank (they already drop).
//    Never removed: saved depth-item ranges index this list.
//  - Small props: lowered onto open ground (at most 8) when nothing under their footprint
//    holds them and nothing beside or above could (walls, ceilings, building fill), or lifted
//    out of open ground (at most 4). Never removed: saved object states are by slot.
//  - Harvestable plants (bushes, scrub, cactus, cotton, ginseng): seated like props.
// Organic town streets and the ward bell trail are seated by wollay::seatTownProps.

namespace ground_seat {

constexpr int Revision=7;

struct Tree { int x,y,z,radius,height; };

// Arms the canopy watch for one zone on this thread; restores the previous watch on exit.
struct Watch {
    std::vector<unsigned char> cut;
    CanopyWatch saved;
    bool armed=false;
    void arm(int ox,int oy) {
        if(armed)return;
        cut.assign(256*256,0);
        saved=canopyWatch();
        canopyWatch().cut=cut.data();canopyWatch().x=ox;canopyWatch().y=oy;
        armed=true;
    }
    void disarm() { if(armed){canopyWatch()=saved;armed=false;} }
    ~Watch() { disarm(); }
};

inline bool woody(int t) { return t==BlockTree || t==BlockLeaves; }
// Open ground a plant or prop may stand on.
inline bool ground(const Block &b)
{
    if(b.isInterior())return false;
    const int t=b.blockType();
    return t==BlockGrass || t==BlockGround || t==BlockSand || t==BlockSnow || t==BlockRock ||
           t==BlockWet || t==BlockBuilding || t==BlockRoad;
}
// Natural fill a buried object may be lifted out of (never building fill or paving).
inline bool soil(const Block &b)
{
    if(b.isInterior())return false;
    const int t=b.blockType();
    return t==BlockGrass || t==BlockGround || t==BlockSand || t==BlockSnow || t==BlockRock || t==BlockWet;
}

inline bool groundPlant(int type)
{
    return (type>=PlantFlowers2 && type<=PlantAlga) || (type>=PlantLavaGrass && type<=PlantLeaf) ||
           type==PlantStone || type==PlantStone2 || (type>=PlantTendril && type<=PlantCorn) ||
           type==PlantMeadowBell || type==PlantMeadowPoppy || type==PlantMoonShell ||
           (type>=PlantMarshRush && type<=PlantTideWrack);
}
inline bool waterPlant(int type) { return type==PlantUnderwaterPlant || type==PlantCoral || type==PlantAlga; }

inline bool harvestable(const Spawn &s)
{
    if(s.hostilityType!=HostilityAttackableObject)return false;
    switch(s.race) {
    case RaceBush: case RaceSnowBush: case RaceSnowBerryBush: case RaceCottonPlant: case RaceScrub:
    case RaceCobwebScrub: case RaceFireScrub: case RaceGinseng: case RaceCactus: case RaceThornTree:
        return true;
    default:
        return false;
    }
}

// Trunk and foliage with no path to the ground, inside the envelope of every tree that a later
// pass cut. Envelope faces count as grounded (the rest of a neighbour, the next zone).
static void dropLooseCanopy(World &w,Zone &zone,const std::vector<Tree> &trees,const std::vector<unsigned char> &cut)
{
    const int ox=zone.m_position[0]*256,oy=zone.m_position[1]*256;
    std::vector<int> sum(257*257,0);
    for(int y=0;y<256;++y)for(int x=0;x<256;++x)
        sum[(x+1)+(y+1)*257]=int(cut[x+y*256])+sum[x+(y+1)*257]+sum[(x+1)+y*257]-sum[x+y*257];
    if(!sum[256+256*257])return;
    std::vector<unsigned char> state;
    std::vector<int> queue;
    for(const auto &t:trees) {
        const int reach=(std::min)(48,(std::max)(2*t.radius+4,t.radius+t.height/2+6));
        const int x0=(std::max)(ox,t.x-reach),x1=(std::min)(ox+255,t.x+reach);
        const int y0=(std::max)(oy,t.y-reach),y1=(std::min)(oy+255,t.y+reach);
        if(x0>x1 || y0>y1)continue;
        const int a0=x0-ox,a1=x1-ox+1,b0=y0-oy,b1=y1-oy+1;
        if(sum[a1+b1*257]-sum[a0+b1*257]-sum[a1+b0*257]+sum[a0+b0*257]<=0)continue;
        const int z0=t.z-3,z1=t.z+(std::min)(150,3*t.height+2*t.radius+10);
        const int W=x1-x0+1,D=y1-y0+1,H=z1-z0+1;
        const auto at=[&](int i,int j,int k){return size_t(i)+size_t(W)*(size_t(j)+size_t(D)*size_t(k));};
        state.assign(size_t(W)*size_t(D)*size_t(H),0);
        bool any=false;
        for(int j=0;j<D;++j)for(int i=0;i<W;++i) {
            Field *f=w.getField(x0+i,y0+j,&zone);
            if(!f)continue;
            const int lo=(std::max)(z0,f->m_baseZ),hi=(std::min)(z1,f->m_baseZ+f->m_size-1);
            for(int z=lo;z<=hi;++z) {
                const Block &b=f->getBlock(z-f->m_baseZ);
                if(woody(b.blockType()) && !b.isInterior()){state[at(i,j,z-z0)]=1;any=true;}
            }
        }
        if(!any)continue;
        // Patch 770: joined at a face or along an edge (a palm frond climbs on edges), as loose_ground.
        static const int step[18][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},
                                      {1,1,0},{1,-1,0},{-1,1,0},{-1,-1,0},{1,0,1},{-1,0,1},{0,1,1},{0,-1,1},
                                      {1,0,-1},{-1,0,-1},{0,1,-1},{0,-1,-1}};
        queue.clear();
        for(int k=0;k<H;++k)for(int j=0;j<D;++j)for(int i=0;i<W;++i) {
            if(state[at(i,j,k)]!=1)continue;
            bool grounded=i==0 || j==0 || k==0 || i==W-1 || j==D-1 || k==H-1;
            for(int s=0;s<18 && !grounded;++s) {
                const Block &n=w.getBlock(x0+i+step[s][0],y0+j+step[s][1],z0+k+step[s][2],&zone);
                if(n.isSolid() && (!woody(n.blockType()) || n.isInterior()))grounded=true;
            }
            if(grounded){state[at(i,j,k)]=2;queue.push_back(int(at(i,j,k)));}
        }
        for(size_t q=0;q<queue.size();++q) {
            const int c=queue[q];
            const int i=c%W,j=(c/W)%D,k=c/(W*D);
            for(int s=0;s<18;++s) {
                const int ni=i+step[s][0],nj=j+step[s][1],nk=k+step[s][2];
                if(ni<0 || nj<0 || nk<0 || ni>=W || nj>=D || nk>=H)continue;
                auto &v=state[at(ni,nj,nk)];
                if(v==1){v=2;queue.push_back(int(at(ni,nj,nk)));}
            }
        }
        for(int k=0;k<H;++k)for(int j=0;j<D;++j)for(int i=0;i<W;++i)
            if(state[at(i,j,k)]==1)w.setBlock(x0+i,y0+j,z0+k,Block(plasma::Vector<3,unsigned char>(0,0,0),BlockAir),&zone);
    }
}

// The foot height for a ground plant at (x,y,z0): z0 when it stands, the seated height, or
// INT_MIN when it has no ground to stand on.
static int seatPlant(World &w,Zone &zone,int x,int y,int z0,bool underwater)
{
    const Block &here=w.getBlock(x,y,z0,&zone);
    if(!here.isSolid()) {
        if(w.getBlock(x,y,z0-1,&zone).isSolid())return z0;
        for(int k=1;k<=16;++k) {
            const Block &b=w.getBlock(x,y,z0-1-k,&zone);
            if(b.blockType()==BlockWater && !underwater)return (std::numeric_limits<int>::min)();
            if(!b.isSolid())continue;
            if(!ground(b) || (b.blockType()==BlockRoad && !underwater))return (std::numeric_limits<int>::min)();
            return z0-k;
        }
        return (std::numeric_limits<int>::min)();
    }
    if(here.isInterior())return z0;
    for(int k=1;k<=6;++k) {
        const Block &b=w.getBlock(x,y,z0+k,&zone);
        if(b.isSolid())continue;
        if((b.blockType()==BlockWater)!=underwater)return (std::numeric_limits<int>::min)();
        const Block &base=w.getBlock(x,y,z0+k-1,&zone);
        if(!ground(base) || base.blockType()==BlockRoad)return (std::numeric_limits<int>::min)();
        return z0+k;
    }
    return (std::numeric_limits<int>::min)();
}

// The seated foot height for a standing thing with the given footprint at (x,y,z0), or z0.
static int seatStanding(World &w,Zone &zone,int x,int y,int z0,float sizeX,float sizeY,float sizeZ,int drop,int rise)
{
    const int hx=(std::max)(0,int(sizeX*.5f-.25f)),hy=(std::max)(0,int(sizeY*.5f-.25f));
    const int px[5]={x,x-hx,x+hx,x-hx,x+hx},py[5]={y,y-hy,y-hy,y+hy,y+hy};
    const Block &here=w.getBlock(x,y,z0,&zone);
    if(here.isInterior() || w.getBlock(x,y,z0-1,&zone).isInterior())return z0;
    if(here.isSolid()) {
        if(!soil(here))return z0;
        for(int k=1;k<=rise;++k) {
            const Block &b=w.getBlock(x,y,z0+k,&zone);
            if(b.isSolid()) { if(!soil(b))return z0; continue; }
            if(b.blockType()==BlockWater || w.getBlock(x,y,z0+k+1,&zone).isSolid())return z0;
            return z0+k;
        }
        return z0;
    }
    for(int p=0;p<5;++p)
        if(w.getBlock(px[p],py[p],z0-1,&zone).isSolid() || w.getBlock(px[p],py[p],z0-2,&zone).isSolid())return z0;
    // Hung from a ceiling or fitted against a wall: leave it.
    const int top=z0+(std::max)(1,int(std::ceil(sizeZ)));
    for(int p=0;p<5;++p)if(w.getBlock(px[p],py[p],top,&zone).isSolid())return z0;
    for(int dz=0;dz<=1;++dz)for(int d=-1;d<=1;d+=2) {
        const Block *ring[4]={&w.getBlock(x+d*(hx+1),y,z0+dz,&zone),&w.getBlock(x,y+d*(hy+1),z0+dz,&zone),
                              &w.getBlock(x+d*(hx+1),y+d*(hy+1),z0+dz,&zone),&w.getBlock(x-d*(hx+1),y+d*(hy+1),z0+dz,&zone)};
        for(const Block *b:ring)
            if(b->isInterior() || (b->isSolid() && !soil(*b) && b->blockType()!=BlockRoad))return z0;
    }
    for(int k=1;k<=drop;++k) {
        for(int p=0;p<5;++p) {
            const Block &b=w.getBlock(px[p],py[p],z0-1-k,&zone);
            if(b.blockType()==BlockWater)return z0;
            if(!b.isSolid())continue;
            return ground(b) ? z0-k : z0;
        }
    }
    return z0;
}

// inTown: columns seated by wollay::seatTownProps (organic town streets, the bell trail).
template<class InTown>
static void finish(World &w,Zone &zone,const std::vector<Tree> &trees,Watch &watch,InTown inTown)
{
    if(!watch.armed)return;
    std::vector<unsigned char> cut;
    cut.swap(watch.cut);
    watch.disarm();
    dropLooseCanopy(w,zone,trees,cut);
    const int ox=zone.m_position[0]*256,oy=zone.m_position[1]*256;
    auto owned=[&](int x,int y){return x>=ox && y>=oy && x<ox+256 && y<oy+256 && !inTown(x,y);};
    auto foot=[](Fixed z){return int(std::floor(float(z)+.001f));};
    zone.m_plants.remove_if([&](Zone::Plant &plant) {
        if(!groundPlant(plant.type) || (plant.flags&((1u<<PlantFlagEmissive)|(1u<<PlantFlagRiverRoot))))return false;
        const int x=int(plant.position[0]),y=int(plant.position[1]);
        if(!owned(x,y))return false;
        const int z0=foot(plant.position[2]);
        const int z=seatPlant(w,zone,x,y,z0,waterPlant(plant.type));
        if(z==(std::numeric_limits<int>::min)())return true;
        if(z!=z0)plant.position[2]=plant.position[2]+Fixed(z-z0);
        return false;
    });
    for(auto &item:zone.m_items) {
        if(!(item.flags&(1<<ZoneItemFlagGeneratedMaterial)) || (item.flags&(1<<ZoneItemFlagFixed)) || item.dropDay!=-1)continue;
        const int x=int(item.position[0]),y=int(item.position[1]);
        if(!owned(x,y))continue;
        const int z0=foot(item.position[2]);
        const int z=seatPlant(w,zone,x,y,z0,false);
        if(z!=(std::numeric_limits<int>::min)() && z!=z0)item.position[2]=item.position[2]+Fixed(z-z0);
    }
    for(auto &o:zone.m_objects) {
        if(o.size[0]>8.f || o.size[1]>8.f)continue;
        const int x=int(o.position[0]),y=int(o.position[1]);
        if(!owned(x,y))continue;
        const float sx=o.rotation%2?o.size[1]:o.size[0],sy=o.rotation%2?o.size[0]:o.size[1];
        const int z0=foot(o.position[2]);
        const int z=seatStanding(w,zone,x,y,z0,sx,sy,o.size[2],8,4);
        if(z!=z0)o.position[2]=o.position[2]+Fixed(z-z0);
    }
    for(Spawn *s:zone.m_spawns) {
        if(!s || !harvestable(*s))continue;
        const int x=int(s->position[0]),y=int(s->position[1]);
        if(!owned(x,y))continue;
        const int z0=foot(s->position[2]);
        const int z=seatStanding(w,zone,x,y,z0,1.f,1.f,1.f,12,6);
        if(z!=z0)s->position[2]=s->position[2]+Fixed(z-z0);
    }
}

// A boulder or arch footprint crossed by river or brook carving (the river pass runs after the
// rocks and clears its channel only a few blocks up, leaving the rock above it hanging).
static bool rockOverWater(World &w,Zone *zone,int px,int py,float radiusX,float radiusY)
{
    for(float v=-1.f;v<=1.001f;v+=(std::min)(1.f,6.f/radiusY))
        for(float u=-1.f;u<=1.001f;u+=(std::min)(1.f,6.f/radiusX)) {
            if(u*u+v*v>1.05f)continue;
            const int x=px+int(std::lround(u*radiusX)),y=py+int(std::lround(v*radiusY));
            if(1.0f-w.riverDistance(x,y,zone)*50.0f>=0.0f)return true;
        }
    return false;
}

}
