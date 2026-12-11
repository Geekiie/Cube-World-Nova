// 2.2.224 points of interest, CONTENT A: The Bat Roost (look 25). Towering domes, guano slopes and ledges climbing
// toward a ceiling of bats; dark. notes2222x\poi-a.md section 8.
namespace batroost {
using namespace content_a;
inline Rgb guano(){return rgb(170,160,132);}
inline Rgb guanoD(){return rgb(128,118,96);}
inline Rgb carved(){return rgb(112,108,104);}
inline Rgb carvedD(){return rgb(84,80,78);}
inline Rgb batC(){return rgb(44,36,38);}
inline Rgb batW(){return rgb(64,50,52);}
// a bat hanging under the roof at (u, v): feet at `top`, body two below, wings folded or half spread
inline void hangingBat(K &k,int u,int v,int top,bool spread){
    k.put(u,v,top,batW());k.put(u,v,top-1,batC());k.put(u,v,top-2,batC());
    if(spread){k.put(u+1,v,top-1,batW());k.put(u-1,v,top-1,batW());}
}
// bats hanging from the roof over a disc, `every` the chance divisor
inline void roostRoof(K &k,int u0,int v0,int rad,int every,unsigned salt){
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){if(du*du+dv*dv>rad*rad)continue;const int U=u0+du,V=v0+dv;
        if(!k.b.open(U,V) || k.hs(U,V,salt)%unsigned(every)!=0)continue;const int top=k.rf(U,V)-1,g=k.gr(U,V);
        if(top-g<8)continue;hangingBat(k,U,V,top,k.hs(U,V,salt+1)%3u==0);}
}
// a crouched gargoyle facing +v (turned by the frame's quarter turns): plinth top at h
inline void gargoyle(K &k,int u,int v,int h,bool lit,int dir=1){
    const Rgb s=carved(),d=carvedD();
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)k.put(u+du,v+dv,h,d,Rock);              // haunches
    for(int du=-1;du<=1;++du)k.put(u+du,v,h+1,s,Rock);k.put(u,v-dir,h+1,s,Rock);k.put(u,v,h+2,s,Rock);k.put(u,v-dir,h+2,s,Rock);
    k.put(u,v+dir,h+1,d,Rock);k.put(u-1,v+dir,h,s,Rock);k.put(u+1,v+dir,h,s,Rock);             // claws on the edge
    k.put(u,v,h+3,s,Rock);k.put(u,v+dir,h+3,s,Rock);                                            // the head, pushed forward
    k.put(u-1,v,h+4,d,Rock);k.put(u+1,v,h+4,d,Rock);                                            // horns
    for(int t=1;t<=2;++t){k.put(u-1-t,v-dir,h+1+t,d,Rock);k.put(u+1+t,v-dir,h+1+t,d,Rock);}     // the wings, half raised
    if(lit){k.glow(u-0,v+dir*2,h+3,k.b.shine());}else k.put(u,v+dir*2,h+3,d,Rock);
}
// a dune of guano: a low mound
inline void dune(K &k,float u,float v,float a,float bb,float c){
    const int g=k.middle(int(std::max(a,bb)),int(u),int(v));
    k.blob(u,v,float(g),a,bb,c,[&](int U,int V,int H,Rgb &col,unsigned char &t){if(H<=g || !k.ok(U,V))return false;col=k.b.vary((H+U)%4?guano():guanoD(),U,V,H,6);t=Rock;return true;});
}
// ---- L1 The Spire of Ledges (a stepped spire with a ledge path winding round it to a bone nest on top)
inline void spire(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    int least=999;for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du)if(b.open(u+du,v+dv))least=std::min(least,k.rf(u+du,v+dv)-g);
    const int turns=3;const int rise=std::clamp((least-10)/turns,3,8);const int Rmax=std::min(rad,9);
    // ring k of the path (Rmax-2k .. Rmax-2k-1) climbs `rise` once round; the spire's rock under it
    for(int dv=-Rmax;dv<=Rmax;++dv)for(int du=-Rmax;du<=Rmax;++du){
        const float d=std::sqrt(float(du*du+dv*dv));if(d>float(Rmax)+.4f)continue;
        const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const int ring=std::min(turns,int((float(Rmax)+.4f-d)/2.f));
        float th=std::atan2(float(dv),float(du));if(th<0)th+=6.2832f;
        const int top=ring>=turns?g+rise*turns:g+ring*rise+int(th/6.2832f*float(rise));
        const bool lip=(float(Rmax)+.4f-d)-2.f*float(ring)<.9f && ring<turns;   // the ledge's crumbling outer lip
        for(int h=g+1;h<=top;++h)k.put(U,V,h,h==top?(lip?carvedD():k.b.vary(guano(),U,V,h,5)):k.b.vary(b.main(),U,V,h,6),Rock);
    }
    // a thin pinnacle over the top, the bone nest round its foot
    const int t=g+rise*turns;
    k.pil(u,v,t+1,t+6,1.2f,b.second(),Rock,5);k.put(u,v,t+7,b.second(),Rock);
    for(int q=0;q<14;++q){const float a=float(q)*.45f;const int U=u+int(std::lround(std::cos(a)*2.6f)),V=v+int(std::lround(std::sin(a)*2.6f));k.put(U,V,t+1,q%3?bone():rgb(110,86,60),q%3?Built:Wood);}
    b.chest(u+2,v,1,0,t+1);
    b.guard(u+Rmax+2,v+2,0);
}
// ---- L2 The Matron's Chimney (arena: guano slopes round a round floor; the Roost Matron hangs above)
inline void matronsChimney(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // guano slopes rising toward the rim, a gap in front
    for(int dv=-rad;dv<=rad;++dv)for(int du=-rad;du<=rad;++du){const float d=std::sqrt(float(du*du+dv*dv));if(d<7.f||d>float(rad))continue;
        if(dv>0 && std::abs(du)<=2)continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const int top=g+int((d-7.f)*1.1f)+int(k.hs(U,V)%2u);for(int h=g+1;h<=top;++h)k.put(U,V,h,k.b.vary((h&1)?guano():guanoD(),U,V,h,6),Rock);}
    // the ledge at the back with the chest, the slope its stair
    for(int du=-2;du<=2;++du)for(int dv=-rad;dv<=-rad+2;++dv){const int U=u+du,V=v+dv;if(k.ok(U,V))k.col(U,V,k.gr(U,V)+1,g+5,b.vary(b.main(),U,V,0,5),Rock);}
    b.chest(u,v-rad+1,2,0,g+6);
    roostRoof(k,u,v,rad,4,11);
    for(int q=0;q<9;++q){const int U=u+int(k.hs(q,4)%9u)-4,V=v+int(k.hs(q,5)%9u)-4;if(k.ok(U,V))k.inlay(U,V,guanoD());}
    b.guard(u,v,2);
    b.guard(u+4,v-3,0);
    b.guard(u-4,v-3,0);
}
// ---- L3 The Gargoyle Gallery (puzzle: wake the three gargoyles whose eyes are lit; a vault opens)
const wchar_t *const galleryTexts[]={L"Wake the gargoyle",L"Read the plinth",L"Cut in the plinth: \"Those who watch still see. Wake every watcher, and the gallery opens.\""};
inline void gargoyleGallery(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // two ledges along the sides, three plinths on each; the vault at the far end (-v)
    const int lit=int(b.hash(6)%20u);   // which three of six (one of twenty ways)
    int pick[6]={0,0,0,0,0,0};{int n=0;for(int m=0;m<64 && n<=lit;++m){if(((m&1)+((m>>1)&1)+((m>>2)&1)+((m>>3)&1)+((m>>4)&1)+((m>>5)&1))!=3)continue;if(n==lit)for(int i=0;i<6;++i)pick[i]=(m>>i)&1;++n;}}
    int slot=0;
    for(int q=0;q<6;++q){const int side=q<3?-1:1,pu=u+side*6,pv=v-5+(q%3)*5;
        for(int du=-1;du<=1;++du)for(int dv=-2;dv<=2;++dv){const int U=pu+du+side,V=pv+dv;if(k.ok(U,V))k.col(U,V,k.gr(U,V)+1,g+2,b.vary(b.second(),U,V,0,5),Rock);}   // the ledge
        k.box(pu-1,pv-1,pu+1,pv+1,g+1,g+3,carvedD(),Rock,3);   // the plinth
        // the gargoyle on it, facing the aisle
        const Rgb s=carved();
        for(int du=-1;du<=1;++du)k.put(pu+du,pv,g+4,carvedD(),Rock);
        k.put(pu,pv,g+5,s,Rock);k.put(pu,pv,g+6,s,Rock);k.put(pu-side,pv,g+6,s,Rock);k.put(pu,pv-1,g+7,carvedD(),Rock);k.put(pu,pv+1,g+7,carvedD(),Rock);
        for(int t=1;t<=2;++t){k.put(pu+side,pv-t,g+5+t,carvedD(),Rock);k.put(pu+side,pv+t,g+5+t,carvedD(),Rock);}
        if(pick[q]){k.glow(pu-side,pv,g+6,b.shine());b.part(pu-side*2,pv,slot++,45,0,g+1);}}
    // the vault: a stone room at the end, its door shut
    const int v0=v-rad+1,v1=v-9;
    for(int V=v0-1;V<=v1;++V)for(int U=u-3;U<=u+3;++U){if(!k.ok(U,V))continue;const bool wall=U==u-3||U==u+3||V==v0-1||V==v1;
        if(wall)k.col(U,V,g+1,g+6,b.vary(b.main(),U,V,0,6),Rock);else k.put(U,V,g+7,b.main(),Rock);}
    for(int h=g+1;h<=g+3;++h)for(int a=-1;a<=1;++a)b.door(u+a,v1,h,carvedD());
    b.chest(u,v0+1,2,Locked,g+1);
    b.read(u,v+7,45,1,g+1);
}
// ---- L4 The Hanging Colony (a dome thick with hanging bats over guano dunes)
inline void hangingColony(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    roostRoof(k,u,v,rad+4,2,21);
    for(int q=0;q<6;++q){const float a=float(q)*1.05f+.3f,d=4.f+float(k.hs(q,8)%5u);dune(k,float(u)+std::cos(a)*d,float(v)+std::sin(a)*d,3.f+float(k.hs(q)%3u),2.5f,1.5f+float(k.hs(q,2)%2u));}
    for(int q=0;q<16;++q){const int U=u+int(k.hs(q,3)%21u)-10,V=v+int(k.hs(q,4)%21u)-10;if(k.ok(U,V))k.put(U,V,k.gr(U,V)+1,guanoD(),Rock);}
    // a few dim glow spots, eyes in the dark
    for(int q=0;q<6;++q){const int U=u+int(k.hs(q,6)%17u)-8,V=v+int(k.hs(q,7)%17u)-8;const int top=k.rf(U,V);if(top>-999 && k.ok(U,V)){k.glow(U,V,top-3,rgb(200,90,70));}}
}
// ---- L5 The Old Belfry (a ruined bell tower built into the cave; the bats moved in)
inline void oldBelfry(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    const int room=std::max(14,k.room(u,v,3));const int top=g+std::min(20,room-4);
    const Rgb st=rgb(118,112,104),stD=rgb(90,86,80);
    // the tower: 7 square, walls broken down on one side, a door at the front, a ruined chapel stump behind
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){if(std::abs(du)!=3 && std::abs(dv)!=3)continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        int h1=top-(du==3?int(k.hs(U,V)%8u)+4:int(k.hs(U,V)%2u));
        for(int h=g+1;h<=h1;++h){if(dv==3 && std::abs(du)<=1 && h<=g+4)continue;if(std::abs(dv)<=1 && std::abs(du)==3 && h>=top-5 && h<=top-3)continue;
            k.put(U,V,h,((h-g)%4==0)?stD:k.b.vary(st,U,V,h,5),Built);}}
    // the bell room floor (rafters) and the bell
    for(int du=-2;du<=2;++du)k.put(u+du,v,top-6,woodD(),Wood);for(int dv=-2;dv<=2;++dv)k.put(u,v+dv,top-6,woodD(),Wood);
    k.blob(float(u),float(v),float(top-3),1.8f,1.8f,2.2f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<top-4)return false;const float dx=float(U-u),dy=float(V-v);if(dx*dx+dy*dy<1.f && H<top-2)return false;c=brassD();t=Built;return true;});
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du)if((du+dv)&1)hangingBat(k,u+du,v+dv,top-7,false);
    // the chapel stump behind (-v), its pews long fallen
    for(int dv=-9;dv<=-4;++dv)for(int du=-4;du<=4;++du){if(std::abs(du)!=4 && dv!=-9)continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        const int h1=g+1+int(k.hs(U,V,4)%4u);for(int h=g+1;h<=h1;++h)k.put(U,V,h,k.b.vary(st,U,V,h,6),Built);}
    for(int q=0;q<3;++q)k.put(u-2+q*2,v-6,g+1,woodD(),Wood);
    dune(k,float(u+5),float(v+2),2.f,3.f,1.5f);
    b.chest(u,v-1,1,0,g+1);
    b.guard(u-6,v-6,0);
    b.guard(u+6,v-3,0);
}
// ---- M6 The Guano Diggings
inline void guanoDiggings(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    for(int t=-b.r+1;t<=b.r-1;++t){if(k.ok(t,-1))k.inlay(t,-1,rgb(80,70,60));if(k.ok(t,1))k.inlay(t,1,rgb(80,70,60));if(t%2==0 && k.ok(t,0))k.inlay(t,0,woodD());}
    for(int q=0;q<2;++q){const int cu=-4+q*7;k.box(cu-1,-1,cu+1,1,g+1,g+2,woodC(),Wood,4);k.box(cu,0,cu,0,g+2,g+2,guano(),Rock,4);}   // carts, one full
    dune(k,-2.f,-4.f,3.f,2.f,2.f);
    for(int q=0;q<3;++q)k.put(3+q,3,g+1,rgb(190,170,120),Leaf);
    k.col(5,4,g+1,g+3,woodD(),Wood,0);k.put(5,5,g+3,rgb(130,130,140));   // a shovel against the sacks
    // the shed
    k.walls(-6,3,-3,6,g+1,g+3,woodC(),Wood,4);k.put(-5,3,g+1,{},Air);k.put(-5,3,g+2,{},Air);k.box(-6,3,-3,6,g+4,g+4,woodD(),Wood,3);
    b.chest(-4,5,0,0,g+1);
}
// ---- M7 The Echo Chamber (a smooth dome over a round floor, a door at the front)
inline void echoChamber(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    const float R=float(std::min(6,b.r-1));
    for(int h=g+1;h<=g+int(R)+1;++h)for(int dv=-int(R)-1;dv<=int(R)+1;++dv)for(int du=-int(R)-1;du<=int(R)+1;++du){
        const float d=std::sqrt(float(du*du+dv*dv)+float((h-g-1)*(h-g-1)));if(d<R-.5f||d>R+.6f)continue;
        if(dv>0 && std::abs(du)<=1 && h<=g+3)continue;if(dv<0 && std::abs(du)<=1 && h<=g+3)continue;
        k.put(du,dv,h,k.b.vary(b.second(),du,dv,h,3),Rock);}
    k.glow(0,0,g+int(R)-1,rgb(180,170,200));
    k.disc(0,0,1.5f,g,b.accent(),Rock,2);
}
// ---- M8 The Fruit Bat Orchard (pale fungus trees with glowing fruit; the Great Fruit Bat feeds)
inline void fruitOrchard(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int q=0;q<5;++q){const float a=float(q)*1.26f;const int U=int(std::lround(std::cos(a)*4.5f)),V=int(std::lround(std::sin(a)*4.5f));if(!k.clearDisc(U,V,1,4))continue;
        const int tall=4+int(k.hs(q)%3u);k.shroom(U,V,tall,2.2f,rgb(210,206,190),rgb(196,190,200));
        for(int t=0;t<3;++t){const int du=int(k.hs(q,t)%3u)-1,dv=int(k.hs(q,t+5)%3u)-1;k.glow(U+du*2,V+dv*2,k.gr(U,V)+tall,rgb(250,170,120));}}
    for(int q=0;q<6;++q){const int U=int(k.hs(q,9)%9u)-4,V=int(k.hs(q,10)%9u)-4;if(k.ok(U,V))k.put(U,V,k.gr(U,V)+1,rgb(200,120,90));}   // fallen fruit
    b.chest(0,0,1,0,g+1);
    b.guard(2,2,1);
}
// ---- M9 The Giant's Bones (a bat as big as a house, its wings spread on the floor)
inline void giantsBones(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.line(0.f,-5.f,float(g+1),0.f,4.f,float(g+1),.6f,bone());                     // the spine
    for(int t=-1;t<=2;++t){k.put(-1,t,g+2,bone());k.put(1,t,g+2,bone());}          // ribs
    k.blobC(0.f,-6.5f,float(g+2),1.4f,1.8f,1.4f,bone(),Built,3);k.put(-1,-8,g+2,rgb(30,30,30));k.put(1,-8,g+2,rgb(30,30,30));   // the skull
    k.put(-1,-6,g+4,bone());k.put(1,-6,g+4,bone());k.put(-1,-6,g+5,bone());k.put(1,-6,g+5,bone());   // ears
    for(int s:{-1,1}){
        k.line(0.f,-2.f,float(g+1),float(s*4),-4.f,float(g+1),.4f,bone());          // the arm
        for(int f=0;f<4;++f){const float a=-1.2f+float(f)*.55f;k.line(float(s*4),-4.f,float(g+1),float(s*4)+float(s)*std::cos(a)*6.f,-4.f+std::sin(a)*6.f+2.f,float(g+1),.35f,bone());}
        k.line(0.f,3.f,float(g+1),float(s*2),6.f,float(g+1),.4f,bone());}            // legs
}
// ---- M10 The Shriek Rift (a tall narrow rift in the wall, small ledges up its sides)
inline void shriekRift(Build &b) {
    K k(b);
    const int w=k.wallAt(0);if(w<=-999)return;
    const int g=k.gr(0,w+1)>-999?k.gr(0,w+1):b.g0;
    const int high=std::clamp(k.rf(0,w+1)-g+4,10,22);
    for(int d=0;d<6;++d)for(int a=-1;a<=1;++a)k.dig(a,w-d,g,g+high-std::abs(a)*2-d/3);
    for(int d=1;d<6;d+=2)for(int s:{-2,2}){const int h=g+3+d*2;k.put(s/2,w-d,h,b.second(),Rock);}
    for(int d=0;d<6;++d)if(d%2==0)hangingBat(k,0,w-d,g+high-d/3-1,d==2);
    b.guard(0,w+2,0);
}
// ---- M11 The Gargoyle's Perch (a ledge of rock with one big gargoyle over a chest)
inline void gargoylePerch(Build &b) {
    K k(b);
    const int g=k.middle(3);
    for(int dv=-2;dv<=1;++dv)for(int du=-2;du<=2;++du)if(std::abs(du)+std::abs(dv)<4)k.col(du,dv,g+1,g+3,k.b.vary(b.second(),du,dv,0,5),Rock,5);
    gargoyle(k,0,-1,g+4,true);
    b.chest(0,3,1,0,g+1);
    b.guard(3,3,0);
}
// ---- M12 The Moth Pool
inline void mothPool(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,3.f,g,2,b.second(),0);
    for(int q=0;q<6;++q){const float a=float(q)*1.05f;const int U=int(std::lround(std::cos(a)*4.5f)),V=int(std::lround(std::sin(a)*4.5f));if(k.ok(U,V)){k.shroom(U,V,1,.6f,rgb(170,180,170),rgb(120,220,200),Glow);}}
    for(int q=0;q<8;++q)k.glow(int(k.hs(q)%7u)-3,int(k.hs(q,1)%7u)-3,g+2+int(k.hs(q,2)%4u),rgb(240,236,220));
}
// ---- small ones
inline void boneNest(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.ring(0,0,1.f,2.4f,g+1,g+1,woodD(),Wood,6);
    for(int q=0;q<8;++q){const float a=float(q)*.8f;k.put(int(std::lround(std::cos(a)*2.f)),int(std::lround(std::sin(a)*2.f)),g+2,q%2?bone():woodC(),q%2?Built:Wood);}
    k.put(0,0,g+1,bone());
}
inline void loneGargoyle(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.pil(0,0,g+1,g+3,1.2f,b.second(),Rock,5);
    gargoyle(k,0,0,g+4,false);
}
const wchar_t *const climberTexts[]={L"Read the note",L"\"The ledges crumble. Test every one. I tested every one but the last.\""};
inline void fallenClimber(Build &b) {
    K k(b);
    const int g=k.middle(3);
    k.skeleton(0,0,g+1);
    for(int t=0;t<6;++t)k.put(2+t/2,-1-t%3+(t>2?1:0),g+1,rgb(170,150,110),Leaf);   // the coiled rope
    b.read(-2,1,44,0,g+1);
    b.chest(2,2,0,0,g+1);
}
inline void batShrine(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g+1),1.6f,1.2f,1.6f,b.second(),Rock,5);
    const int h=g+3;k.put(0,0,h+1,batC());k.put(0,0,h+2,batC());for(int t=1;t<=2;++t){k.put(-t,0,h+2-t/2,batW());k.put(t,0,h+2-t/2,batW());}
    for(int s:{-2,2})k.candle(s,1,g+1,1);
}
inline void ledgeLamp(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.col(0,0,g+1,g+4,woodD(),Wood,0);k.put(1,0,g+4,woodD(),Wood);k.glow(1,0,g+3,flame());
    for(int a=-2;a<=0;++a)k.put(a,2,g+1,woodC(),Wood);
}
inline void pupHollow(Build &b) {
    K k(b);
    int w[7];for(int a=-3;a<=3;++a)w[a+3]=k.wallAt(a);
    if(k.alcove(-3,3,3,6)<=-999)return;
    for(int a=-3;a<=3;++a){if(w[a+3]<=-999)continue;for(int d=0;d<3;++d){const int V=w[a+3]-d;const int top=k.rf(a,V);if(top<=-999 || k.hs(a,d,3)%2u)continue;
        k.put(a,V,top-1,batW());k.put(a,V,top-2,batC());}}
}
inline void echoStone(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blob(0.f,0.f,float(g+2),1.6f,1.f,2.5f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(U==0 && H==g+3)return false;c=k.b.vary(b.second(),U,V,H,5);t=Rock;return H>g;});
}
inline void guanoCache(Build &b) {
    K k(b);
    const int g=k.middle(3);
    dune(k,0.f,-1.f,2.5f,2.f,2.f);
    b.chest(0,2,0,0,g+1);
}
}   // namespace batroost
constexpr Def batRoostSet[]={
    {"bat.spire",L"The Spire of Ledges","The highest perch in the roost, and something keeps its treasures there.",
     Large,FitRegion,24,20,10,0,&batroost::spire,{},nullptr},
    {"bat.chimney",L"The Matron's Chimney","The matron hangs where the chimney narrows.",
     Large,FitRegion,24,16,9,1,&batroost::matronsChimney,{},nullptr},
    {"bat.gallery",L"The Gargoyle Gallery","The gargoyles always looked at where they hid things.",
     Large,FitRegion,24,10,9,0,&batroost::gargoyleGallery,
     {PuzzleAll,3,nullptr,0,L"Stone grinds as the gargoyle stirs.",L"The last watcher stirs, and the vault door grinds aside."},batroost::galleryTexts},
    {"bat.colony",L"The Hanging Colony","Thousands of bats, asleep. Walk softly.",
     Large,FitRegion,24,14,10,0,&batroost::hangingColony,{},nullptr},
    {"bat.belfry",L"The Old Belfry","Someone built a bell tower underground. The bats moved in.",
     Large,FitRegion,24,18,9,0,&batroost::oldBelfry,{},nullptr},
    {"bat.diggings",L"The Guano Diggings","Guano diggers worked here. It paid well, and smelled worse.",
     Medium,FitFloor,8,6,10,0,&batroost::guanoDiggings,{},nullptr},
    {"bat.echo",L"The Echo Chamber","The bats hear the whole cave from here.",
     Medium,FitFloor,7,9,9,0,&batroost::echoChamber,{},nullptr},
    {"bat.orchard",L"The Fruit Bat Orchard","The biggest bat in the roost eats fruit. Mostly.",
     Medium,FitFloor,7,10,9,1,&batroost::fruitOrchard,{},nullptr},
    {"bat.bones",L"The Giant's Bones","A bat as big as a house, long dead.",
     Medium,FitFloor,8,6,9,0,&batroost::giantsBones,{},nullptr},
    {"bat.rift",L"The Shriek Rift","The shrieks bounce up and down the rift.",
     Medium,FitWall,5,12,9,0,&batroost::shriekRift,{},nullptr},
    {"bat.perch",L"The Gargoyle's Perch","A gargoyle keeps its watch over a chest.",
     Medium,FitFloor,5,10,9,0,&batroost::gargoylePerch,{},nullptr},
    {"bat.moths",L"The Moth Pool","The moths stay where the bats will not.",
     Medium,FitFloor,6,7,10,0,&batroost::mothPool,{},nullptr},
    {"bat.nest",L"Bone Nest","What the bats bring home.",
     Small,FitFloor,3,5,9,0,&batroost::boneNest,{},nullptr},
    {"bat.gargoyle",L"Lone Gargoyle","Carved, or just very still?",
     Small,FitFloor,3,10,9,0,&batroost::loneGargoyle,{},nullptr},
    {"bat.climber",L"The Fallen Climber","A climber who trusted the ledges.",
     Small,FitFloor,4,5,10,0,&batroost::fallenClimber,{},batroost::climberTexts},
    {"bat.shrine",L"Bat Shrine","Someone worshipped the bats.",
     Small,FitFloor,3,7,9,0,&batroost::batShrine,{},nullptr},
    {"bat.lamp",L"The Ledge Lamp","A lamp on the ledge, for climbers.",
     Small,FitFloor,3,6,10,0,&batroost::ledgeLamp,{},nullptr},
    {"bat.pups",L"Pup Hollow","Bat pups, squeaking.",
     Small,FitWall,4,8,9,0,&batroost::pupHollow,{},nullptr},
    {"bat.echostone",L"The Echo Stone","The stone whistles when the bats fly past.",
     Small,FitFloor,3,6,9,0,&batroost::echoStone,{},nullptr},
    {"bat.cache",L"Guano Cache","Someone hid something in the worst place they could think of.",
     Small,FitFloor,4,5,9,0,&batroost::guanoCache,{},nullptr},
};
