// 2.2.224 points of interest, CONTENT A: Glowworm Grotto (look 11). Vast blue domes strung with glowworm threads over
// still pools and pale beaches; dim. notes2222x\poi-a.md section 2.
namespace glowworm {
using namespace content_a;
inline Rgb thread(){return rgb(150,178,190);}
inline Rgb bead(){return rgb(150,240,255);}
inline Rgb sand(){return rgb(196,190,166);}
inline Rgb sandD(){return rgb(170,164,140);}
inline Rgb shell(){return rgb(226,214,204);}
inline Rgb stone(){return rgb(88,100,110);}
inline Rgb stoneL(){return rgb(118,130,138);}
// glowworm threads hung from the roof over a disc: one in `every` cells, up to `len` long, a bead of light at the tip
inline void threads(K &k,int u0,int v0,int rad,int every,int len,int clear=4) {
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
        if(du*du+dv*dv>rad*rad)continue;const int u=u0+du,v=v0+dv;
        if(!k.b.open(u,v) || k.hs(u,v,0x61)%unsigned(every))continue;
        const int top=k.rf(u,v),g=k.gr(u,v);
        const int n=std::min(int(k.hs(u,v,0x62)%unsigned(len))+1,top-g-clear);
        for(int t=1;t<n;++t)k.put(u,v,top-t,thread(),Leaf);
        if(n>=1)k.glow(u,v,top-std::max(1,n),bead());
    }
}
// ---- L1 The Starless Sky: a black still lake under a roof of glowworms, a pier out to a rock in its middle
const wchar_t *const skyTexts[]={L"Read the pier stone",L"\"Rest a while.\""};
inline void starlessSky(Build &b) {
    K k(b);
    int u=0,v=0,rad=14;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.middle(rad,u,v);
    // the lake, its shore a band of dark stone
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){
        const float d=std::sqrt(float(du*du+dv*dv))+.8f*std::sin(float(du*2+dv*3)*.4f);
        const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        if(d<float(rad)-1.5f)b.pool(U,V,g,3+int(d<float(rad)*.5f));
        else if(d<float(rad)+.5f){b.level(U,V,std::min(k.gr(U,V),g));k.inlay(U,V,b.dark());}
    }
    // the rock in its middle and the pier from the front shore to it
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du)if(du*du+dv*dv<=10){const int U=u+du,V=v+dv;if(!k.b.has(U,V))continue;b.level(U,V,g-1);k.put(U,V,g,b.vary(stone(),U,V,g,5),Rock);}
    k.put(u,v,g+1,stoneL());k.put(u+1,v,g+1,stoneL());
    for(int t=3;t<=rad+1;++t){k.put(u,v+t,g,b.vary(stoneL(),u,v+t,g,3));k.put(u-1,v+t,g,b.vary(stoneL(),u-1,v+t,g,3));
        if(t%4==0){k.col(u+1,v+t,g-3,g,stone(),Built,2);k.col(u-2,v+t,g-3,g,stone(),Built,2);}}
    b.read(u,v-1,45,0,g+1);
    // the sky: the densest glowworm roof on the floor
    threads(k,u,v,rad+6,4,7);
    threads(k,u,v,rad+10,9,3);
}
// ---- L2 Bubbleclaw's Lagoon: a crescent beach round a tidal lagoon; the old crab and a clam with the prize
inline void lagoon(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.middle(rad,u,v);
    for(int dv=-rad-3;dv<=rad+3;++dv)for(int du=-rad-3;du<=rad+3;++du){
        const float d=std::sqrt(float(du*du+dv*dv));const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const float lag=std::sqrt(float(du*du+(dv-3)*(dv-3)));
        if(lag<7.5f)b.pool(U,V,g,lag<4.f?3:1);
        else if(d<float(rad)+3.f){b.level(U,V,std::min(k.gr(U,V),g+int(d/6.f)));k.inlay(U,V,b.vary(((U*7+V*3)%5)?sand():sandD(),U,V,0,3));}
    }
    // a ring of boulders round the back of the beach
    for(int q=0;q<9;++q){const float a=3.14159f+float(q)*.39f;const int pu=u+int(std::lround(std::cos(a)*float(rad+1))),pv=v+int(std::lround(std::sin(a)*float(rad+1)));
        if(!k.ok(pu,pv))continue;k.blobC(float(pu),float(pv),float(k.gr(pu,pv)+1),2.2f,2.f,1.8f+float(q%3)*.6f,stone(),Rock,6);}
    // the giant clam on the sand, open, its pearl lining glowing
    const int cu=u-5,cv=v-6;
    if(k.ok(cu,cv)){const int h=k.gr(cu,cv);
        k.blob(float(cu),float(cv),float(h),3.2f,2.6f,1.8f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<h+1)return false;c=b.vary(H==h+1?shell():rgb(170,160,170),U,V,H,4);t=Built;return (U-cu)*(U-cu)+(V-cv)*(V-cv)>=4||H==h+1;});
        for(int du=-3;du<=3;++du)k.put(cu+du,cv-3,h+3,b.vary(rgb(170,160,170),cu+du,cv,h,4));
        k.glow(cu,cv-1,h+1,rgb(220,236,255));
        b.chest(cu,cv,2,0,h+2);}
    b.guard(u,v+3,2);
    b.guard(u+7,v-2,0);
    threads(k,u,v,rad+4,7,6);
}
// ---- L3 The Thread Cathedral: aisles of glowworm threads hanging to the floor; an altar at the heart
inline void threadCathedral(Build &b) {
    K k(b);
    int u=0,v=0,rad=14;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    // the curtains: rows across u every four, hanging to four above the floor, a gap every few for the aisles
    for(int row=-3;row<=3;++row){
        if(row==0)continue;
        const int V=v+row*4;
        for(int du=-rad;du<=rad;++du){
            const int U=u+du;
            if(!k.b.open(U,V) || std::abs(du)%5==0 || du*du+(row*4)*(row*4)>rad*rad)continue;
            const int top=k.rf(U,V),g=k.gr(U,V);
            const int low=g+4+int(k.hs(U,V)%3u);
            for(int h=top-1;h>=low;--h)k.put(U,V,h,(h-low)%4==0?bead():thread(),(h-low)%4==0?Glow:Leaf);
        }
    }
    // the altar: a mossy rock with a lantern
    const int g=k.middle(3,u,v);
    k.blobC(float(u),float(v),float(g),3.f,2.2f,2.f,b.second(),Rock,6);
    for(int du=-2;du<=2;++du)k.put(u+du,v,g+2,b.vary(rgb(70,110,90),u+du,v,g,6),Leaf);
    k.lamp(u,v-1,g+3,1,stone(),bead());
    b.scenery(u,v+3,45);
    threads(k,u,v,rad+8,6,5);
}
// ---- L4 The Drowned Lantern Ruin (puzzle: light the posts from the smallest star underfoot to the largest)
const wchar_t *const ruinTexts[]={L"Light the lantern",L"Read the mosaic",L"Four stars set in a line in the platform, from a speck to one as big as a hand."};
inline void lanternRuin(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.middle(rad,u,v);
    // the pool round the ruin
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){const float d=std::sqrt(float(du*du+dv*dv));const int U=u+du,V=v+dv;
        if(d<float(rad)-1.f && dv<4 && k.ok(U,V))b.pool(U,V,g,2);}
    // the platform at the front (dry), its mosaic of four stars by size
    for(int dv=4;dv<=9;++dv)for(int du=-6;du<=6;++du){const int U=u+du,V=v+dv;if(!k.b.has(U,V))continue;
        const bool edge=std::abs(du)==6||dv==4||dv==9;k.col(U,V,std::min(k.gr(U,V)+1,g),g,b.vary(edge?stone():stoneL(),U,V,g,3));}
    const int sz[4]={0,1,2,3};
    for(int q=0;q<4;++q){const int su=u-4+q*3-(q>1?0:0),sv=v+6;
        k.put(su,sv,g,bead(),Glow);
        if(sz[q]>=1){k.put(su+1,sv,g,bead(),Glow);}
        if(sz[q]>=2){k.put(su,sv+1,g,bead(),Glow);k.put(su-1,sv,g,bead(),Glow);}
        if(sz[q]>=3){k.put(su,sv-1,g,bead(),Glow);k.put(su+1,sv+1,g,bead(),Glow);}}
    b.read(u,v+9,45,1,g+1);
    // four lantern posts on stepping stones in the pool, dealt round in a shuffled order
    const int pu[4]={-7,-3,2,6},pv[4]={-1,-5,-6,-2};
    const int turn=int(b.hash(4)%4u);
    for(int q=0;q<4;++q){const int U=u+pu[q],V=v+pv[q],slot=(q*3+turn)%4;
        for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du)k.col(U+du,V+dv,g-2,g,b.vary(stone(),U+du,V+dv,g,4));
        b.part(U,V,slot,45,0,g+1);
        k.col(U+1,V-1,g+1,g+3,stone(),Built,2);k.glow(U+1,V-1,g+4,rgb(80,110,120));
        // the step between stones
        for(int t=1;t<=2;++t)k.put(U+(q<3?0:0),V+t+1,g,b.vary(stone(),U,V+t,g,3));}
    // the sunken shrine at the back: a stone house standing in the pool, its door closed
    const int hu=u,hv=v-10;
    k.box(hu-3,hv-3,hu+3,hv+3,g-2,g,stone());
    k.walls(hu-3,hv-3,hu+3,hv+3,g+1,g+5,stoneL());
    k.box(hu-4,hv-4,hu+4,hv+4,g+6,g+6,stone());
    k.put(hu,hv,g+7,stone());
    for(int h=g+1;h<=g+3;++h)b.door(hu,hv+3,h,rgb(70,82,92));
    for(int t=4;t<=6;++t)k.put(hu,hv+t,g,b.vary(stone(),hu,hv+t,g,3));
    b.chest(hu,hv,2,Locked,g+1);
    threads(k,u,v,rad+4,8,5);
}
// ---- L5 The Blue Beach: a wide pale beach under blue light, a shell ring round an old fire, driftwood benches
inline void blueBeach(Build &b) {
    K k(b);
    int u=0,v=0,rad=14;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int g=k.middle(rad,u,v);
    for(int dv=-rad-2;dv<=rad+2;++dv)for(int du=-rad-2;du<=rad+2;++du){
        const float d=std::sqrt(float(du*du+dv*dv));const int U=u+du,V=v+dv;if(!k.ok(U,V) || d>float(rad)+2.f)continue;
        if(dv<-rad/3+int(std::lround(2.f*std::sin(float(du)*.35f))))b.pool(U,V,g,dv<-rad/2?2:1);   // the shallows at the back
        else {b.level(U,V,std::min(k.gr(U,V),g+(dv>rad/2?1:0)));k.inlay(U,V,b.vary(((U*5+V*7)%6)?sand():sandD(),U,V,0,3));}
    }
    // the shell ring and the old firepit
    k.ring(u,v+3,2.f,2.8f,g+1,g+1,shell(),Built,6);
    k.put(u,v+3,g+1,rgb(50,46,44));
    // driftwood benches
    for(int s:{-1,1}){for(int t=-2;t<=2;++t)k.put(u+s*5,v+3+t,g+1,b.vary(rgb(150,136,118),u+s*5,v+t,g,6),Wood);}
    b.scenery(u+5,v+6,46);
    b.chest(u-6,v+7,0);
    b.guard(u+3,v-2,0);
    threads(k,u,v,rad+8,6,6);
}
// ---- M6 The Glimmer Pool
inline void glimmerPool(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,float(b.r)-1.f,g,3,stone(),1);
    for(int q=0;q<6;++q){const int du=int(k.hs(q,1)%5u)-2,dv=int(k.hs(q,2)%5u)-2;k.glow(du,dv,g-1-int(k.hs(q,3)%2u),rgb(170,230,255));}
    for(int q=0;q<5;++q){const float a=float(q)*1.3f;k.put(int(std::lround(std::cos(a)*float(b.r-1))),int(std::lround(std::sin(a)*float(b.r-1))),g+1,rgb(90,130,110),Leaf);}
    b.guard(0,b.r+1,0);
}
// ---- M7 The Weaver's Loom: a net strung between two pillars, a skeleton caught in it, a chest under it
inline void weaversLoom(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.toRoof(-6,0,1.6f,stone(),b.main());k.toRoof(6,0,1.6f,stone(),b.main());
    const int top=std::min(g+14,k.rf(0,0)-2);
    for(int du=-5;du<=5;++du)for(int h=g+3;h<=top;++h)
        if((du+h)%2==0 || du==-5 || du==5 || h==top)k.put(du,0,h,((du*3+h)%7==0)?bead():thread(),((du*3+h)%7==0)?Glow:Leaf);
    k.skeleton(-2,0,g+7);   // caught upright in the net (lying along u at its height)
    b.chest(1,2,1,0);
    b.guard(0,4,0);
}
// ---- M8 The Angler's Hollow: a dark room behind a single hanging light
inline void anglersHollow(Build &b) {
    K k(b);
    const int w=k.wallAt(0);   // the face (the mouth is dug through it)
    int g=0;const int mid=k.backRoom(4,7,1,5,3,g);if(mid<=-999)return;
    k.col(0,w,g+4,g+4,thread(),Leaf,0);k.glow(0,w,g+3,rgb(200,250,200));   // the lure, hanging in the mouth
    k.blobC(-2.f,float(mid-1),float(g+1),1.5f,1.2f,1.f,b.dark(),Rock,4);
    b.chest(1,mid-3,1,0);
    b.guard(0,mid,0);
}
// ---- M9 The Mirror Stones
inline void mirrorStones(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,float(b.r)-.5f,g,3,b.dark(),0);
    for(int t=b.r;t>=-1;t-=2)k.put(int(std::lround(std::sin(float(t)*.5f)*2.f)),t,g,b.vary(stoneL(),0,t,g,4));
    for(int dv=-3;dv<=-1;++dv)for(int du=-1;du<=1;++du)k.put(du,dv,g,stone());
    k.put(0,-2,g+1,stoneL());
    b.chest(0,-2,0,0,g+2);
}
// ---- M10 The Constellation Floor (puzzle: three threads hang over three tiles; press them shortest to longest)
const wchar_t *const constellationTexts[]={L"Press the tile stone",L"The tile sinks, then rises again.",L"The tiles hum together, and a lid of stone slides back."};
inline void constellation(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    // a 3 x 3 floor of dark tiles with a pale border
    for(int dv=-6;dv<=6;++dv)for(int du=-6;du<=6;++du){
        const bool line=(std::abs(du)%4==2)||(std::abs(dv)%4==2);
        k.put(du,dv,g,line?stoneL():b.vary(b.dark(),du,dv,g,3));
    }
    // three of the nine are marked from above; their threads' lengths give the order
    int cells[9];for(int q=0;q<9;++q)cells[q]=q;
    for(int q=8;q>0;--q){const int j=int(b.hash(q,0x2c)%unsigned(q+1));std::swap(cells[q],cells[j]);}
    int slotOf[9];int decoy=3;
    for(int q=0;q<9;++q)slotOf[cells[q]]=q<3?q:decoy++;
    for(int c=0;c<9;++c){const int U=-4+(c%3)*4,V=-4+(c/3)*4;
        b.part(U,V,slotOf[c],45,0);
        if(slotOf[c]<3){const int top=k.rf(U,V);const int len=3+slotOf[c]*4;
            for(int t=1;t<len;++t)k.put(U,V,top-t,thread(),Leaf);k.glow(U,V,top-len,bead());}}
    // the stone lid over the cache, in front
    k.walls(-1,7,1,9,g+1,g+1,stoneL());
    b.door(0,8,g+1,stone());
    b.level(0,8,g-1);
    b.chest(0,8,1,Locked,g);
}
// ---- M11 The Glowmoth Garden
inline void glowmothGarden(Build &b) {
    K k(b);
    for(int q=0;q<9;++q){const float a=float(q)*.7f+float(k.hs(0)%10u)*.1f;const float d=2.f+float(q)*.7f;
        const int pu=int(std::lround(std::cos(a)*d)),pv=int(std::lround(std::sin(a)*d));
        if(k.ok(pu,pv))k.shroom(pu,pv,2+int(k.hs(q,1)%5u),1.f+float(k.hs(q,2)%3u)*.6f,rgb(200,206,200),rgb(160,200,220));}
    for(int dv=-b.r;dv<=b.r;++dv)for(int du=-b.r;du<=b.r;++du)if(du*du+dv*dv<=b.r*b.r && k.hs(du,dv,3)%3u==0)k.put(du,dv,k.gr(du,dv)+1,b.vary(rgb(70,120,130),du,dv,0,8),Leaf);
    for(int q=0;q<12;++q){const int du=int(k.hs(q,4)%unsigned(2*b.r-1))-b.r+1,dv=int(k.hs(q,5)%unsigned(2*b.r-1))-b.r+1;const int g=k.gr(du,dv);
        if(g>-999)k.glow(du,dv,g+4+int(k.hs(q,6)%5u),rgb(190,250,240));}
    b.guard(0,0,0);
}
// ---- M12 The Ferrymen's Camp
const wchar_t *const ferryTexts[]={L"Read the log",L"\"Third boat lost this month. The eels come up under the hull now. We pull the last one ashore.\""};
inline void ferryCamp(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    k.boat(-3,-5,10,2,g+1,rgb(116,92,70),rgb(90,72,56));
    for(int du=2;du<=6;++du)for(int h=g+1;h<=g+4;++h)if((du+h)&1)k.put(du,-4,h,rgb(130,140,130),Leaf);   // nets drying
    k.col(2,-4,g+1,g+5,woodD(),Wood,0);k.col(6,-4,g+1,g+5,woodD(),Wood,0);
    k.lamp(4,3,g+1,4,woodD(),bead());
    k.crate(-6,3,g+1);
    b.chest(-4,4,0);
    b.read(1,2,46,0);
}
// ---- small ones
inline void threadNook(Build &b) {
    K k(b);
    int g=0;const int w0=k.wallAt(0);const int mid=k.backRoom(3,8,1,6,2,g);if(mid<=-999)return;
    for(int du=-1;du<=1;++du)for(int h=g+4;h<=g+5;++h)k.put(du,w0,h,h==g+4?bead():thread(),h==g+4?Glow:Leaf);
    threads(k,0,mid,3,3,3,5);
    b.chest(0,mid-2,0);
}
inline void shellMidden(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blob(0.f,0.f,float(g),3.2f,2.6f,2.4f,[&](int u,int v,int h,Rgb &c,unsigned char &t){if(h<=g)return false;const unsigned q=k.hs(u*3+h,v);c=q%5==0?bone():q%3==0?rgb(200,120,100):shell();c=k.b.vary(c,u,v,h,8);t=Built;return true;});
}
inline void crystalDrip(Build &b) {
    K k(b);
    const int g=k.gr(0,0),top=k.rf(0,0);if(g<=-999)return;
    for(int h=top-1;h>=std::max(g+4,top-14);--h)k.glow(0,0,h,rgb(120,220,255));
    k.put(1,0,top-1,rgb(120,220,255),Glow);k.put(0,1,top-1,rgb(120,220,255),Glow);k.put(-1,0,top-2,rgb(120,220,255),Glow);
    k.pool(0,0,1.5f,g,1,stone(),0);
}
inline void lastLantern(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g),2.2f,2.f,1.6f,stone(),Rock,5);
    k.col(0,0,g+2,g+5,woodD(),Wood,0);k.put(1,0,g+5,woodD(),Wood);
    k.glow(1,0,g+4,rgb(255,210,140));
}
const wchar_t *const explorerTexts[]={L"Read the note",L"\"Do not touch the threads. Do not touch the threads. Do not\""};
inline void drownedExplorer(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,-2,2.5f,g,1,stone(),0);
    k.skeleton(-2,1,g+1);
    b.read(1,2,44,0);
    b.chest(3,1,0);
}
inline void nursery(Build &b) {
    K k(b);
    int g=0;const int mid=k.backRoom(3,6,1,5,2,g);if(mid<=-999)return;
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du)if(du*du+dv*dv<=10 && k.hs(du,dv,9)%2u==0)k.glow(du,mid+dv,g+5,bead());
}
inline void stoneBoat(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.boat(0,-4,8,2,g+1,stoneL(),stone(),Rock);
}
inline void whisperingPool(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,2.2f,g,2,stone(),0);
    for(int q=0;q<3;++q)k.drip(int(k.hs(q)%3u)-1,int(k.hs(q,1)%3u)-1,2+q,b.second(),Rock,.9f);
    k.box(2,2,3,2,g+1,g+1,stoneL());
}
}   // namespace glowworm
constexpr Def glowwormSet[]={
    {"glowworm.sky",L"The Starless Sky","A sky with no stars, made of hungry little lights.",
     Large,FitRegion,24,14,10,0,&glowworm::starlessSky,{},glowworm::skyTexts},
    {"glowworm.lagoon",L"Bubbleclaw's Lagoon","The old crab has eaten everything that tried to share its beach.",
     Large,FitRegion,24,12,9,1,&glowworm::lagoon,{},nullptr},
    {"glowworm.cathedral",L"The Thread Cathedral","Aisles of hanging light, and nobody to walk them.",
     Large,FitRegion,24,16,10,0,&glowworm::threadCathedral,{},nullptr},
    {"glowworm.ruin",L"The Drowned Lantern Ruin","The ferrymen lit their way across by the stars underfoot.",
     Large,FitRegion,24,12,9,0,&glowworm::lanternRuin,
     {PuzzleOrder,4,"0123",0,L"The lanterns gutter out, all at once.",L"The last lantern catches, and the shrine's door grinds open."},glowworm::ruinTexts},
    {"glowworm.beach",L"The Blue Beach","Water that never sees the sun still finds a shore.",
     Large,FitRegion,24,12,9,0,&glowworm::blueBeach,{},nullptr},
    {"glowworm.glimmer",L"The Glimmer Pool","The jellies glow brighter when you are still.",
     Medium,FitFloor,5,6,10,0,&glowworm::glimmerPool,{},nullptr},
    {"glowworm.loom",L"The Weaver's Loom","A net strung for something much bigger than a moth.",
     Medium,FitFloor,7,14,9,0,&glowworm::weaversLoom,{},nullptr},
    {"glowworm.angler",L"The Angler's Hollow","Never trust the only light in a dark hole.",
     Medium,FitWall,4,7,9,0,&glowworm::anglersHollow,{},nullptr},
    {"glowworm.mirror",L"The Mirror Stones","Each stone has its twin beneath the water.",
     Medium,FitFloor,6,6,9,0,&glowworm::mirrorStones,{},nullptr},
    {"glowworm.constellation",L"The Constellation Floor","Look up to see where to step.",
     Medium,FitFloor,8,16,9,0,&glowworm::constellation,
     {PuzzleOrder,9,"012",0,L"The tile sinks, then rises again.",L"The tiles hum together, and a lid of stone slides back."},glowworm::constellationTexts},
    {"glowworm.moths",L"The Glowmoth Garden","The moths dance where the threads cannot reach.",
     Medium,FitFloor,7,10,10,0,&glowworm::glowmothGarden,{},nullptr},
    {"glowworm.ferry",L"The Ferrymen's Camp","The ferry stopped running long ago.",
     Medium,FitFloor,8,8,9,0,&glowworm::ferryCamp,{},glowworm::ferryTexts},
    {"glowworm.curtain",L"The Thread Curtain","A curtain of light hides a little room.",
     Small,FitWall,3,7,10,0,&glowworm::threadNook,{},nullptr},
    {"glowworm.midden",L"The Shell Midden","Something feasts here every night.",
     Small,FitFloor,4,5,9,0,&glowworm::shellMidden,{},nullptr},
    {"glowworm.drip",L"The Blue Drip","One drop, falling for a hundred years.",
     Small,FitFloor,3,10,9,0,&glowworm::crystalDrip,{},nullptr},
    {"glowworm.lantern",L"The Last Lantern","Someone keeps this lantern burning.",
     Small,FitFloor,3,7,9,0,&glowworm::lastLantern,{},nullptr},
    {"glowworm.explorer",L"The Drowned Explorer","The threads are sticky, and the water is deep.",
     Small,FitFloor,4,5,10,0,&glowworm::drownedExplorer,{},glowworm::explorerTexts},
    {"glowworm.nursery",L"The Glowworm Nursery","Young glowworms, close enough to see their threads.",
     Small,FitWall,3,6,9,0,&glowworm::nursery,{},nullptr},
    {"glowworm.stoneboat",L"The Stone Boat","A boat that could never float.",
     Small,FitFloor,5,5,9,0,&glowworm::stoneBoat,{},nullptr},
    {"glowworm.whisper",L"The Whispering Pool","The drips sound almost like voices.",
     Small,FitFloor,3,6,9,0,&glowworm::whisperingPool,{},nullptr},
};
