// 2.2.224 points of interest, CONTENT A: the shared kit for the nine sets in PoiA_*.inl (notes2222x\poi-a.md).
// Included by PoiContentA.inl inside caverns::landscape::poi. A thin layer over poi::Build that
//   - keeps every voxel and ground change off the floor's ways (the main and side ways and the walking lanes, plus a
//     margin), so a site that takes a whole territory region never blocks the way through it;
//   - never draws a voxel into or over the roof of an open cell;
//   - finds level, clear spots inside a region for the pieces of a large site (find), so authored set pieces adapt to
//     the region's own ground instead of being cut by it;
//   - draws the little furniture the sets share (bones, candles, lamps, crates, plinths, rimmed pools).
// Pure function of the site (Build::hash/frac); no rand().
namespace content_a {
struct K {
    Build &b;
    int R=0,S=0;
    std::vector<unsigned char> way;   // 1: within the margin of a way or lane (no building there)
    mutable std::vector<unsigned char> dug;   // 1: a cell this site dug out of the rock (its own: building there is free)
    explicit K(Build &bb,int margin=2):b(bb) {
        R=b.r+24;S=2*R+1;
        way.assign(std::size_t(S*S),0);dug.assign(std::size_t(S*S),0);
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
    bool inFrame(int u,int v)const{return u>=-R && v>=-R && u<=R && v<=R;}
    bool nearWay(int u,int v)const{return inFrame(u,v) && way[idx(u,v)];}
    // A cell a piece may stand on: open, dry, off the ways.
    bool ok(int u,int v)const{return b.open(u,v) && !b.wet(u,v) && !nearWay(u,v);}
    int gr(int u,int v)const{return b.ground(u,v);}
    int rf(int u,int v)const{return b.roof(u,v);}
    int middle(int rad,int u0=0,int v0=0)const{return b.middle(rad,u0,v0);}
    void dig(int u,int v,int g,int top)const{if(!b.open(u,v) && inFrame(u,v))dug[idx(u,v)]=1;b.dig(u,v,g,top);}
    float fr(int a,int c=0,int d=0)const{return b.frac(a,c,d);}
    unsigned hs(int a,int c=0,int d=0)const{return b.hash(a,c,d);}
    // ---- voxels ----
    void put(int u,int v,int h,Rgb c,unsigned char t=Built)const {
        if(!b.has(u,v))return;
        if(nearWay(u,v) && (t==Air || h>b.ground(u,v)))return;   // on a way only an inlay in its floor
        if(b.open(u,v) && (h>=b.roof(u,v) || (u*u+v*v>(b.r+1)*(b.r+1) && !(inFrame(u,v) && dug[idx(u,v)]))))return;   // open floor outside the site stays as it was
        b.put(u,v,h,c,t);
    }
    void glow(int u,int v,int h,Rgb c)const{put(u,v,h,c,Glow);}
    void col(int u,int v,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const{for(int h=h0;h<=h1;++h)put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);}
    // from the cell's own ground: dz0..dz1 above it (dz 1 = the first block standing on the ground)
    void colUp(int u,int v,int dz0,int dz1,Rgb c,unsigned char t=Built,int sp=3)const{const int g=gr(u,v);if(g>-999)col(u,v,g+dz0,g+dz1,c,t,sp);}
    void inlay(int u,int v,Rgb c,unsigned char t=Built)const{const int g=gr(u,v);if(g>-999)put(u,v,g,c,t);}
    void pil(int u0,int v0,int h0,int h1,float rad,Rgb c,unsigned char t=Built,int sp=4)const {
        const int Rr=int(std::ceil(rad));
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u)if(float(u*u+v*v)<=rad*rad+.3f)col(u0+u,v0+v,h0,h1,c,t,sp);
    }
    // a pillar standing on each cell's own ground up to an absolute top (so it meets uneven ground)
    void pilGround(int u0,int v0,int h1,float rad,Rgb c,unsigned char t=Built,int sp=4)const {
        const int Rr=int(std::ceil(rad));
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u)if(float(u*u+v*v)<=rad*rad+.3f){const int g=gr(u0+u,v0+v);if(g>-999)col(u0+u,v0+v,g+1,h1,c,t,sp);}
    }
    // a column from the ground to the roof (a pillar that carries the vault), tapering a little in the middle
    void toRoof(int u0,int v0,float rad,Rgb c,Rgb c2,unsigned char t=Rock)const {
        const int Rr=int(std::ceil(rad))+1;
        const int g=gr(u0,v0),top=rf(u0,v0);if(g<=-999)return;
        for(int h=g+1;h<top;++h){
            const float k=float(h-g)/float(std::max(1,top-g));
            const float w=rad*(.72f+.28f*std::fabs(2.f*k-1.f))+(k<.12f||k>.88f?.8f:0.f);
            for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u)if(float(u*u+v*v)<=w*w+.3f)
                put(u0+u,v0+v,h,b.vary(((h+u+v)&3)?c:c2,u0+u,v0+v,h,4),t);
        }
    }
    void disc(int u0,int v0,float rad,int h,Rgb c,unsigned char t=Built,int sp=3)const {
        const int Rr=int(std::ceil(rad));
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u)if(float(u*u+v*v)<=rad*rad+.3f)put(u0+u,v0+v,h,sp?b.vary(c,u0+u,v0+v,h,sp):c,t);
    }
    void ring(int u0,int v0,float r0,float r1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const {
        const int Rr=int(std::ceil(r1));
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u){const float d=std::sqrt(float(u*u+v*v));if(d<r0-.01f||d>r1+.3f)continue;col(u0+u,v0+v,h0,h1,c,t,sp);}
    }
    void box(int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const {
        for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u)col(u,v,h0,h1,c,t,sp);
    }
    // only the walls of a box (a room's walls)
    void walls(int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3)const {
        for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u)
            if(u==u0||u==u1||v==v0||v==v1)col(u,v,h0,h1,c,t,sp);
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
    void blobC(float u0,float v0,float h0,float a,float bb,float c,Rgb col,unsigned char t=Built,int sp=4)const {
        blob(u0,v0,h0,a,bb,c,[&](int u,int v,int h,Rgb &o,unsigned char &ty){o=sp?b.vary(col,u,v,h,sp):col;ty=t;return true;});
    }
    // a line of voxels from (u0,v0,h0) to (u1,v1,h1), `rad` thick
    void line(float u0,float v0,float h0,float u1,float v1,float h1,float rad,Rgb c,unsigned char t=Built)const {
        const float len=std::max({std::fabs(u1-u0),std::fabs(v1-v0),std::fabs(h1-h0),1.f});
        const int n=int(len*2.f)+1;const int Rr=int(std::ceil(rad));
        int pU=0,pV=0,pH=0;
        for(int i=0;i<=n;++i){const float k=float(i)/float(n);
            const float U=u0+(u1-u0)*k,V=v0+(v1-v0)*k,H=h0+(h1-h0)*k;
            // Patch 751: a line one voxel thick steps along one axis at a time, so its blocks meet by their faces.
            const int cU=int(std::lround(U)),cV=int(std::lround(V)),cH=int(std::lround(H));
            if(i && rad*rad+.3f<1.f)for(int a=pU,d=pV,e=pH;std::abs(cU-a)+std::abs(cV-d)+std::abs(cH-e)>1;) {
                if(a!=cU)a+=cU>a?1:-1;else if(d!=cV)d+=cV>d?1:-1;else e+=cH>e?1:-1;
                put(a,d,e,b.vary(c,0,0,0,3),t);
            }
            pU=cU;pV=cV;pH=cH;
            for(int dh=-Rr;dh<=Rr;++dh)for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du){
                if(float(du*du+dv*dv+dh*dh)>rad*rad+.3f)continue;
                put(int(std::lround(U))+du,int(std::lround(V))+dv,int(std::lround(H))+dh,b.vary(c,du,dv,dh,3),t);}}
    }
    // stalactite hanging from the roof over (u,v), `len` long
    void drip(int u,int v,int len,Rgb c,unsigned char t=Rock,float rad=1.f)const {
        const int top=rf(u,v);if(top<=-999)return;const int g=gr(u,v);
        for(int k=1;k<=len;++k){const int h=top-k;if(h<=g+3)break;
            const float w=rad*(1.f-float(k-1)/float(len+1));
            const int Rr=int(std::ceil(w));
            for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du)if(float(du*du+dv*dv)<=w*w+.2f)put(u+du,v+dv,h,b.vary(c,u+du,v+dv,h,3),t);}
    }
    // a stalagmite / cone from the ground
    void cone(int u,int v,int len,float rad,Rgb c,unsigned char t=Rock)const {
        const int g=gr(u,v);if(g<=-999)return;
        for(int k=1;k<=len;++k){const float w=rad*(1.f-float(k-1)/float(len));
            const int Rr=int(std::ceil(w));
            for(int dv=-Rr;dv<=Rr;++dv)for(int du=-Rr;du<=Rr;++du)if(float(du*du+dv*dv)<=w*w+.2f)put(u+du,v+dv,g+k,b.vary(c,u+du,v+dv,g+k,3),t);}
    }
    // ---- ground ----
    // Level a disc (flatten, eased), skipped where it would touch a way; returns the level.
    int flat(int u0,int v0,int rad,int blend=4)const {
        const int h=b.middle(rad,u0,v0);
        // only where the ground is already nearly level (a flatten on a slope leaves a step at its rim)
        int lo=999,hi=-999;
        for(int v=-rad-blend;v<=rad+blend;++v)for(int u=-rad-blend;u<=rad+blend;++u){
            if(u*u+v*v>(rad+blend)*(rad+blend))continue;
            if(nearWay(u0+u,v0+v))return h;
            if(b.open(u0+u,v0+v) && !b.wet(u0+u,v0+v)){const int g=gr(u0+u,v0+v);lo=std::min(lo,g);hi=std::max(hi,g);}
        }
        if(hi-lo>blend)return h;
        b.flatten(rad,h,blend,u0,v0);return h;
    }
    // a round pool of the floor's water, its surface at `surface`, `depth` deep; the rim of `rimH` voxels above the
    // surface in `rim` (0: none). Only dry open cells off the ways.
    void pool(int u0,int v0,float rad,int surface,int depth,Rgb rim,int rimH=1)const {
        const int Rr=int(std::ceil(rad))+1;
        for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u){
            const float d=std::sqrt(float(u*u+v*v));
            if(!b.open(u0+u,v0+v) || nearWay(u0+u,v0+v))continue;
            if(d<=rad-.5f)b.pool(u0+u,v0+v,surface,depth);
            else if(d<=rad+.7f && rimH>0){b.level(u0+u,v0+v,surface-1);col(u0+u,v0+v,surface,surface+rimH-1,rim,Built,3);}
        }
    }
    // the spot (u,v) nearest a wished place whose disc of `rad` (+`pad`) is open, dry, off the ways and within `tol`
    // of level; searched outward in a spiral. false: none within `reach`.
    bool wetOk=false;   // find/clearDisc: water counts as usable ground (the lake and pool floors)
    bool find(int &u,int &v,int rad,int reach,int tol=4,int pad=1)const {
        const int U0=u,V0=v;
        for(int d=0;d<=reach;d+=2) {
            const int n=d==0?1:std::max(8,d*3);
            for(int k=0;k<n;++k){
                const float a=float(k)/float(n)*6.2832f+float(hs(U0,V0,d)%100u)*.01f;
                const int cu=U0+int(std::lround(std::cos(a)*float(d))),cv=V0+int(std::lround(std::sin(a)*float(d)));
                if(clearDisc(cu,cv,rad+pad,tol)){u=cu;v=cv;return true;}
            }
        }
        return false;
    }
    // find, loosening: a rougher patch, then a smaller one
    bool findLoose(int &u,int &v,int &rad,int reach,int tol=4)const {
        const int U=u,V=v,R0=rad;
        for(int shrink=0;shrink<4;++shrink)for(int t:{tol,tol+4,tol+9}){
            u=U;v=V;rad=std::max(3,R0-shrink*R0/5);
            if(find(u,v,rad,reach,t,1))return true;
        }
        // a floor of pools: water is ground too
        K &me=const_cast<K&>(*this);me.wetOk=true;
        for(int shrink=0;shrink<4;++shrink)for(int t:{tol+4,tol+9}){
            u=U;v=V;rad=std::max(3,R0-shrink*R0/5);
            if(find(u,v,rad,reach,t,1)){me.wetOk=false;return true;}
        }
        // anything open off the ways at all, small
        for(int t:{14,24,40}){u=U;v=V;rad=4;if(find(u,v,rad,reach+6,t,0)){me.wetOk=false;return true;}}
        me.wetOk=false;
        u=U;v=V;rad=R0;return false;
    }
    // A frame against the region's rock: (a, c) with +c toward the wall, +a along it; origin `inward` blocks in front of
    // the rock face. U/V map back to the site's (u, v).
    struct Fr {int ou=0,ov=0,au=1,av=0,cu=0,cv=-1,face=0;
        int U(int a,int c)const{return ou+a*au+c*cu;} int V(int a,int c)const{return ov+a*av+c*cv;}};
    // how many columns along the wall frame's a axis, from a = 0 in direction `dir`, stay buildable at depth c
    int spanClear(const Fr &f,int c,int dir,int most)const{int n=0;for(int a=dir;std::abs(a)<=most;a+=dir){const int U=f.U(a,c),V=f.V(a,c);if(!ok(U,V) || U*U+V*V>(b.r+1)*(b.r+1))break;++n;}return n;}
    bool wallSpot(Fr &f,int rad,int inward,int tol=8)const {
        const int dirs[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
        const int start=int(hs(0x3a11)%4u);
        for(int pass=0;pass<2;++pass)
        for(int k=0;k<4;++k)for(int off:{0,-b.r/3,b.r/3,-b.r/2,b.r/2}){
            const int du=dirs[(k+start)&3][0],dv=dirs[(k+start)&3][1];
            const int pu=-dv,pv=du;   // along the wall
            int hit=-1;
            for(int d=4;d<=b.r+14;++d){const int U=pu*off+du*d,V=pv*off+dv*d;if(!b.has(U,V))break;if(!b.open(U,V)){hit=d;break;}}
            if(hit<0 || hit<inward+rad/2 || hit>b.r-1)continue;   // the face inside the site (the proof keeps what lies outside)
            const int ou=pu*off+du*(hit-inward),ov=pv*off+dv*(hit-inward);
            if(!clearDisc(ou,ov,pass?std::max(3,rad*2/3):rad,pass?tol+6:tol))continue;
            f.ou=ou;f.ov=ov;f.cu=du;f.cv=dv;f.au=pu;f.av=pv;f.face=inward;return true;
        }
        return false;
    }
    bool clearDisc(int cu,int cv,int rad,int tol)const {
        int lo=999,hi=-999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
            if(du*du+dv*dv>rad*rad)continue;
            const int U=cu+du,V=cv+dv;
            if(wetOk?(!b.open(U,V) || nearWay(U,V)):!ok(U,V))return false;
            if(b.wet(U,V))continue;
            const int g=gr(U,V);lo=std::min(lo,g);hi=std::max(hi,g);
        }
        return hi-lo<=tol || (wetOk && lo==999);
    }
    // the least roof height over the disc's ground
    int room(int u0,int v0,int rad)const {
        int least=999;
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du)if(du*du+dv*dv<=rad*rad && b.open(u0+du,v0+dv))
            least=std::min(least,rf(u0+du,v0+dv)-gr(u0+du,v0+dv));
        return least==999?0:least;
    }
    // the first rock behind the site's middle along the column u (v <= -1), or -999 none within r+6
    int wallAt(int u)const{for(int v=-1;v>=-b.r-6;--v)if(!b.open(u,v))return v;return -999;}
    // Carve an alcove into the rock behind a wall site: columns u0..u1, `depth` deep from each column's face, floored
    // at the ground in front of it, `high` tall. Returns the face line used (the nearest face) or -999.
    int alcove(int u0,int u1,int depth,int high)const{
        int face=-999;
        for(int u=u0;u<=u1;++u){const int w=wallAt(u);if(w<=-999)continue;face=std::max(face,w);
            const int g=gr(u,w+1)>-999?gr(u,w+1):b.g0;
            for(int d=0;d<depth;++d)dig(u,w-d,g,g+high);}
        return face;
    }
    // A room dug into the rock behind a wall site: a mouth `mw` wide (half) and `mouthH` high through the face at u 0,
    // `len` long, then a round room of radius `rr` and height `high`. Returns the room's middle v (or -999) and its
    // floor in `floorOut`.
    int backRoom(int rr,int high,int mw,int mouthH,int len,int &floorOut)const{
        const int w=wallAt(0);if(w<=-999)return -999;
        const int g=gr(0,w+1)>-999?gr(0,w+1):b.g0;floorOut=g;
        for(int d=0;d<len;++d)for(int a=-mw;a<=mw;++a)dig(a,w-d,g,g+mouthH);
        const int mid=w-len-rr+1;
        for(int dv=-rr;dv<=rr;++dv)for(int du=-rr;du<=rr;++du)if(du*du+dv*dv<=rr*rr+1)dig(du,mid+dv,g,g+high);
        return mid;
    }
    // ---- furniture ----
    // a boat hull along v from (u0, v0): len long, half width w, its keel at h
    void boat(int u0,int v0,int len,int w,int h,Rgb c,Rgb c2,unsigned char t=Wood)const{
        for(int i=0;i<=len;++i){const float s=std::sin(3.14159f*float(i)/float(len));const int half=std::max(0,int(std::lround(float(w)*s)));
            for(int a=-half;a<=half;++a){put(u0+a,v0+i,h,b.vary(c2,u0+a,v0+i,h,3),t);
                if(std::abs(a)==half){put(u0+a,v0+i,h+1,b.vary(c,u0+a,v0+i,h+1,3),t);if(half>=2)put(u0+a,v0+i,h+2,b.vary(c,u0+a,v0+i,h+2,3),t);}}
            if(i==0||i==len)put(u0,v0+i,h+2,c,t);}
        for(int a=-w+1;a<=w-1;++a)put(u0+a,v0+len/2,h+1,c2,t);   // a thwart
    }
    // a mushroom: a stalk `tall` high and a cap of radius `cap`
    void shroom(int u,int v,int tall,float cap,Rgb stalk,Rgb top,unsigned char capT=Leaf)const{
        const int g=gr(u,v);if(g<=-999)return;
        col(u,v,g+1,g+tall,stalk,Built,3);
        for(int dv=-int(cap);dv<=int(cap);++dv)for(int du=-int(cap);du<=int(cap);++du){const float d=float(du*du+dv*dv);if(d>cap*cap+.3f)continue;
            put(u+du,v+dv,g+tall+1,b.vary(top,u+du,v+dv,g,4),capT);if(d<cap*cap*.4f)put(u+du,v+dv,g+tall+2,b.vary(top,u+du,v+dv,g+1,4),capT);}
    }
    // bones lying about a spot (no fixture)
    void bones(int u,int v,int h,int n=5)const {
        const Rgb bone=rgb(222,214,190);
        for(int k=0;k<n;++k){const int du=int(hs(u,v,k*3)%5u)-2,dv=int(hs(u,v,k*3+1)%5u)-2;put(u+du,v+dv,h,b.vary(bone,u+du,v+dv,h,6));}
    }
    // a lying skeleton (skull, spine, ribs) along +u from (u,v) at height h (on the ground: h = ground+1)
    void skeleton(int u,int v,int h)const {
        const Rgb bone=rgb(226,218,196),dim=rgb(186,178,158);
        put(u,v,h,bone);put(u+1,v,h,bone);put(u,v,h+1,bone);put(u+1,v,h+1,dim);   // skull
        for(int k=2;k<=5;++k)put(u+k,v,h,k%2?dim:bone);                            // spine
        put(u+3,v-1,h,bone);put(u+3,v+1,h,bone);put(u+4,v-1,h,dim);put(u+4,v+1,h,dim);   // ribs
        put(u+6,v-1,h,bone);put(u+6,v+1,h,bone);put(u+7,v-1,h,dim);put(u+7,v+1,h,dim);   // legs
    }
    void candle(int u,int v,int h,int tall=1)const{const Rgb wax=rgb(238,226,196);col(u,v,h,h+tall-1,wax,Built,2);glow(u,v,h+tall,rgb(255,214,120));}
    // a lamp: a short post (wood/brass) carrying a glowing block in the floor's light colour (or `c`)
    void lamp(int u,int v,int h,int post,Rgb pole,Rgb light)const{col(u,v,h,h+post-1,pole,Built,2);glow(u,v,h+post,light);}
    void crate(int u,int v,int h)const{const Rgb w=rgb(140,104,62),d=rgb(104,74,42);
        for(int dv=0;dv<2;++dv)for(int du=0;du<2;++du)for(int dh=0;dh<2;++dh)put(u+du,v+dv,h+dh,((du+dv+dh)&1)?w:d,Wood);}
    void barrel(int u,int v,int h)const{const Rgb w=rgb(128,92,56),band=rgb(80,76,72);
        for(int dh=0;dh<3;++dh){const Rgb c=dh==1?band:w;put(u,v,h+dh,c,Wood);put(u+1,v,h+dh,c,Wood);put(u,v+1,h+dh,c,Wood);put(u+1,v+1,h+dh,c,Wood);}}
    // a plinth (dw x dw, hh high) standing on its ground; returns the height a fixture stands at on top of it
    int plinth(int u,int v,int half,int hh,Rgb c)const{
        int top=-999;
        for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){const int g=gr(u+du,v+dv);if(g<=-999)continue;top=std::max(top,g+hh);}
        if(top<=-999)return gr(u,v)+1;
        for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){const int g=gr(u+du,v+dv);if(g>-999)col(u+du,v+dv,g+1,top,c,Built,3);}
        return top+1;
    }
    // a scatter of glowing points on the roof over a disc (hanging lights: glowworms, bats' eyes, sparks)
    void roofLights(int u0,int v0,int rad,int every,Rgb c,int hangMax=0,Rgb thread={})const {
        for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
            if(du*du+dv*dv>rad*rad)continue;const int u=u0+du,v=v0+dv;
            if(!b.open(u,v) || hs(u,v,0x61)%unsigned(every))continue;
            const int top=rf(u,v),g=gr(u,v);if(top-g<8)continue;
            const int len=hangMax>0?int(hs(u,v,0x62)%unsigned(hangMax)):0;
            for(int k=1;k<=len;++k)put(u,v,top-k,thread,Leaf);
            glow(u,v,top-1-len,c);
        }
    }
};
// Shared colours
inline Rgb bone(){return rgb(224,216,192);}
inline Rgb woodC(){return rgb(122,88,54);}
inline Rgb woodD(){return rgb(92,64,40);}
inline Rgb brass(){return rgb(196,152,72);}
inline Rgb brassD(){return rgb(140,104,48);}
inline Rgb flame(){return rgb(255,196,96);}
}   // namespace content_a
