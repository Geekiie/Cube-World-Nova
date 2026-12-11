// 2.2.224 points of interest: Firefly Hollow (look 8). Included by poi/PoiFramework.inl inside
// caverns::landscape::poi. notes2222x\poi-framework.md (interface), notes2218\dungeons.md (the biome: a night-forest
// hollow, open glades of glow-willows under drifting fireflies, wolf dens in the groves).
// Every shape stands on the ground under it or hangs from something that does (willow strands from the crown, the
// crown on its branches, the branches on the trunk); lights are lantern fruit, lichen, blooms and reed heads, the
// floor's warm shine pulled toward green or a soft teal, never loose in the air. Pure functions of the site.
namespace firefly {
// ---------------------------------------------------------------------------------------------------- colours
inline Rgb bark(){return rgb(78,68,63);}
inline Rgb barkDark(){return rgb(54,48,50);}
inline Rgb leaf(){return rgb(60,108,94);}
inline Rgb leafLit(){return rgb(90,138,112);}
inline Rgb moss(){return rgb(72,102,80);}
inline Rgb stem(){return rgb(66,112,82);}
inline Rgb petal(){return rgb(140,116,184);}
inline Rgb petalLit(){return rgb(178,152,210);}
inline Rgb bone(){return rgb(204,198,180);}
inline Rgb fur(){return rgb(150,156,166);}
inline Rgb plank(){return rgb(112,88,66);}
inline Rgb cloth(){return rgb(118,84,74);}
inline Rgb rope(){return rgb(150,128,96);}
inline Rgb pale(){return rgb(168,182,172);}
inline Rgb moonGlow(){return rgb(142,192,206);}
inline Rgb tealGlow(){return rgb(112,206,186);}
// a firefly's light: the floor's warm shine pulled well toward green (never a bare yellow)
inline Rgb fly(const Build &b){return mix(b.shine(),rgb(160,228,150),10);}
inline Rgb flyAt(const Build &b,int u,int v,int h){return (b.hash(u*5+h,v*3,0x1f)%3u)==0?tealGlow():fly(b);}
// ---------------------------------------------------------------------------------------------------- the kit
inline float dist(int u0,int v0,int u1,int v1){return std::sqrt(float((u1-u0)*(u1-u0)+(v1-v0)*(v1-v0)));}
inline int gnd(const Build &b,int u,int v){const int g=b.ground(u,v);return g>-999?g:b.g0;}
inline int roofAt(const Build &b,int u,int v){const int r=b.roof(u,v);return r>-999?r:gnd(b,u,v)+40;}
// a voxel on an open cell, under its roof (never into the rock)
inline void P(const Build &b,int u,int v,int h,Rgb c,unsigned char t=Built){
    const Cell *q=b.cell(u,v);if(!q || !(q->flags&Open) || h>=int(q->roof))return;
    b.put(u,v,h,c,t);
}
inline void V(const Build &b,int u,int v,int h,Rgb c,unsigned char t=Built,int sp=4){P(b,u,v,h,sp?b.vary(c,u,v,h,sp):c,t);}
inline void col(const Build &b,int u,int v,int h0,int h1,Rgb c,unsigned char t=Built,int sp=4){for(int h=h0;h<=h1;++h)V(b,u,v,h,c,t,sp);}
// a column from the cell's own ground (its foundation) up to h1
inline void rise(const Build &b,int u,int v,int h1,Rgb c,unsigned char t=Built,int sp=4){if(b.open(u,v))col(b,u,v,gnd(b,u,v)+1,h1,c,t,sp);}
inline void inlay(const Build &b,int u,int v,Rgb c,unsigned char t=Built,int sp=3){if(b.open(u,v) && !b.wet(u,v))V(b,u,v,gnd(b,u,v),c,t,sp);}
inline int lowRoof(const Build &b,int u0,int v0,int rad){
    int lo=999;
    for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u)if(u*u+v*v<=rad*rad){const int r=b.roof(u0+u,v0+v);if(r>-999)lo=std::min(lo,r);}
    return lo==999?b.g0+20:lo;
}
// the roof a wide piece may count on over a disc: a low quantile of its open cells' roofs (the lowest few are its rim)
inline int roomOver(const Build &b,int u0,int v0,float rad){
    std::vector<int> rs;const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad){const int r=b.roof(u0+u,v0+v);if(r>-999)rs.push_back(r);}
    if(rs.empty())return b.g0+20;
    std::sort(rs.begin(),rs.end());return rs[rs.size()/6];
}
inline std::size_t at(const Build &b,int u,int v){int x,y;b.at(u,v,x,y);return std::size_t((y-b.G.y0)*b.G.w+(x-b.G.x0));}
inline bool onWay(const Build &b,int u,int v){
    if(!b.has(u,v))return false;
    const std::size_t i=at(b,u,v);
    return (!b.G.lanes.empty() && b.G.lanes[i]) || (!b.G.art.empty() && (b.G.art[i]&(ArtRoute|ArtSide)));
}
// a floor cell that may carry something: open, dry, off the ways (by pad) and the floor's own places
inline bool spare(const Build &b,int u,int v,int pad=1){
    const Cell *q=b.cell(u,v);
    if(!q || !(q->flags&Open) || (q->flags&(Wet|Kept|Pad|Lair|Tunnel)) || q->under!=-128 || (q->more&(Town|Street|Camp|Rail|Haven)))return false;
    if(!b.G.art.empty() && (b.G.art[at(b,u,v)]&(ArtSeal|ArtHidden|ArtLow|ArtWaymark)))return false;
    for(int dv=-pad;dv<=pad;++dv)for(int du=-pad;du<=pad;++du)if(onWay(b,u+du,v+dv))return false;
    return true;
}
// a cell a small site's scattered pieces may use: inside its own footprint (a region site: anywhere in it)
inline bool within(const Build &b,int u,int v){return b.region || u*u+v*v<=(b.r+1)*(b.r+1);}
// where a traveler's feet are over a cell: its ground, or its water's surface
inline int surface(const Build &b,int u,int v){const Cell *q=b.cell(u,v);if(!q || !(q->flags&Open))return gnd(b,u,v);return q->water!=-128?std::max(int(q->ground),int(q->water)):int(q->ground);}
// a level, spare disc: its ground within tol, the roof at least head over it
inline bool clear(const Build &b,int u0,int v0,int rad,int tol,int head,int pad=1){
    if(dist(u0,v0,0,0)+float(rad)>float(b.r-3))return false;   // the whole disc inside the site
    int lo=999,hi=-999;
    for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u){
        if(u*u+v*v>rad*rad)continue;
        if(!spare(b,u0+u,v0+v,pad))return false;
        const int g=b.ground(u0+u,v0+v);
        if(b.roof(u0+u,v0+v)-g<head)return false;
        lo=std::min(lo,g);hi=std::max(hi,g);
    }
    return hi-lo<=tol;
}
// the nearest such disc to (u,v) within reach
inline bool find(const Build &b,int &u,int &v,int rad,int reach,int tol,int head,int pad=1){
    const int U0=u,V0=v;
    for(int d=0;d<=reach;d+=2){
        const int n=d==0?1:std::max(8,d*2);
        for(int k=0;k<n;++k){
            const float a=float(k)/float(n)*6.2832f+float(b.hash(d,k,0x51)%100u)*.01f;
            const int cu=U0+int(std::lround(std::cos(a)*float(d))),cv=V0+int(std::lround(std::sin(a)*float(d)));
            if(clear(b,cu,cv,rad,tol,head,pad)){u=cu;v=cv;return true;}
        }
    }
    return false;
}
// the widest spare disc, from hi down to lo, nearest (u,v) within reach: its radius (0 none)
inline int widest(const Build &b,int &u,int &v,int hi,int lo,int tol,int head,int reach=-1){
    if(reach<0)reach=b.r;
    for(int rad=hi;rad>=lo;--rad){int cu=u,cv=v;if(find(b,cu,cv,rad,reach,tol,head,0)){u=cu;v=cv;return rad;}}
    return 0;
}
// A region too broken for the set piece: leave a reward no one could reach, so the walk proof takes the site back and
// the deal tries another region (a site never stands empty under its name).
inline void refuse(const Build &b){
    for(int v=-b.r;v<=b.r;++v)for(int u=-b.r;u<=b.r;++u){
        if(!b.has(u,v) || b.open(u,v))continue;
        bool shut=true;
        for(int dv=-4;dv<=4 && shut;++dv)for(int du=-4;du<=4 && shut;++du)if(!b.has(u+du,v+dv) || b.open(u+du,v+dv))shut=false;
        if(!shut)continue;
        bool sealed=false;
        for(int dv=-13;dv<=13 && !sealed;++dv)for(int du=-13;du<=13 && !sealed;++du)
            if(b.has(u+du,v+dv) && !b.G.art.empty() && (b.G.art[at(b,u+du,v+dv)]&ArtSeal))sealed=true;
        if(!sealed){b.chest(u,v,0,0,b.g0);return;}
    }
}
// a site's own voxel already stands in the cell between h0 and h1
inline bool busy(const Build &b,int u,int v,int h0,int h1){
    if(!b.has(u,v))return true;
    const int cell=int(at(b,u,v));
    for(auto q=b.G.poiVoxels.rbegin();q!=b.G.poiVoxels.rend() && q->site==b.site;++q)
        if(q->cell==cell && q->h>=h0 && q->h<=h1 && (q->type&0x7f)!=Air && (q->type&0x7f)!=Water)return true;
    return false;
}
// a thick segment between two points (roots, branches, beams)
inline void rod(const Build &b,float u0,float v0,float h0,float u1,float v1,float h1,float rad,Rgb c,unsigned char t=Built,int sp=3){
    const float du=u1-u0,dv=v1-v0,dh=h1-h0,len=std::sqrt(du*du+dv*dv+dh*dh);
    const int steps=std::max(1,int(std::ceil(len*2.f))),R=int(std::ceil(rad));
    for(int k=0;k<=steps;++k){
        const float s=float(k)/float(steps),u=u0+du*s,v=v0+dv*s,h=h0+dh*s;
        for(int a=-R;a<=R;++a)for(int bb=-R;bb<=R;++bb)for(int z=-R;z<=R;++z){
            if(float(a*a+bb*bb+z*z)>rad*rad+.25f)continue;
            V(b,int(std::lround(u))+a,int(std::lround(v))+bb,int(std::lround(h))+z,c,t,sp);
        }
    }
}
// a solid ellipsoid; fn(u,v,h,d,colour,type) picks each voxel (d its normalised distance; false skips it)
template<class F> inline void ell(const Build &b,float u0,float v0,float h0,float a,float bb,float c,F fn){
    for(int h=int(std::floor(h0-c));h<=int(std::ceil(h0+c));++h)for(int v=int(std::floor(v0-bb));v<=int(std::ceil(v0+bb));++v)
        for(int u=int(std::floor(u0-a));u<=int(std::ceil(u0+a));++u){
            const float x=(float(u)-u0)/a,y=(float(v)-v0)/bb,z=(float(h)-h0)/c,d2=x*x+y*y+z*z;
            if(d2>1.f)continue;
            Rgb col;unsigned char t=Built;
            if(fn(u,v,h,std::sqrt(d2),col,t))P(b,u,v,h,col,t);
        }
}
// a low mound of moss on the ground
inline void mound(const Build &b,int u0,int v0,float rad,float peak,Rgb c,int salt,unsigned char t=Leaf){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>rad || !b.open(u0+u,v0+v) || b.wet(u0+u,v0+v) || !within(b,u0+u,v0+v))continue;
        const int hh=int(std::lround(peak*(1.f-d*d/(rad*rad))+b.frac(u0+u,v0+v,salt)*.8f-.3f));
        const int g=gnd(b,u0+u,v0+v);
        if(hh<=0){if(d<rad-.5f)V(b,u0+u,v0+v,g,c,t,5);continue;}
        col(b,u0+u,v0+v,g+1,g+hh,c,t,5);
    }
}
inline void disc(const Build &b,int u0,int v0,int h,float rad,Rgb c,unsigned char t=Built,int sp=3){
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad+.3f)V(b,u0+u,v0+v,h,c,t,sp);
}
// a lantern reed: a thin stalk with a lit head
inline void reed(const Build &b,int u,int v,int tall,Rgb light){
    if(!b.open(u,v) || !within(b,u,v))return;
    const int g=b.ground(u,v),top=std::min(g+tall,roofAt(b,u,v)-2);
    col(b,u,v,g+1,top-1,stem(),Leaf,6);
    P(b,u,v,top,light,Glow);
}
inline void reeds(const Build &b,int u0,int v0,int n,int salt){
    for(int k=0;k<n;++k){
        const int u=u0+int(b.hash(k,salt,1)%5u)-2,v=v0+int(b.hash(k,salt,2)%5u)-2;
        if(b.open(u,v) && !busy(b,u,v,gnd(b,u,v)+1,gnd(b,u,v)+2))reed(b,u,v,2+int(b.hash(k,salt,3)%3u),k%3==0?tealGlow():fly(b));
    }
}
// a night flower: a stalk, a leaf, a cup of petals round a lit heart
inline void bloom(const Build &b,int u,int v,int tall,Rgb pet,Rgb heart){
    if(!b.open(u,v) || !within(b,u+1,v) || !within(b,u-1,v) || !within(b,u,v+1) || !within(b,u,v-1))return;
    const int g=b.ground(u,v),top=std::min(g+std::max(2,tall),roofAt(b,u,v)-3);
    col(b,u,v,g+1,top-1,stem(),Leaf,5);
    if(top-g>=3)P(b,u+((u+v)&1?1:-1),v,g+1,leaf(),Leaf);
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du){
        if(!du && !dv){P(b,u,v,top,heart,Glow);continue;}
        V(b,u+du,v+dv,top,pet,Leaf,6);
        if(!du || !dv)V(b,u+du,v+dv,top+1,petalLit(),Leaf,6);
    }
}
// lantern fruit on a short stalk under a branch or crown: a strand down from `from` to `to`, a light at its tip
inline void strand(const Build &b,int u,int v,int from,int to,bool lit,Rgb light){
    for(int h=to;h<=from;++h)V(b,u,v,h,((h+u+v)&1)?leaf():leafLit(),Leaf,4);
    if(lit)P(b,u,v,to,light,Glow);
}
// A weeping glow-willow: a trunk rooted under the ground, flared roots, branches to an umbrella crown, and strands
// hanging from the crown's rim with lantern fruit on some tips. Strands stop four over the ground, so a traveler
// walks under them. Returns the crown's radius (0: no room).
inline float willow(const Build &b,int u0,int v0,int height,float crown,float trunk,int salt){
    const int g=gnd(b,u0,v0);
    float a=crown,c=std::clamp(a*.26f,2.5f,4.f);
    auto topFor=[&](float aa,float cc){return std::min(g+height,roomOver(b,u0,v0,aa*.75f)-1-int(std::ceil(cc)));};
    int top=topFor(a,c);
    while(top<g+8 && a>4.5f){a-=1.5f;c=std::clamp(a*.26f,2.5f,4.f);top=topFor(a,c);}
    if(top<g+6)return 0.f;
    const int H=top-g,R=int(std::ceil(trunk*1.5f));
    // the trunk: each column from its own ground, flared at the foot, grooved bark
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){
        const int U=u0+du,W=v0+dv;if(!b.open(U,W))continue;
        const float d=std::sqrt(float(du*du+dv*dv));
        const bool groove=(b.hash(U,W,salt)%4u)==0;
        for(int h=std::min(g-1,gnd(b,U,W));h<=top;++h){
            const float s=float(std::max(0,h-g))/float(H);
            const float rad=trunk*(1.f-.35f*s)+(h<=g+1?trunk*.45f:h<=g+3?trunk*.2f:0.f);
            if(d>rad+.3f)continue;
            V(b,U,W,h,groove?barkDark():bark(),Wood,4);
        }
    }
    // roots, the front (+v) left clear between two of them
    const int nr=trunk>2.f?7:5;
    for(int k=0;k<nr;++k){
        const float an=1.5708f+(float(k)+.5f)*6.2832f/float(nr);
        const float reach=trunk*1.9f+2.5f;
        const float eu=float(u0)+std::cos(an)*reach,ev=float(v0)+std::sin(an)*reach;
        const int ge=gnd(b,int(std::lround(eu)),int(std::lround(ev)));
        rod(b,float(u0)+std::cos(an)*trunk*.6f,float(v0)+std::sin(an)*trunk*.6f,float(g+1)+trunk,eu,ev,float(ge),std::max(.7f,trunk*.32f),bark(),Wood,4);
    }
    // branches out and up into the crown
    const int nb=trunk>2.f?8:5;
    for(int k=0;k<nb;++k){
        const float an=float(k)*6.2832f/float(nb)+.4f*b.frac(k,salt,2);
        rod(b,float(u0),float(v0),float(top-2-(k%3)),float(u0)+std::cos(an)*a*.72f,float(v0)+std::sin(an)*a*.72f,float(top)+c*.55f,
            std::max(.6f,trunk*.3f),bark(),Wood,3);
    }
    // the crown: a low umbrella shell with a flat underside, lumped round its rim, a few fireflies settled on top
    const float thick=std::min(.5f,1.6f/c);
    auto leafAt=[&](int u,int v,int h,Rgb &cl,unsigned char &t){
        const float hz=float(h-top)/c;
        cl=b.vary(mix(leaf(),leafLit(),int(std::clamp(5.f+hz*9.f,0.f,16.f))),u,v,h,5);t=Leaf;
        if(h>top && (b.hash(u*3,v*5+h,salt+7)%31u)==0){cl=flyAt(b,u,v,h);t=Glow;}
    };
    ell(b,float(u0),float(v0),float(top),a,a,c,[&](int u,int v,int h,float d,Rgb &cl,unsigned char &t){
        if(h<top-1)return false;
        const float hd=std::sqrt(float((u-u0)*(u-u0)+(v-v0)*(v-v0)))/a;
        if(d<1.f-thick && !(h==top-1 && hd>=.4f))return false;
        leafAt(u,v,h,cl,t);return true;});
    const int nl=a>8.f?7:4;
    for(int k=0;k<nl;++k){
        const float an=float(k)*6.2832f/float(nl)+.5f*b.frac(k,salt,4);
        const float lu=float(u0)+std::cos(an)*a*.66f,lv=float(v0)+std::sin(an)*a*.66f,lr=a*(.26f+.08f*b.frac(k,salt,5));
        ell(b,lu,lv,float(top)+c*.35f,lr,lr,c*.8f,[&](int u,int v,int h,float d,Rgb &cl,unsigned char &t){
            if(h<top-1 || d<.5f)return false;leafAt(u,v,h,cl,t);return true;});
    }
    // the strands: a curtain from the underside's rim, most of them nearly to the ground, lantern fruit on some tips
    const float hdMax=std::sqrt(std::max(0.f,1.f-1.f/(c*c)))-.03f;
    const int Ra=int(a);
    for(int dv=-Ra;dv<=Ra;++dv)for(int du=-Ra;du<=Ra;++du){
        const float hd=std::sqrt(float(du*du+dv*dv))/a;
        if(hd<.6f || hd>hdMax)continue;
        const unsigned hh=b.hash(u0+du,v0+dv,salt+11);
        if(hh%9u<4u || (hd<.75f && hh%3u!=0u))continue;
        const int U=u0+du,W=v0+dv;
        if(!b.open(U,W) || roofAt(b,U,W)<=top)continue;
        const int gl=surface(b,U,W),span=top-2-(gl+4);
        if(span<0)continue;
        const int to=(hh/7u)%9u<4u?gl+4+int((hh/11u)%3u):top-2-int((hh/13u)%unsigned(span+1));
        strand(b,U,W,top-2,std::max(to,gl+4),(hh/131u)%3u==0,flyAt(b,U,W,to));
    }
    return a;
}
// A dead glowbark snag: a broken trunk with lit cracks down its bark, stubs of branches, roots in the ground.
inline void snag(const Build &b,int u0,int v0,int height,float rad,int salt){
    const int g=gnd(b,u0,v0),top=std::min(g+height,roofAt(b,u0,v0)-3);
    const int R=int(std::ceil(rad+1.f));
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){
        const int U=u0+du,W=v0+dv;if(!b.open(U,W))continue;
        const float d=std::sqrt(float(du*du+dv*dv));
        const bool crack=d>rad-1.f && (b.hash(U,W,salt+3)%4u)==0;
        const int ct=top-int(b.hash(U,W,salt)%4u);
        for(int h=std::min(g-1,gnd(b,U,W));h<=ct;++h){
            const float rr=rad+(h<=g+1?1.f:h<=g+2?.5f:0.f);
            if(d>rr+.3f)continue;
            if(crack && h>g+1 && h<ct-1 && ((h+du+dv)%4)!=0)V(b,U,W,h,(h&1)?tealGlow():mix(tealGlow(),fly(b),8),Glow,0);
            else V(b,U,W,h,((U+W)&1)?barkDark():shade(bark(),-8),Wood,5);
        }
    }
    for(int k=0;k<2;++k){
        const float an=float(b.hash(k,salt,9)%628u)*.01f;
        const float h0=float(g+4+int(b.hash(k,salt,8)%unsigned(std::max(1,top-g-5))));
        rod(b,float(u0),float(v0),h0,float(u0)+std::cos(an)*(rad+2.5f),float(v0)+std::sin(an)*(rad+2.5f),h0+2.f,.7f,barkDark(),Wood,3);
    }
}
// A standing stone: a rough slab rooted in the ground, a narrower head, lichen lit on its sides.
inline void menhir(const Build &b,int u0,int v0,int w,int d,int height,Rgb c,int salt,bool lichen=true){
    const int g=gnd(b,u0,v0);
    for(int dv=0;dv<d;++dv)for(int du=0;du<w;++du){
        const int U=u0+du-w/2,W=v0+dv-d/2;if(!b.open(U,W))continue;
        for(int h=std::min(g-1,gnd(b,U,W));h<=g+height;++h){
            const int k=h-g;
            if((w>2 || d>2) && k>=height-1 && (du==0 || du==w-1) && (dv==0 || dv==d-1))continue;
            if(k==height && (du==0 || du==w-1 || dv==0 || dv==d-1) && w>2)continue;
            const bool lit=lichen && k>=1 && k<height-1 && (b.hash(U*3+h,W,salt)%7u)==0;
            if(lit)P(b,U,W,h,(h&1)?tealGlow():moonGlow(),Glow);else V(b,U,W,h,c,Built,6);
        }
    }
}
// A wolf den: a rock dome hollowed out, its mouth turned toward (mu,mv), moss on its crown, lichen inside.
inline void den(const Build &b,int u0,int v0,float R,float H,float mu,float mv,int salt){
    const int g=gnd(b,u0,v0);
    ell(b,float(u0),float(v0),float(g),R,R,H,[&](int u,int v,int h,float d,Rgb &cl,unsigned char &t){
        if(h<g || d<1.f-1.5f/R)return false;
        const float du=float(u-u0),dv=float(v-v0),len=std::sqrt(du*du+dv*dv);
        if(len>.5f && (du*mu+dv*mv)/len>.7f && h<=g+3)return false;
        cl=b.vary(mix(b.main(),b.second(),int(b.hash(u,v,salt)%10u)),u,v,h,5);t=Rock;
        if(h>=g+int(H*.55f) && d>.85f && (b.hash(u*7,v+h,salt)%3u)==0){cl=b.vary(moss(),u,v,h,5);t=Leaf;}
        if(d<1.f-.8f/R && h>g+1 && (b.hash(u,v*3+h,salt+5)%9u)==0){cl=tealGlow();t=Glow;}
        return true;});
    // bedding inside
    const int Ri=int(R-1.5f);
    for(int v=-Ri;v<=Ri;++v)for(int u=-Ri;u<=Ri;++u)if(u*u+v*v<=Ri*Ri)inlay(b,u0+u,v0+v,mix(rgb(118,106,90),fur(),int(b.hash(u,v,salt)%8u)),Built,5);
}
// scattered bones (a voxel or two on the ground)
inline void bones(const Build &b,int u0,int v0,float rad,int n,int salt){
    for(int k=0;k<n;++k){
        const float an=b.frac(k,salt,1)*6.2832f,d=rad*std::sqrt(b.frac(k,salt,2));
        const int u=u0+int(std::lround(std::cos(an)*d)),v=v0+int(std::lround(std::sin(an)*d));
        if(!spare(b,u,v,0) || !within(b,u,v) || busy(b,u,v,gnd(b,u,v)+1,gnd(b,u,v)+1))continue;
        P(b,u,v,gnd(b,u,v)+1,b.vary(bone(),u,v,k,6));
        const int u2=u+(k&1),v2=v+((k>>1)&1?1:0)*(1-(k&1));
        if((k%3)!=0 && spare(b,u2,v2,0) && within(b,u2,v2) && gnd(b,u2,v2)==gnd(b,u,v))P(b,u2,v2,gnd(b,u2,v2)+1,shade(bone(),-14));
    }
}
// a lying skeleton (head toward dir: 0 +v, 1 +u, 2 -v, 3 -u)
inline void skeleton(const Build &b,int u,int v,int dir){
    auto rot=[&](int a,int c,int &U,int &W){switch(dir&3){case 0:U=u+a;W=v+c;break;case 1:U=u+c;W=v-a;break;case 2:U=u-a;W=v-c;break;default:U=u-c;W=v+a;break;}};
    static const signed char pts[][2]={{0,2},{-1,1},{1,1},{0,0},{-1,-1},{1,-1},{-1,-2},{1,-2},{-2,1},{2,0},{0,3}};
    for(int k=0;k<11;++k){int U,W;rot(pts[k][0],pts[k][1],U,W);if(b.open(U,W))P(b,U,W,gnd(b,U,W)+1,k==10?shade(bone(),8):b.vary(bone(),U,W,k,6));}
}
// a medium site's dressing: moss mounds, lit reeds and night flowers round its edge (never within `keep` of (ku,kv))
inline void garden(const Build &b,int n,int salt,int ku,int kv,float keep){
    for(int k=0;k<n;++k){
        const float an=b.frac(k,salt,1)*6.2832f,d=float(b.r)*(.65f+.3f*b.frac(k,salt,2));
        const int u=int(std::lround(std::cos(an)*d)),v=int(std::lround(std::sin(an)*d));
        if(dist(u,v,ku,kv)<keep || !spare(b,u,v,0) || !within(b,u,v) || busy(b,u,v,gnd(b,u,v),gnd(b,u,v)+4))continue;
        if(k%3==0)mound(b,u,v,1.4f,1.2f,moss(),salt+k);
        else if(k%3==1)reed(b,u,v,2+k%3,flyAt(b,u,v,k));
        else bloom(b,u,v,2,k%2?petal():petalLit(),k%4?tealGlow():fly(b));
    }
}
// stable shuffle of a[0..n)
inline void shuffle(const Build &b,int *a,int n,int salt){for(int i=n-1;i>0;--i){const int j=int(b.hash(i,salt,0x5f)%unsigned(i+1));std::swap(a[i],a[j]);}}
// tries n spots in a disc; fn(u,v,k) on the spare ones
template<class F> inline void scatter(const Build &b,int u0,int v0,float rad,int n,int salt,int pad,F fn){
    for(int k=0;k<n;++k){
        const float an=b.frac(k,salt,1)*6.2832f,d=rad*std::sqrt(b.frac(k,salt,2));
        const int u=u0+int(std::lround(std::cos(an)*d)),v=v0+int(std::lround(std::sin(an)*d));
        if(spare(b,u,v,pad))fn(u,v,k);
    }
}

// ==================================================================================================== LARGE
// ---- L1 The Mother Willow: a vast glade under one giant glow-willow, lesser willows round it, blooms at its feet.
inline void motherWillow(Build &b){
    int u=0,v=-b.r/4;
    const int rad=widest(b,u,v,6,3,4,12);
    if(!rad){refuse(b);return;}
    const int g=b.middle(rad,u,v);b.flatten(rad+1,g,5,u,v);
    const float a=willow(b,u,v,26,16.f,rad>=5?3.2f:2.3f,1);
    if(a<=0.f){refuse(b);return;}
    // the hoard and the carved root between the front roots
    b.chest(u,v+6,1);
    b.scenery(u+1,v+9,45);
    for(int k=0;k<14;++k){
        const float an=float(k)*.4488f+.25f*b.frac(k,3),d=7.f+3.f*b.frac(k,4);
        const int bu=u+int(std::lround(std::cos(an)*d)),bv=v+int(std::lround(std::sin(an)*d));
        if(std::abs(bu-u)<=2 && bv>v)continue;
        if(spare(b,bu,bv,1) && !busy(b,bu,bv,gnd(b,bu,bv)+1,gnd(b,bu,bv)+4))
            bloom(b,bu,bv,2+int(b.hash(k,5)%3u),k%3==0?petalLit():petal(),k%2?tealGlow():fly(b));
    }
    // lesser willows round the glade
    for(int k=0;k<4;++k){
        const float an=.9f+float(k)*1.57f+b.frac(k,9)*.7f;
        int wu=int(std::lround(std::cos(an)*float(b.r)*.6f)),wv=int(std::lround(std::sin(an)*float(b.r)*.6f));
        const float wa=5.5f+b.frac(k,10)*2.5f;
        if(!find(b,wu,wv,2,8,3,12))continue;
        if(dist(wu,wv,u,v)<a+wa+3.f)continue;
        willow(b,wu,wv,14,wa,1.3f,20+k);
        reeds(b,wu+3,wv+2,4,30+k);
    }
    // moss mounds with reeds, and glowing moss in the grass
    scatter(b,0,0,float(b.r)*.85f,22,40,1,[&](int su,int sv,int k){
        if(dist(su,sv,u,v)<7.f || busy(b,su,sv,gnd(b,su,sv)+1,gnd(b,su,sv)+3))return;
        if(k%3==0){mound(b,su,sv,1.8f+b.frac(k,41)*1.2f,1.6f,moss(),k);reeds(b,su+2,sv+1,3,50+k);}
        else if(k%3==1)bloom(b,su,sv,2+k%2,petal(),fly(b));
        else for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if((du+dv+k)&1)inlay(b,su+du,sv+dv,mix(moss(),tealGlow(),7),Glow,0);
    });
}
// ---- L2 The Lamplighters' Ruin: a walled court, four moon stones to light from dark to full, a strongroom behind.
const wchar_t *const ruinTexts[]={L"Light the moon stone",L"Read the lamplighters' tablet",
    L"Every night we woke the moon here, from the dark stone to the full one, and the strongroom opened for us."};
inline void lampRuin(Build &b){
    int u=0,v=-b.r/5;
    const int half=widest(b,u,v,11,8,5,9)-1;
    if(half<7){refuse(b);return;}
    const int g=b.middle(half,u,v);b.flatten(half+1,g,5,u,v);
    const Rgb stone=b.second(),dark=b.main(),trim=mix(b.accent(),pale(),6);
    // the court's paving, moss in the joints
    for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){
        const int U=u+du,W=v+dv;
        if(b.hash(U,W,0x33)%7u==0)P(b,U,W,g,b.vary(moss(),U,W,g,5),Leaf);
        else P(b,U,W,g,b.vary(((du/2+dv/2)&1)?stone:shade(stone,-10),U,W,g,4));
    }
    // the broken wall round it: gaps at the front and the sides, ragged tops, moss on them
    for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){
        if(std::abs(du)!=half && std::abs(dv)!=half)continue;
        if(dv==half && std::abs(du)<=2)continue;
        if(std::abs(du)==half && std::abs(dv)<=1)continue;
        const int U=u+du,W=v+dv;
        if(onWay(b,U,W))continue;
        const int hw=dv==-half?5-int(b.hash(U,W,1)%2u):1+int(b.hash(U/2,W/2,2)%5u);
        for(int h=g+1;h<=g+hw;++h)V(b,U,W,h,h==g+hw && (b.hash(U,W,h)%2u)?moss():dark,h==g+hw && (b.hash(U,W,h)%2u)?Leaf:Built,5);
    }
    // the strongroom at the back: walls, a slab roof, the door the moon opens, the hoard inside
    const int sv=v-half+3;
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){
        const int U=u+du,W=sv+dv;
        const bool wall=std::abs(du)==2 || std::abs(dv)==2;
        if(wall)for(int h=g+1;h<=g+5;++h){
            if(dv==2 && std::abs(du)<=1 && h<=g+3)continue;
            V(b,U,W,h,(h==g+5 || std::abs(du)==2&&std::abs(dv)==2)?trim:stone,Built,4);
        }
        V(b,U,W,g+6,trim,Built,3);
        if(b.hash(U,W,7)%3u)V(b,U,W,g+7,moss(),Leaf,5);
    }
    for(int du=-1;du<=1;++du)for(int h=g+1;h<=g+3;++h)b.door(u+du,sv+2,h,b.vary(mix(stone,b.dark(),6),u+du,sv+2,h,3));
    P(b,u-2,sv+2,g+3,tealGlow(),Glow);P(b,u+2,sv+2,g+3,tealGlow(),Glow);
    b.chest(u,sv,2,Locked);
    // the moon stones: a carved slab each, its disc lit by its phase, the stone to light before it
    int perm[4]={0,1,2,3};shuffle(b,perm,4,0x61);
    const int sp=half>=9?4:3,pu[4]={-(3*sp+1)/2,-(sp+1)/2,(sp+1)/2,(3*sp+1)/2};
    for(int q=0;q<4;++q){
        const int cu=u+pu[q],cv=v+1,phase=perm[q];
        for(int du=-1;du<=1;++du){
            V(b,cu+du,cv,g+1,dark,Built,3);
            for(int k=0;k<3;++k){
                const int h=g+2+k;
                Rgb cl=b.dark();unsigned char t=Built;
                // the moon's face lights column by column from the -u side: dark, a crescent, a half, full
                const int column=du+1;
                if(column<phase){cl=moonGlow();t=Glow;}
                if(t==Glow)P(b,cu+du,cv,h,cl,t);else V(b,cu+du,cv,h,cl,t,3);
            }
            V(b,cu+du,cv,g+5,trim,Built,3);
        }
        b.part(cu,cv+2,phase,45,0);
    }
    // ruined lamp posts at the court's corners (stone, a lit cap)
    for(int s:{-1,1})for(int t:{-1,1}){
        const int lu=u+s*(half-2),lv=v+t*(half-2);
        if(t<0 && std::abs(lu-u)<=4)continue;
        rise(b,lu,lv,g+4,dark,Built,4);P(b,lu,lv,g+5,fly(b),Glow);V(b,lu,lv,g+6,trim,Built,3);
    }
    b.read(u,v+half-2,45,1);
    // a fallen column across the front of the court
    for(int k=0;k<5;++k)if(k!=2)for(int dh=1;dh<=2;++dh)V(b,u+2+k,v+half-2,g+dh,trim,Built,5);
    // a willow grown up beside the ruin, reeds and blooms round the walls
    int wu=u+half+6,wv=v-half+3;
    if(find(b,wu,wv,2,7,3,12))willow(b,wu,wv,14,7.f,1.4f,5);
    scatter(b,u,v,float(half+9),18,70,1,[&](int su,int sv2,int k){
        if(std::abs(su-u)<=half+1 && std::abs(sv2-v)<=half+1)return;
        if(busy(b,su,sv2,gnd(b,su,sv2)+1,gnd(b,su,sv2)+3))return;
        if(k&1)reeds(b,su,sv2,3,80+k);else bloom(b,su,sv2,2+k%3,petal(),fly(b));
    });
}
// ---- L3 The Glowbark Hollow: a ring of dead glowbark snags round a trampled clearing, the old ent at its heart.
const wchar_t *const entTexts[]={L"Read the warning stone",
    L"The old ent sleeps standing up. When its bark burns bright, it is awake and it is angry."};
inline void entHollow(Build &b){
    int u=0,v=-b.r/6;
    const int rad=widest(b,u,v,8,4,5,9);
    if(!rad){refuse(b);return;}
    const int g=b.middle(rad,u,v);b.flatten(rad+1,g,6,u,v);
    const float ringR=float(rad)+4.5f;
    // trampled peat and the ent's lit roots running out through it
    for(int dv=-8;dv<=8;++dv)for(int du=-8;du<=8;++du)if(du*du+dv*dv<=64 && b.hash(u+du,v+dv,4)%3u)inlay(b,u+du,v+dv,mix(b.dark(),moss(),5),Built,4);
    for(int k=0;k<7;++k){
        const float an=float(k)*.8976f+.3f*b.frac(k,6);
        for(float d=2.f;d<9.f;d+=.7f){
            const int ru=u+int(std::lround(std::cos(an+d*.06f)*d)),rv=v+int(std::lround(std::sin(an+d*.06f)*d));
            if(b.open(ru,rv) && !b.wet(ru,rv))P(b,ru,rv,gnd(b,ru,rv),int(d*3.f)&1?tealGlow():mix(tealGlow(),fly(b),6),Glow);
        }
    }
    // the great hollow stump behind the clearing, the hoard inside it
    int hu=u,hv=v-int(ringR)+1;
    const bool hollow=find(b,hu,hv,4,6,4,9);
    if(hollow){
        const int hg=gnd(b,hu,hv);
        for(int dv=-5;dv<=5;++dv)for(int du=-5;du<=5;++du){
            const float d=std::sqrt(float(du*du+dv*dv));if(d>4.6f || d<2.6f)continue;
            const int U=hu+du,W=hv+dv;
            const bool mouth=dv>0 && std::abs(du)<=1;
            const int ct=hg+5+int(b.hash(U,W,11)%3u);
            for(int h=std::min(hg-1,gnd(b,U,W));h<=ct;++h){
                if(mouth && h<=hg+4)continue;
                const bool lit=d<3.4f && h>hg+1 && (b.hash(U,W*5+h,12)%6u)==0;
                if(lit)P(b,U,W,h,tealGlow(),Glow);else V(b,U,W,h,((U+W)&1)?barkDark():bark(),Wood,5);
            }
        }
        for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du)if(du*du+dv*dv<=5)inlay(b,hu+du,hv+dv,moss(),Leaf,5);
        b.chest(hu,hv,2);
    }
    // the ring of snags, an opening at the front
    int snags=hollow?2:0;
    for(int k=0;k<10;++k){
        const float an=float(k)*.6283f+.15f*b.frac(k,7);
        if(std::fabs(std::sin(an)-1.f)<.12f)continue;
        const float d=ringR+2.5f*b.frac(k,8);
        const int su=u+int(std::lround(std::cos(an)*d)),sv=v+int(std::lround(std::sin(an)*d));
        if(!clear(b,su,sv,2,4,8) || (hollow && dist(su,sv,hu,hv)<8.f))continue;
        snag(b,su,sv,8+int(b.hash(k,9)%6u),1.3f+b.frac(k,10)*.8f,100+k);
        ++snags;
    }
    if(snags<4){refuse(b);return;}
    if(!hollow)b.chest(u,v-4,2);
    b.guard(u,v-2,2);
    int ru=u+3,rv=v+rad+3;
    if(find(b,ru,rv,1,5,3,5))b.read(ru,rv,45,0);
    scatter(b,u,v,float(b.r)*.8f,14,120,1,[&](int su,int sv,int k){
        if(dist(su,sv,u,v)<16.f || busy(b,su,sv,gnd(b,su,sv)+1,gnd(b,su,sv)+3))return;
        if(k&1)mound(b,su,sv,1.6f+b.frac(k,121),1.4f,moss(),k);else reeds(b,su,sv,3,130+k);
    });
}
// ---- L4 The Moonfur Den: dens of rock round a howling stone, the white alpha's pack, a pale lit glade.
const wchar_t *const denTexts[]={L"Read the hunter's marker",
    L"We came for the white wolf's pelt. I am the only one who walked back out, and I cut this so nobody else tries."};
inline void moonDen(Build &b){
    int u=0,v=-b.r/5;
    const int rad=widest(b,u,v,5,3,5,12);
    if(!rad){refuse(b);return;}
    const int g=b.middle(rad,u,v);b.flatten(rad+1,g,5,u,v);
    // the howling stone: a heap of rock, a leaning spur up from it, pale moon lichen at its tip
    ell(b,float(u),float(v),float(g),3.6f,3.f,3.f,[&](int uu,int vv,int h,float,Rgb &cl,unsigned char &t){
        if(h<g)return false;cl=b.vary(mix(b.main(),b.second(),int(b.hash(uu,vv,1)%10u)),uu,vv,h,5);t=Rock;return true;});
    rod(b,float(u),float(v),float(g+2),float(u+1),float(v+2),float(g+10),1.6f,b.second(),Rock,5);
    rod(b,float(u+1),float(v+2),float(g+10),float(u+1),float(v+3),float(g+11),1.f,b.second(),Rock,5);
    for(int dv=1;dv<=4;++dv)for(int du=0;du<=2;++du)for(int h=g+10;h<=g+12;++h)if(busy(b,u+du,v+dv,h,h) && !busy(b,u+du,v+dv,h+1,h+1))P(b,u+du,v+dv,h+1,moonGlow(),Glow);
    // pale lit lichen in a ring round it
    for(int dv=-8;dv<=8;++dv)for(int du=-8;du<=8;++du){
        const float d=std::sqrt(float(du*du+dv*dv));
        if(d<6.f || d>7.5f || b.hash(u+du,v+dv,3)%3u==0)continue;
        inlay(b,u+du,v+dv,(b.hash(u+du,v+dv,4)&1)?moonGlow():mix(moonGlow(),tealGlow(),8),Glow,0);
    }
    // the dens, each mouth toward the stone
    int first=-1,du0=0,dv0=0;
    for(int k=0;k<3;++k){
        const float an=-1.5708f+float(k-1)*1.25f+.2f*b.frac(k,5);
        int cu=u+int(std::lround(std::cos(an)*13.f)),cv=v+int(std::lround(std::sin(an)*13.f));
        const int dr=widest(b,cu,cv,5,3,4,8,8);
        if(!dr || dist(cu,cv,u,v)<10.f)continue;
        const int cg=b.middle(dr,cu,cv);b.flatten(dr+1,cg,3,cu,cv);
        const float mu=float(u-cu),mv=float(v-cv),ml=std::max(1.f,std::sqrt(mu*mu+mv*mv));
        den(b,cu,cv,float(dr)+.5f,float(dr)+1.5f,mu/ml,mv/ml,200+k);
        bones(b,cu+int(mu/ml*6.f),cv+int(mv/ml*6.f),3.f,6,210+k);
        if(first<0){first=k;du0=cu-int(std::lround(mu/ml));dv0=cv-int(std::lround(mv/ml));}
        else b.guard(cu+int(std::lround(mu/ml*6.f)),cv+int(std::lround(mv/ml*6.f)),0);
    }
    if(first<0){refuse(b);return;}
    b.chest(du0,dv0,1);
    b.guard(u,v+5,1);
    bones(b,u,v,9.f,14,230);
    // the hunter's marker where the glade is entered, a skeleton by it
    int mu=u-2,mv=v+12;
    if(find(b,mu,mv,1,6,3,5)){b.read(mu,mv,45,0);if(spare(b,mu+2,mv+1,0))skeleton(b,mu+2,mv,1);}
    scatter(b,u,v,float(b.r)*.85f,16,240,1,[&](int su,int sv,int k){
        if(dist(su,sv,u,v)<9.f || busy(b,su,sv,gnd(b,su,sv)+1,gnd(b,su,sv)+3))return;
        if(k%3==0)mound(b,su,sv,1.5f+b.frac(k,241),1.3f,moss(),k);else if(k%3==1)reeds(b,su,sv,3,250+k);else bloom(b,su,sv,2,petalLit(),moonGlow());
    });
}
// ---- L5 The Menders' Sanctuary: a hidden glade, a moon pool, a stone moth spreading its wings, a ring of stones.
const wchar_t *const sanctTexts[]={L"Read the mender's stone",
    L"Hurt things come here to sleep beneath the moths, and they wake up mended. Walk softly."};
// a stone moth standing on h=g, wings spread across u, facing +v
inline void mothStatue(const Build &b,int u,int v,int g){
    const Rgb body=mix(b.dark(),b.main(),8);
    col(b,u,v,g+1,g+6,body,Built,3);
    V(b,u,v,g+7,mix(b.accent(),pale(),6),Built,3);
    P(b,u-1,v+1,g+7,tealGlow(),Glow);P(b,u+1,v+1,g+7,tealGlow(),Glow);
    static const signed char lo[5]={0,4,4,5,5},hi[5]={0,8,9,9,8};
    for(int s:{-1,1})for(int w=1;w<=4;++w){
        for(int h=g+lo[w];h<=g+hi[w];++h){
            if(w==3 && h==g+7)P(b,u+s*w,v,h,tealGlow(),Glow);
            else V(b,u+s*w,v,h,(h==g+hi[w] || w==4)?petalLit():petal(),Built,4);
        }
        if(w<=3)for(int h=g+2;h<=g+(w==3?2:3);++h)V(b,u+s*w,v,h,w==3?petalLit():petal(),Built,4);
    }
}
inline void sanctuary(Build &b){
    int u=0,v=-b.r/5;
    const int rad=widest(b,u,v,10,7,5,10);
    if(!rad){refuse(b);return;}
    const int g=b.middle(rad,u,v);b.flatten(rad+1,g,5,u,v);
    // the moon pool and its pale rim
    for(int dv=-5;dv<=5;++dv)for(int du=-5;du<=5;++du){
        const float d=std::sqrt(float(du*du+dv*dv));const int U=u+du,W=v+1+dv;
        if(d<=3.4f)b.pool(U,W,g,2);
        else if(d<=4.6f){P(b,U,W,g,b.vary(pale(),U,W,g,4));if((du+dv)&1)V(b,U,W,g+1,pale(),Built,5);}
    }
    // lilies on the water, rooted on the bottom
    for(int k=0;k<4;++k){const int lu=u+int(b.hash(k,1)%5u)-2,lv=v+1+int(b.hash(k,2)%5u)-2;
        if(!b.wet(lu,lv))continue;
        col(b,lu,lv,g-1,g-1,stem(),Leaf,4);V(b,lu,lv,g,leafLit(),Leaf,4);if(k&1)P(b,lu,lv,g+1,moonGlow(),Glow);}
    // the moth on its dais behind the pool
    const int mv=v-6;
    for(int dv=-2;dv<=2;++dv)for(int du=-5;du<=5;++du)if(std::abs(du)<=4 || std::abs(dv)<=1)rise(b,u+du,mv+dv,g+1,pale(),Built,4);
    mothStatue(b,u,mv,g+1);
    b.chest(u+3,mv+3,1);
    b.read(u-3,mv+3,45,0);
    // the ring of lit stones
    for(int k=0;k<7;++k){
        const float an=float(k)*.8976f+.45f;
        const int su=u+int(std::lround(std::cos(an)*(float(rad)+.5f))),sv=v+int(std::lround(std::sin(an)*(float(rad)+.5f)));
        if(std::fabs(std::sin(an)-1.f)<.15f || !spare(b,su,sv,1))continue;
        menhir(b,su,sv,2,2,4+int(b.hash(k,4)%3u),b.second(),300+k);
    }
    // blooms round the pool, willows framing the glade
    for(int k=0;k<10;++k){
        const float an=float(k)*.6283f+.2f;const int bu=u+int(std::lround(std::cos(an)*6.5f)),bv=v+1+int(std::lround(std::sin(an)*6.5f));
        if(spare(b,bu,bv,0) && !busy(b,bu,bv,gnd(b,bu,bv)+1,gnd(b,bu,bv)+3))bloom(b,bu,bv,2+k%3,k%2?petal():petalLit(),k%3?moonGlow():tealGlow());
    }
    for(int s:{-1,1}){
        int wu=u+s*(rad+5),wv=v-6;
        if(find(b,wu,wv,2,6,3,12) && dist(wu,wv,u,v)>11.f)willow(b,wu,wv,14,6.f,1.3f,310+s);
    }
    scatter(b,u,v,float(b.r)*.8f,12,320,1,[&](int su,int sv,int k){
        if(dist(su,sv,u,v)<13.f || busy(b,su,sv,gnd(b,su,sv)+1,gnd(b,su,sv)+3))return;
        if(k&1)mound(b,su,sv,1.6f,1.4f,moss(),k);else bloom(b,su,sv,2+k%2,petalLit(),tealGlow());
    });
}

// ==================================================================================================== MEDIUM
// ---- M1 The Ring of Lantern Stones (timed): five stones round an old dolmen; light them all in one breath.
const wchar_t *const ringTexts[]={L"Light the lantern stone",L"Read the weathered plaque",
    L"The keepers lit every stone in one breath, and only then would the dolmen let them in."};
inline void lanternRing(Build &b){
    const int g=b.middle(6);b.flatten(7,g,3);
    const Rgb stone=b.second(),cap=mix(b.main(),pale(),5);
    // a path of flat stones round the ring
    for(int k=0;k<28;++k){const float an=float(k)*.2244f;const int pu=int(std::lround(std::cos(an)*4.6f)),pv=int(std::lround(std::sin(an)*4.6f));
        if(k%3)inlay(b,pu,pv,pale(),Built,5);}
    // the dolmen: two legs, a back slab, the capstone, its front slab the puzzle's door
    for(int s:{-2,2})for(int dv=-1;dv<=1;++dv)rise(b,s,dv,g+3,stone,Built,5);
    for(int du=-2;du<=2;++du)rise(b,du,-2,g+3,stone,Built,5);
    for(int dv=-3;dv<=2;++dv)for(int du=-3;du<=3;++du){if(std::abs(du)==3 && (dv==-3 || dv==2))continue;V(b,du,dv,g+4,cap,Built,4);}
    for(int dv=-2;dv<=1;++dv)for(int du=-2;du<=2;++du)V(b,du,dv,g+5,(b.hash(du,dv,3)%3u)?moss():cap,(b.hash(du,dv,3)%3u)?Leaf:Built,5);
    for(int du=-1;du<=1;++du)for(int h=g+1;h<=g+3;++h)b.door(du,1,h,b.vary(shade(stone,-12),du,1,h,3));
    P(b,-2,1,g+2,tealGlow(),Glow);P(b,2,1,g+2,tealGlow(),Glow);
    b.chest(0,-1,2,Locked);
    // the five lantern stones, the back one behind the dolmen, an opening at the front
    for(int k=0;k<5;++k){
        const float an=-1.5708f+float(k)*1.2566f;
        const int su=int(std::lround(std::cos(an)*6.2f)),sv=int(std::lround(std::sin(an)*6.2f));
        const int tall=5+int(b.hash(k,1)%2u);
        menhir(b,su,sv,2,2,tall+1,stone,10+k,false);
        V(b,su,sv,gnd(b,su,sv)+tall+2,moss(),Leaf,5);
        // a lamp cup on its head, lichen at its foot
        P(b,su-1,sv,gnd(b,su,sv)+tall+2,cap,Built);
        inlay(b,su+(su>0?-1:1),sv,tealGlow(),Glow,0);
        const int pu=int(std::lround(std::cos(an)*4.f)),pv=int(std::lround(std::sin(an)*4.f));
        b.part(pu,pv,k,45,0);
    }
    b.read(2,7,45,1);
    reeds(b,-5,6,4,20);reeds(b,6,-5,3,21);
    bloom(b,-6,-3,3,petal(),fly(b));bloom(b,5,5,2,petalLit(),tealGlow());
    garden(b,10,22,0,0,7.5f);
}
// ---- M2 The Willow Gate (order): three carved willows before a gate in the rock; planted youngest first.
const wchar_t *const gateTexts[]={L"Touch the carved willow",L"Read the gate's inscription",
    L"We planted them youngest first, and the gate grew out of the oldest."};
inline void carvedWillow(const Build &b,int u,int v,int g,int tall){
    const Rgb stone=b.second(),frond=mix(b.accent(),leaf(),6);
    rise(b,u,v,g+tall,stone,Built,4);
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)V(b,u+du,v+dv,g+tall+1,frond,Built,4);
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){
        if(std::abs(du)!=2 && std::abs(dv)!=2)continue;
        if(std::abs(du)==2 && std::abs(dv)==2)continue;
        const int lo=g+tall-(tall>=5?2:1)+int(b.hash(u+du,v+dv,2)%2u);
        for(int h=lo;h<=g+tall+1;++h)V(b,u+du,v+dv,h,frond,Built,4);
        if(((du+dv)&3)==1)P(b,u+du,v+dv,lo-1,fly(b),Glow);
    }
}
inline void willowGate(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int back=std::max(b.wall,-(b.r+3));
    const Rgb stone=b.main(),trim=mix(b.accent(),pale(),6);
    // the chamber dug into the rock, the gate's frame across its mouth
    for(int v=back-3;v<=back-1;++v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+6);
    for(int u=-2;u<=2;++u)b.dig(u,back,g,g+7);
    for(int v=back+1;v<=-1;++v)for(int u=-2;u<=2;++u)if(!b.open(u,v))b.dig(u,v,g,g+7);
    for(int s:{-2,2})col(b,s,back,g+1,g+5,stone,Built,4);
    for(int u=-2;u<=2;++u)V(b,u,back,g+5,trim,Built,3);
    for(int u=-1;u<=1;++u)V(b,u,back,g+6,(u==0)?trim:stone,Built,3);
    for(int u=-1;u<=1;++u)V(b,u,back,g+4,stone,Built,4);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.door(u,back,h,b.vary(mix(stone,leaf(),5),u,back,h,3));
    P(b,-2,back+1,g+1,stem(),Leaf);P(b,-2,back+1,g+2,tealGlow(),Glow);P(b,2,back+1,g+1,stem(),Leaf);P(b,2,back+1,g+2,tealGlow(),Glow);
    // inside: a stone shelf with a light, the hoard
    for(int s:{-1,1}){col(b,s,back-3,g+1,g+2,stone,Built,4);P(b,s,back-3,g+3,fly(b),Glow);}
    b.chest(0,back-2,2,Locked);
    // the three carved willows, their heights dealt round them
    int perm[3]={0,1,2};shuffle(b,perm,3,0x71);
    const int wv=std::min(back+5,1);
    for(int q=0;q<3;++q){
        const int cu=(q-1)*5,slot=perm[q];
        carvedWillow(b,cu,wv,g,3+slot*2);
        b.part(cu,wv+3,slot,45,0);
    }
    int ru=3,rv=back+2;
    if(!b.open(ru,rv)){ru=0;rv=back+2;}
    b.read(ru,rv,45,1);
    reeds(b,-5,wv+3,3,40);reeds(b,5,wv+3,3,41);
}
// ---- M3 The Firefly Falls: a mossy cliff against the rock, a thin fall into a lit pool, a grotto behind the water.
inline void fireflyFalls(Build &b){
    const int back=std::max(b.wall,-(b.r+2));
    const int g=b.middle(4,0,back+5);b.flatten(5,g,3,0,back+5);
    // the fall's head: out of the roof where it is low, else from under a lip of the cliff
    const int top=std::min(g+14,roofAt(b,0,back+4)-1);
    if(top<g+6){refuse(b);return;}
    // the cliff: three rows of rock against the wall, up to the roof (or a ragged crest), lower toward its ends
    for(int dv=1;dv<=3;++dv)for(int du=-5;du<=5;++du){
        const int U=du,W=back+dv;if(!b.open(U,W))continue;
        const int crest=std::min(roofAt(b,U,W)-1,g+15);
        const int ht=crest-(du*du)/(dv==3?4:8)-int(b.hash(U,W,1)%2u);
        if(ht<=g+1)continue;
        for(int h=gnd(b,U,W)+1;h<=ht;++h){
            if(dv>=2 && std::abs(du)<=1 && h<=g+3)continue;           // the grotto
            Rgb cl=b.vary(mix(b.main(),b.second(),int(b.hash(U,W*3+h,2)%12u)),U,W,h,5);unsigned char t=Rock;
            if(dv==3 && (b.hash(U,W*7+h,3)%4u)==0){cl=b.vary(moss(),U,W,h,5);t=Leaf;}
            if(dv==3 && std::abs(du)>=2 && (b.hash(U*5,W+h,4)%9u)==0){cl=flyAt(b,U,W,h);t=Glow;}
            P(b,U,W,h,cl,t);
        }
    }
    const int head=top<roofAt(b,0,back+4)-1?top-1:top;
    if(head<top)for(int du=-1;du<=1;++du){V(b,du,back+4,top,b.second(),Rock,5);if(top+1<roofAt(b,du,back+4))V(b,du,back+4,top+1,moss(),Leaf,5);}
    // the pool, and the fall from under the lip into it
    for(int dv=0;dv<=6;++dv)for(int du=-5;du<=5;++du){
        const float x=float(du)/3.9f,y=(float(dv)-3.f)/3.1f;
        if(x*x+y*y<=1.f)b.pool(du,back+4+dv,g,2);
    }
    for(int du=-1;du<=1;++du)for(int h=g+1;h<=head;++h)P(b,du,back+4,h,rgb(118,170,180),Water);
    // the rim: mossy stones, lit reeds
    for(int dv=-1;dv<=9;++dv)for(int du=-6;du<=6;++du){
        const float x=float(du)/5.2f,y=(float(dv)-3.f)/4.4f,d=x*x+y*y;
        const int U=du,W=back+4+dv;
        if(d>1.f || b.wet(U,W) || !b.open(U,W) || dv<0)continue;
        if(b.hash(U,W,5)%3u==0)V(b,U,W,gnd(b,U,W)+1,b.second(),Rock,6);
        else if(b.hash(U,W,6)%4u==0)reed(b,U,W,2+int(b.hash(U,W,7)%3u),flyAt(b,U,W,0));
    }
    b.chest(0,back+3,1);
}
// ---- M4 The Gloam Bear's Larder (guarded): a great hollow log the bear sleeps in, its midden, a clawed snag.
inline void bearLarder(Build &b){
    const int g=b.middle(6);b.flatten(7,g,3);
    // the log along v, its mouth to the front (+v), the far end closed
    const float ch=float(g)+2.5f;
    for(int v=-6;v<=3;++v)for(int u=-3;u<=3;++u)for(int h=g;h<=g+5;++h){
        const float d=std::sqrt(float(u*u)+(float(h)-ch)*(float(h)-ch));
        if(d>2.7f)continue;
        if(d<1.6f && v>-5)continue;
        Rgb cl=b.vary(((u+v)&1)?bark():shade(bark(),-10),u,v,h,5);unsigned char t=Wood;
        if(h>=g+4 && (b.hash(u,v*3+h,1)%3u)){cl=b.vary(moss(),u,v,h,5);t=Leaf;}
        if(h>=g+4 && (b.hash(u*7,v+h,2)%13u)==0){cl=tealGlow();t=Glow;}
        if(v==3 && t==Wood)cl=b.vary(rgb(150,124,96),u,v,h,4);   // the cut face
        P(b,u,v,h,cl,t);
    }
    rod(b,-1.f,-3.f,float(g+5),-3.f,-5.f,float(g+8),.7f,barkDark(),Wood,3);
    // the midden before the mouth: bones and beetle shells
    bones(b,0,6,3.f,10,3);
    for(int k=0;k<5;++k){const int mu=int(b.hash(k,4)%7u)-3,mv=5+int(b.hash(k,5)%3u);if(spare(b,mu,mv,0) && !busy(b,mu,mv,gnd(b,mu,mv)+1,gnd(b,mu,mv)+1))P(b,mu,mv,gnd(b,mu,mv)+1,tealGlow(),Glow);}
    // a snag scored by claws
    snag(b,5,-3,8,1.f,6);
    for(int h=g+2;h<=g+5;++h)P(b,5,-2,h,(h&1)?rgb(40,36,38):rgb(150,124,96),Wood);
    b.chest(0,-3,1);
    b.guard(0,5,1);
    mound(b,-5,2,1.8f,1.3f,moss(),7);reeds(b,-5,-4,3,8);
    garden(b,8,9,0,-1,6.f);
}
// ---- M5 The Watchkeeper's Post (camp): a lamp tower on stilts, a cold fire, a bedroll, a log left open.
const wchar_t *const postTexts[]={L"Read the watch log",
    L"Another quiet night. The lamps keep the wolves off, or so I keep telling myself.",
    L"Read the carved post",
    L"Wenna's watch. The lamps drew the wolves in, not off. I've gone down to the pond for the night."};
inline void watchPost(Build &b){
    const int g=b.middle(6);b.flatten(7,g,3);
    const int room=lowRoof(b,0,-3,4)-1;
    const int deck=std::min(g+6,room-4);
    // the tower: four stilts, a plank deck with a rail, a roof of planks over it
    for(int s:{-2,2})for(int t:{-5,-1})rise(b,s,t,std::min(deck+3,room-1),plank(),Wood,4);
    for(int dv=-5;dv<=-1;++dv)for(int du=-2;du<=2;++du){
        V(b,du,dv,deck,((du+dv)&1)?plank():shade(plank(),-12),Wood,3);
        if((std::abs(du)==2 || dv==-5) && ((du+dv)&1))V(b,du,dv,deck+1,shade(plank(),-6),Wood,3);
    }
    const int lid=std::min(deck+4,room-1);
    for(int dv=-5;dv<=-1;++dv)for(int du=-2;du<=2;++du)V(b,du,dv,lid,mix(plank(),moss(),6),Wood,4);
    // a ladder up the front, a beam out and a lantern hanging from it
    for(int h=g+1;h<deck;++h)V(b,0,0,h,(h&1)?plank():shade(plank(),-20),Wood,2);
    for(int du=3;du<=3;++du)V(b,du,-1,deck,plank(),Wood,3);
    P(b,3,-1,deck-1,rope(),Built);P(b,3,-1,deck-2,b.dark(),Built);P(b,3,-1,deck-3,fly(b),Glow);P(b,3,-1,deck-4,b.dark(),Built);
    // the cold fire ring, a bedroll, crates
    for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du){
        if(!du && !dv){inlay(b,-4,3,rgb(60,56,54),Built,4);continue;}
        V(b,-4+du,3+dv,gnd(b,-4+du,3+dv)+1,b.second(),Rock,6);
    }
    V(b,-4,3,gnd(b,-4,3)+1,barkDark(),Wood,3);
    for(int dv=0;dv<=2;++dv)V(b,4,2+dv,gnd(b,4,2+dv)+1,dv==0?pale():cloth(),Built,5);
    for(int dv=0;dv<=1;++dv)for(int du=0;du<=1;++du)rise(b,-5+du,-3+dv,gnd(b,-5,-3)+2,plank(),Wood,5);
    rise(b,-5,-1,gnd(b,-5,-1)+1,plank(),Wood,5);
    b.read(-2,4,30,0);
    b.read(2,0,45,2);
    b.chest(4,-1,0);
    reeds(b,5,5,3,9);bloom(b,-6,5,2,petal(),fly(b));
    garden(b,8,10,0,0,6.5f);
}
// ---- M6 The Lantern Toad Pond: a lily pond, a mossy stone toad with a lit throat, reeds round its banks.
inline void toadPond(Build &b){
    const int g=b.middle(6);b.flatten(7,g,3);
    // the pond, a little uneven
    for(int dv=-5;dv<=6;++dv)for(int du=-6;du<=6;++du){
        const float wob=.6f*std::sin(float(du)*1.3f+float(dv)*.7f);
        if(std::sqrt(float(du*du)+float((dv-1)*(dv-1))*1.2f)+wob<=4.3f)b.pool(du,dv,g,2);
    }
    // lily pads on stems from the bottom, some with a lit bud
    for(int k=0;k<6;++k){
        const int lu=int(b.hash(k,1)%7u)-3,lv=1+int(b.hash(k,2)%5u)-2;
        if(!b.wet(lu,lv))continue;
        col(b,lu,lv,g-1,g-1,stem(),Leaf,4);
        for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)if((!du || !dv) && b.wet(lu+du,lv+dv) && ((du+dv+k)&3)!=0)V(b,lu+du,lv+dv,g,leafLit(),Leaf,5);
        if(k%2==0)P(b,lu,lv,g+1,k%4?tealGlow():fly(b),Glow);
    }
    // the toad on its rock at the back, facing the pond
    const int tv=-6,tg=gnd(b,0,tv);
    ell(b,0.f,float(tv),float(tg),2.6f,2.f,1.6f,[&](int u,int v,int h,float,Rgb &cl,unsigned char &t){
        if(h<tg)return false;cl=b.vary(b.second(),u,v,h,6);t=Rock;return true;});
    ell(b,0.f,float(tv),float(tg+3),2.1f,1.7f,1.6f,[&](int u,int v,int h,float,Rgb &cl,unsigned char &t){
        if(h<tg+2)return false;cl=b.vary(mix(moss(),b.accent(),6),u,v,h,5);t=Built;return true;});
    for(int s:{-1,1}){V(b,s,tv+1,tg+5,b.accent(),Built,3);P(b,s,tv+2,tg+4,rgb(40,44,40),Built);}
    P(b,0,tv+2,tg+2,fly(b),Glow);P(b,0,tv+2,tg+3,mix(fly(b),tealGlow(),6),Glow);
    P(b,-1,tv,tg+5,pale(),Built);P(b,0,tv,tg+5,pale(),Built);P(b,1,tv,tg+5,pale(),Built);
    P(b,-1,tv,tg+6,pale(),Built);P(b,1,tv,tg+6,pale(),Built);
    b.scenery(-3,-3,45);
    b.chest(3,-4,0);
    // reeds round the banks
    for(int dv=-6;dv<=7;++dv)for(int du=-7;du<=7;++du){
        const float d=std::sqrt(float(du*du)+float((dv-1)*(dv-1))*1.2f);
        if(d<4.6f || d>6.f || b.wet(du,dv) || !spare(b,du,dv,0) || (b.hash(du,dv,9)%3u))continue;
        if(busy(b,du,dv,gnd(b,du,dv)+1,gnd(b,du,dv)+2))continue;
        reed(b,du,dv,2+int(b.hash(du,dv,10)%3u),flyAt(b,du,dv,1));
    }
}
// ---- M7 The Moon Pool: a round pool rimmed in pale stone, a crescent of stone over it lit like the moon.
const wchar_t *const moonTexts[]={L"Read the rim carving",
    L"When the stone moon shines on the water, the wolves stop howling to look at it."};
inline void moonPool(Build &b){
    const int g=b.middle(6);b.flatten(7,g,3);
    for(int dv=-5;dv<=5;++dv)for(int du=-5;du<=5;++du){
        const float d=std::sqrt(float(du*du+dv*dv));
        if(d<=3.5f)b.pool(du,dv,g,2);
        else if(d<=4.7f){P(b,du,dv,g,b.vary(pale(),du,dv,g,4));if(((du+dv)&1) && std::abs(du)<4)V(b,du,dv,g+1,pale(),Built,4);}
    }
    // the crescent: an outer arc, an inner one set higher, the moon between; it stands on two pale feet
    const float oc=float(g)+1.f;
    for(int du=-6;du<=6;++du)for(int h=g+1;h<=g+8;++h){
        const float x=float(du),z=float(h)-oc;
        const bool outer=x*x+z*z<=6.4f*6.4f,inner=x*x+(z+1.7f)*(z+1.7f)<=5.3f*5.3f;
        if(!outer || inner)continue;
        const bool lit=x*x+z*z<=5.8f*5.8f && z>2.f;
        for(int dv=-1;dv<=0;++dv){
            if(lit && dv==0)P(b,du,dv,h,moonGlow(),Glow);else V(b,du,dv,h,pale(),Built,4);
        }
    }
    for(int s:{-6,6})for(int dv=-1;dv<=0;++dv)rise(b,s,dv,g+1,pale(),Built,4);
    // blooms round it
    for(int k=0;k<8;++k){
        const float an=float(k)*.7854f+.39f;const int bu=int(std::lround(std::cos(an)*6.f)),bv=int(std::lround(std::sin(an)*6.f));
        if(b.open(bu,bv) && !b.wet(bu,bv) && !busy(b,bu,bv,gnd(b,bu,bv)+1,gnd(b,bu,bv)+3))bloom(b,bu,bv,2+k%2,k&1?petalLit():petal(),moonGlow());
    }
    b.read(-2,5,45,0);
    b.chest(3,-5,0);
    garden(b,8,11,0,0,7.f);
}

// ==================================================================================================== SMALL
// ---- S1 The Moth Shrine: a niche in the rock, a carved moth with lit wing-eyes.
inline void mothShrine(Build &b){
    const int g=b.middle(3);b.flatten(3,g,3);
    const int back=std::max(b.wall,-(b.r+1));
    for(int v=-1;v>=back-2;--v)for(int u=-4;u<=4;++u)if(!b.open(u,v) || v<=back)b.dig(u,v,g,g+11);
    const int mv=back-1;
    for(int u=-1;u<=1;++u)V(b,u,mv,g+1,mix(b.main(),pale(),4),Built,3);
    mothStatue(b,0,mv,g);
    for(int s:{-3,3})reed(b,s,-1,3,s<0?tealGlow():fly(b));
    b.scenery(0,0,45);
}
// ---- S2 The Lost Lamplighter: bones by a dark lantern and its pole, moss creeping over them.
const wchar_t *const lostTexts[]={L"Read the lamplighter's note",
    L"The wolves followed my light all the way from the post. If I put it out, maybe they will lose me."};
inline void lostLamp(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    skeleton(b,0,0,1);
    for(int du=-3;du<=1;++du)V(b,du,2,gnd(b,du,2)+1,plank(),Wood,3);
    P(b,2,2,gnd(b,2,2)+1,b.dark(),Built);P(b,2,2,gnd(b,2,2)+2,mix(b.dark(),pale(),6),Built);
    P(b,3,1,gnd(b,3,1)+1,mix(pale(),tealGlow(),4),Built);
    for(int dv=-1;dv<=1;++dv)for(int du=-2;du<=0;++du)if((du+dv)&1)inlay(b,du,dv,moss(),Leaf,5);
    reeds(b,-2,-3,3,5);bloom(b,3,-2,2,petal(),fly(b));
    b.read(1,-1,44,0);
    b.chest(-2,-1,0);
}
// ---- S3 The Moonbloom: one giant night flower, its heart lit, buds round its foot.
inline void moonbloom(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int top=std::min(g+7,roofAt(b,0,0)-4);
    if(top<g+4)return;
    col(b,0,0,g+1,top-1,stem(),Leaf,4);col(b,1,0,g+1,g+2,stem(),Leaf,4);
    rod(b,0.f,0.f,float(g+2),3.f,1.f,float(g+3),.6f,leaf(),Leaf,4);
    rod(b,0.f,0.f,float(g+3),-3.f,-1.f,float(g+5),.6f,leafLit(),Leaf,4);
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){
        const float d=std::sqrt(float(du*du+dv*dv));
        const bool spoke=std::abs(du)<=1 || std::abs(dv)<=1 || std::abs(du)==std::abs(dv);
        if(d<=1.5f){V(b,du,dv,top,petal(),Leaf,5);P(b,du,dv,top+1,d<.5f?fly(b):tealGlow(),Glow);}
        else if(d<=2.5f){V(b,du,dv,top+1,petal(),Leaf,5);}
        else if(d<=3.3f && spoke){V(b,du,dv,top+1,petal(),Leaf,5);V(b,du,dv,top+2,petalLit(),Leaf,5);}
    }
    for(int k=0;k<4;++k){const float an=float(k)*1.5708f+.8f;bloom(b,int(std::lround(std::cos(an)*3.f)),int(std::lround(std::sin(an)*3.f)),2,petalLit(),tealGlow());}
    P(b,2,-2,gnd(b,2,-2)+1,petalLit(),Leaf);P(b,-2,2,gnd(b,-2,2)+1,petal(),Leaf);
}
// ---- S4 The Howling Mural: a stone panel against the rock, a wolf howling at a lit moon under willow fronds.
inline void howlMural(Build &b){
    const int back=std::max(b.wall,-b.r);
    const int g=b.middle(3,0,back+3);b.flatten(3,g,2,0,back+3);
    for(int v=back;v<=back+1;++v)for(int u=-5;u<=5;++u){
        if(!b.open(u,v))b.dig(u,v,g,g+11);
        col(b,u,v,gnd(b,u,v)+1,g,b.dark(),Built,3);
    }
    // the picture, read from the front: column 0 is at +u (the viewer's left), row 0 at the top
    static const char *const art[9]={
        "BBBBBBBBBBB",
        "B.MM....ffB",
        "BMMMM.w..fB",
        "BMMMM.ww..B",
        "B.MM...ww.B",
        "B......wwwB",
        "B.L...wwwwB",
        "BgLggw.wgwB",
        "BBBBBBBBBBB"};
    for(int row=0;row<9;++row)for(int c=0;c<11;++c){
        const int u=5-c,h=g+9-row;
        V(b,u,back,h,b.main(),Built,4);
        Rgb cl=b.vary(mix(b.main(),b.second(),10),u,back+1,h,3);unsigned char t=Built;
        switch(art[row][c]){
        case 'B':cl=b.vary(b.dark(),u,back+1,h,3);break;
        case 'M':cl=moonGlow();t=Glow;break;
        case 'w':cl=b.vary(fur(),u,back+1,h,4);break;
        case 'f':cl=leafLit();break;
        case 'g':cl=b.vary(b.accent(),u,back+1,h,4);break;
        case 'L':cl=row==6?fly(b):plank();t=row==6?Glow:Built;break;
        default:break;
        }
        P(b,u,back+1,h,cl,t);
    }
    for(int u=-5;u<=5;++u)if(b.hash(u,3)%3u)V(b,u,back+1,g+10,moss(),Leaf,5);
    reeds(b,-5,back+3,3,3);reeds(b,5,back+3,3,4);
    b.scenery(0,back+4,45);
}
// ---- S5 The Sealed Hollow (seam): a room behind crumbling rock, lit roots hanging, a hoard.
// (A FitWall site that digs its own room: the neck through the rock is the bomb-only seam.)
inline void sealedHollow(Build &b){
    const int back=std::max(b.wall,-(b.r+2));
    const int g=b.middle(2,0,back+2);b.flatten(2,g,2,0,back+2);
    // the neck, dug from the rock face inward, then the room behind it (each cell takes its roof from beside it)
    for(int v=back;v>=back-1;--v)b.dig(0,v,g,g+5);
    const int cv=back-4,R=3;
    for(int v=back-2;v>=cv-R;--v)for(int u=-R;u<=R;++u)if(u*u+(v-cv)*(v-cv)<=R*R-1 || (u==0 && v>cv))b.dig(u,v,g,g+6);
    b.seam(0,back);
    // a heap of fallen stone at the seam's foot outside, moss on the room's floor
    for(int u=-1;u<=1;u+=2)if(b.open(u,back+1))V(b,u,back+1,gnd(b,u,back+1)+1,b.second(),Rock,6);
    for(int v=cv-R;v<=cv+R;++v)for(int u=-R;u<=R;++u)if(u*u+(v-cv)*(v-cv)<=R*R-1 && (b.hash(u,v,1)%3u))inlay(b,u,v,moss(),Leaf,5);
    // roots through the roof, lit at their tips
    for(int k=0;k<5;++k){
        const float an=float(k)*1.2566f+.3f;const int u=int(std::lround(std::cos(an)*2.f)),v=cv+int(std::lround(std::sin(an)*2.f));
        const int top=roofAt(b,u,v)-1;
        V(b,u,v,top,bark(),Wood,4);
        P(b,u,v,top-1,k&1?tealGlow():fly(b),Glow);
    }
    P(b,-2,cv-1,g+1,stem(),Leaf);P(b,-2,cv-1,g+2,tealGlow(),Glow);
    b.chest(0,cv-1,2);
}
// ---- S6 The Mossbed Hollow: a deep moss bed by a fallen log, lit reeds, a place to rest.
inline void mossBed(Build &b){
    const int g=b.middle(3);b.flatten(4,g,2);
    for(int du=-3;du<=3;++du)for(int dv=-3;dv<=-2;++dv)for(int h=g+1;h<=g+2;++h){
        if(std::abs(du)==3 && h==g+2)continue;
        const bool top=h==g+2 && (b.hash(du,dv,1)%2u);
        V(b,du,dv,h,top?moss():(du==3||du==-3)?rgb(150,124,96):bark(),top?Leaf:Wood,4);
    }
    P(b,-1,-2,g+3,fly(b),Glow);P(b,2,-3,g+3,tealGlow(),Glow);
    for(int dv=-1;dv<=2;++dv)for(int du=-2;du<=2;++du){
        const float d=std::sqrt(float(du*du)+float(dv*dv-dv));
        if(d<=1.2f)inlay(b,du,dv,leafLit(),Leaf,5);else if(d<=2.6f)V(b,du,dv,gnd(b,du,dv)+1,moss(),Leaf,5);
    }
    reeds(b,-3,1,4,2);reeds(b,3,2,3,3);
    b.scenery(0,0,69);
}
// ---- S7 The Whispering Stump: a domed room in the rock, a hollow stump lit inside, roots hanging round it.
inline void echoStump(Build &b){
    const int back=std::max(b.wall,-(b.r+2));
    const int g=b.middle(2,0,back+2);b.flatten(2,g,2,0,back+2);
    // a short neck, then the dome behind it
    for(int v=back;v>=back-1;--v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+5);
    const int cv=back-5,R=4;
    for(int v=back-2;v>=cv-R;--v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+(v-cv)*(v-cv)));if(d>float(R)+.5f)continue;
        b.dig(u,v,g,g+6+int(std::lround((float(R)-d)*.8f)));
    }
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){
        const float d=std::sqrt(float(du*du+dv*dv));if(d>2.5f || d<1.4f)continue;
        const int U=du,W=cv-1+dv,ct=g+3+int(b.hash(U,W,1)%2u);
        for(int h=g;h<=ct;++h){
            const bool lit=d<1.9f && h==g+1;
            if(lit)P(b,U,W,h,tealGlow(),Glow);else V(b,U,W,h,((U+W)&1)?barkDark():bark(),Wood,5);
        }
    }
    for(int k=0;k<6;++k){
        const float an=float(k)*1.0472f+.5f;const int u=int(std::lround(std::cos(an)*3.2f)),v=cv+int(std::lround(std::sin(an)*3.2f));
        if(v>=cv+3 && std::abs(u)<=1)continue;
        const int top=roofAt(b,u,v)-1,len=1+int(b.hash(k,3)%2u);
        for(int h=top-len;h<=top;++h)V(b,u,v,h,bark(),Wood,4);
        if(k%2==0)P(b,u,v,top-len-1,k%4?fly(b):tealGlow(),Glow);
    }
    for(int v=cv-R;v<=cv+R;++v)for(int u=-R;u<=R;++u)if(u*u+(v-cv)*(v-cv)<=R*R && (b.hash(u,v,4)%4u)==0)inlay(b,u,v,moss(),Leaf,5);
    reeds(b,-2,back+2,2,5);reeds(b,2,back+2,2,6);
    b.scenery(0,cv+2,45);
}
// ---- S8 The Wolf Cairn: a cairn of stones crowned with a wolf's skull, lit berries left at its foot.
const wchar_t *const cairnTexts[]={L"Read the scratched stone",
    L"Here lies Greymane, who kept this glade. Leave her the first glowberries of the year."};
inline void wolfCairn(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const float rads[4]={2.2f,1.6f,1.1f,.4f};
    for(int k=0;k<4;++k){
        const int R=int(std::ceil(rads[k]));
        for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){
            if(float(du*du+dv*dv)>rads[k]*rads[k]+.3f)continue;
            if(k==0)rise(b,du,dv,g+1,b.second(),Rock,8);
            else V(b,du,dv,g+1+k,mix(b.main(),b.second(),int(b.hash(du,dv,k)%14u)),Rock,8);
        }
    }
    // the skull on top, its muzzle to the front
    V(b,0,0,g+5,bone(),Built,4);V(b,0,1,g+5,bone(),Built,4);P(b,0,2,g+5,shade(bone(),-20),Built);
    V(b,0,0,g+6,bone(),Built,4);P(b,-1,0,g+6,shade(bone(),-10),Built);P(b,1,0,g+6,shade(bone(),-10),Built);
    P(b,-1,0,g+7,bone(),Built);P(b,1,0,g+7,bone(),Built);
    // glowberries and lichen at its foot
    for(int k=0;k<6;++k){const float an=float(k)*1.0472f+.3f;const int u=int(std::lround(std::cos(an)*3.f)),v=int(std::lround(std::sin(an)*3.f));
        if(k%2==0)P(b,u,v,gnd(b,u,v)+1,k%4?fly(b):tealGlow(),Glow);else inlay(b,u,v,moss(),Leaf,5);}
    b.read(-2,2,45,0);
    b.chest(2,2,0);
}
}   // namespace firefly
constexpr Def fireflySet[]={
    // ---- large: whole regions
    {"firefly.motherwillow",L"The Mother Willow","A willow older than the hollow itself, its strands hung with lantern fruit.",
     Large,FitRegion,34,14,8,0,&firefly::motherWillow,{},nullptr},
    {"firefly.lampruin",L"The Lamplighters' Ruin","The walled court where the lamplighters once woke the moon stones every night.",
     Large,FitRegion,34,10,7,0,&firefly::lampRuin,
     {PuzzleOrder,4,"0123",0,L"The stones go dark again. The moon never grows that way.",L"The moon stands full, and stone grinds open at the back of the court."},
     firefly::ruinTexts},
    {"firefly.enthollow",L"The Glowbark Hollow","A ring of dead glowbark round the clearing where the old ent sleeps standing up.",
     Large,FitRegion,36,12,5,1,&firefly::entHollow,{},firefly::entTexts},
    {"firefly.moonden",L"The Moonfur Den","Rock dens round a howling stone, where the white alpha keeps its pack.",
     Large,FitRegion,34,12,7,0,&firefly::moonDen,{},firefly::denTexts},
    {"firefly.sanctuary",L"The Menders' Sanctuary","A hidden glade where the mender moths watch over a still moon pool.",
     Large,FitRegion,34,12,6,0,&firefly::sanctuary,{},firefly::sanctTexts},
    // ---- medium: set pieces
    {"firefly.lanternring",L"The Ring of Lantern Stones","Standing stones round an old dolmen that opens only when all of them burn together.",
     Medium,FitFloor,8,9,10,0,&firefly::lanternRing,
     {PuzzleTimed,5,nullptr,25,L"The first stones gutter out before the last one catches.",L"Every stone burns at once, and the dolmen's front slab sinks into the ground."},
     firefly::ringTexts},
    {"firefly.willowgate",L"The Willow Gate","Three carved willows stand before a gate that remembers the order they were planted in.",
     Medium,FitWall,7,9,10,0,&firefly::willowGate,
     {PuzzleOrder,3,"012",0,L"The gate stays shut. The willows were never planted in that order.",L"The gate's stones slide apart like parting fronds."},
     firefly::gateTexts},
    {"firefly.falls",L"The Firefly Falls","A thin fall drops from a mossy cliff into a pool where fireflies cling to the wet rock.",
     Medium,FitWall,7,10,9,0,&firefly::fireflyFalls,{},nullptr},
    {"firefly.bearlarder",L"The Gloam Bear's Larder","A gloam bear sleeps in a hollow log on top of everything it has dragged home.",
     Medium,FitFloor,8,8,9,0,&firefly::bearLarder,{},nullptr},
    {"firefly.watchpost",L"The Watchkeeper's Post","An abandoned lamp tower where a watchkeeper once kept the wolves at bay.",
     Medium,FitFloor,8,11,9,0,&firefly::watchPost,{},firefly::postTexts},
    {"firefly.toadpond",L"The Lantern Toad Pond","A lily pond where lantern toads sing round a carved stone toad.",
     Medium,FitWater,8,9,10,0,&firefly::toadPond,{},nullptr},
    {"firefly.moonpool",L"The Moon Pool","A round pool under a stone crescent that shines like the moon on its water.",
     Medium,FitFloor,8,11,9,0,&firefly::moonPool,{},firefly::moonTexts},
    // ---- small: discoveries
    {"firefly.mothshrine",L"The Moth Shrine","A carved moth with glowing wing spots sits in a niche in the rock.",
     Small,FitWall,4,10,10,0,&firefly::mothShrine,{},nullptr},
    {"firefly.lostlamp",L"The Lost Lamplighter","A lamplighter who put out her light to hide from the wolves lies where she fell.",
     Small,FitFloor,3,5,10,0,&firefly::lostLamp,{},firefly::lostTexts},
    {"firefly.moonbloom",L"The Moonbloom","A night flower taller than a traveler opens its glowing heart in the dark.",
     Small,FitFloor,4,10,10,0,&firefly::moonbloom,{},nullptr},
    {"firefly.howlmural",L"The Howling Mural","A stone panel shows a wolf howling at a lit moon beneath the willows.",
     Small,FitWall,6,11,9,0,&firefly::howlMural,{},nullptr},
    {"firefly.sealedhollow",L"The Sealed Hollow","A root-lit hollow hides behind crumbling rock.",
     Small,FitWall,3,6,7,0,&firefly::sealedHollow,{},nullptr},
    {"firefly.mossbed",L"The Mossbed Hollow","A deep bed of warm moss beside a fallen log, a good place to rest.",
     Small,FitFloor,4,6,10,0,&firefly::mossBed,{},nullptr},
    {"firefly.echostump",L"The Whispering Stump","A hollow stump in a domed room answers every breath a moment late.",
     Small,FitWall,3,7,8,0,&firefly::echoStump,{},nullptr},
    {"firefly.wolfcairn",L"The Wolf Cairn","A cairn crowned with a wolf's skull marks the grave of an old glade-keeper.",
     Small,FitFloor,3,7,10,0,&firefly::wolfCairn,{},firefly::cairnTexts},
};
inline Set setFirefly(){return {fireflySet,int(sizeof(fireflySet)/sizeof(*fireflySet))};}
