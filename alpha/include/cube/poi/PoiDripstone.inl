// 2.2.224 points of interest: Dripstone Cave (look 4). Included by poi/PoiFramework.inl inside
// caverns::landscape::poi. notes2222x\poi-framework.md (interface), notes2218\dungeons.md (the biome: "the classic
// limestone cave: a chain of tall halls forested with stalagmites, dripping roofs, cistern pools").
// Twenty authored places: five whole halls (a stalagmite forest, a drowned cistern with sluice wheels, Old Flowstone's
// basin, a pearl sanctuary, a calcite court), seven set pieces (tuned chime stones, a flowstone curtain, a pearl nest,
// a soda-straw gallery, a rockling hoard, a drowned survey camp, a weeping statue) and eight small finds.
// Pure function of the site (Build::hash/frac); no rand().
namespace dripstone {
// ---- the biome's own colours beside the floor's palette (cool greys, calcite cream, banded flowstone)
inline Rgb calc(){return rgb(208,202,186);}       // calcite
inline Rgb moon(){return rgb(228,228,220);}       // moonmilk
inline Rgb flowL(){return rgb(214,190,152);}      // flowstone bands, light to dark
inline Rgb flowM(){return rgb(186,154,116);}
inline Rgb flowD(){return rgb(150,118,88);}
inline Rgb stone(){return rgb(116,122,132);}      // dressed cistern stone
inline Rgb stoneD(){return rgb(90,95,104);}
inline Rgb stoneL(){return rgb(146,150,158);}
inline Rgb bone(){return rgb(222,216,196);}
inline Rgb wood(){return rgb(112,84,58);}
inline Rgb woodD(){return rgb(84,62,42);}
inline Rgb canvas(){return rgb(164,150,120);}
inline Rgb pearl(){return rgb(150,198,214);}      // the glows: cool and pale
inline Rgb aqua(){return rgb(104,180,204);}
inline Rgb deepGlow(){return rgb(84,140,168);}
// a flowstone band by height (Alpha's striped drapery)
inline Rgb band(int h,int shift=0){const int k=((h+shift)%8+8)%8;return k<3?flowL():k<5?flowM():k<6?flowD():calc();}
// A thin layer over Build: no voxel or ground change on the floor's ways (main and side ways, walking lanes, a margin),
// no voxel into a roof; spots for pieces found clear and level; the shapes the biome is built from.
struct K {
    Build &b;
    int R=0,S=0,lim=0;   // lim: a site that is not a whole region keeps its voxels within its own disc (+2)
    std::vector<unsigned char> way;
    struct Disc {int u,v,r;};
    std::vector<Disc> keep;           // set pieces: the scatter keeps out of them
    explicit K(Build &bb,int margin=2):b(bb) {
        R=b.r+10;S=2*R+1;lim=b.region?0:b.r+2;
        way.assign(std::size_t(S*S),0);
        std::vector<unsigned char> on(std::size_t(S*S),0);
        bool any=false;
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            if(!b.has(u,v))continue;
            int x,y;b.at(u,v,x,y);
            const std::size_t i=std::size_t((y-b.G.y0)*b.G.w+(x-b.G.x0));
            const bool w=(!b.G.art.empty() && (b.G.art[i]&(ArtRoute|ArtSide))) || (!b.G.lanes.empty() && b.G.lanes[i]);
            if(w){on[idx(u,v)]=1;any=true;}
        }
        if(!any)return;
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            if(!on[idx(u,v)])continue;
            for(int dv=-margin;dv<=margin;++dv)for(int du=-margin;du<=margin;++du) {
                if(du*du+dv*dv>margin*margin+1)continue;
                const int U=u+du,V=v+dv;if(U<-R||V<-R||U>R||V>R)continue;way[idx(U,V)]=1;
            }
        }
    }
    std::size_t idx(int u,int v)const{return std::size_t((v+R)*S+(u+R));}
    bool nearWay(int u,int v)const{return u>=-R && v>=-R && u<=R && v<=R && way[idx(u,v)];}
    bool ok(int u,int v)const{return b.open(u,v) && !b.wet(u,v) && !nearWay(u,v);}
    bool kept(int u,int v,int pad=0)const{for(const auto &d:keep)if((u-d.u)*(u-d.u)+(v-d.v)*(v-d.v)<=(d.r+pad)*(d.r+pad))return true;return false;}
    int gr(int u,int v)const{return b.ground(u,v);}
    int rf(int u,int v)const{return b.roof(u,v);}
    unsigned hs(int a,int c=0,int d=0)const{return b.hash(a,c,d);}
    float fr(int a,int c=0,int d=0)const{return b.frac(a,c,d);}
    // ---- voxels ----
    void put(int u,int v,int h,Rgb c,unsigned char t=Built)const {
        if(!b.has(u,v) || nearWay(u,v) || (lim && u*u+v*v>lim*lim))return;
        if(b.open(u,v) && h>=b.roof(u,v))return;
        b.put(u,v,h,c,t);
    }
    void glow(int u,int v,int h,Rgb c)const{put(u,v,h,c,Glow);}
    void col(int u,int v,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const{for(int h=h0;h<=h1;++h)put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);}
    void inlay(int u,int v,Rgb c,unsigned char t=Built)const{const int g=gr(u,v);if(g>-999)put(u,v,g,c,t);}
    // a block standing on each cell's own ground up to an absolute top
    void colGround(int u,int v,int h1,Rgb c,unsigned char t=Built,int sp=3)const{const int g=gr(u,v);if(g>-999)col(u,v,g+1,h1,c,t,sp);}
    void box(int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const {
        for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u)col(u,v,h0,h1,c,t,sp);
    }
    template<class F> void blob(float u0,float v0,float h0,float a,float bb,float c,F fn)const {
        for(int h=int(std::floor(h0-c));h<=int(std::ceil(h0+c));++h)for(int v=int(std::floor(v0-bb));v<=int(std::ceil(v0+bb));++v)
            for(int u=int(std::floor(u0-a));u<=int(std::ceil(u0+a));++u){
                const float x=(float(u)-u0)/a,y=(float(v)-v0)/bb,z=(float(h)-h0)/c;
                if(x*x+y*y+z*z>1.f)continue;
                const int g=gr(u,v);if(g<=-999 || h<g)continue;   // nothing under the ground or in the rock
                Rgb col;unsigned char type=Built;
                if(fn(u,v,h,col,type))put(u,v,h,col,type);
            }
    }
    // A dome standing on the ground: over each cell of an ellipse (radii a, bb) a column from that cell's own ground up
    // to the dome's surface (base + top*sqrt(1-r^2)), so it never overhangs a dip; fn colours each voxel (false: leave it
    // out, for a hollow or a doorway).
    template<class F> void mound(float u0,float v0,int base,float a,float bb,float top,F fn)const {
        for(int v=int(std::floor(v0-bb));v<=int(std::ceil(v0+bb));++v)for(int u=int(std::floor(u0-a));u<=int(std::ceil(u0+a));++u){
            const float x=(float(u)-u0)/a,y=(float(v)-v0)/bb,q=x*x+y*y;if(q>1.f)continue;
            const int gc=gr(u,v);if(gc<=-999)continue;
            const int H=base+int(std::lround(top*std::sqrt(1.f-q)));
            for(int h=gc+1;h<=H;++h){Rgb c;unsigned char t=Built;if(fn(u,v,h,c,t))put(u,v,h,c,t);}
        }
    }
    // A stalagmite: a banded cone; every cell of it rises from that cell's own ground (no overhang over a dip).
    void mite(int u,int v,int len,float rad,int shift=0,bool pale=false)const {
        const int g=gr(u,v);if(g<=-999)return;
        const int top=std::min(g+len,rf(u,v)-3);
        const int Rr=int(std::ceil(rad));
        for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du) {
            const float d=std::sqrt(float(du*du+dv*dv));if(d>rad+.2f)continue;
            const int gc=gr(u+du,v+dv);if(gc<=-999)continue;
            const int ht=g+int(std::lround(float(top-g)*(1.f-d/(rad+.6f))));   // this ring's top
            for(int h=gc+1;h<=ht;++h){const Rgb c=pale?(h>=ht-1?moon():calc()):(h>=top-1?calc():band(h,shift+du));put(u+du,v+dv,h,b.vary(c,u+du,v+dv,h,3),Rock);}
        }
    }
    // A stalactite: a banded cone hanging from each cell's own roof; its tip never comes lower than `lowest`;
    // `drop`: a pale glowing bead under the tip. Returns the tip's height (-999 none).
    int tite(int u,int v,int len,float rad,int lowest,bool drop=false,int shift=0)const {
        const int top=rf(u,v);if(top<=-999)return -999;
        const int tip=std::max(top-len,lowest);if(tip>=top-1)return -999;
        const int Rr=int(std::ceil(rad));
        for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du) {
            const float d=std::sqrt(float(du*du+dv*dv));if(d>rad+.2f)continue;
            const int rc=rf(u+du,v+dv);if(rc<=-999)continue;
            const int hb=tip+int(std::lround(float(top-tip)*(d/(rad+.6f))));   // this ring's lowest block
            for(int h=rc-1;h>=hb;--h)put(u+du,v+dv,h,b.vary(h<=tip+1?calc():band(h,shift+dv),u+du,v+dv,h,3),Rock);
        }
        if(drop && tip-1>gr(u,v)+3)glow(u,v,tip-1,pearl());
        return tip;
    }
    // A column from the ground to the roof, waisted in the middle, flared at both ends (they meet: a stalagmite and a
    // stalactite grown together).
    void column(int u0,int v0,float rad,int shift=0,bool lights=false)const {
        const int g=gr(u0,v0),top=rf(u0,v0);if(g<=-999)return;
        const int Rr=int(std::ceil(rad*1.6f));
        for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du) {
            const int gc=gr(u0+du,v0+dv),rc=rf(u0+du,v0+dv);if(gc<=-999)continue;
            const float d=std::sqrt(float(du*du+dv*dv));
            for(int h=gc+1;h<rc;++h){
                const float k=float(h-g)/float(std::max(1,top-g));
                const float flare=std::max(0.f,1.f-k*5.f)+std::max(0.f,1.f-(1.f-k)*5.f);
                const float w=rad*(.78f+.22f*std::fabs(2.f*k-1.f))+flare*rad*.55f;
                if(d>w+.3f)continue;
                const bool rib=((du*3+dv*5+h/3)&3)==0;
                put(u0+du,v0+dv,h,b.vary(rib?calc():band(h,shift+du),u0+du,v0+dv,h,3),Rock);
            }
        }
        if(lights)for(int a=0;a<4;++a){   // pale glows set into the column at head height and higher
            const float an=float(a)*1.5708f+fr(u0,v0,a)*.8f;const int h=g+4+a*3;
            const float k=float(h-g)/float(std::max(1,top-g));const float w=rad*(.78f+.22f*std::fabs(2.f*k-1.f))+std::max(0.f,1.f-k*5.f)*rad*.55f;
            const int du=int(std::lround(std::cos(an)*w)),dv=int(std::lround(std::sin(an)*w));
            if(h<top-1)glow(u0+du,v0+dv,h,aqua());
        }
    }
    // a rimstone pool: water at `surface` (sunk `depth`), a scalloped calcite rim one block over the water
    void rimPool(int u0,int v0,float rad,int surface,int depth,bool glowBed=false)const {
        const int Rr=int(std::ceil(rad))+1;
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u){
            const int U=u0+u,V=v0+v;
            if(!b.open(U,V) || nearWay(U,V))continue;
            const float d=std::sqrt(float(u*u+v*v))+.45f*std::sin(float(u*5+v*3)*.9f);
            if(d<=rad-.6f){b.pool(U,V,surface,depth);if(glowBed && (hs(U,V,0x51)%5u)==0)put(U,V,gr(U,V),pearl(),Glow);}
            else if(d<=rad+.6f){b.level(U,V,surface-1);put(U,V,surface,b.vary(calc(),U,V,surface,4));}
        }
    }
    // ---- ground ----
    // Level a disc to h, easing back over `blend`, never on or beside a way (those cells keep their ground).
    void flatTo(int u0,int v0,int rad,int h,int blend=4)const {
        const int Rr=rad+blend;
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u){
            const int U=u0+u,V=v0+v;if(!ok(U,V))continue;
            const float d=std::sqrt(float(u*u+v*v));if(d>float(Rr))continue;
            const float t=d<=float(rad)?1.f:1.f-ease((d-float(rad))/float(std::max(1,blend)));
            const int was=gr(U,V);b.level(U,V,int(std::lround(float(was)+float(h-was)*t)));
        }
    }
    int flat(int u0,int v0,int rad,int blend=4)const{const int h=b.middle(rad,u0,v0);flatTo(u0,v0,rad,h,blend);return h;}
    bool clearDisc(int cu,int cv,int rad,int tol)const {
        int lo=999,hi=-999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
            if(du*du+dv*dv>rad*rad)continue;
            if(!ok(cu+du,cv+dv) || kept(cu+du,cv+dv))return false;
            const int g=gr(cu+du,cv+dv);lo=std::min(lo,g);hi=std::max(hi,g);
        }
        return hi-lo<=tol;
    }
    // the spot nearest (u,v) whose disc is clear and level within tol, searched outward; tolerance loosens
    bool find(int &u,int &v,int rad,int reach,int tol=4)const {
        const int U0=u,V0=v;
        for(int t:{tol,tol+3,tol+6})for(int d=0;d<=reach;d+=2) {
            const int n=d==0?1:std::max(8,d*3);
            for(int k=0;k<n;++k){
                const float a=float(k)/float(n)*6.2832f+float(hs(U0,V0,d)%100u)*.01f;
                const int cu=U0+int(std::lround(std::cos(a)*float(d))),cv=V0+int(std::lround(std::sin(a)*float(d)));
                if(clearDisc(cu,cv,rad,t)){u=cu;v=cv;return true;}
            }
        }
        return false;
    }
    // The best spot in the site for a set piece of radius `rad`: every cell open, dry, off the ways and the kept discs,
    // the ring out to rad+blend off the ways too (so levelling it never leaves a step beside a way), the roof at least
    // `minRoom` over the ground, the ground as level as can be; nearest (pu,pv) among equals. false: none within `spread`.
    bool best(int &pu,int &pv,int rad,int blend,int minRoom,int spread)const {
        long long bestScore=1LL<<40;int bu=0,bv=0;const int lim=b.r-rad;const int RB=rad+blend;
        for(int v=-lim;v<=lim;v+=2)for(int u=-lim;u<=lim;u+=2) {
            if(u*u+v*v>lim*lim)continue;
            int lo=999,hi=-999,least=999;bool good=true;
            for(int dv=-RB;dv<=RB && good;++dv)for(int du=-RB;du<=RB && good;++du) {
                const int d2=du*du+dv*dv;if(d2>RB*RB)continue;
                const int U=u+du,V=v+dv;
                if(d2<=rad*rad){if(!ok(U,V) || kept(U,V)){good=false;break;}const int g=gr(U,V);lo=std::min(lo,g);hi=std::max(hi,g);least=std::min(least,rf(U,V)-g);}
                else if(d2<=(rad+1)*(rad+1) && (nearWay(U,V) || kept(U,V)))good=false;
            }
            if(!good || hi-lo>spread || least<minRoom)continue;
            const long long score=(long long)(hi-lo)*60+(long long)(std::lround(std::sqrt(float((u-pu)*(u-pu)+(v-pv)*(v-pv)))));
            if(score<bestScore){bestScore=score;bu=u;bv=v;}
        }
        if(bestScore==(1LL<<40))return false;
        pu=bu;pv=bv;return true;
    }
    // Decline the site (the builder found no room for its piece): an open chest sealed in solid rock fails the walk
    // proof, so the framework takes the site back whole and tries the next candidate.
    void fail()const {
        const int D=b.r+40;
        for(int v=-D;v<=D;v+=3)for(int u=-D;u<=D;u+=3) {
            if(u*u+v*v<(b.r+6)*(b.r+6))continue;
            bool rock=b.has(u,v);
            for(int dv=-3;dv<=3 && rock;++dv)for(int du=-3;du<=3 && rock;++du)if(!b.has(u+du,v+dv) || b.open(u+du,v+dv))rock=false;
            for(int dv=-13;dv<=13 && rock;++dv)for(int du=-13;du<=13 && rock;++du){if(!b.has(u+du,v+dv))continue;int x,y;b.at(u+du,v+dv,x,y);
                if(!b.G.art.empty() && (b.G.art[std::size_t((y-b.G.y0)*b.G.w+(x-b.G.x0))]&ArtSeal))rock=false;}
            if(rock){b.chest(u,v,0,0,0);return;}
        }
    }
    // Probe builds only (NOVA_POI_ONLY_LOOK, which the game never defines): aim the probe's renders at a whole
    // region's set piece instead of the region's middle.
    void focus(int u,int v,int rad)const {
#if defined(NOVA_POI_ONLY_LOOK)
        int x,y;b.at(u,v,x,y);auto &s=b.G.pois[std::size_t(b.site)];s.x=short(x);s.y=short(y);s.r=short(rad);
        if(b.open(u,v))s.ground=static_cast<signed char>(b.ground(u,v));
#else
        (void)u;(void)v;(void)rad;
#endif
    }
    // the least roof height over a disc's ground
    int room(int u0,int v0,int rad)const {
        int least=999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du)if(du*du+dv*dv<=rad*rad && b.open(u0+du,v0+dv))
            least=std::min(least,rf(u0+du,v0+dv)-gr(u0+du,v0+dv));
        return least==999?0:least;
    }
    // ---- scatter: stalagmites over the floor and stalactites over the roof of a disc, clear of the set pieces
    void forest(int u0,int v0,int rad,int count,int maxLen,int salt,float pairs=.5f,float drops=.25f)const {
        std::vector<std::array<int,2>> at;
        for(int q=0;q<count;++q) {
            const float a=fr(q,salt,1)*6.2832f,d=std::sqrt(fr(q,salt,2))*float(rad);
            const int u=u0+int(std::lround(std::cos(a)*d)),v=v0+int(std::lround(std::sin(a)*d));
            if(!ok(u,v) || kept(u,v,3))continue;
            bool crowd=false;for(const auto &p:at)if((p[0]-u)*(p[0]-u)+(p[1]-v)*(p[1]-v)<10)crowd=true;
            if(crowd)continue;
            bool clear=true;for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(!ok(u+du,v+dv))clear=false;
            if(!clear)continue;
            at.push_back({u,v});
            const int roomH=rf(u,v)-gr(u,v);
            const int len=std::clamp(3+int(fr(q,salt,3)*float(maxLen-3)),3,std::max(3,roomH/2));
            const float r=1.f+fr(q,salt,4)*1.6f*float(len)/float(maxLen);
            mite(u,v,len,r,q);
            if(fr(q,salt,5)<pairs)tite(u,v,std::max(3,roomH/3+int(fr(q,salt,6)*4.f)),r*.9f,gr(u,v)+len+3,fr(q,salt,7)<drops,q);
        }
    }
    // hanging stalactites only (a dripping roof), over cells that are not near the ground
    void roofDrips(int u0,int v0,int rad,int count,int salt,float drops=.2f)const {
        for(int q=0;q<count;++q){
            const float a=fr(q,salt,11)*6.2832f,d=std::sqrt(fr(q,salt,12))*float(rad);
            const int u=u0+int(std::lround(std::cos(a)*d)),v=v0+int(std::lround(std::sin(a)*d));
            if(!b.open(u,v))continue;
            const int roomH=rf(u,v)-gr(u,v);if(roomH<10)continue;
            tite(u,v,3+int(fr(q,salt,13)*float(roomH/3)),.8f+fr(q,salt,14)*1.4f,gr(u,v)+6,fr(q,salt,15)<drops,q);
        }
    }
    // a few bones lying about a spot
    void bones(int u,int v,int n)const{for(int k=0;k<n;++k){const int du=int(hs(u,v,k*3)%5u)-2,dv=int(hs(u,v,k*3+1)%5u)-2;
        const int g=gr(u+du,v+dv);if(g>-999 && ok(u+du,v+dv))put(u+du,v+dv,g+1,b.vary(bone(),u+du,v+dv,g,6));}}
};
// ======================================================================================== LARGE
// ---- The Stalagmite Forest: a hall of stalagmites and their stalactites, columns where they met, a clear pool.
inline void forestHall(Build &b) {
    K k(b);
    int pu=0,pv=-b.r/4;
    if(!k.best(pu,pv,7,3,12,10)){k.fail();return;}
    {
        const int g=b.middle(6,pu,pv);k.flatTo(pu,pv,7,g,4);
        k.rimPool(pu,pv,4.5f,g,2,true);
        k.keep.push_back({pu,pv,7});
        b.chest(pu+6,pv,1);
        k.mite(pu-4,pv-6,6,1.6f,1);k.mite(pu+3,pv-6,4,1.2f,3);
        k.tite(pu,pv,8,1.6f,g+6,true);   // the drip that filled it
    }
    // the great columns, where stalagmite and stalactite grew together
    for(int q=0;q<7;++q){
        const float a=float(q)/7.f*6.2832f+k.fr(q,0,0x21)*.6f;const float d=float(b.r)*(.45f+k.fr(q,0,0x22)*.3f);
        int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(!k.find(u,v,3,5,8))continue;
        k.column(u,v,1.8f+k.fr(q,0,0x23)*1.4f,q,q%2==0);
        k.keep.push_back({u,v,4});
    }
    k.forest(0,0,b.r-3,b.r*7,14,7,.6f,.3f);
    k.focus(pu,pv,16);
    k.roofDrips(0,0,b.r,b.r,3,.25f);
    int gu=0,gv=b.r/3;if(k.find(gu,gv,2,b.r/2,6))b.guard(gu,gv,0);
}
// ---- The Drowned Cistern: a sunken stone basin under arches, sluice wheels, a pump house that opens.
const wchar_t *const cisternTexts[]={
    L"Turn the tall sluice wheel",L"Turn the middle sluice wheel",L"Turn the short sluice wheel",
    L"Read the keeper's inscription",
    L"The keeper's rule is cut deep: open the high gate first, let the low gate run after it, and close with the middle."};
inline void cistern(Build &b) {
    K k(b);
    int cu=0,cv=-b.r/5;
    if(!k.best(cu,cv,11,3,12,12)){k.fail();return;}
    const int g=b.middle(8,cu,cv);k.flatTo(cu,cv,11,g,3);
    k.keep.push_back({cu,cv,14});
    const int H=5;   // the basin's half width
    // paving, the sunken basin, the parapet with gaps
    for(int dv=-11;dv<=11;++dv)for(int du=-11;du<=11;++du){
        const int U=cu+du,V=cv+dv;if(!k.ok(U,V) || du*du+dv*dv>11*11+4)continue;
        const int m=std::max(std::abs(du),std::abs(dv));
        if(m<H)b.pool(U,V,g,3);
        else if(m==H){k.put(U,V,g,stoneD());if((du+dv)%4!=0 || (std::abs(du)==H && std::abs(dv)==H))k.put(U,V,g+1,b.vary(stone(),U,V,g,4));}
        else k.put(U,V,g,b.vary((((du+12)/2+(dv+12)/2)&1)?stone():mix(stone(),stoneL(),6),U,V,g,3));
    }
    // a basin floor of old flagstones under the water, pale glows set among them
    for(int dv=-H+1;dv<=H-1;++dv)for(int du=-H+1;du<=H-1;++du){const int U=cu+du,V=cv+dv;if(!b.wet(U,V))continue;
        k.put(U,V,k.gr(U,V),(k.hs(U,V,3)%9u)==0?aqua():stoneD(),(k.hs(U,V,3)%9u)==0?Glow:Built);}
    // four piers in the water carrying arches; one has fallen
    const int top=std::min(g+11,k.room(cu,cv,8)+g-3);
    const int pu[4]={-3,3,3,-3},pv[4]={-3,-3,3,3};
    const int fallen=int(k.hs(cu,cv,9)%4u);
    for(int q=0;q<4;++q){
        const int U=cu+pu[q],V=cv+pv[q];
        const int h1=q==fallen?g+3:top;
        for(int dv=0;dv<2;++dv)for(int du=0;du<2;++du)k.col(U+du-(pu[q]<0?1:0),V+dv-(pv[q]<0?1:0),k.gr(U,V)+1,h1,stone(),Built,4);
    }
    // the arches between standing piers (a slab two thick resting on both)
    for(int q=0;q<4;++q){const int n=(q+1)%4;if(q==fallen || n==fallen)continue;
        const int u0=cu+pu[q],v0=cv+pv[q],u1=cu+pu[n],v1=cv+pv[n];
        for(int t=0;t<=6;++t){const int U=u0+(u1-u0)*t/6,V=v0+(v1-v0)*t/6;const int sag=(t==0||t==6)?0:(t==1||t==5)?1:2;
            for(int w=0;w<2;++w){const int Uw=U-(pu[q]<0 && u0==u1?1:0)+(u0==u1?w:0),Vw=V-(pv[q]<0 && v0==v1?1:0)+(v0==v1?w:0);
                k.put(Uw,Vw,top,stoneL());if(sag<2)k.put(Uw,Vw,top-1,stone());if(sag<1)k.put(Uw,Vw,top-2,stone());}}}
    // the fallen pier's drums lying in the water
    {const int U=cu+pu[fallen]/3,V=cv+pv[fallen]/3;for(int t=-1;t<=2;++t){const int gg=k.gr(U+t,V);if(gg>-999){k.put(U+t,V,gg+1,stone());k.put(U+t,V+1,gg+1,stoneD());}}}
    // the pump house across the basin (back, -v): stone walls, a slab roof, a door on its front
    const int hv=cv-9;
    for(int dv=-2;dv<=2;++dv)for(int du=-3;du<=3;++du){
        const int U=cu+du,V=hv+dv;const bool wall=std::abs(du)==3||std::abs(dv)==2;
        if(wall)k.col(U,V,g+1,g+5,(dv==2 && std::abs(du)<=1)?stoneL():stone(),Built,3);
        k.put(U,V,g+6,stoneD());
    }
    for(int du=-4;du<=4;++du)k.put(cu+du,hv+3,g+6,stoneD());   // the eave
    for(int h=g+1;h<=g+4;++h)b.door(cu,hv+2,h,flowD());
    k.col(cu,hv+2,g+5,g+5,stoneL());
    b.chest(cu,hv-1,2,Locked,g+1);
    k.glow(cu-2,hv+3,g+5,aqua());k.glow(cu+2,hv+3,g+5,aqua());
    // the sluice wheels on the front walk: tall, middle and short gate housings, each with its wheel
    const int hh[3]={6,4,2},su[3]={-4,0,4};
    const int perm=int(k.hs(cu,cv,0x31)%6u);
    const int order3[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
    for(int i=0;i<3;++i){
        const int slot=order3[perm][i];   // which gate stands here
        const int U=cu+su[i],V=cv+H+1;
        k.col(U,V,g+1,g+hh[slot],stone(),Built,3);k.put(U,V,g+hh[slot]+1,stoneL());
        k.col(U,V-1,g+1,g+1,stoneD());
        b.part(U,V+1,slot,9,slot,g+1);
    }
    b.read(cu-8,cv+8,45,3,g+1);
    // the hall round it: stalagmites and a dripping roof
    k.forest(0,0,b.r-3,b.r*2,10,11,.5f,.2f);
    k.roofDrips(cu,cv,12,14,5,.3f);
    k.focus(cu,cv,14);
}
// ---- Old Flowstone's Basin: a round hall rimmed with terraces, the champion's mound of banded flowstone at its back.
const wchar_t *const basinTexts[]={L"Read the warning stone",
    L"Something old and slow lives in this basin. The water climbs its back and never leaves."};
inline void flowBasin(Build &b) {
    K k(b);
    int mu=0,mv=-b.r*2/5;
    if(!k.best(mu,mv,10,3,12,12)){k.fail();return;}
    const int g=b.middle(8,mu,mv);k.flatTo(mu,mv,10,g,4);
    k.keep.push_back({mu,mv,11});
    // the mound: a dome of banded flowstone, a fall of it from the roof onto its crown
    k.mound(float(mu),float(mv-1),g,8.5f,6.5f,7.5f,[&](int u,int v,int h,Rgb &c,unsigned char &t){c=b.vary(band(h,(u+v)/3),u,v,h,4);t=Rock;return true;});
    const int crown=g+7;
    {const int top=k.rf(mu,mv-1);
     for(int h=crown;h<top;++h){const float w=2.2f+std::max(0.f,1.6f-float(h-crown)*.25f)+std::max(0.f,2.f-float(top-h)*.4f);
        const int Rr=int(std::ceil(w));
        for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du)if(float(du*du+dv*dv)<=w*w+.3f)k.put(mu+du,mv-1+dv,h,b.vary(band(h,du),mu+du,mv-1+dv,h,4),Rock);}}
    // pale seeps of light down the mound's face
    for(int q=0;q<6;++q){const int du=-5+q*2,h=g+2+int(k.hs(q,0,0x41)%4u);k.glow(mu+du,mv+4-std::abs(du)/3,h,aqua());}
    // rimstone terraces stepping down in front of it
    for(int s=-1;s<=1;++s){const int U=mu+s*7,V=mv+9-std::abs(s)*2;if(k.clearDisc(U,V,3,4))k.rimPool(U,V,3.f,g,1,true);}
    b.chest(mu,mv+7,2);
    b.guard(mu,mv+11,2);
    k.bones(mu-5,mv+12,5);k.bones(mu+6,mv+13,4);
    // great columns round the hall
    for(int q=0;q<6;++q){
        const float a=float(q)/6.f*6.2832f+.5f;const float d=float(b.r)*.66f;
        int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(!k.find(u,v,3,4,8))continue;
        k.column(u,v,2.4f+k.fr(q,0,0x45),q,true);k.keep.push_back({u,v,4});
    }
    k.forest(0,0,b.r-2,b.r/2,8,13,.3f,.2f);
    k.roofDrips(0,0,b.r,b.r+10,9,.3f);
    int ru=0,rv=b.r*2/3;if(k.find(ru,rv,1,b.r/3,6))b.read(ru,rv,45,0);
    k.focus(mu,mv+3,16);
}
// ---- The Pearl Sanctuary: white columns round a moonmilk floor, four pearls in their cups, a shrine they open.
const wchar_t *const sanctuaryTexts[]={L"Touch the cave pearl",L"Read the moonmilk tablet",
    L"The pearls sleep round the shrine. The keeper wrote that it listens for all of them, in any order."};
inline void sanctuary(Build &b) {
    K k(b);
    int cu=0,cv=-b.r/5;int rad=11;
    while(rad>=8 && !k.best(cu,cv,rad,3,11,11)){--rad;cu=0;cv=-b.r/5;}
    if(rad<8){k.fail();return;}
    const int g=b.middle(rad-2,cu,cv);k.flatTo(cu,cv,rad,g,4);
    k.keep.push_back({cu,cv,rad+2});
    // the moonmilk floor, a ring of darker calcite at its edge
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
        const float d=std::sqrt(float(du*du+dv*dv));if(d>float(rad)-.5f || !k.ok(cu+du,cv+dv))continue;
        const bool ring=d>float(rad)-1.6f || std::fabs(d-4.8f)<.5f;
        k.put(cu+du,cv+dv,g,b.vary(ring?calc():moon(),cu+du,cv+dv,g,2));
    }
    // the white columns
    const int cr=rad-2;
    for(int q=0;q<8;++q){const float a=float(q)*.7854f+.3927f;
        const int U=cu+int(std::lround(std::cos(a)*float(cr))),V=cv+int(std::lround(std::sin(a)*float(cr)));
        const int top=k.rf(U,V);
        for(int h=g+1;h<top;++h){const float w=(h<g+3||h>top-3)?1.6f:1.1f;const int Rr=2;
            for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du)if(float(du*du+dv*dv)<=w*w+.3f)k.put(U+du,V+dv,h,b.vary(moon(),U+du,V+dv,h,3),Rock);}
        k.glow(U,V,g+6,pearl());
    }
    // the four pearl cups at the quarters, a touch stone before each (the puzzle: all four, any order)
    for(int q=0;q<4;++q){
        const float a=float(q)*1.5708f+.7854f;
        const int U=cu+int(std::lround(std::cos(a)*6.f)),V=cv+int(std::lround(std::sin(a)*6.f));
        for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(du||dv)k.put(U+du,V+dv,g+1,b.vary(calc(),U+du,V+dv,g,3));
        k.put(U,V,g+1,pearl(),Glow);
        const int fu=int(std::lround(std::cos(a)*2.f)),fv=int(std::lround(std::sin(a)*2.f));
        b.part(U+fu,V+fv,q,45,0,g+1);
    }
    // the shrine: a moonmilk dome with a pearl on its crown and a calcite door
    k.blob(float(cu),float(cv),float(g+1),3.6f,3.6f,4.2f,[&](int u,int v,int h,Rgb &c,unsigned char &t){
        const float x=float(u-cu)/2.4f,y=float(v-cv)/2.4f,z=float(h-g-1)/3.f;
        if(x*x+y*y+z*z<1.f)return false;    // hollow
        if(u==cu && v>cv && h<=g+3)return false;   // the doorway
        c=b.vary(h%3==0?calc():moon(),u,v,h,2);t=Built;return true;});
    for(int h=g+1;h<=g+3;++h)for(int dv=2;dv<=4;++dv)b.door(cu,cv+dv,h,flowL());
    k.glow(cu,cv,g+6,pearl());
    b.chest(cu,cv,2,Locked,g+1);
    b.read(cu,cv+rad-1,45,1,g+1);
    k.roofDrips(cu,cv,rad,10,17,.5f);
    k.forest(0,0,b.r-3,b.r,9,19,.4f,.3f);
    k.focus(cu,cv,rad+3);
}
// ---- The Calcite Court: carved stalagmite sentinels down an aisle, a white throne on a dais, a treasury its key opens.
const wchar_t *const courtTexts[]={L"Take the calcite key",L"The key is cold, wet stone, worn smooth by a long line of hands.",
    L"Turn the treasury lock",L"Read the court's edict",
    L"Whoever sits the white throne keeps the key of the counting room."};
inline void court(Build &b) {
    K k(b);
    int cu=0,cv=-b.r/4;
    if(!k.best(cu,cv,11,3,12,12)){k.fail();return;}
    const int g=b.middle(8,cu,cv);k.flatTo(cu,cv,11,g,4);
    k.keep.push_back({cu,cv,13});
    // the dais in three steps at the back
    for(int s=0;s<3;++s){const int hu=5-s,v0=cv-8,v1=cv-2-s*2;
        for(int V=v0;V<=v1;++V)for(int U=cu-hu;U<=cu+hu;++U)k.col(U,V,g+1,g+1+s,s==2?calc():stoneL(),Built,3);}
    // the throne: seat, arms, a high back with a pearl in its crest
    const int z=g+4;
    k.box(cu-1,cv-6,cu+1,cv-5,z,z,moon());
    k.box(cu-2,cv-7,cu+2,cv-7,z,z+5,calc());
    k.col(cu,cv-7,z+6,z+6,calc());k.glow(cu,cv-6,z+5,pearl());
    k.box(cu-2,cv-6,cu-2,cv-5,z,z+1,calc());k.box(cu+2,cv-6,cu+2,cv-5,z,z+1,calc());
    b.key(cu,cv-5,0,46,0,z+1);
    // the treasury: a stone vault on the dais' right with a door; its lock beside the door
    const int tu=cu+8,tv=cv-2;
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){const bool wall=std::abs(du)==2||std::abs(dv)==2;
        if(wall)k.col(tu+du,tv+dv,g+1,g+5,stone(),Built,3);k.put(tu+du,tv+dv,g+6,stoneD());}
    for(int h=g+1;h<=g+4;++h)b.door(tu,tv+2,h,calc());
    k.col(tu,tv+2,g+5,g+5,stoneL());
    b.chest(tu,tv,2,KeyLocked,g+1);
    b.part(tu+1,tv+3,0,9,2,g+1);
    // the sentinels: carved stalagmites with pale eyes down both sides of the aisle
    for(int s=-1;s<=1;s+=2)for(int i=0;i<3;++i){
        const int U=cu+s*5,V=cv+i*4;
        k.box(U-1,V-1,U+1,V+1,g+1,g+4,moon(),Built,3);   // the body
        k.box(U-1,V-1,U+1,V+1,g+5,g+6,calc(),Built,3);   // the head
        k.put(U-1,V+1,g+6,aqua(),Glow);k.put(U+1,V+1,g+6,aqua(),Glow);   // the eyes
        k.put(U,V+1,g+5,stoneL());
        // the drip that has grown a stalagmite on its crown
        k.col(U,V,g+7,g+9+(i%2),band(g+8,i),Rock,3);
        for(int q=0;q<4;++q)k.put(U+(q==0)-(q==1),V+(q==2)-(q==3),g+7,b.vary(band(g+7,i+q),U,V,g+7+q,3),Rock);
    }
    // the chandelier: a knot of stalactites over the dais with drops of light
    for(int q=0;q<5;++q){const int du=q==0?0:(q%2?-2:2),dv=q<3?-4:-7+(q-3)*2;k.tite(cu+du,cv+dv,q==0?12:7,q==0?2.2f:1.3f,g+10,true,q);}
    b.guard(cu,cv+5,1);
    b.read(cu-3,cv+9,45,3,g+1);
    k.forest(0,0,b.r-3,b.r,10,23,.5f,.2f);
    k.roofDrips(0,0,b.r,b.r/2,29,.2f);
    k.focus(cu,cv,13);
}
// ======================================================================================== MEDIUM
// ---- The Chime Stones: four tuned stalagmites before a flowstone vault; struck from the smallest voice to the deepest.
const wchar_t *const chimeTexts[]={L"Strike the dripstone chime",L"Read the tuning marks",
    L"The drips tuned these stones. They sang right only from the smallest voice down to the deepest."};
inline void chimes(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    const int maxLen=std::min(10,k.room(0,0,b.r)-4);
    if(maxLen<6){k.fail();return;}
    // the vault: a hollow mound of banded flowstone at the back, a low doorway to the front sealed with calcite
    const int vv=-5;
    k.mound(0.f,float(vv),g,4.4f,3.4f,6.f,[&](int u,int v,int h,Rgb &c,unsigned char &t){
        const float x=float(u)/2.5f,y=float(v-vv)/1.6f,z=float(h-g-1)/3.6f;
        if(x*x+y*y+z*z<1.f)return false;
        if(u==0 && v>vv && h<=g+3)return false;
        c=b.vary(band(h,u/2),u,v,h,3);t=Rock;return true;});
    for(int h=g+1;h<=g+3;++h)for(int v=vv+1;v<=vv+4;++v)b.door(0,v,h,calc());
    k.put(0,vv,g+7,pearl(),Glow);
    b.chest(0,vv,2,Locked,g+1);
    // the chimes: heights by voice; their places along the row dealt by the site
    const int place[4]={-7,-3,3,7};
    int perm[4]={0,1,2,3};
    for(int i=3;i>0;--i){const int j=int(k.hs(i,0,0x61)%unsigned(i+1));std::swap(perm[i],perm[j]);}
    for(int i=0;i<4;++i){
        const int slot=perm[i];const int U=place[i],V=1;
        for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(std::abs(du)+std::abs(dv)<2)k.put(U+du,V+dv,g+1,b.vary(flowM(),U+du,V+dv,g,3),Rock);   // the plinth
        const int len=3+slot*(maxLen-3)/3;
        for(int h=g+2;h<=g+1+len;++h){
            k.put(U,V,h,b.vary(band(h,slot),U,V,h,3),Rock);
            if(h<g+1+len*2/3)k.put(U,V-1,h,b.vary(band(h,slot+1),U,V-1,h,3),Rock);
            if(h<g+1+len/3)k.put(U+(U<0?-1:1),V,h,b.vary(band(h,slot+2),U,V,h,3),Rock);
        }
        k.glow(U,V,g+2+len,pearl());
        b.part(U,V+2,slot,45,0,g+1);
    }
    b.read(2,7,45,1,g+1);
}
// ---- The Flowstone Curtain: a rippled drapery of banded stone hanging from the roof over a glowing pool.
inline void curtain(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    // the pool under it first (the curtain's foot hangs over the water)
    k.rimPool(0,-1,4.2f,g,2,true);
    for(int u=-7;u<=7;++u){
        const int vl=-1+int(std::lround(std::sin(float(u)*.62f)*1.6f));
        const int top=k.rf(u,vl);if(top<=-999)continue;
        // the hem: lowest in the middle, scalloped, rising toward the ends
        const int hem=g+3+int(k.hs(u,0,0x71)%3u)+(std::abs(u)>4?(std::abs(u)-4)*2:0);
        for(int h=top-1;h>=hem;--h){
            k.put(u,vl,h,b.vary(band(h,u),u,vl,h,3),Rock);
            if(h>=hem+3)k.put(u,vl-1,h,b.vary(band(h,u+3),u,vl-1,h,3),Rock);   // its back fold
        }
        // the lip of each fold is a shade paler; a seep of light on some
        k.put(u,vl,hem,b.vary(calc(),u,vl,hem,3),Rock);
        if((k.hs(u,0,0x72)%3u)==0 && hem-1>g+2)k.glow(u,vl,hem-1,aqua());
    }
    b.chest(6,3,0);
}
// ---- The Pearl Nest: stepped rimstone cups full of still water and glowing pearls.
inline void pearlNest(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u){
        const float d=std::sqrt(float(u*u+v*v))+.4f*std::sin(float(u*7+v*3));
        if(d>6.2f || !k.ok(u,v))continue;
        const int tiers=(d<=6.2f)+(d<=4.2f)+(d<=2.2f);
        const int L=g+tiers;
        k.col(u,v,k.gr(u,v)+1,L,flowL(),Rock,3);
        const bool rim=(d>5.2f)||(d>3.2f && d<=4.2f)||(d>1.2f && d<=2.2f);
        if(rim)k.put(u,v,L+1,b.vary(calc(),u,v,L,3),Rock);
        else if(d>1.f){
            if((k.hs(u,v,0x81)%4u)==0)k.put(u,v,L+1,pearl(),Glow);
            else k.put(u,v,L+1,{},Water);
        }
    }
    b.chest(0,0,1,0,g+4);
    b.guard(0,7,0);
    k.tite(0,0,6,1.5f,g+10,true);
}
// ---- The Soda Straw Gallery: a roof bristling with hollow straws, three ringing bowls, a calcite shell they crack.
const wchar_t *const strawTexts[]={L"Strike the ringing bowl",L"Read the bowl-maker's mark",
    L"I cut these bowls to catch the drips. Struck together, they ring loud enough to crack calcite."};
inline void straws(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    // the gallery: the roof brought down to a low dome over the site, so the straws hang where they can be seen
    for(int v=-b.r-4;v<=b.r+4;++v)for(int u=-b.r-4;u<=b.r+4;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>float(b.r+4) || !k.ok(u,v))continue;
        b.ceiling(u,v,g+12+int(std::lround(std::max(0.f,d-float(b.r-3))*2.5f)));
    }
    // the straws
    for(int v=-b.r-1;v<=b.r+1;++v)for(int u=-b.r-1;u<=b.r+1;++u){
        if(u*u+v*v>(b.r+1)*(b.r+1) || !b.open(u,v) || (k.hs(u,v,0x91)%6u))continue;
        const int top=k.rf(u,v),gc=k.gr(u,v);if(top-gc<10)continue;
        const int len=2+int(k.hs(u,v,0x92)%8u);
        const int tip=std::max(top-len,gc+6);
        for(int h=top-1;h>=tip;--h)k.put(u,v,h,b.vary(h==tip?moon():calc(),u,v,h,4),Rock);
        if((k.hs(u,v,0x93)%5u)==0)k.glow(u,v,tip-1,pearl());
    }
    // the shell: a squat calcite house, its door to the front
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){
        const bool wall=std::abs(du)==2||std::abs(dv)==2,corner=std::abs(du)==2 && std::abs(dv)==2;
        if(wall && !corner)k.col(du,dv,g+1,g+3,calc(),Rock,4);
        if(corner)k.col(du,dv,g+1,g+2,flowL(),Rock,4);
        if(!corner)k.put(du,dv,g+4,b.vary(moon(),du,dv,g,3),Rock);
    }
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)k.put(du,dv,g+5,b.vary(moon(),du,dv,g+5,3),Rock);
    for(int h=g+1;h<=g+3;++h)b.door(0,2,h,flowL());
    b.chest(0,0,2,Locked,g+1);
    // the bowls on their stubs, round the front
    const int bu[3]={-5,0,5},bv[3]={1,5,1};
    for(int i=0;i<3;++i){k.put(bu[i],bv[i]-1,g+1,flowM(),Rock);k.put(bu[i],bv[i]-1,g+2,flowL(),Rock);b.part(bu[i],bv[i],i,57,0,g+1);}
    b.read(-3,6,45,1,g+1);
}
// ---- The Rockling Hoard: a crown of stalagmites round a heap of stone and calcite, something heavy guarding it.
inline void hoard(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    for(int q=0;q<8;++q){if(q==2)continue;   // a gap: the way in
        const float a=float(q)*.7854f+1.5708f;
        const int U=int(std::lround(std::cos(a)*5.2f)),V=int(std::lround(std::sin(a)*5.2f));
        k.mite(U,V,5+int(k.hs(q,0,0xa1)%5u),1.4f,q);
    }
    k.blob(0.f,-1.f,float(g),3.6f,3.f,2.4f,[&](int u,int v,int h,Rgb &c,unsigned char &t){
        const unsigned r=k.hs(u,v,h);c=(r%7u)==0?calc():(r%11u)==0?b.accent():b.vary(b.second(),u,v,h,6);t=Rock;return true;});
    k.glow(-2,-1,g+2,aqua());k.glow(2,-2,g+1,aqua());
    b.chest(0,-1,1,0,g+3);
    b.chest(3,1,0);
    b.guard(0,3,1);
    k.bones(-3,3,4);
}
// ---- The Drowned Survey Camp: a tent, a cold fire ring and a sounding pole left by the cistern water.
const wchar_t *const campTexts[]={
    L"Read the damp journal",L"Day nine. The water came up a hand's width overnight. Maren swears it rises when the drips get loud.",
    L"Read the depth slate",L"The marks climb the slate in a hurried hand. The last one is scratched right at the top.",
    L"Read the scratched note",L"We left the gear. The water was at the fire ring by morning, and something pale was swimming in it."};
inline void camp(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    // the tent: an A of canvas on two poles, its ridge along u
    const int tu0=-6,tu1=-2,tv=-3;
    for(int u=tu0;u<=tu1;++u){
        k.col(u,tv-2,g+1,g+2,canvas(),Built,4);k.col(u,tv+2,g+1,g+1,canvas(),Built,4);   // the open front is lower
        k.put(u,tv-1,g+3,b.vary(canvas(),u,tv-1,g,4));k.put(u,tv+1,g+2,b.vary(canvas(),u,tv+1,g,4));k.put(u,tv+1,g+3,b.vary(canvas(),u,tv+1,g,4));
        k.put(u,tv,g+4,wood());
    }
    k.col(tu0-1,tv,g+1,g+4,woodD(),Wood,2);k.col(tu1+1,tv,g+1,g+4,woodD(),Wood,2);
    b.read(-4,tv,45,0,g+1);
    // the cold fire ring
    for(int q=0;q<8;++q){const float a=float(q)*.7854f;const int U=2+int(std::lround(std::cos(a)*1.6f)),V=-1+int(std::lround(std::sin(a)*1.6f));k.put(U,V,g+1,b.vary(b.dark(),U,V,g,6));}
    k.inlay(2,-1,rgb(40,40,42));k.put(2,-1,g+1,woodD(),Wood);
    b.read(4,1,45,4,g+1);
    // crates, a coil of rope, the supply chest
    k.box(4,-5,5,-4,g+1,g+2,wood(),Wood,6);k.box(6,-5,6,-5,g+1,g+1,woodD(),Wood,4);
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;k.put(-1+int(std::lround(std::cos(a))),2+int(std::lround(std::sin(a))),g+1,rgb(150,126,90));}
    b.chest(6,-3,0);
    // the sounding pole in the water before it, the slate on the shore
    int pv=-999;
    for(int v=b.r-2;v<=b.r+8;++v)if(b.wet(0,v)){pv=v;break;}
    if(pv>-999){const int gp=k.gr(0,pv),top=std::min(g+5,k.rf(0,pv)-2);
        for(int h=gp+1;h<=top;++h)b.put(0,pv,h,(h%2)?rgb(170,70,60):wood(),Wood);
        b.scenery(1,pv-1,45);}
    else {k.col(1,4,g+1,g+5,wood(),Wood,2);b.scenery(0,4,45,g+1);}
}
// ---- The Weeping Warden: a robed statue slowly vanishing under flowstone, a drip forever landing on its brow.
const wchar_t *const wardenTexts[]={L"Read the worn plaque",
    L"Keep the water clear."};
inline void warden(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,4);
    // the plinth in two steps
    k.box(-3,-3,3,3,g+1,g+1,stoneD(),Built,3);
    k.box(-2,-2,2,2,g+2,g+2,stone(),Built,3);
    const int p=g+3;
    // stone where it was carved; banded flowstone where the drip has run over it (the crown, the back, the left side)
    auto S=[&](int u,int v,int h){
        const bool flow=h>=p+9 || (v<=-1 && h>=p+4) || (u<=-2 && h>=p+2) || (u==-1 && v<=0 && h>=p+6);
        k.put(u,v,h,flow?b.vary(band(h,u+v),u,v,h,3):b.vary(stone(),u,v,h,3),flow?Rock:Built);
    };
    for(int h=p;h<=p+1;++h)for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(std::abs(u)+std::abs(v)<4)S(u,v,h);   // the hem
    for(int h=p+2;h<=p+4;++h)for(int v=-1;v<=1;++v)for(int u=-2;u<=2;++u)S(u,v,h);                               // the robe
    for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u)S(u,v,p+5);                                                          // the chest
    for(int v=-1;v<=1;++v)for(int u=-2;u<=2;++u)S(u,v,p+6);                                                          // the shoulders
    for(int h=p+7;h<=p+9;++h)for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u)S(u,v,h);                                // the head
    for(int v=-1;v<=0;++v)for(int u=-1;u<=1;++u)S(u,v,p+10);                                                         // the hood
    k.put(-1,1,p+8,b.dark());k.put(1,1,p+8,b.dark());                                                               // the eyes
    // the sleeves and the hands, holding a pearl to the front
    k.put(-1,2,p+5,stone());k.put(1,2,p+5,stone());k.put(0,2,p+5,stoneL());k.put(0,2,p+4,stoneL());
    k.put(0,3,p+5,pearl(),Glow);
    // the drip: a stalactite over the head, a bead at its tip; the cup at the foot catching what runs down
    const int top=k.rf(0,0);
    if(top-(p+13)>=2)k.tite(0,0,top-(p+13),1.6f,p+13,true);
    k.rimPool(0,5,1.8f,g,1,true);
    b.read(3,5,45,0,g+1);
}
// ======================================================================================== SMALL
// ---- The Drip Shrine: a niche where one drip falls into a bowl of pearl beads.
inline void shrine(Build &b) {
    K k(b,0);k.lim=0;   // the niche is dug out of the wall's rock
    const int g=b.middle(3);b.flatten(3,g,3);
    if(b.wall<-(b.r+2)){k.fail();return;}
    const int w=b.wall;
    for(int v=w+1;v>=w-3;--v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+7);
    // the altar ledge, the bowl, the straw over it with its bead of light
    for(int u=-2;u<=2;++u)k.put(u,w-3,g+1,stoneL());
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(du||dv)k.put(du,w-1+dv,g+1,calc());
    k.put(0,w-1,g+1,pearl(),Glow);
    for(int h=g+6;h>=g+4;--h)k.put(0,w-1,h,calc(),Rock);
    k.glow(0,w-1,g+3,pearl());
    // a carved frame round the niche mouth
    for(int h=g+1;h<=g+6;++h){k.put(-3,w+1,h,b.vary(flowM(),-3,w+1,h,3));k.put(3,w+1,h,b.vary(flowM(),3,w+1,h,3));}
    for(int u=-3;u<=3;++u)k.put(u,w+1,g+7,flowL());
    b.scenery(0,w+2,45,g+1);
}
// ---- The Caver's Last Rope: a snapped rope down from the dark, and who was on it.
const wchar_t *const ropeTexts[]={L"Read the caver's note",
    L"The rope was old but it was all I had. Tell the cistern keepers the lower hall is dry."};
inline void rope(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,3);
    const int top=k.rf(0,-1);
    for(int h=top-1;h>=g+7;--h)k.put(0,-1,h,b.vary(rgb(150,126,90),0,-1,h,5),Wood);
    k.put(1,-1,g+7,rgb(150,126,90),Wood);   // the frayed end
    // the coil it fell in, a broken lamp
    for(int q=0;q<8;++q){const float a=float(q)*.7854f;k.put(int(std::lround(std::cos(a)*1.4f))-1,int(std::lround(std::sin(a)*1.4f)),g+1,rgb(150,126,90),Wood);}
    k.put(2,1,g+1,rgb(70,70,74));k.put(2,1,g+2,deepGlow(),Glow);
    b.read(1,-2,44,0);
    b.chest(-2,-3,0);
}
// ---- The Kissing Columns: a stalactite and a stalagmite a hair apart, a bead of water hanging between them.
inline void kissing(Build &b) {
    K k(b,0);
    const int g=b.middle(3);b.flatten(3,g,3);
    const int top=k.rf(0,0);const int mid=(g+top)/2;
    k.mite(0,0,mid-2-g,2.4f,2);
    k.tite(0,0,top-mid,2.4f,mid,true,5);
    k.rimPool(0,0,3.6f,g,1);
    // rebuild the stalagmite's foot over its pool (it stands in the water)
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)k.col(du,dv,k.gr(du,dv)+1,g+1,band(g,du),Rock,3);
}
// ---- The Strata Mural: a giant of running stone, painted in mineral colours straight onto the rock face.
inline void mural(Build &b) {
    K k(b,0);k.lim=0;   // the paint goes onto the wall's own rock (cells nobody walks)
    const int g=b.middle(b.r);b.flatten(b.r,g,3);
    // rows top to bottom, 13 wide: . panel, G giant, W water, P people, F field, D its eyes, # frame
    static const char *rows[11]={
        "#############",
        "#....GGG....#",
        "#...GDGDG...#",
        "#..GGGGGGG..#",
        "#WGG.GGG.GGW#",
        "#W...GGG...W#",
        "#W..GG.GG..W#",
        "#WP.G...G.PW#",
        "#FFFFFFFFFFF#",
        "#FFFFFFFFFFF#",
        "#############"};
    int painted=0;
    for(int u=-6;u<=6;++u){
        int wv=-999;for(int v=0;v>=-(b.r+6);--v)if(!b.open(u,v)){wv=v;break;}
        if(wv==-999 || !b.open(u,wv+1))continue;
        const int fg=k.gr(u,wv+1),fr=k.rf(u,wv+1);
        for(int row=0;row<11;++row){
            const int h=g+11-row;if(h<=fg || h>=fr)continue;
            Rgb c;
            switch(rows[row][u+6]){case 'G':c=flowM();break;case 'D':c=b.dark();break;case 'W':c=aqua();break;case 'P':c=rgb(178,96,72);break;
                case 'F':c=rgb(108,130,86);break;case '#':c=stoneD();break;default:c=stoneL();}
            k.put(u,wv,h,b.vary(c,u,wv,h,2));++painted;
        }
    }
    if(painted<40){k.fail();return;}
    const int w=b.wall;
    k.glow(-3,w+1,k.gr(-3,w+1)+1,deepGlow());k.glow(3,w+1,k.gr(3,w+1)+1,deepGlow());
    b.scenery(0,b.open(0,w+2)?w+2:w+1,45);
}
// A room dug into the rock behind a wall site: its middle `back` behind the first rock, radius `rad`, a corridor three
// wide from the floor in front. false (nothing dug): the rock there is not solid.
inline bool roomBehind(Build &b,int back,int rad,int g,int roofMid,int roofCorridor) {
    const int w=b.wall,rc=w-back;
    for(int v=rc-rad-1;v<=w-1;++v)for(int u=-rad-1;u<=rad+1;++u){
        if(!b.has(u,v) || b.open(u,v))return false;
    }
    for(int v=w;v>=w-1;--v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+roofCorridor);
    for(int v=w-1;v>=rc-rad;--v)for(int u=-rad;u<=rad;++u){const int dd=u*u+(v-rc)*(v-rc);if(dd<=rad*rad+1)b.dig(u,v,g,g+roofMid-dd/3);}
    return true;
}
// ---- The Walled-Up Grotto: a pocket of pearls behind a crumbling seam (a bomb opens it).
inline void grotto(Build &b) {
    K k(b,0);k.lim=0;
    const int g=b.middle(b.r);b.flatten(b.r,g,3);
    if(b.wall<-(b.r+4) || !roomBehind(b,4,3,g,6,5)){k.fail();return;}
    const int w=b.wall,rc=w-4;
    for(int u=-1;u<=1;++u)b.seam(u,w);
    for(int q=0;q<7;++q){const int u=int(k.hs(q,0,0xc1)%5u)-2,v=rc+int(k.hs(q,0,0xc2)%5u)-2;if(u||v!=rc)k.put(u,v,g+1,pearl(),Glow);}
    for(int h=g+1;h<=g+3;++h){k.put(-3,rc,h,b.vary(calc(),-3,rc,h,3),Rock);if(h<g+3)k.put(3,rc-1,h,b.vary(calc(),3,rc-1,h,3),Rock);}
    k.tite(0,rc-2,3,1.f,g+3,false);
    b.chest(0,rc,2);
}
// ---- The Dry Ledge: a raised shelf of old flowstone, a bedroll and a cairn, out of the drips.
inline void ledge(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,3);
    for(int v=-3;v<=2;++v)for(int u=-4;u<=4;++u){const float d=std::sqrt(float(u*u)*.6f+float(v*v));if(d>3.4f)continue;k.colGround(u,v,g+1,band(g+1,u),Rock,3);}
    for(int u=-2;u<=1;++u)k.put(u,-1,g+2,canvas());
    k.put(-3,-1,g+2,rgb(120,90,72));   // a rolled pillow
    b.scenery(0,-1,69,g+2);
    // the cairn, a stone lamp with a pale stone in it
    k.col(3,-2,g+2,g+3,b.accent(),Built,6);k.put(3,-2,g+4,calc());
    k.put(-3,1,g+2,stoneD());k.glow(-3,1,g+3,aqua());
}
// ---- The Echoing Well: a domed chamber in the rock round a well that answers.
inline void well(Build &b) {
    K k(b,0);k.lim=0;
    const int g=b.middle(b.r);b.flatten(b.r,g,3);
    if(b.wall<-(b.r+4) || !roomBehind(b,5,4,g,12,6)){k.fail();return;}
    const int w=b.wall,rc=w-5;
    for(int v=rc-1;v<=rc+1;++v)for(int u=-1;u<=1;++u)b.pool(u,v,g,6);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u){if(std::abs(u)<2 && std::abs(v)<2)continue;if(u*u+v*v>5)continue;k.put(u,rc+v,g+1,b.vary(stone(),u,rc+v,g,4));}
    for(int u=-1;u<=1;u+=2)for(int v=-1;v<=1;v+=2)k.put(u,rc+v,k.gr(u,rc+v),aqua(),Glow);
    // pale bands round the dome's foot, a drip over the well
    for(int u=-4;u<=4;++u)for(int v=rc-4;v<=rc+4;++v){const int dd=u*u+(v-rc)*(v-rc);if(dd<10 || dd>17 || !b.open(u,v))continue;
        if((k.hs(u,v,0xd2)%3u)==0)k.put(u,v,g+1,b.vary(flowL(),u,v,g,3),Rock);}
    k.tite(0,rc,4,1.2f,g+6,true);
    b.scenery(2,w+1,45);
}
// ---- The Rimstone Steps: a little stair of water dams spilling one into the next.
inline void steps(Build &b) {
    K k(b,0);
    const int g=b.middle(b.r);b.flatten(b.r,g,3);
    // four dams stepping down to the front, each lip bowing outward, each step wider and lower than the one above
    bool taken[13][13]={};
    for(int s=0;s<4;++s){
        const int L=g+4-s,vc=-4+s*2;const float hw=2.2f+float(s)*.7f;
        for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u){
            if(taken[v+6][u+6] || std::fabs(float(u))>hw+.3f || v<vc-2)continue;
            const int front=vc+1+int(std::lround(1.3f*std::cos(float(u)/hw*1.4f)));
            if(v>front || !k.ok(u,v))continue;
            taken[v+6][u+6]=true;
            k.colGround(u,v,L,flowL(),Rock,3);
            const bool rim=v==front || std::fabs(float(u))>hw-.7f || (s==0 && v==vc-2);
            if(rim)k.put(u,v,L+1,b.vary(calc(),u,v,L,3),Rock);
            else if(s==3 && (k.hs(u,v,0xe1)%3u)==0)k.put(u,v,L+1,pearl(),Glow);
            else k.put(u,v,L+1,{},Water);
        }
    }
    k.tite(0,-5,5,1.3f,g+10,true);
}
}   // namespace dripstone
constexpr Def dripstoneSet[]={
    // ---- large
    {"dripstone.forest",L"The Stalagmite Forest","A hall where stalagmites stand as thick as trees and the oldest have grown into the roof.",
     Large,FitRegion,34,14,6,0,&dripstone::forestHall,{},nullptr},
    {"dripstone.cistern",L"The Drowned Cistern","Someone once kept the cave's water in a stone basin under arches; the sluices still turn.",
     Large,FitRegion,34,14,7,0,&dripstone::cistern,
     {PuzzleOrder,3,"021",0,L"The gates grind and the water settles back.",L"The water drops in the basin and the pump house door slides open."},
     dripstone::cisternTexts},
    {"dripstone.basin",L"Old Flowstone's Basin","Old Flowstone sleeps in a round basin under a fall of banded stone.",
     Large,FitRegion,34,16,6,0,&dripstone::flowBasin,{},dripstone::basinTexts},
    {"dripstone.sanctuary",L"The Pearl Sanctuary","White columns ring a moonmilk floor where cave pearls guard a little shrine.",
     Large,FitRegion,34,14,6,0,&dripstone::sanctuary,
     {PuzzleAll,4,nullptr,0,L"The pearl glows a moment, waiting for the others.",L"Every pearl is shining now, and the shrine door cracks open."},
     dripstone::sanctuaryTexts},
    {"dripstone.court",L"The Calcite Court","A white throne sits at the end of an aisle of carved stalagmites, its counting room still locked.",
     Large,FitRegion,34,14,6,0,&dripstone::court,{PuzzleNone,0,nullptr,0,nullptr,nullptr,0},dripstone::courtTexts},
    // ---- medium
    {"dripstone.chimes",L"The Chime Stones","Tuned stalagmites stand before a sealed flowstone vault, each with its own voice.",
     Medium,FitFloor,8,11,8,0,&dripstone::chimes,
     {PuzzleOrder,4,"0123",0,L"The chimes clash and fall silent.",L"The deepest chime hums on, and the stone across the vault slides away."},
     dripstone::chimeTexts},
    {"dripstone.curtain",L"The Flowstone Curtain","A rippled curtain of banded stone hangs from the roof over a softly glowing pool.",
     Medium,FitFloor,8,11,9,0,&dripstone::curtain,{},nullptr},
    {"dripstone.pearlnest",L"The Pearl Nest","Rimstone cups climb in rings, each holding still water and a few glowing pearls.",
     Medium,FitFloor,7,10,8,0,&dripstone::pearlNest,{},nullptr},
    {"dripstone.straws",L"The Soda Straw Gallery","Hollow straws of calcite hang over ringing bowls and a sealed calcite shell.",
     Medium,FitFloor,8,12,7,0,&dripstone::straws,
     {PuzzleTimed,3,nullptr,8,L"The first ring fades before the others join it.",L"The rings meet, and the calcite shell cracks open."},
     dripstone::strawTexts},
    {"dripstone.hoard",L"The Rockling Hoard","A crown of stalagmites rings a heap of stone and calcite that something heavy watches.",
     Medium,FitFloor,7,10,7,0,&dripstone::hoard,{},nullptr},
    {"dripstone.camp",L"The Drowned Survey Camp","Surveyors left their tent and sounding pole when the cistern water rose.",
     Medium,FitWater,7,9,7,0,&dripstone::camp,{},dripstone::campTexts},
    {"dripstone.warden",L"The Weeping Warden","A robed statue is slowly vanishing under the flowstone that drips onto its brow.",
     Medium,FitFloor,6,16,7,0,&dripstone::warden,{},dripstone::wardenTexts},
    // ---- small
    {"dripstone.shrine",L"The Drip Shrine","A single drip has been falling into a shrine bowl of pearl beads for longer than anyone remembers.",
     Small,FitWall,4,7,9,0,&dripstone::shrine,{},nullptr},
    {"dripstone.rope",L"The Caver's Last Rope","A snapped rope hangs out of the dark over the one who was climbing it.",
     Small,FitFloor,4,12,8,0,&dripstone::rope,{},dripstone::ropeTexts},
    {"dripstone.kissing",L"The Kissing Columns","A stalactite and a stalagmite have nearly met, a bead of water hanging in the gap.",
     Small,FitFloor,4,12,8,0,&dripstone::kissing,{},nullptr},
    {"dripstone.mural",L"The Strata Mural","A mineral-painted panel shows small people kneeling to a giant of running stone.",
     Small,FitWall,4,6,7,0,&dripstone::mural,{},nullptr},
    {"dripstone.grotto",L"The Walled-Up Grotto","A pocket of cave pearls was sealed behind a crumbling seam of stone.",
     Small,FitWall,3,5,6,0,&dripstone::grotto,{},nullptr},
    {"dripstone.ledge",L"The Dry Ledge","A raised shelf of old flowstone keeps a traveler's bedroll out of the drips.",
     Small,FitWater,5,8,8,0,&dripstone::ledge,{},nullptr},
    {"dripstone.well",L"The Echoing Well","A domed chamber in the rock holds a well that answers back.",
     Small,FitWall,3,5,7,0,&dripstone::well,{},nullptr},
    {"dripstone.steps",L"The Rimstone Steps","A little stair of rimstone dams spills water from one step into the next.",
     Small,FitFloor,5,10,8,0,&dripstone::steps,{},nullptr},
};
inline Set setDripstone(){return {dripstoneSet,int(sizeof(dripstoneSet)/sizeof(*dripstoneSet))};}
