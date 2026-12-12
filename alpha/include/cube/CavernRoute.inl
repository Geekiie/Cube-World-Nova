// Included inside caverns::landscape::build (CavernLandscape.inl) right after CavernLayouts.inl, before the
// ground is settled and walked. 2.2.17 (the player on 2.2.16: "a bit more linear in design, while still feeling open
// and having secrets to find"): a themed floor (a layout archetype, DeepFloors.h) follows its design language
// (FloorDesign.h). 2.2.18 (the player on 2.2.17: "super narrow corridors with narrow openings that didn't feel
// intentional ... a lot of dead ends that didn't have anything, and the boss wasn't even at the end"; "They need
// to be MASSIVE"): the way is the chain of great regions CavernRegions.inl planned over the whole land.
//
// The way: from the arrival (the Landing's far end, or the cup's mouth) through every region of the chain in
// order, each joined to the next by a wide passage (never under about twelve across, fourteen high), to the
// keeper's arena at the very end. Each region is a great space of its biome's character (FloorDesign region
// shape: round domes, square halls and courts, long naves and gorge reaches, clusters of chambers), its own
// land and structure inside (a natural region is opened at its middle; a built or open one keeps its maze,
// halls, combs, streets, islands or gorge); the passages are cut clean. The side regions hang off the chain
// (a hoard guarded by harder beasts, a beasts' nest, a rich lode), some joining two chain regions (a loop).
// Off the way lie the hidden rooms behind a crumbling seam of soft sandstone (ore voxels: a pick or a bomb
// opens it; CavernLandscapeRender.inl), each with the floor's best chest. Everything outside the regions and
// passages is rock. The roof follows the way: passages under their roof, regions under domes rising out of
// them (never a hanging wall: the roof never steps more than about two blocks a block), the arena under the
// land's full vault.
// Foe posts: every territory region holds several (by its size), the landmark one more, a side hoard two of
// harder beasts; long passages one; never the entry, a camp's region or the arena (TownDepths addPopulation
// puts a pack at each post and the floor's wanderers at the posts in turn).
// Pure function of the plan (seeded per town and floor): no rand(). Scar floors and older worlds take none
// of it (design is null there).
std::vector<unsigned char> routeArt;        // per cell, Art bits (Grid::art once the cells are made)
std::vector<float> routeCap;                // per cell: the roof's height over the ground (0: no cap)
std::vector<float> routeLine;               // per cell: distance to the main way's line (1e6 far)
// kind: 0 great region (a territory), 1 camp, 2 side region, 3 hidden room, 4 the den's mouth, 5 the landmark
struct RouteStop {float x,y,r,cap;unsigned char kind;};
std::vector<RouteStop> routeStops;
struct RoutePoint {float x,y,half,dx,dy;};  // the main way's line, a point a block, with its direction
std::vector<RoutePoint> routePath;
std::vector<std::array<int,4>> wantChests;   // x,y,secret(0/1; 2 a side hoard's),stop index
std::vector<std::array<int,3>> wantPosts;    // x,y,what (0 a post, 1 a nest, 2 a post of harder beasts)
// 2.2.18: per cell, the region of regionPlan it lies in (-1 none): the walk survey's repairs to a place in a region
// set out from that region's own walked ground, so a repair never cuts a shortcut in from another region.
std::vector<short> routeRegion;
int returnGate[3]={0,0,0};                   // 2.2.18: the way back's gate (x, y, radius; radius 0 none)
std::vector<unsigned char> backWay;          // 2.2.18: the way back's line cells
std::vector<unsigned char> wayCore;         // 2.2.18: per cell, 1 in the middle of a passage (never flooded after)
const floor_design::Design *design=(layout>=0 && G.look>=0)?floor_design::of(G.look):nullptr;
if(design) {
    namespace FD=floor_design;
    namespace DF=deep_floors;
    const unsigned rs=s^0x2f17a5u^unsigned(G.look+1)*0x85ebca6bu;
    auto rr=[&](int a,int b,int c){return hash(rs^unsigned(c)*0x9e3779b9u,a,b);};
    auto frac=[&](int a,int b,int c){return float(rr(a,b,c)%10000u)/10000.f;};
    // Every region opens its middle by its design (a court in a maze, a great hall among a fortress's rooms, a
    // brood chamber among the combs, a dome's floor) and the way runs through it to that middle, so no region
    // is reached only round its structure. The open lands keep theirs whole: the islands over the void and the
    // gorge with its bridges (a way cut and graded through them would fill the void with a causeway).
    // 2.2.18 figures: a bridges or islands floor's way crosses its void, gorge and water on bridges and causeways
    // (below), so it runs through those regions too (never a jump from island to island).
    const int figure=figureOf(*design);
    const bool bridging=figure==FD::FigureBridges || figure==FD::FigureIslands || layout==DF::LayoutVoid || layout==DF::LayoutChasm;
    const bool built=(layout==DF::LayoutVoid || layout==DF::LayoutChasm) && !bridging;
    const bool structured=built || layout==DF::LayoutLabyrinth || layout==DF::LayoutHalls || layout==DF::LayoutHive ||
                          layout==DF::LayoutRuins;
    const bool band=design->route==FD::RouteBand;
    routeArt.assign(std::size_t(N),0);routeCap.assign(std::size_t(N),0.f);routeLine.assign(std::size_t(N),1e6f);
    routeRegion.assign(std::size_t(N),-1);wayCore.assign(std::size_t(N),0);backWay.assign(std::size_t(N),0);
    std::vector<unsigned char> open(std::size_t(N),0);   // 1 inside a stamp; 2 a core (cleared of rock)
    std::vector<float> regionD(std::size_t(N),1e6f);     // per cell: the region it lies in, as distance/radius (<1 inside)
    auto inside=[&](int x,int y){return G.inside(x,y) && x>G.x0+2 && x<G.x0+W-3 && y>G.y0+2 && y<G.y0+H-3;};
    auto landCell=[&](int x,int y){return inside(x,y) && kind[id(x,y)]!=4;};
    // The edge of every passage and region wanders with this field (never a ruled line).
    const float ek=1.f/11.f;
    const Sampler edgeField(rs^0x51u,xa*ek,xb*ek,ya*ek,yb*ek);
    auto edgeAt=[&](int x,int y){return edgeField.at(float(x)*ek,float(y)*ek);};
    auto stampCap=[&](int i,float cap){routeCap[std::size_t(i)]=std::max(routeCap[std::size_t(i)],cap);};
    // A plain disc (camps, hidden rooms, side places).
    auto disc=[&](float cx,float cy,float r,float capRim,float capTop,unsigned char artBits,bool core) {
        const int R=int(std::ceil(r*1.25f))+1;
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
            const int x=int(std::lround(cx))+dx,y=int(std::lround(cy))+dy;
            if(!landCell(x,y))continue;
            const float d=std::sqrt(float(dx*dx+dy*dy));
            const float reach=r*(.88f+.24f*(edgeAt(x,y)+1.f)*.5f);
            if(d>reach)continue;
            const int i=id(x,y);
            open[std::size_t(i)]=std::max<unsigned char>(open[std::size_t(i)],core && d<r*.5f?2:1);
            routeArt[std::size_t(i)]|=artBits;
            if(capTop>0.f)stampCap(i,capRim+(capTop-capRim)*ease(1.f-d/std::max(1.f,reach)));
        }
    };
    // A great region: its biome's shape about (cx,cy), turned to the way through it (angle), its middle opened
    // (clear: a fraction of its radius) on a natural land, its roof a dome from the passages' roof at its rim
    // up to `dome` at its middle (0: the land's own vault and the structure's ceilings).
    // Patch 761 (the player: "claustrophobic"): a passage's roof is at least eighteen and four over its design's.
    const float passRoof=float(std::max<int>(18,(design->passRoof>0?design->passRoof:18)+4));
    const float dome=float(design->dome);
    const float clearF=float(design->clear)*.1f;
    auto region=[&](float cx,float cy,float r,float angle,unsigned char artBits,unsigned salt,int index) {
        const int shape=design->shape;
        const float ca=std::cos(angle),sa=std::sin(angle);
        // A cluster: three or four overlapping chambers round the middle one.
        float lobe[5][3]={{0.f,0.f,.62f}};int lobes=1;
        if(shape==FD::RegionCluster) {
            const int n=3+int(rr(int(cx),int(cy),int(salt))&1u);
            const float a0=float(rr(int(cx),int(cy),int(salt)+1)%628u)*.01f;
            for(int k2=0;k2<n;++k2) {
                const float a=a0+float(k2)*6.28318f/float(n)+(frac(int(cx),k2,int(salt)+2)-.5f)*.5f;
                lobe[lobes][0]=std::cos(a)*r*.5f;lobe[lobes][1]=std::sin(a)*r*.5f;lobe[lobes][2]=.46f+.1f*frac(k2,int(cy),int(salt)+3);
                ++lobes;
            }
        }
        const float stretch=shape==FD::RegionLong?1.25f:1.f;
        const int R=int(std::ceil(r*1.35f*stretch))+2;
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
            const int x=int(std::lround(cx))+dx,y=int(std::lround(cy))+dy;
            if(!landCell(x,y))continue;
            // In the region's own frame: u along the way, v across it.
            const float u=float(dx)*ca+float(dy)*sa,v=-float(dx)*sa+float(dy)*ca;
            float d=1e6f;
            if(shape==FD::RegionSquare) {
                const float a=std::fabs(u)/r,b=std::fabs(v)/r;
                d=std::pow(a*a*a*a+b*b*b*b,.25f);
            } else if(shape==FD::RegionLong) {
                d=std::sqrt((u/(r*stretch))*(u/(r*stretch))+(v/r)*(v/r));
            } else if(shape==FD::RegionCluster) {
                for(int k2=0;k2<lobes;++k2) {
                    const float lx=float(dx)-lobe[k2][0],ly=float(dy)-lobe[k2][1];
                    d=std::min(d,std::sqrt(lx*lx+ly*ly)/(r*lobe[k2][2]*1.6f));
                }
            } else d=std::sqrt(float(dx*dx+dy*dy))/r;
            d/=(.9f+.18f*(edgeAt(x,y)+1.f)*.5f);
            if(d>1.f)continue;
            const int i=id(x,y);
            if(d<regionD[std::size_t(i)]){regionD[std::size_t(i)]=d;routeRegion[std::size_t(i)]=short(index);}
            const bool core=clearF>0.f && d<clearF;
            open[std::size_t(i)]=std::max<unsigned char>(open[std::size_t(i)],core?2:1);
            routeArt[std::size_t(i)]|=artBits;
            if(dome>0.f)stampCap(i,passRoof+(dome-passRoof)*ease((1.f-d)/.6f));
        }
    };
    // A passage along a polyline: half width by the way (never under six, so twelve across at its narrowest),
    // wandering edges, its roof at `cap`, its core cleared. A built land's passages stop clearing where they
    // run into a region (its structure keeps its own ways). Each one is graded afterwards, in the order cut.
    std::vector<std::vector<RoutePoint>> gradedPaths;
    auto passage=[&](const std::vector<std::array<float,2>> &pts,float half,float cap,unsigned char artBits,
                     std::vector<RoutePoint> *trace,int owner) {
        float run=0.f;
        std::vector<RoutePoint> own;
        for(std::size_t k2=1;k2<pts.size();++k2) {
            const float x0=pts[k2-1][0],y0=pts[k2-1][1],dx=pts[k2][0]-x0,dy=pts[k2][1]-y0;
            const float len=std::max(1.f,std::sqrt(dx*dx+dy*dy));
            const int steps=int(len);
            for(int t=0;t<=steps;++t) {
                const float u=float(t)/float(std::max(1,steps)),px=x0+dx*u,py=y0+dy*u;
                // The way breathes: a sixth wider or narrower over about forty blocks.
                const float hw=half*(.88f+.30f*(vnoise(rs^0x61u,(run+float(t))/37.f,3.f)+1.f)*.5f);
                if(trace)trace->push_back({px,py,hw,dx/len,dy/len});
                const int pi=G.inside(int(std::lround(px)),int(std::lround(py)))?id(int(std::lround(px)),int(std::lround(py))):-1;
                const bool inRegion=pi>=0 && regionD[std::size_t(pi)]<.8f;
                if(!(built && inRegion))own.push_back({px,py,hw,dx/len,dy/len});
                const int R=int(std::ceil(hw*1.2f))+1;
                for(int oy=-R;oy<=R;++oy)for(int ox=-R;ox<=R;++ox) {
                    const int x=int(std::lround(px))+ox,y=int(std::lround(py))+oy;
                    if(!landCell(x,y))continue;
                    const float d=std::sqrt(float(ox*ox+oy*oy));
                    const float reach=std::max(6.f,hw*(.90f+.20f*(edgeAt(x,y)+1.f)*.5f));
                    if(d>reach)continue;
                    const int i=id(x,y);
                    const bool held=built && regionD[std::size_t(i)]<.85f;
                    open[std::size_t(i)]=std::max<unsigned char>(open[std::size_t(i)],(!held && d<=reach*.8f)?2:1);
                    routeArt[std::size_t(i)]|=artBits;
                    if(cap>0.f && regionD[std::size_t(i)]>=.85f)stampCap(i,cap);
                    if(d<=reach*.6f)wayCore[std::size_t(i)]=1;
                    if(owner>=0 && routeRegion[std::size_t(i)]<0)routeRegion[std::size_t(i)]=short(owner);   // the way into its region
                    if(trace)routeLine[std::size_t(i)]=std::min(routeLine[std::size_t(i)],d);
                }
            }
            run+=len;
        }
        if(own.size()>2)gradedPaths.push_back(std::move(own));
    };
    // A winding line from a to b: offset across the line, nothing at the ends (it meets its stops exactly).
    auto winding=[&](float ax,float ay,float bx,float by,float wiggle,unsigned salt) {
        std::vector<std::array<float,2>> pts;
        const float dx=bx-ax,dy=by-ay,len=std::max(1.f,std::sqrt(dx*dx+dy*dy));
        const float nx=-dy/len,ny=dx/len;
        const float amp=std::clamp(len*.12f,3.f,16.f)*wiggle;
        const float waves=1.f+std::floor(len/110.f),phase=float(rr(int(ax),int(ay),int(salt))%628u)*.01f;
        const int steps=std::max(2,int(len/6.f));
        for(int t=0;t<=steps;++t) {
            const float u=float(t)/float(steps);
            const float off=amp*std::sin(3.14159f*u)*std::sin(6.28318f*u*waves+phase);
            pts.push_back({ax+dx*u+nx*off,ay+dy*u+ny*off});
        }
        return pts;
    };
    const float wiggle=structured?.55f:1.f;
    // Patch 761: the main way's passages are at least nine either side of their line (two more than their design's),
    // a side way's at least eight, so a passage between chambers is a broad walk and not a crack.
    const float half=float(std::max<int>(9,design->pass+2));
    const float sideHalf=std::max(8.f,half*.82f);
    const float passCap=passRoof;
    const float sideCap=std::max(14.f,passRoof-2.f);
    // ---- the chain of regions, the way through it ----
    const int startE=townE1>0?townE1:eStart+4;
    const float sx=float(townX),sy=float(yOf(startE));
    const float mouthX=float(lairX)+std::cos(homeAngle)*(baseR+8.f),mouthY=float(lairY)+std::sin(homeAngle)*(baseR+8.f);
    // Each region's angle: the way's direction through it (from the one before to the one after).
    auto regionAngle=[&](int k2){
        const float ax=k2>0?regionPlan[std::size_t(k2-1)].x:sx,ay=k2>0?regionPlan[std::size_t(k2-1)].y:sy;
        const float bx=k2+1<regionChain?regionPlan[std::size_t(k2+1)].x:mouthX,by=k2+1<regionChain?regionPlan[std::size_t(k2+1)].y:mouthY;
        return std::atan2(by-ay,bx-ax);
    };
    for(int k2=0;k2<regionChain;++k2) {
        const auto &rg=regionPlan[std::size_t(k2)];
        if(rg.role==RoleArena)continue;   // the den is its own (lair cells)
        region(rg.x,rg.y,rg.r,regionAngle(k2),ArtChamber,unsigned(k2)*7u+3u,k2);
    }
    for(std::size_t k2=regionChain;k2<regionPlan.size();++k2) {
        const auto &rg=regionPlan[k2];
        const auto &from=regionPlan[std::size_t(rg.parent)];
        region(rg.x,rg.y,rg.r,std::atan2(rg.y-from.y,rg.x-from.x),ArtChamber,unsigned(k2)*7u+5u,int(k2));
    }
    for(int i=0;i<N;++i)if(lair[i]==1 || lair[i]==4)routeRegion[std::size_t(i)]=short(std::max(0,regionChain-1));
    // The main way: start -> each region of the chain (through its middle) -> the arena's mouth.
    {
        std::vector<std::array<float,2>> way;
        way.push_back({sx,sy});
        // An entry beside or behind the cup: out along the cup's mouth past its buttresses, then down the open flank
        // (the stair sleeve and the cup's sealed shells lie between).
        if(regionChain>0) {
            const auto &first=regionPlan[0];
            const int fe=frontier(north,int(std::lround(first.y)));
            if(fe<eStart+20 && std::fabs(first.x)>40.f) {
                const float fx=(first.x<0.f?-1.f:1.f)*std::max(84.f,std::fabs(first.x)*.85f);
                way.push_back({fx,float(yOf(eStart+26))});
                if(fe<-20)way.push_back({fx,first.y});
            }
        }
        std::vector<int> wayOwn(way.size(),0);   // the region each leg leads to (the ways in belong to the entry)
        for(int k2=0;k2<regionChain;++k2) {
            const auto &rg=regionPlan[std::size_t(k2)];
            if(rg.role==RoleArena)way.push_back({mouthX,mouthY});
            else way.push_back({rg.x,rg.y});
            wayOwn.push_back(k2);
        }
        if(regionChain<1){way.push_back({mouthX,mouthY});wayOwn.push_back(0);}
        // Leg by leg (each graded to meet its regions at their own ground); a leg belongs to the region it leads to.
        for(std::size_t k2=0;k2+1<way.size();++k2) {
            auto leg=winding(way[k2][0],way[k2][1],way[k2+1][0],way[k2+1][1],wiggle,unsigned(k2)+11u);
            if(!routePath.empty())leg.erase(leg.begin());
            passage(leg,half,passCap,ArtRoute,&routePath,wayOwn[k2+1]);
        }
    }
    // Surveyors inlay two chevrons at the far mouth of each main chamber. Measure the
    // actual bending passage at its exit; marks point along the next leg to the arena.
    for(std::size_t k=7;k+5<routePath.size();++k) {
        const auto &before=routePath[k-1],&at=routePath[k];
        const int bx=int(std::lround(before.x)),by=int(std::lround(before.y));
        const int mx=int(std::lround(at.x)),my=int(std::lround(at.y));
        if(!landCell(bx,by) || !landCell(mx,my))continue;
        const int prev=id(bx,by),next=id(mx,my),regionId=routeRegion[std::size_t(prev)];
        if(regionD[prev]>=.88f || regionD[next]<.88f || regionId<0 || regionId>=regionChain-1)continue;
        for(int offset:{-4,1})for(int side:{-1,1})for(int j=0;j<=3;++j) {
            const int x=int(std::round(at.x+at.dx*(offset-j)-at.dy*j*side));
            const int y=int(std::round(at.y+at.dy*(offset-j)+at.dx*j*side));
            if(landCell(x,y))routeArt[std::size_t(id(x,y))]|=ArtWaymark;
        }
        k+=6;
    }
    // The stops: the regions of the chain, the camps in them, the den's mouth.
    for(int k2=0;k2<regionChain;++k2) {
        const auto &rg=regionPlan[std::size_t(k2)];
        if(rg.role==RoleArena) {
            disc(mouthX,mouthY,std::max(16.f,half*1.6f),passCap,std::max(passCap,30.f),ArtChamber,true);
            routeStops.push_back({mouthX,mouthY,std::max(16.f,half*1.6f),30.f,4});
            continue;
        }
        routeStops.push_back({rg.x,rg.y,rg.r,dome>0.f?dome:60.f,static_cast<unsigned char>(rg.role==RoleLandmark?5:0)});
        // The landmark lies sunk below the way (a vista: seen first from above as one comes in), and on a design
        // with vistas so does every third territory.
        const bool sunk=rg.role==RoleLandmark || (design->vista && rg.role==RoleTerritory && (k2%3)==2);
        if(sunk) {
            const float deep=rg.role==RoleLandmark?10.f:6.f;
            const int R=int(rg.r)+1;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                const int x=int(rg.x)+dx,y=int(rg.y)+dy;
                if(!landCell(x,y))continue;
                const int i=id(x,y);
                if(kind[i]!=1 || cupCell[i] || (flag[i]&(Pad|Lair)) || (more[i]&(Camp|Town|Haven)) || lair[i])continue;
                const float d=std::sqrt(float(dx*dx+dy*dy))/rg.r;
                if(d>=1.f)continue;
                g[i]-=deep*ease((1.f-d)/.55f);
                g[i]=std::max(g[i],float(groundMin(i)));
            }
        }
    }
    for(int k2=1;k2+1<regionChain;++k2) {
        const auto &rg=regionPlan[std::size_t(k2)];
        if(rg.role!=RoleLandmark && (rg.role!=RoleTerritory || (k2+int(rs%3u))%3!=0))continue;
        const float a=regionAngle(k2),ca=std::cos(a),sa=std::sin(a);
        const float bank=(rr(k2,3,17)&1u)?1.f:-1.f;
        const int R=int(std::ceil(rg.r));
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
            const int x=int(std::round(rg.x))+dx,y=int(std::round(rg.y))+dy;
            if(!landCell(x,y))continue;
            const int i=id(x,y);
            if(kind[i]!=1 || cupCell[i] || lair[i] || water[i]!=-128 ||
               (flag[i]&(Pad|Tunnel)) || (more[i]&(Camp|Town|Haven)) || regionD[std::size_t(i)]>.94f)continue;
            const float u=(dx*ca+dy*sa)/rg.r,v=(-dx*sa+dy*ca)*bank/rg.r;
            // A steep inner face overlooks the route, while the broad side approach
            // steps one block at a time. Beyond the ledge the parent cave continues.
            const float profile=std::min({(v-.13f)*5.f,(.94f-v)*5.f,
                                          (.82f-std::fabs(u))*2.2f,1.f});
            if(profile<=0.f)continue;
            const float height=std::floor(profile*(rg.role==RoleLandmark?13.f:9.f));
            g[i]=std::min(float(groundMax(i)),g[i]+height);
        }
    }
    for(int c=0;c<G.camps;++c) {
        disc(float(G.camp[c].x),float(G.camp[c].y),14.f,passCap,0.f,ArtChamber,true);
        routeStops.push_back({float(G.camp[c].x),float(G.camp[c].y),14.f,22.f,1});
    }
    // ---- the side regions: a way from the region they hang from (and from a second one: a loop) ----
    for(std::size_t k2=regionChain;k2<regionPlan.size();++k2) {
        const auto &rg=regionPlan[k2];
        const auto &from=regionPlan[std::size_t(rg.parent)];
        passage(winding(from.x,from.y,rg.x,rg.y,wiggle*1.1f,90u+unsigned(k2)),sideHalf,sideCap,ArtSide,nullptr,int(k2));
        if(rg.also>=0) {
            const auto &other=regionPlan[std::size_t(rg.also)];
            passage(winding(rg.x,rg.y,other.x,other.y,wiggle*1.1f,130u+unsigned(k2)),sideHalf,sideCap,ArtSide,nullptr,int(k2));
        }
        routeStops.push_back({rg.x,rg.y,rg.r,dome>0.f?dome:40.f,2});
        const int stop=int(routeStops.size())-1;
        const float a=float(rr(int(k2),3,17)%628u)*.01f;
        const float fx=rg.x+std::cos(a)*rg.r*.45f,fy=rg.y+std::sin(a)*rg.r*.45f;
        if(rg.role==RoleHoard) {
            wantChests.push_back({int(std::lround(fx)),int(std::lround(fy)),2,stop});
            for(int q=0;q<2;++q){const float b=a+2.4f+float(q)*1.4f;
                wantPosts.push_back({int(std::lround(rg.x+std::cos(b)*rg.r*.35f)),int(std::lround(rg.y+std::sin(b)*rg.r*.35f)),2});}
        } else if(rg.role==RoleNest) {
            wantPosts.push_back({int(std::lround(rg.x)),int(std::lround(rg.y)),1});
            wantChests.push_back({int(std::lround(fx)),int(std::lround(fy)),0,stop});
        } else {
            wantPosts.push_back({int(std::lround(rg.x)),int(std::lround(rg.y)),2});
            wantChests.push_back({int(std::lround(fx)),int(std::lround(fy)),0,stop});
        }
    }
    // 2.2.18 District: cross-ways between chain regions two apart that are neighbours on the land, at every fourth region
    // (a choice of ways and loops through the quarter, never a shortcut past more than one region).
    if(figure==FD::FigureDistrict) {
        for(int a2=1;a2<regionChain;a2+=4)for(int b2=a2+2;b2<=std::min(regionChain-2,a2+2);++b2) {   // every fourth, one region round
            const auto &A=regionPlan[std::size_t(a2)],&B=regionPlan[std::size_t(b2)];
            if(std::abs(A.gx-B.gx)+std::abs(A.gy-B.gy)!=1 || A.role==RoleEntry)continue;
            passage(winding(A.x,A.y,B.x,B.y,wiggle,150u+unsigned(a2*16+b2)),sideHalf,sideCap,ArtSide,nullptr,b2);
        }
    }
    // 2.2.18 Descent: each region of the chain lies lower than the one before it (down to the floor's least ground),
    // the ways between them long graded slopes: a switchback descent to the keeper's den, set as deep (below).
    if(figure==FD::FigureDescent && regionChain>2) {
        for(int k2=1;k2<regionChain;++k2) {
            const auto &rg=regionPlan[std::size_t(k2)];
            if(rg.role==RoleArena)continue;
            const float deep=13.f*float(k2)/float(regionChain-1);
            const int R=int(rg.r*1.4f)+2;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                const int x=int(rg.x)+dx,y=int(rg.y)+dy;
                if(!landCell(x,y))continue;
                const int i=id(x,y);
                if(routeRegion[std::size_t(i)]!=k2 || kind[i]!=1 || cupCell[i] || (flag[i]&(Pad|Lair)) || (more[i]&(Camp|Town|Haven)) || lair[i])continue;
                g[i]=std::max(float(groundMin(i)),g[i]-deep*ease((1.f-regionD[std::size_t(i)])/.3f));
            }
        }
    }
    // The enrolled chambers and the wonders: each joins the network one by one, nearest first, from the nearest
    // point of the ways already cut, unless a region already holds it.
    {
        std::vector<std::array<float,2>> net;
        for(std::size_t q=0;q<routePath.size();q+=3)net.push_back({routePath[q].x,routePath[q].y});
        for(const auto &rg:regionPlan)net.push_back({rg.x,rg.y});
        struct Place {float x,y,r,half;bool wonder;};
        std::vector<Place> todo;
        for(const auto &pad:pads) {
            if(!G.inside(pad.x,pad.y) || kind[id(pad.x,pad.y)]==4 || cupCell[id(pad.x,pad.y)])continue;
            todo.push_back({float(pad.x),float(pad.y),float(pad.r)+5.f,sideHalf,false});
        }
        for(int q=0;q<G.wonders;++q)todo.push_back({float(G.wonder[q].x),float(G.wonder[q].y),0.f,std::max(sideHalf,half*.8f),true});
        while(!todo.empty()) {
            std::size_t pick=0;float bestD=1e9f;std::array<float,2> from{0.f,0.f};
            for(std::size_t t=0;t<todo.size();++t)for(const auto &n:net) {
                const float d=std::hypot(n[0]-todo[t].x,n[1]-todo[t].y);
                if(d<bestD){bestD=d;pick=t;from=n;}
            }
            const Place pl=todo[pick];
            todo.erase(todo.begin()+std::ptrdiff_t(pick));
            const int pi=id(int(pl.x),int(pl.y));
            // A place whose round touches a region belongs to it (a way to it from elsewhere would join two regions).
            bool held=regionD[std::size_t(pi)]<.75f;
            {
                const int R=int(pl.wonder?float(G.wonder[0].r)*.5f:pl.r)+3;
                for(int dy=-R;dy<=R && !held;dy+=2)for(int dx=-R;dx<=R;dx+=2) {
                    const int x=int(pl.x)+dx,y=int(pl.y)+dy;
                    if(dx*dx+dy*dy>R*R || !G.inside(x,y))continue;
                    if(regionD[std::size_t(id(x,y))]<1.05f){held=true;break;}
                }
            }
            if(!held && bestD>=8.f) {
                auto pts=winding(from[0],from[1],pl.x,pl.y,wiggle*1.1f,60u+unsigned(int(pl.x)&63));
                const int fi=G.inside(int(from[0]),int(from[1]))?id(int(from[0]),int(from[1])):-1;
                passage(pts,pl.half,sideCap,ArtSide,nullptr,fi>=0?int(routeRegion[std::size_t(fi)]):-1);
                for(std::size_t q=0;q<pts.size();q+=3)net.push_back(pts[q]);
            }
            if(!pl.wonder && !held) {
                disc(pl.x,pl.y,pl.r,sideCap,16.f,ArtChamber,false);
                routeStops.push_back({pl.x,pl.y,pl.r,16.f,2});
            }
            net.push_back({pl.x,pl.y});
        }
    }
    struct HiddenRoom {int mx=0,my=0;std::vector<int> cells;};
    std::vector<HiddenRoom> hiddenRooms;
    // Hidden rooms: a room in the rock beside the way, reached by a short low tunnel (five wide, six high) whose
    // mouth a crumbling seam closes. The floor's best chest is there. A larger floor hides one more.
    int secretMade=0;
    const int secrets=int(design->secrets)+(regionChain>=10?1:0);
    for(int c=0;c<secrets*320 && secretMade<secrets && routePath.size()>40;++c) {
        const int at=std::clamp(int((.18f+.7f*frac(c,6,8))*float(routePath.size())),0,int(routePath.size())-1);
        const auto &rp=routePath[std::size_t(at)];
        const float side=(rr(c,7,9)&1u)?1.f:-1.f;
        const float out=rp.half+16.f+(c<secrets*100?8.f:24.f)*frac(c,8,10);
        const float tx=rp.x-rp.dy*side*out,ty=rp.y+rp.dx*side*out;
        const int ix=int(std::lround(tx)),iy=int(std::lround(ty));
        if(!landCell(ix,iy) || !inside(ix+11,iy+11) || !inside(ix-11,iy-11))continue;
        // It must lie in rock that nothing else opened.
        bool clear=true;
        for(int dy=-11;dy<=11 && clear;++dy)for(int dx=-11;dx<=11;++dx) {
            const int j=id(ix+dx,iy+dy);
            if(open[std::size_t(j)] || kind[j]==2 || cupCell[j] || lair[j] || (flag[j]&Pad) || (more[j]&(Camp|Town|Haven))){clear=false;break;}
        }
        if(!clear || wonderAt(G,ix,iy,12)>=0)continue;
        // Branch exclusively from the travelling passage, never the side wall of a room
        // or another low tunnel. This leaves the route to the keeper free of bomb seals.
        const int join=id(int(std::lround(rp.x)),int(std::lround(rp.y)));
        const bool extra=c>=secrets*6;
        if(extra && (regionD[std::size_t(join)]<1.10f || (routeArt[std::size_t(join)]&ArtLow)))continue;
        const float r=7.f+2.f*frac(c,9,11);
        // The tunnel: from inside the way out to the room, five wide, through rock only (the way keeps its own
        // roof); its mouth, the tunnel's cells within two blocks of the way, is the seam.
        const float ex=rp.x-rp.dy*side*(rp.half*.5f),ey=rp.y+rp.dx*side*(rp.half*.5f);
        std::vector<int> tunnel;
        for(float t=0.f;t<=1.f;t+=.01f) {
            const float px=ex+(tx-ex)*t,py=ey+(ty-ey)*t;
            for(int oy=-3;oy<=3;++oy)for(int ox=-3;ox<=3;++ox) {
                const int x=int(std::lround(px))+ox,y=int(std::lround(py))+oy;
                if(!landCell(x,y) || std::hypot(float(x)-px,float(y)-py)>2.6f)continue;
                const int i=id(x,y);
                if(open[std::size_t(i)] && !(routeArt[std::size_t(i)]&ArtLow))continue;
                if(!(routeArt[std::size_t(i)]&ArtLow))tunnel.push_back(i);
                open[std::size_t(i)]=2;routeArt[std::size_t(i)]|=ArtSide|ArtLow;
            }
        }
        for(int i:tunnel) {
            const int x=X(i),y=Y(i);
            bool mouth=false;
            for(int oy=-2;oy<=2 && !mouth;++oy)for(int ox=-2;ox<=2;++ox) {
                if(!G.inside(x+ox,y+oy))continue;
                const int j=id(x+ox,y+oy);
                if(open[std::size_t(j)] && !(routeArt[std::size_t(j)]&ArtLow)){mouth=true;break;}
            }
            if(mouth && !wayCore[std::size_t(i)])routeArt[std::size_t(i)]|=ArtSeal;
        }
        disc(tx,ty,r,9.f,11.f,ArtChamber|ArtHidden,true);
        // The room and its way stand level with the way at the mouth, held there (Pad: the settle eases the
        // way to them and no survey repair cuts round the seam); the survey walks in through the seam.
        {
            HiddenRoom room;room.mx=int(std::lround(ex));room.my=int(std::lround(ey));room.cells=tunnel;
            const int R=int(r*1.3f)+2;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                if(!landCell(ix+dx,iy+dy))continue;
                const int i=id(ix+dx,iy+dy);
                if(routeArt[std::size_t(i)]&ArtHidden)room.cells.push_back(i);
            }
            hiddenRooms.push_back(std::move(room));   // levelled once the ways are graded (below)
        }
        routeStops.push_back({tx,ty,r,11.f,3});
        wantChests.push_back({ix,iy,extra?3:1,int(routeStops.size())-1});
        ++secretMade;
    }
    // Amberstone has paired resin galleries. A fossil shelf beside the main passage is
    // entered from either end, making the entrance and the turns beyond it read as open
    // chambers with visible exits instead of a string of small round dead ends.
    if(G.look==13) {
        for(int k2=0;k2+1<regionChain-1;k2+=4) {
            const auto &A=regionPlan[k2],&B=regionPlan[k2+1];
            const float dx=B.x-A.x,dy=B.y-A.y,len=std::hypot(dx,dy);
            if(len<35.f)continue;
            const float nx=-dy/len,ny=dx/len;
            for(int side:{1,-1}) {
                const float rx=(A.x+B.x)*.5f+nx*float(side)*29.f,ry=(A.y+B.y)*.5f+ny*float(side)*29.f;
                const int x=int(std::round(rx)),y=int(std::round(ry)),r=19;
                bool clear=true;
                for(int oy=-r;oy<=r && clear;oy+=4)for(int ox=-r;ox<=r && clear;ox+=4) {
                    if(!landCell(x+ox,y+oy)){clear=false;break;}
                    const int i=id(x+ox,y+oy);
                    clear=!(routeArt[i]&(ArtHidden|ArtLow|ArtSeal)) && !cupCell[i] && !lair[i] && !(more[i]&(Town|Camp)) && regionD[std::size_t(i)]>1.f;
                }
                if(!clear)continue;
                disc(rx,ry,float(r),23.f,36.f,ArtChamber,true);
                passage(winding(A.x+dx*.20f,A.y+dy*.20f,rx,ry,.35f,601+k2),7.f,19.f,ArtSide,nullptr,k2);
                passage(winding(rx,ry,A.x+dx*.80f,A.y+dy*.80f,.35f,802+k2),7.f,19.f,ArtSide,nullptr,k2+1);
                // Deliberately appended to layout goals without disturbing existing prop or loot slots.
                layoutGoals.push_back(id(x,y));
                break;
            }
        }
    }
    // ---- the foe posts: each territory its share, by its size, spread through it ----
    {
        auto quiet=[&](float x,float y){
            if(std::hypot(x-sx,y-sy)<55.f)return true;
            for(int c=0;c<G.camps;++c)if(std::hypot(x-float(G.camp[c].x),y-float(G.camp[c].y))<36.f)return true;
            return std::hypot(x-float(lairX),y-float(lairY))<baseR+12.f;
        };
        for(int k2=0;k2<regionChain;++k2) {
            const auto &rg=regionPlan[std::size_t(k2)];
            if(rg.role!=RoleTerritory && rg.role!=RoleLandmark)continue;
            // A short chain (a deep city's smaller land) packs its territories closer.
            const int n=std::clamp(int(std::lround(rg.r*rg.r/700.f)),2,5)+(rg.role==RoleLandmark?1:0)+(regionChain<10?2:regionChain<13?1:0);
            const float a0=float(rr(k2,11,12)%628u)*.01f;
            for(int q=0;q<n;++q) {
                const float a=a0+float(q)*6.28318f/float(n)+(frac(k2,q,13)-.5f)*.6f;
                const float d=rg.r*(.30f+.32f*frac(q,k2,14));
                const float px=rg.x+std::cos(a)*d,py=rg.y+std::sin(a)*d;
                if(quiet(px,py))continue;
                wantPosts.push_back({int(std::lround(px)),int(std::lround(py)),0});
            }
        }
        // Along the way: a post at the side of every long passage between regions.
        float since=0.f;
        for(std::size_t q=1;q<routePath.size();++q) {
            since+=std::hypot(routePath[q].x-routePath[q-1].x,routePath[q].y-routePath[q-1].y);
            const auto &rp=routePath[q];
            const int pi=G.inside(int(rp.x),int(rp.y))?id(int(rp.x),int(rp.y)):-1;
            if(pi<0 || regionD[std::size_t(pi)]<1.2f){if(pi>=0 && regionD[std::size_t(pi)]<1.f)since=0.f;continue;}
            if(since<(regionChain<13?45.f:70.f) || quiet(rp.x,rp.y))continue;
            const float side=(q/7)%2?1.f:-1.f;
            wantPosts.push_back({int(std::lround(rp.x-rp.dy*side*rp.half*.45f)),int(std::lround(rp.y+rp.dx*side*rp.half*.45f)),0});
            since=0.f;
        }
    }
    // Pools of the floor's liquid (glowing pools, resin, moonmilk, honey, ooze) at the sides of the regions.
    if(design->floor==FD::FloorPools) {
        int q2=0;
        for(const auto &st:routeStops) {
            if(st.kind!=0 && st.kind!=2 && st.kind!=5)continue;
            const int want=st.r>=40.f?2:((q2++%2)?0:1);
            for(int w2=0;w2<want;++w2) {
                const float a=float(rr(int(st.x),int(st.y)+w2,13)%628u)*.01f;
                const float px=st.x+std::cos(a)*st.r*.55f,py=st.y+std::sin(a)*st.r*.55f;
                const float pr=st.kind==2?4.f:std::max(5.f,st.r*.12f)+3.f*frac(int(st.x),2+w2,14);
                const int R=int(pr)+2;
                for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                    const int x=int(px)+dx,y=int(py)+dy;
                    if(!landCell(x,y))continue;
                    const int i=id(x,y);
                    if(kind[i]!=1 || (flag[i]&(Pad|Lair|Tunnel)) || (more[i]&(Camp|Town|Haven)) || water[i]!=-128)continue;
                    const float d=std::sqrt(float(dx*dx+dy*dy))+1.2f*edgeAt(x*3,y*3);
                    if(d<=pr && routeLine[std::size_t(i)]>half+2.f)routeArt[std::size_t(i)]|=ArtPool;
                }
            }
        }
    }
    // 2.2.18 the way back (the lead: "after the boss, a shortcut back to the down stair"): a tunnel through the rock
    // from the arena's side to the way in at the cup, closed at the arena by a gate of rock (Spot ReturnGate) that
    // TownDepths openGate opens when the keeper falls. It runs only through rock no region or way has opened, so it
    // joins nothing else; before the keeper falls it is a dead end at a lit gate.
    if(regionChain>1) {
        std::vector<float> clearance(std::size_t(N),1e6f);
        for(int i=0;i<N;++i)if(open[std::size_t(i)] || kind[i]==2 || cupCell[i] || lair[i])clearance[std::size_t(i)]=0.f;
        chamfer(clearance,W,H);
        const float ga=std::atan2(sy-float(lairY),sx-float(lairX));
        int from=-1,to=-1;float gateA=ga;
        for(int t=0;t<24 && from<0;++t) {   // past the arena's kept ring toward the way in, turning out from it
            const float a3=ga+(t%2?1.f:-1.f)*float((t+1)/2)*.12f;
            const int x=lairX+int(std::lround(std::cos(a3)*(baseR+16.f))),y=lairY+int(std::lround(std::sin(a3)*(baseR+16.f)));
            if(landCell(x,y) && !open[std::size_t(id(x,y))] && clearance[std::size_t(id(x,y))]>=5.f){from=id(x,y);gateA=a3;}
        }
        for(int r3=0;r3<20 && to<0;++r3)for(int dy=-r3;dy<=r3 && to<0;++dy)for(int dx=-r3;dx<=r3;++dx) {
            const int x=int(sx)+dx,y=int(sy)+dy;
            if(landCell(x,y) && open[std::size_t(id(x,y))] && !cupCell[id(x,y)]){to=id(x,y);break;}
        }
        std::vector<int> prev(std::size_t(N),-2);
        if(from>=0 && to>=0) {
            std::vector<int> q{from};prev[std::size_t(from)]=-1;
            const int tx=X(to),ty=Y(to),fx=X(from),fy=Y(from);
            bool found=false;
            for(std::size_t k2=0;k2<q.size() && !found;++k2) {
                const int c0=q[k2],cx2=c0%W,cy2=c0/W;
                const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(const auto &d:nb) {
                    const int nx2=cx2+d[0],ny2=cy2+d[1];
                    if(nx2<1 || ny2<1 || nx2>=W-1 || ny2>=H-1)continue;
                    const int j=ny2*W+nx2;
                    if(prev[std::size_t(j)]!=-2 || kind[j]==4)continue;
                    const int x=G.x0+nx2,y=G.y0+ny2;
                    // Through rock five clear of anything open, but for its two ends.
                    const bool end=std::hypot(float(x-tx),float(y-ty))<12.f;
                    (void)fx;(void)fy;
                    if(!end && clearance[std::size_t(j)]<5.f)continue;
                    if(!end && (lair[j] || cupCell[j]))continue;
                    prev[std::size_t(j)]=c0;q.push_back(j);
                    if(j==to){found=true;break;}
                }
            }
            if(found) {
                std::vector<std::array<float,2>> pts;
                for(int i=to;i>=0;i=prev[std::size_t(i)])pts.push_back({float(X(i)),float(Y(i))});
                std::reverse(pts.begin(),pts.end());   // from the arena to the way in
                // Thin the cell steps to a line every four blocks (the passage draws between them).
                std::vector<std::array<float,2>> line;
                for(std::size_t k2=0;k2<pts.size();k2+=4)line.push_back(pts[k2]);
                if(line.empty() || line.back()!=pts.back())line.push_back(pts.back());
                if(line.size()>=3) {
                    passage(line,3.5f,10.f,ArtSide,nullptr,0);
                    // The gate: the rock between the arena's kept ring and the tunnel's end (from baseR+6 to baseR+16 out
                    // from the den toward it) stays until the keeper falls; then openReturnWay cuts it (a disc round its
                    // middle). The tunnel itself never touches the arena.
                    const float gx2=float(lairX)+std::cos(gateA)*(baseR+9.f),gy2=float(lairY)+std::sin(gateA)*(baseR+9.f);
                    const int GR=8;
                    // The tunnel sets out at the arena's own level (no step where the gate opens).
                    for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){const int x=X(from)+dx,y=Y(from)+dy;
                        if(landCell(x,y) && !lair[id(x,y)])g[id(x,y)]=lairLevel;}
                    returnGate[0]=int(std::lround(gx2));returnGate[1]=int(std::lround(gy2));returnGate[2]=GR;
                    Spot gate;gate.x=short(returnGate[0]);gate.y=short(returnGate[1]);gate.kind=ReturnGate;gate.owner=static_cast<unsigned char>(GR);
                    G.spots.push_back(gate);
                    // Lamps on the way-in side of the gate, so its dead end reads as a door that has yet to open.
                    if(line.size()>=4) {
                        const float lx=line[2][0],ly=line[2][1],ddx=line[3][0]-line[1][0],ddy=line[3][1]-line[1][1],dl=std::max(1.f,std::hypot(ddx,ddy));
                        for(int sg:{-1,1}){Mark m;m.kind=LampPost;m.x=short(std::lround(lx-ddy/dl*2.5f*float(sg)));m.y=short(std::lround(ly+ddx/dl*2.5f*float(sg)));
                            m.radius=0;m.top=4;m.lz=3;m.light=true;m.lx=m.x;m.ly=m.y;layoutMarks.push_back(m);}
                    }
                    for(const auto &pt:pts){const int bx=int(pt[0]),by=int(pt[1]);if(G.inside(bx,by))backWay[std::size_t(id(bx,by))]=1;}
                }
            }
        }
    }
    // ---- the grade: a way one can walk ----
    // The land's own ledges and terraces ran across the ways as one-to-six-block cliffs (the open land had a
    // way round each; a passage has none). Each passage's floor follows its own ground, smoothed over a dozen
    // blocks and never steeper than 0.7 of a block a block, from where it leaves the way it branches from;
    // its middle takes that grade, its edges ease back into the land's own. The camps, pads, the den and the
    // kept columns keep their ground (they anchor the grade where a way meets them).
    std::vector<float> accH(std::size_t(N),0.f),accW(std::size_t(N),0.f);
    std::vector<unsigned char> bridged(std::size_t(N),0);   // 2.2.18: the way's bridge decks
    std::vector<int> touched;
    for(const auto &path:gradedPaths) {
        const int n=int(path.size());
        std::vector<float> h(std::size_t(n),0.f);
        auto groundAt=[&](float x,float y){
            const int ix=int(std::lround(x)),iy=int(std::lround(y));
            if(!G.inside(ix,iy))return 0.f;
            const int i=id(ix,iy);
            return water[i]!=-128?std::max(g[i],float(water[i])):g[i];
        };
        for(int t=0;t<n;++t)h[std::size_t(t)]=groundAt(path[std::size_t(t)].x,path[std::size_t(t)].y);
        {
            std::vector<float> sm(h);
            for(int t=0;t<n;++t) {
                float sum=0.f;int cnt=0;
                for(int u=std::max(0,t-12);u<=std::min(n-1,t+12);++u){sum+=h[std::size_t(u)];++cnt;}
                sm[std::size_t(t)]=sum/float(cnt);
            }
            sm[0]=h[0];sm[std::size_t(n-1)]=h[std::size_t(n-1)];   // it meets its ends at their own ground
            h.swap(sm);
        }
        for(int t=1;t<n;++t)h[std::size_t(t)]=std::clamp(h[std::size_t(t)],h[std::size_t(t-1)]-.7f,h[std::size_t(t-1)]+.7f);
        for(int t=n-2;t>=0;--t)h[std::size_t(t)]=std::clamp(h[std::size_t(t)],h[std::size_t(t+1)]-.7f,h[std::size_t(t+1)]+.7f);
        // Stamp: each cell near the line takes the weighted grade of the line's points round it.
        touched.clear();
        for(int t=0;t<n;++t) {
            const auto &rp=path[std::size_t(t)];
            const float reach=std::max(3.f,rp.half*.8f);
            const int R=int(std::ceil(reach))+1;
            for(int oy=-R;oy<=R;++oy)for(int ox=-R;ox<=R;++ox) {
                const int x=int(std::lround(rp.x))+ox,y=int(std::lround(rp.y))+oy;
                if(!landCell(x,y))continue;
                const float d=std::sqrt(float(ox*ox+oy*oy));
                if(d>reach)continue;
                const int i=id(x,y);
                if(accW[std::size_t(i)]==0.f)touched.push_back(i);
                const float w=1.f-d/reach+.05f;
                accH[std::size_t(i)]+=w*h[std::size_t(t)];accW[std::size_t(i)]+=w;
            }
        }
        for(int i:touched) {
            const float sumH=accH[std::size_t(i)],sumW=accW[std::size_t(i)];
            accH[std::size_t(i)]=0.f;accW[std::size_t(i)]=0.f;
            if(kind[i]==2 || cupCell[i] || (flag[i]&(Pad|Lair|Tunnel)) || (more[i]&(Camp|Town|Haven)) || lair[i]==1 || lair[i]==2)continue;
            if(routeArt[std::size_t(i)]&(ArtPool|ArtLow|ArtHidden))continue;
            const float target=sumH/sumW;
            const float w=std::min(1.f,sumW*.6f);
            const float before=g[i];
            g[i]=g[i]*(1.f-w)+target*w;
            g[i]=std::clamp(g[i],float(groundMin(i)),float(groundMax(i)));
            // 2.2.18: where the way runs four or more over the ground it crosses (a void, a gorge, a pit, deep water) on
            // a bridging floor, it is a bridge (a deck with the drop under it), not a filled causeway.
            if(bridging && !deckUnder.empty() && g[i]-before>=4.f && w>.6f) {
                deckUnder[std::size_t(i)]=static_cast<signed char>(std::max(-127.f,std::round(before)));
                if(!deco.empty())deco[std::size_t(i)]=static_cast<unsigned char>((figure==FD::FigureIslands?DecoStoneDeck:DecoPlanks)|DecoRail);
                bridged[std::size_t(i)]=1;
                continue;
            }
            if(water[i]!=-128 && float(water[i])<g[i]+.5f)water[i]=-128;   // a causeway where the way crosses shallows
        }
    }
    // 2.2.18 Bridges: two levels over a great void. Between the regions the rock round each way falls away to the
    // floor's least ground, and the way crosses on a bridge (a deck with rails) over it; a region's rim stands over the
    // drop as a ledge. The void's floor is walked to by the survey (a way up out of it).
    if(figure==FD::FigureBridges && !deckUnder.empty()) {
        std::vector<float> nearWay(std::size_t(N),1e6f);
        std::vector<float> nearBack(std::size_t(N),1e6f);
        for(int i=0;i<N;++i)if(backWay[std::size_t(i)])nearBack[std::size_t(i)]=0.f;
        chamfer(nearBack,W,H);
        for(int i=0;i<N;++i)if(wayCore[std::size_t(i)] && nearBack[std::size_t(i)]>8.f && regionD[std::size_t(i)]>=1.1f && !(routeArt[std::size_t(i)]&(ArtLow|ArtHidden)))nearWay[std::size_t(i)]=0.f;
        chamfer(nearWay,W,H);
        for(int i=0;i<N;++i) {
            if(nearWay[std::size_t(i)]>6.f || nearBack[std::size_t(i)]<9.f || regionD[std::size_t(i)]<1.1f || kind[i]==4 || kind[i]==2 || cupCell[i] || lair[i] ||
               (flag[i]&(Pad|Lair)) || (more[i]&(Camp|Town|Haven)) || (routeArt[std::size_t(i)]&(ArtLow|ArtHidden|ArtSeal)))continue;
            const int x=X(i),y=Y(i);
            if(std::hypot(float(x)-sx,float(y)-sy)<30.f)continue;   // never at the way in
            const float low=std::max(float(groundMin(i)),g[i]-22.f);
            if(wayCore[std::size_t(i)]) {
                if(g[i]-low>=4.f){deckUnder[std::size_t(i)]=static_cast<signed char>(std::lround(low));
                    if(!deco.empty())deco[std::size_t(i)]=static_cast<unsigned char>(DecoPlanks|DecoRail);bridged[std::size_t(i)]=1;}
            } else {
                if(kind[i]==0)kind[i]=1;
                open[std::size_t(i)]=2;g[i]=low;water[i]=-128;
                if(!deckUnder.empty())deckUnder[std::size_t(i)]=-128;
            }
        }
    }
    // The hidden rooms and their ways stand level with the graded way at their mouth.
    for(const auto &room:hiddenRooms) {
        const float level=G.inside(room.mx,room.my)?std::round(g[id(room.mx,room.my)]):0.f;
        for(int i:room.cells){g[i]=level;flag[i]|=Pad;kind[i]=1;solid[i]=0;water[i]=-128;}
    }
    // ---- the mask: rock where nothing opened; the cores cleared of rock ----
    for(int i=0;i<N;++i) {
        // A core may cut through the plain rock at the land's edge too (a region out there).
        if(kind[i]==0 && !cupCell[i] && open[std::size_t(i)]==2){kind[i]=1;solid[i]=1;}
        if(kind[i]!=1 || cupCell[i])continue;
        const int x=X(i),y=Y(i);
        bool kept=(flag[i]&Pad) || (more[i]&(Camp|Town|Haven)) || lair[i]==1 || lair[i]==2 || lair[i]==4;
        if(!kept && lair[i]==3)kept=std::hypot(float(x-lairX),float(y-lairY))<baseR+6.f;
        // A wonder keeps its ground only inside the region that holds it (out past the region it would join others).
        if(!kept && G.wonders>0 && wonderAt(G,x,y,2)>=0 && regionD[std::size_t(i)]<1.f)kept=true;
        // The cup's mouth stays open country (the way out of the stair heads).
        if(!kept && std::abs(x)<=58 && frontier(north,y)>=eStart-2 && frontier(north,y)<eStart+16)kept=true;
        if(kept)continue;
        const unsigned char o=open[std::size_t(i)];
        if(!o){solid[i]=1;continue;}
        if(o==2)solid[i]=0;
        if(routeArt[std::size_t(i)]&ArtLow){solid[i]=0;water[i]=-128;}
        if(routeArt[std::size_t(i)]&ArtHidden){solid[i]=0;water[i]=-128;}
        if(routeArt[std::size_t(i)]&ArtPool){water[i]=-128;g[i]=std::round(g[i])-1.f;}   // a block under its rim
    }
    // The roof's caps ease into one another and into the uncapped places (the Landing, the cup, the den, a
    // wonder, a region under the land's own vault): never more than about two blocks a block, so no roof hangs
    // down as a wall where a passage meets a region. The hidden rooms' low ways keep their lintel.
    {
        for(int i=0;i<N;++i)if(routeCap[std::size_t(i)]<=0.f)routeCap[std::size_t(i)]=120.f;
        auto pass2=[&](int from,int to,int step) {
            for(int i=from;i!=to;i+=step) {
                if(routeArt[std::size_t(i)]&ArtLow)continue;
                const int x=i%W,y=i/W;
                float v=routeCap[std::size_t(i)];
                const int nb[4][3]={{-step,0,0},{0,-step,0},{-step,-step,1},{step,-step,1}};
                for(const auto &d:nb) {
                    const int nx=x+d[0],ny=y+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(routeArt[std::size_t(j)]&ArtLow)continue;
                    v=std::min(v,routeCap[std::size_t(j)]+(d[2]?3.f:2.2f));
                }
                routeCap[std::size_t(i)]=v;
            }
        };
        pass2(0,N,1);pass2(N-1,-1,-1);
        for(int i=0;i<N;++i)if(routeCap[std::size_t(i)]>=119.f)routeCap[std::size_t(i)]=0.f;
        // A built land's regions keep their structure's own ceilings (halls, maze ways, comb cells).
        if(structured || band)for(int i=0;i<N;++i)if(regionD[std::size_t(i)]<.9f && !(routeArt[std::size_t(i)]&(ArtLow|ArtHidden)))routeCap[std::size_t(i)]=0.f;
    }
    // The hidden rooms and the cleared passages are the route's own: no layout deck, material or narrow flag
    // there (a passage is never a "narrow" way).
    for(int i=0;i<N;++i) {
        const bool own=(routeArt[std::size_t(i)]&(ArtLow|ArtHidden)) || (open[std::size_t(i)]==2 && regionD[std::size_t(i)]>=.85f);
        if(!own)continue;
        if(!deckUnder.empty() && (routeArt[std::size_t(i)]&(ArtLow|ArtHidden)))deckUnder[std::size_t(i)]=-128;
        if(!deco.empty() && (routeArt[std::size_t(i)]&(ArtLow|ArtHidden)))deco[std::size_t(i)]=0;
        if(!narrow.empty())narrow[std::size_t(i)]=0;
        if(!ceilCap.empty())ceilCap[std::size_t(i)]=0;
        if(!vaultHi.empty() && (routeArt[std::size_t(i)]&(ArtLow|ArtHidden)))vaultHi[std::size_t(i)]=0;
    }
    // The way and its places are walk-survey goals (the survey proves them reachable; the hidden rooms are
    // reached through their seam, which the survey does not see).
    for(const auto &st:routeStops)if(st.kind!=3 && G.inside(int(st.x),int(st.y)))layoutGoals.push_back(id(int(st.x),int(st.y)));
}
