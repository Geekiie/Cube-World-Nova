// 2.2.224 CONTENT D (notes2222x\poi-d.md): the shared shapes of the nine deep biomes' points of interest.
// Included by poi/PoiContentD.inl inside caverns::landscape::poi. Every shape is built in the site's frame (u, v),
// +v its front; heights absolute (the floor's units). Nothing here is random: chance comes from b.hash()/b.frac().
namespace dset {
// A voxel only where it stands under the roof with a block to spare (or inside rock, where it hides).
inline bool room(const Build &b,int u,int v,int h){const int r=b.roof(u,v);return r==-999 || h<r-1;}
inline void P(const Build &b,int u,int v,int h,Rgb c,unsigned char t=Built){if(room(b,u,v,h))b.put(u,v,h,c,t);}
inline void S(const Build &b,int u,int v,int h0,int h1,Rgb c,unsigned char t=Built,int speckle=4)
    {for(int h=h0;h<=h1;++h)P(b,u,v,h,speckle?b.vary(c,u,v,h,speckle):c,t);}
// The ground under a cell, or the site's base where the cell is rock.
inline int G(const Build &b,int u,int v){const int g=b.ground(u,v);return g>-999?g:b.g0;}
// The head room over a point (roof - ground), 0 in rock.
inline int head(const Build &b,int u,int v){const int r=b.roof(u,v),g=b.ground(u,v);return (r==-999 || g==-999)?0:r-g;}
// A filled box.
inline void box(const Build &b,int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int speckle=4)
    {for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u)S(b,u,v,h0,h1,c,t,speckle);}
// A box's shell: its four walls (no lid); `gate` cells on the +v wall's middle left open (0 none), the same on -v if both.
inline void walls(const Build &b,int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,int gate=0,bool backGate=false,unsigned char t=Built)
{
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u) {
        if(u!=u0 && u!=u1 && v!=v0 && v!=v1)continue;
        const int mid=(u0+u1)/2;
        if(gate>0 && std::abs(u-mid)<=gate/2 && (v==v1 || (backGate && v==v0)) && u!=u0 && u!=u1)continue;
        S(b,u,v,h0,h1,c,t);
    }
}
// Inlay the ground's top block in a disc (or an annulus from r0).
inline void inlay(const Build &b,int cu,int cv,float r1,Rgb c,unsigned char t=Built,float r0=-1.f,int speckle=5)
{
    const int R=int(std::ceil(r1));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));if(d>r1+.3f || d<r0)continue;
        if(b.open(cu+u,cv+v) && !b.wet(cu+u,cv+v))b.up(cu+u,cv+v,0,speckle?b.vary(c,cu+u,cv+v,0,speckle):c,t);}
}
// A ring wall (annulus r0..r1) from h0 to h1, skipping the arcs where `gap(angle)` says so.
template<class F> void ring(const Build &b,int cu,int cv,float r0,float r1,int h0,int h1,Rgb c,F gap,unsigned char t=Built)
{
    const int R=int(std::ceil(r1));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));if(d>r1+.3f || d<r0-.3f)continue;
        if(gap(std::atan2(float(v),float(u))))continue;S(b,cu+u,cv+v,h0,h1,c,t);}
}
// A tapered spike or cone: base radius r at h0 down to a point at h0+height, leaning (lu, lv) blocks per 10 up.
inline void spike(const Build &b,float u0,float v0,int h0,int height,float r,Rgb c,unsigned char t=Built,float lu=0.f,float lv=0.f,
                  Rgb tip={},bool glowTip=false)
{
    for(int k=0;k<=height;++k) {
        const float rr=std::max(.45f,r*(1.f-float(k)/float(height+1)));
        const float cu=u0+lu*float(k)/10.f,cv=v0+lv*float(k)/10.f;
        const int R=int(std::ceil(rr));
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            const float du=float(int(std::lround(cu))+u)-cu,dv=float(int(std::lround(cv))+v)-cv;
            if(du*du+dv*dv>rr*rr+.25f)continue;
            const int U=int(std::lround(cu))+u,V=int(std::lround(cv))+v;
            if(glowTip && k>=height-1)P(b,U,V,h0+k,tip,Glow);
            else P(b,U,V,h0+k,b.vary(c,U,V,h0+k,5),t);
        }
    }
}
// A tube along a quadratic curve p0 -> p2 bent toward p1 (ribs, tentacles, roots, bridges, tusks); radius from r0 to
// r1; `fn(t, u, v, h, colour, type)` picks each voxel (return false to skip).
template<class F> void curve(const Build &b,float u0,float v0,float h0,float u1,float v1,float h1,float u2,float v2,float h2,
                             float r0,float r1,F fn)
{
    const float len=std::hypot(u2-u0,v2-v0)+std::fabs(h2-h0)+std::hypot(u1-u0,v1-v0)+std::fabs(h1-h0);
    const int steps=std::max(4,int(len*1.6f));
    int lastU=-9999,lastV=-9999,lastH=-9999;
    for(int s=0;s<=steps;++s) {
        const float t=float(s)/float(steps),a=(1-t)*(1-t),m=2*(1-t)*t,z=t*t;
        const float cu=a*u0+m*u1+z*u2,cv=a*v0+m*v1+z*v2,ch=a*h0+m*h1+z*h2;
        const float rr=r0+(r1-r0)*t;
        if(int(cu)==lastU && int(cv)==lastV && int(ch)==lastH && rr<1.f)continue;
        lastU=int(cu);lastV=int(cv);lastH=int(ch);
        const int R=int(std::ceil(rr));
        for(int dh=-R;dh<=R;++dh)for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
            const int U=int(std::lround(cu))+du,V=int(std::lround(cv))+dv,H=int(std::lround(ch))+dh;
            const float x=float(U)-cu,y=float(V)-cv,w=float(H)-ch;
            if(x*x+y*y+w*w>rr*rr+.3f)continue;
            Rgb col;unsigned char type=Built;
            if(fn(t,U,V,H,col,type))P(b,U,V,H,col,type);
        }
    }
}
inline void tube(const Build &b,float u0,float v0,float h0,float u1,float v1,float h1,float u2,float v2,float h2,float r0,float r1,
                 Rgb c,unsigned char t=Built)
    {curve(b,u0,v0,h0,u1,v1,h1,u2,v2,h2,r0,r1,[&](float,int u,int v,int h,Rgb &col,unsigned char &ty){col=b.vary(c,u,v,h,4);ty=t;return true;});}
// An arch over the ground: legs `half` blocks either side of (u, v) across u (alongU) or v, its crown at h0+height,
// `thick` blocks deep.
inline void arch(const Build &b,int u,int v,int half,int h0,int height,bool alongU,int thick,Rgb c,unsigned char t=Built,Rgb key={},bool keyGlow=false)
{
    const float R=float(half),k0=float(height)-R;
    for(int a=-half-1;a<=half+1;++a)for(int k=1;k<=height+1;++k) {
        bool on;
        if(float(k)<=k0)on=std::abs(a)>=half-1 && std::abs(a)<=half;
        else {const float d=std::sqrt(float(a*a)+(float(k)-k0)*(float(k)-k0));on=d>=R-1.2f && d<=R+.6f;}
        if(!on)continue;
        for(int w=0;w<thick;++w) {
            const int U=alongU?u+a:u+w-thick/2,V=alongU?v+w-thick/2:v+a;
            if(keyGlow && a==0 && float(k)>k0)P(b,U,V,h0+k,key,Glow);
            else P(b,U,V,h0+k,b.vary(c,U,V,h0+k,4),t);
        }
    }
}
// A small fire bowl on a short stone foot; the flame glows.
inline void brazier(const Build &b,int u,int v,int g,Rgb stone,Rgb flame,int tall=2)
{
    S(b,u,v,g+1,g+tall,stone);
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if(du || dv)P(b,u+du,v+dv,g+tall+1,b.vary(stone,u+du,v+dv,g,4));
    P(b,u,v,g+tall+1,flame,Glow);P(b,u,v,g+tall+2,flame,Glow);
}
// A standing lamp post: a thin column with a glowing head.
inline void lamp(const Build &b,int u,int v,int g,int tall,Rgb post,Rgb light,unsigned char t=Built)
{
    S(b,u,v,g+1,g+tall-1,post,t,3);P(b,u,v,g+tall,light,Glow);
}
// A skeleton lying on the ground along v (or u), its skull at (u, v).
inline void skeleton(const Build &b,int u,int v,int g,bool alongU,Rgb bone,int dir=1)
{
    auto at=[&](int a,int s,int h){P(b,alongU?u+a*dir:u+s,alongU?v+s:v+a*dir,g+h,b.vary(bone,u+a,v+s,h,6));};
    at(0,0,1);at(1,0,1);at(2,0,1);at(3,0,1);   // skull, spine
    at(1,-1,1);at(1,1,1);at(2,-1,1);at(2,1,1);  // ribs
    at(1,-2,1);at(2,2,1);                        // arms
    at(4,-1,1);at(5,-1,1);at(4,1,1);at(5,1,1);  // legs
}
// A heap of bones / rubble: a low mound of a few voxels.
inline void heap(const Build &b,int u,int v,int g,float rad,Rgb c,int seed,unsigned char t=Built,float tall=1.2f)
{
    const int R=int(std::ceil(rad));
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
        const float d=std::sqrt(float(du*du+dv*dv))/rad;if(d>1.f)continue;
        const int hh=int(std::lround((1.f-d*d)*tall*rad*.6f+b.frac(du+seed,dv,7)*1.2f));
        if(hh>0)S(b,u+du,v+dv,g+1,g+hh,c,t,7);
    }
}
// A lidded stone coffin along v (or u): 3 long, 2 wide, 2 high; the lid a shade off.
inline void coffin(const Build &b,int u,int v,int g,bool alongU,Rgb c,Rgb lid,bool open=false)
{
    for(int a=-1;a<=2;++a)for(int s=0;s<=1;++s) {
        const int U=alongU?u+a:u+s,V=alongU?v+s:v+a;
        P(b,U,V,g+1,b.vary(c,U,V,g+1,4));
        if(!open || a==-1 || a==2)P(b,U,V,g+2,b.vary(lid,U,V,g+2,3));
    }
}
// A standing figure (statue, frozen king, guard): legs, robe, arms, head; `tall` 6..9; faces +v.
inline void figure(const Build &b,int u,int v,int g,int tall,Rgb c,unsigned char t=Built,Rgb eye={},bool eyes=false,bool crown=false,Rgb crownC={})
{
    const int body=tall-3;
    for(int k=1;k<=body;++k) {
        const int w=k<=2?1:(k>=body-1?1:1);
        for(int du=-w;du<=w;++du)P(b,u+du,v,g+k,b.vary(c,u+du,v,g+k,4),t);
        if(k>=body-2){P(b,u-2,v,g+k,b.vary(c,u-2,v,g+k,4),t);P(b,u+2,v,g+k,b.vary(c,u+2,v,g+k,4),t);}
    }
    for(int k=body+1;k<=body+2;++k)for(int du=-1;du<=1;++du)for(int dv=-1;dv<=0;++dv)P(b,u+du,v+dv,g+k,b.vary(c,u+du,v+dv,g+k,3),t);
    if(eyes){P(b,u-1,v+1,g+body+2,eye,Glow);P(b,u+1,v+1,g+body+2,eye,Glow);}
    if(crown)for(int du=-1;du<=1;du+=2)for(int dv=-1;dv<=0;++dv)P(b,u+du,v+dv,g+body+3,crownC);
    else P(b,u,v,g+body+3,b.vary(c,u,v,g+body+3,3),t);
}
// A flight of steps rising along +v (dir 1) or -v from (u0..u1, v) at h, `n` steps up.
inline void steps(const Build &b,int u0,int u1,int v,int h,int n,int dir,Rgb c)
{
    for(int s=0;s<n;++s)for(int u=u0;u<=u1;++u)S(b,u,v+s*dir,h+1,h+1+s,c,Built,3);
}
// A low table / plinth (top at g+tall) w x d.
inline void plinth(const Build &b,int u,int v,int g,int hu,int hv,int tall,Rgb c){box(b,u-hu,v-hv,u+hu,v+hv,g+1,g+tall,c);}
// An ellipsoid shell (thickness `th`) with the cells `cut(u,v,h)` says to leave open.
template<class F> void shell(const Build &b,float u0,float v0,float h0,float a,float bb,float c,float th,Rgb col,F cut,unsigned char t=Built)
{
    b.blob(u0,v0,h0,a,bb,c,[&](int u,int v,int h,Rgb &o,unsigned char &ty){
        const float x=(float(u)-u0)/std::max(1.f,a-th),y=(float(v)-v0)/std::max(1.f,bb-th),z=(float(h)-h0)/std::max(1.f,c-th);
        if(x*x+y*y+z*z<1.f)return false;
        if(cut(u,v,h))return false;
        o=b.vary(col,u,v,h,5);ty=t;return true;});
}
// Dig a nook room (FitNook): the room a rounded rectangle of half size hu x hv at the middle, the mouth corridor
// `mouth` wide from the room to v = b.r+2; ground g, roof g+tall.
inline void nook(const Build &b,int hu,int hv,int g,int tall,int mouth=3,bool sealMouth=false)
{
    for(int v=-hv;v<=hv;++v)for(int u=-hu;u<=hu;++u){if((std::abs(u)==hu && std::abs(v)==hv))continue;b.dig(u,v,g,g+tall);}
    for(int v=hv;v<=b.r+2;++v)for(int u=-mouth/2;u<=mouth/2;++u) {
        if(b.open(u,v) && v>b.r-1)continue;   // the region's own floor
        b.dig(u,v,g,g+std::min(tall,5));
        if(sealMouth && v>=b.r-1)b.seam(u,v);
    }
    if(sealMouth)for(int u=-mouth/2;u<=mouth/2;++u)b.seam(u,b.r);
}
// Scatter `n` small things over a disc (r0..r1) round (cu, cv) where the ground is open and dry: fn(u, v, g, i).
template<class F> void scatter(const Build &b,int n,float r0,float r1,int salt,F fn,int cu=0,int cv=0)
{
    for(int i=0;i<n;++i) {
        const float a=b.frac(i,salt,1)*6.2832f,d=r0+(r1-r0)*std::sqrt(b.frac(i,salt,2));
        const int u=cu+int(std::lround(std::cos(a)*d)),v=cv+int(std::lround(std::sin(a)*d));
        if(!b.open(u,v) || b.wet(u,v))continue;
        fn(u,v,b.ground(u,v),i);
    }
}
// A small site's ground levelled to g over `rad`, eased back over `blend`, never past the site's own disc (the walk
// proof wants every cell beyond r+3 left as it was).
inline void settle(const Build &b,int rad,int g,int blend)
{
    const int R=std::min(rad,b.r);
    b.flatten(R,g,std::max(1,std::min(blend,b.r+2-R)));
}
// The region's middle levelled and kept open for the way: a disc of `rad` to g, blended.
inline int levelMiddle(const Build &b,int rad,int blend=8){const int g=b.middle(std::max(4,rad/2));b.flatten(rad,g,blend);return g;}
// A cell the site may open (not the floor's kept places, seams, hidden rooms or waymarks).
inline bool mayOpen(const Build &b,int u,int v)
{
    const Cell *c=b.cell(u,v);if(!c)return false;
    if(c->flags&(Kept|Pad|Lair|Tunnel))return false;
    if(!b.G.art.empty() && (b.G.art[std::size_t(b.index(u,v))]&(ArtSeal|ArtHidden|ArtLow|ArtWaymark)))return false;
    return true;
}
// A whole-region site's great floor: the rock massifs and walls inside `rad` give way (opened at the middle's
// ground under the region's own typical vault), then the middle is levelled; returns its ground. Opening rock only
// adds floor, so nothing the way used is cut.
inline int clearRegion(const Build &b,int rad,int levelRad)
{
    const int g=b.middle(std::max(4,levelRad/2));
    std::vector<int> roofs;
    for(int v=-rad;v<=rad;v+=2)for(int u=-rad;u<=rad;u+=2)if(u*u+v*v<=rad*rad && b.open(u,v) && !b.wet(u,v))roofs.push_back(b.roof(u,v)-b.ground(u,v));
    int vault=24;
    if(!roofs.empty()){std::nth_element(roofs.begin(),roofs.begin()+roofs.size()/2,roofs.end());vault=std::clamp(roofs[roofs.size()/2],12,40);}
    for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u) {
        const float d=std::sqrt(float(u*u+v*v));if(d>float(rad))continue;
        if(b.open(u,v) || !mayOpen(b,u,v))continue;
        // the vault falls toward the rim, so the opened rock reads as the dome's edge
        const float t=d/float(rad);
        b.dig(u,v,g,g+std::max(6,int(float(vault)*(1.f-.5f*t*t))));
    }
    b.flatten(levelRad,g,8);
    return g;
}
// Open the rock in a rectangle behind a wall site (an alcove for what stands against the wall).
inline void alcove(const Build &b,int u0,int u1,int v0,int v1,int g,int top)
    {for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)if(!b.open(u,v) && mayOpen(b,u,v))b.dig(u,v,g,top);}
// The usable height over the site's middle, never more than `want`.
inline int tallest(const Build &b,int u,int v,int want){const int h=head(b,u,v);return std::max(4,std::min(want,h-3));}
}   // namespace dset
