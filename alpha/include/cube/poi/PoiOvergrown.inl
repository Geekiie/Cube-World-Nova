// 2.2.224 points of interest: Overgrown Caverns (look 0). Included by poi/PoiFramework.inl inside
// caverns::landscape::poi. notes2222x\poi-framework.md (interface), notes2218\dungeons.md (the biome: lush green root
// caverns, giant root columns, moss lawns, a sunken stream crossed by root bridges).
//
// Twenty authored places: five that take a whole region (a root cathedral, the Rotheart's hollow, a drowned temple
// with a stone puzzle, the Menders' sanctuary, a stream crossed by root bridges), seven set pieces (a lever gate, a
// timed lamp vault, a glowing pool, root falls, the Elder Fernback's wallow, an abandoned camp, a moss warden) and
// eight small finds. Every piece stands on the ground, on another piece, or hangs from the roof; nothing is drawn
// into the roof or onto the ways (overhead roots may cross a way above head height). Pure function of the site.
namespace overgrown {
// ---- the biome's extra colours (the floor's own palette is b.main()/second()/accent()/shine()/dark())
inline Rgb bark(){return rgb(98,74,52);}
inline Rgb barkDark(){return rgb(70,53,38);}
inline Rgb barkLight(){return rgb(128,98,66);}
inline Rgb stone(){return rgb(124,130,114);}
inline Rgb stoneDark(){return rgb(94,101,88);}
inline Rgb lampGlow(){return rgb(150,232,168);}   // moss lamps: a cool green, never yellow
inline Rgb sporeGlow(){return rgb(118,210,214);}  // spore pods and pool light: teal
inline Rgb bloom(){return rgb(232,134,170);}      // Mossbloom flowers
inline Rgb bloomPale(){return rgb(246,196,214);}
inline Rgb bone(){return rgb(222,214,190);}
inline Rgb boneDim(){return rgb(186,178,158);}
inline Rgb rotBark(){return rgb(76,58,62);}
inline Rgb rotGlow(){return rgb(178,74,96);}     // the Rotheart's sick red
inline Rgb fungus(){return rgb(176,150,206);}    // pale violet rot caps
inline Rgb mud(){return rgb(84,66,46);}
inline Rgb leafLit(){return rgb(126,176,84);}     // living leaves stand out from the moss floor
inline Rgb leafDeep(){return rgb(70,112,58);}
inline Rgb leafPale(){return rgb(158,198,100);}

// A builder that finds no room for its piece declines the site: a chest left deep in solid rock (reachable from nowhere,
// no seam near) makes the walk proof take the site back whole, and the next candidate is tried.
inline void decline(Build &b) {
    for(int d=b.r+6;d<=b.r+48;d+=3)for(int a=0;a<24;++a) {
        const int u=int(std::lround(std::cos(float(a)*.2618f)*float(d))),v=int(std::lround(std::sin(float(a)*.2618f)*float(d)));
        if(!b.has(u,v))continue;
        bool rock=true;
        for(int dv=-3;dv<=3 && rock;++dv)for(int du=-3;du<=3 && rock;++du)if(!b.has(u+du,v+dv) || b.open(u+du,v+dv))rock=false;
        for(int dv=-13;dv<=13 && rock;++dv)for(int du=-13;du<=13 && rock;++du) {
            if(!b.has(u+du,v+dv))continue;
            int x,y;b.at(u+du,v+dv,x,y);
            if(!b.G.art.empty() && (b.G.art[std::size_t((y-b.G.y0)*b.G.w+(x-b.G.x0))]&ArtSeal))rock=false;
        }
        if(rock){b.chest(u,v,0);return;}
    }
}

// The kit: a thin layer over Build that keeps voxels off the ways (below head height), out of rock and roofs, finds
// level clear spots for the pieces of a large site, and draws the plants and furniture the sets share.
struct K {
    Build &b;
    int R=0,S=0;
    std::vector<unsigned char> way;                 // 1: within the margin of a way, a lane or a kept place
    std::vector<std::array<int,3>> used;            // discs already taken by a piece (u, v, radius)
    explicit K(Build &bb,int margin=2):b(bb) {
        start=b.G.poiVoxels.size();
        R=b.r+14;S=2*R+1;
        way.assign(std::size_t(S*S),0);
        std::vector<std::pair<int,int>> on;
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            if(!b.has(u,v))continue;
            int x,y;b.at(u,v,x,y);
            const std::size_t i=std::size_t((y-b.G.y0)*b.G.w+(x-b.G.x0));
            const auto &c=b.G.cells[i];
            // the walking lanes (the way's own footing) and the floor's kept places; the route's broad art is
            // left to the walk proof, which keeps every reachable cell reachable
            bool w=(!b.G.lanes.empty() && b.G.lanes[i]) ||
                   (!b.G.art.empty() && (b.G.art[i]&(ArtSeal|ArtHidden|ArtLow|ArtWaymark)));
            if((c.flags&(Kept|Pad|Lair|Tunnel)) || (c.more&(Town|Street|Camp|Haven|Rail)))w=true;
            if(w)on.push_back({u,v});
        }
        for(const auto &p:on)for(int dv=-margin;dv<=margin;++dv)for(int du=-margin;du<=margin;++du) {
            if(du*du+dv*dv>margin*margin+1)continue;
            const int U=p.first+du,V=p.second+dv;if(inFrame(U,V))way[idx(U,V)]=1;
        }
    }
    std::size_t idx(int u,int v)const{return std::size_t((v+R)*S+(u+R));}
    bool inFrame(int u,int v)const{return u>=-R && v>=-R && u<=R && v<=R;}
    bool nearWay(int u,int v)const{return inFrame(u,v) && way[idx(u,v)];}
    bool ok(int u,int v)const{return b.open(u,v) && !b.wet(u,v) && !nearWay(u,v);}
    int gr(int u,int v)const{return b.ground(u,v);}
    int rf(int u,int v)const{return b.roof(u,v);}
    float fr(int a,int c=0,int d=0)const{return b.frac(a,c,d);}
    unsigned hs(int a,int c=0,int d=0)const{return b.hash(a,c,d);}
    // ---- voxels ----
    // Open cells only, under the roof; on a way only below its ground (never) or above head height (overhead roots).
    void put(int u,int v,int h,Rgb c,unsigned char t=Built)const {
        if(!b.has(u,v) || !b.open(u,v))return;
        if(h>=b.roof(u,v))return;
        if(nearWay(u,v) && h>=b.ground(u,v)-1 && h<=b.ground(u,v)+5)return;
        b.put(u,v,h,c,t);
    }
    // into the rock face too (a carving, roots climbing a wall): rock cells take the voxel as their own face
    void face(int u,int v,int h,Rgb c,unsigned char t=Built)const {
        if(!b.has(u,v))return;
        if(b.open(u,v)){put(u,v,h,c,t);return;}
        b.put(u,v,h,c,t);
    }
    void glow(int u,int v,int h,Rgb c)const{put(u,v,h,c,Glow);}
    void col(int u,int v,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const{for(int h=h0;h<=h1;++h)put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);}
    void colUp(int u,int v,int dz0,int dz1,Rgb c,unsigned char t=Built,int sp=3)const{const int g=gr(u,v);if(g>-999)col(u,v,g+dz0,g+dz1,c,t,sp);}
    void inlay(int u,int v,Rgb c,unsigned char t=Built)const{const int g=gr(u,v);if(g>-999 && !nearWay(u,v) && !b.wet(u,v))b.put(u,v,g,c,t);}
    void disc(int u0,int v0,float rad,int h,Rgb c,unsigned char t=Built,int sp=3)const {
        const int Rr=int(std::ceil(rad));
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u)if(float(u*u+v*v)<=rad*rad+.3f)put(u0+u,v0+v,h,sp?b.vary(c,u0+u,v0+v,h,sp):c,t);
    }
    void box(int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const {
        for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u)col(u,v,h0,h1,c,t,sp);
    }
    template<class F> void blob(float u0,float v0,float h0,float a,float bb,float c,F fn)const {
        for(int h=int(std::floor(h0-c));h<=int(std::ceil(h0+c));++h)for(int v=int(std::floor(v0-bb));v<=int(std::ceil(v0+bb));++v)
            for(int u=int(std::floor(u0-a));u<=int(std::ceil(u0+a));++u){
                const float x=(float(u)-u0)/a,y=(float(v)-v0)/bb,z=(float(h)-h0)/c;
                if(x*x+y*y+z*z>1.f)continue;
                Rgb col;unsigned char type=Built;
                if(fn(u,v,h,col,type))put(u,v,h,col,type);
            }
    }
    // a line of voxels from (u0,v0,h0) to (u1,v1,h1), `rad` thick; colour by `c`, varied
    void line(float u0,float v0,float h0,float u1,float v1,float h1,float rad,Rgb c,unsigned char t=Wood)const {
        const float len=std::max({std::fabs(u1-u0),std::fabs(v1-v0),std::fabs(h1-h0),1.f});
        const int n=int(len*2.f)+1;const int Rr=int(std::ceil(rad));
        int pU=0,pV=0,pH=0;
        for(int i=0;i<=n;++i){
            const float k=float(i)/float(n);
            const int U=int(std::lround(u0+(u1-u0)*k)),V=int(std::lround(v0+(v1-v0)*k)),H=int(std::lround(h0+(h1-h0)*k));
            // Patch 751: a line one voxel thick steps along one axis at a time, so its blocks meet by their faces
            // (a root or bough drawn on a slant was a row of blocks touching at their corners).
            if(i && rad*rad+.3f<1.f)for(int a=pU,d=pV,e=pH;std::abs(U-a)+std::abs(V-d)+std::abs(H-e)>1;) {
                if(a!=U)a+=U>a?1:-1;else if(d!=V)d+=V>d?1:-1;else e+=H>e?1:-1;
                put(a,d,e,b.vary(c,a,d,e,5),t);
            }
            pU=U;pV=V;pH=H;
            for(int dh=-Rr;dh<=Rr;++dh)for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du){
                if(float(du*du+dv*dv+dh*dh)>rad*rad+.3f)continue;
                put(U+du,V+dv,H+dh,b.vary(c,U+du,V+dv,H+dh,5),t);
            }
        }
    }
    // ---- ground ----
    bool used_(int u,int v,int rad)const{for(const auto &q:used){const int d=rad+q[2];if((u-q[0])*(u-q[0])+(v-q[1])*(v-q[1])<d*d)return true;}return false;}
    void take(int u,int v,int rad){used.push_back({u,v,rad});}
    bool clearDisc(int cu,int cv,int rad,int tol)const {
        int lo=999,hi=-999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
            if(du*du+dv*dv>rad*rad)continue;
            if(!ok(cu+du,cv+dv))return false;
            const int g=gr(cu+du,cv+dv);lo=std::min(lo,g);hi=std::max(hi,g);
        }
        return hi-lo<=tol && !used_(cu,cv,rad);
    }
    // the clear level spot nearest (u,v) for a disc of `rad`, searched outward to `reach`
    bool find(int &u,int &v,int rad,int reach,int tol=5)const {
        const int U0=u,V0=v;
        for(int d=0;d<=reach;d+=2) {
            const int n=d==0?1:std::max(8,d*3);
            for(int k=0;k<n;++k){
                const float a=float(k)/float(n)*6.2832f+float(hs(U0,V0,d)%100u)*.01f;
                const int cu=U0+int(std::lround(std::cos(a)*float(d))),cv=V0+int(std::lround(std::sin(a)*float(d)));
                if(clearDisc(cu,cv,rad,tol)){u=cu;v=cv;return true;}
            }
        }
        return false;
    }
    // level a disc (eased), unless that would touch a way; the level
    // level a disc to its middle ground, easing back over `blend`; the ways keep their own ground (the walk proof
    // checks the seam between them)
    int flat(int u0,int v0,int rad,int blend=4)const {
        const int h=b.middle(rad,u0,v0);
        const int R=rad+blend;
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            Cell *c=b.cell(u0+u,v0+v);
            if(!c || !(c->flags&Open) || (c->flags&Wet) || c->under!=-128 || nearWay(u0+u,v0+v))continue;
            const float d=std::sqrt(float(u*u+v*v));if(d>float(R))continue;
            const float t=d<=float(rad)?1.f:1.f-ease((d-float(rad))/float(std::max(1,blend)));
            const int was=c->ground;
            b.level(u0+u,v0+v,int(std::lround(float(was)+float(h-was)*t)));
        }
        return h;
    }
    int room(int u0,int v0,int rad)const {
        int least=999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du)if(du*du+dv*dv<=rad*rad && b.open(u0+du,v0+dv))
            least=std::min(least,rf(u0+du,v0+dv)-gr(u0+du,v0+dv));
        return least==999?0:least;
    }
    // ---- the biome's growth ----
    Rgb moss(int u,int v,int h)const {
        const unsigned k=hs(u*3+h,v*5-h,0x3c)%16u;
        const Rgb base=k<7?mix(b.accent(),b.second(),4):k<13?mix(b.accent(),b.second(),9):k<15?b.accent():mix(b.accent(),b.shine(),3);
        return b.vary(base,u,v,h,3);
    }
    // a moss lawn over a disc's open dry ground off the ways, with tufts here and there
    // A carpet over a disc's open dry ground off the ways (kind 0 a moss lawn with tufts, 1 the Rotheart's rot). It is
    // laid when the builder ends, on the final ground, under everything the builder drew.
    struct Carpet {int u0,v0,rad,every,kind;};
    std::vector<Carpet> carpets;
    void lawn(int u0,int v0,int rad,int every=23,int kind=0){carpets.push_back({u0,v0,rad,every,kind});}
    void layCarpet(const Carpet &q)const {
        for(int dv=-q.rad;dv<=q.rad;++dv)for(int du=-q.rad;du<=q.rad;++du) {
            if(du*du+dv*dv>q.rad*q.rad)continue;
            const int u=q.u0+du,v=q.v0+dv;
            if(!ok(u,v))continue;
            const int g=gr(u,v);
            if(q.kind==1) {
                const unsigned k=hs(u,v,0x91)%20u;
                const Rgb c=k<10?mix(b.dark(),mud(),5):k<17?mix(b.second(),rotBark(),9):mix(b.dark(),b.second(),6);
                b.put(u,v,g,b.vary(c,u,v,g,3),Built);
                continue;
            }
            b.put(u,v,g,moss(u,v,g),Leaf);
            if(q.every>0 && hs(u,v,0x71)%unsigned(q.every)==0 && rf(u,v)-g>5)put(u,v,g+1,moss(u,v,g+1),Leaf);
        }
    }
    // The builder's end: carpets go under what was drawn, and a voxel drawn twice keeps the last word (the framework's
    // own sort is not stable, so a site never leaves it two voxels in one place).
    std::size_t start=0;
    ~K() {
        auto &P=b.G.poiVoxels;
        const std::size_t before=P.size();
        for(const auto &q:carpets)layCarpet(q);
        std::rotate(P.begin()+std::ptrdiff_t(start),P.begin()+std::ptrdiff_t(before),P.end());
        if(P.size()<=start+1)return;
        std::stable_sort(P.begin()+std::ptrdiff_t(start),P.end(),[](const PoiVoxel &a,const PoiVoxel &c){return a.cell<c.cell || (a.cell==c.cell && a.h<c.h);});
        std::vector<PoiVoxel> keep;keep.reserve(P.size()-start);
        for(auto it=P.begin()+std::ptrdiff_t(start);it!=P.end();++it) {
            if(!keep.empty() && keep.back().cell==it->cell && keep.back().h==it->h)keep.back()=*it;else keep.push_back(*it);
        }
        P.resize(start);P.insert(P.end(),keep.begin(),keep.end());
    }
    K(const K &)=delete;K &operator=(const K &)=delete;
    // a fern: a short stem and four drooping fronds
    void fern(int u,int v,int size=2)const {
        if(!ok(u,v))return;const int g=gr(u,v);
        const Rgb leaf=leafLit(),dark=leafDeep();
        col(u,v,g+1,g+size,dark,Leaf,4);
        const int t=g+size;
        const int du[4]={1,-1,0,0},dv[4]={0,0,1,-1};
        for(int k=0;k<4;++k) {
            put(u+du[k],v+dv[k],t,b.vary(leaf,u+du[k],v+dv[k],t,6),Leaf);
            if(size>=2){put(u+2*du[k],v+2*dv[k],t,b.vary(leaf,u,v,t+k,6),Leaf);put(u+3*du[k],v+3*dv[k],t-1,b.vary(dark,u,v,t-k,6),Leaf);}
        }
        put(u,v,t+1,b.vary(leaf,u,v,t+1,6),Leaf);
    }
    // a little mushroom: a pale stem and a glowing (or plain) cap
    void shroom(int u,int v,int tall,Rgb cap,bool lit)const {
        if(!ok(u,v))return;const int g=gr(u,v);
        col(u,v,g+1,g+tall,rgb(214,206,184),Built,4);
        const int h=g+tall+1;
        if(lit)glow(u,v,h,cap);else put(u,v,h,cap);
        if(tall>=2){for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})put(u+d[0],v+d[1],h,b.vary(shade(cap,-30),u+d[0],v+d[1],h,4),lit?Glow:Built);}
    }
    // a flower: a green stalk with a pink head
    void flower(int u,int v,int tall=2)const {
        if(!ok(u,v))return;const int g=gr(u,v);
        col(u,v,g+1,g+tall-1,b.second(),Leaf,3);
        put(u,v,g+tall,(hs(u,v,9)&1)?bloom():bloomPale(),Leaf);
    }
    // a moss lamp hanging from the roof: a vine, a cupped leaf hood and a cool green light
    void lamp(int u,int v,int len)const {
        const int top=rf(u,v),g=gr(u,v);
        if(top<=-999 || top-g<len+8)return;
        for(int i=1;i<=len;++i)put(u,v,top-i,b.vary(b.second(),u,v,top-i,4),Leaf);
        const int h=top-len-1;
        put(u,v,h,lampGlow(),Glow);put(u,v,h-1,shade(lampGlow(),-14),Glow);
        for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})put(u+d[0],v+d[1],h,b.vary(b.accent(),u+d[0],v+d[1],h,5),Leaf);
    }
    // a root hanging from the roof, `len` long, thinning
    void hangRoot(int u,int v,int len,Rgb c)const {
        const int top=rf(u,v),g=gr(u,v);if(top<=-999)return;
        for(int k=1;k<=len;++k){const int h=top-k;if(h<=g+5)break;put(u,v,h,b.vary(c,u,v,h,5),Wood);
            if(k<=len/3){put(u+1,v,h,b.vary(c,u+1,v,h,5),Wood);}}
    }
    // A giant root column from the ground to the roof: flared foot and crown, grooved bark, moss low down, buttress
    // roots running out over the ground. Hollow inside (only its skin is drawn).
    void rootColumn(int u0,int v0,float rad,Rgb c,Rgb groove,bool buttress=true)const {
        const int g=gr(u0,v0),top=rf(u0,v0);if(g<=-999)return;
        const float H=float(std::max(6,top-g));
        const int Rr=int(rad*2.f)+2;
        for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du) {
            const int u=u0+du,v=v0+dv;const int gc=gr(u,v);if(gc<=-999)continue;
            const float d=std::sqrt(float(du*du+dv*dv)),ang=std::atan2(float(dv),float(du));
            const int tc=rf(u,v);
            for(int h=gc+1;h<tc;++h) {
                const float k=std::clamp(float(h-g)/H,0.f,1.2f);
                const float foot=std::max(0.f,1.f-k*5.f),crown=std::max(0.f,(k-.72f)*3.6f);
                const float gro=.5f+.5f*std::cos(ang*5.f+k*2.2f);
                const float w=rad*(1.f+.95f*foot*foot+.8f*crown*crown)*(1.f-.13f*gro);
                if(d>w+.35f || d<w-1.7f)continue;
                Rgb col=gro>.78f?groove:c;
                if((k<.16f && hs(u,v,h)%3u!=0) || hs(u+h,v,0x5a)%17u==0)col=moss(u,v,h);
                put(u,v,h,b.vary(col,u,v,h,5),Wood);
            }
        }
        if(!buttress)return;
        const int n=4+int(hs(u0,v0,0x77)%2u);
        const float a0=fr(u0,v0,0x78)*6.2832f;
        for(int i=0;i<n;++i) {
            const float a=a0+float(i)*6.2832f/float(n);
            const float ca=std::cos(a),sa=std::sin(a);
            const int eu=u0+int(std::lround(ca*(rad*2.2f+4.f))),ev=v0+int(std::lround(sa*(rad*2.2f+4.f)));
            const int eg=gr(eu,ev);if(eg<=-999 || nearWay(eu,ev))continue;
            line(float(u0)+ca*rad,float(v0)+sa*rad,float(g)+H*.22f,float(eu),float(ev),float(eg+1),1.f,c);
        }
    }
    // a lying skeleton along +u from (u,v) on its ground
    void skeleton(int u,int v)const {
        const int h=gr(u,v)+1;
        put(u,v,h,bone());put(u+1,v,h,bone());put(u,v,h+1,bone());put(u+1,v,h+1,boneDim());
        for(int k=2;k<=5;++k)put(u+k,v,h,k%2?boneDim():bone());
        put(u+3,v-1,h,bone());put(u+3,v+1,h,bone());put(u+4,v-1,h,boneDim());put(u+4,v+1,h,boneDim());
        put(u+6,v-1,h,bone());put(u+6,v+1,h,bone());put(u+7,v-1,h,boneDim());put(u+7,v+1,h,boneDim());
    }
    void bones(int u,int v,int n=4)const {
        for(int k=0;k<n;++k){const int du=int(hs(u,v,k*3)%5u)-2,dv=int(hs(u,v,k*3+1)%5u)-2;if(ok(u+du,v+dv))colUp(u+du,v+dv,1,1,bone(),Built,6);}
    }
    // a stepped plinth (half-width, height) standing on each cell's ground; the height a fixture stands at on top
    int plinth(int u,int v,int half,int hh,Rgb c)const {
        int top=-999;
        for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){const int g=gr(u+du,v+dv);if(g>-999)top=std::max(top,g+hh);}
        if(top<=-999)return gr(u,v)+1;
        for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){const int g=gr(u+du,v+dv);if(g>-999)col(u+du,v+dv,g+1,top,c,Built,4);}
        return top+1;
    }
    // a small bloom tree: a bark trunk and a round leaf crown dotted with pink flowers and a few hanging lights
    void bloomTree(int u,int v,int tall,float crown)const {
        if(!ok(u,v))return;const int g=gr(u,v);
        const int top=std::min(g+tall,rf(u,v)-int(crown)-2);if(top<g+3)return;
        col(u,v,g+1,top,bark(),Wood,5);
        for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})if(ok(u+d[0],v+d[1]))put(u+d[0],v+d[1],gr(u+d[0],v+d[1])+1,barkDark(),Wood);
        blob(float(u),float(v),float(top)+crown*.55f,crown,crown,crown*.7f,[&](int x,int y,int h,Rgb &c,unsigned char &t){
            const unsigned k=hs(x*7+h,y*3,0x1b)%13u;
            c=k==0?bloom():k==1?bloomPale():moss(x,y,h);t=Leaf;return true;});
        const int ch=top+int(crown*.55f-crown*.7f);
        for(int k=0;k<3;++k){const float a=float(k)*2.094f+fr(u,v,k);
            const int lu=u+int(std::lround(std::cos(a)*crown*.6f)),lv=v+int(std::lround(std::sin(a)*crown*.6f));
            glow(lu,lv,ch-1,lampGlow());}
    }
};

// =====================================================================================================================
// LARGE: whole regions
// =====================================================================================================================

// ---- The Rootvault: a ring of giant root columns holds up the cavern; roots arch between them under the roof, moss
// lamps hang in the nave, and an old heartwood stump glows with sap at the far end.
inline void cathedral(Build &b) {
    K k(b);const int r=b.r;
    // the heartwood at the back
    int hu=0,hv=-r*2/5;
    const bool heart=k.find(hu,hv,6,r/2,5);
    if(heart)k.take(hu,hv,7);
    // the columns, a ring at .62 r
    const int n=7;
    int cu[n],cv[n];bool has[n];float cr[n];
    const float a0=b.frac(3)*6.2832f;
    for(int i=0;i<n;++i) {
        const float a=a0+float(i)*6.2832f/float(n);
        cu[i]=int(std::lround(std::cos(a)*float(r)*.62f));cv[i]=int(std::lround(std::sin(a)*float(r)*.62f));
        cr[i]=2.4f+k.fr(i,7)*1.2f;
        has[i]=k.find(cu[i],cv[i],int(cr[i])+2,12,8);
        if(has[i])k.take(cu[i],cv[i],int(cr[i]*2.f)+3);
    }
    {int made=0;for(int i=0;i<n;++i)made+=has[i]?1:0;if(made<4){decline(b);return;}}
    k.lawn(0,0,r+4);
    if(heart) {
        const int h=k.flat(hu,hv,6,4);
        // the stump: a ring wall of bark with a ragged rim, glowing sap inside, a young shoot in the middle
        for(int dv=-5;dv<=5;++dv)for(int du=-5;du<=5;++du) {
            const float d=std::sqrt(float(du*du+dv*dv));const int u=hu+du,v=hv+dv;
            if(d>4.6f)continue;
            if(d>=3.3f) {
                const float a=std::atan2(float(dv),float(du));
                const int top=h+3+int(std::lround(1.5f+1.5f*std::sin(a*3.f)));
                for(int z=h+1;z<=top;++z)k.put(u,v,z,b.vary(z==top?k.moss(u,v,z):bark(),u,v,z,5),z==top?Leaf:Wood);
            } else if(d<2.6f)b.put(u,v,h+1,mix(lampGlow(),b.shine(),6),Glow);
            else k.put(u,v,h+1,barkDark(),Wood);
        }
        k.col(hu,hv,h+2,h+4,b.second(),Leaf,4);
        k.blob(float(hu),float(hv),float(h+5),1.4f,1.4f,1.f,[&](int u,int v,int z,Rgb &c,unsigned char &t){c=k.moss(u,v,z);t=Leaf;return true;});
        for(int i=0;i<4;++i){const float a=float(i)*1.5708f+.785f;
            k.line(float(hu)+std::cos(a)*4.f,float(hv)+std::sin(a)*4.f,float(h+2),float(hu)+std::cos(a)*8.f,float(hv)+std::sin(a)*8.f,float(h+1),1.f,bark());}
        b.scenery(hu,hv+6,45);
        k.inlay(hu,hv+6,stoneDark());
        b.chest(hu+4,hv+5,1);
        for(int i=0;i<5;++i)k.shroom(hu-5+int(k.hs(i,1)%3u),hv+4+int(k.hs(i,2)%3u),1+int(k.hs(i,3)%2u),sporeGlow(),true);
    }
    // the columns, then the arches between neighbours under the roof
    for(int i=0;i<n;++i)if(has[i])k.rootColumn(cu[i],cv[i],cr[i],bark(),barkDark());
    for(int i=0;i<n;++i) {
        const int j=(i+1)%n;if(!has[i] || !has[j])continue;
        const int steps=int(std::hypot(float(cu[j]-cu[i]),float(cv[j]-cv[i])))*2;
        int lastH=-999;
        for(int s=0;s<=steps;++s) {
            const float t=float(s)/float(std::max(1,steps));
            const int u=int(std::lround(float(cu[i])+float(cu[j]-cu[i])*t)),v=int(std::lround(float(cv[i])+float(cv[j]-cv[i])*t));
            const int top=k.rf(u,v),g=k.gr(u,v);if(top<=-999){lastH=-999;continue;}
            int h=top-2-int(std::lround(5.f*std::sin(t*3.1416f)));
            if(h<g+8)h=std::max(g+8,top-2);
            if(h>=top)continue;
            // keep the rib whole: fill the step from the last height
            if(lastH>-999)for(int z=std::min(h,lastH);z<=std::max(h,lastH);++z)k.put(u,v,z,b.vary(barkDark(),u,v,z,5),Wood);
            k.put(u,v,h,b.vary(bark(),u,v,h,5),Wood);k.put(u,v,h+1,b.vary(bark(),u,v,h+1,5),Wood);
            if(s%5==0)for(int z=h+2;z<top;++z)k.put(u,v,z,b.vary(barkDark(),u,v,z,5),Wood);   // tied to the roof
            if(k.hs(u,v,0x2f)%5u==0)k.put(u,v,h-1,k.moss(u,v,h-1),Leaf);
            lastH=h;
        }
    }
    // ribs from every column in to the middle of the vault, where a great moss lantern hangs (high over the way)
    {
        const int top0=k.rf(0,0),g00=k.gr(0,0);
        const bool boss=top0>-999 && top0-g00>=16;
        for(int i=0;i<n && boss;++i) {
            if(!has[i])continue;
            const int steps=int(std::hypot(float(cu[i]),float(cv[i])))*2;
            int lastH=-999,lu=cu[i],lv=cv[i];
            for(int s=0;s<=steps;++s) {
                const float t=float(s)/float(std::max(1,steps));
                const int u=int(std::lround(float(cu[i])*(1.f-t))),v=int(std::lround(float(cv[i])*(1.f-t)));
                const int top=k.rf(u,v),g=k.gr(u,v);if(top<=-999){lastH=-999;continue;}
                int h=top-2-int(std::lround(3.f*std::sin(t*3.1416f)));
                if(h<g+9){lastH=-999;continue;}
                if(lastH>-999 && (std::abs(u-lu)+std::abs(v-lv))<=2)
                    for(int z=std::min(h,lastH);z<=std::max(h,lastH);++z)k.put(u,v,z,b.vary(barkDark(),u,v,z,5),Wood);
                k.put(u,v,h,b.vary(bark(),u,v,h,5),Wood);
                if(s%5==0)for(int z=h+1;z<top;++z)k.put(u,v,z,b.vary(barkDark(),u,v,z,5),Wood);
                lastH=h;lu=u;lv=v;
            }
        }
        if(boss) {
            // the lantern: a knot of roots under the roof, a cupped crown of leaves and a ball of glowing moss
            const int hb=top0-6;
            for(int z=hb+2;z<top0;++z)for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(du*du+dv*dv<=1 || z>=top0-2)
                k.put(du,dv,z,b.vary((z+du+dv)&1?bark():barkDark(),du,dv,z,5),Wood);
            k.blob(0.f,0.f,float(hb+1),2.6f,2.6f,1.2f,[&](int u,int v,int z,Rgb &c,unsigned char &t){c=b.vary(leafLit(),u,v,z,6);t=Leaf;return z>=hb+1;});
            k.blob(0.f,0.f,float(hb-1),1.8f,1.8f,1.6f,[&](int u,int v,int z,Rgb &c,unsigned char &t){c=(u+v+z)&1?lampGlow():mix(lampGlow(),b.shine(),6);t=Glow;return z<=hb;});
            for(const auto &d:{std::array<int,2>{2,0},{-2,0},{0,2},{0,-2}})for(int z=hb-2;z<=hb;++z)k.put(d[0],d[1],z,b.vary(b.second(),d[0],d[1],z,4),Leaf);
        }
    }
    // moss lamps down the nave and over the lawn
    for(int i=0;i<40;++i) {
        const float a=k.fr(i,0x31)*6.2832f,d=std::sqrt(k.fr(i,0x32))*float(r)*.85f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(b.open(u,v) && k.rf(u,v)-k.gr(u,v)>=12 && !k.used_(u,v,1))k.lamp(u,v,2+int(k.hs(i,0x33)%5u));
    }
    for(int i=0;i<70;++i) {
        const float a=k.fr(i,0x41)*6.2832f,d=std::sqrt(k.fr(i,0x42))*float(r);
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(k.used_(u,v,1))continue;
        if(i%5==0)k.flower(u,v,2+int(k.hs(i)%2u));else k.fern(u,v,1+int(k.hs(i,4)%2u));
    }
}

// ---- The Rotheart Hollow: the Rotheart Treant's lair. Dead roots curl up out of the ground round a trampled floor,
// bones lie about, and a hollow rotten stump at the back keeps its sick red heart and what it has taken.
const wchar_t *const rotheartTexts[]={L"Read the scratched warning",
    L"It was a tree once, and it remembers being cut."};
inline void rotheart(Build &b) {
    K k(b);const int r=b.r;
    int tu=0,tv=-r/2;
    if(!k.find(tu,tv,7,r*3/5,6)){tu=0;tv=-r/2;if(!k.find(tu,tv,6,r*3/5,8)){decline(b);return;}}
    k.take(tu,tv,9);
    k.lawn(0,0,r+4,0,1);   // the rotten floor: dark loam, black rot and a little sick moss

    // the dead roots: great claws rising out of the floor round the hollow, curling in and hooking down
    const int n=11;
    for(int i=0;i<n;++i) {
        const float a=float(i)*6.2832f/float(n)+k.fr(i,0x92)*.25f;
        const float ca=std::cos(a),sa=std::sin(a);
        int u=int(std::lround(ca*float(r)*.8f)),v=int(std::lround(sa*float(r)*.8f));
        if(!k.find(u,v,2,7,4))continue;
        k.take(u,v,3);
        const int g=k.gr(u,v);
        const int H=std::min(15,k.rf(u,v)-g-3);if(H<7)continue;
        float pu=float(u),pv=float(v),pz=float(g+1);
        const int N=12;
        for(int s=1;s<=N;++s) {
            const float t=float(s)/float(N);
            const float d=10.f*t;
            const float cu=float(u)-ca*d,cv=float(v)-sa*d,cz=float(g+1)+float(H)*std::sin(t*2.5f);
            const float rad=1.7f*(1.f-t)+.5f;
            k.line(pu,pv,pz,cu,cv,cz,rad,(s&1)?rotBark():shade(rotBark(),-10));
            pu=cu;pv=cv;pz=cz;
        }
        if(i%3==0){k.shroom(u+int(std::lround(-sa*2.f)),v+int(std::lround(ca*2.f)),1,fungus(),true);}
    }
    // the throne: a great hollow rotten stump, open toward the hollow, a sick red heart inside held in roots
    {
        const int h=k.flat(tu,tv,7,4);
        for(int dv=-7;dv<=7;++dv)for(int du=-7;du<=7;++du) {
            const float d=std::sqrt(float(du*du+dv*dv));const int u=tu+du,v=tv+dv;
            if(d>6.3f)continue;
            if(d<4.f){k.inlay(u,v,b.vary(mix(b.dark(),rotBark(),8),u,v,0,3));continue;}
            if(dv>=3 && std::abs(du)<=2)continue;   // the mouth
            const float a=std::atan2(float(dv),float(du));
            const int top=h+9+int(std::lround(2.5f*std::sin(a*4.f)+1.5f*std::cos(a*7.f)))-(dv>0?3:0);
            for(int z=h+1;z<=top;++z) {
                Rgb c=z<h+3?barkDark():rotBark();
                if(k.hs(u,v,z)%11u==0)c=fungus();
                if(z==top)c=mix(b.dark(),b.second(),6);
                k.put(u,v,z,b.vary(c,u,v,z,5),z==top?Leaf:Wood);
            }
        }
        k.blob(float(tu),float(tv-1),float(h+2),1.9f,1.7f,1.7f,[&](int u,int v,int z,Rgb &c,unsigned char &t){
            c=(k.hs(u,v,z)%3u==0)?shade(rotGlow(),-34):rotGlow();t=Glow;return z>h;});
        for(const int s:{-1,1}){
            k.line(float(tu+s*4),float(tv-2),float(h+7),float(tu+s),float(tv-1),float(h+4),.7f,rotBark());
            k.line(float(tu+s*4),float(tv),float(h+3),float(tu+s*2),float(tv-1),float(h+2),.6f,barkDark());
        }
        k.line(float(tu),float(tv-4),float(h+8),float(tu),float(tv-2),float(h+4),.7f,rotBark());
        b.chest(tu,tv+2,2);
        b.guard(tu,tv+13,2);
        int ru=tu+9,rv=tv+7;
        if(k.find(ru,rv,1,6,4)){k.take(ru,rv,2);const int z=k.plinth(ru,rv,0,2,stoneDark());k.put(ru,rv,z,k.moss(ru,rv,z),Leaf);b.read(ru,rv+1,45,0);}
    }
    // bones of the ones who came before
    for(int i=0;i<6;++i) {
        int u=int(std::lround(std::cos(float(i)*1.1f)*float(r)*.45f)),v=int(std::lround(std::sin(float(i)*1.1f)*float(r)*.45f));
        if(!k.find(u,v,4,6,3))continue;k.take(u,v,4);
        if(i%2==0)k.skeleton(u-3,v);else k.bones(u,v,5);
    }
    // dead roots hanging from the roof
    for(int i=0;i<36;++i) {
        const float a=k.fr(i,0x95)*6.2832f,d=std::sqrt(k.fr(i,0x96))*float(r)*.9f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(b.open(u,v) && k.rf(u,v)-k.gr(u,v)>=12)k.hangRoot(u,v,3+int(k.hs(i,0x97)%6u),i%3?rotBark():barkDark());
    }
}

// ---- The Drowned Temple: a stepped shrine of the old moss-keepers, strangled by roots. Its vault opens for the
// four beast stones touched in the order its fallen tablet gives.
const wchar_t *const templeTexts[]={
    L"Touch the boar stone",L"Touch the moth stone",L"Touch the tortoise stone",L"Touch the treant stone",
    L"Read the fallen tablet",
    L"The tablet says the moth wakes first, the slow shell follows, the tusked one goes third, and the old wood last."};
inline void temple(Build &b) {
    K k(b);const int r=b.r;
    int tu=0,tv=-r*2/5;
    if(!k.find(tu,tv,13,r*3/5,6)){tu=0;tv=-r/3;if(!k.find(tu,tv,12,r*7/10,9)){decline(b);return;}}
    k.take(tu,tv,14);
    const int h=k.flat(tu,tv,13,4);
    if(k.room(tu,tv-3,6)<16){decline(b);return;}
    k.lawn(0,0,r+4);
    const Rgb st=stone(),sd=stoneDark();
    auto mossy=[&](int u,int v,int z,Rgb c)->Rgb{return (k.hs(u,v,z+0x40)%4u==0)?k.moss(u,v,z):c;};
    auto S=[&](int u,int v,int z,Rgb c){k.put(tu+u,tv+v,z,b.vary(mossy(tu+u,tv+v,z,c),tu+u,tv+v,z,4));};
    // three terraces, each a block high, stepping up toward the vault at the back
    for(int v=-10;v<=5;++v)for(int u=-9;u<=9;++u)S(u,v,h+1,v==5 || std::abs(u)==9?sd:st);
    for(int v=-10;v<=3;++v)for(int u=-7;u<=7;++u)S(u,v,h+2,v==3 || std::abs(u)==7?sd:st);
    for(int v=-10;v<=1;++v)for(int u=-5;u<=5;++u)S(u,v,h+3,v==1?sd:st);
    // the vault on the top terrace: thick walls, a slab roof, a stepped gable, a doorway closed by root bars
    for(int v=-9;v<=-3;++v)for(int u=-4;u<=4;++u) {
        const bool wall=std::abs(u)==4 || v==-9 || v==-3;
        if(wall)for(int z=h+4;z<=h+10;++z) {
            if(v==-3 && std::abs(u)<=1 && z<=h+7){b.door(tu+u,tv+v,z,b.vary((u+z)&1?barkDark():bark(),tu+u,tv+v,z,4));continue;}
            S(u,v,z,z==h+10 || (v==-3 && std::abs(u)==2 && z<=h+8)?sd:st);
        }
        S(u,v,h+11,sd);
        if(std::abs(u)<=3)S(u,v,h+12,st);
        if(std::abs(u)<=2)S(u,v,h+13,st);
        if(std::abs(u)<=1)k.put(tu+u,tv+v,h+14,k.moss(tu+u,tv+v,h+14),Leaf);
    }
    S(0,-3,h+8,sd);k.put(tu,tv-2,h+9,sd);k.glow(tu,tv-2,h+8,lampGlow());   // a moss lamp on a bracket over the door
    k.glow(tu-3,tv-8,h+4,mix(lampGlow(),b.dark(),6));k.glow(tu+3,tv-8,h+4,mix(lampGlow(),b.dark(),6));
    b.chest(tu,tv-6,2,Locked,h+4);
    // six pillars round the terraces, some broken, roots spiralling up them
    const int pu[6]={-8,8,-8,8,-8,8},pv[6]={4,4,-3,-3,-9,-9},ph[6]={9,6,11,8,12,5};
    for(int i=0;i<6;++i) {
        const int U=tu+pu[i],V=tv+pv[i],top=h+1+ph[i];
        for(int z=h+2;z<=top;++z)S(pu[i],pv[i],z,(z==top && ph[i]<10) || z==h+2?sd:st);
        for(int z=h+2;z<=top;++z){const int s=(z+i)&3;const int du=s==0?1:s==2?-1:0,dv=s==1?1:s==3?-1:0;
            k.put(U+du,V+dv,z,b.vary(bark(),U+du,V+dv,z,5),Wood);}
        if(ph[i]>=10){S(pu[i],pv[i],top+1,sd);k.put(U,V,top+2,k.moss(U,V,top+2),Leaf);}
    }
    // a great root grown over the vault from either side
    for(const int s:{-1,1})for(int z=h+1;z<=h+14;++z)k.put(tu+s*6,tv-11,z,b.vary(bark(),tu+s*6,tv-11,z,5),Wood);
    for(int q=0;q<=12;++q){const int U=tu-6+q,V=tv-11+int(std::lround(1.5f*std::sin(float(q)*.26f)));
        const int z=h+15-int(std::lround(std::fabs(float(q)-6.f)*.34f));
        k.put(U,V,z,b.vary(bark(),U,V,z,5),Wood);k.put(U,V,z-1,b.vary(barkDark(),U,V,z-1,5),Wood);
        if(q%3==1)for(int y=z-2;y>=h+14;--y)k.put(U,V,y,b.vary(barkDark(),U,V,y,5),Wood);}
    // the four beast stones on the plaza, each with its sign on a post behind: boar, moth, tortoise, treant
    const Rgb sign[4]={rgb(132,92,60),rgb(196,226,190),rgb(92,148,84),rgb(104,80,54)};
    for(int i=0;i<4;++i) {
        const int U=tu-6+i*4,V=tv+9;
        b.part(U,V,i,45,i);
        const int g=k.gr(U,V-1);
        k.put(U,V-1,g+1,b.vary(st,U,V-1,g+1,4));k.put(U,V-1,g+2,b.vary(st,U,V-1,g+2,4));
        if(i==1){k.glow(U,V-1,g+3,sign[i]);k.put(U-1,V-1,g+3,shade(sign[i],-30));k.put(U+1,V-1,g+3,shade(sign[i],-30));}
        else k.put(U,V-1,g+3,sign[i]);
        if(i==0){k.put(U-1,V-1,g+3,bone());k.put(U+1,V-1,g+3,bone());}
        if(i==2)k.put(U,V-1,g+4,shade(sign[i],-20));
        if(i==3)k.put(U,V-1,g+4,leafLit(),Leaf);
    }
    // the fallen tablet, tipped against the terrace's foot
    {const int U=tu+11,V=tv+7;
     k.put(U,V,k.gr(U,V)+1,b.vary(sd,U,V,0,4));k.put(U+1,V,k.gr(U+1,V)+1,b.vary(sd,U+1,V,0,4));k.put(U,V,k.gr(U,V)+2,b.vary(st,U,V,1,4));
     b.read(U,V+1,45,4);}
    // an avenue of broken pillars leading in from the front
    for(const int s:{-1,1})for(int q=0;q<3;++q){const int U=tu+s*5,V=tv+13+q*4;if(!k.ok(U,V))continue;
        const int tall=2+int(k.hs(s,q,0xa9)%4u);k.colUp(U,V,1,tall,st,Built,5);k.put(U,V,k.gr(U,V)+tall+1,k.moss(U,V,0),Leaf);}
    // a little left out in the rubble
    {int U=tu-12,V=tv+6;if(k.find(U,V,1,5,3)){b.chest(U,V,0);k.put(U+1,V,k.gr(U+1,V)+1,b.vary(st,U+1,V,0,6));}}
    for(int i=0;i<12;++i){const int U=tu-12+int(k.hs(i,0xa1)%25u),V=tv-11+int(k.hs(i,0xa2)%24u);
        if(std::abs(U-tu)<=10 && V-tv<=11 && V-tv>=-11)continue;if(k.ok(U,V))k.colUp(U,V,1,1+int(k.hs(i,0xa3)%2u),st,Built,6);}
    for(int i=0;i<24;++i){const float a=k.fr(i,0xa5)*6.2832f,d=std::sqrt(k.fr(i,0xa6))*float(r)*.85f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(b.open(u,v) && k.rf(u,v)-k.gr(u,v)>=14 && !k.used_(u,v,0))(i%2?k.lamp(u,v,2+int(k.hs(i)%4u)):k.hangRoot(u,v,3+int(k.hs(i)%5u),bark()));}
    for(int i=0;i<40;++i){const float a=k.fr(i,0xa7)*6.2832f,d=std::sqrt(k.fr(i,0xa8))*float(r);
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));if(!k.used_(u,v,1))k.fern(u,v,1+int(k.hs(i)%2u));}
}

// ---- The Mossbloom Sanctuary: where the Menders tend the hurt. A still glowing pool ringed with flat stones, a circle
// of flowering trees, soft moss beds, and a stone that asks for rest.
const wchar_t *const sanctuaryTexts[]={L"Read the Menders' stone",
    L"Rest here, and let the moss mend what it can. Take nothing you cannot give back.",
    L"Lie on the moss bed",L"The moss is warm, as if someone had only just got up."};
inline void sanctuary(Build &b) {
    K k(b);const int r=b.r;
    int pu=0,pv=-r/4,big=14;
    if(!k.find(pu,pv,14,r*3/5,6)){big=11;pu=0;pv=-r/4;if(!k.find(pu,pv,11,r*3/5,8)){decline(b);return;}}
    k.take(pu,pv,big+1);
    const int h=k.flat(pu,pv,big,4);
    k.lawn(0,0,r+4);
    // the pool: a ring of still water round an island, flat stones at its rim, lit moss on its bed
    for(int dv=-8;dv<=8;++dv)for(int du=-8;du<=8;++du) {
        const float d=std::sqrt(float(du*du+dv*dv));const int u=pu+du,v=pv+dv;
        if(d<=2.7f){b.put(u,v,h,k.moss(u,v,h),Leaf);}
        else if(d<=6.2f){b.pool(u,v,h,2);const bool lit=k.hs(u,v,0xb0)%3u==0;b.put(u,v,h-2,lit?sporeGlow():mix(sporeGlow(),b.dark(),10),lit?Glow:Built);}
        else if(d<=7.4f){b.put(u,v,h,b.vary((int(d*3.f)+du+dv)&1?stone():stoneDark(),u,v,h,4));}
    }
    // stepping stones across the water to the island
    for(int dv=3;dv<=6;++dv)if(dv!=5)b.put(pu,pv+dv,h,b.vary(stone(),pu,pv+dv,h,4));
    // lilies resting on the water
    for(int i=0;i<7;++i){const float a=float(i)*.9f+.4f,d=4.2f+k.fr(i,0xb9)*1.4f;
        const int u=pu+int(std::lround(std::cos(a)*d)),v=pv+int(std::lround(std::sin(a)*d));
        if(!b.wet(u,v) || std::abs(u-pu)<=1)continue;b.put(u,v,h,b.vary(leafLit(),u,v,h,5),Leaf);if(i%2==0)k.put(u,v,h+1,bloomPale(),Leaf);}
    // the mother bloom on the island: a broad trunk, roots into the water, a wide flowering crown with lights under it
    const int room=k.room(pu,pv,5);
    const int T=std::min(11,room-9);
    if(T>=5) {
        for(int z=h+1;z<=h+T;++z)for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(du*du+dv*dv<=1 || z<=h+2)
            k.put(pu+du,pv+dv,z,b.vary(((z+du*3+dv)%4==0)?barkDark():bark(),pu+du,pv+dv,z,5),Wood);
        for(int i=0;i<5;++i){const float a=float(i)*1.2566f+.3f;
            k.line(float(pu)+std::cos(a)*1.2f,float(pv)+std::sin(a)*1.2f,float(h+3),float(pu)+std::cos(a)*4.2f,float(pv)+std::sin(a)*4.2f,float(h-1),.8f,bark());}
        const float ch=float(h+T+2),A=5.6f,C=2.8f;
        k.blob(float(pu),float(pv),ch,A,A,C,[&](int u,int v,int z,Rgb &c,unsigned char &t){
            const unsigned q=k.hs(u*7+z,v*3,0x1c)%12u;
            c=q==0?bloom():q==1?bloomPale():q<7?b.vary(leafLit(),u,v,z,6):b.vary(leafDeep(),u,v,z,6);t=Leaf;return true;});
        for(int z=h+T;z<=int(ch);++z)k.put(pu,pv,z,bark(),Wood);
        for(int i=0;i<9;++i){const float a=float(i)*.698f+k.fr(i,0xba),d=2.f+k.fr(i,0xbb)*2.4f;
            const int u=pu+int(std::lround(std::cos(a)*d)),v=pv+int(std::lround(std::sin(a)*d));
            const float x=float(u-pu)/A,y=float(v-pv)/A;const float in=1.f-x*x-y*y;if(in<=.05f)continue;
            const int zb=int(std::ceil(ch-C*std::sqrt(in)));
            k.put(u,v,zb-1,b.second(),Leaf);k.glow(u,v,zb-2,(i&1)?lampGlow():bloomPale());}
    } else k.bloomTree(pu,pv,6,3.f);
    b.chest(pu+1,pv+2,1);
    // the circle of bloom trees
    const int trees=big>=14?7:5;
    for(int i=0;i<trees;++i) {
        const float a=float(i)*6.2832f/float(trees)+.25f;
        const int u=pu+int(std::lround(std::cos(a)*float(big-2))),v=pv+int(std::lround(std::sin(a)*float(big-2)));
        if(v-pv>4 && std::abs(u-pu)<4)continue;   // keep the way in open
        k.bloomTree(u,v,6+int(k.hs(i,0xb1)%3u),2.6f+k.fr(i,0xb2)*.8f);
    }
    // and a grove of them through the rest of the region
    for(int i=0;i<18;++i){const float a=k.fr(i,0xbc)*6.2832f,d=std::sqrt(k.fr(i,0xbd))*float(r)*.85f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(!k.clearDisc(u,v,2,3) || k.used_(u,v,4))continue;k.take(u,v,4);
        k.bloomTree(u,v,6+int(k.hs(i,0xbe)%4u),2.4f+k.fr(i,0xbf)*1.2f);}
    for(int i=0;i<40;++i){const float a=k.fr(i,0xb3)*6.2832f,d=8.f+k.fr(i,0xb4)*float(big-8);
        k.flower(pu+int(std::lround(std::cos(a)*d)),pv+int(std::lround(std::sin(a)*d)),2+int(k.hs(i)%2u));}
    // the Menders' stone at the water's edge, and a moss bed for the hurt
    {const int u=pu+3,v=pv+9;const int z=k.plinth(u,v-1,0,2,stone());k.put(u,v-1,z,k.moss(u,v,z),Leaf);k.glow(u,v-1,z+1,bloomPale());b.read(u,v,45,0);}
    {const int u=pu-8,v=pv+5;for(int dv=0;dv<=1;++dv)for(int du=-1;du<=1;++du)k.put(u+du,v+dv,h+1,k.moss(u+du,v+dv,h+1),Leaf);
     b.scenery(u,v+2,69);}
    for(int i=0;i<24;++i){const float a=k.fr(i,0xb5)*6.2832f,d=std::sqrt(k.fr(i,0xb6))*float(r)*.85f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(b.open(u,v) && k.rf(u,v)-k.gr(u,v)>=12 && !k.used_(u,v,0))k.lamp(u,v,2+int(k.hs(i)%5u));}
    for(int i=0;i<40;++i){const float a=k.fr(i,0xb7)*6.2832f,d=std::sqrt(k.fr(i,0xb8))*float(r);
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));if(!k.used_(u,v,1))k.fern(u,v,1+int(k.hs(i)%2u));}
}

// ---- The Root Bridges: the sunken stream crosses the region in a mossy cut, and old roots have grown over it into
// bridges, handrails and all. Reed lights stand in the water.
inline void stream(Build &b) {
    K k(b);const int r=b.r;
    // A level stretch of the region's floor: the stream wells up under a great root at one end, winds across it under
    // two root bridges, and drops into a sinkhole at the other.
    int pu=0,pv=-r/4,R=15;
    if(!k.find(pu,pv,R,r*3/4,6)){R=12;pu=0;pv=-r/4;if(!k.find(pu,pv,R,r*3/4,8)){decline(b);return;}}
    k.take(pu,pv,R+1);
    const int h=k.flat(pu,pv,R,4);
    k.lawn(0,0,r+4);
    const int o=int(k.hs(3,0xd0)&1u);
    const float ph=k.fr(2)*6.f;
    auto mid=[&](int a){return int(std::lround(3.f*std::sin(float(a)*.24f+ph)));};
    auto P=[&](int a,int d,int &u,int &v){const int c=mid(a)+d;if(o==0){u=pu+a;v=pv+c;}else{u=pu+c;v=pv+a;}};
    const int A=R-3;
    // the channel, the spring's pool at its head and the sinkhole at its foot
    for(int a=-A-3;a<=A+3;++a)for(int d=-5;d<=5;++d) {
        int u,v;P(a,d,u,v);
        if(!k.ok(u,v) && !b.wet(u,v))continue;
        const float hs2=float((a+A)*(a+A)+d*d),fs2=float((a-A)*(a-A)+d*d);
        if(hs2<=9.5f || (std::abs(d)<=2 && a>=-A && a<=A)) {
            b.pool(u,v,h-1,2);
            const bool lit=k.hs(u,v,0xd1)%7u==0;
            b.put(u,v,h-3,lit?shade(sporeGlow(),-30):b.vary(mix(b.dark(),stoneDark(),6),u,v,0,4),lit?Glow:Built);
        } else if(fs2<=7.f) {
            b.pool(u,v,h-1,5);b.put(u,v,h-6,b.dark());
        } else if(fs2<=11.f && std::abs(d)>=1)b.put(u,v,h,b.vary(stoneDark(),u,v,h,5));
        else if(std::abs(d)==3 && a>=-A && a<=A && k.hs(u,v,0xd3)%3u==0)b.put(u,v,h,b.vary(stoneDark(),u,v,h,4));
    }
    // reeds in the water, some lit at the tip
    for(int i=0;i<22;++i) {
        const int a=-A+int(k.hs(i,0xc1)%unsigned(2*A+1));
        int u,v;P(a,int(k.hs(i,0xc2)%5u)-2,u,v);if(!b.wet(u,v))continue;
        const int top=h+1+int(k.hs(i,0xc3)%2u);
        for(int z=h-2;z<=top;++z)b.put(u,v,z,b.vary(leafDeep(),u,v,z,4),Leaf);
        if(i%2==0)b.put(u,v,top+1,sporeGlow(),Glow);else b.put(u,v,top+1,leafPale(),Leaf);
    }
    // the root bridges: a crowned deck level with the banks, legs to the bed, curling handrails, the root running on
    // into the moss either side
    for(int n=0;n<2;++n) {
        const int a=n==0?-A/3:A/2;
        for(int da=-1;da<=1;++da)for(int d=-5;d<=5;++d) {
            int u,v;P(a+da,d,u,v);
            k.put(u,v,h,b.vary(std::abs(d)<=2?bark():barkDark(),u,v,h,6),Wood);
            if(std::abs(d)<=1)k.put(u,v,h+1,b.vary(barkLight(),u,v,h+1,6),Wood);
            if(std::abs(d)<=2)k.put(u,v,h-1,b.vary(barkDark(),u,v,h-1,6),Wood);
            if(std::abs(d)==2 && da==0)k.put(u,v,h-2,b.vary(barkDark(),u,v,h-2,6),Wood);
        }
        for(const int da:{-2,2})for(int d=-5;d<=5;++d) {
            int u,v;P(a+da,d,u,v);
            const int top=h+2+(std::abs(d)<=2?1:0)-(std::abs(d)>=5?1:0);
            for(int z=h;z<=top;++z)k.put(u,v,z,b.vary(z==top?bark():barkDark(),u,v,z,5),Wood);
            if(k.hs(u,v,0xc4)%3u==0)k.put(u,v,top+1,k.moss(u,v,top+1),Leaf);
        }
        for(const int s:{-1,1})for(int q=6;q<=10;++q){int u,v;P(a,s*q,u,v);if(!k.ok(u,v))break;
            k.put(u,v,k.gr(u,v)+1,b.vary(bark(),u,v,q,5),Wood);
            if(q<=7){int u2,v2;P(a+1,s*q,u2,v2);if(k.ok(u2,v2))k.put(u2,v2,k.gr(u2,v2)+1,b.vary(barkDark(),u2,v2,q,5),Wood);}}
        if(n==0){int u,v,u2,v2;P(a+4,7,u,v);P(a+4,6,u2,v2);if(k.ok(u,v) && k.ok(u2,v2)){k.colUp(u2,v2,1,2,stoneDark(),Built,4);b.scenery(u,v,45);}}
    }
    // the great root the spring wells up under, and what someone left at its foot
    {
        int u,v;P(-A-6,0,u,v);
        if(k.ok(u,v)) {
            k.rootColumn(u,v,2.6f,bark(),barkDark());
            int cu,cv;P(-A-2,5,cu,cv);
            if(k.ok(cu,cv)){b.chest(cu,cv,1);for(int i=0;i<3;++i){int mu,mv;P(-A-3+i,6,mu,mv);k.shroom(mu,mv,1+(i&1),sporeGlow(),true);}}
        } else {
            int cu,cv;P(-A,5,cu,cv);if(k.ok(cu,cv))b.chest(cu,cv,1);
        }
    }
    // root columns along the banks
    for(const auto &w:{std::array<int,2>{-A/6,9},{A/3+3,-9}}){int u,v;P(w[0],w[1],u,v);if(!k.ok(u,v) || !k.ok(u+2,v) || !k.ok(u-2,v) || !k.ok(u,v+2) || !k.ok(u,v-2))continue;k.rootColumn(u,v,2.2f,bark(),barkDark());}
    // a root arching high over the sinkhole
    {
        int u0,v0,u1,v1;P(A,-6,u0,v0);P(A,6,u1,v1);
        if(k.ok(u0,v0) && k.ok(u1,v1)) {
            const int top=std::min(k.rf((u0+u1)/2,(v0+v1)/2),h+14)-2;
            float lu=float(u0),lv=float(v0),lz=float(h+1);
            for(int s=1;s<=12;++s){const float t=float(s)/12.f;
                const float cu=float(u0)+float(u1-u0)*t,cv=float(v0)+float(v1-v0)*t,cz=float(h+1)+float(top-h-1)*std::sin(t*3.1416f);
                k.line(lu,lv,lz,cu,cv,cz,1.f,bark());lu=cu;lv=cv;lz=cz;}
        }
    }
    for(int i=0;i<28;++i){const float aa=k.fr(i,0xc7)*6.2832f,dd=std::sqrt(k.fr(i,0xc8))*float(r)*.85f;
        const int u=int(std::lround(std::cos(aa)*dd)),v=int(std::lround(std::sin(aa)*dd));
        if(b.open(u,v) && k.rf(u,v)-k.gr(u,v)>=12)(i%3?k.lamp(u,v,2+int(k.hs(i)%5u)):k.hangRoot(u,v,3+int(k.hs(i)%4u),bark()));}
    for(int i=0;i<50;++i){const float aa=k.fr(i,0xc9)*6.2832f,dd=std::sqrt(k.fr(i,0xca))*float(r);
        const int u=int(std::lround(std::cos(aa)*dd)),v=int(std::lround(std::sin(aa)*dd));
        bool nearWater=false;for(int q=-3;q<=3 && !nearWater;++q)if(b.wet(u+q,v) || b.wet(u,v+q))nearWater=true;
        if(!k.used_(u,v,1) && !nearWater)k.fern(u,v,1+int(k.hs(i)%2u));}
}

// =====================================================================================================================
// MEDIUM: set pieces
// =====================================================================================================================

// ---- The Strangled Gate: a stone arch in the rock, its vault barred by living roots. Three levers, each under a
// sign: sun, root and leaf; a carving beside them tells the order.
const wchar_t *const gateTexts[]={L"Pull the sun lever",L"Pull the root lever",L"Pull the leaf lever",
    L"Read the carving",L"Roots drink first, then the leaf opens, and only then does the sun come."};
inline void gate(Build &b) {
    K k(b,0);
    const int g=b.middle(5);b.flatten(5,g,3);
    const int fv=std::max(b.wall,-11);   // the rock face
    for(int v=fv+1;v<=-1;++v)for(int u=-3;u<=3;++u)if(b.open(u,v) && u*u+v*v<=81)b.level(u,v,g);
    // the vault, dug back into the rock behind a doorway
    for(int v=fv;v>=fv-6;--v)for(int u=-3;u<=3;++u)if(v<fv || std::abs(u)<=2)b.dig(u,v,g,g+8);
    // square the face up: rock jutting in front of the facade's plane is cut back to it
    for(int u=-5;u<=5;++u)for(int v=fv+1;v<=fv+2;++v)if(!b.open(u,v))b.dig(u,v,g,g+11);
    const Rgb st=stone(),sd=stoneDark();
    auto mossy=[&](int u,int v,int z,Rgb c)->Rgb{return (k.hs(u,v,z+0x30)%5u==0)?k.moss(u,v,z):c;};
    auto topOf=[](int u){const int a=std::abs(u);return a<=1?7:a==2?6:5;};   // the doorway's height over g
    // the facade cut into the face: stepped pillars, an arch, the doorway barred by roots
    for(int u=-4;u<=4;++u) {
        const int a=std::abs(u);
        for(int z=g+1;z<=g+10;++z) {
            if(a<=2 && z<=g+topOf(u)){b.door(u,fv,z,b.vary(((u+z)&1)?bark():barkDark(),u,fv,z,5));continue;}
            Rgb c=st;
            if(a<=2 && z==g+topOf(u)+1)c=sd;          // the arch's ring
            if(a==4 && (z>=g+9 || z<=g+2))c=sd;      // the pillars' feet and caps
            if(z==g+10)c=sd;
            b.put(u,fv,z,b.vary(mossy(u,fv,z,c),u,fv,z,4));
        }
    }
    b.put(0,fv,g+8,lampGlow(),Glow);                                  // the keystone
    for(const int s:{-1,1}){k.put(s*3,fv+1,g+5,sd);k.glow(s*3,fv+1,g+6,mix(lampGlow(),b.dark(),4));}   // sconces
    // roots spilling over the arch and climbing either side
    for(int u=-4;u<=4;++u){const int len=1+int(k.hs(u,0x11)%3u);for(int z=g+10;z>g+10-len;--z)k.put(u,fv+1,z,b.vary(bark(),u,fv+1,z,5),Wood);}
    for(const int s:{-1,1})for(int z=g+1;z<=g+11;++z)b.put(s*5,fv,z,b.vary(z&1?bark():barkDark(),s*5,fv,z,5),Wood);
    for(int u=-5;u<=5;++u)b.put(u,fv,g+11,b.vary(bark(),u,fv,g+11,5),Wood);
    // inside: a moss floor, a root plinth, two lights, the chest
    for(int v=fv-1;v>=fv-6;--v)for(int u=-3;u<=3;++u)b.put(u,v,g,k.moss(u,v,g),Leaf);
    for(int u=-2;u<=2;++u)b.put(u,fv-6,g+1,b.vary(bark(),u,fv-6,g+1,5),Wood);
    for(const int s:{-1,1}){b.put(s*3,fv-6,g+1,b.vary(sd,s*3,fv-6,g+1,4));b.put(s*3,fv-6,g+2,b.vary(sd,s*3,fv-6,g+2,4));b.glow(s*3,fv-6,g+3,lampGlow());}
    b.chest(0,fv-4,2,Locked);
    // the levers in a row, each with its sign on a post behind: sun, root, leaf
    for(int i=0;i<3;++i) {
        const int u=-3+i*3,v=fv+6;
        k.col(u,v-1,g+1,g+2,st,Built,4);
        if(i==0){k.glow(u,v-1,g+3,rgb(226,220,176));k.put(u-1,v-1,g+3,rgb(198,190,150));k.put(u+1,v-1,g+3,rgb(198,190,150));k.put(u,v-1,g+4,rgb(198,190,150));}
        else if(i==1){k.put(u,v-1,g+3,barkDark(),Wood);k.put(u,v-1,g+4,bark(),Wood);k.put(u-1,v-1,g+3,bark(),Wood);k.put(u+1,v-1,g+3,barkDark(),Wood);}
        else {k.put(u,v-1,g+3,leafLit(),Leaf);k.put(u,v-1,g+4,leafPale(),Leaf);k.put(u-1,v-1,g+3,leafDeep(),Leaf);k.put(u+1,v-1,g+3,leafDeep(),Leaf);}
        b.part(u,v,i,9,i);
    }
    // the carving that gives the order
    k.col(5,fv+5,g+1,g+3,sd,Built,4);k.col(5,fv+4,g+1,g+2,sd,Built,4);k.put(5,fv+5,g+4,k.moss(5,fv+5,g+4),Leaf);
    b.read(5,fv+6,45,3);
    for(int i=0;i<8;++i)k.fern(-6+int(k.hs(i,0x15)%13u),fv+8+int(k.hs(i,0x16)%3u),1);
}

// ---- The Moth Vault: a domed root-and-stone house closed with bark. Four dark moss lamps stand round it; the moths
// only come when all of them burn at once.
const wchar_t *const mothTexts[]={L"Wake the moss lamp",L"Read the moth carving",
    L"Under a carved moth: we come when every lamp burns together, never one by one."};
inline void moths(Build &b) {
    K k(b,0);
    const int g=b.middle(8);b.flatten(8,g,4);
    k.lawn(0,0,9,0);
    const Rgb st=stone(),sd=stoneDark();
    // the house: round stone walls, a domed roof of roots and moss, a bark door at the front
    const int hv=-3;
    for(int dv=-4;dv<=4;++dv)for(int du=-4;du<=4;++du) {
        const float d=std::sqrt(float(du*du+dv*dv));const int u=du,v=hv+dv;
        if(d<=4.3f && d>=3.3f) {
            for(int z=g+1;z<=g+5;++z) {
                if(dv>=3 && std::abs(du)<=1 && z<=g+4){b.door(u,v,z,b.vary(((du+z)&1)?bark():barkDark(),u,v,z,4));continue;}
                k.put(u,v,z,b.vary((k.hs(u,v,z)%5u==0)?k.moss(u,v,z):st,u,v,z,4));
            }
        }
    }
    k.blob(0.f,float(hv),float(g+5),4.4f,4.4f,3.4f,[&](int u,int v,int z,Rgb &c,unsigned char &t){
        if(z<=g+5)return false;
        const float d=std::sqrt(float(u*u+(v-hv)*(v-hv)));
        const bool rib=((u+v+64)%3)==0;
        c=rib?b.vary(bark(),u,v,z,5):k.moss(u,v,z);t=rib?Wood:Leaf;
        return d>=float(z-g-5)*.8f-1.f || z>=g+8;});
    // the moth over the door: pale wings either side of a dark body
    k.put(0,hv+5,g+6,barkDark(),Wood);k.put(0,hv+5,g+5,barkDark(),Wood);
    for(const int s:{-1,1}){k.glow(s,hv+5,g+6,rgb(150,200,156));k.glow(2*s,hv+5,g+6,rgb(136,188,146));k.glow(s,hv+5,g+5,rgb(124,176,138));
        k.put(2*s,hv+4,g+6,st);k.put(s,hv+4,g+5,st);}
    // inside
    k.glow(0,hv-3,g+1,mix(lampGlow(),b.dark(),8));
    b.chest(0,hv-1,2,Locked);
    // the four lamps: a post, an unlit cage of roots, the stone that wakes it
    const int lu[4]={-7,7,-6,6},lv[4]={-3,-3,4,4};
    for(int i=0;i<4;++i) {
        const int u=lu[i],v=lv[i];
        k.col(u,v,g+1,g+4,bark(),Wood,5);
        for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})k.put(u+d[0],v+d[1],g+5,b.vary(barkDark(),u+d[0],v+d[1],g+5,4),Wood);
        k.put(u,v,g+5,mix(lampGlow(),b.dark(),10),Glow);
        k.put(u,v,g+6,k.moss(u,v,g+6),Leaf);
        b.part(u,v+1,i,45,0);
    }
    b.read(3,4,45,1);
    for(int i=0;i<10;++i){const float a=k.fr(i,0x21)*6.2832f,d=6.f+k.fr(i,0x22)*2.f;k.fern(int(std::lround(std::cos(a)*d)),int(std::lround(std::sin(a)*d)),1);}
}

// ---- The Glowmoss Pool: a round pool lit from beneath, ringed with mossy stones and lilies, a pale moonflower on its
// little island.
inline void pool(Build &b) {
    K k(b,0);
    const int g=b.middle(6);b.flatten(6,g,4);
    for(int dv=-6;dv<=6;++dv)for(int du=-6;du<=6;++du) {
        const float d=std::sqrt(float(du*du+dv*dv));
        if(d<=1.2f){b.level(du,dv,g);continue;}
        if(d<=4.4f){b.pool(du,dv,g,2);b.put(du,dv,g-2,(k.hs(du,dv,1)%3u)?sporeGlow():mix(sporeGlow(),b.accent(),8),Glow);}
        else if(d<=5.5f){b.put(du,dv,g,b.vary((k.hs(du,dv,2)%3u)?stone():k.moss(du,dv,g),du,dv,g,4));}
        else if(d<=6.4f)k.inlay(du,dv,k.moss(du,dv,g));
    }
    // a ring of small standing stones, moss on their heads, a little light in the moss
    for(int i=0;i<6;++i) {
        const float a=float(i)*1.0472f+.52f;
        const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        if(v>=4)continue;
        const int tall=2+(i&1);
        k.col(u,v,g+1,g+tall,stone(),Built,5);
        k.put(u,v,g+tall+1,k.moss(u,v,g+tall+1),Leaf);
        if(i%2==0)k.glow(u,v,g+tall+2,mix(lampGlow(),sporeGlow(),8));
    }
    // the island and its moonflower
    b.put(0,0,g,k.moss(0,0,g),Leaf);
    k.col(0,0,g+1,g+3,leafDeep(),Leaf,3);
    k.put(1,0,g+2,leafLit(),Leaf);k.put(-1,0,g+1,leafLit(),Leaf);k.put(0,1,g+1,leafLit(),Leaf);
    k.glow(0,0,g+4,rgb(206,236,222));
    for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})k.put(d[0],d[1],g+4,bloomPale(),Leaf);
    // lily pads resting on the water, reeds at the back
    const int lu[5]={-3,2,3,-2,1},lv[5]={1,-3,2,-2,3};
    for(int i=0;i<5;++i){b.put(lu[i],lv[i],g,b.vary(leafLit(),lu[i],lv[i],g,6),Leaf);if(i==1 || i==4)k.put(lu[i],lv[i],g+1,bloom(),Leaf);}
    for(int i=0;i<4;++i){const int u=-2+i,v=-4;if(!b.wet(u,v))continue;for(int z=g-1;z<=g+2+(i&1);++z)b.put(u,v,z,b.vary(leafDeep(),u,v,z,4),Leaf);}
    b.scenery(0,6,45,-999,0);
    b.chest(4,4,0);
    for(int i=0;i<8;++i){const float a=float(i)*.785f+.2f;k.fern(int(std::lround(std::cos(a)*7.f)),int(std::lround(std::sin(a)*7.f)),1);}
}

// ---- The Root Falls: thick roots pour down the rock face into a pool; water runs between them, and glow moss grows
// in the spray. Behind the curtain, a dry ledge.
inline void falls(Build &b) {
    K k(b,0);
    const int g=b.middle(5);b.flatten(5,g,4);
    const int w=std::max(b.wall,-10);
    for(int v=w;v<=-1;++v)for(int u=-4;u<=4;++u)if(b.open(u,v))b.level(u,v,g);
    // a ledge dug behind the falls
    for(int u=-3;u<=3;++u){b.dig(u,w,g+1,g+7);b.dig(u,w-1,g+1,g+7);}
    const int top=std::min(k.rf(0,w+1),g+16);
    // the pool in front
    for(int dv=-3;dv<=3;++dv)for(int du=-4;du<=4;++du){const int u=du,v=w+3+dv;
        if(du*du*9+dv*dv*16>144)continue;b.pool(u,v,g,2);b.put(u,v,g-2,mix(sporeGlow(),b.dark(),9),Glow);}
    // the roots on the face, columns of water between them
    for(int u=-4;u<=4;++u) {
        const bool root=(u+4)%3==0;
        for(int z=g+1;z<=top;++z) {
            if(root){k.face(u,w-2,z,b.vary(z%4?bark():barkDark(),u,w-2,z,5),Wood);
                if(z>g+7)k.put(u,w+1,z,b.vary(bark(),u,w+1,z,5),Wood);}
            else if(z>g+7){k.face(u,w-2,z,b.vary(z%3?b.dark():k.moss(u,w,z),u,w-2,z,4),Leaf);
                k.put(u,w+1,z,rgb(96,150,150),Water);}
        }
        // the roots run out under the water and the falls land in it
        if(root){k.put(u,w+1,g+7,barkDark(),Wood);for(int z=g+1;z<=g+6;++z)k.put(u,w+1,z,b.vary(bark(),u,w+1,z,5),Wood);}
        else for(int z=g+1;z<=g+7;++z)k.put(u,w+1,z,rgb(96,150,150),Water);
    }
    // glow moss in the spray
    for(int i=0;i<6;++i){const int u=-5+int(k.hs(i,0x31)%11u),z=g+3+int(k.hs(i,0x32)%(unsigned)std::max(1,top-g-5));k.face(u,w-2,z,lampGlow(),Glow);}
    k.put(-5,w,g+1,stoneDark());k.put(5,w,g+1,stoneDark());
    b.scenery(3,w+7,45);
    b.chest(0,w,0,0,g+2);
    for(int i=0;i<6;++i)k.fern(-5+int(k.hs(i,0x33)%11u),w+7+int(k.hs(i,0x34)%3u),1);
}

// ---- The Elder's Wallow: an Elder Fernback's mud wallow in a ring of trampled giant ferns, gnawed roots and bones,
// and the shiny things it sleeps on.
inline void wallow(Build &b) {
    K k(b,0);
    const int g=b.middle(7);b.flatten(7,g,4);
    for(int dv=-8;dv<=8;++dv)for(int du=-8;du<=8;++du) {
        const float d=std::sqrt(float(du*du+dv*dv*1.4f));
        if(d<=3.6f){b.level(du,dv,g-1);b.put(du,dv,g-1,b.vary(mud(),du,dv,g,5));}
        else if(d<=5.f)b.put(du,dv,g,b.vary(mix(mud(),b.second(),8),du,dv,g,5));
        else if(d<=8.f)k.inlay(du,dv,k.moss(du,dv,g));
    }
    // giant fern fronds round the rim, bent outward
    for(int i=0;i<9;++i) {
        const float a=float(i)*.698f+.2f;const float ca=std::cos(a),sa=std::sin(a);
        const int u=int(std::lround(ca*6.f)),v=int(std::lround(sa*6.f));
        if(!k.ok(u,v) || (v>4 && std::abs(u)<3))continue;
        const int gg=k.gr(u,v);
        k.col(u,v,gg+1,gg+2,b.second(),Leaf,4);
        k.line(float(u),float(v),float(gg+3),float(u)+ca*3.f,float(v)+sa*3.f,float(gg+5),.6f,mix(b.accent(),b.shine(),4),Leaf);
        k.line(float(u)+ca*3.f,float(v)+sa*3.f,float(gg+5),float(u)+ca*5.f,float(v)+sa*5.f,float(gg+3),.6f,b.accent(),Leaf);
    }
    // a fallen log at the back, gnawed, the hoard under its end
    for(int u=-4;u<=4;++u)for(int dv=-1;dv<=1;++dv)for(int z=0;z<=2;++z){
        if(dv*dv+(z-1)*(z-1)>1)continue;const int v=-6+dv;k.put(u,v,k.gr(u,-6)+1+z,b.vary(z==2?k.moss(u,v,z):bark(),u,v,z,5),z==2?Leaf:Wood);}
    b.chest(0,-4,1);
    k.bones(-3,2,5);k.bones(3,-1,4);
    b.guard(0,0,1);
}

// ---- The Moss-gatherer's Camp: a small camp left in a hurry: a tent, a cold fire ring, a rack of drying moss,
// and a journal that ends mid-thought.
const wchar_t *const campTexts[]={L"Read the journal",
    L"Something big walks past at night, slow as a hill, smelling of rot. Tonight I follow it.",
    L"Search the tent",L"A bedroll still holds the shape of someone small. Their boots are gone."};
inline void camp(Build &b) {
    K k(b,0);
    const int g=b.middle(6);b.flatten(6,g,4);
    // the fire ring, cold: stones round black logs and ash
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du) {
        const int d2=du*du+dv*dv;const int u=du,v=2+dv;
        if(d2<=1)k.inlay(u,v,rgb(78,74,70));
        else if(d2<=5)k.put(u,v,g+1,b.vary(stoneDark(),u,v,g+1,6));
    }
    k.put(-1,2,g+1,rgb(44,38,34),Wood);k.put(0,2,g+1,rgb(56,46,38),Wood);k.put(1,2,g+1,rgb(44,38,34),Wood);k.put(0,1,g+1,rgb(52,42,36),Wood);
    // the lean-to: two posts, a ridge pole, a sloping roof of bark slabs and leaves down to the ground at the back
    for(const int u:{2,6})k.col(u,-1,g+1,g+4,bark(),Wood,4);
    for(int u=2;u<=6;++u) {
        k.put(u,-1,g+5,b.vary(barkLight(),u,-1,g+5,4),Wood);
        for(int q=1;q<=4;++q){const int v=-1-q,z=g+5-q;k.put(u,v,z,b.vary(((u+q)&1)?leafLit():bark(),u,v,z,5),((u+q)&1)?Leaf:Wood);}
    }
    // the drying rack: two posts, a pole, bundles of gathered moss hanging from it
    for(const int u:{-6,-2})k.col(u,-3,g+1,g+4,bark(),Wood,4);
    for(int u=-6;u<=-2;++u)k.put(u,-3,g+5,b.vary(barkLight(),u,-3,g+5,4),Wood);
    for(int u=-5;u<=-3;++u){k.put(u,-3,g+4,b.vary(leafPale(),u,-3,g+4,6),Leaf);if(u!=-4)k.put(u,-3,g+3,b.vary(leafLit(),u,-3,g+3,6),Leaf);}
    // baskets of moss and a crate with the journal
    for(const int u:{-6,-5}){k.put(u,0,g+1,barkLight(),Wood);k.put(u,0,g+2,b.vary(leafLit(),u,0,g+2,6),Leaf);}
    b.scenery(4,-2,69);      // the bedroll under the lean-to
    b.read(-4,3,25,0);      // the journal on a crate
    b.chest(6,2,0);
    k.shroom(-6,4,1,sporeGlow(),true);k.shroom(5,5,1,sporeGlow(),true);
    for(int i=0;i<6;++i){const float a=k.fr(i,0x41)*6.2832f;k.fern(int(std::lround(std::cos(a)*6.5f)),int(std::lround(std::sin(a)*6.5f)),1);}
}

// ---- The Moss Warden: a kneeling stone figure in a leaf hood, holding out a bowl of glowing moss, in a little
// garden laid out in four beds.
const wchar_t *const wardenTexts[]={L"Read the plinth",L"For the warden who kept the moss, and was kept by it."};
inline void warden(Build &b) {
    K k(b,0);
    const int g=b.middle(7);b.flatten(7,g,4);
    const Rgb st=stone(),sd=stoneDark();
    auto mossy=[&](int u,int v,int z,Rgb c)->Rgb{return (k.hs(u,v,z+0x50)%6u==0)?k.moss(u,v,z):c;};
    auto S=[&](int u,int v,int z,Rgb c){k.put(u,v,z,b.vary(mossy(u,v,z,c),u,v,z,4));};
    // a cross of paths, beds of dark soil with flowers and ferns in the quarters
    for(int dv=-7;dv<=7;++dv)for(int du=-7;du<=7;++du) {
        if(du*du+dv*dv>49)continue;
        if(std::abs(du)<=1 || std::abs(dv)<=1){k.inlay(du,dv,b.vary(sd,du,dv,g,5));continue;}
        if(std::abs(du)<=4 && std::abs(dv)<=4 && dv<0)continue;
        k.inlay(du,dv,b.vary(mud(),du,dv,g,4));
        if(((du+dv)&1)==0 && (std::abs(du)>=3 || dv>=3))k.flower(du,dv,2);
    }
    // the plinth: two steps
    const int pv=-3;
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){S(du,pv+dv,g+1,sd);if(std::abs(du)<=2 && std::abs(dv)<=2)S(du,pv+dv,g+2,st);}
    // kneeling: shins along the plinth, knees forward, the body upright, shoulders, arms forward to the bowl
    for(const int s:{-1,1})for(int dv=-2;dv<=1;++dv){S(s,pv+dv,g+3,st);S(s*2,pv+dv,g+3,st);}
    for(int du=-2;du<=2;++du){S(du,pv+1,g+4,st);S(du,pv,g+4,st);}
    for(int z=g+4;z<=g+9;++z)for(int du=-2;du<=2;++du)for(int dv=-2;dv<=-1;++dv){if(std::abs(du)==2 && z<g+7)continue;S(du,pv+dv,z,st);}
    for(int du=-3;du<=3;++du)for(int dv=-2;dv<=-1;++dv)S(du,pv+dv,g+9,st);
    for(const int s:{-1,1}){S(s*3,pv-1,g+8,st);S(s*3,pv,g+8,st);S(s*3,pv+1,g+8,st);S(s*3,pv+1,g+7,st);S(s*3,pv+2,g+7,st);}
    // the bowl held out in both hands, full of glowing moss
    for(int du=-2;du<=2;++du)for(int dv=2;dv<=4;++dv){S(du,pv+dv,g+6,sd);if(dv==4 || std::abs(du)==2)S(du,pv+dv,g+7,sd);}
    for(int du=-1;du<=1;++du)for(int dv=2;dv<=3;++dv)k.glow(du,pv+dv,g+7,(du+dv)&1?lampGlow():mix(lampGlow(),b.accent(),5));
    // head and the leaf hood falling down the back
    for(int z=g+10;z<=g+12;++z)for(int du=-1;du<=1;++du)for(int dv=-2;dv<=0;++dv)S(du,pv+dv,z,st);
    k.put(-1,pv,g+11,sd);k.put(1,pv,g+11,sd);       // the eyes, carved shut
    k.blob(0.f,float(pv-1),float(g+12),2.5f,2.4f,1.8f,[&](int u,int v,int z,Rgb &c,unsigned char &t){
        if(v>=pv+1)return false;if(z<g+12 && v>pv-2 && std::abs(u)<=1)return false;
        c=b.vary(leafLit(),u,v,z,6);if(k.hs(u,v,z)%5u==0)c=leafDeep();t=Leaf;return true;});
    for(int z=g+9;z<=g+11;++z)for(int du=-2;du<=2;++du)k.put(du,pv-3,z,b.vary(leafDeep(),du,pv-3,z,6),Leaf);
    // a root climbing the back up to the shoulder
    for(int z=g+2;z<=g+8;++z){k.put(2,pv-3,z,b.vary(bark(),2,pv-3,z,5),Wood);if(z>=g+5)k.put(1,pv-3,z,b.vary(barkDark(),1,pv-3,z,5),Wood);}
    b.read(0,2,45,0);
}

// =====================================================================================================================
// SMALL: little discoveries
// =====================================================================================================================

// ---- The Sleeping Idol: a root carved into a sleeping face in a wall niche, crowned with moss.
inline void idol(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,4);
    const int w=std::max(b.wall,-6);
    for(int v=w-1;v<=-2;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+10);
    const int iv=w;   // the idol stands at the back of the niche
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(du*du+dv*dv<=1 || dv<0)
        k.col(du,iv+dv,g+1,g+6,bark(),Wood,5);
    // the face: closed eyes as lit slits, a mouth line
    k.put(-1,iv+1,g+5,mix(lampGlow(),b.dark(),5),Glow);k.put(1,iv+1,g+5,mix(lampGlow(),b.dark(),5),Glow);
    k.put(0,iv+1,g+3,barkDark(),Wood);
    k.blob(0.f,float(iv),float(g+7),2.2f,1.6f,1.4f,[&](int u,int v,int h,Rgb &c,unsigned char &t){c=k.moss(u,v,h);t=Leaf;return h>=g+7;});
    // offerings: two small stones and a flower
    k.put(-2,iv+2,g+1,stoneDark());k.put(2,iv+2,g+1,stone());k.flower(1,iv+3,2);
    b.scenery(0,iv+3,45);
}

// ---- The Fallen Forager: a skeleton under a root with a spilled basket of glowing mushrooms and a note.
const wchar_t *const foragerTexts[]={L"Read the note",L"Gone to look for the blue caps by the stream. Back before the lamps fade. Save me some soup."};
inline void forager(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,3);
    // the root arching over
    k.line(-4.f,-2.f,float(g+1),-1.f,-2.f,float(g+4),1.f,bark());k.line(-1.f,-2.f,float(g+4),3.f,-2.f,float(g+1),1.f,bark());
    k.skeleton(-3,0);
    // the basket, tipped, and its mushrooms
    k.put(2,1,g+1,barkLight(),Wood);k.put(3,1,g+1,barkLight(),Wood);k.put(2,1,g+2,barkLight(),Wood);
    k.glow(3,2,g+1,sporeGlow());k.glow(4,1,g+1,sporeGlow());k.glow(2,3,g+1,shade(sporeGlow(),-20));
    b.read(-1,1,44,0);
}

// ---- The Sleeping Snapvine: a giant snapvine coiled on its stalk, jaws shut, a red glow leaking from its throat.
inline void snapvine(Build &b) {
    K k(b,0);
    const int g=b.middle(4);b.flatten(4,g,3);
    const Rgb stem=rgb(92,132,62),jaw=rgb(112,150,64),jawDark=rgb(82,112,50),tooth=rgb(236,232,210);
    // broad leaves at the foot, each with a darker midrib
    for(int i=0;i<6;++i) {
        const float a=float(i)*1.0472f+.3f;const float ca=std::cos(a),sa=std::sin(a);
        for(int s=1;s<=8;++s){const float t=float(s)*.5f;const float w=t<1.f?0.f:1.2f*std::sin(3.1416f*(t-1.f)/3.f);
            const int u=int(std::lround(ca*t)),v=int(std::lround(sa*t));
            k.put(u,v,g+1+(t>=3.5f?1:0),b.vary(s<=2?leafDeep():leafLit(),u,v,s,5),Leaf);
            if(w>.5f){const int u2=int(std::lround(ca*t-sa*w)),v2=int(std::lround(sa*t+ca*w)),u3=int(std::lround(ca*t+sa*w)),v3=int(std::lround(sa*t-ca*w));
                k.put(u2,v2,g+1,b.vary(leafLit(),u2,v2,s,6),Leaf);k.put(u3,v3,g+1,b.vary(leafPale(),u3,v3,s,6),Leaf);}}
    }
    // the stalk: up out of the leaves, bending over toward the front
    k.line(0.f,0.f,float(g+1),0.f,0.f,float(g+6),.8f,stem,Leaf);
    k.line(0.f,0.f,float(g+6),.5f,1.f,float(g+8),.8f,stem,Leaf);
    k.line(.5f,1.f,float(g+8),.5f,2.f,float(g+9),.7f,stem,Leaf);
    // the head: two jaws, a gap between them showing teeth and a red throat; the hinge at the back
    const float hu=.5f,hv=4.f;const int hz=g+8;
    k.blob(hu,hv,float(hz),2.4f,2.6f,1.6f,[&](int u,int v,int z,Rgb &c,unsigned char &t){
        const float x=(float(u)-hu)/2.4f,y=(float(v)-hv)/2.6f;const float rim=x*x+y*y;
        if(z==hz && v>=3){                                  // the mouth
            if(rim>.45f){c=tooth;t=Built;return true;}
            c=(u+v)&1?rotGlow():shade(rotGlow(),-30);t=Glow;return true;}
        c=b.vary(z>hz?jaw:jawDark,u,v,z,5);
        if(z>hz && k.hs(u,v,z)%6u==0)c=leafPale();
        t=Leaf;return true;});
    b.scenery(-3,3,45);
}

// ---- The Root Mural: a picture cut into the rock: a great tree with its roots spread under the ground, and a small
// figure kneeling under it.
inline void mural(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,3);
    // the face, per column: the first rock behind
    auto faceAt=[&](int u)->int{for(int v=0;v>=-12;--v)if(!b.open(u,v))return v;return -999;};
    // a frame 11 wide, 8 high; picture inside
    static const char *pic[8]={
        "SSSSSSSSSSS",
        "S..LLLLL..S",
        "S.LLLGLLL.S",
        "S..LLLLL..S",
        "S....T....S",
        "SGGGGTGGGGS",
        "SRR.RTR.KRS",
        "SSSSSSSSSSS"};
    for(int row=0;row<8;++row)for(int c=0;c<11;++c) {
        const int u=c-5,v=faceAt(u);if(v<=-999)continue;
        const int z=g+8-row;
        const char ch=pic[row][c];
        Rgb col;unsigned char t=Built;
        switch(ch){
            case 'S':col=b.vary(stone(),u,v,z,4);break;
            case 'L':col=b.vary(b.accent(),u,v,z,5);break;
            case 'G':col=row==2?lampGlow():b.vary(b.second(),u,v,z,4);t=row==2?Glow:Built;break;
            case 'T':col=b.vary(bark(),u,v,z,4);break;
            case 'R':col=b.vary(barkLight(),u,v,z,4);break;
            case 'K':col=bloomPale();break;
            default:col=b.vary(stoneDark(),u,v,z,3);break;
        }
        k.face(u,v,z,col,t);
    }
    // moss grows over the top of the frame
    for(int u=-6;u<=6;++u){const int v=faceAt(u);if(v>-999 && b.open(u,v+1))k.put(u,v+1,g+9,k.moss(u,v,g+9),Leaf);}
    for(int u=-6;u<=6;++u){const int v=faceAt(u);if(v>-999 && b.open(u,v+1) && k.hs(u,0x61)%2u)k.put(u,v+1,g+8,k.moss(u,v,g+8),Leaf);}
    int fv=faceAt(0);if(fv<=-999)fv=-3;
    b.scenery(0,fv+2,45);
}

// ---- The Sealed Root Niche: a hidden cell behind a crumbling seam, roots grown round an old chest.
inline void niche(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,3);
    const int w=std::max(b.wall,-8);          // the rock face behind
    const int R=2,cv=w-1-R;                   // the cell's middle, dug back behind a short neck
    for(int v=-1;v>=w-1;--v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+5);
    for(int v=w-1;v>=cv-R;--v)for(int u=-R;u<=R;++u)if(u*u+(v-cv)*(v-cv)<=R*R+1)b.dig(u,v,g,g+6);
    for(int u=-1;u<=1;++u)b.seam(u,w);
    // roots round the walls, a moss floor, the chest on a root cradle between two lights
    for(int v=cv-R;v<=cv+R;++v)for(int u=-R;u<=R;++u){const int d2=u*u+(v-cv)*(v-cv);if(d2>R*R+1 || d2<(R-1)*(R-1)+1)continue;
        if(v>=cv+R-1 && std::abs(u)<=1)continue;b.put(u,v,g+1,b.vary(bark(),u,v,g+1,5),Wood);
        if(k.hs(u,v,1)%2u)b.put(u,v,g+2,k.moss(u,v,g+2),Leaf);}
    for(int u=-1;u<=1;++u)for(int v=cv-1;v<=cv+1;++v)b.put(u,v,g,k.moss(u,v,g),Leaf);
    b.put(0,cv-1,g+1,barkDark(),Wood);
    b.chest(0,cv-1,2,0,g+2);
    b.glow(-1,cv-2,g+1,lampGlow());b.glow(1,cv-2,g+1,lampGlow());
}

// ---- The Hollow Log: a fallen giant's trunk, hollow and dry, moss for a bed inside and lights at the far end.
inline void rest(Build &b) {
    K k(b,0);
    const int g=b.middle(5);b.flatten(5,g,3);
    const float cz=float(g)+3.5f;
    // the log along u: a thick bark shell, hollow, moss over the top, the cut ends showing their rings
    for(int u=-5;u<=5;++u)for(int dv=-4;dv<=4;++dv)for(int z=g+1;z<=g+7;++z) {
        const float d=std::sqrt(float(dv*dv)+(float(z)-cz)*(float(z)-cz));
        if(d>3.6f || d<2.3f)continue;
        const bool top=float(z)-cz>1.8f;
        Rgb c=((u+dv*2+z)%5==0)?barkDark():bark();
        if(top && k.hs(u,dv,z)%4u)c=k.moss(u,dv,z);
        if(std::abs(u)==5)c=d<2.9f?barkLight():d<3.2f?shade(barkLight(),-22):bark();
        k.put(u,dv,z,b.vary(c,u,dv,z,4),top && !(std::abs(u)==5)?Leaf:Wood);
    }
    // bracket fungus on the flanks, a branch stub on top with a leafy shoot
    for(const int s:{-1,1})for(int u=-3;u<=3;u+=3){k.put(u,s*4,g+3,rgb(210,174,128));k.put(u+1,s*4,g+3,rgb(190,154,110));}
    k.col(1,0,g+8,g+9,bark(),Wood,4);k.put(1,0,g+10,leafLit(),Leaf);k.put(2,0,g+9,leafLit(),Leaf);k.put(0,0,g+10,leafPale(),Leaf);
    k.put(-2,0,g+8,leafLit(),Leaf);k.put(-3,0,g+8,leafDeep(),Leaf);
    // inside: a moss bed on the floor of the shell, glowing caps at the far end
    for(int u=-4;u<=3;++u)for(int dv=-1;dv<=1;++dv)k.put(u,dv,g+1,k.moss(u,dv,g+1),Leaf);
    k.glow(3,-1,g+2,sporeGlow());k.glow(3,1,g+2,shade(sporeGlow(),-20));k.glow(2,1,g+2,mix(sporeGlow(),lampGlow(),8));
    b.scenery(-3,0,69,g+2);
    k.fern(-7,2,1);k.fern(7,-2,1);
}

// ---- The Whispering Hollow: a round chamber in the rock under a low dome, roots hanging with lit tips, a hollow
// stump in the middle that gives every sound back.
inline void echo(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(4,g,3);
    const int w=std::max(b.wall,-9);
    const int R=5,cv=w-2-R;
    for(int v=-1;v>=w-2;--v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+6);
    for(int v=w-2;v>=cv-R;--v)for(int u=-R;u<=R;++u){const int d2=u*u+(v-cv)*(v-cv);if(d2>R*R+1)continue;
        const float d=std::sqrt(float(d2));b.dig(u,v,g,g+6+int(std::lround(4.f*(1.f-d/float(R)))));}
    // a ring of small stones, the hollow stump, roots hanging from the dome with lit tips
    for(int i=0;i<10;++i){const float a=float(i)*.628f;const int u=int(std::lround(std::cos(a)*float(R-1))),v=cv+int(std::lround(std::sin(a)*float(R-1)));
        if(v>=cv+R-3 && std::abs(u)<=2)continue;b.put(u,v,g+1,b.vary(stoneDark(),u,v,g+1,5));}
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du){if(du==0 && dv==0){b.put(0,cv,g+1,barkDark(),Wood);continue;}
        for(int z=g+1;z<=g+2+((du+dv)&1);++z)b.put(du,cv+dv,z,b.vary(bark(),du,cv+dv,z,5),Wood);}
    for(int i=0;i<7;++i){const float a=float(i)*.9f+.3f;const float d=2.f+k.fr(i,0x71)*float(R-3);
        const int u=int(std::lround(std::cos(a)*d)),v=cv+int(std::lround(std::sin(a)*d));const int top=k.rf(u,v);
        if(top<=-999)continue;const int len=1+int(k.hs(i,0x72)%2u);
        for(int z=top-1;z>=top-len;--z)b.put(u,v,z,b.vary(bark(),u,v,z,5),Wood);
        b.glow(u,v,top-len-1,lampGlow());}
    b.scenery(0,cv+2,45);
    b.chest(-2,cv-R+2,0);
}

// ---- The Spore Ring: a ring of teal-glowing sporepods round a mossy standing stone cut with a spiral.
inline void spores(Build &b) {
    K k(b,0);
    const int g=b.middle(4);b.flatten(4,g,3);
    k.lawn(0,0,5,0);
    const int n=9;
    for(int i=0;i<n;++i) {
        const float a=float(i)*6.2832f/float(n);
        const int u=int(std::lround(std::cos(a)*4.f)),v=int(std::lround(std::sin(a)*4.f));
        if(v>=3 && std::abs(u)<=1)continue;   // the way in
        const int tall=1+int(k.hs(i,0x81)%2u);
        k.col(u,v,g+1,g+tall,b.second(),Leaf,4);
        k.glow(u,v,g+tall+1,sporeGlow());
        k.put(u,v,g+tall+2,shade(sporeGlow(),-40),Leaf);
    }
    // the standing stone, with a spiral of glow moss
    k.col(0,0,g+1,g+5,stone(),Built,5);k.col(0,-1,g+1,g+4,stoneDark(),Built,5);k.put(0,0,g+6,k.moss(0,0,g+6),Leaf);
    k.put(0,1,g+2,mix(lampGlow(),b.dark(),4),Glow);k.put(0,1,g+4,mix(lampGlow(),b.dark(),4),Glow);
    b.scenery(0,2,45);
    b.chest(-2,-2,0);
}
}   // namespace overgrown

constexpr Def overgrownSet[]={
    // ---- large: whole regions
    {"overgrown.rootvault",L"The Rootvault","Giant root columns hold up this cavern like the pillars of a hall, with moss lamps hanging in the nave.",
     Large,FitRegion,34,0,6,0,&overgrown::cathedral,{},nullptr},
    {"overgrown.rotheart",L"The Rotheart Hollow","The Rotheart Treant keeps its lair among dead roots and the bones of those who came looking.",
     Large,FitRegion,36,0,5,0,&overgrown::rotheart,{},overgrown::rotheartTexts},
    {"overgrown.temple",L"The Drowned Temple","An old moss-keepers' shrine whose vault opens to beast stones touched in the right order.",
     Large,FitRegion,34,0,6,0,&overgrown::temple,
     {PuzzleOrder,4,"1203",0,L"The stones go quiet, and the roots on the vault stay shut.",L"Stone grinds on stone, and the roots across the vault draw back."},
     overgrown::templeTexts},
    {"overgrown.sanctuary",L"The Mossbloom Sanctuary","The Mossbloom Menders tend a glowing pool here, ringed by flowering trees.",
     Large,FitRegion,34,0,5,0,&overgrown::sanctuary,{},overgrown::sanctuaryTexts},
    {"overgrown.bridges",L"The Root Bridges","The sunken stream runs through a mossy cut here, crossed by bridges that are living roots.",
     Large,FitRegion,34,0,6,0,&overgrown::stream,{},nullptr},
    // ---- medium: set pieces
    {"overgrown.gate",L"The Strangled Gate","A stone arch in the rock whose vault is barred by roots that answer three levers.",
     Medium,FitWall,6,9,10,0,&overgrown::gate,
     {PuzzleOrder,3,"120",0,L"The levers clunk back, and the roots stay where they are.",L"The roots across the arch creak and pull aside."},
     overgrown::gateTexts},
    {"overgrown.mothvault",L"The Moth Vault","A domed root house that opens only when all its moss lamps burn together.",
     Medium,FitFloor,9,10,8,0,&overgrown::moths,
     {PuzzleTimed,4,nullptr,20,L"The lamp gutters out before the others are lit.",L"Pale moths pour out of the dome, and the bark door falls open."},
     overgrown::mothTexts},
    {"overgrown.glowpool",L"The Glowmoss Pool","A round pool lit from below by moss that grows on its bed.",
     Medium,FitWater,7,7,10,0,&overgrown::pool,{},nullptr},
    {"overgrown.rootfalls",L"The Root Falls","Water runs down a rock face between thick roots into a small cold pool.",
     Medium,FitWall,6,9,8,0,&overgrown::falls,{},nullptr},
    {"overgrown.wallow",L"The Elder's Wallow","An Elder Fernback wallows here among trampled ferns and sleeps on what it finds.",
     Medium,FitFloor,8,8,8,0,&overgrown::wallow,{},nullptr},
    {"overgrown.camp",L"The Moss-gatherer's Camp","A gnobold moss-gatherer camped here and left in a hurry.",
     Medium,FitFloor,7,7,10,0,&overgrown::camp,{},overgrown::campTexts},
    {"overgrown.warden",L"The Moss Warden","A kneeling stone warden holds out a bowl of glowing moss over a small garden.",
     Medium,FitFloor,8,15,6,0,&overgrown::warden,{},overgrown::wardenTexts},
    // ---- small: little discoveries
    {"overgrown.idol",L"The Sleeping Idol","A root carved into a sleeping face keeps watch from a wall niche.",
     Small,FitWall,4,10,10,0,&overgrown::idol,{},nullptr},
    {"overgrown.forager",L"The Fallen Forager","A forager's bones lie under a root beside a spilled basket of glowing caps.",
     Small,FitFloor,4,6,10,0,&overgrown::forager,{},overgrown::foragerTexts},
    {"overgrown.snapvine",L"The Sleeping Snapvine","A giant snapvine sleeps coiled on its stalk with a red glow behind its teeth.",
     Small,FitFloor,5,11,8,0,&overgrown::snapvine,{},nullptr},
    {"overgrown.mural",L"The Root Mural","A picture cut into the rock shows a great tree whose roots spread wider than its branches.",
     Small,FitWall,4,10,10,0,&overgrown::mural,{},nullptr},
    {"overgrown.niche",L"The Sealed Root Niche","A hidden cell behind a crumbling seam, its old chest held in roots.",
     Small,FitWall,3,6,6,0,&overgrown::niche,{},nullptr},
    {"overgrown.log",L"The Hollow Log","A fallen giant's trunk lies hollow and dry, with moss inside for a bed.",
     Small,FitFloor,6,9,10,0,&overgrown::rest,{},nullptr},
    {"overgrown.whisper",L"The Whispering Hollow","A round chamber in the rock gives every sound back a moment late.",
     Small,FitWall,4,6,8,0,&overgrown::echo,{},nullptr},
    {"overgrown.sporering",L"The Spore Ring","A ring of glowing sporepods breathes round a mossy standing stone.",
     Small,FitFloor,5,7,10,0,&overgrown::spores,{},nullptr},
};
inline Set setOvergrown(){return {overgrownSet,int(sizeof(overgrownSet)/sizeof(*overgrownSet))};}
