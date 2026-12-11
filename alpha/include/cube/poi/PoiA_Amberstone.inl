// 2.2.224 points of interest, CONTENT A: Amberstone Cave (look 13). Honey-gold amber domes, resin pools, fossil
// prisms; warm gold light. notes2222x\poi-a.md section 4.
namespace amberstone {
using namespace content_a;
inline Rgb amber(){return rgb(214,138,44);}
inline Rgb amberD(){return rgb(158,92,26);}
inline Rgb amberL(){return rgb(250,196,92);}
inline Rgb resin(){return rgb(176,110,30);}
inline Rgb fossil(){return rgb(230,216,182);}
inline Rgb fossilD(){return rgb(186,170,138);}
// a resin pool: the ground a block down, its floor of dark amber (solid, sticky to look at), a glow in its heart
inline void resinPool(K &k,int u0,int v0,float rad,int g) {
    const int R=int(rad)+1;
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){const float d=std::sqrt(float(du*du+dv*dv));if(d>rad)continue;
        const int U=u0+du,V=v0+dv;if(!k.ok(U,V))continue;
        const int lvl=std::min(k.gr(U,V),g-1);k.b.level(U,V,lvl);
        if(d<rad*.45f && k.hs(U,V,3)%3u==0)k.glow(U,V,lvl,amberL());else k.put(U,V,lvl,k.b.vary(d<rad-1.f?resin():amberD(),U,V,lvl,4));}
}
// ---- L1 The Entombed Wyrm (a fossil wyrm set in a wall of amber, lit from behind)
inline void entombedWyrm(Build &b) {
    K k(b);
    K::Fr f;bool free=false;
    if(!k.wallSpot(f,6,9,6)){int u=0,v=0,rad=8;if(!k.findLoose(u,v,rad,b.r-6,6))return;f.ou=u;f.ov=v+3;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=4;free=true;}
    const int g=k.middle(4,f.ou,f.ov);
    const int face=f.face;
    // the amber slab: the front layer amber, the back lit
    for(int a=-13;a<=13;++a)for(int c=face-3;c<=face+(free?2:0);++c){
        const int U=f.U(a,c),V=f.V(a,c);if(!b.has(U,V))continue;
        const int cg=b.open(U,V)?k.gr(U,V):g;
        const int top=std::min(g+16-std::abs(a)/3,b.open(U,V)?k.rf(U,V)-1:g+16);
        for(int h=cg+1;h<=top;++h){const bool back=c>=face-1;
            k.put(U,V,h,back?(k.hs(a,h,c)%3u?amberL():amber()):k.b.vary(amber(),U,V,h,6),back?Glow:Built);}
    }
    // the wyrm in its front face: a waving spine, ribs, a long skull
    const int c=face-3;
    for(int a=-11;a<=9;++a){const int h=g+8+int(std::lround(std::sin(float(a)*.35f)*2.5f));
        k.put(f.U(a,c),f.V(a,c),h,fossil());
        if(a>-8 && a<4 && (a&1)){for(int r=1;r<=4-std::abs(a+2)/4;++r){k.put(f.U(a,c),f.V(a,c),h+r,fossilD());k.put(f.U(a,c),f.V(a,c),h-r,fossilD());}}}
    for(int a=10;a<=12;++a)for(int dh=-1;dh<=1;++dh)k.put(f.U(a,c),f.V(a,c),g+8+int(std::lround(std::sin(float(a)*.35f)*2.5f))+dh,fossil());
    k.put(f.U(11,c),f.V(11,c),g+9,b.dark());
    resinPool(k,f.U(0,c-4),f.V(0,c-4),3.5f,g);
}
// ---- L2 The Amber Tomb (arena: the Amber Tomb Golem guards a sarcophagus)
inline void amberTomb(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    for(int q=0;q<8;++q){const float a=float(q)*.785f+.39f;const int pu=u+int(std::lround(std::cos(a)*9.f)),pv=v+int(std::lround(std::sin(a)*9.f));
        if(k.clearDisc(pu,pv,1,6))k.toRoof(pu,pv,1.4f,amber(),amberD(),Built);}
    for(int s=0;s<3;++s)for(int dv=-(5-s);dv<=5-s;++dv)for(int du=-(5-s);du<=5-s;++du)k.put(u+du,v+dv,g+1+s,b.vary(s==2?amberL():amberD(),u+du,v+dv,s,4));
    k.box(u-1,v-2,u+1,v+2,g+4,g+5,amber());
    k.box(u-1,v-2,u+1,v+2,g+6,g+6,amberL(),Glow);
    b.chest(u,v+3,2,0,g+4);
    b.guard(u,v+7,2);
}
// ---- L3 The Honey Falls (a slow resin fall into a golden lake)
inline void honeyFalls(Build &b) {
    K k(b);
    K::Fr f;
    if(!k.wallSpot(f,6,10,7)){int u=0,v=0,rad=8;if(!k.findLoose(u,v,rad,b.r-6,6))return;f.ou=u;f.ov=v+4;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=6;
        for(int a=-4;a<=4;++a)for(int c=6;c<=9;++c){const int U=f.U(a,c),V=f.V(a,c);if(!b.open(U,V))continue;for(int h=k.gr(U,V)+1;h<k.rf(U,V);++h)k.put(U,V,h,b.vary(b.main(),U,V,h,6),Rock);}}
    const int g=k.middle(5,f.ou,f.ov);
    // the lake
    for(int a=-8;a<=8;++a)for(int c=-6;c<=f.face-1;++c){const int U=f.U(a,c),V=f.V(a,c);
        const float d=std::sqrt(float(a*a)*.6f+float((c-f.face+4)*(c-f.face+4)));if(d>7.5f || !k.ok(U,V))continue;
        const int lvl=std::min(k.gr(U,V),g-1);b.level(U,V,lvl);k.put(U,V,lvl,(k.hs(U,V)%4u)?resin():amberL(),(k.hs(U,V)%4u)?Built:Glow);}
    // the fall: a three-wide ribbon down the face from as high as the roof allows
    for(int a=-1;a<=1;++a){const int U=f.U(a,f.face-1),V=f.V(a,f.face-1);if(!b.open(U,V))continue;
        for(int h=k.gr(U,V)+1;h<k.rf(U,V);++h)k.put(U,V,h,(h+a)%3?amberL():amber(),Glow);}
    for(int t=0;t<4;++t){const int a=-6+t*4,c=f.face-9+(t&1);k.blobC(float(f.U(a,c)),float(f.V(a,c)),float(g),1.3f,1.3f,1.f,b.dark(),Rock,4);}
}
// ---- L4 The Prism Gallery (puzzle: wake the three prisms on the line from the crack of light to the amber door)
const wchar_t *const prismTexts[]={L"Turn the prism",L"Read the floor seam",L"A dark seam runs straight down the floor, from the crack of light to the amber door."};
inline void prismGallery(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,4);
    // the crack of light at the back (-v), the amber door at the front (+v), the seam between them along u = side
    const int side=(b.hash(5)&1)?-3:3;
    k.col(u+side,v-10,g+1,g+6,b.dark(),Rock,0);k.col(u+side,v-11,g+1,g+7,b.dark(),Rock,0);
    for(int h=g+2;h<=g+5;++h)k.glow(u+side,v-10,h,amberL());
    for(int t=-9;t<=8;++t)k.inlay(u+side,v+t,b.dark());
    // six plinths: three on the seam, three off it
    int slot=0,decoy=3;
    for(int q=0;q<6;++q){const bool on=q<3;const int pu=u+(on?side:-side),pv=v-6+(q%3)*5;
        const int z=k.plinth(pu,pv,0,1,amberD());
        k.put(pu,pv,z,amberL(),Glow);k.put(pu,pv,z+1,amber());
        b.part(pu,pv+1,on?slot++:decoy++,45,0);}
    // the sealed vault at the front: amber walls, the door on the seam
    k.walls(u+side-3,v+9,u+side+3,v+14,g+1,g+6,amber());
    k.box(u+side-3,v+9,u+side+3,v+14,g+7,g+7,amberD());
    for(int h=g+1;h<=g+4;++h)b.door(u+side,v+9,h,amberL());
    b.chest(u+side,v+12,2,Locked,g+1);
    b.read(u-side,v+8,45,1,g+1);
}
// ---- L5 The Sabretooth's Den
inline void sabretoothDen(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int g=k.middle(rad,u,v);
    for(int q=0;q<6;++q){const float a=float(q)*1.05f;const int pu=u+int(std::lround(std::cos(a)*8.f)),pv=v+int(std::lround(std::sin(a)*8.f));
        if(!k.ok(pu,pv))continue;const int h=k.gr(pu,pv);
        k.blobC(float(pu),float(pv),float(h+1),2.4f,2.f,2.2f,q%2?amber():amberD(),Built,6);
        for(int s=0;s<3;++s)k.put(pu+s-1,pv+2,h+2+s,b.dark());}   // claw scores
    for(int q=0;q<4;++q)k.bones(u+int(k.hs(q)%9u)-4,v+int(k.hs(q,1)%9u)-4,g+1,7);
    // the hoard, cased in amber with an open front
    k.walls(u-2,v-2,u+2,v+1,g+1,g+3,amberL(),Glow);
    k.put(u,v+1,g+1,{},Air);k.put(u,v+1,g+2,{},Air);k.put(u-1,v+1,g+1,{},Air);k.put(u+1,v+1,g+1,{},Air);
    k.box(u-2,v-2,u+2,v+1,g+4,g+4,amber());
    b.chest(u,v,2,0,g+1);
    b.guard(u,v+5,1);
    b.guard(u+6,v-3,0);
}
// ---- M6 The Insect Gallery
inline void insectGallery(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int q=0;q<4;++q){const int cu=-6+q*4;
        k.box(cu-1,-1,cu+1,1,g+1,g+3,amber());
        const unsigned kind=k.hs(q)%3u;   // a beetle, a fly, a centipede
        k.put(cu,2,g+2,b.dark());
        if(kind==0){k.put(cu-1,2,g+2,b.dark());k.put(cu+1,2,g+2,b.dark());k.put(cu,2,g+3,b.dark());}
        else if(kind==1){k.put(cu-1,2,g+3,rgb(150,170,170));k.put(cu+1,2,g+3,rgb(150,170,170));}
        else {k.put(cu,2,g+1,b.dark());k.put(cu,2,g+3,b.dark());}
        for(int a=-1;a<=1;++a)if(a!=0||kind==2)k.put(cu+a,2,g+2,k.hs(q,a)%2u?amber():b.dark());
        k.box(cu-1,2,cu+1,2,g+1,g+1,amber());k.box(cu-1,2,cu+1,2,g+4,g+4,amber());
        k.glow(cu,-1,g+4,amberL());}
}
// ---- M7 The Resin Well
inline void resinWell(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    resinPool(k,0,0,float(b.r)-.5f,g);
    k.put(0,0,g-1,rgb(110,100,90));
    b.chest(0,0,1,0,g);
    b.guard(0,b.r+1,0);
}
// ---- M8 The Tappers' Camp
inline void tappersCamp(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    // a lean-to of hide, buckets on spouts, a sledge heaped with amber, a cookpot
    for(int du=-3;du<=0;++du)for(int s=0;s<3;++s)k.put(du-3,-3+s,g+3-s,rgb(150,120,90),Wood);
    k.col(-6,-3,g+1,g+3,woodD(),Wood,0);k.col(-3,-3,g+1,g+3,woodD(),Wood,0);
    for(int q=0;q<3;++q){k.put(2+q*2,-5,g+1,woodC(),Wood);k.put(2+q*2,-5,g+2,amberL(),Glow);k.col(2+q*2,-6,g+3,g+3,rgb(90,90,90),Built,0);}
    k.box(2,2,6,3,g+1,g+1,woodC(),Wood);
    for(int q=0;q<6;++q)k.put(2+int(k.hs(q)%5u),2+int(k.hs(q,1)%2u),g+2,q%2?amber():amberL(),q%2?Built:Glow);
    k.put(-1,3,g+1,rgb(60,60,62));k.glow(-1,3,g+2,rgb(255,150,60));
    b.chest(-4,1,0);
    b.scenery(0,-2,46);
    b.guard(4,5,0);
}
// ---- M9 The Sap Spring
inline void sapSpring(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.ring(0,0,2.5f,3.2f,g+1,g+1,amberD(),Built,6);
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du)if(du*du+dv*dv<=4){b.level(du,dv,g-1);k.glow(du,dv,g-1,(du+dv)&1?amberL():amber());}
    k.box(4,-1,4,1,g+1,g+1,amberD());
}
// ---- M10 The Amber Bridge
inline void amberBridge(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-2;dv<=2;++dv)for(int du=-b.r;du<=b.r;++du){if(du*du+dv*dv>b.r*b.r || !k.ok(du,dv))continue;const int d=g-7;b.level(du,dv,d);
        if(std::abs(dv)<=1 && k.hs(du,dv)%3u==0)k.glow(du,dv,d,amberL());else k.put(du,dv,d,amberD());}
    for(int dv=-b.r+1;dv<=b.r-1;++dv){const float t=float(dv)/float(b.r);const int h=g+int(std::lround(3.f*(1.f-t*t)));
        for(int du=-1;du<=1;++du)k.put(du,dv,h,(dv+du)&1?amberL():amber(),Glow);}
}
// ---- M11 The Dig Site (puzzle: break the three chalk-marked seams in the pit wall)
const wchar_t *const digTexts[]={L"Break the marked seam",L"Read the diggers' board",L"Three crosses chalked on the pit wall. Under them: dig here, all three."};
inline void digSite(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-4;dv<=4;++dv)for(int du=-5;du<=5;++du){if(!k.ok(du,dv))continue;b.level(du,dv,g-3);k.put(du,dv,g-3,b.vary(b.second(),du,dv,0,5));}
    // the half-dug skeleton in the pit floor
    for(int du=-4;du<=3;++du)k.put(du,0,g-3,fossil());
    for(int du=-3;du<=2;du+=2){k.put(du,1,g-3,fossilD());k.put(du,-1,g-3,fossilD());}
    k.put(4,0,g-2,fossil());k.put(4,1,g-2,fossil());
    // three chalk crosses on the pit's back wall (the rim at v -5), each a part
    for(int q=0;q<3;++q){const int pu=-4+q*4;k.put(pu,-5,g-1,rgb(240,236,226));k.put(pu-1,-5,g-1,rgb(240,236,226));k.put(pu+1,-5,g-1,rgb(240,236,226));k.put(pu,-5,g,rgb(240,236,226));k.put(pu,-5,g-2,rgb(240,236,226));
        b.part(pu,-4,q,45,0,g-2);}
    // the tripod and picks; the cache under a lid in the corner
    k.line(5.f,3.f,float(g-2),6.f,4.f,float(g+3),.4f,woodC(),Wood);k.line(7.f,3.f,float(g-2),6.f,4.f,float(g+3),.4f,woodC(),Wood);k.line(6.f,6.f,float(g),6.f,4.f,float(g+3),.4f,woodC(),Wood);
    b.level(-4,3,g-4);b.door(-4,3,g-2,amberD());
    b.chest(-4,3,1,Locked,g-3);
    b.read(0,6,46,1);
}
// ---- M12 The Honey Nursery
inline void honeyNursery(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int du=-6;du<=6;++du)for(int h=g+1;h<=g+8;++h){const bool cellWall=((du+((h/2)&1))%2==0)||(h%2==0);
        k.put(du,-3,h,cellWall?amberD():amberL(),cellWall?Built:Glow);k.put(du,-4,h,amberD());}
    b.chest(0,0,1,0);
    b.guard(3,2,0);
}
// ---- small ones
inline void trappedFeather(Build &b) {
    K k(b);
    const int z=k.plinth(0,0,1,1,b.second());
    k.box(-1,-1,1,1,z,z+2,amber());
    k.put(0,1,z+1,rgb(80,140,200));k.put(0,1,z+2,rgb(90,160,220));
}
inline void beadShrine(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,-1.f,float(g+1),1.5f,1.2f,2.f,b.second(),Rock,5);
    for(int du=-1;du<=1;++du)k.glow(du,0,g+3-std::abs(du),amberL());
    k.candle(-2,1,g+1);k.candle(2,1,g+1);
    b.scenery(0,2,46);
}
inline void lonePrism(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.col(0,0,g+1,g+4,amber(),Glow,0);k.put(1,0,g+3,amberL(),Glow);k.put(0,1,g+2,amberL(),Glow);
    for(int q=0;q<6;++q){const float a=float(q)*1.1f;k.inlay(int(std::lround(std::cos(a)*2.5f)),int(std::lround(std::sin(a)*2.5f)),amberL(),Glow);}
}
const wchar_t *const prospectorTexts[]={L"Read the note",L"\"It is softer than it looks. Tell Mirla the claim is good.\""};
inline void stuckProspector(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    resinPool(k,0,0,3.f,g);
    k.skeleton(-2,0,g);
    b.read(0,3,44,0);
    b.chest(3,-1,0);
}
inline void goldenDrip(Build &b) {
    K k(b);
    const int g=k.gr(0,0),top=k.rf(0,0);if(g<=-999)return;
    for(int h=top-1;h>=std::max(g+3,top-10);--h)k.put(0,0,h,h==std::max(g+3,top-10)?amberL():amber(),Glow);
    k.blobC(0.f,0.f,float(g),1.5f,1.5f,1.5f,amberD(),Built,4);
}
inline void fossilLeaves(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int q=0;q<4;++q){const int a0=-4+q*3;const int w=k.wallAt(a0);if(w<=-999)continue;const int h0=g+2+int(k.hs(q)%4u);
        for(int t=0;t<5;++t){k.put(a0,w,h0+t,fossilD(),Rock);if(t>0&&t<4){k.put(a0-1,w,h0+t,fossil(),Rock);k.put(a0+1,w,h0+t+1,fossil(),Rock);}}}
}
inline void amberLantern(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.box(0,0,1,1,g+1,g+2,amberL(),Glow);k.box(0,0,1,1,g+3,g+3,amberD());
    k.box(-2,2,-1,2,g+1,g+1,b.second());
}
inline void sealedJar(Build &b) {
    K k(b);
    int g=0;const int mid=k.backRoom(1,4,0,4,2,g);if(mid<=-999)return;
    k.put(0,mid,g+1,amberD());
    b.chest(0,mid,0,0,g+2);
    // the jar's fellows on a shelf: squat amber jars, their lids sealed in resin
    for(int s=-1;s<=1;s+=2){k.col(s,mid,g+1,g+2,amber(),Built,4);k.put(s,mid,g+3,amberD());k.glow(s,mid-1,g+1,amberL());}
}
}   // namespace amberstone
constexpr Def amberstoneSet[]={
    {"amberstone.wyrm",L"The Entombed Wyrm","It was swallowed by amber before it could finish dying.",
     Large,FitRegion,24,18,10,0,&amberstone::entombedWyrm,{},nullptr},
    {"amberstone.tomb",L"The Amber Tomb","Someone was buried in amber, and given a guard of it.",
     Large,FitRegion,24,12,9,1,&amberstone::amberTomb,{},nullptr},
    {"amberstone.falls",L"The Honey Falls","The falls move so slowly you can watch a drop for a minute.",
     Large,FitRegion,24,16,10,0,&amberstone::honeyFalls,{},nullptr},
    {"amberstone.prisms",L"The Prism Gallery","Light runs straight, even through amber.",
     Large,FitRegion,24,10,9,0,&amberstone::prismGallery,
     {PuzzleOrder,6,"012",0,L"The prisms dim again, one after another.",L"Light runs down the seam, and the amber door goes clear and thin."},amberstone::prismTexts},
    {"amberstone.den",L"The Sabretooth's Den","Its kind died out. This one did not hear.",
     Large,FitRegion,24,10,8,1,&amberstone::sabretoothDen,{},nullptr},
    {"amberstone.insects",L"The Insect Gallery","Each block holds a moment from a forest long gone.",
     Medium,FitFloor,8,6,10,0,&amberstone::insectGallery,{},nullptr},
    {"amberstone.well",L"The Resin Well","Something valuable is sinking very slowly.",
     Medium,FitFloor,5,5,9,0,&amberstone::resinWell,{},nullptr},
    {"amberstone.tappers",L"The Tappers' Camp","The gnobolds tap the walls like trees.",
     Medium,FitFloor,7,7,10,0,&amberstone::tappersCamp,{},nullptr},
    {"amberstone.spring",L"The Sap Spring","Warm, sweet-smelling, and best not tasted.",
     Medium,FitFloor,5,5,9,0,&amberstone::sapSpring,{},nullptr},
    {"amberstone.bridge",L"The Amber Bridge","A bridge you can see through.",
     Medium,FitFloor,7,9,9,0,&amberstone::amberBridge,{},nullptr},
    {"amberstone.dig",L"The Dig Site","The diggers marked where to dig next.",
     Medium,FitFloor,7,7,9,0,&amberstone::digSite,
     {PuzzleAll,3,nullptr,0,L"The seam cracks, then holds.",L"The last seam crumbles, and the diggers' cache lies open."},amberstone::digTexts},
    {"amberstone.nursery",L"The Honey Nursery","The nurses keep their honey in the amber.",
     Medium,FitFloor,7,10,9,0,&amberstone::honeyNursery,{},nullptr},
    {"amberstone.feather",L"The Trapped Feather","A feather from a bird no one has seen.",
     Small,FitFloor,3,6,10,0,&amberstone::trappedFeather,{},nullptr},
    {"amberstone.beads",L"The Bead Shrine","Beads left as thanks for a safe return.",
     Small,FitFloor,3,6,9,0,&amberstone::beadShrine,{},nullptr},
    {"amberstone.prism",L"The Lone Prism","A prism throws the light in pieces.",
     Small,FitFloor,3,6,9,0,&amberstone::lonePrism,{},nullptr},
    {"amberstone.prospector",L"The Stuck Prospector","A prospector who stepped in the wrong pool.",
     Small,FitFloor,4,5,10,0,&amberstone::stuckProspector,{},amberstone::prospectorTexts},
    {"amberstone.drip",L"The Golden Drip","One drop, not quite falling.",
     Small,FitFloor,3,8,9,0,&amberstone::goldenDrip,{},nullptr},
    {"amberstone.leaves",L"The Fossil Leaf Wall","Ferns grew here in the sun, once.",
     Small,FitWall,4,8,9,0,&amberstone::fossilLeaves,{},nullptr},
    {"amberstone.lantern",L"The Amber Lantern","Amber makes a warm lamp.",
     Small,FitFloor,3,5,9,0,&amberstone::amberLantern,{},nullptr},
    {"amberstone.jar",L"The Sealed Jar","Sealed with resin, to keep.",
     Small,FitWall,3,5,9,0,&amberstone::sealedJar,{},nullptr},
};
