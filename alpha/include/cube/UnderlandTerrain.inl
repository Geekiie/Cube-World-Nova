// The floor's geological process and local growth. Lengths are world blocks. The height
// functions share a continuous watershed across an entire floor, including old region edges.
#include "cube/ChamberDesign.inl"
enum GroundWater : unsigned char {DryFloor,SpringWater,MudWater,Brine,Resin,HotRock,DeepWater,FrozenWater};
struct Underland {
    int look;
    Kind growth,secondGrowth;
    GroundWater water;
    float wavelength,bankWidth,relief;
    unsigned char foliage,height,spacing;
};
inline const Underland *underland(int look) {
    static constexpr Underland terrain[]={
        {0,RootTree,RootArch,SpringWater,98,17,19,0,15,32}, {4,Hanging,Stalagmite,SpringWater,82,8,23,0,17,37},
        {8,LanternReeds,ChalkShelf,SpringWater,138,23,12,2,12,34}, {9,GiantCap,Cap,SpringWater,93,13,17,1,19,34},
        {10,Stalagmite,Hanging,SpringWater,157,9,22,0,16,47}, {11,Hanging,RootArch,SpringWater,100,15,21,2,17,38},
        {12,Mangrove,RootArch,MudWater,120,26,23,2,19,29}, {13,Prisms,Ribcage,Resin,125,14,24,0,13,38},
        {17,TimberFrame,Gear,SpringWater,110,11,23,0,14,42}, {18,RootTree,CoralFan,DeepWater,150,32,19,2,18,44},
        {24,TimberFrame,RootTree,DryFloor,82,10,18,3,13,39}, {25,Hanging,WayArch,SpringWater,100,7,30,1,23,44},
        {26,GiantCap,RootArch,Resin,70,13,22,2,13,32}, {27,Prisms,Boulder,Brine,165,20,16,2,9,50},
        {28,RootArch,Hanging,DeepWater,109,19,24,0,16,43}, {33,RootArch,Mangrove,MudWater,85,13,23,0,23,30},
        {34,Prisms,Shard,SpringWater,118,9,28,0,22,33}, {35,WayArch,Coffin,SpringWater,95,14,20,1,14,41},
        {44,Boulder,Prisms,HotRock,123,14,29,3,19,40}, {45,Prisms,Hanging,FrozenWater,125,19,25,1,19,38},
        {47,WayArch,CoralFan,DeepWater,113,21,22,0,16,40}, {49,GiantCap,RootArch,SpringWater,142,10,30,1,28,33},
        {52,TimberFrame,Cart,DryFloor,100,11,23,0,17,43}, {53,Prisms,Boulder,DryFloor,128,14,22,3,13,47},
        {64,CoralFan,Prisms,Brine,110,20,19,0,17,31}, {65,Mangrove,Cap,MudWater,108,28,19,2,17,32},
        {67,WayArch,Boulder,SpringWater,150,15,28,0,18,45}, {68,WayArch,Ribcage,DryFloor,83,11,28,0,15,41},
        {71,Cobweb,RootArch,SpringWater,101,12,23,0,20,34}, {72,RootTree,RootArch,SpringWater,116,8,30,1,20,37},
        {76,Prisms,WayArch,SpringWater,140,10,30,0,24,36}, {77,Boulder,Prisms,HotRock,150,17,32,3,16,39},
        {78,Coffin,Ribcage,DryFloor,112,11,24,0,14,39}, {81,Ribcage,Boulder,DryFloor,145,14,30,0,22,36},
        {85,WayArch,RootTree,SpringWater,121,11,23,3,17,39}, {87,BookWall,WayArch,DryFloor,118,10,26,0,17,38},
        {95,Prisms,WayArch,FrozenWater,141,16,30,1,21,37}, {96,CoralFan,Ribcage,DeepWater,126,27,27,1,24,35},
        {98,Boulder,Prisms,DryFloor,152,12,30,3,18,47}, {99,Mangrove,RootArch,SpringWater,158,16,31,0,28,34}
    };
    for(const auto &v:terrain)if(v.look==look)return &v;
    return nullptr;
}
enum Habitat : unsigned char {HabitatWater=1,HabitatBank=2,HabitatRoots=4,HabitatCrevice=8,
                             HabitatFlight=16,HabitatDry=32,HabitatHaven=64};
inline unsigned habitatsAt(const Grid &G,int x,int y) {
    if(G.ecology.empty() || !G.inside(x,y))return 0;
    const int i=(y-G.y0)*G.w+x-G.x0;const auto &c=G.cells[i];
    if(!(c.flags&Open))return 0;
    unsigned h=(G.ecology[i]&127u)&~(HabitatWater|HabitatDry|HabitatFlight);
    h|=c.flags&Wet?HabitatWater:HabitatDry;
    if(c.roof-std::max<int>(c.ground,c.water)>=14)h|=HabitatFlight;
    return h;
}
#include "cube/UnderlandWater.inl"
struct Catchment {float valley,channel,branch,rim,radius,ridge,grain,fold,bench;};
inline float basinShape(const Underland &u,const Catchment &p) {
    const float b=p.valley,c=p.channel,l=p.branch,r=p.ridge,k=p.rim,e=p.radius,w=p.grain,f=p.fold,t=p.bench;
    switch(u.look) {
    case 0:return .55f*b+.45f*r+.28f*w;                                      // wooded foothills and stream terraces
    case 4:return .36f*b+.70f*f+.15f*k;                                     // fluted dripstone scarps
    case 8:return .32f*b+.74f*k-.20f*r;                                     // a necklace of sheltered firefly glades
    case 9:return .34f*b+.54f*ease(e)+.22f*w;                               // broad meadow crowns between low sloughs
    case 10:return .34f*b+.52f*t+.3f*f;                                     // gently dipping limestone bedding
    case 11:return .66f*b+.32f*std::min(c,l)+.32f*f;                        // incised stream under high hanging shelves
    case 12:return .64f*std::min(b,l)+.35f*r+.19f*w;                        // braided mud sloughs between root-covered hummocks
    case 13:return .38f*b+.52f*t+.30f*k;                                    // resin terraces over sheltered fossil washes
    case 17:return .19f*b+.63f*t+.30f*ease(r);                               // stepped foundry yards over the millrace
    case 18:return .78f*std::min(b,e)+.19f*r+.12f*w;                         // coalescing drowned basins
    case 24:return .35f*l+.41f*t+.32f*r;                                    // high dry warrens above braided ravines
    case 25:return .17f*b+.75f*ease(r)+.25f*f;                               // tall roost bluffs and a recessed valley
    case 26:return .37f*b+.85f*k-.16f*r;                                     // rimmed brood depressions and honey cuts
    case 27:return .72f*ease(e*1.4f)+.18f*t+.12f*w;                          // level salt pans with raised rims
    case 28:return .84f*std::min(c,l)+.20f*t+.12f*w;                         // joined tributaries with elongated islands
    case 33:return .40f*b+.51f*f+.28f*r;                                    // intertwined high root ridges
    case 34:return .24f*b+.9f*k+.20f*w;                                     // ring geodes, broken into crystal bowls
    case 35:return .35f*l+.49f*t+.28f*f;                                    // drowned crypt shelves and cut channels
    case 44:return .63f*std::min(c,l)+.49f*r+.17f*w;                         // basalt lobes separated by lava streams
    case 45:return .49f*b+.43f*f+.27f*w;                                    // folded glacial moraines and long frozen troughs
    case 47:return .51f*std::min(c,l)+.62f*t;                                // flooded avenues below stepped stone courts
    case 49:return .28f*b+.46f*r+.40f*ease(e);                               // lofty dry spore isles under a high cap forest
    case 52:return .31f*c+.65f*t+.29f*r;                                     // spoil terraces cut by inclined adits
    case 53:return .12f*b+.69f*f+.28f*w;                                    // parallel broken glass dunes
    case 64:return .51f*b+.54f*k+.12f*f;                                    // reef-ring lagoons with emergent coral shelves
    case 65:return .71f*std::min(b,e)+.28f*r+.13f*w;                         // blackwater peat pools and rounded hummocks
    case 67:return .38f*b+.67f*t+.24f*r;                                    // long stepped bluffs above the river
    case 68:return .18f*b+.58f*t+.62f*std::min(c,l);                         // intersecting channels between high labyrinth tables
    case 71:return .49f*c+.42f*r+.24f*f;                                     // long silk-spanned fissures
    case 72:return .36f*b+.71f*ease(r)+.32f*k;                               // dry stone islands with deep saddles
    case 76:return .21f*b+.61f*f+.43f*r;                                    // steep planar crystal fins and high galleries
    case 77:return .23f*c+.94f*k+.36f*r;                                     // magma craters with radial overflows
    case 78:return .20f*b+.63f*t+.37f*k;                                    // raised necropolis terraces around sunken graves
    case 81:return .21f*l+.65f*f+.37f*k;                                     // long ribbed escarpments in a grave basin
    case 85:return .27f*b+.49f*k+.46f*t;                                    // hemicycle courts above a dark moat
    case 87:return .14f*c+.74f*t+.27f*f;                                     // tiered stacks cut into an inclined rock shelf
    case 95:return .20f*l+.64f*t+.43f*f;                                     // parallel ice ramparts and glacier-cut troughs
    case 96:return .70f*std::min(c,l)+.43f*k+.19f*r;                          // branching deep trenches bounded by reef walls
    case 98:return .16f*c+.97f*k+.34f*w;                                     // high impact rims and dished crater floors
    default:return .26f*b+.46f*f+.49f*r;                                    // giant buttress ridges and water between roots
    }
}
#include "cube/CavernCountryForms.inl"
// Patch 701 (the player, twice: "The water generation for the caves is still super messy"): one still surface to a pool.
// A chamber's pool was cut cell by cell, each at its own ground's height, so on ground that falls away (the long
// descent toward the den, a bowl's rim) one pool stood in strips at many levels, a block apart, with banks two and
// three blocks over the water. Each connected pool (water, a lava bed or an ice sheet alike) now takes the level of
// its lowest part: the cells that lay more than a block higher go back to dry ground, what is left lies flat, its
// bed slopes from one block at the shore to three in the middle, and the made ground round it comes down to a
// block over the surface (and up to it where it lay lower), so the shore is a step and never a wall of water or a
// pit. Only cells this pass made are altered; the designed hollows and saved fixtures bound the level instead.
// Patch 705: ground this pass raises takes its roof up with it. A bank brought up to a pool's level, or a pool's
// bed dried out at the surface, kept the roof of the hollow it had been, so a few cells a floor were left with
// their roof at or under their own ground: a plug of rock in the open cave, and (found by the patch 704 bounds
// check, CavernLandscapeRender.inl roof cap) blocks asked for under the column's foot.
inline void levelPools(Grid &G,const std::vector<unsigned char> &made) {
    const int W=G.w,H=G.h,N=W*H;
    auto kindOf=[&](int i)->int {
        const auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&Open))return 0;
        if((c.flags&Wet) && c.water>c.ground)return 1;
        const int material=c.deco&DecoMaterial;
        if(material==DecoLava && G.landCover[std::size_t(i)]==5)return 2;
        if(material==DecoIceSheet && G.landCover[std::size_t(i)]==6)return 3;
        return 0;
    };
    auto levelOf=[&](int i,int kind){const auto &c=G.cells[std::size_t(i)];return kind==1?int(c.water):int(c.ground);};
    auto dryOut=[&](int i,int kind) {
        auto &c=G.cells[std::size_t(i)];
        if(kind==1) {
            c.ground=c.water;c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);G.landCover[std::size_t(i)]=3;
            c.roof=static_cast<signed char>(std::max<int>(c.roof,std::min(127,int(c.ground)+12)));
        }
        else {c.deco=0;c.under=-128;G.landCover[std::size_t(i)]=1;}
    };
    std::vector<unsigned char> seen(std::size_t(N),0);
    std::vector<int> pool,rim,depth(std::size_t(N),0);
    const int around[4]={1,-1,W,-W};
    auto beside=[&](int i,int d){const int j=i+d;return j>=0 && j<N && std::abs(j%W-i%W)<=1;};
    // The older lakes the chambers were laid over are left as points, wedges and slivers where a chamber wall or a
    // region's edge cut them. Water that is not a saved fixture, a designed pool or a wonder's loses its points
    // (a wet cell with three wet neighbours of eight or fewer, five rounds) and any body under forty cells.
    auto loose=[&](int i) {
        const auto &c=G.cells[std::size_t(i)];
        if(made[std::size_t(i)])return true;
        if((c.flags&(Kept|Lair|Pad|Tunnel)) || (c.more&(Town|Camp|Ferry|Street|Haven)) || c.under!=-128)return false;
        if(G.art[std::size_t(i)]&(ArtPool|ArtSeal|ArtLow|ArtHidden))return false;
        return wonderAt(G,G.x0+i%W,G.y0+i/W,2)<0;
    };
    for(int round=0;round<5;++round) {
        pool.clear();
        for(int i=W+1;i<N-W-1;++i) {
            if(kindOf(i)!=1 || !loose(i))continue;
            int wet=0;
            for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if((dx || dy) && kindOf(i+dy*W+dx)==1)++wet;
            if(wet<=3)pool.push_back(i);
        }
        if(pool.empty())break;
        for(int i:pool)dryOut(i,1);
    }
    for(int start=W+1;start<N-W-1;++start) {
        if(seen[std::size_t(start)] || kindOf(start)!=1)continue;
        pool.assign(1,start);seen[std::size_t(start)]=1;
        bool free=true;
        for(std::size_t q=0;q<pool.size();++q) {
            const int i=pool[q];
            if(!loose(i))free=false;
            for(int d:around)if(beside(i,d) && !seen[std::size_t(i+d)] && kindOf(i+d)==1){seen[std::size_t(i+d)]=1;pool.push_back(i+d);}
        }
        if(free && pool.size()<40)for(int i:pool)dryOut(i,1);
    }
    std::fill(seen.begin(),seen.end(),static_cast<unsigned char>(0));
    for(int start=0;start<N;++start) {
        if(seen[std::size_t(start)] || !made[std::size_t(start)])continue;
        const int kind=kindOf(start);
        if(!kind)continue;
        pool.assign(1,start);seen[std::size_t(start)]=1;
        int level=127;bool designed=false;
        for(std::size_t q=0;q<pool.size();++q) {
            const int i=pool[q];
            level=std::min(level,levelOf(i,kind));
            if(!made[std::size_t(i)])designed=true;
            for(int d:around) {
                if(!beside(i,d))continue;
                const int j=i+d;
                if(kindOf(j)==kind){if(!seen[std::size_t(j)]){seen[std::size_t(j)]=1;pool.push_back(j);}continue;}
                // land this pass may not move: the surface cannot stand over it
                const auto &b=G.cells[std::size_t(j)];
                if(kind==1 && (b.flags&Open) && !made[std::size_t(j)] && !kindOf(j))level=std::min(level,int(b.ground));
            }
        }
        // what lay higher than the level goes back to ground; a puddle that leaves is dried whole
        int left=0;
        for(int i:pool)if(made[std::size_t(i)] && levelOf(i,kind)<=level+1)++left;
        const bool keep=designed || left>=14;
        for(int i:pool) {
            if(!made[std::size_t(i)])continue;
            if(!keep || levelOf(i,kind)>level+1){dryOut(i,kind);depth[std::size_t(i)]=-1;}
        }
        if(!keep)continue;
        // shore distance inward (1 at the edge), for the bed
        rim.clear();
        for(int i:pool) {
            if(depth[std::size_t(i)]<0)continue;
            bool edge=false;
            for(int d:around)if(!beside(i,d) || kindOf(i+d)!=kind){edge=true;break;}
            depth[std::size_t(i)]=edge?1:0;
            if(edge)rim.push_back(i);
        }
        for(std::size_t q=0;q<rim.size();++q) {
            const int i=rim[q];
            for(int d:around) {
                if(!beside(i,d))continue;
                const int j=i+d;
                if(kindOf(j)!=kind || depth[std::size_t(j)]!=0)continue;
                depth[std::size_t(j)]=depth[std::size_t(i)]+1;rim.push_back(j);
            }
        }
        for(int i:pool) {
            if(depth[std::size_t(i)]<=0 || !made[std::size_t(i)])continue;
            auto &c=G.cells[std::size_t(i)];
            const int y=G.y0+i/W,deepest=-landDescent(G,y)-10;
            if(kind==1) {
                const int under=depth[std::size_t(i)]<=1?1:depth[std::size_t(i)]<=4?2:3;
                c.water=static_cast<signed char>(level);
                c.ground=static_cast<signed char>(std::min(level-1,std::max(level-under,deepest)));
            } else {
                c.ground=static_cast<signed char>(level);
                if(kind==3)c.under=static_cast<signed char>(level-2);
            }
            c.roof=static_cast<signed char>(std::max<int>(c.roof,level+12));
        }
        // the made ground beside it: never under the surface, a block over it at the edge, easing up behind
        rim.clear();
        for(int i:pool)if(depth[std::size_t(i)]==1)rim.push_back(i);
        for(int ring=1;ring<=3;++ring) {
            std::vector<int> next;
            for(int i:rim)for(int d:around) {
                if(!beside(i,d))continue;
                const int j=i+d;
                auto &b=G.cells[std::size_t(j)];
                if(!(b.flags&Open) || kindOf(j) || depth[std::size_t(j)]>0 || depth[std::size_t(j)]<=-10)continue;
                depth[std::size_t(j)]=-10-ring;next.push_back(j);
                if(!made[std::size_t(j)] || (b.flags&(Kept|Lair|Pad)) || b.under!=-128)continue;
                const int most=level+(kind==1?ring:ring-1),least=kind==1?level:level-1;
                if(b.ground>most)b.ground=static_cast<signed char>(most);
                if(ring==1 && b.ground<least) {
                    b.ground=static_cast<signed char>(least);
                    b.roof=static_cast<signed char>(std::max<int>(b.roof,std::min(127,least+12)));
                }
                if(G.landCover[std::size_t(j)]==1 && ring==1 && kind==1)G.landCover[std::size_t(j)]=3;
            }
            rim.swap(next);
        }
        for(int i:pool)if(depth[std::size_t(i)]<0)depth[std::size_t(i)]=0;
    }
}
// Patch 701 (the player: "You're doing too much verticallity still in dungeons ... sharp peak mini hills I gotta keep going
// up and down, and it's really annoying to walk around"): the designed land comes down toward its floor's datum.
// On the offline floor maps a third to over half of a floor's dry ground had four or more blocks of rise within
// eight blocks: the overlook mounds of nine and thirteen, the sunk regions of six and ten, the layouts' terraces,
// knolls and gorges. Each column's height over the datum (the floor's shared descent) keeps Share of itself, so a
// hill of ten is one of four and a three-block riser a single step. The saved fixtures, the stair, towns, camps, the
// den, caches, hidden rooms and the wonders keep their exact ground and the land eases into them over ten blocks.
// A pool, a lava bed, an ice sheet or an enrolled chamber's floor moves as one level, and a bridge left under three
// blocks over its drop becomes a causeway. Roofs keep their headroom.
inline void easeRelief(Grid &G,const std::vector<float> &reserved,const std::vector<float> &secret) {
    constexpr float Share=.42f;
    const int W=G.w,H=G.h,N=W*H;
    std::vector<float> hold(std::size_t(N),1e5f);
    for(int i=0;i<N;++i) {
        const int k=i%W,j=i/W;
        if(k<3 || j<3 || k>=W-3 || j>=H-3 || reserved[std::size_t(i)]<=1.f || secret[std::size_t(i)]<=6.f ||
           ((G.cells[std::size_t(i)].flags&Open) && wonderAt(G,G.x0+k,G.y0+j,2)>=0))hold[std::size_t(i)]=0.f;
    }
    chamfer(hold,W,H);
    auto share=[&](int i){return 1.f-(1.f-Share)*ease((hold[std::size_t(i)]-1.f)/10.f);};
    auto moved=[&](int level,int i) {
        const int datum=-landDescent(G,G.y0+i/W);
        return datum+int(std::lround(float(level-datum)*share(i)));
    };
    // What moves as one level: 1 standing water, 2 a lava bed, 3 an ice sheet, 4 an enrolled chamber's floor.
    auto classOf=[&](int i)->int {
        const auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&Open))return 0;
        if(c.water!=-128 && (c.water>c.ground || (c.under!=-128 && c.water>c.under)))return 1;
        const int material=c.deco&DecoMaterial;
        if(material==DecoLava)return 2;
        if(material==DecoIceSheet)return 3;
        if((c.flags&Pad) && c.under==-128)return 4;
        return 0;
    };
    auto levelOf=[&](int i,int kind){const auto &c=G.cells[std::size_t(i)];return kind==1?int(c.water):int(c.ground);};
    auto fits=[](int v){return static_cast<signed char>(std::clamp(v,-127,127));};
    std::vector<signed char> plate(std::size_t(N),-128);
    std::vector<unsigned char> seen(std::size_t(N),0);
    std::vector<int> body;
    const int around[4]={1,-1,W,-W};
    auto beside=[&](int i,int d){const int j=i+d;return j>=0 && j<N && std::abs(j%W-i%W)<=1;};
    for(int start=0;start<N;++start) {
        if(seen[std::size_t(start)])continue;
        const int kind=classOf(start);
        if(!kind)continue;
        const int level=levelOf(start,kind);
        body.assign(1,start);seen[std::size_t(start)]=1;
        int lead=start,cap=127;float most=share(start);
        for(std::size_t q=0;q<body.size();++q) {
            const int i=body[q];
            if(share(i)>most){most=share(i);lead=i;}
            for(int d:around) {
                if(!beside(i,d))continue;
                const int j=i+d,other=classOf(j);
                if(other==kind && levelOf(j,kind)==level){if(!seen[std::size_t(j)]){seen[std::size_t(j)]=1;body.push_back(j);}continue;}
                // a bank that keeps its ground stays over the level
                const auto &b=G.cells[std::size_t(j)];
                if(kind!=4 && !other && (b.flags&Open) && hold[std::size_t(j)]<=1.f && b.ground>=level)cap=std::min(cap,int(b.ground));
            }
        }
        const int next=std::min(moved(level,lead),std::max(cap,std::min(level,moved(level,lead))));
        for(int i:body)plate[std::size_t(i)]=fits(next);
    }
    for(int i=0;i<N;++i) {
        auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&Open) || hold[std::size_t(i)]<=1.f)continue;
        const int kind=classOf(i);
        const bool flooded=kind==1 && c.water>c.ground;
        const int before=flooded?c.water:c.ground;
        int ground=moved(c.ground,i),under=c.under!=-128?moved(c.under,i):-128;
        if(kind==1) {
            const int level=plate[std::size_t(i)];
            if(flooded) {
                ground=level-std::max(1,int(std::lround(float(c.water-c.ground)*share(i))));
                if(under!=-128 && under>=ground)under=-128;
            } else {   // a deck over the water
                ground=std::max(ground,level+1);
                if(under!=-128)under=std::min(under,level-1);
            }
            c.water=static_cast<signed char>(level);
        } else if(kind==2 || kind==3 || kind==4) {
            ground=plate[std::size_t(i)];
            if(c.under!=-128)under=ground-std::max(1,int(c.ground)-int(c.under));   // an ice sheet keeps its thickness
        } else {
            if(c.water!=-128 && c.water>=ground){c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);}
            if(under!=-128 && ground-under<3) {   // too low for a bridge: a causeway
                under=-128;
                if((c.deco&DecoMaterial)>=DecoPlanks)c.deco=0;
            }
        }
        const int after=flooded?c.water:ground;
        c.roof=fits(int(c.roof)+after-before);
        c.ground=fits(ground);c.under=under==-128?static_cast<signed char>(-128):fits(under);
    }
    // No bank that moved lies under the level beside it.
    for(int i=0;i<N;++i) {
        const int kind=classOf(i);
        if(kind<1 || kind>3)continue;
        const auto &c=G.cells[std::size_t(i)];
        if(kind==1 && c.water<=c.ground)continue;
        const int level=levelOf(i,kind);
        for(int d:around) {
            if(!beside(i,d))continue;
            const int j=i+d;
            auto &b=G.cells[std::size_t(j)];
            if(!(b.flags&Open) || hold[std::size_t(j)]<=1.f || classOf(j) || b.ground>=level)continue;
            b.roof=fits(int(b.roof)+level-int(b.ground));b.ground=fits(level);
        }
    }
}
// Patch 701 (the player: "The ground is still super messy too. It looks like random generation. It's so obvious."): no
// single block stands out of the ground or lies sunk in it, and no one-block-wide ridge or groove crosses it. A dry
// natural cell that is higher than three of its four neighbours (or than both neighbours along a line) comes down
// to the highest of them, and the reverse for a pit or groove; three rounds. Fixtures, decks, paving and water are
// left alone.
inline void smoothSpeckle(Grid &G,const std::vector<float> &reserved,const std::vector<float> &secret) {
    const int W=G.w,H=G.h;
    auto loose=[&](int i) {
        const auto &c=G.cells[std::size_t(i)];
        return (c.flags&Open) && !(c.flags&(Kept|Lair|Pad|Tunnel|Wet)) && !(c.more&(Town|Camp|Haven|Ferry|Street)) &&
               c.under==-128 && c.water==-128 && (c.deco&DecoMaterial)==DecoNone && reserved[std::size_t(i)]>1.f &&
               secret[std::size_t(i)]>6.f;
    };
    for(int round=0;round<3;++round) {
        int changed=0;
        for(int j=1;j<H-1;++j)for(int k=1;k<W-1;++k) {
            const int i=j*W+k;
            if(!loose(i))continue;
            auto &c=G.cells[std::size_t(i)];
            const int at=c.ground;
            int foot[4];bool open[4];
            const int around[4]={1,-1,W,-W};
            int lower=0,higher=0,top=-128,bottom=127;
            for(int n=0;n<4;++n) {
                const auto &b=G.cells[std::size_t(i+around[n])];
                open[n]=(b.flags&Open)!=0;
                foot[n]=open[n]?((b.flags&Wet) && b.water>b.ground?int(b.water):int(b.ground)):at;
                if(!open[n])continue;
                if(foot[n]<at){++lower;top=std::max(top,foot[n]);}
                else if(foot[n]>at){++higher;bottom=std::min(bottom,foot[n]);}
            }
            int next=at;
            if(lower>=3)next=top;
            else if(higher>=3)next=bottom;
            else if(open[0] && open[1] && foot[0]<at && foot[1]<at)next=std::max(foot[0],foot[1]);
            else if(open[2] && open[3] && foot[2]<at && foot[3]<at)next=std::max(foot[2],foot[3]);
            else if(open[0] && open[1] && foot[0]>at && foot[1]>at)next=std::min(foot[0],foot[1]);
            else if(open[2] && open[3] && foot[2]>at && foot[3]>at)next=std::min(foot[2],foot[3]);
            if(next==at || int(c.roof)-next<8)continue;
            c.ground=static_cast<signed char>(next);++changed;
        }
        if(!changed)break;
    }
}
// Grade a continuous land over the old enrollment plan. Existing fixture slots, stocks,
// spawns and stable ledgers have already been enrolled. Never change the order of rand().
inline void shapeUnderland(Grid &G,const Plan &p) {
    const Underland *profile=underland(G.look);
    if(!profile || G.scar || !p.landscape || G.art.empty())return;
    const auto &u=*profile;
    const auto &section=countrySection(G.look);
    const int W=G.w,H=G.h,N=W*H;
    auto id=[&](int x,int y){return (y-G.y0)*W+x-G.x0;};
    std::vector<float> reserved(N,1e5f),secret(N,1e5f),waterDist(N,1e5f),ways(N,1e5f);
    // Protect the original stair sleeves, settlements, end arena and every saved cache.
    // Inside the boundary keep the old terrain. A broad transition joins it to the new land.
    for(int i=0;i<N;++i) {
        const int x=G.x0+i%W,y=G.y0+i/W;const auto &c=G.cells[i];
        G.art[i]&=static_cast<unsigned char>(~(ArtWaymark|ArtPool));
        const int stair=grand_stair::along(G.north,y);
        const bool stairWall=(G.top && (grand_stair::underTower(x,stair) ||
            (grand_stair::band(x,stair) && (std::abs(x)<=grand_stair::Half || stair<grand_stair::Foot-26)))) ||
            (G.linked && !G.top && std::abs(x)<=link_stair::LegOut+3 && stair<grand_stair::Foot) ||   // patch 712
            // the rock past a linked floor's arena, which holds the keeper's doors and the way down
            (G.linked && stair>=grand_stair::along(G.north,G.lairY)+G.lairR+4);
        const bool sleeve=!G.top && !G.linked && (originalShaft(x,y) || box(x,y,-49,36,9,7));
        if((c.more&(Haven|Town|Camp|Ferry)) || (c.flags&(Kept|Lair)) || stairWall || sleeve)reserved[i]=0;
        if(G.art[i]&(ArtLow|ArtHidden|ArtSeal))secret[i]=0;
        if(!G.lanes.empty() && G.lanes[i] && c.flags&Open)ways[i]=0;
    }
    auto reserve=[&](int x,int y,int r){
        for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)
            if(dx*dx+dy*dy<=r*r && G.inside(x+dx,y+dy))reserved[id(x+dx,y+dy)]=0;
    };
    for(const auto &s:G.spots) {
        if(s.kind==ReturnGate)reserve(s.x,s.y,s.owner+7);
        else if(s.kind!=Post && s.kind!=Nest)reserve(s.x,s.y,s.kind==Cache || s.kind==BonusCache?8:5);
    }
    for(const auto &m:G.marks)if(m.kind>=House && m.kind<=Fire && m.kind!=LampPost)reserve(m.x,m.y,std::max<int>(m.radius,m.stalk)+3);
    chamfer(reserved,W,H);chamfer(secret,W,H);chamfer(ways,W,H);
    G.landCover.assign(N,0);G.ecology.assign(N,0);
    easeRelief(G,reserved,secret);
    auto sample=[&](unsigned seed,float scale) {
        return Sampler(seed,float(G.x0)/scale,float(G.x0+W)/scale,float(G.y0)/scale,float(G.y0+H)/scale);
    };
    const unsigned key=hash(G.seed^0xac71dfu,G.look,1);
    auto rough=sample(key,35.f),sweep=sample(key^0x227u,110.f);
    const float phase=float(key%1024)*.006136f,phase2=float((key>>13)%1024)*.006136f;
    const float sx=float(W)*.49f,sy=float(H)*.49f,cy=float(G.y0)+float(H)*.5f;
    const int arrivalX=(p.top || G.linked)?0:-49,arrivalY=(p.top || G.linked)?grand_stair::yAt(G.north,grand_stair::Foot+4):36;
    const float journey=std::max(1.f,std::fabs(float(G.lairY-arrivalY))),direction=G.lairY<arrivalY?-1.f:1.f;
    std::vector<float> spine(N,1e5f);
    int previousX=arrivalX;
    for(int step=0;step<=int(journey);++step){
        const int y=arrivalY+int(direction)*step,x=int(std::lround(countrySpine(G,section,step/journey)));
        for(int u=std::min(previousX,x);u<=std::max(previousX,x);++u)if(G.inside(u,y))spine[id(u,y)]=0.f;
        previousX=x;
    }
    chamfer(spine,W,H);
    const auto style=chamberDesign(G.look);
    // Keep the protected sockets of the route and carve a floor-specific network around them.
    std::vector<float> chamber;
    std::vector<float> nearGround,nearDistance;
    {
        chamber.assign(N,9.f);
        const float scale=std::clamp(u.wavelength/112.f,.8f,1.3f);
        constexpr int Cell64=64;
        const unsigned cs=hash(G.seed^0x67c0u,G.look,G.depth);
        const int ci0=(G.x0+4096)/Cell64-1,ci1=(G.x0+W+4096)/Cell64+1,cj0=(G.y0+4096)/Cell64-1,cj1=(G.y0+H+4096)/Cell64+1;
        const int cw=ci1-ci0+1,ch=cj1-cj0+1;
        struct Room {float x,y,r;bool on;};
        std::vector<Room> rooms(std::size_t(cw*ch));
        for(int cj=cj0;cj<=cj1;++cj)for(int ci=ci0;ci<=ci1;++ci) {
            const unsigned h=hash(cs,ci,cj);
            Room &q=rooms[std::size_t((cj-cj0)*cw+(ci-ci0))];
            q.on=h%100u>=20u;
            q.x=float(ci*Cell64-4096+Cell64/2)+float(int((h>>8)%39u)-19);
            q.y=float(cj*Cell64-4096+Cell64/2)+float(int((h>>14)%39u)-19);
            q.r=(16.f+float((h>>20)%15u))*scale;
        }
        auto stampDisc=[&](float cx,float cy,float r,bool hall=false){
            const float aspect=hall?style.aspect*.01f:1.f;
            const int R=int(std::ceil(r*(hall?1.8f:1.f)))+1;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                const int x=int(std::lround(cx))+dx,y=int(std::lround(cy))+dy;
                if(!G.inside(x,y))continue;
                const float d=hall?roomRadius(style.form,dx/(aspect*r),dy/r):std::sqrt(float(dx*dx+dy*dy))/r;
                float &f=chamber[std::size_t(id(x,y))];f=std::min(f,d);
            }
        };
        for(const auto &q:rooms)if(q.on)stampDisc(q.x,q.y,q.r,true);
        // Passes to the neighbour east and north (and now and then the diagonal), most of them kept.
        for(int cj=cj0;cj<=cj1;++cj)for(int ci=ci0;ci<=ci1;++ci) {
            const Room &a=rooms[std::size_t((cj-cj0)*cw+(ci-ci0))];
            if(!a.on)continue;
            const int link[3][2]={{1,0},{0,1},{1,1}};
            for(int l=0;l<3;++l) {
                const int ni=ci+link[l][0],nj=cj+link[l][1];
                if(ni>ci1 || nj>cj1)continue;
                const Room &b=rooms[std::size_t((nj-cj0)*cw+(ni-ci0))];
                const unsigned h=hash(cs^0x51u*unsigned(l+1),ci,cj);
                if(!b.on || h%100u>=unsigned(l==2?style.diagonal:style.link))continue;
                const float half=style.half+float(h>>9&1u);
                const float len=std::hypot(b.x-a.x,b.y-a.y);
                // A pass bows a little to one side, a disc of its half width every block along it.
                const float bow=(float(int(h>>12&15u))-7.5f)*style.bend/7.5f;
                for(float t=0.f;t<=len;t+=1.f) {
                    const float u2=t/std::max(1.f,len),side=std::sin(u2*3.14159f)*bow;
                    const float px=a.x+(b.x-a.x)*u2-(b.y-a.y)/std::max(1.f,len)*side;
                    const float py=a.y+(b.y-a.y)*u2+(b.x-a.x)/std::max(1.f,len)*side;
                    stampDisc(px,py,half);
                }
            }
        }
        // The designed ground each new cell meets: the nearest open footing (its water's top where it is wet).
        nearGround.assign(N,0.f);nearDistance.assign(N,1e5f);
        std::vector<int> queue;
        for(int i=0;i<N;++i)if(G.cells[i].flags&Open){
            const auto &c=G.cells[i];
            nearGround[i]=float(c.water>c.ground?c.water:c.ground);nearDistance[i]=0.f;queue.push_back(i);
        }
        for(std::size_t q=0;q<queue.size();++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:nb) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(nearDistance[j]<=nearDistance[i]+1.f)continue;
                nearDistance[j]=nearDistance[i]+1.f;nearGround[j]=nearGround[i];queue.push_back(j);
            }
        }
    }
    // Patch 713 (the player, 2026-12-08: "Make sure that the boss isn't always just a straight path from the entrance to
    // the boss. The layouts are too consistent"): a linked floor's main way swings from side to side, but the
    // chamber country opened between its stretches let a walker cut straight across them to the keeper. Each cell
    // takes the nearest point of the way (the arena counts as its end), and rock is kept where the country would
    // join two stretches that lie far apart along the way (120 to 220 blocks of walking, by the floor's seed, so some
    // floors wind tightly and others keep more loops). The country still widens every stretch and rounds its bends.
    std::vector<float> divide;
    if(G.linked && G.trunk.size()>60) {
        std::vector<float> reach(N,1e5f);std::vector<int> along(N,-1);
        const int last=int(G.trunk.size())-1,apart=120+int(hash(G.seed^0x713du,G.look,G.depth)%101u);
        for(int q=0;q<=last;++q){
            const int x=G.trunk[std::size_t(q)][0],y=G.trunk[std::size_t(q)][1];
            if(G.inside(x,y)){reach[id(x,y)]=0.f;along[id(x,y)]=q;}
        }
        for(int dy=-G.lairR;dy<=G.lairR;++dy)for(int dx=-G.lairR;dx<=G.lairR;++dx)
            if(dx*dx+dy*dy<=G.lairR*G.lairR && G.inside(G.lairX+dx,G.lairY+dy)){reach[id(G.lairX+dx,G.lairY+dy)]=0.f;along[id(G.lairX+dx,G.lairY+dy)]=last;}
        auto relax=[&](int i,int j,float step){if(reach[j]+step<reach[i]){reach[i]=reach[j]+step;along[i]=along[j];}};
        for(int j=0;j<H;++j)for(int k=0;k<W;++k) {
            const int i=j*W+k;
            if(k>0)relax(i,i-1,1.f);
            if(j>0){relax(i,i-W,1.f);if(k>0)relax(i,i-W-1,1.41421f);if(k+1<W)relax(i,i-W+1,1.41421f);}
        }
        for(int j=H-1;j>=0;--j)for(int k=W-1;k>=0;--k) {
            const int i=j*W+k;
            if(k+1<W)relax(i,i+1,1.f);
            if(j+1<H){relax(i,i+W,1.f);if(k+1<W)relax(i,i+W+1,1.41421f);if(k>0)relax(i,i+W-1,1.41421f);}
        }
        divide.assign(N,1e5f);
        for(int j=0;j<H-1;++j)for(int k=0;k<W-1;++k) {
            const int i=j*W+k;
            if(along[i]<0)continue;
            for(int d:{1,W})if(along[i+d]>=0 && std::abs(along[i]-along[i+d])>apart){divide[i]=0.f;divide[i+d]=0.f;}
        }
        chamfer(divide,W,H);
    }
    std::vector<unsigned char> made(std::size_t(N),0);   // the cells this pass opens (levelPools moves only these)
    std::vector<std::pair<int,Cell>> rock;               // patch 713: what each made cell was, for the pockets below
    for(int j=3;j<H-3;++j)for(int k=3;k<W-3;++k) {
        const int i=j*W+k,x=G.x0+k,y=G.y0+j;auto &c=G.cells[i];
        if(reserved[i]<=1.f || secret[i]<=6.f)continue;
        const float noise=rough.at(x/35.f,y/35.f),warp=sweep.at(x/110.f,y/110.f);
        const bool wasOpen=(c.flags&Open)!=0;
        const float ry=(y-cy)/sy;
        const float rx=(x/sx)-.085f*std::sin(ry*6.f+phase);
        const float rimShape=.99f+.10f*warp+.042f*std::sin((rx-ry)*10.f+phase2);
        const float outline=std::sqrt(rx*rx+ry*ry);
        if(wasOpen) {   // the designed way, its regions and side caves keep their own floor
            if((c.flags&Wet) && c.water>c.ground && u.water!=SpringWater && u.water!=MudWater && u.water!=DeepWater &&
               u.water!=Brine && u.water!=Resin) {   // this floor's own liquid in the designed hollows too
                const int level=c.water;c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);
                if(u.water==HotRock){c.ground=static_cast<signed char>(level);c.deco=DecoLava;G.landCover[i]=5;}
                else if(u.water==FrozenWater){c.under=c.ground;c.ground=static_cast<signed char>(level);c.deco=DecoIceSheet;G.landCover[i]=6;}
                else G.landCover[i]=1;
            } else G.landCover[i]=(c.flags&Wet)?2:1;
            G.art[i]&=static_cast<unsigned char>(ArtRoute|ArtSide|ArtChamber);
            continue;
        }
        const float inside=chamber[i]-style.erosion*(.024f*noise+.009f*warp);
        if(inside>=1.f || outline>rimShape || secret[i]<10.f || reserved[i]<2.f)continue;
        if(!divide.empty() && divide[i]<5.f)continue;
        const int datum=-landDescent(G,y),bottom=datum-9,top=datum+(p.top?landToe-16:landPitch-10);
        const float r=std::clamp(inside,0.f,1.f);
        const float grade=roomGrade(style.form,r,noise);
        const float bowl=datum-2.f+style.rise*grade+.45f*warp;
        const float meet=nearDistance[i]<1e4f?nearGround[i]:bowl;
        const float surface=meet+(bowl-meet)*ease(nearDistance[i]/27.f)*ease(ways[i]/12.f);
        int ground=std::clamp(int(std::lround(surface)),bottom,top-14);
        const int head=std::max(15,int(std::lround(style.vault-style.arch*r*r+style.erosion*noise)));
        const int roof=std::clamp(ground+head,ground+12,top);
        if(!divide.empty())rock.push_back({i,c});
        c=Cell{};made[std::size_t(i)]=1;
        c.flags=Open;c.biome=static_cast<unsigned char>(p.theme);
        const float wetness=u.water==MudWater?-.06f:(u.water==DeepWater || u.water==Brine)?-.04f:
                            u.water==HotRock?-.24f:u.water==FrozenWater?-.12f:-.18f;
        const bool pool=u.water!=DryFloor && r<(style.form==Outline::Ribbon?.34f:style.form==Outline::Hollow?.42f:.50f) &&
                        noise<wetness && nearDistance[i]>16.f && ways[i]>12.f;
        if(pool) {
            const int liquid=std::min(ground,datum-3);
            if(u.water==HotRock){ground=liquid;c.deco=DecoLava;G.landCover[i]=5;}
            else if(u.water==FrozenWater){c.under=static_cast<signed char>(liquid-2);ground=liquid;c.deco=DecoIceSheet;G.landCover[i]=6;}
            else {ground=liquid-2;c.water=static_cast<signed char>(liquid);c.flags|=Wet;waterDist[i]=0;G.landCover[i]=2;}
        } else if(inside<.34f && ways[i]>3.f &&
                  (u.look==17 || u.look==47 || u.look==68 || u.look==78 || u.look==85 || u.look==87)) {
            c.deco=DecoPaving;G.landCover[i]=8;   // a paved court at the chamber's heart
        } else G.landCover[i]=inside>.8f?4:1;
        c.ground=static_cast<signed char>(ground);c.roof=static_cast<signed char>(std::max(roof,ground+12));
        G.art[i]&=static_cast<unsigned char>(ArtRoute|ArtSide|ArtChamber);
    }
    if(!rock.empty()) {
        // Country the kept rock cut off from every designed cell is rock again (no sealed pockets of beasts).
        std::vector<unsigned char> joined(std::size_t(N),0);std::vector<int> walk;
        for(int i=0;i<N;++i)if((G.cells[i].flags&Open) && !made[std::size_t(i)]){joined[std::size_t(i)]=1;walk.push_back(i);}
        for(std::size_t n=0;n<walk.size();++n) {
            const int i=walk[n];
            for(int d:{1,-1,W,-W}) {
                const int j=i+d;
                if(j<0 || j>=N || std::abs(j%W-i%W)>1 || joined[std::size_t(j)] || !made[std::size_t(j)])continue;
                joined[std::size_t(j)]=1;walk.push_back(j);
            }
        }
        for(const auto &was:rock)if(!joined[std::size_t(was.first)]) {
            G.cells[was.first]=was.second;made[std::size_t(was.first)]=0;G.landCover[was.first]=0;
        }
    }
    settleCountry(G,secret,spine);
    levelPools(G,made);
    smoothSpeckle(G,reserved,secret);
    // Grade dry approaches against their neighbours in simultaneous passes. Ignore
    // cliffs and decks so a wall or the space under a bridge cannot pull a path down.
    std::vector<signed char> nextGround(N);
    for(int pass=0;pass<3;++pass) {
        for(int i=W+1;i<N-W-1;++i) {
            const auto &c=G.cells[i];
            int h=c.ground;nextGround[i]=c.ground;
            if(i%W==0 || i%W==W-1 || !(c.flags&Open) || reserved[i]<4 || secret[i]<8 ||
               (c.flags&(Lair|Pad|Wet|Kept)) || c.more || c.deco || c.under!=-128 || c.water!=-128)continue;
            int sum=0,n=0;
            for(int d:{-1,1,-W,W,-W-1,-W+1,W-1,W+1}) {
                const auto &b=G.cells[i+d];
                if(!(b.flags&Open) || b.under!=-128 || b.water!=-128 || std::abs(h-b.ground)>4)continue;
                sum+=b.ground;++n;
            }
            if(n>=5 && c.roof-h>=8 && std::abs(sum-h*n)*10>=n*(ways[i]<6.f?5:8))
                nextGround[i]=static_cast<signed char>(std::clamp(h+(sum<h*n?-1:1),-127,126));
        }
        for(int i=W+1;i<N-W-1;++i)G.cells[i].ground=nextGround[i];
    }
    // Patch 705: whatever the passes above did, no open cell is left with its roof under three blocks over its
    // floor or its water (the least the column writer takes a cell to have; saved fixtures are not touched).
    for(auto &c:G.cells) {
        if(!(c.flags&Open) || (c.flags&Kept))continue;
        const int foot=std::max<int>(c.ground,c.water);
        if(c.roof<foot+3)c.roof=static_cast<signed char>(std::min(127,foot+3));
    }
    // The native landscape replaces generic freestanding lamps, blocks and columns.
    // The enrollment pass has already used their locations for persistent stock.
    G.marks.erase(std::remove_if(G.marks.begin(),G.marks.end(),[&](const Mark &m){
        if(!G.inside(m.x,m.y))return false;
        const int i=id(m.x,m.y);
        if(m.kind==LampPost)return !(G.cells[i].more&(Town|Camp|Haven));
        if(m.kind==GreatColumn || m.kind==Pylon || m.kind==Pillar || m.kind==Monolith)
            return true;
        if(G.look==8 && (m.kind==RootTree || m.kind==Mangrove || m.kind==RootArch ||
                         m.kind==GiantCap || m.kind==Cap))return true;
        if(!G.landCover[i])return false;
        return !(m.kind>=House && m.kind<=Fire);
    }),G.marks.end());
    for(auto &m:G.marks)if((m.kind==RootTree || m.kind==Mangrove) && !(m.style&128)){
        const unsigned h=hash(G.seed^0x9d64u,m.x,m.y);
        m.style=static_cast<unsigned char>(128|((h>>8)&3u)*4u|(m.style&3u));
        m.lean=static_cast<signed char>(h&3u);
    }
    sealWaterEdges(G);
    // Patch 701: no tributaries are cut into the chamber country and no coves nibbled out of its shores (carveStreams,
    // curveShores). They were made for the old watershed's hillsides; across level chambers they left water in
    // stepped, ragged strips. A chamber's water is its still pools.
    G.current.clear();
    std::fill(waterDist.begin(),waterDist.end(),1e5f);
    for(int i=0;i<N;++i)if(G.cells[i].flags&Wet)waterDist[i]=0;
    chamfer(waterDist,W,H);
    for(int i=0;i<N;++i) {
        const auto &c=G.cells[i];if(!(c.flags&Open))continue;
        unsigned h=(c.flags&Wet)?HabitatWater:HabitatDry;
        if(waterDist[i]<=6.f)h|=HabitatBank;
        if(c.roof-std::max<int>(c.ground,c.water)>=14)h|=HabitatFlight;
        if(c.roof-c.ground<20 || G.landCover[i]==4)h|=HabitatCrevice;
        if(i>3*W && i<N-3*W && i%W>=3 && i%W<W-3)for(int d:{-3,3,-3*W,3*W}){
            const auto &n=G.cells[i+d];if(!(n.flags&Open) || n.ground-c.ground>=4){h|=HabitatCrevice;break;}
        }
        if(c.more&(Haven|Town|Camp) || (c.flags&Kept))h|=HabitatHaven;
        G.ecology[i]|=static_cast<unsigned char>(h);
    }
    // Growth is restricted to suitable physical habitat and spaced in stands. Trees
    // take root along shallows; crystals grow on the exposed upper shoulders, and
    // deep water, the way, and all protected inhabited ground remain clear.
    const int spacing=u.spacing;const auto *localLife=cave_life::of(G.look);
    for(int j=13;j<H-13;j+=spacing)for(int k=13;k<W-13;k+=spacing) {
        unsigned h=hash(key^0xff31u,k,j);
        int best=-1,bestScore=-10000;
        for(int q=0;q<18;++q) {
            const unsigned n=hash(h,q,7);
            const int x=k+int(n%unsigned(spacing-3)),y=j+int((n>>15)%unsigned(spacing-3));
            if(x>=W-10 || y>=H-10)continue;
            const int i=y*W+x;
            if(!G.landCover[i] || reserved[i]<15.f || secret[i]<15.f || ways[i]<6.f || G.lanes[i] || !G.ecology[i] || G.ecology[i]&HabitatHaven)continue;
            const int wetDepth=int(G.cells[i].water)-G.cells[i].ground;
            if(wetDepth>(u.water==MudWater?2:0))continue;
            if(ways[i]<8.f)continue;
            const bool natural=u.growth==Mangrove || u.growth==RootTree || u.growth==RootArch || u.growth==CoralFan;
            const int score=(natural && waterDist[i]<8.f?35:0)+int(n%31u)+(G.landCover[i]==4 && !natural?14:0);
            if(score>bestScore){best=i;bestScore=score;}
        }
        if(best<0)continue;
        const int x=G.x0+best%W,y=G.y0+best/W;const auto &c=G.cells[best];
        Mark m;m.x=short(x);m.y=short(y);m.lx=m.x;m.ly=m.y;m.ground=c.ground;
        m.kind=h%5u<3?u.growth:u.secondGrowth;m.style=static_cast<unsigned char>(u.foliage);
        m.radius=static_cast<unsigned char>(5+(h>>8)%4u);
        const int height=std::min(int(c.roof-c.ground-4),int(u.height)+(int(h%7u)-3));
        if(height<6)continue;
        m.top=static_cast<signed char>(c.ground+height);m.stalk=2;m.lz=m.top;
        if(m.kind==Hanging){m.top=static_cast<signed char>(c.roof-1);m.stalk=static_cast<unsigned char>(height/2);m.radius=3;m.light=u.look==11;}
        if(m.kind==RootArch || m.kind==Mangrove){m.lean=static_cast<signed char>((h>>12)&(m.kind==RootArch?7u:3u));m.radius=static_cast<unsigned char>(7+h%5u);}
        if(m.kind==RootTree || m.kind==Mangrove){
            // A stand shares a species, but its individuals have different leaders, crowns and aspect.
            const int form=int((h>>18)%4u);
            m.style=static_cast<unsigned char>(128|form*4|u.foliage);
            m.radius=static_cast<unsigned char>(8+(h>>9)%5u+(form==2));
            m.lean=static_cast<signed char>((h>>21)&3u);
            m.top=static_cast<signed char>(c.ground+std::min(int(c.roof-c.ground-5),height-2+int((h>>24)%6u)));
        }
        if(u.look!=8 && (h>>7)%7u<2u && m.kind!=Mangrove && m.kind!=RootTree){
            m.kind=section.shape==RootBank || section.shape==Grove?HollowRoot:StoneGarden;
            m.style=static_cast<unsigned char>(section.shape);
            m.top=static_cast<signed char>(std::min<int>(c.roof-2,c.ground+7+int((h>>17)%5u)));
        }
        if(m.kind==LanternReeds || m.kind==ChalkShelf || m.kind==HollowRoot || m.kind==StoneGarden){
            m.lean=static_cast<signed char>((h>>16)&3u);
            m.radius=static_cast<unsigned char>(6+(h>>12)%4u);
            if(m.kind==LanternReeds){
                m.light=true;m.lz=short(c.ground+8);
            }
        }
        if(m.kind==WayArch || m.kind==TimberFrame || m.kind==BookWall)m.stalk=m.radius;
        if(m.kind==Ribcage)m.stalk=6;
        if(localLife && (h>>11)%7u<2u) {
            m.kind=GroundCluster;m.style=static_cast<unsigned char>(localLife->growth);
            m.lean=static_cast<signed char>((h>>20)&3u);m.radius=static_cast<unsigned char>(6+(h>>12)%4u);
            m.stalk=1;m.top=static_cast<signed char>(std::min<int>(c.roof-1,c.ground+10));
        }
        if(m.kind==RootTree || m.kind==RootArch || m.kind==Mangrove || m.kind==LanternReeds || m.kind==HollowRoot){
            const int r=m.radius+3;
            for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)if(dx*dx+dy*dy<=r*r && G.inside(x+dx,y+dy)){
                const int b=id(x+dx,y+dy);if(G.ecology[b])G.ecology[b]|=HabitatRoots;
            }
        }
        G.marks.push_back(m);
    }
}
// Repair only when the painted public land does not connect to the final arena.
// Prefer existing open footing, then a step on the same hillside, before cutting rock.
inline bool joinUnderlandArena(Grid &G,int from,int goal,std::vector<int> &physical) {
    const int W=G.w,N=W*G.h;
    if(from<0 || goal<0 || physical[from]==-999 || physical[goal]==-999)return false;
    auto protectedCell=[&](int i){return (G.art[i]&(ArtSeal|ArtLow|ArtHidden))!=0;};
    std::vector<unsigned char> avoid(N,0);
    for(int i=W+2;i<N-W-2;++i)if(protectedCell(i))for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
        int n=i+dy*W+dx;if(n>=0 && n<N)avoid[n]=1;
    }
    for(const auto &s:G.spots)if(s.kind==ReturnGate){
        const int r=s.owner+2;
        for(int y=s.y-r;y<=s.y+r;++y)for(int x=s.x-r;x<=s.x+r;++x)
            if(G.inside(x,y))avoid[(y-G.y0)*W+x-G.x0]=1;
    }
    std::vector<int> costs(N,0x3fffffff),prev(N,-1);
    using Step=std::pair<int,int>;std::vector<Step> heap;
    auto greater=[](const Step &a,const Step &b){return a>b;};
    costs[from]=0;heap.emplace_back(0,from);
    auto height=[&](int i){const auto &c=G.cells[i];return physical[i]!=-999?physical[i]:std::max<int>(c.ground,c.water);};
    while(!heap.empty()){
        std::pop_heap(heap.begin(),heap.end(),greater);
        const auto node=heap.back();heap.pop_back();
        const int i=node.second;if(node.first!=costs[i])continue;if(i==goal)break;
        for(int d:{-1,1,-W,W}) {
            const int j=i+d;
            if(j<=W || j>=N-W || j%W<2 || j%W>=W-2 || avoid[j])continue;
            const auto &c=G.cells[j];
            if(!(c.flags&Open) && std::abs(G.x0+j%W)<55 && std::abs(G.y0+j/W)<55)continue;
            const int rise=std::abs(height(i)-height(j));
            int cost=node.first+1+std::max(0,rise-1)*36+((c.flags&Open)?physical[j]==-999?60:0:220);
            if(cost>=costs[j])continue;
            costs[j]=cost;prev[j]=i;heap.emplace_back(cost,j);std::push_heap(heap.begin(),heap.end(),greater);
        }
    }
    if(prev[goal]<0)return false;
    std::vector<int> chain,h;
    for(int i=goal;i!=from;i=prev[i])chain.push_back(i);
    chain.push_back(from);std::reverse(chain.begin(),chain.end());
    for(int i:chain)h.push_back(height(i));
    for(std::size_t n=1;n<h.size();++n){
        const int left=int(h.size()-1-n);
        h[n]=std::clamp(h[n],h[n-1]-1,h[n-1]+1);
        h[n]=std::clamp(h[n],height(goal)-left,height(goal)+left);
    }
    auto tread=[&](int i,int z){
        auto &c=G.cells[i];c.flags=Open|Pad;c.ground=static_cast<signed char>(z);
        c.roof=static_cast<signed char>(std::max(int(c.roof),z+8));c.water=-128;c.under=-128;c.deco=0;
        G.lanes[i]|=2;physical[i]=z;
    };
    for(std::size_t n=1;n+1<h.size();++n){
        const int i=chain[n];if(physical[i]==h[n])continue;
        for(int d:{-1,1,-W,W})if(!avoid[i+d] && !(G.cells[i+d].flags&(Kept|Lair)))tread(i+d,h[n]);
        tread(i,h[n]);
    }
    for(std::size_t n=1;n+1<h.size();++n)if(physical[chain[n]]!=h[n])tread(chain[n],h[n]);
    return true;
}
