// 2.2.224 points of interest, CONTENT A: Stillwater Reach (look 18). A black underground lake of islands and
// causeways under mist; dim teal. notes2222x\poi-a.md section 6.
namespace stillwater {
using namespace content_a;
inline Rgb stone(){return rgb(86,104,112);}
inline Rgb stoneL(){return rgb(124,140,144);}
inline Rgb plank(){return rgb(118,96,72);}
inline Rgb plankD(){return rgb(88,70,52);}
inline Rgb reed(){return rgb(150,150,96);}
inline Rgb pearl(){return rgb(236,236,240);}
inline Rgb sand(){return rgb(186,188,168);}
inline Rgb mist(){return rgb(200,236,230);}
// open and off the ways (water allowed)
inline bool okW(const K &k,int u,int v){return k.b.open(u,v) && !k.nearWay(u,v);}
// the water's surface over a cell, or -999 dry
inline int surf(const K &k,int u,int v){const Cell *c=k.b.cell(u,v);return c && (c->flags&Open) && c->water!=-128 && c->water>c->ground?int(c->water):-999;}
// the level the site's water stands at (the most common surface near a spot), or the ground there
inline int waterLevel(const K &k,int u0,int v0,int rad) {
    int best=-999,n=0;std::array<int,256> count{};
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){const int s=surf(k,u0+du,v0+dv);if(s>-999){const int c=++count[std::size_t(s+128)];if(c>n){n=c;best=s;}}}
    return best;
}
// make a disc a lake (where dry, sink it under `s`), keeping what is already water
inline void lake(K &k,int u0,int v0,float rad,int s,int depth) {
    const int R=int(rad)+1;
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){const float d=std::sqrt(float(du*du+dv*dv))+.7f*std::sin(float(du*3+dv*2)*.5f);if(d>rad)continue;
        const int U=u0+du,V=v0+dv;if(!okW(k,U,V))continue;if(surf(k,U,V)>-999)continue;k.b.pool(U,V,s,depth);}
}
// an island: stone from the lake floor up to `top`, rounded, a sand or moss top
inline void island(K &k,int u0,int v0,float rad,int top,Rgb crown) {
    const int R=int(rad)+1;
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){const float d=std::sqrt(float(du*du+dv*dv));if(d>rad+.3f)continue;
        const int U=u0+du,V=v0+dv;if(!okW(k,U,V))continue;const int g=k.gr(U,V);
        const int t=top-(d>rad-1.f?1:0);
        for(int h=g+1;h<t;++h)k.put(U,V,h,k.b.vary(stone(),U,V,h,5),Rock);
        if(t>g)k.put(U,V,t,k.b.vary(crown,U,V,t,4),Rock);}
}
// a causeway of stone two wide from (u0,v0) to (u1,v1) with its top at `top`
inline void causeway(K &k,int u0,int v0,int u1,int v1,int top) {
    const int n=std::max(std::abs(u1-u0),std::abs(v1-v0));
    for(int i=0;i<=n;++i){const int U=u0+(u1-u0)*i/std::max(1,n),V=v0+(v1-v0)*i/std::max(1,n);
        for(int du=0;du<=1;++du)for(int dv=0;dv<=1;++dv){const int X=U+du,Y=V+dv;if(!okW(k,X,Y))continue;const int g=k.gr(X,Y);
            for(int h=g+1;h<=top;++h)k.put(X,Y,h,h==top?k.b.vary(stoneL(),X,Y,h,3):stone(),Rock);}}
}
// a plank deck on posts at `top` over a box
inline void deck(K &k,int u0,int v0,int u1,int v1,int top) {
    for(int v=std::min(v0,v1);v<=std::max(v0,v1);++v)for(int u=std::min(u0,u1);u<=std::max(u0,u1);++u){
        if(!okW(k,u,v))continue;k.put(u,v,top,k.b.vary(((u+v)&1)?plank():plankD(),u,v,top,3),Wood);
        if((u==u0||u==u1) && (v==v0||v==v1)){const int g=k.gr(u,v);k.col(u,v,g+1,top-1,plankD(),Wood,0);}}
}
inline int baseLevel(K &k,int u,int v,int rad){const int w=waterLevel(k,u,v,rad);return w>-999?w:k.middle(rad,u,v);}
// ---- L1 The Mirror Lake (a still pool round one islet and its arch)
inline void mirrorLake(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int s=baseLevel(k,u,v,rad);
    lake(k,u,v,float(rad),s,4);
    island(k,u,v,3.5f,s+1,rgb(90,120,100));
    // the arch: two pillars and a half-ring over the islet, its keystone lit
    for(int side:{-3,3})k.col(u+side,v,s+2,s+7,stoneL(),Built,3);
    for(int t=0;t<=12;++t){const float a=3.14159f*float(t)/12.f;k.put(u+int(std::lround(std::cos(a)*3.f)),v,s+7+int(std::lround(std::sin(a)*3.f)),stoneL());}
    k.glow(u,v,s+10,b.shine());
    causeway(k,u,v+4,u,v+rad+2,s+1);
}
// ---- L2 The Serpent's Ring (arena: the Reach Serpent in the deep pool inside a ring of islets)
inline void serpentsRing(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int s=baseLevel(k,u,v,rad);
    lake(k,u,v,float(rad),s,6);
    for(int q=0;q<7;++q){const float a=float(q)*.8976f;const int pu=u+int(std::lround(std::cos(a)*9.f)),pv=v+int(std::lround(std::sin(a)*9.f));
        island(k,pu,pv,2.2f,s+1,rgb(100,116,96));
        const float a2=a+.45f;causeway(k,u+int(std::lround(std::cos(a2)*9.f)),v+int(std::lround(std::sin(a2)*9.f)),u+int(std::lround(std::cos(a2)*9.f)),v+int(std::lround(std::sin(a2)*9.f)),s);}
    island(k,u,v,2.f,s+2,stoneL());
    b.chest(u,v,2,0,s+3);
    b.guard(u+4,v,2);
    b.guard(u-9,v+3,0);
}
// ---- L3 The Drowned Chapel (puzzle: ring the bells in the order the tide marks show)
const wchar_t *const chapelTexts[]={L"Ring the bell",L"Read the tide pillar",L"Marks cut by the bell ringers, top to bottom: one line, then three, then two."};
inline void drownedChapel(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int s=baseLevel(k,u,v,rad);
    lake(k,u,v,float(rad),s,3);
    // the nave: stone walls standing in the water, a pitched roof
    const int u0=u-4,u1=u+4,v0=v-10,v1=v-1;
    for(int V=v0;V<=v1;++V)for(int U=u0;U<=u1;++U){if(!okW(k,U,V))continue;const int g=k.gr(U,V);
        const bool wall=U==u0||U==u1||V==v0||V==v1;
        if(wall)k.col(U,V,g+1,s+6,stone(),Built,4);else k.col(U,V,g+1,s,stone(),Built,3);}
    for(int t=0;t<=4;++t)for(int V=v0-1;V<=v1+1;++V){k.put(u0-1+t,V,s+7+t,rgb(70,76,90));k.put(u1+1-t,V,s+7+t,rgb(70,76,90));}
    for(int h=s+1;h<=s+3;++h){b.door(u,v1,h,rgb(60,70,80));b.door(u-1,v1,h,rgb(60,70,80));}
    b.chest(u,v0+3,2,Locked,s+1);
    // the bell tower at the front corner, three bells in its open top
    const int tu=u1+2,tv=v1+1;
    k.walls(tu-2,tv-2,tu+2,tv+2,s-3,s+13,stone());
    for(int h=s+10;h<=s+12;++h)for(int a=-1;a<=1;++a){k.put(tu+a,tv-2,h,{},Air);k.put(tu+a,tv+2,h,{},Air);}
    k.box(tu-2,tv-2,tu+2,tv+2,s+14,s+14,rgb(70,76,90));
    // the platform before the tower (dry), the bell ropes as parts
    deck(k,tu-3,tv+3,tu+3,tv+6,s+1);
    causeway(k,tu,tv+7,tu,tv+rad,s+1);
    const int bands[3]={1,2,3};
    const int turn=int(b.hash(8)%3u);
    for(int q=0;q<3;++q){const int n=bands[(q+turn)%3];const int slot=n==1?0:n==3?1:2;
        const int bu=tu-1+q;
        k.put(bu,tv,s+11,brass());k.put(bu,tv,s+12,brassD());
        for(int r=0;r<n;++r)k.put(bu,tv+1,s+12-r,brassD());   // the bands, counted on the bell's face
        b.part(bu,tv+4,slot,45,0,s+2);}
    // the tide pillar by the platform: one line, three, two
    const int pu=tu-5,pv=tv+5;
    k.col(pu,pv,k.gr(pu,pv)+1,s+9,stoneL(),Built,2);
    const int marks[6]={8,6,5,4,2,1};
    for(int m:marks)k.put(pu,pv+1,s+m,b.dark());
    b.read(pu,pv+2,45,1,s+2);
}
// ---- L4 The Stilt Village
inline void hutOnStilts(K &k,int u,int v,int top) {
    deck(k,u-2,v-2,u+2,v+2,top);
    k.walls(u-2,v-2,u+2,v+2,top+1,top+3,rgb(120,104,80),Wood);
    k.put(u,v+2,top+1,{},Air);k.put(u,v+2,top+2,{},Air);
    for(int t=0;t<=2;++t)for(int a=-3+t;a<=3-t;++a)for(int c=-3+t;c<=3-t;++c)if(std::abs(a)==3-t||std::abs(c)==3-t)k.put(u+a,v+c,top+4+t,k.b.vary(reed(),u+a,v+c,t,6),Leaf);
}
inline void stiltVillage(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int s=baseLevel(k,u,v,rad);
    lake(k,u,v,float(rad),s,3);
    const int top=s+2;
    const int hu[5]={0,-7,7,-5,6},hv[5]={-6,-1,-2,6,6};
    for(int q=0;q<5;++q)hutOnStilts(k,u+hu[q],v+hv[q],top);
    // plank walks between them and out to the front shore
    for(int q=1;q<5;++q){const int du=hu[q],dv=hv[q];const int n=std::max(std::abs(du),std::abs(dv));
        for(int i=0;i<=n;++i)k.put(u+du*i/n,v+dv*i/n,top,plank(),Wood);}
    for(int t=0;t<=rad+2;++t)k.put(u,v+t,top,plankD(),Wood);
    for(int t=-2;t<=2;++t){k.put(u+t,v+2,top+1,plankD(),Wood);}
    b.chest(u,v-6,1,0,top+1);
    b.scenery(u+2,v+2,46,top+1);
    b.guard(u-7,v+1,0);
    b.guard(u+6,v+8,0);
}
// ---- L5 Pearl Atoll (a ring of sand round a lagoon of pearl clams; Old Shellmaw keeps it)
inline void pearlAtoll(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int s=baseLevel(k,u,v,rad);
    lake(k,u,v,float(rad),s,4);
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){const float d=std::sqrt(float(du*du+dv*dv))+.6f*std::sin(float(du+dv*2));
        const int U=u+du,V=v+dv;if(!okW(k,U,V))continue;const int g=k.gr(U,V);
        if(d>=6.5f && d<=10.f){const int t=s+1+(d>7.5f && d<9.f?1:0);for(int h=g+1;h<=t;++h)k.put(U,V,h,h==t?k.b.vary(sand(),U,V,h,4):stone(),Rock);}}
    for(int q=0;q<7;++q){const float a=float(q)*.9f;const int pu=u+int(std::lround(std::cos(a)*3.f)),pv=v+int(std::lround(std::sin(a)*3.f));
        k.put(pu,pv,s,pearl());k.put(pu+1,pv,s,rgb(200,196,206));}
    b.chest(u,v-8,1,0,s+3);
    b.guard(u+8,v,1);
    b.guard(u-8,v+2,0);
}
// ---- M6 The Lantern Causeway (secret: the one dark lantern)
const wchar_t *const lanternTexts[]={L"Light the dark lantern",L"",L""};
inline void lanternCauseway(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    lake(k,0,0,float(b.r),s,2);
    causeway(k,-1,-b.r,-1,b.r,s+1);
    const int dark=int(b.hash(3)%4u);
    for(int q=0;q<4;++q){const int pv=-b.r+2+q*4,pu=(q&1)?-3:2;
        k.col(pu,pv,k.gr(pu,pv)+1,s+3,stone(),Built,2);
        if(q==dark){k.put(pu,pv,s+4,b.dark());b.part(pu+(pu<0?1:-1),pv,0,45,0,s+2);
            b.door(pu+(pu<0?1:-1),pv+1,s+1,stone());b.chest(pu+(pu<0?1:-1),pv+1,1,Locked,s+1);}
        else k.glow(pu,pv,s+4,b.shine());}
}
// ---- M7 The Mist Gate
inline void mistGate(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    island(k,0,0,4.f,s+1,rgb(96,118,100));
    for(int side:{-2,2}){k.col(side,0,s+2,s+12,stoneL(),Rock,4);k.col(side,1,s+2,s+9,stone(),Rock,4);}
    for(int q=0;q<5;++q)k.glow(0,int(k.hs(q,1)%3u)-1,s+3+q*2,rgb(150,196,190));
}
// ---- M8 The Ferry Landing
inline void ferryLanding(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    deck(k,-1,-b.r+1,1,b.r-1,s+1);
    k.boat(3,-3,7,2,s,plank(),plankD());
    k.col(-2,b.r-2,s+2,s+6,plankD(),Wood,0);k.put(-2,b.r-3,s+6,plankD(),Wood);k.put(-2,b.r-3,s+5,brass());
    k.crate(-3,-1,s+2);
    b.chest(0,-b.r+2,0,0,s+2);
}
// ---- M9 The Sunken Giant (a statue up to its shoulders in the lake; its hand an island)
inline void sunkenGiant(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    lake(k,0,0,float(b.r),s,4);
    k.box(-5,-3,5,1,s-2,s+3,stone());
    k.blobC(0.f,-1.f,float(s+8),3.6f,3.2f,4.2f,stoneL(),Built,5);
    k.glow(-1,2,s+9,b.shine());k.glow(1,2,s+9,b.shine());
    for(int dv=2;dv<=6;++dv)for(int du=5;du<=8;++du)k.col(du,dv,k.gr(du,dv)+1,s+1,stoneL(),Built,4);
    for(int du=5;du<=8;++du)k.put(du,7,s+2,stoneL());
}
// ---- M10 The Lily Garden
inline void lilyGarden(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    lake(k,0,0,float(b.r),s,1);
    for(int dv=-b.r;dv<=b.r;++dv)for(int du=-b.r;du<=b.r;++du){if(du*du+dv*dv>b.r*b.r || surf(k,du,dv)<=-999)continue;
        const unsigned h=k.hs(du,dv,4)%7u;if(h==0)k.put(du,dv,s,rgb(70,110,80),Leaf);else if(h==1){k.put(du,dv,s,rgb(70,110,80),Leaf);k.glow(du,dv,s+1,rgb(230,240,250));}}
}
// ---- M11 The Turtle Shell
inline void turtleShell(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    island(k,0,0,float(b.r)-1.f,s+1,sand());
    k.blob(0.f,0.f,float(s+1),5.f,4.f,4.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        if(H<=s+1)return false;const float x=float(U)/5.f,y=float(V)/4.f,z=float(H-s-1)/4.f;
        if(x*x+y*y+z*z<.6f)return false;if(V>0 && std::abs(U)<=1 && H<=s+4)return false;
        c=((U+V)%3==0)?rgb(90,96,70):k.b.vary(rgb(120,124,92),U,V,H,6);t=Built;return true;});
    b.chest(0,-1,1,0,s+2);
    b.guard(3,4,0);
}
// ---- M12 The Merman Shrine
inline void mermanShrine(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,-1.f,float(g+1),2.2f,1.8f,2.f,stone(),Rock,6);
    for(int t=0;t<5;++t)k.put(-2+t,-1,g+4+(t==2),rgb(90,170,200));   // the fish
    k.put(3,-1,g+5,rgb(90,170,200));k.put(3,-1,g+3,rgb(90,170,200));
    for(int q=0;q<8;++q){const float a=float(q)*.8f;const int pu=int(std::lround(std::cos(a)*float(q)*.4f)),pv=1+int(std::lround(std::sin(a)*float(q)*.4f));k.put(pu,pv,g+1,q%2?pearl():rgb(230,150,150));}
    b.scenery(0,2,45);
    b.guard(3,3,0);
}
// ---- small ones
inline void lanternBoat(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    lake(k,0,0,float(b.r),s,2);
    k.boat(0,-3,6,1,s,plank(),plankD());
    k.col(0,0,s+1,s+3,plankD(),Wood,0);k.glow(0,0,s+4,rgb(255,210,140));
    k.col(0,4,k.gr(0,4)+1,s+2,plankD(),Wood,0);
}
inline void loneClam(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g),2.f,2.f,1.f,stone(),Rock,5);
    k.blob(0.f,0.f,float(g+2),1.8f,1.4f,1.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=k.b.vary(pearl(),U,V,H,5);t=Built;return H!=g+2||std::abs(V)>0;});
    b.chest(0,0,0,0,g+2);
}
inline void mooringPost(Build &b) {
    K k(b);
    const int g=k.middle(1);
    k.col(0,0,g+1,g+4,plankD(),Wood,0);k.put(0,0,g+5,plank(),Wood);
    for(int t=1;t<=4;++t)k.put(0,t,g+3-t/2,reed(),Leaf);
}
const wchar_t *const tideTexts[]={L"Read the tide stone",L"\"High. High. Low. The year the lake came up to the door.\""};
inline void tideStone(Build &b) {
    K k(b);
    const int g=k.middle(1);
    k.col(0,0,g+1,g+6,stoneL(),Rock,3);k.col(1,0,g+1,g+5,stone(),Rock,3);
    for(int h=g+2;h<=g+5;h+=1)if(h%2==0)k.put(0,1,h,b.dark());
    b.read(0,2,45,0);
}
const wchar_t *const fisherTexts[]={L"Read the note",L"\"The big one is still out there. Tomorrow.\""};
inline void fisher(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.skeleton(-3,0,g+1);
    k.line(0.f,0.f,float(g+1),3.f,3.f,float(g+4),.4f,plankD(),Wood);
    b.read(0,2,44,0);
    b.chest(-3,-2,0);
}
inline void mistSpring(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,1.8f,g,1,stone(),0);
    for(int h=2;h<=8;h+=3)k.glow(int(k.hs(h)%3u)-1,int(k.hs(h,1)%3u)-1,g+h,rgb(150,196,190));
}
inline void fishTotem(Build &b) {
    K k(b);
    const int g=k.middle(1);
    k.col(0,0,g+1,g+6,plankD(),Wood,0);
    for(int t=-2;t<=2;++t)k.put(t,0,g+7,rgb(90,150,170));k.put(-3,0,g+8,rgb(90,150,170));k.put(-3,0,g+6,rgb(90,150,170));k.put(1,1,g+7,b.dark());
}
inline void quietIsle(Build &b) {
    K k(b);
    const int s=baseLevel(k,0,0,b.r);
    island(k,0,0,2.5f,s+1,rgb(90,120,96));
    k.col(0,0,s+2,s+3,plankD(),Wood,0);k.box(1,1,2,1,s+2,s+2,stoneL());
}
}   // namespace stillwater
constexpr Def stillwaterSet[]={
    {"stillwater.mirror",L"The Mirror Lake","Water so still the arch is a ring.",
     Large,FitRegion,24,14,10,0,&stillwater::mirrorLake,{},nullptr},
    {"stillwater.serpent",L"The Serpent's Ring","The islands form a ring around the deep water. Something lives in it.",
     Large,FitRegion,24,10,9,1,&stillwater::serpentsRing,{},nullptr},
    {"stillwater.chapel",L"The Drowned Chapel","The tide marks told the bell ringers what to ring.",
     Large,FitRegion,24,18,9,0,&stillwater::drownedChapel,
     {PuzzleOrder,3,"012",0,L"The bells clash, and fall quiet.",L"The bells ring true, and the chapel door swings in on the water."},stillwater::chapelTexts},
    {"stillwater.stilts",L"The Stilt Village","Frogmen built a village where nothing else could stand.",
     Large,FitRegion,24,12,10,0,&stillwater::stiltVillage,{},nullptr},
    {"stillwater.atoll",L"Pearl Atoll","Every clam in the lagoon holds a pearl, and the crabs know it.",
     Large,FitRegion,24,8,9,1,&stillwater::pearlAtoll,{},nullptr},
    {"stillwater.causeway",L"The Lantern Causeway","One lamp on the causeway never lit.",
     Medium,FitWater,7,7,9,0,&stillwater::lanternCauseway,
     {PuzzleOrder,1,"0",0,L"",L"The lantern catches, and a stone at its foot slides away."},stillwater::lanternTexts},
    {"stillwater.mistgate",L"The Mist Gate","The mist comes from between the stones.",
     Medium,FitWater,5,13,9,0,&stillwater::mistGate,{},nullptr},
    {"stillwater.landing",L"The Ferry Landing","The ferry bell still hangs.",
     Medium,FitWater,6,7,10,0,&stillwater::ferryLanding,{},nullptr},
    {"stillwater.giant",L"The Sunken Giant","A giant stands up to its shoulders in the lake.",
     Medium,FitWater,7,14,9,0,&stillwater::sunkenGiant,{},nullptr},
    {"stillwater.lilies",L"The Lily Garden","Pale lilies, blooming in the dark.",
     Medium,FitWater,6,5,10,0,&stillwater::lilyGarden,{},nullptr},
    {"stillwater.shell",L"The Turtle Shell","Something lived in this shell, then someone else did.",
     Medium,FitWater,6,8,9,0,&stillwater::turtleShell,{},nullptr},
    {"stillwater.shrine",L"The Merman Shrine","The mermen leave shells for the lake.",
     Medium,FitWater,4,7,9,0,&stillwater::mermanShrine,{},nullptr},
    {"stillwater.boat",L"The Lantern Boat","A boat waiting for its rower.",
     Small,FitWater,4,6,10,0,&stillwater::lanternBoat,{},nullptr},
    {"stillwater.clam",L"The Lone Clam","One clam, too big to be alone.",
     Small,FitWater,3,5,9,0,&stillwater::loneClam,{},nullptr},
    {"stillwater.mooring",L"The Mooring Post","The rope goes down, and down.",
     Small,FitWater,3,6,9,0,&stillwater::mooringPost,{},nullptr},
    {"stillwater.tide",L"The Tide Stone","Marks of a lake that rises and falls.",
     Small,FitWater,3,7,9,0,&stillwater::tideStone,{},stillwater::tideTexts},
    {"stillwater.fisher",L"The Fisher","He was still waiting for the big one.",
     Small,FitWater,4,6,10,0,&stillwater::fisher,{},stillwater::fisherTexts},
    {"stillwater.mistspring",L"The Mist Spring","Here the mist is born.",
     Small,FitFloor,3,10,9,0,&stillwater::mistSpring,{},nullptr},
    {"stillwater.totem",L"The Fish Totem","A frogman's sign: good fishing.",
     Small,FitWater,3,9,9,0,&stillwater::fishTotem,{},nullptr},
    {"stillwater.isle",L"The Quiet Isle","The quietest place in the reach.",
     Small,FitWater,4,5,9,0,&stillwater::quietIsle,{},nullptr},
};
