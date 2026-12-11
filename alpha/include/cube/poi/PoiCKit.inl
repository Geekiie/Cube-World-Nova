// 2.2.224 points of interest, CONTENT C: the shared shapes its builders are made of (included by PoiContentC.inl
// inside caverns::landscape::poi). Every shape here stands on the ground under it (columns from each cell's own ground
// up), keeps under the roof, and takes its colours from the caller (the floor's palette). Pure functions of the site.
namespace ckit {
// a cell's ground, or the site's base where the cell is rock
inline int gnd(const Build &b,int u,int v){const int g=b.ground(u,v);return g>-999?g:b.g0;}
// h, kept `gap` under the cell's roof
inline int under(const Build &b,int u,int v,int h,int gap=2){const int r=b.roof(u,v);return r>-999?std::min(h,r-gap):h;}
// the lowest roof over a disc (the room a tall piece has)
inline int lowRoof(const Build &b,int rad,int u0=0,int v0=0){
    int lo=999;
    for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u)if(u*u+v*v<=rad*rad){const int r=b.roof(u0+u,v0+v);if(r>-999)lo=std::min(lo,r);}
    return lo==999?b.g0+20:lo;
}
inline void box(const Build &b,int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3){
    if(u0>u1)std::swap(u0,u1);if(v0>v1)std::swap(v0,v1);
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)for(int h=h0;h<=h1;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);
}
// the walls of a box (one thick), no floor or roof
inline void walls(const Build &b,int u0,int v0,int u1,int v1,int h0,int h1,Rgb c,unsigned char t=Built,int sp=3){
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u){
        if(u!=u0 && u!=u1 && v!=v0 && v!=v1)continue;
        for(int h=h0;h<=h1;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);
    }
}
// a column from the cell's own ground (its foundation) up to h1
inline void column(const Build &b,int u,int v,int h1,Rgb c,unsigned char t=Built,int sp=3){
    for(int h=gnd(b,u,v)+1;h<=h1;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);
}
// a block of columns from each cell's ground up to h1 (a solid footing over uneven ground)
inline void footing(const Build &b,int u0,int v0,int u1,int v1,int h1,Rgb c,unsigned char t=Built,int sp=3){
    if(u0>u1)std::swap(u0,u1);if(v0>v1)std::swap(v0,v1);
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)column(b,u,v,h1,c,t,sp);
}
// a round footing of radius rad up to h1
inline void plinth(const Build &b,int u0,int v0,float rad,int h1,Rgb c,unsigned char t=Built,int sp=3){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad+.3f)column(b,u0+u,v0+v,h1,c,t,sp);
}
// a thick segment between two points (chains, ropes, beams, leaning stones, silk)
inline void rod(const Build &b,float u0,float v0,float h0,float u1,float v1,float h1,float rad,Rgb c,unsigned char t=Built,int sp=2){
    const float du=u1-u0,dv=v1-v0,dh=h1-h0,len=std::sqrt(du*du+dv*dv+dh*dh);
    const int steps=std::max(1,int(std::ceil(len*2.f)));
    const int R=int(std::ceil(rad));
    for(int k=0;k<=steps;++k){
        const float s=float(k)/float(steps),u=u0+du*s,v=v0+dv*s,h=h0+dh*s;
        for(int a=-R;a<=R;++a)for(int bb=-R;bb<=R;++bb)for(int z=-R;z<=R;++z){
            if(float(a*a+bb*bb+z*z)>rad*rad+.25f)continue;
            const int U=int(std::lround(u))+a,V=int(std::lround(v))+bb,H=int(std::lround(h))+z;
            b.put(U,V,H,sp?b.vary(c,U,V,H,sp):c,t);
        }
    }
}
// a flat disc of voxels at height h (a floor, a lid, a dais course)
inline void disc(const Build &b,int u0,int v0,int h,float rad,Rgb c,unsigned char t=Built,int sp=3){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad+.3f)b.put(u0+u,v0+v,h,sp?b.vary(c,u0+u,v0+v,h,sp):c,t);
}
// a ring of voxels at height h between radii r0 and r1
inline void ring(const Build &b,int u0,int v0,int h,float r0,float r1,Rgb c,unsigned char t=Built,int sp=3){
    const int R=int(std::ceil(r1));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));if(d>=r0 && d<=r1+.3f)b.put(u0+u,v0+v,h,sp?b.vary(c,u0+u,v0+v,h,sp):c,t);}
}
// an inlay: replace the ground's top block of each cell in a disc
inline void inlay(const Build &b,int u0,int v0,float rad,Rgb c,int sp=3){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad+.3f){const int g=b.ground(u0+u,v0+v);if(g>-999)b.put(u0+u,v0+v,g,sp?b.vary(c,u0+u,v0+v,g,sp):c);}
}
// a cone (a spire, a menhir's taper, a spike): from h0 up `height`, radius rad at the foot; `tip` the top block colour
inline void spire(const Build &b,int u0,int v0,int h0,int height,float rad,Rgb c,Rgb tip,unsigned char t=Built,unsigned char tipType=Glow,float lean=0.f,float leanV=0.f){
    for(int k=0;k<height;++k){
        const float s=float(k)/float(std::max(1,height)),w=rad*(1.f-s)+.35f;
        const float cu=float(u0)+lean*float(k),cv=float(v0)+leanV*float(k);
        const int R=int(std::ceil(w));
        for(int v=-R-1;v<=R+1;++v)for(int u=-R-1;u<=R+1;++u){
            const float du=float(int(std::lround(cu))+u)-cu,dv=float(int(std::lround(cv))+v)-cv;
            if(du*du+dv*dv>w*w)continue;
            const int U=int(std::lround(cu))+u,V=int(std::lround(cv))+v;
            if(k==height-1)b.put(U,V,h0+k,tip,tipType);else b.put(U,V,h0+k,b.vary(c,U,V,h0+k,3),t);
        }
    }
}
// a standing stone: a rough slab w x d, `height` tall, a little narrower at its head, rooted in the ground
inline void menhir(const Build &b,int u0,int v0,int w,int d,int height,Rgb c,int lean=0){
    const int g=gnd(b,u0,v0);
    for(int h=g-1;h<=g+height;++h){
        const int k=h-g,shift=lean*k/std::max(1,height);
        const int ww=k>height-3?std::max(1,w-1):w,dd=k>height-2?std::max(1,d-1):d;
        for(int v=0;v<dd;++v)for(int u=0;u<ww;++u){
            const int U=u0+u-ww/2+shift,V=v0+v-dd/2;
            if(k>=height-1 && (u==0 || u==ww-1) && (v==0 || v==dd-1))continue;   // rounded head
            b.put(U,V,h,b.vary(c,U,V,h,5),Built);
        }
    }
    // its foot sits in the ground of every cell under it
    for(int v=0;v<d;++v)for(int u=0;u<w;++u){const int U=u0+u-w/2,V=v0+v-d/2;for(int h=gnd(b,U,V)+1;h<g;++h)b.put(U,V,h,b.vary(c,U,V,h,5));}
}
// an arch over (u0,v0) spanning along u (axis 0) or v (axis 1): two legs `span` apart, `height` to its crown
inline void arch(const Build &b,int u0,int v0,int span,int height,int thick,int depth,Rgb c,int axis=0,unsigned char t=Built){
    const int g0=gnd(b,u0,v0);
    for(int s=-span-thick+1;s<=span+thick-1;++s)for(int dd=0;dd<depth;++dd){
        const int U=axis==0?u0+s:u0+dd-depth/2,V=axis==0?v0+dd-depth/2:v0+s;
        const float xo=float(s)/float(span+thick),xi=float(s)/float(span);
        // the legs rise straight to the springing (a third up), the curve takes it from there
        const int spring=g0+height/3;
        const int outer=spring+int(std::lround(float(height-height/3)*std::sqrt(std::max(0.f,1.f-xo*xo))));
        const int inner=std::abs(s)>=span?-999:spring+int(std::lround(float(height-height/3-thick)*std::sqrt(std::max(0.f,1.f-xi*xi))));
        const int from=std::abs(s)>=span?gnd(b,U,V)+1:inner+1;
        for(int h=from;h<=outer;++h)b.put(U,V,h,b.vary(c,U,V,h,3),t);
    }
}
// a hanging lantern: a short chain from `from` down to a lit cage at h
inline void lantern(const Build &b,int u,int v,int h,int from,Rgb frame,Rgb light){
    for(int z=h+2;z<=from;++z)b.put(u,v,z,frame,Built);
    b.put(u,v,h+1,frame,Built);b.glow(u,v,h,light);b.put(u,v,h-1,frame,Built);
}
// a lamp post standing on the ground: a post, a crossbar and a lit cage under it
inline void lampPost(const Build &b,int u,int v,int height,Rgb post,Rgb light,int du=1,int dv=0){
    const int g=gnd(b,u,v),top=under(b,u,v,g+height);
    for(int h=g+1;h<=top;++h)b.put(u,v,h,b.vary(post,u,v,h,3),Wood);
    b.put(u+du,v+dv,top,post,Wood);
    b.glow(u+du,v+dv,top-1,light);
}
// a lying skeleton (bones on the ground, one block high), head toward dir (0 +v, 1 +u, 2 -v, 3 -u)
inline void skeleton(const Build &b,int u,int v,int dir,Rgb bone){
    auto at=[&](int a,int c,int &U,int &V){switch(dir&3){case 0:U=u+a;V=v+c;break;case 1:U=u+c;V=v-a;break;case 2:U=u-a;V=v-c;break;default:U=u-c;V=v+a;break;}};
    static const signed char pts[][2]={{0,2},{0,1},{-1,1},{1,1},{0,0},{-1,-1},{1,-1},{-1,-2},{1,-2},{-2,1},{2,0}};
    for(int k=0;k<11;++k){int U,V;at(pts[k][0],pts[k][1],U,V);if(k==1 || k==4)continue;const int g=gnd(b,U,V);b.put(U,V,g+1,b.vary(bone,U,V,g,6));}
    int U,V;at(0,3,U,V);b.put(U,V,gnd(b,U,V)+1,shade(bone,8));
}
// a heap of rubble or ore: small mounds of voxels across a disc
inline void heap(const Build &b,int u0,int v0,float rad,int peak,Rgb c,Rgb fleck,int salt,unsigned char t=Built){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>rad)continue;
        const int hh=int(std::lround(float(peak)*(1.f-d/rad)+b.frac(u0+u,v0+v,salt)*1.6f-.4f));
        const int g=gnd(b,u0+u,v0+v);
        for(int h=g+1;h<=g+hh;++h)b.put(u0+u,v0+v,h,(b.hash(u0+u,v0+v*3+h,salt)%7u)==0?fleck:b.vary(c,u0+u,v0+v,h,6),t);
    }
}
// a bundle of crystal blades from (u0,v0): `n` blades leaning outward, the tips lit
inline void crystals(const Build &b,int u0,int v0,int n,int height,Rgb c,Rgb tip,int salt){
    const int g=gnd(b,u0,v0);
    for(int k=0;k<n;++k){
        const float a=float(b.hash(k,salt,u0*3+v0)%628u)*.01f;
        const float lean=k==0?0.f:.18f+.12f*b.frac(k,salt);
        const int hgt=k==0?height:std::max(3,int(float(height)*(.45f+.4f*b.frac(k,salt,3))));
        spire(b,u0,v0,g+1,hgt,k==0?1.6f:1.f,c,tip,Built,Glow,std::cos(a)*lean,std::sin(a)*lean);
    }
}
// The best middle for a piece of radius `rad` within `reach` of the site's middle (a whole region's ground is hilly):
// every cell open and dry, the ground within `slope`, off the floor's ways; the most headroom wins, nearer the middle
// breaking ties. Falls back to (0,0).
struct Spot2 {int u=0,v=0,g=0,room=0;};
inline Spot2 pick(const Build &b,int rad,int reach,int slope=3,int salt=0){
    Spot2 best;best.g=b.middle(std::min(rad,4));best.room=b.roof(0,0)>-999?b.roof(0,0)-best.g:0;
    float score=-1e9f;
    for(int v=-reach;v<=reach;v+=2)for(int u=-reach;u<=reach;u+=2){
        if(u*u+v*v>reach*reach)continue;
        int lo=999,hi=-999,room=999;bool ok=true;
        for(int dv=-rad;dv<=rad && ok;dv+=2)for(int du=-rad;du<=rad && ok;du+=2){
            if(du*du+dv*dv>rad*rad)continue;
            const Cell *c=b.cell(u+du,v+dv);
            if(!c || !(c->flags&Open) || (c->flags&Wet) || c->under!=-128){ok=false;break;}
            if(!b.G.art.empty() && (b.G.art[std::size_t(b.index(u+du,v+dv))]&(ArtRoute|ArtSeal|ArtHidden|ArtLow)))ok=false;
            lo=std::min(lo,int(c->ground));hi=std::max(hi,int(c->ground));room=std::min(room,int(c->roof)-int(c->ground));
        }
        if(!ok || hi-lo>slope)continue;
        const float sc=float(std::min(room,40))*2.f-std::sqrt(float(u*u+v*v))*.5f-float(hi-lo)+b.frac(u,v,salt)*.5f;
        if(sc>score){score=sc;best.u=u;best.v=v;best.g=(lo+hi)/2;best.room=room;}
    }
    return best;
}
// Move the builder's frame to the best spot in a whole region (pick, above): everything authored round (0,0) after
// this stands there. Returns the headroom there. The region's radius (b.r) is kept, less the shift.
inline int recenter(Build &b,int rad,int reach,int slope=4,int salt=0){
    const Spot2 sp=pick(b,rad,reach,slope,salt);
    int x,y;b.at(sp.u,sp.v,x,y);b.cx=x;b.cy=y;b.g0=sp.g;
    b.r=std::max(rad+4,b.r-int(std::sqrt(float(sp.u*sp.u+sp.v*sp.v))));
    return sp.room;
}
// A clean room across a rectangle: rock is opened (ground g, roof g+height), open cells are levelled to g (their own
// roof kept). Carves a designed hall through a maze's walls.
inline void room(const Build &b,int u0,int v0,int u1,int v1,int g,int height){
    if(u0>u1)std::swap(u0,u1);if(v0>v1)std::swap(v0,v1);
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u){
        const Cell *c=b.cell(u,v);if(!c)continue;
        if(!(c->flags&Open))b.dig(u,v,g,g+height);
        else if(!(c->flags&Wet) && c->under==-128){b.level(u,v,g);if(c->roof<g+4)b.dig(u,v,g,g+4);}
    }
}
// A FitNook room: the chamber |u|<=halfW, v in [-b.r, b.r-1], and its mouth |u|<=mouth from there out to the region's
// floor at v=b.r+1 (rock there is opened at the mouth's ground; an open cell is left as it is).
inline void nook(const Build &b,int halfW,int mouth,int height,int mouthHeight=0){
    const int g=b.g0;
    for(int v=-b.r;v<b.r;++v)for(int u=-halfW;u<=halfW;++u)if(b.cell(u,v))b.dig(u,v,g,g+height);
    // the mouth runs straight out along +v until it meets the region's open floor (the site may face it slantwise),
    // its floor easing one a block from the room's to the floor's
    int end=b.r,target=g;
    for(int v=b.r;v<=b.r+14;++v)if(b.open(0,v) && b.roof(0,v)-b.ground(0,v)>=4){end=v;target=b.ground(0,v);break;}
    for(int v=b.r;v<end;++v){
        const int toEnd=end-v,h=std::clamp(g,target-toEnd,target+toEnd);
        for(int u=-mouth;u<=mouth;++u){const Cell *c=b.cell(u,v);if(c && !(c->flags&Open))b.dig(u,v,h,h+(mouthHeight?mouthHeight:height));
            else if(c)b.level(u,v,h);}
    }
}
// A FitWall room dug back into the rock behind the site: |u|<=halfW from the wall's face (b.wall) `depth` deep, floor g;
// the strip between the site's middle and the face levelled to g. Returns the back row's v.
inline int wallRoom(const Build &b,int halfW,int depth,int g,int height){
    const int w=std::max(b.wall,-(b.r+4));
    for(int v=w+1;v<=0;++v)for(int u=-halfW;u<=halfW;++u){const Cell *c=b.cell(u,v);if(c && (c->flags&Open))b.level(u,v,g);else if(c)b.dig(u,v,g,g+height);}
    for(int v=w-depth+1;v<=w;++v)for(int u=-halfW;u<=halfW;++u)b.dig(u,v,g,g+height);
    return w-depth+1;
}
// cut a niche into a wall at the back (-v): cells v in [v1, v0], u in [-w, w], floor g, roof g+hgt
inline void niche(const Build &b,int w,int v0,int v1,int g,int hgt){
    for(int v=v1;v<=v0;++v)for(int u=-w;u<=w;++u)b.dig(u,v,g,g+hgt);
}
}   // namespace ckit
