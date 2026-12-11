// Included inside caverns::landscape::build (CavernLandscape.inl) after CavernWondersShape.inl and
// before the ground is settled and walked. 2.2.12 (the player on 2.2.11: "are you sure that all of them are
// properly fleshed out? The environments should be structured differently underground based on the
// biome. Like grottos being large open spaces, labyrinths being maze-like"): a themed floor's land
// takes the SHAPE of its theme's layout archetype (DeepFloors.h layouts[]), not only its palette.
//
// The structure fills the land's country (beyond the cup, its flanks and the country behind it). It
// keeps clear of, and eases into, everything that has its own place: the cup and its stair heads, the
// Landing and its stands, the camps, the keeper's den, the wonders (a ring of 2 blocks, then a blend over
// 6) and the enrolled chambers (pads; a ring of 1, then 4). Heights blend toward the structure's own;
// walls, decks and voids stand only where the blend is whole. Everything is a pure function of the plan
// (seeded per town and floor): no rand(). The walk survey that follows (and its repairs) then proves
// every target reachable on foot, and the themed floors also walk to every large pocket left over.
//
// Out of this block: deckUnder/deco (per cell, written into Grid::cells), narrow (no wild landmarks
// there: corridors, streets, tunnels), vaultHi (a vault that keeps its full height), ceilCap (a built
// ceiling over its floor), layoutMarks (houses, piers, lamps; grounded once the land is final) and
// layoutGoals (more targets for the walk survey).
std::vector<signed char> deckUnder;
std::vector<unsigned char> deco,narrow,vaultHi;
std::vector<signed char> ceilCap;
std::vector<Mark> layoutMarks;
std::vector<int> layoutGoals;
const int layout=(floorLook && wideLand && !scar && p.landscape)?int(deep_floors::layouts[G.look]):-1;
const int liquid=layout>=0?int(deep_floors::liquids[G.look]):int(deep_floors::LiquidNone);
if(layout>=0) {
    namespace D=deep_floors;
    deckUnder.assign(std::size_t(N),-128);deco.assign(std::size_t(N),0);narrow.assign(std::size_t(N),0);
    vaultHi.assign(std::size_t(N),0);ceilCap.assign(std::size_t(N),0);
    const unsigned ls=s^0x1a70e5u^(unsigned(layout+1)*0x9e3779b9u);
    auto rnd=[&](int a,int b,int c){return hash(ls^unsigned(c)*0x85ebca6bu,a,b);};
    // ---- Where the structure stands, and how strongly. ----
    std::vector<float> guard(std::size_t(N),1e6f),padGuard(std::size_t(N),1e6f);
    for(int i=0;i<N;++i) {
        const int x=X(i),y=Y(i);
        bool strong=cupCell[i] || kind[i]==2 || (more[i]&(Town|Camp|Haven)) || lair[i]==1 || lair[i]==2 || lair[i]==4;
        if(!strong && lair[i]==3) {
            const float dx=float(x-lairX),dy=float(y-lairY);
            strong=dx*dx+dy*dy<(baseR+2.f)*(baseR+2.f);
        }
        if(!strong && G.wonders>0 && wonderAt(G,x,y,4)>=0)strong=true;
        // The cup's mouth: the way from the stair heads out into the land stays open country.
        if(!strong && std::abs(x)<=58 && frontier(north,y)>=eStart-2 && frontier(north,y)<eStart+16)strong=true;
        if(strong)guard[std::size_t(i)]=0.f;
        if(flag[i]&Pad)padGuard[std::size_t(i)]=0.f;
    }
    chamfer(guard,W,H);chamfer(padGuard,W,H);
    std::vector<float> wgt(std::size_t(N),0.f);
    for(int i=0;i<N;++i) {
        if(kind[i]!=1 || cupCell[i] || guard[std::size_t(i)]<=0.f || padGuard[std::size_t(i)]<=0.f)continue;
        wgt[std::size_t(i)]=std::min(ease((guard[std::size_t(i)]-2.f)/6.f),ease((padGuard[std::size_t(i)]-1.f)/4.f));
    }
    auto full=[&](int i){return wgt[std::size_t(i)]>=.999f;};
    auto inLand=[&](int x,int y){return G.inside(x,y) && kind[id(x,y)]==1 && !cupCell[id(x,y)];};
    // Distance (blocks) inside the whole structure from anything that is not.
    std::vector<float> edge(std::size_t(N),1e6f);
    for(int i=0;i<N;++i)if(!full(i))edge[std::size_t(i)]=0.f;
    chamfer(edge,W,H);
    auto dat=[&](int i){return float(-drop[std::size_t(i/W)]);};
    const float gk=1.f/90.f;
    const Sampler gentleField(ls^0x11u,xa*gk,xb*gk,ya*gk,yb*gk);
    auto gentle=[&](int x,int y){return gentleField.at(float(x)*gk,float(y)*gk);};
    // The structure's own heights; the land blends toward them by wgt.
    std::vector<float> T(g);
    std::vector<unsigned char> fixedT(std::size_t(N),0);   // set by a ramp or a bridge: kept as it is
    auto carve=[&](int i,float h){if(kind[i]!=1 || cupCell[i])return;solid[i]=0;T[std::size_t(i)]=h;};
    auto fillAll=[&](){for(int i=0;i<N;++i)if(full(i))solid[i]=1;};
    // Natural pools and rivers in the structure are filled to their surface (no dry pit beside the water left).
    auto dryAll=[&](float){for(int i=0;i<N;++i)if(wgt[std::size_t(i)]>0.f && kind[i]==1){
        if(water[i]!=-128)g[i]=std::max(g[i],float(water[i]));water[i]=-128;bank[i]=0;}};
    auto clearRock=[&](float atLeast){for(int i=0;i<N;++i)if(wgt[std::size_t(i)]>=atLeast && kind[i]==1 && lair[i]!=2)solid[i]=0;};
    auto mark=[&](unsigned char kindOf,int x,int y,int radius,int stalk,int rise,int style,bool light,int glowAt,int lean=0) {
        if(!G.inside(x,y))return;
        Mark m;m.kind=kindOf;m.x=short(x);m.y=short(y);m.radius=static_cast<unsigned char>(radius);
        m.stalk=static_cast<unsigned char>(stalk);m.style=static_cast<unsigned char>(style);m.light=light;
        m.lean=static_cast<signed char>(lean);m.ground=0;m.top=static_cast<signed char>(std::min(rise,127));
        m.lx=m.x;m.ly=m.y;m.lz=short(glowAt);layoutMarks.push_back(m);
    };
    // A ramp or path: a band of the given half width along a polyline, its height from h0 to h1.
    auto band=[&](float x0f,float y0f,float x1f,float y1f,float h0,float h1,float half,bool fix) {
        const float dx=x1f-x0f,dy=y1f-y0f,len=std::sqrt(dx*dx+dy*dy);
        const int steps=std::max(1,int(len*2.f));
        for(int t=0;t<=steps;++t) {
            const float u=float(t)/float(steps),px=x0f+dx*u,py=y0f+dy*u,h=h0+(h1-h0)*u;
            const int r=int(std::ceil(half));
            for(int oy=-r;oy<=r;++oy)for(int ox=-r;ox<=r;++ox) {
                if(float(ox*ox+oy*oy)>half*half+.5f)continue;
                const int x=int(std::lround(px))+ox,y=int(std::lround(py))+oy;
                if(!inLand(x,y))continue;
                const int j=id(x,y);
                if(fixedT[std::size_t(j)]==2)continue;
                carve(j,h);water[j]=-128;
                if(fix)fixedT[std::size_t(j)]=1;
            }
        }
    };
    // Union-find for the spanning trees of rooms, dens, cells and islands.
    std::vector<int> parent;
    auto root=[&](int a){while(parent[std::size_t(a)]!=a){parent[std::size_t(a)]=parent[std::size_t(parent[std::size_t(a)])];a=parent[std::size_t(a)];}return a;};
    struct Node {int x,y,r;float h;};
    struct Edge {int a,b;float w;};
    // A spanning tree of the nodes over their nearest neighbours, plus a share of the rest (loops).
    auto network=[&](const std::vector<Node> &nodes,int nearest,float reach,int loopsIn100,unsigned salt) {
        std::vector<Edge> all,keep;
        for(int a=0;a<int(nodes.size());++a) {
            std::vector<std::pair<float,int>> closeBy;
            for(int b=0;b<int(nodes.size());++b) {
                if(b==a)continue;
                const float d=std::hypot(float(nodes[std::size_t(a)].x-nodes[std::size_t(b)].x),float(nodes[std::size_t(a)].y-nodes[std::size_t(b)].y));
                if(d<=reach)closeBy.push_back({d,b});
            }
            std::sort(closeBy.begin(),closeBy.end());
            for(int k2=0;k2<int(closeBy.size()) && k2<nearest;++k2)
                if(a<closeBy[std::size_t(k2)].second)all.push_back({a,closeBy[std::size_t(k2)].second,closeBy[std::size_t(k2)].first});
                else all.push_back({closeBy[std::size_t(k2)].second,a,closeBy[std::size_t(k2)].first});
        }
        std::sort(all.begin(),all.end(),[](const Edge &u,const Edge &v){return u.w<v.w || (u.w==v.w && (u.a<v.a || (u.a==v.a && u.b<v.b)));});
        all.erase(std::unique(all.begin(),all.end(),[](const Edge &u,const Edge &v){return u.a==v.a && u.b==v.b;}),all.end());
        parent.resize(nodes.size());
        for(int a=0;a<int(nodes.size());++a)parent[std::size_t(a)]=a;
        for(const auto &e:all) {
            const int ra=root(e.a),rb=root(e.b);
            if(ra!=rb){parent[std::size_t(ra)]=rb;keep.push_back(e);}
            else if(int(hash(ls^salt,e.a,e.b)%100u)<loopsIn100)keep.push_back(e);
        }
        return keep;
    };
    // The nearest natural (not walled) ground outside the structure, for its ways in.
    std::vector<int> outside(std::size_t(N),-1);
    std::vector<int> outsideD(std::size_t(N),1<<20);
    auto findOutside=[&]() {
        std::vector<int> q;
        for(int i=0;i<N;++i)if(kind[i]==1 && !full(i) && !solid[i] && !cupCell[i] && wgt[std::size_t(i)]>0.f)
            {outside[std::size_t(i)]=i;outsideD[std::size_t(i)]=0;q.push_back(i);}
        // The cup's own open ground and the ring round the protected places count as well.
        for(int i=0;i<N;++i)if(kind[i]==1 && !solid[i] && outside[std::size_t(i)]<0 && guard[std::size_t(i)]>0.f && guard[std::size_t(i)]<6.f)
            {outside[std::size_t(i)]=i;outsideD[std::size_t(i)]=0;q.push_back(i);}
        for(std::size_t k2=0;k2<q.size();++k2) {
            const int i=q[k2],x=i%W,y=i/W;
            const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:nb) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(outside[std::size_t(j)]>=0 || kind[j]!=1)continue;
                outside[std::size_t(j)]=outside[std::size_t(i)];outsideD[std::size_t(j)]=outsideD[std::size_t(i)]+1;q.push_back(j);
            }
        }
    };
    // A winding line the length of the land (across position by "along" row) that keeps as clear as it
    // can of the places the structure gives way to: a dynamic programme over the rows, at most one block
    // across a row, scoring each row's clearance over the band's width and leaning toward a meander.
    auto route=[&](int a0r,int a1r,float halfBand,const auto &meander) {
        const int rows=std::max(1,a1r-a0r+1);
        const int cMin=G.x0+8,cMax=G.x0+W-9,cn=cMax-cMin+1;
        std::vector<float> score(std::size_t(rows*cn),0.f);
        std::vector<signed char> step(std::size_t(rows*cn),0);
        auto clear=[&](int a,int c){
            const int y=yOf(a);
            float m=1e6f;
            for(float t:{-1.f,-.5f,0.f,.5f,1.f}) {
                const int x=c+int(std::lround(t*halfBand));
                if(!G.inside(x,y) || kind[id(x,y)]!=1)return 0.f;
                m=std::min(m,guard[std::size_t(id(x,y))]);
            }
            return std::min(m,halfBand+12.f)-.06f*std::fabs(float(c)-meander(float(a)));
        };
        for(int r=0;r<rows;++r)for(int k3=0;k3<cn;++k3) {
            const float here=clear(a0r+r,cMin+k3);
            if(r==0){score[std::size_t(k3)]=here;continue;}
            float best=-1e9f;signed char from=0;
            for(int d=-1;d<=1;++d) {
                const int k4=k3+d;
                if(k4<0 || k4>=cn)continue;
                const float v=score[std::size_t((r-1)*cn+k4)];
                if(v>best){best=v;from=static_cast<signed char>(d);}
            }
            score[std::size_t(r*cn+k3)]=best+here;step[std::size_t(r*cn+k3)]=from;
        }
        std::vector<float> line(std::size_t(rows),0.f);
        int k3=0;float best=-1e9f;
        for(int k4=0;k4<cn;++k4)if(score[std::size_t((rows-1)*cn+k4)]>best){best=score[std::size_t((rows-1)*cn+k4)];k3=k4;}
        for(int r=rows-1;r>=0;--r){line[std::size_t(r)]=float(cMin+k3);k3+=step[std::size_t(r*cn+k3)];k3=std::clamp(k3,0,cn-1);}
        // Ease the steps of the programme into a curve.
        for(int pass=0;pass<3;++pass)for(int r=1;r+1<rows;++r)line[std::size_t(r)]=(line[std::size_t(r-1)]+2.f*line[std::size_t(r)]+line[std::size_t(r+1)])*.25f;
        return line;
    };
    const float hgk=1.f/26.f;
    const Sampler grain26(ls^0x27u,xa*hgk,xb*hgk,ya*hgk,yb*hgk);
    switch(layout) {
    case D::LayoutGrotto: case D::LayoutIce: {
        // Vast chambers under high vaults: the land's rock gives way, broad chambers meet at wide
        // passes in thick walls, great pillars stand to the vault. (Ice: frozen lakes, ice pillars,
        // frost floors, crevasses crossed by ice bridges; below.)
        clearRock(.3f);
        if(layout==D::LayoutIce)dryAll(.3f);
        constexpr int RC=92;
        struct Seed2 {int x,y;};
        std::vector<Seed2> cs;
        const int lx0=(G.x0+4096)/RC-1,lx1=(G.x0+W+4096)/RC+1,ly0=(G.y0+4096)/RC-1,ly1=(G.y0+H+4096)/RC+1;
        const int lw=lx1-lx0+1;
        for(int cj=ly0;cj<=ly1;++cj)for(int ci=lx0;ci<=lx1;++ci) {
            const unsigned h=rnd(ci,cj,1);
            cs.push_back({ci*RC-4096+RC/2+int(h%unsigned(RC*2/3))-RC/3,cj*RC-4096+RC/2+int((h>>9)%unsigned(RC*2/3))-RC/3});
        }
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const int x=X(i),y=Y(i);
            // A grotto keeps the land's own floor (its pools stay level with their shores); an ice
            // land, dried, is smoothed.
            if(layout==D::LayoutIce)T[std::size_t(i)]=dat(i)+.45f*(g[i]-dat(i))+1.5f*gentle(x,y);
            if(!full(i))continue;
            const int ci=(x+4096)/RC,cj=(y+4096)/RC;
            long long d1=1ll<<60,d2=1ll<<60;int b1=-1,b2=-1;
            for(int dj=-1;dj<=1;++dj)for(int di=-1;di<=1;++di) {
                const int li=ci+di-lx0,lj=cj+dj-ly0;
                if(li<0 || lj<0 || li>=lw || lj>ly1-ly0)continue;
                const auto &q=cs[std::size_t(lj*lw+li)];
                const long long d=districts::square(x-q.x,y-q.y);
                if(d<d1){d2=d1;b2=b1;d1=d;b1=lj*lw+li;}else if(d<d2){d2=d;b2=lj*lw+li;}
            }
            if(b1<0 || b2<0)continue;
            const auto &a=cs[std::size_t(b1)],&b=cs[std::size_t(b2)];
            const float gap=std::sqrt(float(districts::square(a.x-b.x,a.y-b.y)));
            const float border=float(d2-d1)/(2.f*std::max(1.f,gap));
            // Thick walls between the chambers, opened by passes over about a third of their length.
            if(border<2.6f && grain26.at(float(x)*hgk,float(y)*hgk)<.10f)solid[i]=1;
        }
        // Great pillars, standing to the vault. 2.2.17: a floor with a design language (FloorDesign.h, every
        // themed floor) raises its own signature columns along its way instead (CavernRoute.inl), not a
        // pillar on every thirty-block square.
        constexpr int PL=30;
        const bool designed=floor_design::of(G.look)!=nullptr;
        for(int y=G.y0+PL/2;y<G.y0+H && !designed;y+=PL)for(int x=G.x0+PL/2;x<G.x0+W;x+=PL) {
            const unsigned h=rnd(x,y,2);
            if(h%100u>=46u)continue;
            const int cx=x+int((h>>8)%unsigned(PL-8))-(PL-8)/2,cy=y+int((h>>14)%unsigned(PL-8))-(PL-8)/2;
            const int r=2+int((h>>20)%4u);
            if(!G.inside(cx,cy) || edge[std::size_t(id(cx,cy))]<float(r+4))continue;
            for(int dy=-r-1;dy<=r+1;++dy)for(int dx=-r-1;dx<=r+1;++dx) {
                if(dx*dx+dy*dy>r*r+r || !inLand(cx+dx,cy+dy))continue;
                const int j=id(cx+dx,cy+dy);
                if(!full(j))continue;
                solid[j]=1;
                if(layout==D::LayoutIce)deco[std::size_t(j)]=DecoIce;
            }
        }
        for(int i=0;i<N;++i)if(wgt[std::size_t(i)]>.5f && kind[i]==1)vaultHi[std::size_t(i)]=1;
        if(layout==D::LayoutIce) {
            // Frost over the open floor (slick, pale), icicles under the vault.
            for(int i=0;i<N;++i)if(wgt[std::size_t(i)]>.4f && kind[i]==1 && !solid[i]) {
                deco[std::size_t(i)]=DecoFrost;
                if(rnd(X(i),Y(i),3)%3u==0)deco[std::size_t(i)]|=DecoIcicles;
            }
            // Frozen lakes: a sheet of ice at the lake's level over the water.
            const float lk=1.f/64.f;
            const Sampler pools(ls^0x31u,xa*lk,xb*lk,ya*lk,yb*lk);
            std::vector<float> dry(std::size_t(N),0.f);
            for(int i=0;i<N;++i) {
                const bool lakeCell=full(i) && !solid[i] && edge[std::size_t(i)]>=8.f &&
                    pools.at(float(X(i))*lk,float(Y(i))*lk)>.18f;
                dry[std::size_t(i)]=lakeCell?1e6f:0.f;
            }
            chamfer(dry,W,H);
            for(int i=0;i<N;++i) {
                if(dry[std::size_t(i)]<=0.f)continue;
                const float level=std::floor(dat(i)+1.5f*gentle(X(i),Y(i)));
                T[std::size_t(i)]=level;fixedT[std::size_t(i)]=1;
                const float bed=std::max(float(groundMin(i)),level-std::min(6.f,1.f+.8f*dry[std::size_t(i)]));
                if(level-bed>=2.f){deckUnder[std::size_t(i)]=static_cast<signed char>(bed);deco[std::size_t(i)]=DecoIceSheet;}
            }
            // Crevasses: narrow, deep cracks that rise to the floor at their ends, crossed by ice bridges.
            for(int k2=0;k2<2;++k2) {
                const unsigned h=rnd(k2,7,4);
                const float aC=float(eStart)+float(eMax-eStart)*(.35f+.3f*float(k2))+float(h%20u)-10.f;
                const float ang=(float((h>>6)%100u)/100.f-.5f)*.9f;
                const float len=float(landW)*.8f;
                for(int i=0;i<N;++i) {
                    if(!full(i) || solid[i] || fixedT[std::size_t(i)])continue;
                    const float a=float(along(X(i),Y(i)))-aC,c=float(X(i));
                    const float u=c*std::cos(ang)+a*std::sin(ang),v=std::fabs(-c*std::sin(ang)+a*std::cos(ang)+4.f*std::sin(c/17.f+float(h&7u)));
                    const float half=3.f+1.5f*std::sin(u/13.f);
                    if(std::fabs(u)>len || v>half)continue;
                    const float depth=(T[std::size_t(i)]-float(groundMin(i))-1.f)*ease((len-std::fabs(u))/24.f);
                    const float bottom=T[std::size_t(i)]-depth;
                    if(std::fmod(std::fabs(u)+40.f,46.f)<4.f && depth>4.f) {   // an ice bridge
                        deckUnder[std::size_t(i)]=static_cast<signed char>(bottom);deco[std::size_t(i)]=DecoIceDeck;
                        fixedT[std::size_t(i)]=2;continue;
                    }
                    T[std::size_t(i)]=bottom;fixedT[std::size_t(i)]=2;
                }
            }
            // Ice spires on the open floor (2.2.17: not on a designed floor; its ice clusters stand with intent).
            for(int y=G.y0+11;y<G.y0+H && !designed;y+=22)for(int x=G.x0+11;x<G.x0+W;x+=22) {
                const unsigned h=rnd(x,y,5);
                if(h%100u>=40u)continue;
                const int cx=x+int((h>>8)%11u)-5,cy=y+int((h>>12)%11u)-5;
                if(!G.inside(cx,cy) || !full(id(cx,cy)) || solid[id(cx,cy)] || deckUnder[std::size_t(id(cx,cy))]!=-128)continue;
                mark(Spire,cx,cy,2+int((h>>16)%2u),0,8+int((h>>18)%12u),7,(h>>22)%3u==0,8);
            }
        } else {
            // A grotto's own growth: a cluster of glowing stalagmites in some chambers (2.2.17: not on a
            // designed floor).
            for(int y=G.y0+17;y<G.y0+H && !designed;y+=34)for(int x=G.x0+17;x<G.x0+W;x+=34) {
                const unsigned h=rnd(x,y,6);
                if(h%100u>=30u)continue;
                const int cx=x+int((h>>8)%13u)-6,cy=y+int((h>>12)%13u)-6;
                if(!G.inside(cx,cy) || !full(id(cx,cy)) || solid[id(cx,cy)] || edge[std::size_t(id(cx,cy))]<8.f)continue;
                mark(Stalagmite,cx,cy,2,0,6+int((h>>16)%9u),0,true,6);
            }
        }
        break;
    }
    case D::LayoutLabyrinth: {
        // A true maze: a grid of five-wide corridors between three-thick walls, carved by a seeded
        // depth-first walk (every corridor reaches every other, with dead ends), then a few loops,
        // rooms of two by two or three by three cells, and ways in from the land round it.
        clearRock(.3f);dryAll(.3f);
        constexpr int P=8,Lane=5;
        const int ox=G.x0+int(rnd(1,1,7)%unsigned(P)),oy=G.y0+int(rnd(2,2,7)%unsigned(P));
        const int mw=(G.x0+W-ox)/P+1,mh=(G.y0+H-oy)/P+1;
        auto cellOf=[&](int mi,int mj){return mj*mw+mi;};
        std::vector<unsigned char> ok(std::size_t(mw*mh),0),passE(std::size_t(mw*mh),0),passN(std::size_t(mw*mh),0),room(std::size_t(mw*mh),0);
        for(int mj=0;mj<mh;++mj)for(int mi=0;mi<mw;++mi) {
            bool all=true;
            for(int v=0;v<P && all;++v)for(int u=0;u<P;++u) {
                const int x=ox+mi*P+u,y=oy+mj*P+v;
                if(!G.inside(x,y) || !full(id(x,y))){all=false;break;}
            }
            ok[std::size_t(cellOf(mi,mj))]=all;
        }
        // The walk.
        std::vector<int> comp(std::size_t(mw*mh),-1);
        int comps=0;
        std::vector<int> stack;
        for(int start=0;start<mw*mh;++start) {
            if(!ok[std::size_t(start)] || comp[std::size_t(start)]>=0)continue;
            comp[std::size_t(start)]=comps;stack.assign(1,start);
            unsigned step=0;
            while(!stack.empty()) {
                const int c0=stack.back(),mi=c0%mw,mj=c0/mw;
                int options[4],n=0;
                const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(int d=0;d<4;++d) {
                    const int ni=mi+nb[d][0],nj=mj+nb[d][1];
                    if(ni<0 || nj<0 || ni>=mw || nj>=mh)continue;
                    const int c1=cellOf(ni,nj);
                    if(ok[std::size_t(c1)] && comp[std::size_t(c1)]<0)options[n++]=d;
                }
                if(!n){stack.pop_back();continue;}
                // Long runs and sharp turns: keep on the same heading two times in three.
                int d=options[rnd(c0,int(step++),8)%unsigned(n)];
                const int ni=mi+nb[d][0],nj=mj+nb[d][1],c1=cellOf(ni,nj);
                if(d==0)passE[std::size_t(c0)]=1;else if(d==1)passE[std::size_t(c1)]=1;
                else if(d==2)passN[std::size_t(c0)]=1;else passN[std::size_t(c1)]=1;
                comp[std::size_t(c1)]=comps;stack.push_back(c1);
            }
            ++comps;
        }
        // Loops: one wall in twelve between two corridors falls.
        for(int mj=0;mj<mh;++mj)for(int mi=0;mi<mw;++mi) {
            const int c0=cellOf(mi,mj);
            if(!ok[std::size_t(c0)])continue;
            if(mi+1<mw && ok[std::size_t(c0+1)] && rnd(mi,mj,9)%12u==0)passE[std::size_t(c0)]=1;
            if(mj+1<mh && ok[std::size_t(c0+mw)] && rnd(mi,mj,10)%12u==0)passN[std::size_t(c0)]=1;
        }
        // Rooms: about one cell in forty heads a room of 2x2 or 3x3 cells.
        for(int mj=0;mj<mh;++mj)for(int mi=0;mi<mw;++mi) {
            const unsigned h=rnd(mi,mj,11);
            if(h%40u)continue;
            const int sz=2+int((h>>8)%2u);
            bool all=true;
            for(int b=0;b<sz && all;++b)for(int a=0;a<sz;++a)
                if(mi+a>=mw || mj+b>=mh || !ok[std::size_t(cellOf(mi+a,mj+b))] || room[std::size_t(cellOf(mi+a,mj+b))]){all=false;break;}
            if(!all)continue;
            for(int b=0;b<sz;++b)for(int a=0;a<sz;++a) {
                const int c0=cellOf(mi+a,mj+b);
                room[std::size_t(c0)]=static_cast<unsigned char>(1+(a==0 && b==0?1:0));
                if(a+1<sz)passE[std::size_t(c0)]=2;
                if(b+1<sz)passN[std::size_t(c0)]=2;
            }
            // A room is lit: a lamp post in its middle, and a waymark for the survey.
            const int rx=ox+mi*P+(sz*P-(P-Lane))/2,ry=oy+mj*P+(sz*P-(P-Lane))/2;
            mark(LampPost,rx,ry,0,0,5,0,true,5);
            if(G.inside(rx,ry))layoutGoals.push_back(id(rx,ry));
        }
        // Ways in: about one border cell in five opens onto the land round the maze; every
        // separate maze gets at least two.
        std::vector<int> doors(std::size_t(comps),0);
        for(int pass=0;pass<2;++pass)for(int mj=0;mj<mh;++mj)for(int mi=0;mi<mw;++mi) {
            const int c0=cellOf(mi,mj);
            if(!ok[std::size_t(c0)])continue;
            const int cc=comp[std::size_t(c0)];
            if(pass==1 && doors[std::size_t(cc)]>=2)continue;
            const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(int d=0;d<4;++d) {
                const int ni=mi+nb[d][0],nj=mj+nb[d][1];
                if(ni>=0 && nj>=0 && ni<mw && nj<mh && ok[std::size_t(cellOf(ni,nj))])continue;
                // The far side must be open land (not the land's outer rock).
                const int fx=ox+mi*P+Lane/2+nb[d][0]*P,fy=oy+mj*P+Lane/2+nb[d][1]*P;
                if(!inLand(fx,fy) || solid[id(fx,fy)])continue;
                if(pass==0 && rnd(mi,mj,12+d)%5u)continue;
                if(ni>=0 && nj>=0 && ni<mw && nj<mh) {
                    if(d==0)passE[std::size_t(c0)]=1;else if(d==1)passE[std::size_t(cellOf(ni,nj))]=1;
                    else if(d==2)passN[std::size_t(c0)]=1;else passN[std::size_t(cellOf(ni,nj))]=1;
                    ++doors[std::size_t(cc)];
                    if(pass==1)break;
                }
            }
        }
        // Lay it out.
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const int x=X(i),y=Y(i);
            T[std::size_t(i)]=dat(i)+2.f*gentle(x,y);
            if(x<ox || y<oy)continue;
            const int mi=(x-ox)/P,mj=(y-oy)/P,u=(x-ox)%P,v=(y-oy)%P;
            if(mi>=mw || mj>=mh)continue;
            const int c0=cellOf(mi,mj);
            const bool here=ok[std::size_t(c0)]!=0;
            const bool east=mi+1<mw && ok[std::size_t(c0+1)],north2=mj+1<mh && ok[std::size_t(c0+mw)];
            const bool any=here || east || north2 || (mi+1<mw && mj+1<mh && ok[std::size_t(c0+mw+1)]);
            if(!any)continue;
            bool wallHere=false;
            if(u>=Lane && v>=Lane)wallHere=true;                                   // a corner pier
            else if(u>=Lane)wallHere=(here || east) && !passE[std::size_t(c0)];   // the east wall
            else if(v>=Lane)wallHere=(here || north2) && !passN[std::size_t(c0)]; // the north wall
            if(!wallHere && !here)continue;
            if(u>=Lane && v>=Lane && room[std::size_t(c0)] && passE[std::size_t(c0)]==2 && passN[std::size_t(c0)]==2 &&
               mi+1<mw && mj+1<mh && room[std::size_t(c0+1)] && room[std::size_t(c0+mw)])wallHere=false;   // inside a room
            if(wallHere && wgt[std::size_t(i)]>=.5f){solid[i]=1;deco[std::size_t(i)]=DecoMasonry;
                         if(u>=Lane && v>=Lane && rnd(x/P,y/P,13)%9u==0)deco[std::size_t(i)]|=DecoSconce;continue;}
            if(!full(i) || wallHere)continue;
            solid[i]=0;deco[std::size_t(i)]=DecoMasonry;
            if(room[std::size_t(c0)]){ceilCap[std::size_t(i)]=16;}
            else {narrow[std::size_t(i)]=1;ceilCap[std::size_t(i)]=11;}
        }
        break;
    }
    case D::LayoutWarrens: {
        // Burrows: the rock is whole but for small dens, each joined to its nearest by narrow
        // twisting tunnels, and the warren opens onto the land round it in a few places.
        dryAll(.3f);
        for(int i=0;i<N;++i)if(kind[i]==1 && !cupCell[i])T[std::size_t(i)]=dat(i)+2.5f*gentle(X(i),Y(i))+
            .8f*grain26.at(float(X(i))*hgk,float(Y(i))*hgk);
        findOutside();
        fillAll();
        std::vector<Node> dens;
        // 2.2.18 (the player: "super narrow corridors with narrow openings"): the burrows' dens are halls (r 9-15, about
        // 44 apart) and their tunnels are eight wide or so, not one body.
        constexpr int DS=44;
        for(int y=G.y0+DS/2;y<G.y0+H;y+=DS)for(int x=G.x0+DS/2;x<G.x0+W;x+=DS) {
            const unsigned h=rnd(x,y,14);
            if(h%100u<22u)continue;
            const int cx=x+int((h>>8)%15u)-7,cy=y+int((h>>12)%15u)-7,r=9+int((h>>16)%7u);
            if(!G.inside(cx,cy) || edge[std::size_t(id(cx,cy))]<float(r+2))continue;
            dens.push_back({cx,cy,r,T[std::size_t(id(cx,cy))]});
        }
        auto tunnel=[&](float x0f,float y0f,float x1f,float y1f,unsigned salt) {
            const float dx=x1f-x0f,dy=y1f-y0f,len=std::max(1.f,std::sqrt(dx*dx+dy*dy));
            const float nx=-dy/len,ny=dx/len;
            const unsigned h=hash(ls^salt,int(x0f),int(y1f));
            const float amp=std::min(9.f,len/4.f)*(.5f+float(h%50u)/100.f),waves=1.f+float((h>>8)%3u),ph=float((h>>12)%628u)*.01f;
            const int steps=int(len*2.f);
            for(int t=0;t<=steps;++t) {
                const float u=float(t)/float(steps);
                const float off=amp*std::sin(3.14159f*u*waves+ph)*std::sin(3.14159f*u);
                const float px=x0f+dx*u+nx*off,py=y0f+dy*u+ny*off;
                const float r=3.6f+.8f*std::sin(u*17.f+ph);
                const int R=5;
                for(int oy=-R;oy<=R;++oy)for(int ox=-R;ox<=R;++ox) {
                    if(float(ox*ox+oy*oy)>r*r+.3f)continue;
                    const int x=int(std::lround(px))+ox,y=int(std::lround(py))+oy;
                    if(!inLand(x,y))continue;
                    const int j=id(x,y);
                    if(!solid[j] && !full(j))continue;
                    solid[j]=0;narrow[std::size_t(j)]=1;
                }
            }
        };
        for(const auto &d:dens) {
            for(int dy=-d.r;dy<=d.r;++dy)for(int dx=-d.r;dx<=d.r;++dx) {
                const float w=std::sqrt(float(dx*dx+dy*dy))+1.2f*grain26.at(float(d.x+dx)*.2f,float(d.y+dy)*.2f);
                if(w>float(d.r) || !inLand(d.x+dx,d.y+dy))continue;
                const int j=id(d.x+dx,d.y+dy);
                solid[j]=0;T[std::size_t(j)]-=1.f-w/float(d.r);
            }
            layoutGoals.push_back(id(d.x,d.y));
        }
        for(const auto &e:network(dens,4,64.f,22,0x77u))
            tunnel(float(dens[std::size_t(e.a)].x),float(dens[std::size_t(e.a)].y),float(dens[std::size_t(e.b)].x),float(dens[std::size_t(e.b)].y),0x51u);
        // Ways out to the land round it: every den within 40 of it, at most one in three.
        int ways=0;
        std::vector<std::pair<int,int>> byNear;
        for(int k2=0;k2<int(dens.size());++k2)byNear.push_back({outsideD[std::size_t(id(dens[std::size_t(k2)].x,dens[std::size_t(k2)].y))],k2});
        std::sort(byNear.begin(),byNear.end());
        for(const auto &q:byNear) {
            const auto &d=dens[std::size_t(q.second)];
            const int o=outside[std::size_t(id(d.x,d.y))];
            if(o<0 || q.first>40)break;
            if(ways>=4 && rnd(d.x,d.y,15)%2u)continue;
            tunnel(float(d.x),float(d.y),float(X(o)),float(Y(o)),0x52u);
            ++ways;
        }
        // Each den has a glow of fungus or a lamp, for the dark.
        for(const auto &d:dens)if(rnd(d.x,d.y,16)%3u==0)mark(LampPost,d.x+1,d.y,0,0,4,0,true,4);
        break;
    }
    case D::LayoutChasm: {
        // A rift: the land rises to high rims either side of a deep gorge that winds the length
        // of it, stepping down in ledges to a river, a lava flow or a dry bed far below; ramps run
        // down its walls and rope or stone bridges span it.
        clearRock(.3f);dryAll(.3f);
        const float ph=float(rnd(3,3,17)%628u)*.01f,ph2=float(rnd(4,4,17)%628u)*.01f;
        const float span=float(landW-46);
        auto meander=[&](float a){return std::clamp(span*.42f*std::sin(a/97.f+ph)+span*.18f*std::sin(a/41.f+ph2),-span,span);};
        // The gorge winds clear of the camps, the den and the set-pieces (route above).
        const int ra0=eStart-4,ra1=eMax+4;
        const auto gorge=route(ra0,ra1,20.f,meander);
        auto centreAt=[&](float a){
            const float t=std::clamp(a-float(ra0),0.f,float(gorge.size()-1));
            const int r=int(t);const float f=t-float(r);
            return gorge[std::size_t(r)]+(r+1<int(gorge.size())?(gorge[std::size_t(r+1)]-gorge[std::size_t(r)])*f:0.f);
        };
        auto halfAt=[&](float a){return 14.f+5.f*std::sin(a/53.f+ph2*1.7f);};
        const float rise=11.f+float(rnd(5,5,17)%4u);
        const float a0=float(eStart+24),a1=float(eMax-14);
        auto rimAt=[&](int row,float a){return float(-drop[std::size_t(row)])+rise*ease((a-float(eStart))/56.f);};
        auto depthAt=[&](int i,float a){
            const float rim=rimAt(i/W,a),bottom=float(groundMin(i))+1.f;
            return (rim-bottom)*ease((a-a0)/34.f)*ease((a1-a)/34.f);
        };
        auto profile=[&](int i,float a,float off,float hw){
            const float rim=rimAt(i/W,a),D2=depthAt(i,a);
            if(off<hw*.38f)return rim-D2;
            if(off<hw*.70f)return rim-D2*.58f;
            if(off<hw)return rim-D2*.24f;
            return rim+.35f*(g[i]-dat(i));
        };
        // Bridges, and the ramps between them.
        std::vector<float> bridges;
        for(float ab=a0+70.f;ab<a1-24.f;ab+=74.f)bridges.push_back(ab);
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const float a=float(along(X(i),Y(i))),hw=halfAt(a),off=std::fabs(float(X(i))-centreAt(a));
            float h=profile(i,a,off,hw);
            bool nearBridge=false;
            for(float ab:bridges)if(std::fabs(a-ab)<9.f && off<hw+9.f)nearBridge=true;
            if(off>=hw && nearBridge)h=rimAt(i/W,a);
            T[std::size_t(i)]=h;
            if(off<hw && full(i) && depthAt(i,a)>6.f) {
                if(off<hw*.38f) {
                    if(liquid==D::LiquidWater)water[i]=static_cast<signed char>(std::lround(h)+2);
                    else if(liquid==D::LiquidLava)deco[std::size_t(i)]=DecoLava;
                }
                narrow[std::size_t(i)]=off>=hw*.38f;
            }
        }
        for(std::size_t k2=0;k2<bridges.size();++k2) {
            const float ab=bridges[k2];
            const bool stoneDeck=rnd(int(k2),1,18)%2u==0;
            for(int i=0;i<N;++i) {
                if(!full(i))continue;
                const float a=float(along(X(i),Y(i)));
                if(std::fabs(a-ab)>2.5f)continue;
                const float hw=halfAt(a),off=std::fabs(float(X(i))-centreAt(a));
                if(off>hw+1.f)continue;
                const float deckAt=rimAt(i/W,ab),below=profile(i,a,off,hw);
                if(deckAt-below<4.f)continue;
                T[std::size_t(i)]=deckAt;fixedT[std::size_t(i)]=2;water[i]=-128;
                const float under=stoneDeck?std::max(below,deckAt-2.f-7.f*(off/hw)*(off/hw)):deckAt-2.f;
                deckUnder[std::size_t(i)]=static_cast<signed char>(std::lround(std::max(below,under)));
                deco[std::size_t(i)]=static_cast<unsigned char>((stoneDeck?DecoStoneDeck:DecoPlanks)|(std::fabs(a-ab)>1.5f?DecoRail:0));
            }
        }
        // Ramps down the walls, from the rim to the bed, on alternate sides between the bridges.
        int side=1;
        for(float ar=a0+30.f;ar<a1-50.f;ar+=74.f,side=-side) {
            const int iMid=id(std::clamp(int(centreAt(ar)),G.x0,G.x0+W-1),std::clamp(yOf(int(ar)),G.y0,G.y0+H-1));
            const float D2=depthAt(iMid,ar+20.f),len=std::max(24.f,D2/.7f+4.f);
            auto cellAt=[&](float fx,float fy){return id(std::clamp(int(std::lround(fx)),G.x0,G.x0+W-1),std::clamp(int(std::lround(fy)),G.y0,G.y0+H-1));};
            float px=centreAt(ar)+float(side)*(halfAt(ar)+2.f),py=float(yOf(int(ar)));
            const float ex=centreAt(ar+len)+float(side)*halfAt(ar+len)*.18f,ey=float(yOf(int(ar+len)));
            const float hStart=T[std::size_t(cellAt(px,py))],hEnd=T[std::size_t(cellAt(ex,ey))];
            if(hStart-hEnd<4.f)continue;
            const int pieces=8;
            for(int t=1;t<=pieces;++t) {
                const float u=float(t)/float(pieces),a=ar+len*u;
                const float qx=centreAt(a)+float(side)*halfAt(a)*(1.08f-.9f*u),qy=float(yOf(int(a)));
                band(px,py,qx,qy,hStart+(hEnd-hStart)*float(t-1)/float(pieces),hStart+(hEnd-hStart)*u,2.f,true);
                px=qx;py=qy;
            }
            layoutGoals.push_back(cellAt(px,py));
        }
        break;
    }
    case D::LayoutTerraces: {
        // Stepped pits: the land stands high and falls in level rings, three blocks a tier, into a
        // great pit (and lesser ones), each tier joined to the next by a ramp that turns as it goes
        // down; a pool, a lava pan or bare rock at the bottom.
        clearRock(.3f);dryAll(.3f);
        struct Pit {float x,y,r,step;float turn;};
        std::vector<Pit> pits;
        {
            const float aMid=float(eStart)+float(eMax-eStart)*.5f;
            const float r=std::clamp(std::min(float(eMax-eStart)*.3f,float(landW)-30.f),40.f,88.f);
            const float cx=(float(rnd(6,6,19)%100u)/100.f-.5f)*std::max(0.f,float(landW)-r-30.f);
            pits.push_back({cx,float(yOf(int(aMid))),r,7.f,float(rnd(7,7,19)%628u)*.01f});
        }
        for(int y=G.y0+40;y<G.y0+H;y+=74)for(int x=G.x0+40;x<G.x0+W;x+=74) {
            const unsigned h=rnd(x,y,20);
            if(h%100u>=45u)continue;
            const float px=float(x+int((h>>8)%31u)-15),py=float(y+int((h>>14)%31u)-15),r=18.f+float((h>>20)%11u);
            bool clear=true;
            for(const auto &q:pits)if(std::hypot(px-q.x,py-q.y)<q.r+r+10.f)clear=false;
            if(clear)pits.push_back({px,py,r,6.f,float((h>>4)%628u)*.01f});
        }
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const float x=float(X(i)),y=float(Y(i)),top=dat(i)+10.f;
            T[std::size_t(i)]=top+.4f*(g[i]-dat(i));
            for(const auto &q:pits) {
                const float d=std::hypot(x-q.x,y-q.y);
                if(d>=q.r)continue;
                const float bottom=float(groundMin(i))+1.f;
                const int tiers=std::max(1,int((top-bottom)/3.f));
                const float u=(q.r-d)/q.step;
                const int t=int(u);
                const float frac=u-float(t);
                float h=top-3.f*float(std::min(t,tiers));
                // The ramp of this tier: a sector that turns tier by tier.
                const float ang=std::atan2(y-q.y,x-q.x),at=q.turn+2.1f*float(t);
                if(t<tiers && angleGap(ang,at)*std::max(d,1.f)<2.6f)h=top-3.f*(float(t)+frac);
                T[std::size_t(i)]=h;
                if(full(i) && t>=tiers) {
                    if(liquid==D::LiquidWater){water[i]=static_cast<signed char>(std::lround(h)+1);T[std::size_t(i)]=h-1.f;}
                    else if(liquid==D::LiquidLava)deco[std::size_t(i)]=DecoLava;
                }
                if(full(i) && t<tiers && frac<.25f)flag[i]|=Ledge;
                if(full(i) && t>=tiers-1 && liquid==D::LiquidWater)bank[i]=1;
                break;
            }
        }
        for(const auto &q:pits) {
            const int px=int(q.x),py=int(q.y);
            if(G.inside(px,py) && full(id(px,py)))layoutGoals.push_back(id(px,py));
        }
        break;
    }
    case D::LayoutLake: {
        // A sunken land: wide still water at the level of the land's low ground, broken by islands
        // and rock (its passages flooded), with beaches; the land bars where the descent steps the
        // water down are causeways.
        dryAll(.3f);
        const float lk=1.f/72.f,lk2=1.f/23.f;
        const Sampler lakes(ls^0x41u,xa*lk,xb*lk,ya*lk,yb*lk),isles(ls^0x42u,xa*lk2,xb*lk2,ya*lk2,yb*lk2);
        auto bandOf=[&](int row){return std::floor(float(-drop[std::size_t(std::clamp(row,0,H-1))])/6.f)*6.f;};
        // Dry ground stands over the water of every band within three rows (the causeway bars).
        auto shoreOf=[&](int row){float m=-1e9f;for(int r2=row-3;r2<=row+3;++r2)m=std::max(m,bandOf(r2));return m;};
        std::vector<float> wet(std::size_t(N),0.f),dryD(std::size_t(N),0.f);
        for(int i=0;i<N;++i) {
            if(!full(i) || solid[i] || edge[std::size_t(i)]<6.f)continue;
            const int row=i/W;
            bool bar=false;
            for(int r2=row-2;r2<=row+2;++r2)if(r2>=0 && r2<H && bandOf(r2)!=bandOf(row))bar=true;
            if(bar)continue;
            const float m=lakes.at(float(X(i))*lk,float(Y(i))*lk)+.35f*isles.at(float(X(i))*lk2,float(Y(i))*lk2);
            if(m>-.10f)wet[std::size_t(i)]=1.f;
        }
        for(int i=0;i<N;++i){dryD[std::size_t(i)]=wet[std::size_t(i)]>0.f?0.f:1e6f;wet[std::size_t(i)]=wet[std::size_t(i)]>0.f?1e6f:0.f;}
        chamfer(wet,W,H);chamfer(dryD,W,H);
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const float level=(wet[std::size_t(i)]>0.f?bandOf(i/W):shoreOf(i/W))-1.f;
            if(wet[std::size_t(i)]>0.f) {
                T[std::size_t(i)]=std::max(float(groundMin(i)),level-std::min(6.f,1.f+.7f*wet[std::size_t(i)]));
                water[i]=static_cast<signed char>(level);
            } else {
                const float natural=dat(i)+.6f*(g[i]-dat(i))+1.5f;
                T[std::size_t(i)]=std::max(level+1.f,std::min(natural,level+1.f+.55f*dryD[std::size_t(i)]));
                if(dryD[std::size_t(i)]<4.f)bank[i]=1;
            }
        }
        // A few lamps on the islands.
        for(int y=G.y0+20;y<G.y0+H;y+=40)for(int x=G.x0+20;x<G.x0+W;x+=40) {
            const unsigned h=rnd(x,y,21);
            const int cx=x+int(h%17u)-8,cy=y+int((h>>6)%17u)-8;
            if(!G.inside(cx,cy) || !full(id(cx,cy)) || wet[std::size_t(id(cx,cy))]>0.f || dryD[std::size_t(id(cx,cy))]>6.f || solid[id(cx,cy)])continue;
            if((h>>12)%3u==0)mark(LampPost,cx,cy,0,0,4,0,true,4);
            layoutGoals.push_back(id(cx,cy));
        }
        break;
    }
    case D::LayoutRuins: {
        // A dead city: a grid of paved streets round blocks of fallen houses, open plazas, heaps
        // of rubble and a palace at its heart; a drowned city's streets run as canals with bridges.
        clearRock(.3f);dryAll(.3f);
        constexpr int PB=22,Lane=5;
        const int ox=G.x0+int(rnd(1,2,22)%unsigned(PB)),oy=G.y0+int(rnd(2,1,22)%unsigned(PB));
        auto cityT=[&](int i){return dat(i)+1.2f*gentle(X(i),Y(i));};
        // The palace's precinct: the full 2x2 blocks nearest the heart of the land.
        const float pa=float(eStart)+float(eMax-eStart)*.55f;
        int palI=-1,palJ=-1;float best=1e9f;
        for(int bj=0;bj*PB<H+PB;++bj)for(int bi=0;bi*PB<W+PB;++bi) {
            const int x0b=ox+bi*PB,y0b=oy+bj*PB;
            bool all=true;
            for(int v=0;v<2*PB && all;v+=3)for(int u=0;u<2*PB;u+=3)if(!G.inside(x0b+u,y0b+v) || !full(id(x0b+u,y0b+v))){all=false;break;}
            if(!all)continue;
            const float d=std::hypot(float(x0b+PB),float(along(x0b+PB,y0b+PB))-pa);
            if(d<best){best=d;palI=bi;palJ=bj;}
        }
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const int x=X(i),y=Y(i);
            T[std::size_t(i)]=cityT(i);
            if(!full(i) || x<ox || y<oy)continue;
            const int bi=(x-ox)/PB,bj=(y-oy)/PB,u=(x-ox)%PB,v=(y-oy)%PB;
            const bool palace=(bi==palI || bi==palI+1) && (bj==palJ || bj==palJ+1);
            const bool street=u<Lane || v<Lane;
            narrow[std::size_t(i)]=1;
            if(palace) {
                const bool outer=(bi==palI && u<Lane) || (bj==palJ && v<Lane);
                if(!outer){T[std::size_t(i)]+=1.f;deco[std::size_t(i)]=DecoPaving;continue;}
            }
            if(street) {
                deco[std::size_t(i)]=DecoPaving;
                // A drowned city: every third north-south street is a canal, bridged at the crossings.
                if(liquid==D::LiquidWater && u<Lane && u>=1 && u<=3 && ((bi+1000)%3)==1) {
                    const float level=T[std::size_t(i)];
                    if(v<Lane){deckUnder[std::size_t(i)]=static_cast<signed char>(std::lround(level-3.f));deco[std::size_t(i)]=DecoStoneDeck|DecoRail;
                               water[i]=static_cast<signed char>(std::lround(level-1.f));fixedT[std::size_t(i)]=2;continue;}
                    T[std::size_t(i)]=level-3.f;water[i]=static_cast<signed char>(std::lround(level-1.f));deco[std::size_t(i)]=DecoNone;
                    narrow[std::size_t(i)]=0;
                }
                continue;
            }
            const unsigned h=rnd(bi,bj,23);
            const unsigned use=h%100u;
            T[std::size_t(i)]+=1.f;   // the blocks stand a kerb over the streets
            if(use<16u)deco[std::size_t(i)]=DecoPaving;   // a plaza
            else if(use<30u) {                             // a heap of rubble
                const float cx=float(Lane+(PB-Lane)/2),cy=cx;
                const float d=std::hypot(float(u)-cx,float(v)-cy);
                if(d<6.f)T[std::size_t(i)]+=std::floor(2.4f*(1.f-d/6.f));
            } else if(use<38u)narrow[std::size_t(i)]=0;   // an overgrown yard
        }
        // The buildings.
        for(int bj=0;bj*PB<H+PB;++bj)for(int bi=0;bi*PB<W+PB;++bi) {
            const int x0b=ox+bi*PB+Lane,y0b=oy+bj*PB+Lane,inner=PB-Lane;
            if((bi==palI || bi==palI+1) && (bj==palJ || bj==palJ+1))continue;
            const unsigned h=rnd(bi,bj,23),use=h%100u;
            if(!G.inside(x0b+inner/2,y0b+inner/2) || !full(id(x0b+inner/2,y0b+inner/2)))continue;
            if(use<16u) {   // a plaza: a lit stele, and a well of a fountain
                mark(Stele,x0b+inner/2,y0b+inner/2,2,0,7,0,true,6);
                layoutGoals.push_back(id(x0b+inner/2,y0b+inner/2));
                continue;
            }
            if(use<30u){mark(Pillar,x0b+3,y0b+inner-4,2,0,2+int((h>>8)%3u),0,false,3);continue;}
            if(use<38u)continue;
            // Houses: one to four in the block's quarters, doors to the nearer street.
            for(int q=0;q<4;++q) {
                const unsigned hq=hash(h,q,5);
                if(hq%100u<22u)continue;
                const int qx=q&1,qy=q>>1;
                const int hx=2+int((hq>>8)%2u),hy=2+int((hq>>10)%2u);
                const int cx=x0b+(qx?inner-1-(hx+1):hx+1),cy=y0b+(qy?inner-1-(hy+1):hy+1);
                if(!G.inside(cx,cy) || !full(id(cx,cy)))continue;
                const int door=(hq>>12)%2u?(qx?0:1):(qy?2:3);
                const int paint=int((hq>>14)%4u);
                const bool ruined=(hq>>16)%10u<7u;
                mark(House,cx,cy,hx,hy,6+int((hq>>18)%4u),door|(paint<<2),!ruined,5,ruined?1:0);
            }
        }
        if(palI>=0) {
            const int cx=ox+palI*PB+PB+Lane/2,cy=oy+palJ*PB+PB+Lane/2;
            mark(Hall,cx,cy+3,11,8,15,3|(2<<2),true,6);
            for(int q=-2;q<=2;++q)if(q)mark(Pillar,cx+q*5,cy-9,2,0,127,0,q==-1 || q==1,4);
            mark(LampPost,cx-3,cy-12,0,0,5,0,true,5);mark(LampPost,cx+3,cy-12,0,0,5,0,true,5);
            if(G.inside(cx,cy-10))layoutGoals.push_back(id(cx,cy-10));
        }
        break;
    }
    case D::LayoutHalls: {
        // A fortress hewn in the rock: rooms on a grid, joined by straight corridors (a spanning
        // tree, and a share of loops), gateposts at their doors, a great keep with colonnades and a
        // raised dais, and gates out to the land round it. Dressed stone walls, built ceilings.
        dryAll(.3f);
        constexpr int PR=30;
        const int ox=G.x0+int(rnd(3,1,24)%unsigned(PR)),oy=G.y0+int(rnd(1,3,24)%unsigned(PR));
        const int rw=(G.x0+W-ox)/PR+1,rh=(G.y0+H-oy)/PR+1;
        struct Room {int x,y,hx,hy,cap;float level;bool ok=false,keep=false;};
        std::vector<Room> rooms(std::size_t(rw*rh));
        const float ka=float(eStart)+float(eMax-eStart)*.62f;
        int keepAt=-1;float best=1e9f;
        for(int rj=0;rj<rh;++rj)for(int ri=0;ri<rw;++ri) {
            auto &r=rooms[std::size_t(rj*rw+ri)];
            const unsigned h=rnd(ri,rj,25);
            r.x=ox+ri*PR+PR/2+int(h%7u)-3;r.y=oy+rj*PR+PR/2+int((h>>4)%7u)-3;
            r.hx=7+int((h>>8)%4u);r.hy=7+int((h>>12)%4u);r.cap=11+int((h>>16)%6u);
            bool all=true;
            for(int v=-r.hy-2;v<=r.hy+2 && all;v+=2)for(int u=-r.hx-2;u<=r.hx+2;u+=2)
                if(!G.inside(r.x+u,r.y+v) || !full(id(r.x+u,r.y+v))){all=false;break;}
            r.ok=all;
            if(!all)continue;
            r.level=std::round(dat(id(r.x,r.y))+1.5f*gentle(r.x,r.y));
            const float d=std::hypot(float(r.x),float(along(r.x,r.y))-ka);
            if(d<best){best=d;keepAt=rj*rw+ri;}
        }
        if(keepAt>=0) {
            auto &k3=rooms[std::size_t(keepAt)];
            k3.keep=true;k3.hx=13;k3.hy=13;k3.cap=26;
            bool all=true;
            for(int v=-k3.hy-1;v<=k3.hy+1 && all;v+=2)for(int u=-k3.hx-1;u<=k3.hx+1;u+=2)
                if(!G.inside(k3.x+u,k3.y+v) || !full(id(k3.x+u,k3.y+v))){all=false;break;}
            if(!all){k3.hx=10;k3.hy=10;}
        }
        fillAll();
        for(int i=0;i<N;++i)if(full(i)){deco[std::size_t(i)]=DecoMasonry;T[std::size_t(i)]=dat(i)+1.5f*gentle(X(i),Y(i));}
        for(auto &r:rooms) {
            if(!r.ok)continue;
            for(int v=-r.hy;v<=r.hy;++v)for(int u=-r.hx;u<=r.hx;++u) {
                if(!inLand(r.x+u,r.y+v))continue;
                const int j=id(r.x+u,r.y+v);
                carve(j,r.level);ceilCap[std::size_t(j)]=static_cast<signed char>(r.cap);
                if(r.keep) {
                    vaultHi[std::size_t(j)]=1;
                    // The dais at the keep's far end (a step up, its edge one block).
                    if(along(r.x+u,r.y+v)>along(r.x,r.y)+4)T[std::size_t(j)]=r.level+1.f;
                }
            }
            if(r.keep) {
                for(int q=-2;q<=2;++q)for(int sgn:{-1,1})mark(Pillar,r.x+q*5,r.y+sgn*(r.hy-3),2,0,127,0,q==0,4);
                mark(Brazier,r.x,yOf(along(r.x,r.y)+r.hy-3),1,0,3,0,true,3);
            } else if(rnd(r.x,r.y,26)%2u==0)mark(Brazier,r.x,r.y,1,0,3,0,true,3);
            else {mark(LampPost,r.x-r.hx+2,r.y-r.hy+2,0,0,5,0,true,5);mark(LampPost,r.x+r.hx-2,r.y+r.hy-2,0,0,5,0,true,5);}
            layoutGoals.push_back(id(r.x,r.y));
        }
        // Corridors over a spanning tree of the room grid, and loops.
        std::vector<Node> nodes;std::vector<int> nodeRoom;
        for(int k2=0;k2<int(rooms.size());++k2)if(rooms[std::size_t(k2)].ok){nodes.push_back({rooms[std::size_t(k2)].x,rooms[std::size_t(k2)].y,0,0.f});nodeRoom.push_back(k2);}
        auto corridor=[&](const Room &a,const Room &b,bool gate) {
            const bool alongX=std::abs(a.x-b.x)>=std::abs(a.y-b.y);
            if(alongX) {
                const Room &l=a.x<b.x?a:b,&r=a.x<b.x?b:a;
                const int yc=(l.y+r.y)/2,x0c=l.x+l.hx,x1c=r.x-r.hx;
                for(int x=x0c;x<=x1c;++x)for(int dy=-2;dy<=2;++dy) {
                    if(!inLand(x,yc+dy))continue;
                    const int j=id(x,yc+dy);
                    const float u=x1c>x0c?float(x-x0c)/float(x1c-x0c):0.f;
                    carve(j,l.level+(r.level-l.level)*u);narrow[std::size_t(j)]=1;ceilCap[std::size_t(j)]=9;fixedT[std::size_t(j)]=1;
                }
                if(gate && &l==&a){mark(Pillar,x0c-3,yc-5,2,0,8,0,true,5);mark(Pillar,x0c-3,yc+5,2,0,8,0,false,5);}
            } else {
                const Room &l=a.y<b.y?a:b,&r=a.y<b.y?b:a;
                const int xc=(l.x+r.x)/2,y0c=l.y+l.hy,y1c=r.y-r.hy;
                for(int y=y0c;y<=y1c;++y)for(int dx=-2;dx<=2;++dx) {
                    if(!inLand(xc+dx,y))continue;
                    const int j=id(xc+dx,y);
                    const float u=y1c>y0c?float(y-y0c)/float(y1c-y0c):0.f;
                    carve(j,l.level+(r.level-l.level)*u);narrow[std::size_t(j)]=1;ceilCap[std::size_t(j)]=9;fixedT[std::size_t(j)]=1;
                }
                if(gate && &l==&a){mark(Pillar,xc-5,y0c-3,2,0,8,0,true,5);mark(Pillar,xc+5,y0c-3,2,0,8,0,false,5);}
            }
        };
        for(const auto &e:network(nodes,4,float(PR)*1.2f,25,0x88u)) {
            const auto &a=rooms[std::size_t(nodeRoom[std::size_t(e.a)])],&b=rooms[std::size_t(nodeRoom[std::size_t(e.b)])];
            corridor(a,b,rnd(e.a,e.b,27)%2u==0);
        }
        // Gates out: from rooms on the fortress's rim, a corridor runs out until it meets the land.
        findOutside();
        std::vector<std::pair<int,int>> byNear;
        for(int k2=0;k2<int(nodeRoom.size());++k2) {
            const auto &r=rooms[std::size_t(nodeRoom[std::size_t(k2)])];
            byNear.push_back({outsideD[std::size_t(id(r.x,r.y))],k2});
        }
        std::sort(byNear.begin(),byNear.end());
        int gates=0;
        for(const auto &q:byNear) {
            if(q.first>2*PR || (gates>=4 && rnd(q.second,9,28)%2u))continue;
            const auto &r=rooms[std::size_t(nodeRoom[std::size_t(q.second)])];
            const int o=outside[std::size_t(id(r.x,r.y))];
            if(o<0)continue;
            Room out=r;out.x=X(o);out.y=Y(o);out.hx=0;out.hy=0;out.level=float(std::lround(g[o]));
            // An L-shaped way: across, then along, so its walls stay straight.
            Room bend=r;bend.x=out.x;bend.y=r.y;bend.hx=2;bend.hy=2;bend.level=r.level+(out.level-r.level)*.5f;
            corridor(r,bend,false);corridor(bend,out,false);
            for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)if(inLand(bend.x+dx,bend.y+dy)){
                const int j=id(bend.x+dx,bend.y+dy);carve(j,bend.level);ceilCap[std::size_t(j)]=9;fixedT[std::size_t(j)]=1;}
            ++gates;
        }
        break;
    }
    case D::LayoutRoots: {
        // A root forest: organic columns of root (or stalk) with buttresses, rising to the vault where
        // canopies hang; a sunken stream winds between them, crossed by root bridges.
        clearRock(.3f);
        const bool caps=floorLook->base==4;
        constexpr int RG=24;
        std::vector<Node> trunks;
        for(int y=G.y0+RG/2;y<G.y0+H;y+=RG)for(int x=G.x0+RG/2;x<G.x0+W;x+=RG) {
            const unsigned h=rnd(x,y,29);
            if(h%100u>=62u)continue;
            const int cx=x+int((h>>8)%15u)-7,cy=y+int((h>>12)%15u)-7,r=2+int((h>>16)%4u);
            if(!G.inside(cx,cy) || edge[std::size_t(id(cx,cy))]<float(r+6))continue;
            trunks.push_back({cx,cy,r,float((h>>20)%628u)*.01f});
        }
        for(const auto &t:trunks) {
            const int R=t.r+5;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                if(!inLand(t.x+dx,t.y+dy))continue;
                const int j=id(t.x+dx,t.y+dy);
                if(!full(j))continue;
                const float d=std::sqrt(float(dx*dx+dy*dy)),a=std::atan2(float(dy),float(dx));
                // Four or five buttress roots run out from the trunk.
                const float lobe=std::pow(std::max(0.f,std::cos((a+t.h)*5.f)),6.f);
                if(d<=float(t.r)+.3f || (d<=float(t.r)+4.5f*lobe && lobe>.5f)) {
                    solid[j]=1;deco[std::size_t(j)]=caps?DecoStalk:DecoBark;
                } else if(d<=float(R)+6.f)deco[std::size_t(j)]|=DecoCanopy;
            }
        }
        for(int i=0;i<N;++i)if(wgt[std::size_t(i)]>.5f && kind[i]==1){vaultHi[std::size_t(i)]=1;if(!solid[i] && rnd(X(i)/4,Y(i)/4,30)%4u==0)deco[std::size_t(i)]|=DecoCanopy;}
        // The sunken stream and its root bridges.
        {
            const float aS=float(eStart)+float(eMax-eStart)*(.45f+float(rnd(8,8,31)%20u)/100.f);
            const float ph=float(rnd(9,9,31)%628u)*.01f;
            for(int i=0;i<N;++i) {
                if(!full(i))continue;
                const float c=float(X(i)),a=float(along(X(i),Y(i)));
                const float mid=aS+22.f*std::sin(c/47.f+ph)+8.f*std::sin(c/17.f+ph*2.f);
                const float off=std::fabs(a-mid),half=5.f+1.5f*std::sin(c/29.f);
                if(off>half+3.f)continue;
                solid[i]=0;deco[std::size_t(i)]&=static_cast<unsigned char>(~DecoMaterial);
                const float rim=T[std::size_t(i)];
                const float bed=std::max(float(groundMin(i)),rim-7.f);
                const float hgt=off<=half?bed:bed+(rim-bed)*ease((off-half)/3.f);
                if(std::fmod(std::fabs(c)+500.f,58.f)<4.f && rim-bed>4.f) {   // a root bridge
                    deckUnder[std::size_t(i)]=static_cast<signed char>(std::lround(hgt));deco[std::size_t(i)]=DecoRootDeck;
                    fixedT[std::size_t(i)]=2;continue;
                }
                T[std::size_t(i)]=hgt;fixedT[std::size_t(i)]=2;
                if(off<=half-1.f)water[i]=static_cast<signed char>(std::lround(bed)+1);
                else if(off<=half)bank[i]=1;
            }
            // The stream climbs out at the land's edges: ramps every 60 blocks along its banks.
            for(float c=float(G.x0)+30.f;c<float(G.x0+W)-30.f;c+=60.f) {
                const float mid=aS+22.f*std::sin(c/47.f+ph)+8.f*std::sin(c/17.f+ph*2.f);
                const float half=5.f+1.5f*std::sin(c/29.f);
                const int yr=yOf(int(mid+half+4.f)),yb2=yOf(int(mid));
                if(!inLand(int(c),yr) || !inLand(int(c)+12,yb2))continue;
                const int ir=id(int(c),yr),ib=id(int(c)+12,yb2);
                if(!full(ir) || !full(ib))continue;
                band(c,float(yr),c+12.f,float(yb2),T[std::size_t(ir)],T[std::size_t(ib)],1.6f,true);
                layoutGoals.push_back(ib);
            }
        }
        break;
    }
    case D::LayoutHive: {
        // A comb: hexagonal cells of a score of blocks each, walled in resin, opening one into the
        // next by doors (a spanning tree of the cells and a share of loops) and out to the land.
        dryAll(.3f);fillAll();
        const float R=12.f,s3=1.7320508f,apo=R*s3*.5f;
        const float ox=float(G.x0)+float(rnd(4,2,32)%12u),oy=float(G.y0)+float(rnd(2,4,32)%12u);
        auto centreOf=[&](int q,int r){return std::array<float,2>{ox+R*s3*(float(q)+float(r)*.5f),oy+R*1.5f*float(r)};};
        auto hexOf=[&](float x,float y,int &q,int &r) {
            const float px=x-ox,py=y-oy;
            const float fq=(s3/3.f*px-py/3.f)/R,fr=(2.f/3.f*py)/R,fs=-fq-fr;
            float rq=std::round(fq),rr=std::round(fr),rs=std::round(fs);
            const float dq=std::fabs(rq-fq),dr=std::fabs(rr-fr),ds=std::fabs(rs-fs);
            if(dq>dr && dq>ds)rq=-rr-rs;else if(dr>ds)rr=-rq-rs;
            q=int(rq);r=int(rr);
        };
        int q0,r0,q1,r1;
        hexOf(float(G.x0),float(G.y0),q0,r0);hexOf(float(G.x0+W),float(G.y0+H),q1,r1);
        const int qa=std::min(q0,q1)-H/12-2,qb=std::max(q0,q1)+2,ra=std::min(r0,r1)-2,rb=std::max(r0,r1)+2;
        const int qw=qb-qa+1,rhh=rb-ra+1;
        std::vector<unsigned char> ok(std::size_t(qw*rhh),0);
        auto slot=[&](int q,int r){return (r-ra)*qw+(q-qa);};
        std::vector<Node> cells;std::vector<int> cellSlot(std::size_t(qw*rhh),-1);
        for(int r=ra;r<=rb;++r)for(int q=qa;q<=qb;++q) {
            const auto c=centreOf(q,r);
            const int cx=int(std::lround(c[0])),cy=int(std::lround(c[1]));
            if(!G.inside(cx,cy) || edge[std::size_t(id(cx,cy))]<R*.9f)continue;
            ok[std::size_t(slot(q,r))]=1;cellSlot[std::size_t(slot(q,r))]=int(cells.size());
            cells.push_back({cx,cy,0,dat(id(cx,cy))+1.2f*gentle(cx,cy)});
        }
        auto hexDistance=[&](float x,float y,const std::array<float,2> &c) {
            const float dx=x-c[0],dy=y-c[1];
            return std::max({std::fabs(dx),std::fabs(dx*.5f+dy*s3*.5f),std::fabs(dx*.5f-dy*s3*.5f)});
        };
        for(int i=0;i<N;++i) {
            if(!full(i))continue;
            int q,r;hexOf(float(X(i)),float(Y(i)),q,r);
            if(q<qa || q>qb || r<ra || r>rb || !ok[std::size_t(slot(q,r))])continue;
            const auto c=centreOf(q,r);
            const float d=hexDistance(float(X(i)),float(Y(i)),c);
            const auto &cell=cells[std::size_t(cellSlot[std::size_t(slot(q,r))])];
            T[std::size_t(i)]=dat(i)+1.2f*gentle(X(i),Y(i))-1.3f*std::max(0.f,1.f-d/apo)*std::max(0.f,1.f-d/apo);
            (void)cell;
            if(d<apo-1.6f){solid[i]=0;deco[std::size_t(i)]=0;narrow[std::size_t(i)]=d>apo-5.f;}
            else deco[std::size_t(i)]=static_cast<unsigned char>(DecoComb|((rnd(X(i),Y(i),33)%23u==0)?DecoSconce:0));
        }
        for(int i=0;i<N;++i)if(full(i) && solid[i])deco[std::size_t(i)]=static_cast<unsigned char>(DecoComb|(deco[std::size_t(i)]&DecoSconce));
        auto door=[&](float x0f,float y0f,float x1f,float y1f) {
            const float mx=(x0f+x1f)*.5f,my=(y0f+y1f)*.5f,dx=x1f-x0f,dy=y1f-y0f,len=std::max(1.f,std::hypot(dx,dy));
            for(float t=-4.f;t<=4.f;t+=.5f) {
                const float px=mx+dx/len*t,py=my+dy/len*t;
                for(int oy=-2;oy<=2;++oy)for(int ox2=-2;ox2<=2;++ox2) {
                    if(ox2*ox2+oy*oy>5)continue;
                    const int x=int(std::lround(px))+ox2,y=int(std::lround(py))+oy;
                    if(!inLand(x,y))continue;
                    const int j=id(x,y);
                    solid[j]=0;deco[std::size_t(j)]=0;narrow[std::size_t(j)]=1;
                }
            }
        };
        for(const auto &e:network(cells,6,R*s3*1.2f,20,0x99u))
            door(float(cells[std::size_t(e.a)].x),float(cells[std::size_t(e.a)].y),float(cells[std::size_t(e.b)].x),float(cells[std::size_t(e.b)].y));
        // Doors out of the comb's rim cells to the land round it.
        findOutside();
        int ways=0;
        std::vector<std::pair<int,int>> byNear;
        for(int k2=0;k2<int(cells.size());++k2)byNear.push_back({outsideD[std::size_t(id(cells[std::size_t(k2)].x,cells[std::size_t(k2)].y))],k2});
        std::sort(byNear.begin(),byNear.end());
        for(const auto &q:byNear) {
            if(q.first>int(R*2.2f))break;
            const auto &c=cells[std::size_t(q.second)];
            if(ways>=4 && rnd(c.x,c.y,34)%2u)continue;
            const int o=outside[std::size_t(id(c.x,c.y))];
            if(o<0)continue;
            const float dx=float(X(o)-c.x),dy=float(Y(o)-c.y),len=std::max(1.f,std::hypot(dx,dy));
            for(float t=apo-3.f;t<=len+1.f;t+=.5f) {
                const int x=int(std::lround(float(c.x)+dx/len*t)),y=int(std::lround(float(c.y)+dy/len*t));
                for(int oy=-2;oy<=2;++oy)for(int ox2=-2;ox2<=2;++ox2)if(ox2*ox2+oy*oy<=5 && inLand(x+ox2,y+oy)) {
                    const int j=id(x+ox2,y+oy);
                    if(!full(j) && !solid[j])continue;
                    solid[j]=0;deco[std::size_t(j)]=0;narrow[std::size_t(j)]=1;
                }
            }
            ++ways;
        }
        for(const auto &c:cells) {
            const unsigned h=rnd(c.x,c.y,35);
            if(h%4u==0)mark(Shard,c.x+int(h%5u)-2,c.y+int((h>>4)%5u)-2,1,0,3+int((h>>8)%3u),0,true,3);
            else if(h%4u==1)mark(Leavings,c.x+2,c.y-1,1,0,1,0,false,0);
            if(h%3u==0)layoutGoals.push_back(id(c.x,c.y));
        }
        break;
    }
    case D::LayoutCathedral: {
        // A crystal cathedral: a tall nave the length of the land under the full height of its vault,
        // two rows of crystal columns between it and the lower aisles, a transept and an apse, its
        // walls a band of rock round it opened by portals and chapels; the land outside stays a cave.
        clearRock(.3f);dryAll(.3f);
        const float ph=float(rnd(5,1,36)%628u)*.01f;
        auto sway=[&](float a){return 10.f*std::sin(a/131.f+ph);};
        const int na0=eStart-4,na1=eMax+4;
        const auto nave=route(na0,na1,24.f,sway);
        auto naveAt=[&](float a){
            const float t=std::clamp(a-float(na0),0.f,float(nave.size()-1));
            const int r=int(t);const float f=t-float(r);
            return nave[std::size_t(r)]+(r+1<int(nave.size())?(nave[std::size_t(r+1)]-nave[std::size_t(r)])*f:0.f);
        };
        const float aS=float(townE1>0?townE1+30:eStart+30),aE=float(eMax)-std::max(60.f,baseR+50.f);
        const float aT=aS+(aE-aS)*.55f;
        constexpr float NW=15.f,AW=10.f,WALL=4.f;
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            const int x=X(i),y=Y(i);
            const float a=float(along(x,y)),off=std::fabs(float(x)-naveAt(a));
            T[std::size_t(i)]=dat(i)+.5f*(g[i]-dat(i));
            if(!full(i))continue;
            const bool inNave=a>=aS && a<=aE && off<=NW;
            const bool inTransept=std::fabs(a-aT)<=11.f && off<=58.f;
            const bool inApse=std::hypot(off,a-aE)<=26.f;
            const bool inAisle=a>=aS && a<=aE && off<=NW+AW;
            const bool inWall=!inNave && !inTransept && !inApse && !inAisle &&
                ((a>=aS-WALL && a<=aE && off<=NW+AW+WALL) || (std::fabs(a-aT)<=11.f+WALL && off<=58.f+WALL) || std::hypot(off,a-aE)<=26.f+WALL);
            if(inNave || inTransept || inApse) {
                T[std::size_t(i)]=dat(i)+.5f*gentle(x,y);deco[std::size_t(i)]=DecoMasonry;vaultHi[std::size_t(i)]=1;
                narrow[std::size_t(i)]=1;
            } else if(inAisle){T[std::size_t(i)]=dat(i)+.5f*gentle(x,y);deco[std::size_t(i)]=DecoMasonry;ceilCap[std::size_t(i)]=22;narrow[std::size_t(i)]=1;}
            else if(inWall) {
                // Portals: every 48 blocks along each side, and at the nave's head.
                const bool portal=(std::fmod(a-aS+500.f,48.f)<5.f && a>aS+10.f) || a<aS;
                if(!portal){solid[i]=1;deco[std::size_t(i)]=DecoMasonry;}
                else {T[std::size_t(i)]=dat(i)+.5f*gentle(x,y);narrow[std::size_t(i)]=1;}
            }
        }
        // Crystal columns: two rows between the nave and the aisles, a ring round the apse, and
        // the transept's crossing.
        auto column=[&](float a,float c,int r) {
            const int cx=int(std::lround(c)),cy=yOf(int(std::lround(a)));
            for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx) {
                if(dx*dx+dy*dy>r*r+r || !inLand(cx+dx,cy+dy) || !full(id(cx+dx,cy+dy)))continue;
                const int j=id(cx+dx,cy+dy);
                solid[j]=1;deco[std::size_t(j)]=static_cast<unsigned char>(DecoCrystal|DecoSconce);
            }
        };
        for(float a=aS+6.f;a<=aE-6.f;a+=12.f) {
            if(std::fabs(a-aT)<14.f)continue;
            column(a,naveAt(a)-NW,2);column(a,naveAt(a)+NW,2);
        }
        for(int q=0;q<9;++q){const float t=3.14159f*float(q)/8.f;column(aE+std::sin(t)*20.f,naveAt(aE)+std::cos(t)*20.f,2);}
        for(int sx:{-1,1})for(int sy:{-1,1})column(aT+float(sy)*11.f,naveAt(aT)+float(sx)*NW,3);
        // Great crystals in the nave, lit, and down the aisles.
        for(float a=aS+18.f;a<=aE-12.f;a+=36.f) {
            mark(Spire,int(naveAt(a)),yOf(int(a)),3,0,16+int(rnd(int(a),0,37)%10u),0,true,10);
            for(int sx:{-1,1})mark(Spire,int(naveAt(a+18.f)+float(sx)*(NW+AW*.5f)),yOf(int(a+18.f)),2,0,8,0,true,6);
        }
        mark(Spire,int(naveAt(aE)),yOf(int(aE)),4,0,26,0,true,14);
        for(float a=aS;a<=aE;a+=40.f)layoutGoals.push_back(id(std::clamp(int(naveAt(a)),G.x0,G.x0+W-1),std::clamp(yOf(int(a)),G.y0,G.y0+H-1)));
        // Hanging crystal under the high vault.
        for(int i=0;i<N;++i)if(vaultHi[std::size_t(i)] && rnd(X(i),Y(i),38)%5u==0)deco[std::size_t(i)]|=DecoIcicles;
        break;
    }
    case D::LayoutMagma: {
        // Rivers of lava: molten channels wind across the land in deep beds between basalt banks,
        // crossed by crusted fords and arched stone bridges; lava pans and basalt columns between.
        dryAll(.3f);
        const int rivers=2+int(rnd(1,9,39)%2u);
        std::vector<float> at(static_cast<std::size_t>(rivers)),phase(static_cast<std::size_t>(rivers));
        for(int r=0;r<rivers;++r){at[std::size_t(r)]=float(eStart)+float(eMax-eStart)*(float(r)+.6f)/(float(rivers)+.4f);phase[std::size_t(r)]=float(rnd(r,3,39)%628u)*.01f;}
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            T[std::size_t(i)]=dat(i)+.6f*(g[i]-dat(i))+2.f;
            if(!full(i))continue;
            const float c=float(X(i)),a=float(along(X(i),Y(i)));
            for(int r=0;r<rivers;++r) {
                const float mid=at[std::size_t(r)]+26.f*std::sin(c/52.f+phase[std::size_t(r)])+9.f*std::sin(c/19.f+phase[std::size_t(r)]*2.f);
                const float half=3.5f+1.3f*std::sin(c/23.f+phase[std::size_t(r)]);
                const float off=std::fabs(a-mid);
                if(off>half+3.f)continue;
                solid[i]=0;
                const float bankAt=dat(i)+2.f+.6f*gentle(X(i),Y(i));
                if(off>half){T[std::size_t(i)]=bankAt;deco[std::size_t(i)]=DecoBasalt;fixedT[std::size_t(i)]=1;break;}
                // Crossings every 44 blocks: a crust ford and a stone bridge in turn.
                const float cross=std::fmod(c-float(G.x0)+44.f*float(r)*.37f,44.f);
                const int which=int((c-float(G.x0)+44.f*float(r)*.37f)/44.f)%2;
                if(cross<5.f) {
                    if(which==0){T[std::size_t(i)]=bankAt;deco[std::size_t(i)]=DecoBasalt;fixedT[std::size_t(i)]=2;}
                    else {T[std::size_t(i)]=bankAt+1.f;deckUnder[std::size_t(i)]=static_cast<signed char>(std::lround(bankAt-3.f));
                          deco[std::size_t(i)]=DecoStoneDeck;fixedT[std::size_t(i)]=2;}
                    break;
                }
                // The bed: three under the banks, rising to a ford's crust beside it.
                const float toCross=std::min(cross-5.f,44.f-cross);
                T[std::size_t(i)]=bankAt-std::min(3.f,.75f*std::max(0.f,toCross));deco[std::size_t(i)]=DecoLava;fixedT[std::size_t(i)]=2;
                narrow[std::size_t(i)]=1;
                break;
            }
        }
        // Lava pans with basalt rims and basalt columns in the open.
        for(int y=G.y0+24;y<G.y0+H;y+=48)for(int x=G.x0+24;x<G.x0+W;x+=48) {
            const unsigned h=rnd(x,y,40);
            const int cx=x+int(h%21u)-10,cy=y+int((h>>6)%21u)-10,r=4+int((h>>12)%5u);
            if(!G.inside(cx,cy) || edge[std::size_t(id(cx,cy))]<float(r+5) || fixedT[std::size_t(id(cx,cy))])continue;
            if(h%3u==0) {
                for(int dy=-r-2;dy<=r+2;++dy)for(int dx=-r-2;dx<=r+2;++dx) {
                    if(!inLand(cx+dx,cy+dy))continue;
                    const int j=id(cx+dx,cy+dy);
                    if(fixedT[std::size_t(j)])continue;
                    const float d=std::sqrt(float(dx*dx+dy*dy));
                    if(d<=float(r)){deco[std::size_t(j)]=DecoLava;T[std::size_t(j)]=T[std::size_t(id(cx,cy))]-1.f;solid[j]=0;}
                    else if(d<=float(r)+2.f){deco[std::size_t(j)]=DecoBasalt;solid[j]=0;}
                }
            } else if(!floor_design::of(G.look))for(int q=0;q<3;++q)mark(Stalagmite,cx+int(hash(h,q,1)%9u)-4,cy+int(hash(h,q,2)%9u)-4,1+int(hash(h,q,3)%2u),0,4+int(hash(h,q,4)%9u),9,false,4);
        }
        for(int r=0;r<rivers;++r){const int y=yOf(int(at[std::size_t(r)]));if(G.inside(0,y))layoutGoals.push_back(id(0,y));}
        break;
    }
    case D::LayoutVoid: {
        // Floating islands over an abyss: the land falls away into a dark bowl, out of which islands
        // float high in the vault, their undersides tapering to points; stone paths run between them
        // and up from the rim, and stepping stones (a jump apart) make a few short ways across.
        clearRock(.3f);dryAll(.3f);
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || cupCell[i])continue;
            // The bowl: a walkable rim that falls to the abyss floor within twelve blocks.
            const float bottom=float(groundMin(i))+1.f;
            T[std::size_t(i)]=dat(i)+(bottom-dat(i))*std::min(1.f,edge[std::size_t(i)]/12.f);
            vaultHi[std::size_t(i)]=wgt[std::size_t(i)]>.5f;
        }
        std::vector<Node> isles;
        constexpr int IS=34;
        for(int y=G.y0+IS/2;y<G.y0+H;y+=IS)for(int x=G.x0+IS/2;x<G.x0+W;x+=IS) {
            const unsigned h=rnd(x,y,41);
            if(h%100u<18u)continue;
            const int cx=x+int((h>>8)%13u)-6,cy=y+int((h>>12)%13u)-6;
            int r=7+int((h>>16)%9u);
            if(!G.inside(cx,cy))continue;
            r=std::min(r,int(edge[std::size_t(id(cx,cy))])-3);
            if(r<6)continue;
            // Islands closeBy the rim float lower, so the ways up to them stay a walk.
            const float lift=std::min(9.f+5.f*gentle(cx,cy),.65f*edge[std::size_t(id(cx,cy))]);
            isles.push_back({cx,cy,r,std::round(dat(id(cx,cy))+std::max(4.f,lift))});
        }
        // Every enrolled chamber out in the void is an island of its own.
        for(const auto &pad:pads) {
            if(!G.inside(pad.x,pad.y) || guard[std::size_t(id(pad.x,pad.y))]<12.f)continue;
            const int c0=id(pad.x,pad.y);
            bool closeBy=false;
            for(auto &is:isles)if(std::hypot(float(is.x-pad.x),float(is.y-pad.y))<float(is.r+pad.r+4)){closeBy=true;is.x=pad.x;is.y=pad.y;is.r=std::max(is.r,pad.r+4);}
            if(!closeBy)isles.push_back({pad.x,pad.y,pad.r+4,std::round(dat(c0)+std::max(4.f,std::min(9.f+5.f*gentle(pad.x,pad.y),.65f*guard[std::size_t(c0)])))});
        }
        auto deckAt=[&](int j,float top,float thick) {
            const float floorAt=T[std::size_t(j)];
            T[std::size_t(j)]=top;fixedT[std::size_t(j)]=2;solid[j]=0;
            if(top-thick>floorAt+1.f)deckUnder[std::size_t(j)]=static_cast<signed char>(std::lround(top-thick));
            else deckUnder[std::size_t(j)]=-128;
        };
        for(const auto &is:isles) {
            for(int dy=-is.r-2;dy<=is.r+2;++dy)for(int dx=-is.r-2;dx<=is.r+2;++dx) {
                if(!inLand(is.x+dx,is.y+dy))continue;
                const int j=id(is.x+dx,is.y+dy);
                if(wgt[std::size_t(j)]<.3f && !(flag[j]&Pad))continue;
                const float d=std::sqrt(float(dx*dx+dy*dy))+1.5f*grain26.at(float(is.x+dx)*.15f,float(is.y+dy)*.15f);
                if(d>float(is.r))continue;
                const float t=1.f-d/float(is.r);
                deckAt(j,is.h+std::floor(1.5f*t*t),3.f+10.f*std::sqrt(t));
            }
            layoutGoals.push_back(id(is.x,is.y));
        }
        // Paths between the islands (a spanning tree and loops) and stepping stones on a few more.
        auto path=[&](float x0f,float y0f,float h0,float x1f,float y1f,float h1,bool stones) {
            const float dx=x1f-x0f,dy=y1f-y0f,len=std::max(1.f,std::hypot(dx,dy));
            const int steps=int(len*2.f);
            for(int t=0;t<=steps;++t) {
                const float u=float(t)/float(steps),px=x0f+dx*u,py=y0f+dy*u,h=std::round(h0+(h1-h0)*u);
                if(stones && std::fmod(u*len,4.f)>2.2f)continue;
                for(int oy=-1;oy<=1;++oy)for(int ox2=-1;ox2<=1;++ox2) {
                    const int x=int(std::lround(px))+ox2,y=int(std::lround(py))+oy;
                    if(!inLand(x,y))continue;
                    const int j=id(x,y);
                    if(deckUnder[std::size_t(j)]!=-128 && T[std::size_t(j)]>=h)continue;   // the island itself
                    if(!full(j) && T[std::size_t(j)]>=h-1.f)continue;
                    deckAt(j,h,2.f);
                    deco[std::size_t(j)]=DecoStoneDeck;
                }
            }
        };
        const auto links=network(isles,4,float(IS)*2.f,24,0xaau);
        for(const auto &e:links) {
            const auto &a=isles[std::size_t(e.a)],&b=isles[std::size_t(e.b)];
            const float len=std::hypot(float(a.x-b.x),float(a.y-b.y))-float(a.r+b.r);
            if(std::fabs(a.h-b.h)>std::max(1.f,len*.7f))continue;
            path(float(a.x),float(a.y),a.h,float(b.x),float(b.y),b.h,false);
        }
        for(int k2=0;k2<int(isles.size());++k2)for(int k3=k2+1;k3<int(isles.size());++k3) {
            const auto &a=isles[std::size_t(k2)],&b=isles[std::size_t(k3)];
            const float d=std::hypot(float(a.x-b.x),float(a.y-b.y));
            if(d>float(IS)*1.3f || rnd(k2,k3,42)%5u || std::fabs(a.h-b.h)>1.f)continue;
            path(float(a.x),float(a.y),a.h,float(b.x),float(b.y),b.h,true);
        }
        // Ways up from the rim: from the land round the void to the nearest islands.
        findOutside();
        std::vector<std::pair<int,int>> byNear;
        for(int k2=0;k2<int(isles.size());++k2)byNear.push_back({outsideD[std::size_t(id(isles[std::size_t(k2)].x,isles[std::size_t(k2)].y))],k2});
        std::sort(byNear.begin(),byNear.end());
        int ways=0;
        for(const auto &q:byNear) {
            if(ways>=4)break;
            const auto &is=isles[std::size_t(q.second)];
            const int o=outside[std::size_t(id(is.x,is.y))];
            if(o<0)continue;
            const float h0=std::round(g[o]),dist=std::hypot(float(X(o)-is.x),float(Y(o)-is.y))-float(is.r);
            if(std::fabs(is.h-h0)>dist*.7f)continue;
            path(float(X(o)),float(Y(o)),h0,float(is.x),float(is.y),is.h,false);
            ++ways;
        }
        for(const auto &is:isles)if(rnd(is.x,is.y,43)%3u==0)mark(LampPost,is.x+1,is.y,0,0,4,0,true,4);
        break;
    }
    default:break;
    }
    // Blend the land into the structure, and keep the decks honest.
    for(int i=0;i<N;++i) {
        if(kind[i]!=1 || cupCell[i])continue;
        const float w=wgt[std::size_t(i)];
        if(w<=0.f){deckUnder[std::size_t(i)]=-128;continue;}
        if(fixedT[std::size_t(i)] && w>=.3f)g[i]=T[std::size_t(i)];
        else g[i]=g[i]*(1.f-w)+T[std::size_t(i)]*w;
        g[i]=std::clamp(g[i],float(groundMin(i)),float(groundMax(i)));
        if(w<.999f)deckUnder[std::size_t(i)]=-128;
        if(solid[i])deckUnder[std::size_t(i)]=-128;
        if((deco[std::size_t(i)]&DecoMaterial)==DecoIceSheet || deckUnder[std::size_t(i)]!=-128)flag[i]&=static_cast<unsigned char>(~Ledge);
    }
    // The enrolled chambers in the structure stand on its ground, not in a pit of the old land.
    for(const auto &pad:pads) {
        if(!G.inside(pad.x,pad.y))continue;
        const int c0=id(pad.x,pad.y);
        if(guard[std::size_t(c0)]<12.f || kind[c0]!=1)continue;
        float level=T[std::size_t(c0)];
        level=std::round(std::clamp(level,float(groundMin(c0)),float(groundMax(c0))));
        for(int dy=-pad.r-1;dy<=pad.r+1;++dy)for(int dx=-pad.r-1;dx<=pad.r+1;++dx) {
            if(!G.inside(pad.x+dx,pad.y+dy))continue;
            const int j=id(pad.x+dx,pad.y+dy);
            if(!(flag[j]&Pad) || kind[j]!=1)continue;
            g[j]=level;solid[j]=0;water[j]=-128;deckUnder[std::size_t(j)]=-128;
        }
    }
}
