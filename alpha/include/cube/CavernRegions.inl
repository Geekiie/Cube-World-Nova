// Included inside caverns::landscape::build (CavernLandscape.inl) just before the camps are placed. 2.2.18
// (FEEDBACK DUNGEONS (J); the player on 2.2.17: "It was literally just super narrow corridors with narrow openings ...
// a lot of dead ends that didn't have anything, and the boss wasn't even at the end, it was half-way through";
// "The layout was also literally just a super long hallway and a couple tight small rooms ... I wanted it to be
// like a grand ass adventure you have to go through each floor ... They need to be MASSIVE"):
// a designed floor (FloorDesign.h) is planned as a chain of great REGIONS that fill the whole land, not a few
// passages in rock. The land (its country ahead, the flanks beside the cup, the country behind it) is cut into a
// grid of region slots about two region radii and a passage apart; the main way is the longest simple chain of
// neighbouring slots from the one at the arrival to the keeper's arena, which is always the chain's end; slots
// beside the chain become optional side regions (each with a purpose: a guarded hoard with harder beasts, a
// beasts' nest, a rich lode), some of them joining two regions of the chain (a loop, never a pointless dead end).
// Along the chain: the entry region (the first camp: a waypoint, no beasts), the enemy territories, the mid-floor
// landmark (a sunk great region seen first from above, with the floor's grand centrepiece), a rest camp halfway
// and the last camp before the arena (stock up), then the arena. CavernRoute.inl cuts all of it; the camps below
// stand in the camp regions. Pure function of the plan (seeded per town and floor): no rand(). Scar floors, older
// worlds and undesigned floors take none of it (regionPlan stays empty).
struct PlanRegion {
    float x=0.f,y=0.f,r=0.f;
    unsigned char role=0;      // RegionRole
    int parent=-1;             // a side region: the region its way leaves from (-1 on the chain)
    int also=-1;               // a side region that joins a second chain region (a loop), else -1
    int gx=0,gy=0;             // its slot
};
enum RegionRole : unsigned char {RoleTerritory,RoleEntry,RoleRest,RoleLandmark,RoleArena,RoleHoard,RoleNest,RoleLode};
std::vector<PlanRegion> regionPlan;   // the chain in order (entry first, the arena last), then the side regions
int regionChain=0;                    // how many of regionPlan are the chain
const floor_design::Design *regionDesign=(floorLook && wideLand && !scar && p.landscape && G.look>=0)?floor_design::of(G.look):nullptr;
if(regionDesign) {
    const unsigned rs=s^0x7e61a5u^unsigned(G.look+1)*0x27d4eb2du;
    auto rr=[&](int a,int b,int c){return hash(rs^unsigned(c)*0x9e3779b9u,a,b);};
    auto frac=[&](int a,int b,int c){return float(rr(a,b,c)%10000u)/10000.f;};
    const float R0=float(regionDesign->region);
    // 2.2.18 (the lead: each biome its own design): the chain's figure (FloorDesign Figure) steers which chain is
    // kept and how the side regions grow: a ring round the land, a switchback descent, a trunk with deep wings, a
    // hub with spokes, bridges over a void, an island chain, a maze district (cross-ways in CavernRoute.inl).
    namespace FDF=floor_design;
    const int figure=figureOf(*regionDesign);
    const bool winged=figure==FDF::FigureTree || figure==FDF::FigureHub;
    const float gap=2.f*float(regionDesign->pass)+8.f;    // rock and passage between neighbouring regions (as regionGrid's)
    // The land in (x, e) (e: frontier, along the way), less a margin, cut into slots (regionGrid, laid out with the
    // den: two region radii and a passage each, at least about thirteen of them).
    const float xs0=regionGrid.xs0,es0=regionGrid.es0;
    const float cell=regionGrid.cell;
    const int nx=regionGrid.nx,ny=regionGrid.ny;
    const float cx=regionGrid.cx,ce=regionGrid.ce;
    const float rCell=std::max(34.f,.5f*std::min(cx,ce)-gap*.5f);   // never under 34 (the lead: no shrinking to 24-30)
    const float arenaR=float(std::max<int>(37,regionDesign->arena));   // as the den's (CavernLandscape.inl baseR)
    auto landAt=[&](float x,float y){
        const int ix=int(std::lround(x)),iy=int(std::lround(y));
        return G.inside(ix,iy) && ix>G.x0+3 && ix<G.x0+W-4 && iy>G.y0+3 && iy<G.y0+H-4 && kind[id(ix,iy)]!=4 && !cupCell[id(ix,iy)] &&
               !(more[id(ix,iy)]&Town) && lair[id(ix,iy)]==0;
    };
    // The cup, its stair sleeve and the Landing keep their own ground: a region keeps its rim clear of them.
    const int startE=townE1>0?townE1:eStart+4;
    auto clearOfCore=[&](float x,float e,float r){
        // The cup, its sleeve and shells (|x| <= 68, e -98 .. the cup's mouth) and the Landing (to startE): the
        // region's rim keeps a passage's room from that box.
        const float bx=std::max(0.f,std::fabs(x)-70.f),be=std::max({0.f,-98.f-e,e-float(startE+2)});
        return std::hypot(bx,be)>=r*1.12f+6.f;
    };
    struct Slot {float x,y,r;bool ok;int gx,gy;};
    std::vector<Slot> slots(std::size_t(nx*ny));
    for(int gy=0;gy<ny;++gy)for(int gx=0;gx<nx;++gx) {
        Slot &q=slots[std::size_t(gy*nx+gx)];
        q.gx=gx;q.gy=gy;q.ok=false;
        for(int t=0;t<6 && !q.ok;++t) {
            const float jx=(frac(gx,gy,1+t*3)-.5f)*cx*(t==0?.18f:.34f),je=(frac(gx,gy,2+t*3)-.5f)*ce*(t==0?.18f:.34f);
            const float x=xs0+(float(gx)+.5f)*cx+jx,e=es0+(float(gy)+.5f)*ce+je;
            const float r=std::min(rCell,R0*(.86f+.28f*frac(gx,gy,3+t*3)));
            if(!clearOfCore(x,e,r))continue;
            const float y=float(yOf(int(std::lround(e))));
            if(std::hypot(x-float(lairX),y-float(lairY))<arenaR+r+14.f)continue;
            if(!landAt(x,y))continue;
            // Most of it on land.
            int on=0;
            for(int k2=0;k2<16;++k2){const float a=float(k2)*.3927f;if(landAt(x+std::cos(a)*r*.72f,y+std::sin(a)*r*.72f))++on;}
            if(on<11)continue;
            q.x=x;q.y=y;q.r=r;q.ok=true;
        }
    }
    // Patch 713 (the player: "The layouts are too consistent. It doesn't have to be like a symmetrical dungeon"): on a
    // linked floor a block of slots in one corner of the land stays rock: which corner, and one or two slots each
    // way, by the seed (never the arena's slot, and only while a dozen slots are left).
    if(G.linked && nx>=4 && ny>=4) {
        int usable=0;for(const auto &q:slots)if(q.ok)++usable;
        const unsigned h=rr(nx,ny,0x713);
        const bool west=(h&1u)!=0,nearEnd=((h>>1)&1u)!=0;
        const int wide=1+int((h>>2)%2u),deep=1+int((h>>3)%2u);
        std::vector<int> cut;
        for(int dy=0;dy<deep;++dy)for(int dx=0;dx<wide;++dx) {
            const int k2=(nearEnd?dy:ny-1-dy)*nx+(west?dx:nx-1-dx);
            if(k2!=regionGrid.arenaSlot && k2!=regionGrid.arenaEntry && slots[std::size_t(k2)].ok)cut.push_back(k2);
        }
        if(usable-int(cut.size())>=12)for(int k2:cut)slots[std::size_t(k2)].ok=false;
    }
    // The arena takes the slot nearest the den (the chain's end), entered from the neighbour its mouth faces.
    const int arenaSlot=regionGrid.arenaSlot;
    int arenaEntry=regionGrid.arenaEntry>=0 && slots[std::size_t(regionGrid.arenaEntry)].ok?regionGrid.arenaEntry:-1;
    {
        auto &a=slots[std::size_t(arenaSlot)];
        a.x=float(lairX);a.y=float(lairY);a.r=arenaR;a.ok=true;
    }
    // The start: the slot nearest the way out of the Landing / the cup's mouth.
    const float sx=float(townX),sy=float(yOf(startE));
    int startSlot=-1;
    {
        float best=1e9f;
        for(int k2=0;k2<nx*ny;++k2) {
            const auto &q=slots[std::size_t(k2)];
            if(!q.ok || k2==arenaSlot)continue;
            const float d=std::hypot(q.x-sx,q.y-sy);
            if(d<best){best=d;startSlot=k2;}
        }
    }
    auto nbrs=[&](int k2,int out[4]){
        int n=0;const int gx=k2%nx,gy=k2/nx;
        const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(const auto &e:d) {
            int qx=gx+e[0],qy=gy+e[1];
            if(qx<0 || qy<0 || qx>=nx || qy>=ny)continue;
            int j=qy*nx+qx;
            // Over an empty slot (the cup's, a lake's) to the one beyond it, round the back of the cup.
            if(!slots[std::size_t(j)].ok) {
                qx+=e[0];qy+=e[1];
                if(qx<0 || qy<0 || qx>=nx || qy>=ny)continue;
                j=qy*nx+qx;
            }
            if(!slots[std::size_t(j)].ok)continue;
            // A pair whose way between them would cross the cup is not neighbours.
            const auto &a=slots[std::size_t(k2)],&b=slots[std::size_t(j)];
            bool crosses=false;
            for(int t=1;t<8 && !crosses;++t) {
                const float u=float(t)/8.f,x=a.x+(b.x-a.x)*u,y=a.y+(b.y-a.y)*u;
                const int ix=int(std::lround(x)),iy=int(std::lround(y));
                if(!G.inside(ix,iy) || cupCell[id(ix,iy)] || kind[id(ix,iy)]==4 || (more[id(ix,iy)]&Town))crosses=true;
            }
            if(!crosses)out[n++]=j;
        }
        return n;
    };
    // ---- the chain: the longest simple path of neighbouring slots from the start to the arena ----
    std::vector<int> chain;
    int hubSlot=-1;   // the hub figure's heart (below)
    // Patch 713 (the player: "Make sure that the boss isn't always just a straight path from the entrance to the boss"):
    // slots a linked trunk floor's chain must pass before it reaches the arena: one in the side column away from
    // linkSide a third of the way along the land, then one in the other side column two thirds along. The trunk
    // swings out, crosses the land and comes into the arena from the side.
    std::vector<int> via;
    if(G.linked && startSlot>=0 && figure==FDF::FigureTree && nx>=3 && ny>=3) {
        auto pickIn=[&](int col,int row)->int {
            for(int dr=0;dr<ny;++dr)for(int sgn:{1,-1}) {
                const int r2=row+sgn*dr;
                if(r2<0 || r2>=ny)continue;
                const int k2=r2*nx+col;
                if(slots[std::size_t(k2)].ok && k2!=arenaSlot && k2!=startSlot && k2!=arenaEntry)return k2;
            }
            return -1;
        };
        const int colA=linkSide>0?0:nx-1,colB=nx-1-colA;
        const int rowA=std::max(0,(ny-1)/3),rowB=std::max(rowA+1,(2*(ny-1)+1)/3);
        const int a=pickIn(colA,rowA),b=ny>=4?pickIn(colB,std::min(ny-1,rowB)):-1;
        if(a>=0)via.push_back(a);
        if(b>=0 && b!=a)via.push_back(b);
    }
    if(startSlot>=0) {
        int usable=0;for(const auto &q:slots)if(q.ok)++usable;
        // Leave a few slots for the side regions on a large land; a small one uses nearly all.
        // A trunk or a hub keeps about three in five slots on the way; the rest grow as its wings.
        // A descent (and a bridges floor's zigzag) keeps to the country ahead of the cup: switchbacks across it.
        auto ahead=[&](int k2){return k2==arenaSlot || frontier(north,int(std::lround(slots[std::size_t(k2)].y)))>=startE-10;};
        int aheadN=0;for(int k2=0;k2<nx*ny;++k2)if(slots[std::size_t(k2)].ok && ahead(k2))++aheadN;
        // (on a small land, where the country ahead holds fewer than ten slots, over the whole land)
        const bool switchback=(figure==FDF::FigureDescent || figure==FDF::FigureBridges) && aheadN>=10;
        // A trunk winds a little: the shortest chain of slots to the arena's mouth, and four more.
        int trunk=usable;
        if(figure==FDF::FigureTree) {
            std::vector<int> dist(std::size_t(nx*ny),-1),bq{startSlot};dist[std::size_t(startSlot)]=0;
            for(std::size_t k3=0;k3<bq.size();++k3){int nb3[4];const int n3=nbrs(bq[k3],nb3);
                for(int t=0;t<n3;++t){const int j=nb3[t];if(dist[std::size_t(j)]>=0)continue;
                    if(j==arenaSlot && arenaEntry>=0 && bq[k3]!=arenaEntry)continue;
                    dist[std::size_t(j)]=dist[std::size_t(bq[k3])]+1;bq.push_back(j);}}
            if(dist[std::size_t(arenaSlot)]>0)trunk=dist[std::size_t(arenaSlot)]+4;
        }
        // Patch 713: a trunk through its bends is as long as the way through them, and two more.
        if(!via.empty()) {
            int length=0,at=startSlot;
            for(int v:via){length+=std::abs(at%nx-v%nx)+std::abs(at/nx-v/nx);at=v;}
            length+=std::abs(at%nx-arenaSlot%nx)+std::abs(at/nx-arenaSlot/nx);
            trunk=std::max(trunk,length+2);
        }
        const int want=figure==FDF::FigureTree?std::max(4,std::min(via.empty()?usable*2/5:usable-2,trunk)):figure==FDF::FigureHub?std::max(5,usable/2):
                       switchback?std::max(3,aheadN-1):std::max(2,usable-std::max(0,std::min(int(regionDesign->sides),usable/4)));
        // The hub: the slot nearest the land's heart (not the arena), which the way must pass.
        if(figure==FDF::FigureHub) {
            // Patch 713: a linked floor's hub lies off the centre line, on the side away from the arena's mouth.
            float best=1e9f;const float hx=G.linked?-float(linkSide)*float(landW)*.42f:0.f,hy=float(yOf(int(std::lround((es0+regionGrid.es1)*.5f))));
            for(int k2=0;k2<nx*ny;++k2){const auto &q=slots[std::size_t(k2)];if(!q.ok || k2==arenaSlot || std::hypot(q.x-sx,q.y-sy)<cell*1.2f)continue;
                const float d=std::hypot(q.x-hx,q.y-hy);if(d<best){best=d;hubSlot=k2;}}
        }
        auto gridGap=[&](int a,int b){return std::abs(a%nx-b%nx)+std::abs(a/nx-b/nx);};
        std::vector<int> path,best;
        std::vector<unsigned char> on(std::size_t(nx*ny),0);
        long long budget=0;
        // Depth-first, fewest onward choices first (Warnsdorff), seeded tie-breaks; keeps the longest that ends
        // at the arena.
        auto dfs=[&](auto &self,int at)->bool{
            if(--budget<0)return true;
            if(at==arenaSlot) {
                if(hubSlot>=0 && !on[std::size_t(hubSlot)])return false;   // the way passes the hub
                for(int v:via)if(!on[std::size_t(v)])return false;         // and a linked trunk's bends (patch 713)
                if(path.size()>best.size())best=path;
                return int(best.size())>=want+1;
            }
            int nb[4];const int n=nbrs(at,nb);
            struct C {int j,score;};
            C cand[4];int m=0;
            for(int t=0;t<n;++t) {
                const int j=nb[t];
                if(on[std::size_t(j)])continue;
                if(switchback && !ahead(j))continue;   // the flanks and the country behind become its wings
                if(j==arenaSlot && arenaEntry>=0 && at!=arenaEntry)continue;   // the arena is entered by its mouth
                if(j==arenaSlot && int(path.size())<want){cand[m++]={j,1000};continue;}   // the end comes last
                int nb2[4];const int n2=nbrs(j,nb2);int free=0;
                for(int u=0;u<n2;++u)if(!on[std::size_t(nb2[u])])++free;
                int score=free*16+int(rr(j,int(path.size()),7)%16u);
                const int dx=j%nx-at%nx,dy=j/nx-at/nx;
                if(figure==FDF::FigureDescent) {
                    // Switchbacks: across the land row by row (a step along it only at a row's end), straight runs.
                    if(dy!=0)score+=48;
                    if(path.size()>=2){const int pv=path[path.size()-2];if(at%nx-pv%nx==dx && at/nx-pv/nx==dy)score-=12;}
                } else if(!via.empty()) {
                    // Patch 713: toward the next bend not yet passed, then toward the keeper.
                    int target=arenaSlot;
                    for(int v:via)if(!on[std::size_t(v)]){target=v;break;}
                    score=free*4+gridGap(j,target)*24+int(rr(j,int(path.size()),7)%16u);
                } else if(figure==FDF::FigureTree) {
                    score=free*4+gridGap(j,arenaSlot)*24+int(rr(j,int(path.size()),7)%16u);   // a trunk toward the keeper
                } else if(hubSlot>=0) {
                    score=free*4+(on[std::size_t(hubSlot)]?gridGap(j,arenaSlot):gridGap(j,hubSlot))*24+int(rr(j,int(path.size()),7)%16u);
                }
                cand[m++]={j,score};
            }
            std::sort(cand,cand+m,[](const C &a,const C &b){return a.score<b.score;});
            for(int t=0;t<m;++t) {
                const int j=cand[t].j;
                on[std::size_t(j)]=1;path.push_back(j);
                const bool done=self(self,j);
                path.pop_back();on[std::size_t(j)]=0;
                if(done)return true;
            }
            return false;
        };
        // The entry need not be the slot nearest the way in: on a small land (the cup between its flanks) the chain
        // from a flank or the country behind the cup runs much longer. The four slots nearest the way in are tried
        // as the entry and the longest chain kept (CavernRoute.inl leads the way round the cup's mouth to a flank).
        std::vector<std::pair<float,int>> entries;
        for(int k2=0;k2<nx*ny;++k2) {
            const auto &q=slots[std::size_t(k2)];
            if(!q.ok || k2==arenaSlot || (switchback && !ahead(k2)))continue;
            entries.push_back({std::hypot(q.x-sx,q.y-sy),k2});
        }
        std::sort(entries.begin(),entries.end());
        std::vector<int> longest;
        for(std::size_t t=0;t<entries.size() && t<4;++t) {
            if(t>0 && entries[t].first>entries[0].first+2.6f*cell)break;
            const int from=entries[t].second;
            best.clear();path.assign(1,from);
            std::fill(on.begin(),on.end(),0);on[std::size_t(from)]=1;
            budget=t==0?60000:30000;
            dfs(dfs,from);
            // A chain from a farther entry must be longer by two regions to be worth the longer way in.
            if(best.size()>longest.size()+(t>0 && !longest.empty()?1u:0u))longest=best;
            if(int(longest.size())>=want+1)break;
        }
        if(longest.empty() && !via.empty()) {
            // Patch 713: no chain passes both bends: the one nearer the arena alone, then none.
            while(longest.empty() && !via.empty()) {
                via.erase(via.begin());
                for(std::size_t t=0;t<entries.size() && t<2;++t) {
                    const int from=entries[t].second;
                    best.clear();path.assign(1,from);
                    std::fill(on.begin(),on.end(),0);on[std::size_t(from)]=1;
                    budget=30000;
                    dfs(dfs,from);
                    if(best.size()>longest.size())longest=best;
                }
            }
        }
        if(longest.empty() && (arenaEntry>=0 || hubSlot>=0)) {
            // No chain reaches the arena's mouth (or passes the hub): any way into it.
            arenaEntry=-1;hubSlot=-1;
            for(std::size_t t=0;t<entries.size() && t<2;++t) {
                const int from=entries[t].second;
                best.clear();path.assign(1,from);
                std::fill(on.begin(),on.end(),0);on[std::size_t(from)]=1;
                budget=30000;
                dfs(dfs,from);
                if(best.size()>longest.size())longest=best;
            }
        }
        // Cardinal adjacency can strand a cave behind the reserved entrance footprint.
        // When the chain is short, admit diagonal connections whose whole corridor stays
        // outside the cup. Bound the search and keep the arena at the far end.
        if(longest.size()<7 && usable>=7) {
            std::vector<std::vector<int>> links(slots.size());
            for(int a=0;a<nx*ny;++a)for(int b=a+1;b<nx*ny;++b) {
                const auto &u=slots[std::size_t(a)],&v=slots[std::size_t(b)];
                if(!u.ok || !v.ok || std::abs(u.gx-v.gx)>1 || std::abs(u.gy-v.gy)>1)continue;
                const int steps=int(std::ceil(std::hypot(v.x-u.x,v.y-u.y)/4.f));
                bool clear=true;
                for(int n=1;n<steps && clear;++n) {
                    const float t=float(n)/float(steps);
                    const int x=int(std::round(u.x+(v.x-u.x)*t)),y=int(std::round(u.y+(v.y-u.y)*t));
                    clear=G.inside(x,y) && !cupCell[id(x,y)] && kind[id(x,y)]!=4 && !(more[id(x,y)]&Town);
                }
                if(clear){links[a].push_back(b);links[b].push_back(a);}
            }
            budget=18000;
            auto branch=[&](auto &self,int at)->void {
                if(--budget<0 || longest.size()>=8)return;
                if(at==arenaSlot){if(path.size()>longest.size())longest=path;return;}
                for(int j:links[at])if(!on[j]) {
                    on[j]=1;path.push_back(j);self(self,j);path.pop_back();on[j]=0;
                }
            };
            for(std::size_t i=0;i<entries.size() && i<4 && budget>0 && longest.size()<8;++i) {
                const int from=entries[i].second;
                path.assign(1,from);std::fill(on.begin(),on.end(),0);on[from]=1;branch(branch,from);
            }
        }
        chain=longest;
        if(chain.empty())chain={startSlot,arenaSlot};   // no chain of neighbours: a straight run to the arena
        startSlot=chain.front();
    }
    // Every region keeps a wall of rock and a passage's room from every other region (its shape reaches past its
    // radius: a square's corners, a long reach's ends, a cluster's lobes), so no two regions run into one another
    // and no region is entered except by its own ways.
    {
        const float reachOf=regionDesign->shape==floor_design::RegionSquare?1.33f:regionDesign->shape==floor_design::RegionLong?1.5f:
                            regionDesign->shape==floor_design::RegionCluster?1.4f:1.12f;
        const float wall=14.f;   // the rock between two regions (a passage runs through it)
        for(int pass=0;pass<3;++pass)for(int a=0;a<nx*ny;++a)for(int b=a+1;b<nx*ny;++b) {
            auto &A=slots[std::size_t(a)],&B=slots[std::size_t(b)];
            if(!A.ok || !B.ok)continue;
            const float d=std::hypot(A.x-B.x,A.y-B.y);
            const float fa=a==arenaSlot?1.25f:reachOf,fb=b==arenaSlot?1.25f:reachOf;
            const float need=A.r*fa+B.r*fb+wall;
            if(d>=need)continue;
            // Shrink the region (never the arena), down to 24.
            const float k=std::max(0.f,(d-wall))/std::max(1.f,A.r*fa+B.r*fb);
            if(a!=arenaSlot)A.r=std::max(32.f,A.r*k);
            if(b!=arenaSlot)B.r=std::max(32.f,B.r*k);
            // Still too close at the least radius: the two stand apart (never the arena), so no two run together.
            const float left=A.r*fa+B.r*fb+wall-d;
            if(left>0.f && d>1.f) {
                const float ux=(B.x-A.x)/d,uy=(B.y-A.y)/d,mv=std::min(left,cell*.3f);
                if(a==arenaSlot){B.x+=ux*mv;B.y+=uy*mv;}
                else if(b==arenaSlot){A.x-=ux*mv;A.y-=uy*mv;}
                else {A.x-=ux*mv*.5f;A.y-=uy*mv*.5f;B.x+=ux*mv*.5f;B.y+=uy*mv*.5f;}
            }
        }
    }
    // ---- the regions of the chain, with their roles ----
    const int L=int(chain.size());
    std::vector<int> regionOfSlot(std::size_t(nx*ny),-1);
    for(int k2=0;k2<L;++k2) {
        const auto &q=slots[std::size_t(chain[std::size_t(k2)])];
        PlanRegion pr;pr.x=q.x;pr.y=q.y;pr.r=q.r;pr.gx=q.gx;pr.gy=q.gy;pr.role=RoleTerritory;
        if(chain[std::size_t(k2)]==arenaSlot)pr.role=RoleArena;
        regionOfSlot[std::size_t(chain[std::size_t(k2)])]=int(regionPlan.size());
        regionPlan.push_back(pr);
    }
    regionChain=int(regionPlan.size());
    if(L>=2) {
        regionPlan[0].role=RoleEntry;
        const int inner=L-1;   // the regions before the arena
        if(inner>=3)regionPlan[std::size_t(inner-1)].role=RoleRest;          // the last camp before the keeper
        if(inner>=5)regionPlan[std::size_t(inner/2)].role=RoleLandmark;      // the mid-floor landmark
        // A hub floor's landmark is its hub, the great region at the land's heart.
        if(hubSlot>=0 && regionOfSlot[std::size_t(hubSlot)]>0 && regionOfSlot[std::size_t(hubSlot)]<inner) {
            for(int k3=1;k3<inner;++k3)if(regionPlan[std::size_t(k3)].role==RoleLandmark){regionPlan[std::size_t(k3)].role=RoleTerritory;regionPlan[std::size_t(k3)].r/=1.12f;}
            auto &hub=regionPlan[std::size_t(regionOfSlot[std::size_t(hubSlot)])];
            if(hub.role==RoleTerritory){hub.role=RoleLandmark;hub.r*=1.12f;}
        }
        if(inner>=8)regionPlan[std::size_t(std::max(1,inner/2-2))].role=RoleRest;   // a waystation on a long chain
        if(inner>=4 && regionPlan[std::size_t(inner/2)].role==RoleLandmark)regionPlan[std::size_t(inner/2)].r*=1.12f;
    }
#ifdef NOVA_REGION_DEBUG
    {
        int usable=0;for(const auto &q:slots)if(q.ok)++usable;
        std::printf("   regions: grid %dx%d cell %.0f (R0 %.0f) usable %d start %d arena %d chain %d:",nx,ny,cell,R0,usable,startSlot,arenaSlot,int(chain.size()));
        for(int k3:chain)std::printf(" %d(%.0f)",k3,slots[std::size_t(k3)].r);
        std::printf("\n   slots:");
        for(int k3=0;k3<nx*ny;++k3)std::printf(" %d:%s%.0f,%.0f",k3,slots[std::size_t(k3)].ok?"":"x",slots[std::size_t(k3)].x,slots[std::size_t(k3)].y);
        std::printf("\n");
    }
#endif
    // ---- side regions: slots beside the chain, each with a purpose; one beside two chain regions is a loop ----
    {
        int made=0;
        // A trunk's or a hub's wings take every slot left, up to four regions deep.
        const bool wings=winged || figure==FDF::FigureDescent || figure==FDF::FigureBridges;
        const int most=wings?nx*ny:int(regionDesign->sides)+(nx*ny>20?2:0);
        for(int pass=0;pass<(wings?4:2) && made<most;++pass)
            for(int k2=0;k2<nx*ny && made<most;++k2) {
                if(!slots[std::size_t(k2)].ok || regionOfSlot[std::size_t(k2)]>=0)continue;
                int nb[4];const int n=nbrs(k2,nb);
                int first=-1,second=-1;
                for(int t=0;t<n;++t) {
                    const int rg=regionOfSlot[std::size_t(nb[t])];
                    if(rg<0 || regionPlan[std::size_t(rg)].role==RoleArena || regionPlan[std::size_t(rg)].role==RoleEntry)continue;
                    // The first pass takes the slots a chain region touches directly; the second, those beside a side
                    // region already made (a deeper branch).
                    if(pass==0 && rg>=regionChain)continue;
                    if(figure==FDF::FigureHub && rg<regionChain && regionPlan[std::size_t(rg)].role==RoleLandmark){first=rg;continue;}   // a spoke of the hub
                    if(first<0)first=rg;
                    else if(second<0 && rg<regionChain && first<regionChain && std::abs(rg-first)<=2)second=rg;   // a loop, never a shortcut
                }
                if(first<0)continue;
                const auto &q=slots[std::size_t(k2)];
                PlanRegion pr;pr.x=q.x;pr.y=q.y;pr.r=q.r*.9f;pr.gx=q.gx;pr.gy=q.gy;pr.parent=first;
                pr.also=(second>=0 && (rr(k2,3,9)%3u)!=0)?second:-1;
                const unsigned pick=rr(k2,5,11)%10u;
                pr.role=pick<5?RoleHoard:pick<8?RoleNest:RoleLode;
                if(pass>=1)pr.role=(pass>=2 || (rr(k2,6,13)&1u))?RoleHoard:RoleNest;   // deeper in a wing, the richer
                regionOfSlot[std::size_t(k2)]=int(regionPlan.size());
                regionPlan.push_back(pr);
                ++made;
            }
    }
}
