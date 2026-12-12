// Patch 725 (the player: "I frequently see these REALLY steep drop offs and perfectly vertical walls. I like
// the aesthetic, and I want to keep those massive and sudden changes in terrain cuz it makes canyons and
// cool shit, but add like a very slight amount of graduation for it. Even if it's just like a step on
// the top and bottom and maybe one in the middle or something, just something to make it not look
// completely flat, because it makes it look buggy instead of intentional.")
//
// The ground is one height for each column, so wherever it falls a long way between two neighbouring
// columns (a river cut through high ground, a rock fin, a canyon, a tableland's edge) the wall between
// them is one flat sheet from top to bottom. This pass runs once the zone's ground is shaped (columns,
// landforms, paths and rivers) and before anything is planted or built on it, and breaks such a wall in
// three places while keeping its height and its place:
//   - the rim steps back: the column at the edge sits a few blocks lower, the one behind it half that;
//   - a tall wall gets a ledge part way down (two on a very tall one), standing out one column from
//     its face, at a height that wanders along the wall;
//   - the foot gets a step up to the wall, and half a step before it.
// The ledge and the foot are added on the low side. Where the low side cannot take them (water, a
// road, a slot too narrow to lose two columns), the ledge is cut back into the high side instead.
// Columns that carry a road or a bridge, town or Crown ground, water, a cave or anything built stay as
// they are, and a column that is already a step between two walls is left alone.
//
// Only the zone's own columns are read (a wall lying exactly along a zone seam keeps its face for the
// two columns either side), so every host, server and guest shapes the same ground from the seed.
// Included by WorldGeneration.cpp inside namespace cube, before generateZone.

namespace cliff_steps {

constexpr int Wall=8;   // a fall of this many blocks between neighbouring columns is a sheer wall
constexpr int Rings=4;  // how many columns back from a wall the steps reach

// The column's top solid block. `held`: the column cannot be reshaped (water in or over it, a hollow
// under its top, a road, wood, the shore).
inline int columnTop(Field &f,bool &held)
{
    int i=f.m_size-1;
    while(i>=0 && !f.m_blocks[i].isSolid()) {
        if(f.m_blocks[i].blockType()==BlockWater)held=true;
        --i;
    }
    if(i<0) { held=true;return f.m_baseZ; }
    const int t=f.m_blocks[i].blockType();
    if(t==BlockWet || t==BlockRoad || t==BlockTree || t==BlockLeaves || f.m_blocks[i].isInterior())held=true;
    for(int j=i-1;j>=0;--j)if(!f.m_blocks[j].isSolid() || f.m_blocks[j].isInterior()) { held=true;break; }
    if(f.m_baseZ+i<=1)held=true;
    return f.m_baseZ+i;
}

// The tops of the zone's columns as the terrain pass left them: whatever stands higher later is built.
inline void survey(Zone &zone,std::vector<short> &terrain)
{
    terrain.resize(256*256);
    for(int c=0;c<256*256;++c) {
        bool held=false;
        terrain[size_t(c)]=short(columnTop(zone.m_fields[c],held));
    }
}

// Moves a column's surface (its top block and the one under it) to a new height, rock between.
inline void setTop(World &w,Zone &zone,int x,int y,int from,int to)
{
    Field &f=*w.getField(x,y,&zone);
    const Block surface=f.getBlock(from-f.m_baseZ);
    const Block under=from-1>=f.m_baseZ?f.getBlock(from-1-f.m_baseZ):surface;
    auto rock=[&](int z){return Block(plasma::Vector<3,unsigned char>(w.rockColor(x,y,z,&zone)),BlockBuilding);};
    if(to>from) {
        for(int z=(std::max)(from-1,f.m_baseZ);z<to-1;++z)f.setBlock(z-f.m_baseZ,rock(z));
        f.setBlock(to-1-f.m_baseZ,under);
        f.setBlock(to-f.m_baseZ,surface);
    } else {
        // World::setBlock lays rock down to a block under the stored column.
        if(to-1<f.m_baseZ)w.setBlock(x,y,to-1,rock(to-1),&zone);
        f.setBlock(to-1-f.m_baseZ,under);
        f.setBlock(to-f.m_baseZ,surface);
        f.resize(to-f.m_baseZ+1,0);
    }
    f.m_groundZ+=to-from;
}

// Test harness only (NOVA_PLAYTEST_UI): NOVA_CLIFF_STEPS=0 leaves the walls as they were, for a picture
// of the same place before and after; NOVA_CLIFF_LOG names a file that lists each zone's tallest wall.
struct Harness { bool off=false; std::wstring log; };
inline const Harness &harness()
{
    static const Harness h=[] {
        Harness made;
        const wchar_t *ui=_wgetenv(L"NOVA_PLAYTEST_UI");
        if(!ui || !*ui)return made;
        if(const wchar_t *v=_wgetenv(L"NOVA_CLIFF_STEPS"))made.off=v[0]==L'0';
        if(const wchar_t *v=_wgetenv(L"NOVA_CLIFF_LOG"))made.log=v;
        return made;
    }();
    return h;
}

// `fixed(x,y)`: zone-local column that must keep its ground (roads, towns, Crown works, yards).
// Returns how many columns were reshaped.
template<class Keeps>
inline int grade(World &w,Zone &zone,int baseX,int baseY,const std::vector<short> &terrain,Keeps &&fixed)
{
    if(terrain.size()!=256*256)return 0;
    std::vector<short> top(256*256);
    std::vector<unsigned char> state(256*256); // 1: free, 2: held, 0: not yet asked (free of water and hollows)
    for(int c=0;c<256*256;++c) {
        bool held=false;
        int t=columnTop(zone.m_fields[c],held);
        if(t>terrain[size_t(c)]) { t=terrain[size_t(c)];held=true; }
        top[size_t(c)]=short(t);state[size_t(c)]=held?2:0;
    }
    auto at=[&](int x,int y){return int(top[size_t((std::clamp)(x,0,255)+(std::clamp)(y,0,255)*256)]);};
    auto held=[&](int x,int y) {
        auto &s=state[size_t(x+y*256)];
        if(!s)s=fixed(x,y)?2:1;
        return s==2;
    };
    static const int side[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    // Walls: the column at the top of one (`drop`), the column at its foot (`rise`).
    std::vector<short> drop(256*256),rise(256*256);
    bool any=false;
    for(int y=0;y<256;++y)for(int x=0;x<256;++x) {
        const int h=at(x,y);
        int lo=h,hi=h;
        for(const auto &s:side) { const int n=at(x+s[0],y+s[1]);lo=(std::min)(lo,n);hi=(std::max)(hi,n); }
        drop[size_t(x+y*256)]=short(h-lo);rise[size_t(x+y*256)]=short(hi-h);
        any|=h-lo>=Wall;
    }
    if(!any)return 0;
    if(!harness().log.empty()) {
        int best=0,bx=0,by=0;
        for(int c=0;c<256*256;++c)if(drop[size_t(c)]>best && state[size_t(c)]!=2) { best=drop[size_t(c)];bx=c%256;by=c/256; }
        if(FILE *out=_wfopen(harness().log.c_str(),L"a")) {
            fprintf(out,"%d %d %d %d\n",best,baseX+bx,baseY+by,int(top[size_t(bx+by*256)]));
            fclose(out);
        }
    }
    if(harness().off)return 0;
    auto edge=[&](int c){return drop[size_t(c)]>=Wall || rise[size_t(c)]>=Wall;};
    // The low side takes the ledge and the foot unless it is held or a slot between two walls.
    auto takes=[&](int x,int y) {
        const int c=x+y*256,h=top[size_t(c)];
        if(rise[size_t(c)]<Wall || drop[size_t(c)]>=Wall || held(x,y))return false;
        const bool across=at(x+1,y)-h>=Wall && at(x-1,y)-h>=Wall,along=at(x,y+1)-h>=Wall && at(x,y-1)-h>=Wall;
        return !across && !along;
    };
    struct Ring { unsigned char low=0,high=0,cut=0; short lowWall=0,highWall=0; };
    std::vector<Ring> ring(256*256);
    std::vector<int> lows,highs;
    for(int y=0;y<256;++y)for(int x=0;x<256;++x) {
        const int c=x+y*256;
        const bool up=drop[size_t(c)]>=Wall,down=rise[size_t(c)]>=Wall;
        if(up==down)continue; // level ground, or already a step between two walls
        if(down) {
            if(!takes(x,y))continue;
            ring[size_t(c)].low=1;ring[size_t(c)].lowWall=rise[size_t(c)];lows.push_back(c);
            continue;
        }
        if(held(x,y))continue;
        // The foot of this column's wall, and whether the ground behind the rim is broad enough to cut a
        // ledge into (a thin fin keeps its crest).
        int fx=x,fy=y,sx=0,sy=0;
        for(const auto &s:side)if(at(x+s[0],y+s[1])<at(fx,fy) && x+s[0]>=0 && x+s[0]<256 && y+s[1]>=0 && y+s[1]<256) {
            fx=x+s[0];fy=y+s[1];sx=s[0];sy=s[1];
        }
        if(fx==x && fy==y)continue;
        const int f=fx+fy*256;
        bool cut=rise[size_t(f)]>=Wall && drop[size_t(f)]<Wall && !takes(fx,fy);
        for(int k=1;k<=3 && cut;++k) {
            const int bx=x-sx*k,by=y-sy*k;
            if(bx<0 || by<0 || bx>255 || by>255 || at(bx,by)<at(x,y)-3 || held(bx,by))cut=false;
        }
        ring[size_t(c)].high=1;ring[size_t(c)].highWall=drop[size_t(c)];ring[size_t(c)].cut=cut;highs.push_back(c);
    }
    // Rings behind the rim and before the foot: neighbours on nearly the same level, nearest wall first.
    auto spread=[&](std::vector<int> &front,bool low) {
        for(int r=1;r<Rings && !front.empty();++r) {
            std::vector<int> next;
            for(int c:front) {
                const int x=c%256,y=c/256;
                for(const auto &s:side) {
                    const int nx=x+s[0],ny=y+s[1];
                    if(nx<0 || ny<0 || nx>255 || ny>255)continue;
                    const int n=nx+ny*256;
                    auto &q=ring[size_t(n)];
                    if(edge(n) || (low?q.low:q.high) || std::abs(top[size_t(n)]-top[size_t(c)])>2 || held(nx,ny))continue;
                    if(low) { q.low=static_cast<unsigned char>(r+1);q.lowWall=ring[size_t(c)].lowWall; }
                    else { q.high=static_cast<unsigned char>(r+1);q.highWall=ring[size_t(c)].highWall;q.cut=ring[size_t(c)].cut; }
                    next.push_back(n);
                }
            }
            front.swap(next);
        }
    };
    spread(lows,true);
    spread(highs,false);
    int changed=0;
    for(int y=0;y<256;++y)for(int x=0;x<256;++x) {
        const int c=x+y*256;
        const Ring &q=ring[size_t(c)];
        if(!q.low && !q.high)continue;
        // The ledge's height wanders along the wall.
        const float wander=noise((baseX+x)*.045+311.,(baseY+y)*.045+97.);
        auto profile=[&](int wall,int r,bool ledges)->int {
            const int step=(std::clamp)(wall/6,2,5);
            int k=r;
            if(ledges && wall>=40) {
                if(r==1)return int(wall*(.64f+.06f*wander)+.5f);
                if(r==2)return int(wall*(.32f+.06f*wander)+.5f);
                k=r-2;
            } else if(ledges && wall>=18) {
                if(r==1)return int(wall*(.5f+.1f*wander)+.5f);
                k=r-1;
            }
            return k==1?step:k==2?step/2:0;
        };
        int move=0;
        if(q.low)move+=profile(q.lowWall,q.low,true);
        if(q.high) {
            // Cut from the rim down: the ledge nearest the face is the lowest.
            if(q.cut && q.highWall>=40 && q.high<=2)
                move-=q.highWall-int(q.highWall*((q.high==1?.32f:.64f)+.06f*wander)+.5f);
            else if(q.cut && q.highWall>=18 && q.highWall<40 && q.high==1)
                move-=q.highWall-int(q.highWall*(.5f+.1f*wander)+.5f);
            else {
                const int back=q.cut?(q.highWall>=40?q.high-2:q.highWall>=18?q.high-1:q.high):q.high;
                const int step=(std::clamp)(q.highWall/6,2,5);
                move-=back==1?step:back==2?step/2:0;
            }
        }
        // Patch 770 (the player: "the ground being torn up in some areas randomly"): the next zone cannot see
        // this zone's walls, so a step or ledge fades out toward the zone's edge, three blocks a column,
        // instead of standing as a cliff along the zone line.
        const int reach=3*(std::min)((std::min)(x,255-x),(std::min)(y,255-y));
        move=(std::clamp)(move,-reach,reach);
        if(!move)continue;
        const int from=top[size_t(c)],to=from+move;
        if(to<=2)continue;
        setTop(w,zone,baseX+x,baseY+y,from,to);
        ++changed;
    }
    return changed;
}

}
