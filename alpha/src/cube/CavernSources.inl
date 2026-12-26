// Included in town_depths. Read the finished landscape, including the stair's
// row offset, on entry. No world blocks, mesh data or generator state change.
static void gatherPools(const caverns::landscape::Grid &land, std::vector<cavern_pools::Source> &out)
{
    namespace L = caverns::landscape;
    namespace P = cavern_pools;
    out.clear();
    if(land.w<=0 || land.h<=0 || land.cells.empty())return;

    // One representative per patch keeps a wall of glowing voxels from taking
    // every light. The second, radial spacing pass can then compare neighbours.
    constexpr int pitch=14;
    const int cols=(land.w+pitch-1)/pitch,rows=(land.h+pitch-1)/pitch;
    struct Pick {int slot=-1; unsigned score=0;};
    std::vector<Pick> picks(std::size_t(cols)*rows);
    auto art=[&](int x,int y) {
        return land.art.empty()?0:int(land.art[std::size_t((y-land.y0)*land.w+x-land.x0)]);
    };
    auto open=[&](int x,int y) {
        const auto &c=land.at(x,y);
        return (c.flags&L::Open) && !(art(x,y)&(L::ArtHidden|L::ArtSeal|L::ArtLow))
            && c.roof-(std::max)(c.ground,c.water)>=5;
    };
    auto offer=[&](int x,int y,int z,P::Role role,int priority,unsigned rgb=0) {
        if(!open(x,y))return;
        const auto &c=land.at(x,y);
        // For high canopies and pendant crystals use the lower bounce, where
        // the tips catch a traversable ledge. Keep it beneath the ceiling.
        const int bed=(std::max)(c.ground,c.water);
        z=std::clamp(z,bed+2,(std::min)(bed+9,int(c.roof)-2));
        const unsigned score=(unsigned(priority)<<24)|
            (role==P::Keeper?0xffffffu:caverns::hash(land.seed,x,y)&0xffffffu);
        auto &pick=picks[std::size_t((y-land.y0)/pitch*cols+(x-land.x0)/pitch)];
        if(pick.slot>=0 && score<=pick.score)return;
        const P::Source src{x,y,z,role,rgb,priority};
        if(pick.slot<0) {
            pick.slot=int(out.size());
            out.push_back(src);
        } else out[std::size_t(pick.slot)]=src;
        pick.score=score;
    };
    if(land.lairR>0)
        offer(land.lairX,land.lairY,land.lairGround+7,P::Keeper,9);

    for(const auto &m:land.marks) {
        if(!open(m.x,m.y))continue;
        const unsigned seed=caverns::hash(land.seed,m.x,m.y);
        const int side=(seed&1u)?1:-1;
        if(m.kind==L::CoralFan) {
            // The fan lies in a vertical plane. Carry pink light off the
            // branching rim and leave the opposite side in the blue water.
            const int rim=side*(std::max)(1,int(m.radius)-1);
            const int face=(seed&2u)?2:-2;
            const int dx=(m.style&1)?rim:face,dy=(m.style&1)?face:rim;
            offer(m.x+dx,m.y+dy,m.top-1,P::Primary,m.light?8:6);
        } else if(m.kind==L::Prisms || m.kind==L::Shard || m.kind==L::Spire) {
            // Stand clear of the central shaft so light catches its faces.
            offer(m.x+side*2,m.y+((seed&2u)?2:-2),m.top-1,P::Secondary,m.light?7:5);
        } else if(m.kind==L::GiantCap || m.kind==L::Cap) {
            if(m.light || (seed%3u)==0u)
                offer(m.x+side*(std::max)(2,int(m.radius)/2),m.y,m.top-3,P::Primary,m.light?7:5);
        } else if(m.kind==L::Fire || m.kind==L::Brazier) {
            offer(m.x,m.y,m.lz+1,P::Flame,9);
        } else if(m.light) {
            const bool lamp=m.kind==L::LampPost || m.kind==L::HangLamp;
            const auto role=lamp?P::Lantern:m.kind==L::Hanging?P::Shaft:
                (m.kind==L::Gear || m.kind==L::Pylon || m.kind==L::Stele)?P::Secondary:P::Primary;
            offer(m.lx,m.ly,m.lz+(m.kind==L::HangLamp?-1:1),role,lamp?8:7);
        }
    }
    // A site's authored lamps are sparse overrides, absent from marks. Keep
    // their true pigment, even on a floor with a contrasting main accent.
    for(const auto &v:land.poiVoxels) {
        if((v.type&0x7f)==L::poi::Water) {
            // The authored lagoons sit over dry columns in the lower grid.
            offer(land.x0+v.cell%land.w,land.y0+v.cell/land.w,v.h+2,P::Water,5);
            continue;
        }
        if((v.type&0x7f)!=L::poi::Glow)continue;
        const unsigned rgb=(unsigned(v.r)<<16)|(unsigned(v.g)<<8)|unsigned(v.b);
        offer(land.x0+v.cell%land.w,land.y0+v.cell/land.w,v.h+1,P::Fixture,8,rgb);
    }

    // Probe only a few columns per patch. The most open area of a chamber
    // takes a high wash, with a smaller chance of one along a passage. Position
    // follows the land seed, never the player's position or the current camera.
    constexpr int neighbours[][2]={{-1,0},{0,-1},{1,0},{0,1}};
    for(int j=0;j<rows;++j)for(int i=0;i<cols;++i) {
        const auto &pick=picks[std::size_t(j*cols+i)];
        if((pick.score>>24)>=8)continue;
        const int x0=land.x0+i*pitch,y0=land.y0+j*pitch;
        const unsigned seed=caverns::hash(land.seed^0x654f13u,x0,y0);
        int ceiling=0,bx=0,by=0;
        for(int dy=int(seed%4u);dy<pitch;dy+=4)for(int dx=int((seed>>4)%4u);dx<pitch;dx+=4) {
            const int x=x0+dx,y=y0+dy;
            const auto &c=land.at(x,y);
            const int mat=c.deco&L::DecoMaterial;
            if(!(c.flags&L::Open)) {
                // Match the embedded wall wicks painted by builtFace. The
                // source sits just out of the wall, facing the open lane.
                if(!mat || !(c.deco&L::DecoSconce) || (x+y+512)%3)continue;
                const int z=L::span(land,x,y).floorBelow+4;
                for(const auto &d:neighbours) {
                    const int u=x+d[0],v=y+d[1];
                    if(!open(u,v) || z<=land.at(u,v).ground || z>=land.at(u,v).roof)continue;
                    offer(u,v,z,P::Lantern,8);
                    break;
                }
                continue;
            }
            if(!open(x,y))continue;
            if(mat==L::DecoLava) {
                offer(x,y,c.ground+2,P::Lava,7);
            } else if(c.water>c.ground || mat==L::DecoIceSheet) {
                // Prefer the banks of pools to their centres. In a broad
                // lake leave stretches of dark water between reflections.
                bool bank=false;
                for(const auto &d:neighbours) {
                    const auto &edge=land.at(x+3*d[0],y+3*d[1]);
                    if((edge.flags&L::Open) && edge.water<=edge.ground &&
                       (edge.deco&L::DecoMaterial)!=L::DecoIceSheet)bank=true;
                }
                if(bank || (seed%4u)==0)
                    offer(x,y,(std::max)(c.ground,c.water)+2,P::Water,bank?6:5);
            } else if(c.roof-c.ground>=12 && !(c.more&(L::Town|L::Camp|L::Haven))) {
                const int bits=art(x,y);
                const bool lane=(bits&(L::ArtRoute|L::ArtSide)) || (c.more&(L::Trail|L::Street)) ||
                    (!land.lanes.empty() && land.lanes[std::size_t((y-land.y0)*land.w+x-land.x0)]);
                if(!lane && !(bits&L::ArtChamber) && !land.art.empty())continue;
                if(seed%9u>=(lane?4u:2u))continue;
                int space=0;
                for(const auto &d:neighbours)
                    if(open(x+3*d[0],y+3*d[1]))++space;
                if(space<3)continue;
                const int height=space*32+c.roof-c.ground;
                if(height>ceiling){ceiling=height;bx=x;by=y;}
            }
        }
        if(ceiling)offer(bx,by,land.at(bx,by).ground+8,P::Shaft,2);
    }
    for(const auto &q:land.approach)
        offer(q.x,q.y,q.h+6,P::Shaft,4);
    for(const auto &r:land.regions)
        offer(r.x,r.y,land.at(r.x,r.y).ground+8,P::Shaft,3);
}
