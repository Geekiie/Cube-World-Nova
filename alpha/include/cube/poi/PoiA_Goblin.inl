// 2.2.224 points of interest, CONTENT A: Goblin Warrens (look 24). A goblin town dug into the rock: dens, a market
// hall, lookout ledges, palisades; dim warm. notes2222x\poi-a.md section 7.
namespace goblin {
using namespace content_a;
inline Rgb logC(){return rgb(110,80,50);}
inline Rgb logD(){return rgb(80,58,38);}
inline Rgb hide(){return rgb(150,120,84);}
inline Rgb rag(int i){static const Rgb c[5]={rgb(170,52,40),rgb(60,90,160),rgb(214,176,52),rgb(80,130,70),rgb(150,90,140)};return c[((i%5)+5)%5];}
inline Rgb junk(K &k,int u,int v,int h){const unsigned q=k.hs(u,v,h)%6u;return q==0?rgb(120,120,124):q==1?rgb(150,110,60):q==2?rgb(90,74,60):q==3?rgb(160,140,96):q==4?rgb(110,96,84):rgb(130,82,50);}
inline Rgb torchFire(){return rgb(255,170,80);}
inline Rgb mudPaint(){return rgb(160,96,60);}
// a pointed log: a post from the ground to `top`, its tip one darker
inline void stake(K &k,int u,int v,int top){const int g=k.gr(u,v);if(g<=-999)return;k.col(u,v,g+1,top-1,logC(),Wood,4);k.put(u,v,top,logD(),Wood);}
// a palisade along a line, every log its own height
inline void palisade(K &k,int u0,int v0,int u1,int v1,int base,int high){
    const int n=std::max(std::abs(u1-u0),std::abs(v1-v0));
    for(int i=0;i<=n;++i){const int U=u0+(u1-u0)*i/std::max(1,n),V=v0+(v1-v0)*i/std::max(1,n);stake(k,U,V,base+high-int(k.hs(U,V,3)%2u));}
}
inline void torch(K &k,int u,int v,int g,int post=3){k.col(u,v,g+1,g+post,logD(),Wood,0);k.glow(u,v,g+post+1,torchFire());}
// an awning on four posts with a rag cloth roof
inline void stall(K &k,int u0,int v0,int u1,int v1,int g,int top,Rgb cloth){
    for(int u:{u0,u1})for(int v:{v0,v1})k.col(u,v,g+1,top-1,logD(),Wood,0);
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)k.put(u,v,top+((u-u0)%2?0:0),((u+v)&1)?cloth:k.b.vary(cloth,u,v,top,10),Leaf);
    for(int u=u0;u<=u1;++u)k.put(u,v1+1,top-1,cloth,Leaf);
}
// a hide tent: an A-frame along v
inline void tent(K &k,int u,int v,int len,int g,Rgb c){
    for(int t=0;t<=2;++t)for(int dv=0;dv<len;++dv){k.put(u-2+t,v+dv,g+1+t,k.b.vary(c,u-2+t,v+dv,t,6),Leaf);k.put(u+2-t,v+dv,g+1+t,k.b.vary(c,u+2-t,v+dv,t,6),Leaf);}
    for(int dv=0;dv<len;++dv)k.put(u,v+dv,g+4,logD(),Wood);
}
// a goblin figure painted on a wall, 1 wide, 3 high: head colour, body, legs (frame f, face c)
inline void figure(K &k,const K::Fr &f,int a,int c,int h,Rgb head){k.put(f.U(a,c),f.V(a,c),h+2,head,Rock);k.put(f.U(a,c),f.V(a,c),h+1,mudPaint(),Rock);k.put(f.U(a-1,c),f.V(a-1,c),h+1,mudPaint(),Rock);k.put(f.U(a,c),f.V(a,c),h,mudPaint(),Rock);}
// an alcove `depth` deep in the wall behind the site, u0..u1; w[] the old face of each column (the back of the alcove is
// w - depth + 1, the floor before it k.gr there)
inline bool niche(K &k,int u0,int u1,int depth,int high,int *w){for(int u=u0;u<=u1;++u)w[u-u0]=k.wallAt(u);return k.alcove(u0,u1,depth,high)>-999;}
// ---- L1 The Fighting Pit (arena: the Goblin Warchief in a sunk pit ringed by a palisade, stands outside)
inline void fightingPit(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,4))return;
    const int g=k.flat(u,v,rad,5);
    const int pit=g-3;
    for(int dv=-7;dv<=7;++dv)for(int du=-7;du<=7;++du){if(du*du+dv*dv>42)continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        b.level(U,V,pit);if((du*7+dv*3)%5==0)k.inlay(U,V,rgb(120,96,70));}
    // the ramp in on the near side, three steps down
    for(int t=0;t<4;++t)for(int a=-1;a<=1;++a){const int U=u+a,V=v+7+t;if(k.ok(U,V))b.level(U,V,std::min(g,pit+t));}
    // the palisade ring, gaps at the ramp and the far side
    for(int q=0;q<44;++q){const float a=float(q)*6.2832f/44.f;const int U=u+int(std::lround(std::cos(a)*8.5f)),V=v+int(std::lround(std::sin(a)*8.5f));
        if(std::abs(U-u)<=1 && V>v)continue;if(std::abs(U-u)<=1 && V<v)continue;if(k.ok(U,V))stake(k,U,V,g+3+int(k.hs(U,V)%2u));}
    // timber stands: three steps of benches on the left
    for(int s=0;s<3;++s)for(int dv=-6;dv<=6;++dv){const int U=u-10-s,V=v+dv;if(!k.ok(U,V))continue;k.col(U,V,g+1,g+1+s,((dv+s)&1)?logC():logD(),Wood,0);}
    for(int s:{-1,1})torch(k,u+s*3,v+9,g);torch(k,u+9,v-4,g);torch(k,u+9,v+4,g);
    // the stake platform with the prize
    k.box(u-1,v-4,u+1,v-2,pit+1,pit+2,logC(),Wood,4);
    k.put(u,v-1,pit+1,logD(),Wood);
    b.chest(u,v-3,2,0,pit+3);
    for(int s:{-1,1}){k.col(u+s*2,v-3,pit+1,pit+5,logC(),Wood,0);k.put(u+s*2,v-3,pit+6,b.dark(),Wood);}
    b.guard(u,v,2);
    b.guard(u+3,v+2,0);
    b.guard(u-3,v+2,0);
}
// ---- L2 The Market Hall
inline void marketHall(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,4))return;
    const int g=k.flat(u,v,rad,5);
    const int su[6]={-7,0,7,-7,0,7},sv[6]={-6,-7,-6,4,5,4};
    for(int q=0;q<6;++q){const int U=u+su[q],V=v+sv[q];if(!k.clearDisc(U,V,2,4))continue;
        stall(k,U-2,V-1,U+2,V+1,g,g+4,rag(q+int(b.hash(q)%5u)));
        k.box(U-2,V-1,U+2,V-1,g+1,g+1,logD(),Wood,0);                   // the counter
        const unsigned w=k.hs(q,7)%4u;
        if(w==0)k.crate(U-1,V,g+2);else if(w==1)k.barrel(U+1,V,g+2);else if(w==2){k.put(U,V-1,g+2,rgb(200,200,210));k.put(U+1,V-1,g+2,rag(q+2));}else k.put(U-1,V-1,g+2,brass());}
    // junk heaps between, a rag banner on a pole over the middle
    for(int q=0;q<4;++q){const int U=u+(q&1?10:-10),V=v+(q<2?-1:2);if(k.clearDisc(U,V,2,4))k.blob(float(U),float(V),float(g),2.2f,2.f,2.f,[&](int X,int Y,int H,Rgb &c,unsigned char &t){if(H<=g)return false;c=junk(k,X,Y,H);t=Built;return k.hs(X,Y,H)%4u!=0;});}
    k.col(u,v-1,g+1,g+8,logD(),Wood,0);for(int t=1;t<=3;++t)for(int h=g+5;h<=g+7;++h)k.put(u+t,v-1,h,rag(int(b.hash(1)%5u)),Leaf);
    // the main stall's back, where the good stuff is
    b.chest(u,v-9,1,0,g+1);
    b.guard(u+3,v,0);
    b.guard(u-3,v-1,0);
}
// ---- L3 The Junk Treasury (puzzle: pull the rag levers in the order of the doodle: red, yellow, blue)
const wchar_t *const treasuryTexts[]={L"Pull the lever",L"Read the doodle",L"Three goblins scratched in mud, holding hands: a red one, then a yellow one, then a blue one."};
inline void junkTreasury(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,4))return;
    const int g=k.flat(u,v,rad,5);
    // the treasury: a hut of piled junk, 9 by 7, the door in its front (+v)
    const int u0=u-4,u1=u+4,v0=v-8,v1=v-2;
    for(int V=v0;V<=v1;++V)for(int U=u0;U<=u1;++U){if(!(U==u0||U==u1||V==v0||V==v1))continue;if(!k.ok(U,V))continue;
        const int top=g+7+int(k.hs(U,V)%2u);for(int h=g+1;h<=top;++h)k.put(U,V,h,junk(k,U,V,h),Built);}
    k.box(u0,v0,u1,v1,g+8,g+8,rgb(110,96,84),Built,8);
    for(int h=g+1;h<=g+3;++h)for(int a=-1;a<=1;++a)b.door(u+a,v1,h,rgb(130,100,64));
    b.chest(u,v0+2,2,Locked,g+1);
    // three levers along the front, each tied with a rag; which lever wears which rag shifts with the site
    static const int perm[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
    const int*p=perm[b.hash(4)%6u];
    const Rgb col[3]={rag(0),rag(2),rag(1)};   // slot 0 red, slot 1 yellow, slot 2 blue
    for(int q=0;q<3;++q){const int lu=u-4+q*4,lv=v+3;const int slot=p[q];
        k.put(lu,lv-1,g+1,logD(),Wood);k.put(lu,lv-1,g+2,col[slot],Leaf);
        b.part(lu,lv,slot,9,0,g+1);}
    // the doodle on the treasury's front, over the door: red, yellow, blue, holding hands
    K::Fr f;f.ou=0;f.ov=0;f.au=1;f.av=0;f.cu=0;f.cv=1;
    for(int q=0;q<3;++q)figure(k,f,u-2+q*2,v1,g+4,col[q]);
    b.read(u-3,v1+2,45,1,g+1);
    // the rocks overhead, for the wrong pull
    for(int q=0;q<6;++q)k.put(u-5+q*2,v+1,g+9,rgb(110,100,92),Rock);
    for(int a=-6;a<=6;a+=6){k.col(u+a,v+1,g+1,g+8,logD(),Wood,0);}
    for(int a=-6;a<=6;++a)k.put(u+a,v+1,g+8,logC(),Wood);
}
// ---- L4 The Palisade Fort
inline void palisadeFort(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,4))return;
    const int g=k.flat(u,v,rad,5);
    const int r=8;
    palisade(k,u-r,v-r,u+r,v-r,g,5);
    palisade(k,u-r,v-r,u-r,v+r,g,5);
    palisade(k,u+r,v-r,u+r,v+r,g,5);
    palisade(k,u-r,v+r,u-2,v+r,g,5);
    palisade(k,u+2,v+r,u+r,v+r,g,5);
    // the gate posts and a lintel of skulls
    for(int s:{-2,2})k.col(u+s,v+r,g+1,g+7,logD(),Wood,0);
    for(int a=-2;a<=2;++a)k.put(u+a,v+r,g+7,logC(),Wood);k.put(u,v+r+1,g+6,bone());
    // two watchtowers at the back corners: a stair of logs up the inside, a platform with a rail
    for(int s:{-1,1}){const int tu=u+s*(r-2),tv=v-r+2;
        k.box(tu-1,tv-1,tu+1,tv+1,g+6,g+6,logC(),Wood,4);
        for(int du:{-1,1})for(int dv:{-1,1})k.col(tu+du,tv+dv,g+1,g+5,logD(),Wood,0);
        for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(du||dv)k.put(tu+du,tv+dv,g+7,(du+dv)&1?logD():logC(),Wood);
        for(int t=0;t<5;++t)k.col(tu-s*(2+t),tv+t*0+2+t/2,g+1,g+5-t,logC(),Wood,3);
        k.glow(tu,tv,g+8,torchFire());
        b.guard(tu-s*3,tv+3,0);}
    // tents inside, a fire, the chest in the big tent
    tent(k,u-4,v-2,5,g,hide());
    tent(k,u+4,v-1,4,g,rgb(130,110,80));
    k.put(u,v+3,g+1,rgb(80,70,60),Rock);k.glow(u,v+3,g+2,torchFire());
    b.chest(u-4,v,1,0,g+1);
}
// ---- L5 The Mushroom Brewery
inline void brewery(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,4))return;
    const int g=k.flat(u,v,rad,5);
    // three fat vats on the back side, hooped, frothing
    for(int q=0;q<3;++q){const int cu=u-6+q*6,cv=v-6;if(!k.clearDisc(cu,cv,3,4))continue;
        for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){if(du*du+dv*dv>5)continue;for(int h=g+1;h<=g+5;++h)k.put(cu+du,cv+dv,h,(h==g+2||h==g+5)?rgb(80,76,72):k.b.vary(logC(),cu+du,cv+dv,h,4),Wood);
            if(du*du+dv*dv<=2)k.put(cu+du,cv+dv,g+6,rgb(206,190,140),Leaf);}
        k.col(cu+3,cv,g+1,g+4,logD(),Wood,0);}
    // the still: a copper pot and a coiled pipe into a barrel
    const Rgb copper=rgb(178,104,64);
    k.blobC(float(u+8),float(v+1),float(g+3),2.f,2.f,2.f,copper,Built,4);
    k.line(float(u+8),float(v+1),float(g+6),float(u+8),float(v+5),float(g+5),.5f,copper);
    k.line(float(u+8),float(v+5),float(g+5),float(u+8),float(v+5),float(g+2),.5f,copper);
    k.barrel(u+8,v+6,g+1);
    k.put(u+8,v+3,g+1,rgb(80,70,60),Rock);k.glow(u+8,v+3,g+1,torchFire());
    // mushroom beds in rows
    for(int row=0;row<2;++row)for(int t=-8;t<=2;++t){const int U=u+t,V=v+2+row*4;if(!k.ok(U,V))continue;k.inlay(U,V,rgb(70,56,40));
        if(k.hs(U,V,1)%2u==0)k.shroom(U,V,1+int(k.hs(U,V)%2u),.6f,rgb(220,210,180),(row?rgb(200,120,80):rgb(180,160,110)));}
    for(int q=0;q<4;++q)k.barrel(u-10+q%2,v-1+q/2*2,g+1);
    b.chest(u-10,v+5,1,0,g+1);
    b.guard(u+2,v+8,0);
}
// ---- M6 Rat Pens
const wchar_t *const ratTexts[]={L"Read the pen board",L"\"Bitey. Bitey Two. Big Bitey. Lunch.\""};
inline void ratPens(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    for(int q=0;q<2;++q){const int u0=-6+q*7,u1=u0+5,v0=-4,v1=2;
        for(int U=u0;U<=u1;++U)for(int V=v0;V<=v1;++V){if(!(U==u0||U==u1||V==v0||V==v1))continue;if(V==v1 && U==u0+2)continue;if(k.ok(U,V)){k.put(U,V,g+1,logD(),Wood);if((U+V)%2==0)k.put(U,V,g+2,logC(),Wood);}}
        k.box(u0+1,v0+1,u0+3,v0+1,g+1,g+1,rgb(120,100,70),Wood,4);
        k.put(u0+2,v0+1,g+1,rgb(150,130,80),Leaf);
        b.guard(u0+3,v0+3,0);}
    b.read(0,4,45,0,g+1);
}
// ---- M7 The Lookout Ledge (a ledge high on a wall, a ladder up)
inline void lookoutLedge(Build &b) {
    K k(b);
    K::Fr f;bool free=false;
    if(!k.wallSpot(f,5,4,8)){f.ou=0;f.ov=3;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=2;free=true;}
    const int g=k.middle(3,f.ou,f.ov);
    const int c=f.face-1,top=g+6;
    // the ledge: a timber shelf against the wall, posts to the ground
    for(int a=-3;a<=3;++a)for(int t=0;t<3;++t){const int U=f.U(a,c-t),V=f.V(a,c-t);k.put(U,V,top,k.b.vary(logC(),U,V,top,4),Wood);
        if((a==-3||a==3) && t==2)k.col(U,V,k.gr(U,V)+1,top-1,logD(),Wood,0);}
    if(free)for(int a=-3;a<=3;++a)for(int h=g+1;h<=top+3;++h)k.put(f.U(a,c+1),f.V(a,c+1),h,k.b.vary(b.main(),a,c,h,5),Rock);
    // the climb: a stair of crates and logs
    for(int t=1;t<=5;++t){const int U=f.U(3+t,c-1),V=f.V(3+t,c-1);k.col(U,V,k.gr(U,V)+1,top-t,t%2?logC():logD(),Wood,3);}
    // the spyglass on a post, the hammock
    k.col(f.U(-2,c-2),f.V(-2,c-2),top+1,top+2,logD(),Wood,0);k.put(f.U(-2,c-3),f.V(-2,c-3),top+2,brass());k.put(f.U(-2,c-4),f.V(-2,c-4),top+2,brassD());
    for(int a=0;a<=2;++a)k.put(f.U(a,c-1),f.V(a,c-1),top+1+(a==1?0:1),hide(),Leaf);
    b.chest(f.U(1,c-2),f.V(1,c-2),0,0,top+1);
}
// ---- M8 The Shaman's Hut
inline void shamansHut(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    // a round hut of hides on bent poles, open at the front
    for(int dv=-4;dv<=4;++dv)for(int du=-4;du<=4;++du){const float d=std::sqrt(float(du*du+dv*dv));if(d<3.2f||d>4.3f)continue;if(dv>=3 && std::abs(du)<=1)continue;
        const int top=g+3;for(int h=g+1;h<=top;++h)k.put(du,dv,h,(h==g+2)?rgb(120,90,60):k.b.vary(hide(),du,dv,h,8),Leaf);}
    for(int t=0;t<=2;++t){const float rr=3.6f-float(t)*1.2f;for(int dv=-4;dv<=4;++dv)for(int du=-4;du<=4;++du)if(std::fabs(std::sqrt(float(du*du+dv*dv))-rr)<.6f)k.put(du,dv,g+4+t,k.b.vary(hide(),du,dv,t,8),Leaf);}
    for(int a:{-3,3})for(int h=g+2;h<=g+3;++h)k.put(a,5,h,bone());
    k.col(0,6,g+1,g+5,logD(),Wood,0);k.put(0,6,g+6,bone());k.put(0,7,g+5,bone());k.put(0,5,g+5,bone());   // a skull totem
    // the cauldron, bubbling green
    k.ring(0,0,0.5f,1.6f,g+1,g+2,rgb(50,48,46),Built,2);k.glow(0,0,g+2,rgb(120,230,90));k.put(0,0,g+1,rgb(70,60,50));
    k.glow(0,0,g+4,rgb(120,230,90));
    b.chest(0,-2,1,0,g+1);
    b.guard(2,2,0);
    b.guard(-2,6,0);
}
// ---- M9 The Ogre's Larder (a den dug in the wall: hanging meat, a giant chair; the Warren Ogre)
inline void ogresLarder(Build &b) {
    K k(b);
    int g=0;const int mid=k.backRoom(4,8,1,6,2,g);if(mid<=-999)return;
    // the chair: a seat and a back of logs, much too big
    k.box(-2,mid-3,2,mid-2,g+1,g+3,logC(),Wood,4);k.box(-2,mid-4,2,mid-4,g+1,g+7,logD(),Wood,4);
    // meat on hooks from the roof
    for(int q=0;q<4;++q){const int U=-3+q*2,V=mid+1+(q&1);const int top=std::min(k.rf(U,V),g+8)-1;if(top<g+4)continue;
        k.put(U,V,top,rgb(90,90,90));k.col(U,V,top-3,top-1,rgb(170,70,60),Built,6);k.put(U,V,top-3,bone());}
    k.bones(2,mid+2,g+1,6);
    b.chest(-3,mid-1,1,0,g+1);
    b.guard(1,mid,1);
}
// ---- M10 The Trophy Wall (shields and helmets nailed in an alcove)
inline void trophyWall(Build &b) {
    K k(b);
    int w[11];if(!niche(k,-5,5,2,9,w))return;
    auto back=[&](int a){return w[a+5]<=-999?-999:w[a+5]-1;};
    const int g=k.gr(0,back(0)>-999?back(0):k.wallAt(0)+1);
    for(int q=0;q<5;++q){const int a=-4+q*2,h=g+3+(q%2)*3;const int bv=back(a);if(bv<=-999)continue;const Rgb c=rag(q);
        // a round shield: a cross of five, a brass boss
        for(int da=-1;da<=1;++da)for(int dh=-1;dh<=1;++dh)if((da==0||dh==0) && back(a+da)>-999)k.put(a+da,back(a+da),h+dh,c,Built);
        k.put(a,bv+1,h,brass());}
    for(int a:{-3,3})if(back(a)>-999){k.put(a,back(a),g+9,rgb(130,130,140));k.put(a,back(a)+1,g+9,rgb(110,110,120));}   // helmets on pegs
    if(back(0)>-999){k.put(0,back(0)+1,g+1,rgb(120,100,80));k.put(0,back(0)+1,g+2,rgb(130,110,90));k.put(0,back(0)+2,g+2,rgb(200,120,120));}   // the stuffed rat
    if(back(-5)>-999)k.lamp(-5,back(-5)+1,g+1,2,logD(),torchFire());
}
// ---- M11 The Idol (a stone goblin with a huge nose; shinies at its feet)
inline void idol(Build &b) {
    K k(b);
    const int g=k.middle(3);
    k.box(-2,-2,2,1,g+1,g+1,rgb(100,90,80),Rock,4);
    k.blobC(0.f,-.5f,float(g+5),2.4f,2.f,3.2f,rgb(120,110,96),Rock,5);
    k.line(0.f,1.f,float(g+5),0.f,4.f,float(g+3),.8f,rgb(130,118,100),Rock);   // the nose
    for(int s:{-1,1}){k.glow(s,1,g+6,b.shine());k.put(s*3,-1,g+7,rgb(120,110,96),Rock);k.put(s*3,-1,g+8,rgb(120,110,96),Rock);}   // eyes, ears
    for(int q=0;q<7;++q){const int du=int(k.hs(q)%5u)-2,dv=2+int(k.hs(q,1)%2u);k.put(du,dv,g+1,q%3?brass():rgb(200,200,210));}
    b.chest(2,3,0,0,g+1);
}
// ---- M12 The Broken Siege Engine
const wchar_t *const siegeTexts[]={L"Read the note",L"\"Pull rope. Rock goes over wall. Do NOT stand in front.\" Under it, in another hand: \"We know now.\""};
inline void siegeEngine(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    // the frame, the snapped throwing arm on the ground
    k.box(-3,-2,3,-2,g+1,g+1,logC(),Wood,4);k.box(-3,2,3,2,g+1,g+1,logC(),Wood,4);
    for(int s:{-2,2})for(int a:{-2,2})k.col(a,s,g+2,g+4,logD(),Wood,0);
    for(int s:{-2,2}){k.put(-2,s,g+5,logC(),Wood);k.put(-1,s,g+5,logC(),Wood);}
    for(int a=-1;a<=2;++a)k.put(-2,a,g+5,logD(),Wood);
    k.line(1.f,0.f,float(g+1),6.f,1.f,float(g+1),.5f,logC(),Wood);
    k.put(6,1,g+2,logD(),Wood);k.put(7,1,g+2,logD(),Wood);
    for(int c=-2;c<=2;++c)for(int r=0;r<2;++r)k.put(c+(r?0:0),-4-r,g+1+r*(c%2==0),rgb(110,100,92),Rock);   // rocks
    for(int s:{-1,1})k.blobC(float(s*2),3.5f,float(g+1),.8f,.8f,.8f,logD(),Wood,3);   // its wheels
    b.read(-4,2,44,0,g+1);
    b.chest(4,-3,0,0,g+1);
}
// ---- small ones
inline void graffiti(Build &b) {
    K k(b);
    int w[9];if(!niche(k,-4,4,2,8,w))return;
    auto back=[&](int a){return w[a+4]<=-999?-999:w[a+4]-1;};
    if(back(0)<=-999)return;
    const int g=k.gr(0,back(0));
    auto paint=[&](int a,int h,Rgb c){if(a>=-4 && a<=4 && back(a)>-999)k.put(a,back(a),h,c,Rock);};
    for(int q=0;q<4;++q){const int a=-3+q*2;const Rgb head=q<2?rag(0):rag(1);paint(a,g+4,head);paint(a,g+3,mudPaint());paint(a,g+2,mudPaint());
        paint(a+(q<2?1:-1),g+3,mudPaint());}
    for(int h=g+3;h<=g+6;++h)paint(-4,h,mudPaint());   // a spear raised
    paint(3,g+7,rgb(220,200,150));paint(2,g+7,rgb(220,200,150));   // the sun, or a coin
    k.put(1,back(1)+1,g+1,rgb(120,90,60));   // the paint pot
}
const wchar_t *const packTexts[]={L"Read the note",L"\"They took the map. They took the boots. They left the note, so I could write this.\""};
inline void stolenPack(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.box(-1,0,0,0,g+1,g+2,rgb(120,90,60),Built,4);k.put(-1,1,g+1,rgb(100,76,50));k.put(1,1,g+1,rgb(200,190,170));k.put(2,0,g+1,rgb(140,140,150));
    b.read(0,2,44,0,g+1);
    b.chest(-2,-1,0,0,g+1);
}
inline void floorStash(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(k.ok(du,dv))b.level(du,dv,g-1);
    for(int du=-2;du<=2;++du)k.put(du,-2,g,du%2?logC():logD(),Wood);
    for(int du=-1;du<=1;du+=2)k.put(du,1,g,logD(),Wood);
    b.chest(0,0,0,0,g);
}
inline void boneChimes(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int s:{-2,2})k.col(s,0,g+1,g+6,logD(),Wood,0);
    for(int a=-2;a<=2;++a)k.put(a,0,g+7,logC(),Wood);
    for(int a=-1;a<=1;++a){const int n=2+int(k.hs(a)%2u);for(int t=1;t<=n;++t)k.put(a,0,g+7-t,t==n?bone():rgb(150,130,110));}
}
inline void stewpot(Build &b) {
    K k(b);
    const int g=k.middle(3);
    k.ring(0,0,0.f,1.2f,g+1,g+1,rgb(80,70,60),Rock,2);k.glow(0,0,g+1,torchFire());
    k.ring(0,0,0.5f,1.4f,g+2,g+3,rgb(56,52,50),Built,2);k.put(0,0,g+3,rgb(150,110,60));
    for(int s:{-1,1})k.col(s*2,0,g+1,g+4,logD(),Wood,0);for(int a=-2;a<=2;++a)k.put(a,0,g+5,logD(),Wood);
    for(int q=0;q<3;++q){const float a=float(q)*2.1f+.5f;k.put(int(std::lround(std::cos(a)*3.f)),int(std::lround(std::sin(a)*3.f)),g+1,logC(),Wood);}
}
inline void emptyCage(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.col(-2,0,g+1,g+8,logD(),Wood,0);for(int a=-2;a<=1;++a)k.put(a,0,g+9,logC(),Wood);
    k.put(1,0,g+8,rgb(90,90,90));
    for(int h=g+3;h<=g+7;++h)for(int du=0;du<=2;++du)for(int dv=-1;dv<=1;++dv){const bool edge=du==0||du==2||dv!=0;if(!edge)continue;
        if(h>g+3 && h<g+7 && ((du+dv+h)&1))continue;if(du==2 && dv==1 && h<g+7)continue;k.put(du,dv,h,rgb(90,88,84));}
    k.put(3,2,g+5,rgb(90,88,84));k.put(3,2,g+4,rgb(90,88,84));   // the door, swung out
}
inline void mapScrawl(Build &b) {
    K k(b);
    int w[7];if(!niche(k,-3,3,2,8,w))return;
    auto back=[&](int a){return w[a+3]<=-999?-999:w[a+3]-1;};
    if(back(0)<=-999)return;
    const int g=k.gr(0,back(0));
    const int pts[10][2]={{-3,2},{-2,3},{-1,3},{0,4},{1,4},{1,5},{2,5},{3,6},{-2,5},{-1,6}};
    for(auto &p:pts)if(back(p[0])>-999)k.put(p[0],back(p[0]),g+p[1],mudPaint(),Rock);
    if(back(3)>-999)k.put(3,back(3),g+3,rgb(214,176,52),Rock);
    if(back(-3)>-999)k.put(-3,back(-3),g+5,rgb(170,52,40),Rock);
    b.scenery(0,back(0)+2,45,g+1);
}
inline void luckyRock(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.blobC(0.f,0.f,float(g+1),1.5f,1.5f,1.5f,rgb(110,100,92),Rock,4);
    k.put(0,1,g+2,rgb(240,240,230),Rock);k.put(-1,1,g+2,rgb(240,240,230),Rock);k.put(0,2,g+1,rgb(170,52,40),Rock);
    b.chest(2,0,0,0,g+1);
}
}   // namespace goblin
constexpr Def goblinSet[]={
    {"goblin.pit",L"The Fighting Pit","The goblins settle every argument here.",
     Large,FitRegion,24,10,10,1,&goblin::fightingPit,{},nullptr},
    {"goblin.market",L"The Market Hall","Everything on sale here was stolen at least once.",
     Large,FitRegion,24,10,10,0,&goblin::marketHall,{},nullptr},
    {"goblin.treasury",L"The Junk Treasury","Goblins draw their secrets on the walls.",
     Large,FitRegion,24,12,9,0,&goblin::junkTreasury,
     {PuzzleOrder,3,"012",0,L"Rocks clatter down from the beam, and the levers flop back.",L"Something clanks inside the junk, and the door sags open."},goblin::treasuryTexts},
    {"goblin.fort",L"The Palisade Fort","A fort inside a cave, built to keep out other goblins.",
     Large,FitRegion,24,11,9,0,&goblin::palisadeFort,{},nullptr},
    {"goblin.brewery",L"The Mushroom Brewery","The smell alone could knock you down.",
     Large,FitRegion,24,10,9,0,&goblin::brewery,{},nullptr},
    {"goblin.rats",L"Rat Pens","Rats, raised for riding, or for dinner.",
     Medium,FitFloor,8,5,10,0,&goblin::ratPens,{},goblin::ratTexts},
    {"goblin.lookout",L"The Lookout Ledge","From here the goblins watch everything.",
     Medium,FitWall,7,11,9,0,&goblin::lookoutLedge,{},nullptr},
    {"goblin.shaman",L"The Shaman's Hut","The shaman's cauldron is still bubbling.",
     Medium,FitFloor,7,9,9,0,&goblin::shamansHut,{},nullptr},
    {"goblin.larder",L"The Ogre's Larder","The goblins feed their ogre well.",
     Medium,FitWall,6,10,9,1,&goblin::ogresLarder,{},nullptr},
    {"goblin.trophies",L"The Trophy Wall","Every trophy is somebody's lost shield.",
     Medium,FitWall,6,11,9,0,&goblin::trophyWall,{},nullptr},
    {"goblin.idol",L"The Idol","The goblins' god has an enormous nose.",
     Medium,FitFloor,5,11,9,0,&goblin::idol,{},nullptr},
    {"goblin.siege",L"The Broken Siege Engine","It worked once, they say.",
     Medium,FitFloor,8,8,9,0,&goblin::siegeEngine,{},goblin::siegeTexts},
    {"goblin.graffiti",L"Graffiti Wall","Goblin history, painted in mud.",
     Small,FitWall,5,8,9,0,&goblin::graffiti,{},nullptr},
    {"goblin.pack",L"The Stolen Pack","An adventurer's pack, emptied.",
     Small,FitFloor,3,5,10,0,&goblin::stolenPack,{},goblin::packTexts},
    {"goblin.stash",L"The Floor Stash","A goblin's secret savings.",
     Small,FitFloor,3,5,9,0,&goblin::floorStash,{},nullptr},
    {"goblin.chimes",L"Bone Chimes","The chimes warn when someone comes.",
     Small,FitFloor,3,9,9,0,&goblin::boneChimes,{},nullptr},
    {"goblin.stew",L"The Stewpot","The stew is still warm. Best not ask what is in it.",
     Small,FitFloor,4,7,10,0,&goblin::stewpot,{},nullptr},
    {"goblin.cage",L"The Empty Cage","Whoever was in the cage got out.",
     Small,FitFloor,4,11,9,0,&goblin::emptyCage,{},nullptr},
    {"goblin.map",L"The Map Scrawl","A map of the warrens, drawn by a goblin who could not draw.",
     Small,FitWall,4,8,9,0,&goblin::mapScrawl,{},nullptr},
    {"goblin.rock",L"The Lucky Rock","A goblin's lucky rock.",
     Small,FitFloor,3,5,9,0,&goblin::luckyRock,{},nullptr},
};
