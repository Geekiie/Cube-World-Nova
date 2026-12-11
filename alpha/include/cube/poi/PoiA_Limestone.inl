// 2.2.224 points of interest, CONTENT A: Limestone Galleries (look 10). White terraces stepping into rimstone pools,
// chalk pillars, bright warm-white light. notes2222x\poi-a.md section 1.
namespace limestone {
using namespace content_a;
inline Rgb chalk(){return rgb(232,226,208);}
inline Rgb cream(){return rgb(214,204,178);}
inline Rgb flow(){return rgb(222,200,160);}
inline Rgb marble(){return rgb(236,234,228);}
inline Rgb vein(){return rgb(176,170,160);}
// A rimstone basin raised on its own stone: cream walls from the ground up to `level`, a rim at the level, water just
// under the rim (its surface at level), cells claimed by `mine`.
inline void basin(K &k,int u0,int v0,float rad,int level) {
    const int Rr=int(std::ceil(rad))+1;
    for(int v=-Rr;v<=Rr;++v)for(int u=-Rr;u<=Rr;++u){
        const float wob=.6f*std::sin(float(u*3+v*5)*.7f);
        const float d=std::sqrt(float(u*u+v*v))+wob;
        if(d>rad+.5f)continue;
        const int U=u0+u,V=v0+v;
        if(!k.ok(U,V))continue;
        const int g=k.gr(U,V);
        if(g>=level)continue;
        k.col(U,V,g+1,level-1,cream(),Built,3);
        if(d>rad-1.2f)k.put(U,V,level,k.b.vary(chalk(),U,V,level,3));          // the scalloped rim
        else k.b.pool(U,V,level,0);                                              // the water, flush under the rim
    }
}
// ---- L1 The Hundred Basins (a hill of rimstone basins, each spilling into the one below)
inline void hundredBasins(Build &b) {
    K k(b);
    int u=0,v=0;
    {int rad=9;if(!k.findLoose(u,v,rad,b.r-6,8))return;}
    // the cascade runs along the axis with the most free floor
    int du=1,dv=0,most=-1;
    for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}){
        int n=0;for(int t=-16;t<=20;++t)for(int w=-5;w<=5;++w)if(k.ok(u+d[0]*t-d[1]*w,v+d[1]*t+d[0]*w))++n;
        if(n>most){most=n;du=d[0];dv=d[1];}
    }
    const int n=8;
    int base=-999;
    for(int t=-16;t<=22;++t)for(int w=-6;w<=6;++w){const int U=u+du*t-dv*w,V=v+dv*t+du*w;if(k.ok(U,V))base=std::max(base,k.gr(U,V));}
    if(base<=-999)return;
    base=std::min(base,k.middle(8,u,v)+3);
    std::vector<unsigned char> taken(std::size_t(k.S*k.S),0);
    int lowU=u,lowV=v,lowL=base;
    for(int i=0;i<n;++i){   // the highest first: each lower basin takes only what the ones above left
        const int wob=int(std::lround(std::sin(float(i)*1.9f+float(k.hs(2)%7u))*2.f));
        const int t=-16+i*5;
        const int bu=u+du*t-dv*wob,bv=v+dv*t+du*wob;
        const float rad=4.4f+float(k.hs(i,4)%3u)*.6f;
        const int level=base+(n-1-i)*2-3;
        for(int y=-6;y<=6;++y)for(int x=-6;x<=6;++x){
            const float d=std::sqrt(float(x*x+y*y))+.55f*std::sin(float(x*3+y*5+i));
            const int U=bu+x,V=bv+y;
            if(d>rad+.4f || !k.inFrame(U,V) || !k.ok(U,V) || taken[k.idx(U,V)])continue;
            taken[k.idx(U,V)]=1;
            const int g=k.gr(U,V);
            if(g>=level){k.put(U,V,g+1,b.vary(chalk(),U,V,g,3));continue;}
            k.col(U,V,g+1,level-1,cream(),Built,3);
            if(d>rad-1.3f)k.put(U,V,level,b.vary(chalk(),U,V,level,3));
            else b.pool(U,V,level,0);
        }
        if(i==n-1){lowU=bu+du*6;lowV=bv+dv*6;lowL=level;}
    }
    b.chest(lowU,lowV,1,0,std::max(lowL,k.gr(lowU,lowV))+1);
    // two chalk pillars rising out of the top basins, light falling on them
    k.toRoof(u-du*17+dv*5,v-dv*17-du*5,2.2f,chalk(),cream());
    k.toRoof(u-du*12-dv*6,v-dv*12+du*6,1.7f,chalk(),cream());
    k.roofLights(u-du*10,v-dv*10,8,6,b.shine());
    for(int q=0;q<16;++q){int pu=int(k.hs(q,1)%unsigned(2*b.r))-b.r,pv=int(k.hs(q,2)%unsigned(2*b.r))-b.r;
        if(k.ok(pu,pv))k.drip(pu,pv,3+int(k.hs(q,3)%7u),chalk(),Rock,1.4f);}
}
// ---- L2 The Marble Court (puzzle: press the notched stones by their notches, one to four)
const wchar_t *const courtTexts[]={L"Press the notched stone",L"Read the carving",
    L"Four plinths, four doors carved in a row; the first door has one notch, the last has four."};
inline void marbleCourt(Build &b) {
    K k(b);
    int u=0,v=0;
    int half=13;
    if(!k.findLoose(u,v,half,b.r/2,5))return;
    half=std::max(7,half-2);
    const int g=k.flat(u,v,half+1,5);
    // paving with a darker border, a fluted colonnade round it
    for(int dv=-half;dv<=half;++dv)for(int du=-half;du<=half;++du){
        const bool edge=std::abs(du)==half||std::abs(dv)==half;
        k.put(u+du,v+dv,g,edge?vein():((du+dv)&1?marble():chalk()),Built);
    }
    const int colH=std::min(12,k.room(u,v,half)-2);
    for(int i=-half;i<=half;i+=4)for(int s:{-1,1}){
        for(int pass=0;pass<2;++pass){const int cu=pass?u+i:u+s*half,cv=pass?v+s*half:v+i;
            if(std::abs(i)==half && pass)continue;
            const bool fallen=k.hs(cu,cv,7)%5u==0;
            const int h1=fallen?g+3+int(k.hs(cu,cv)%3u):g+colH;
            for(int h=g+1;h<=h1;++h)for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du){
                if(std::abs(du)+std::abs(dv)==2 && h>g+1 && h<h1)continue;   // fluting: the corners cut
                k.put(cu+du,cv+dv,h,b.vary(h==g+1||h==h1?cream():marble(),cu+du,cv+dv,h,3));
            }
        }
    }
    // the dais and its little vault: walls, a lintel, the door that the puzzle opens, the chest inside
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du)k.put(u+du,v+dv,g+1,cream());
    k.walls(u-2,v-2,u+2,v+2,g+2,g+5,marble());
    k.box(u-2,v-2,u+2,v+2,g+6,g+6,cream());
    for(int h=g+2;h<=g+4;++h)b.door(u,v+2,h,vein());
    k.b.chest(u,v,2,Locked,g+2);
    // four plinths at the compass points; notch counts 1..4 dealt round them by the site
    const int pu[4]={0,half-3,0,-(half-3)},pv[4]={half-3,0,-(half-3),0};
    const int turn=int(b.hash(3)%4u);
    for(int q=0;q<4;++q){
        const int slot=(q+turn)%4;   // this plinth is the slot-th: slot+1 notches
        const int cu=u+pu[q],cv=v+pv[q];
        k.put(cu,cv-1,g+1,cream());k.put(cu,cv-1,g+2,cream());
        for(int n=0;n<=slot;++n)k.put(cu-2+n+(n>=2?1:0),cv-2,g+1,vein());   // the notches, a row of dark cuts behind it
        b.part(cu,cv,slot,45,0,g+1);
    }
    b.read(u,v+half-1,45,1,g+1);
    k.roofLights(u,v,half,9,b.shine());
}
// ---- L3 The Warden's Gallery (arena: the Chalk Warden)
inline void wardensGallery(Build &b) {
    K k(b);
    int u=0,v=0;
    {int rad=6;if(!k.findLoose(u,v,rad,b.r-6,6))return;}
    // rows of fallen column drums along the length, statues on plinths at each side
    for(int i=-3;i<=3;++i)for(int s:{-1,1}){
        int cu=u+i*7,cv=v+s*11;
        if(!k.clearDisc(cu,cv,2,4))continue;
        const int g=k.gr(cu,cv);
        if(k.hs(cu,cv,1)%3u==0){   // a standing column
            k.pilGround(cu,cv,std::min(g+14,k.rf(cu,cv)-1),1.6f,marble(),Built,3);
        } else {                   // a column lying in drums
            for(int d=0;d<7;++d){const int du=cu+d-3;
                for(int dv=-1;dv<=1;++dv)for(int dh=1;dh<=2+(dv==0);++dh)if(((d%3)!=2)||dh==1)k.put(du,cv+dv,k.gr(du,cv)+dh,b.vary(marble(),du,cv+dv,dh,4));}
        }
    }
    // a broken statue at the far end on a plinth, a white light over it
    int su=u,sv=v-14;
    if(k.find(su,sv,3,6,4)){
        const int z=k.plinth(su,sv,2,2,cream());
        k.blobC(float(su),float(sv),float(z+3),1.8f,1.4f,3.2f,marble());
        k.blobC(float(su),float(sv),float(z+7),1.2f,1.2f,1.2f,marble());
        k.glow(su,sv+2,std::min(z+10,k.rf(su,sv)-1),b.shine());
        b.chest(su,sv+3,2,0);
    }
    b.guard(u,v-6,2);
    b.guard(u+8,v+4,0);
}
// ---- L4 The Flowstone Falls (a frozen cascade of draperies down the region's wall; a grotto behind it)
inline void flowstoneFalls(Build &b) {
    K k(b);
    K::Fr f;
    bool free=false;
    if(!k.wallSpot(f,7,12,6)) {
        // no rock face in reach: the falls pour from a flowstone mass of their own, standing in the region
        int u=0,v=0,rad=10;if(!k.findLoose(u,v,rad,b.r-6,6))return;
        f.ou=u;f.ov=v+4;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=6;free=true;
    }
    const int g=k.flat(f.ou,f.ov,6,4);
    const int face=f.face;   // the rock face lies at c = face
    if(free)for(int a=-14;a<=14;++a)for(int c=face-2;c<=face+12;++c){
        // an oval mass of flowstone rising into the roof
        const float x=float(a)/14.f,y=float(c-face-5)/7.f;if(x*x+y*y>1.f)continue;
        const int U=f.U(a,c),V=f.V(a,c);if(!b.open(U,V))continue;
        for(int h=k.gr(U,V)+1;h<k.rf(U,V);++h){
            if(std::abs(a)<=3 && c<=face+5 && h<=g+7)continue;   // the grotto inside
            k.put(U,V,h,b.vary(((h/4+a)&3)?cream():flow(),U,V,h,5),Rock);
        }
    }
    // the curtain: folds of flowstone hanging in front of the face, curving back at its ends; the drapery tips stop
    // at different heights over the pool, a passage stays open behind them five high
    for(int a=-12;a<=12;++a){
        const int fold=int(std::lround(std::sin(float(a)*1.05f)*1.3f))+a*a/30;
        const int tip=int(k.hs(a,0x71)%4u);
        for(int c=face-5+fold;c<=face;++c){
            const int U=f.U(a,c),V=f.V(a,c);
            if(!b.has(U,V) || !b.open(U,V))continue;
            const int cg=k.gr(U,V),top=k.rf(U,V)-1;
            const bool front=c<=face-3+fold;
            const int from=front?cg+1+((a&1)?tip:0):std::max(cg+1,g+6);
            for(int h=from;h<=top;++h){
                const Rgb col=((a+h/2)%4==0)?flow():(h%7==0?chalk():cream());
                k.put(U,V,h,b.vary(col,U,V,h,4),Rock);
            }
            if(c==face-5+fold)for(int h=g+6+(a&1)*3;h<=top-2;h+=7)k.put(f.U(a,c-1),f.V(a,c-1),h,chalk(),Rock);
        }
    }
    // the hidden grotto dug into the rock behind the curtain, its mouth on the passage
    for(int a=-3;a<=3;++a)for(int c=face;c<=face+5;++c)k.dig(f.U(a,c),f.V(a,c),g,g+7);
    b.chest(f.U(0,face+3),f.V(0,face+3),2,0,g+1);
    k.glow(f.U(2,face+5),f.V(2,face+5),g+5,b.shine());
    k.roofLights(f.U(0,-2),f.V(0,-2),8,7,b.shine());
}
// ---- L5 The Moonmilk Amphitheatre (a bowl of white terraces sunk round a glowing pool; crabs keep the pearls)
inline void amphitheatre(Build &b) {
    K k(b);
    int u=0,v=0;
    {int rad=15;if(!k.findLoose(u,v,rad,b.r-6,6))return;}
    const int g=k.middle(6,u,v);
    // six rings stepping down to the stage, each a block lower; an aisle down the front (+v)
    for(int dv=-16;dv<=16;++dv)for(int du=-16;du<=16;++du){
        const float d=std::sqrt(float(du*du+dv*dv));if(d>15.5f)continue;
        const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const int ring=std::clamp(int(d-4.f)/2+1,0,6);   // 0 the stage .. 6 the top
        int level=g-6+ring;
        if(dv>0 && std::abs(du)<=1 && ring>0)level=g-6+int(d/2.6f);   // the aisle: a gentle ramp
        level=std::min(level,k.gr(U,V));
        b.level(U,V,level);
        if(ring==0)k.glow(U,V,level,rgb(226,238,234));
        else k.put(U,V,level,b.vary(ring&1?chalk():cream(),U,V,level,3));
    }
    b.chest(u-5,v-5,1,0);
    b.guard(u+4,v-4,0);
    k.roofLights(u,v,14,11,rgb(230,240,236));
    for(int q=0;q<5;++q){const float a=float(q)*1.25f+.6f;const int pu=u+int(std::lround(std::cos(a)*18.f)),pv=v-int(std::lround(std::fabs(std::sin(a))*18.f));
        if(k.clearDisc(pu,pv,2,5))k.toRoof(pu,pv,1.6f,chalk(),cream());}
}
// ---- M6 The Soda-straw Forest
inline void sodaStraws(Build &b) {
    K k(b);
    for(int dv=-b.r;dv<=b.r;++dv)for(int du=-b.r;du<=b.r;++du){
        if(du*du+dv*dv>b.r*b.r || !b.open(du,dv))continue;
        if(k.hs(du,dv,5)%3u)continue;
        const int room=k.rf(du,dv)-k.gr(du,dv);
        const unsigned t=k.hs(du,dv,6)%10u;
        const int len=std::max(1,t==0?room-3:int(float(room)*(.2f+.05f*float(t))));
        for(int h=1;h<=len;++h)k.put(du,dv,k.rf(du,dv)-h,h==len?rgb(246,240,224):k.b.vary(chalk(),du,dv,h,4),Rock);
        if(k.hs(du,dv,8)%4u==0)k.inlay(du,dv,cream());   // a drip mark under it
    }
}
// ---- M7 The Pearl Nest
inline void pearlNest(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    k.pool(0,0,float(b.r)-1.5f,g,1,cream(),1);
    for(int q=0;q<14;++q){const int du=int(k.hs(q,1)%7u)-3,dv=int(k.hs(q,2)%7u)-3;k.put(du,dv,g-1+int(k.hs(q,3)%2u),rgb(244,242,236));}
    b.chest(0,0,1,0,g);
    b.guard(0,b.r+2,0);
}
// ---- M8 The Carvers' Camp
const wchar_t *const camp8Texts[]={L"Read the journal",L"The white ones walked tonight. Bram says they are only golems. We leave at the next lamp."};
inline void carversCamp(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r,3);
    // three lean-tos: a pole frame and a sloped canvas
    const Rgb canvas=rgb(196,176,140);
    for(int t=0;t<3;++t){const float a=float(t)*2.1f+.4f;const int cu=int(std::lround(std::cos(a)*5.f)),cv=int(std::lround(std::sin(a)*5.f));
        for(int du=-1;du<=1;++du)for(int s=0;s<3;++s)k.put(cu+du,cv+s-1,g+3-s,canvas,Wood);
        k.col(cu-2,cv-1,g+1,g+3,woodD(),Wood,0);k.col(cu+2,cv-1,g+1,g+3,woodD(),Wood,0);}
    // the cold firepit and the half-carved statue (only its legs done) on a block
    k.ring(0,0,1.f,1.6f,g+1,g+1,rgb(90,88,82));k.put(0,0,g+1,rgb(40,36,32));
    k.box(-6,-3,-4,-1,g+1,g+3,cream());
    k.col(-6,-2,g+4,g+6,chalk());k.col(-4,-2,g+4,g+6,chalk());k.box(-6,-3,-4,-1,g+7,g+9,cream());
    k.crate(3,-4,g+1);
    b.chest(4,-2,0);
    b.read(1,2,46,0);
}
// ---- M9 The Drapery Bells (puzzle: strike the draperies by their bands, one to three)
const wchar_t *const bellsTexts[]={L"Strike the stone curtain",L"The curtain rings a dull note and falls still.",L"The curtains ring together, and a seam of stone cracks open."};
inline void draperyBells(Build &b) {
    K k(b);
    // a wide alcove cut four deep into the rock; the three curtains hang at its back, the niche's door between two
    int face[13];for(int u=-6;u<=6;++u)face[u+6]=k.wallAt(u);
    if(k.alcove(-6,6,4,13)<=-999)return;
    const int turn=int(b.hash(9)%3u);
    for(int q=0;q<3;++q){
        const int slot=(q+turn)%3;
        const int pu=q==0?-5:q==1?-2:3;
        for(int du=-1;du<=1;++du){
            const int w=face[pu+du+6];if(w<=-999)continue;
            const int g=k.gr(pu+du,w-3);if(g<=-999)continue;
            for(int h=g+1;h<=g+12;++h){
                const int band=(h-g-2)/3;
                const bool dark=band>=0 && band<=slot && (h-g-2)%3==0;
                k.put(pu+du,w-3,h,dark?flow():b.vary(chalk(),pu+du,w,h,3),Rock);
                if((h+du)&1)k.put(pu+du,w-2,h,b.vary(chalk(),pu+du,w,h,3),Rock);   // the folds
            }
        }
        if(face[pu+6]>-999)b.part(pu,face[pu+6],slot,45,0);
    }
    // the niche behind its door at u 0, deeper in the rock
    const int w=face[6];if(w<=-999)return;
    const int g=k.gr(0,w);
    for(int dv=-7;dv<=-4;++dv)k.dig(0,w+dv,g,g+5);
    for(int du=-1;du<=1;++du)for(int dv=-10;dv<=-8;++dv)k.dig(du,w+dv,g,g+5);
    for(int h=g+1;h<=g+3;++h)b.door(0,w-4,h,cream());
    b.chest(0,w-9,1,Locked,g+1);
}
// ---- M10 The Fallen Column Bridge (a ditch across the patch, a giant fluted column lying over it)
inline void columnBridge(Build &b) {
    K k(b);
    const int g=k.middle(b.r-1);
    // the ditch, six deep, across u, its walls in cream strata
    for(int dv=-2;dv<=2;++dv)for(int du=-b.r;du<=b.r;++du){
        if(du*du+dv*dv>b.r*b.r || !k.ok(du,dv))continue;
        const int d=g-6+std::abs(dv);b.level(du,dv,d);k.put(du,dv,d,b.vary(cream(),du,dv,d,4));
    }
    // the column: radius 2, lying along v across the ditch, fluted, its capital at one end
    for(int dv=-b.r+1;dv<=b.r-1;++dv)for(int dz=-2;dz<=2;++dz)for(int du=-2;du<=2;++du){
        if(du*du+dz*dz>5)continue;
        const bool flute=(du*du+dz*dz==5) && (dv&1);
        const bool cap=dv>=b.r-2;
        k.put(du,dv,g+3+dz,b.vary(cap?cream():flute?vein():marble(),du,dv,dz,3));
    }
    for(int dz=-3;dz<=3;++dz)for(int du=-3;du<=3;++du)if(du*du+dz*dz<=10)k.put(du,b.r-1,g+3+dz,cream());
    b.chest(-2,-b.r+1,1,0);
    b.guard(2,-b.r+2,0);
}
// ---- M11 The Tablet Niches (puzzle: the plate before the empty niche)
const wchar_t *const nichesTexts[]={L"Press the plate",L"Nothing happens. The niches stay sealed.",L"Behind the empty niche, a cache slides open."};
inline void tabletNiches(Build &b) {
    K k(b);
    // the carved face is the rock itself: twelve niches cut into it in two rows, a pale tablet in each but one
    const int empty=int(b.hash(11)%6u);
    int ge=-999,we=-999;
    for(int n=0;n<12;++n){const int cu=-5+(n%6)*2;const int w=k.wallAt(cu);if(w<=-999)continue;
        const int g=k.gr(cu,w+1)>-999?k.gr(cu,w+1):b.g0;
        const int ch=g+3+(n/6)*3;
        for(int du=-1;du<=1;++du)for(int h=g+1;h<=g+9;++h)k.put(cu+du,w,h,b.vary(cream(),cu+du,w,h,3),Rock);
        k.put(cu,w,ch,{},Air);k.put(cu,w,ch+1,{},Air);
        if(n!=empty){k.put(cu,w-1,ch,chalk());k.put(cu,w-1,ch+1,chalk());}
        else {k.glow(cu,w-1,ch+1,b.shine());ge=g;we=w;}
    }
    if(we<=-999)return;
    for(int n=0;n<6;++n){const int pu=-5+n*2;const int w=k.wallAt(pu);if(w>-999)b.part(pu,w+1,n==empty?0:1+(n<empty?n:n-1),45,0);}
    // the cache room behind the face; its door is the stone under the empty niche
    const int eu=-5+empty*2;
    k.dig(eu,we,ge,ge+4);k.dig(eu,we-1,ge,ge+4);
    for(int du=-1;du<=1;++du)for(int dv=-4;dv<=-2;++dv)k.dig(eu+du,we+dv,ge,ge+5);
    for(int h=ge+1;h<=ge+2;++h)b.door(eu,we,h,cream());
    b.chest(eu,we-3,1,Locked,ge+1);
}
// ---- M12 The Gour Stair
inline void gourStair(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int s=0;s<9;++s){const int cv=b.r-1-s,level=g+1+s;
        for(int du=-2;du<=2;++du){if(!k.ok(du,cv))continue;const int cg=k.gr(du,cv);
            if(cg<level-1)k.col(du,cv,cg+1,level-1,cream());
            if(std::abs(du)==2)k.put(du,cv,level,chalk());else k.b.pool(du,cv,level,0);}}
    k.lamp(0,b.r-10,g+10,1,cream(),b.shine());
}
// ---- small ones
inline void fossilShell(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int du=-5;du<=5;++du){const int w=k.wallAt(du);if(w<=-999)continue;for(int h=g+1;h<=g+10;++h)k.put(du,w,h,b.vary(cream(),du,w,h,3),Rock);}
    for(int t=0;t<80;++t){const float a=float(t)*.25f,rr=.33f*a;const int du=int(std::lround(std::cos(a)*rr)),dh=int(std::lround(std::sin(a)*rr));
        const int w=k.wallAt(du);if(w<=-999)continue;
        if(std::abs(du)<=5 && dh>=-5 && dh<=5)k.put(du,w,g+6+dh,t%3?rgb(198,176,140):rgb(150,128,96),Rock);}
}
inline void chalkShrine(Build &b) {
    K k(b);
    const int g=k.flat(0,0,2,3);
    const int z=k.plinth(0,-1,1,1,cream());
    k.col(0,-1,z,z+2,chalk());k.put(0,-1,z+3,chalk());k.put(-1,-1,z+1,chalk());k.put(1,-1,z+1,chalk());
    k.candle(-2,0,g+1);k.candle(2,0,g+1);
    k.put(-1,1,g+1,rgb(244,242,236));k.put(1,1,g+1,rgb(244,242,236));
    b.scenery(0,1,46);
}
inline void perfectGour(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r,2);
    basin(k,0,0,2.8f,g+2);
    b.chest(0,0,0,0,g+1);
}
const wchar_t *const carverTexts[]={L"Read the note",L"\"The white things do not tire. I will finish the face before they come back.\""};
inline void fallenCarver(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r,2);
    k.skeleton(-3,0,g+1);
    for(int q=0;q<8;++q)k.blobC(float(-3+int(k.hs(q)%8u)),float(-2+int(k.hs(q,1)%3u)),float(g+1),1.2f,1.f,1.f,cream(),Rock);
    b.read(-1,1,44,0);
    b.chest(2,-1,0);
}
inline void helictites(Build &b) {
    K k(b);
    const int g=k.gr(0,0);if(g<=-999)return;
    const int top=std::min(g+9,k.rf(0,0)-1);
    k.pil(0,0,g+1,top,1.3f,cream());
    for(int t=0;t<14;++t){const float a=float(t)*1.7f;int h=g+2+int(k.hs(t)%unsigned(std::max(1,top-g-2)));
        float cu=0,cv=0;for(int s=0;s<4;++s){cu+=std::cos(a+float(s)*.6f);cv+=std::sin(a-float(s)*.5f);k.put(int(std::lround(cu*1.3f)),int(std::lround(cv*1.3f)),h+(s&1),rgb(246,240,226),Rock);}}
}
inline void handprints(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int du=-5;du<=5;++du){const int w=k.wallAt(du);if(w<=-999)continue;
        for(int h=g+1;h<=g+9;++h){
            const bool frame=(std::abs(du)==2 && h<=g+6)||(h==g+7 && std::abs(du)<=2);
            const bool hand=!frame && std::abs(du)!=2 && k.hs(du,h,4)%3u==0;
            k.put(du,w,h,frame?vein():hand?rgb(250,248,240):b.vary(cream(),du,w,h,3),Rock);
        }}
    {const int w=k.wallAt(0);if(w>-999)b.scenery(0,w+1,45);}
}
inline void echoPillar(Build &b) {
    K k(b);
    const int g=k.gr(0,0);if(g<=-999)return;
    const int top=k.rf(0,0)-1;
    for(int h=g+1;h<=top;++h)for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){
        if(du*du+dv*dv>5)continue;
        const bool hollow=du*du+dv*dv<=1 && h>g;
        const bool mouth=dv>=1 && std::abs(du)<=0 && (h==g+4||h==g+5);
        if(hollow||mouth)continue;
        k.put(du,dv,h,b.vary(((h/3)&1)?chalk():cream(),du,dv,h,3),Rock);
    }
}
inline void rimSpring(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r,2);
    k.pool(0,0,1.6f,g+1,1,cream(),1);
    k.box(2,-1,3,0,g+1,g+1,cream());
}
}   // namespace limestone
constexpr Def limestoneSet[]={
    {"limestone.basins",L"The Hundred Basins","Ten basins, each filled by the one above it, a drop at a time.",
     Large,FitRegion,24,16,10,0,&limestone::hundredBasins,{},nullptr},
    {"limestone.court",L"The Marble Court","The carvers counted their doors in notches.",
     Large,FitRegion,24,14,10,0,&limestone::marbleCourt,
     {PuzzleOrder,4,"0123",0,L"Chalk dust puffs from the stones, and they settle back as they were.",L"The dais grinds, and its little door slides down."},limestone::courtTexts},
    {"limestone.gallery",L"The Warden's Gallery","Something here still keeps the gallery as it was carved.",
     Large,FitRegion,24,14,9,1,&limestone::wardensGallery,{},nullptr},
    {"limestone.falls",L"The Flowstone Falls","Stone that flowed like water, and stopped.",
     Large,FitRegion,24,24,9,0,&limestone::flowstoneFalls,{},nullptr},
    {"limestone.amphitheatre",L"The Moonmilk Amphitheatre","Every word spoken on the stage reaches the top ring.",
     Large,FitRegion,24,14,8,0,&limestone::amphitheatre,{},nullptr},
    {"limestone.straws",L"The Soda-straw Forest","Each straw grew a hair's width a year.",
     Medium,FitFloor,8,9,10,0,&limestone::sodaStraws,{},nullptr},
    {"limestone.pearls",L"The Pearl Nest","Cave pearls, rolled round by a thousand years of drips.",
     Medium,FitFloor,5,6,10,0,&limestone::pearlNest,{},nullptr},
    {"limestone.camp",L"The Carvers' Camp","They were carving a likeness of the thing that drove them out.",
     Medium,FitFloor,8,10,10,0,&limestone::carversCamp,{},limestone::camp8Texts},
    {"limestone.bells",L"The Drapery Bells","Struck in order, the stone curtains ring like bells.",
     Medium,FitWall,5,9,9,0,&limestone::draperyBells,
     {PuzzleOrder,3,"012",0,L"The curtain rings a dull note and falls still.",L"The curtains ring together, and a seam of stone cracks open."},limestone::bellsTexts},
    {"limestone.column",L"The Fallen Column","A column too heavy to carry, laid down as a bridge.",
     Medium,FitFloor,8,8,9,0,&limestone::columnBridge,{},nullptr},
    {"limestone.niches",L"The Tablet Niches","One tablet was taken. Its place still remembers it.",
     Medium,FitWall,5,9,8,0,&limestone::tabletNiches,
     {PuzzleOrder,6,"0",0,L"Nothing happens. The niches stay sealed.",L"Behind the empty niche, a cache slides open."},limestone::nichesTexts},
    {"limestone.gourstair",L"The Gour Stair","A staircase the water built for itself.",
     Medium,FitFloor,6,14,8,0,&limestone::gourStair,{},nullptr},
    {"limestone.ammonite",L"The Fossil Shell","This cave was a sea floor once.",
     Small,FitWall,5,10,10,0,&limestone::fossilShell,{},nullptr},
    {"limestone.shrine",L"The Chalk Shrine","A small chalk figure, with pearls left at its feet.",
     Small,FitFloor,3,7,10,0,&limestone::chalkShrine,{},nullptr},
    {"limestone.gour",L"The Perfect Gour","The clearest water in the galleries.",
     Small,FitFloor,4,5,9,0,&limestone::perfectGour,{},nullptr},
    {"limestone.carver",L"The Fallen Carver","A carver who stayed behind.",
     Small,FitFloor,5,5,10,0,&limestone::fallenCarver,{},limestone::carverTexts},
    {"limestone.helictites",L"The Helictite Knot","Stone that grew every way but down.",
     Small,FitFloor,3,10,9,0,&limestone::helictites,{},nullptr},
    {"limestone.hands",L"The Handprint Wall","Hands, pressed in chalk, around a door that was never cut.",
     Small,FitWall,5,9,9,0,&limestone::handprints,{},nullptr},
    {"limestone.echo",L"The Echo Pillar","The pillar is hollow, and the gallery answers through it.",
     Small,FitFloor,3,10,9,0,&limestone::echoPillar,{},nullptr},
    {"limestone.spring",L"The Rimpool Spring","A place to sit while the spring keeps time.",
     Small,FitFloor,3,5,9,0,&limestone::rimSpring,{},nullptr},
};
