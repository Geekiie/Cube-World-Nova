// 2.2.224 points of interest, CONTENT A: Mudroot Burrows (look 12). Broad mud-burrow halls under hanging roots,
// wallows and dens of burrowing beasts; dim brown. notes2222x\poi-a.md section 3.
namespace mudroot {
using namespace content_a;
inline Rgb mud(){return rgb(74,58,42);}
inline Rgb mudW(){return rgb(56,44,32);}
inline Rgb mudL(){return rgb(112,92,66);}
inline Rgb root(){return rgb(108,82,56);}
inline Rgb rootD(){return rgb(84,62,42);}
inline Rgb clay(){return rgb(220,210,188);}
// roots hanging from the roof over a disc: one in `every` cells, wandering a little as they hang
inline void hangRoots(K &k,int u0,int v0,int rad,int every,int len,bool tips=false) {
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
        if(du*du+dv*dv>rad*rad)continue;const int u=u0+du,v=v0+dv;
        if(!k.b.open(u,v) || k.hs(u,v,0x52)%unsigned(every))continue;
        const int top=k.rf(u,v),g=k.gr(u,v);
        const int n=std::min(int(k.hs(u,v,0x53)%unsigned(len))+2,top-g-4);
        int cu=u,cv=v;
        for(int t=1;t<=n;++t){if(t%4==0){cu+=int(k.hs(u,v,t)%3u)-1;}k.put(cu,cv,top-t,k.b.vary(t%3?root():rootD(),cu,cv,t,5),Wood);}
        if(tips && n>1)k.glow(cu,cv,top-n-1,k.b.shine());
    }
}
// a wet mud floor over a disc: the ground a block lower, puddles in the hollows
inline void wallow(K &k,int u0,int v0,float ra,float rb,int g,int seed) {
    const int A=int(ra)+1,B=int(rb)+1;
    for(int dv=-B;dv<=B;++dv)for(int du=-A;du<=A;++du){
        const float x=float(du)/ra,y=float(dv)/rb;const float d=x*x+y*y;if(d>1.f)continue;
        const int U=u0+du,V=v0+dv;if(!k.ok(U,V))continue;
        const int lvl=std::min(k.gr(U,V),g-1-(d<.4f?1:0));
        if(k.hs(U,V,seed)%5u==0)k.b.pool(U,V,lvl+1,1);
        else {k.b.level(U,V,lvl);k.put(U,V,lvl,k.b.vary(d<.6f?mudW():mud(),U,V,lvl,4));}
    }
}
// ---- L1 The Great Wallow (arena: the Wallow Sow)
inline void greatWallow(Build &b) {
    K k(b);
    int u=0,v=0,rad=13;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.middle(rad,u,v);
    wallow(k,u,v,float(rad)+1.f,float(rad)-1.f,g,0x11);
    // mud mounds round its rim, the root mound with the prize in the middle
    for(int q=0;q<7;++q){const float a=float(q)*.9f;const int pu=u+int(std::lround(std::cos(a)*float(rad+2))),pv=v+int(std::lround(std::sin(a)*float(rad)));
        if(k.ok(pu,pv))k.blobC(float(pu),float(pv),float(k.gr(pu,pv)),2.5f,2.2f,2.f,mudL(),Rock,6);}
    k.blobC(float(u),float(v-2),float(g-1),3.f,3.f,2.4f,mud(),Rock,5);
    for(int t=0;t<6;++t)k.line(float(u),float(v-2),float(g+1),float(u)+std::cos(float(t))*4.f,float(v-2)+std::sin(float(t))*4.f,float(g-1),.6f,root(),Wood);
    b.chest(u,v-2,2,0,g+2);
    b.guard(u+4,v+3,2);
    b.guard(u-6,v+4,0);
    hangRoots(k,u,v,rad+4,3,10);
}
// ---- L2 The Upside-down Forest: a surface tree's roots hanging as a forest, the taproot down into a pool
inline void upsideDownForest(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int g=k.middle(4,u,v);
    k.pool(u,v,4.5f,g,3,mudL(),0);
    const int top=k.rf(u,v);
    // the taproot: thick at the roof, thinning to a point in the pool
    for(int h=g-1;h<top;++h){const float t=float(h-g+1)/float(std::max(1,top-g+1));const float r=.8f+3.2f*t*t;
        const int R=int(std::ceil(r));
        for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du)if(float(du*du+dv*dv)<=r*r+.2f)k.put(u+du,v+dv,h,b.vary(((h+du)%5)?root():rootD(),u+du,v+dv,h,5),Wood);}
    // great roots spreading under the roof, dropping rootlets with pale tips
    for(int q=0;q<7;++q){const float a=float(q)*.9f+.3f;const float L=float(rad+6+int(k.hs(q)%6u));
        const float eu=float(u)+std::cos(a)*L,ev=float(v)+std::sin(a)*L;
        const int et=k.rf(int(eu),int(ev));const int ht=et>-999?et-2:top-2;
        k.line(float(u),float(v),float(top-2),eu,ev,float(ht),1.3f,root(),Wood);
        for(int s=2;s<int(L);s+=3){const int su=u+int(std::lround(std::cos(a)*float(s))),sv=v+int(std::lround(std::sin(a)*float(s)));
            const int st=k.rf(su,sv);if(st<=-999)continue;const int n=4+int(k.hs(q,s)%9u);
            for(int t=2;t<n && st-t>k.gr(su,sv)+3;++t)k.put(su,sv,st-t,b.vary(root(),su,sv,t,5),Wood);
            if(st-n>k.gr(su,sv)+3)k.glow(su,sv,st-n,b.shine());}}
    hangRoots(k,u,v,rad+10,4,12,true);
}
// ---- L3 Gnobold Mudtown
inline void hut(K &k,int u,int v,float r,int g) {
    k.blob(float(u),float(v),float(g),r,r,r*.9f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        if(H<=g)return false;
        const float x=float(U-u)/r,y=float(V-v)/r,z=float(H-g)/(r*.9f);
        if(x*x+y*y+z*z<.62f)return false;                       // hollow
        if(V>v && std::abs(U-u)<=1 && H<=g+3)return false;      // the round door at the front
        c=k.b.vary(((H+U)%4)?mudL():mud(),U,V,H,5);t=Built;return true;});
}
inline void mudtown(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,4);
    const float hr[5]={5.f,3.6f,3.8f,3.4f,4.f};
    const int hu[5]={0,-8,8,-6,7},hv[5]={-7,-2,-1,6,6};
    for(int q=0;q<5;++q)if(k.clearDisc(u+hu[q],v+hv[q],int(hr[q]),6))hut(k,u+hu[q],v+hv[q],hr[q],k.gr(u+hu[q],v+hv[q]));
    // the fire in the middle, drying racks with root bundles, a lookout stump
    k.ring(u,v+1,1.f,1.7f,g+1,g+1,rgb(90,84,78),Built,4);k.glow(u,v+1,g+1,rgb(255,140,60));
    for(int s:{-1,1}){const int ru=u+s*3,rv=v+4;k.col(ru-1,rv,g+1,g+4,rootD(),Wood,0);k.col(ru+1,rv,g+1,g+4,rootD(),Wood,0);
        k.put(ru,rv,g+4,rootD(),Wood);k.put(ru-1,rv,g+3,root(),Wood);k.put(ru+1,rv,g+3,root(),Wood);k.put(ru,rv,g+3,rgb(140,120,70),Leaf);}
    k.pilGround(u+11,v-8,g+8,1.5f,rootD(),Wood,4);k.disc(u+11,v-8,2.5f,g+9,root(),Wood);
    b.chest(u,v-9,1,0);
    b.scenery(u+2,v+1,46);
    b.guard(u-4,v+2,0);
    b.guard(u+5,v-4,0);
    hangRoots(k,u,v,rad+6,5,8);
}
// ---- L4 The Root Locks (puzzle: break the root plugs in the order of their painted rings, one to three)
const wchar_t *const locksTexts[]={L"Break the root plug",L"Read the clay mural",L"A mole painted in white clay, gnawing at roots. The root it bites first has one ring round it."};
inline void rootLocks(Build &b) {
    K k(b);
    int u=0,v=0,rad=9;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,4);
    // the store: a mud-walled room with a turf roof; its front a wall of packed mud with three root plugs
    k.walls(u-6,v-8,u+6,v-1,g+1,g+6,mud());
    k.box(u-7,v-9,u+7,v,g+7,g+7,mudL());
    for(int q=0;q<3;++q){
        const int pu=u-4+q*4;
        for(int dh=-1;dh<=1;++dh)for(int da=-1;da<=1;++da)if(da*da+dh*dh<=1)k.put(pu+da,v-1,g+3+dh,root(),Wood);
    }
    const int turn=int(b.hash(4)%3u);
    for(int q=0;q<3;++q){const int pu=u-4+q*4,slot=(q+turn)%3;
        for(int n=0;n<=slot;++n)k.put(pu-1+n,v-1,g+5,clay());   // the painted rings, counted on the mud over each plug
        b.part(pu,v+1,slot,45,0,g+1);}
    // the door: the middle of the front gives way when the locks are open
    for(int h=g+1;h<=g+2;++h){b.door(u-1,v-1,h,mud());b.door(u+1,v-1,h,mud());}
    b.door(u,v-1,g+1,rootD());b.door(u,v-1,g+2,rootD());
    b.chest(u,v-5,2,Locked,g+1);
    k.crate(u-4,v-6,g+1);k.barrel(u+3,v-6,g+1);
    // the mural on a mud slab beside it
    k.box(u+8,v-3,u+8,v-1,g+1,g+5,mud());
    for(int h=g+2;h<=g+4;++h)k.put(u+8,v-2+((h&1)?0:1),h,clay());
    b.read(u+8,v,45,1,g+1);
}
// ---- L5 The Mudback Spiral (a burrow winding down to the Mudback Brute's den)
inline void mudbackSpiral(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int g=k.middle(rad,u,v);
    // a bowl sunk round a spiral: the floor falls a block for every two outward and drops along the turn
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
        const float d=std::sqrt(float(du*du+dv*dv));if(d>float(rad))continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const float a=std::atan2(float(dv),float(du))+3.14159f;
        const int depth=int((float(rad)-d)*.8f+a*.6f);
        const int lvl=std::min(k.gr(U,V),g-depth);
        b.level(U,V,lvl);k.put(U,V,lvl,b.vary(((int(d)+int(a*2.f))%3)?mud():mudW(),U,V,lvl,4));
        // the spiral's wall between turns
        const float spiral=std::fmod(d+a*1.6f,5.f);
        if(spiral<.9f && d>3.f && d<float(rad)-1.f)k.col(U,V,lvl+1,lvl+2,mudL(),Built,4);
    }
    const int bot=k.gr(u,v);
    k.bones(u-1,v+1,bot+1,8);
    b.chest(u+1,v-1,2,0,bot+1);
    b.guard(u,v,1);
    b.guard(u+5,v+4,0);
    hangRoots(k,u,v,rad+3,6,8);
}
// ---- M6 The Toad Circle
inline void toadCircle(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    for(int q=0;q<8;++q){const float a=float(q)*.785f;const int pu=int(std::lround(std::cos(a)*5.f)),pv=int(std::lround(std::sin(a)*5.f));
        k.shroom(pu,pv,1+int(k.hs(q)%2u),1.f+float(k.hs(q,1)%2u)*.5f,rgb(210,196,170),rgb(150,96,60));}
    k.blobC(0.f,-1.f,float(g+2),2.2f,1.8f,1.6f,rgb(96,108,62),Built,5);
    k.blobC(0.f,0.f,float(g+3),1.4f,1.2f,1.f,rgb(106,118,70),Built,5);
    k.put(-1,1,g+4,rgb(230,220,120));k.put(1,1,g+4,rgb(230,220,120));
    k.pool(0,2,1.2f,g,1,mud(),0);
    b.scenery(0,3,45);
    b.chest(0,-4,1,0);
    b.guard(3,3,0);
}
// ---- M7 The Hog Baths
inline void hogBaths(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int q=-1;q<=1;++q){const int cu=q*5;
        for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){const int d=du*du+dv*dv;if(d>10 || !k.ok(cu+du,dv))continue;
            if(d<=5)k.b.pool(cu+du,dv,g,1);else {b.level(cu+du,dv,g);k.put(cu+du,dv,g,b.vary(mudW(),cu+du,dv,g,4));k.put(cu+du,dv,g+1,b.vary(mud(),cu+du,dv,g,6));}}}
    for(int q=0;q<10;++q){const int du=int(k.hs(q)%15u)-7,dv=int(k.hs(q,1)%9u)-4;if(k.ok(du,dv)&&!b.wet(du,dv))k.inlay(du,dv,mudW());}
    b.guard(0,5,0);
}
// ---- M8 The Root Bridge
inline void rootBridge(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-b.r;dv<=b.r;++dv)for(int du=-3;du<=3;++du){if(du*du+dv*dv>b.r*b.r || !k.ok(du,dv))continue;
        const int d=g-7+std::abs(du)/2;b.level(du,dv,d);k.put(du,dv,d,b.vary(mudW(),du,dv,d,4));
        if(std::abs(du)<=1 && k.hs(du,dv,5)%3u==0)b.pool(du,dv,d+1,1);}
    k.line(-6.f,0.f,float(g),6.f,0.f,float(g),1.3f,root(),Wood);
    for(int t=-4;t<=4;t+=2){const int n=2+int(k.hs(t)%4u);for(int s=1;s<=n;++s)k.put(t,0,g-1-s,rootD(),Wood);}
    hangRoots(k,0,0,b.r,4,6);
}
// ---- M9 The Gnawer's Larder (a den dug behind the wall)
inline void gnawersLarder(Build &b) {
    K k(b);
    int g=0;const int mid=k.backRoom(4,6,1,5,2,g);if(mid<=-999)return;
    for(int q=0;q<12;++q){const int du=int(k.hs(q)%7u)-3,dv=mid+int(k.hs(q,1)%7u)-3;
        if(du*du+(dv-mid)*(dv-mid)>9)continue;
        if(q%3==0)k.line(float(du),float(dv),float(g+1),float(du+1),float(dv+1),float(g+1),.5f,root(),Wood);else k.put(du,dv,g+1,q%3==1?bone():rootD());}
    k.col(2,mid+2,g+1,g+2,rgb(60,40,30));k.put(2,mid+1,g+1,rgb(60,40,30));   // a lost boot
    k.lamp(-2,mid+2,g+1,0,rootD(),rgb(255,200,120));
    b.chest(0,mid-2,1,0);
    b.guard(0,mid,0);
}
// ---- M10 The Mudslide Seam (a room behind a seam of soft mud; a bomb opens it)
inline void mudslideSeam(Build &b) {
    K k(b);
    const int w=k.wallAt(0);if(w<=-999)return;
    int g=0;const int mid=k.backRoom(3,6,1,5,3,g);if(mid<=-999)return;
    for(int d=0;d<3;++d)for(int a=-1;a<=1;++a)b.seam(a,w-d);
    for(int a=-3;a<=3;++a){const int wa=k.wallAt(a);if(wa<=-999)continue;for(int h=g+1;h<=g+6;++h)if(k.hs(a,h,7)%3u==0)k.put(a,std::min(wa,w),h,mudW(),Rock);}
    k.blobC(1.f,float(mid),float(g),2.f,2.f,1.f,mud(),Rock,4);
    b.chest(0,mid,2,0,g+1);
}
// ---- M11 The Sunken Cart
const wchar_t *const cartTexts[]={L"Read the cart's board",L"\"Hob's turnips. Not for the market.\""};
inline void sunkenCart(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    k.box(-2,-3,2,3,g,g+2,rgb(128,96,60),Wood);
    k.box(-1,-2,1,2,g+1,g+2,rgb(96,70,44),Wood);
    for(int q=0;q<10;++q){const int du=int(k.hs(q)%3u)-1,dv=int(k.hs(q,1)%5u)-2;k.put(du,dv,g+3,q%3?rgb(236,230,220):rgb(170,90,150));}
    for(int s:{-3,3}){k.ring(s,-2,0.f,1.5f,g,g,rgb(90,70,50),Wood,0);}
    k.line(-2.f,4.f,float(g+1),-2.f,7.f,float(g),.5f,rgb(110,84,54),Wood);   // the shafts
    k.line(2.f,4.f,float(g+1),2.f,7.f,float(g),.5f,rgb(110,84,54),Wood);
    hangRoots(k,0,0,5,2,9,true);
    b.chest(0,0,1,0,g+3);
    b.read(3,2,46,0);
}
// ---- M12 The Root Swing
inline void rootSwing(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-2;dv<=2;++dv)for(int du=-b.r;du<=b.r;++du){if(du*du+dv*dv>b.r*b.r || !k.ok(du,dv))continue;
        const int d=g-8;b.level(du,dv,d);k.put(du,dv,d,mudW());}
    const int top=k.rf(0,0);
    k.line(0.f,0.f,float(top-1),0.f,-1.f,float(g+3),.5f,root(),Wood);
    k.line(0.f,0.f,float(top-1),0.f,1.f,float(g+3),.5f,root(),Wood);
    k.line(0.f,-1.f,float(g+3),0.f,1.f,float(g+3),.5f,rootD(),Wood);
    const int z=k.plinth(0,-5,1,1,mudL());
    b.chest(0,-5,1,0,z);
}
// ---- small ones
const wchar_t *const boundTexts[]={L"Read the note",L"\"The roots move when you sleep. I am sure of it now.\""};
inline void rootBound(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.skeleton(-3,0,g+1);
    for(int t=0;t<4;++t)k.line(float(-3+t*2),-2.f,float(g+1),float(-2+t*2),2.f,float(g+2),.5f,root(),Wood);
    b.read(0,2,44,0);
    b.chest(3,-1,0);
}
inline void mudIdol(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g+2),1.5f,1.3f,2.f,mudL(),Built,5);
    k.blobC(0.f,0.f,float(g+5),1.1f,1.1f,1.1f,mudL(),Built,5);
    k.put(-1,1,g+5,rgb(200,200,190));k.put(1,1,g+5,rgb(200,200,190));
}
inline void footprints(Build &b) {
    K k(b);
    for(int t=0;t<5;++t){const int pu=(t&1)?2:-2,pv=-b.r+1+t*3;
        k.inlay(pu,pv,mudW());k.inlay(pu-1,pv+1,mudW());k.inlay(pu,pv+1,mudW());k.inlay(pu+1,pv+1,mudW());k.inlay(pu,pv-1,mudW());}
}
inline void burrowMouths(Build &b) {
    K k(b);
    for(int q=0;q<9;++q){const int a=int(k.hs(q)%11u)-5;const int w=k.wallAt(a);if(w<=-999)continue;const int g=k.gr(a,w+1)>-999?k.gr(a,w+1):b.g0;
        const int h=g+1+int(k.hs(q,1)%6u);const int rr=q%3==0?1:0;
        for(int dh=-rr;dh<=rr;++dh)for(int da=-rr;da<=rr;++da)for(int d=0;d<3;++d)k.put(a+da,w-d,h+dh,{},Air);
        k.put(a,w-3,h,mudW(),Rock);}
}
inline void rootLantern(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g),2.5f,2.5f,1.5f,mudL(),Rock,5);
    const int top=k.rf(0,0);
    for(int h=top-1;h>=g+6;--h)k.put(0,0,h,root(),Wood);
    k.glow(0,0,g+5,rgb(255,200,120));k.put(0,0,g+4,rootD(),Wood);
}
inline void mudSpring(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    // Patch 712 (the player: "this square pocket with random water animations ... feels weird and out of place"): the spring
    // is one round pool in a rim of slumped mud. It was four single water blocks, each perched on its own lump.
    k.pool(0,0,2.6f,g,2,mud(),1);
    for(int q=0;q<5;++q){const float a=float(q)*1.2566f+k.fr(q)*.6f;
        k.blobC(std::cos(a)*3.4f,std::sin(a)*3.4f,float(g),1.2f,1.2f,.9f+k.fr(q,1),mudW(),Rock,4);}
}
inline void rootFace(Build &b) {
    K k(b);
    const int g=k.gr(0,0);if(g<=-999)return;
    k.toRoof(0,0,2.2f,root(),rootD(),Wood);
    k.put(-1,3,g+6,rgb(40,30,24));k.put(1,3,g+6,rgb(40,30,24));
    for(int du=-1;du<=1;++du)k.put(du,3,g+3,rgb(40,30,24));
    k.put(0,3,g+5,rootD(),Wood);k.put(0,4,g+5,rootD(),Wood);
}
inline void boneDen(Build &b) {
    K k(b);
    int g=0;const int mid=k.backRoom(3,5,1,5,2,g);if(mid<=-999)return;
    k.bones(0,mid,g+1,10);
    b.chest(0,mid-1,0);
}
}   // namespace mudroot
constexpr Def mudrootSet[]={
    {"mudroot.wallow",L"The Great Wallow","The biggest hog in the burrows has the biggest bath.",
     Large,FitRegion,24,12,10,1,&mudroot::greatWallow,{},nullptr},
    {"mudroot.forest",L"The Upside-down Forest","Somewhere far above, a tree drinks from this pool.",
     Large,FitRegion,24,14,10,0,&mudroot::upsideDownForest,{},nullptr},
    {"mudroot.mudtown",L"Gnobold Mudtown","The gnobolds build with what the burrows give them.",
     Large,FitRegion,24,10,9,0,&mudroot::mudtown,{},nullptr},
    {"mudroot.locks",L"The Root Locks","The gnobolds lock their stores with roots.",
     Large,FitRegion,24,10,9,0,&mudroot::rootLocks,
     {PuzzleOrder,3,"012",0,L"The plug splinters, and the others pull tight again.",L"The last plug gives, and the store's mud door slumps open."},mudroot::locksTexts},
    {"mudroot.spiral",L"The Mudback Spiral","The burrow winds down to whatever dug it.",
     Large,FitRegion,24,12,8,1,&mudroot::mudbackSpiral,{},nullptr},
    {"mudroot.toads",L"The Toad Circle","The toads gather here to croak at the idol.",
     Medium,FitFloor,7,8,10,0,&mudroot::toadCircle,{},nullptr},
    {"mudroot.baths",L"The Hog Baths","Warm mud, and plenty of it.",
     Medium,FitFloor,8,6,10,0,&mudroot::hogBaths,{},nullptr},
    {"mudroot.bridge",L"The Root Bridge","The root grew across before anyone needed a bridge.",
     Medium,FitFloor,7,10,9,0,&mudroot::rootBridge,{},nullptr},
    {"mudroot.larder",L"The Gnawer's Larder","Root gnawers hoard more than roots.",
     Medium,FitWall,4,7,9,0,&mudroot::gnawersLarder,{},nullptr},
    {"mudroot.seam",L"The Mudslide Seam","Behind the mud, a room the burrows forgot.",
     Medium,FitWall,4,7,8,0,&mudroot::mudslideSeam,{},nullptr},
    {"mudroot.cart",L"The Sunken Cart","A cart fell through the field above.",
     Medium,FitFloor,6,10,9,0,&mudroot::sunkenCart,{},mudroot::cartTexts},
    {"mudroot.swing",L"The Root Swing","Some gnobold's idea of fun.",
     Medium,FitFloor,7,12,8,0,&mudroot::rootSwing,{},nullptr},
    {"mudroot.bound",L"The Root-bound Traveler","The roots held on to someone.",
     Small,FitFloor,4,5,10,0,&mudroot::rootBound,{},mudroot::boundTexts},
    {"mudroot.idol",L"The Mud Idol","A gnobold's little god, made of mud.",
     Small,FitFloor,3,8,9,0,&mudroot::mudIdol,{},nullptr},
    {"mudroot.prints",L"The Fossil Footprints","Something large walked here when this was a riverbank.",
     Small,FitFloor,5,4,9,0,&mudroot::footprints,{},nullptr},
    {"mudroot.mouths",L"The Burrow Mouths","Every hole goes somewhere.",
     Small,FitWall,4,6,9,0,&mudroot::burrowMouths,{},nullptr},
    {"mudroot.lantern",L"The Root Lantern","A lamp for anyone lost in the mud.",
     Small,FitFloor,3,8,9,0,&mudroot::rootLantern,{},nullptr},
    {"mudroot.spring",L"The Mud Spring","The ground is breathing.",
     Small,FitFloor,3,4,9,0,&mudroot::mudSpring,{},nullptr},
    {"mudroot.face",L"The Carved Root","The root has a face, and it is watching.",
     Small,FitFloor,3,8,9,0,&mudroot::rootFace,{},nullptr},
    {"mudroot.den",L"The Bone Den","A den, and its leftovers.",
     Small,FitWall,3,5,9,0,&mudroot::boneDen,{},nullptr},
};
