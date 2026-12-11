// Thornroot Tangle (33): a briar jungle of thorn roots with cut paths through thickets (CONTENT B, notes2222x\poi-b.md).
namespace thornB {
using namespace kitB;
inline Rgb bark(){return rgb(86,66,46);}
inline Rgb root(const Build &b){return mix(bark(),b.accent(),5);}
inline Rgb leaf(const Build &b){return mix(rgb(46,70,38),b.second(),5);}
inline Rgb thorn(){return rgb(206,196,150);}
inline Rgb bloom(){return rgb(150,36,58);}

// A thorn root strand: an arc from (u0,v0) to (u1,v1) rising `rise` over the ground, `thick` across, thorns on it.
inline void strand(const Build &b,int u0,int v0,int u1,int v1,int rise,float thick,Rgb c) {
    const float L=std::max(1.f,dist(float(u1-u0),float(v1-v0)));
    const int n=int(L*2.f)+1;
    for(int k=0;k<=n;++k) {
        const float t=float(k)/float(n);
        const float u=float(u0)+float(u1-u0)*t,v=float(v0)+float(v1-v0)*t;
        const int gu=int(std::lround(u)),gv=int(std::lround(v));
        const int g=b.ground(gu,gv);if(g<=-999)continue;
        const float h=float(g)+std::sin(t*Pi)*float(rise);
        const int R=int(std::ceil(thick));
        for(int dh=-R;dh<=R;++dh)for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){
            if(float(du*du+dv*dv+dh*dh)>thick*thick+.3f)continue;
            const int z=int(std::lround(h))+dh;if(z<=g-1)continue;
            b.put(gu+du,gv+dv,z,b.vary(c,gu+du,gv+dv,z,5),Wood);
        }
        if((k%5)==2){const int z=int(std::lround(h))+R+1;b.put(gu,gv,z,thorn(),Built);}
        // its feet reach the ground
        if(k==0 || k==n)footing(b,gu,gv,int(std::lround(h)),c,Wood);
    }
}
// A thicket bush: a lumpy blob of dark leaves with pale thorns.
inline void bush(const Build &b,int u,int v,float r,float hgt) {
    const int g=b.ground(u,v);if(g<=-999)return;
    b.blob(float(u),float(v),float(g)+hgt*.5f,r,r,hgt*.6f,[&](int x,int y,int h,Rgb &c,T &t){
        if(h<=g)return false;
        const unsigned q=b.hash(x,y,h);
        if(q%9u==0){c=thorn();t=Built;return true;}
        c=b.vary(leaf(b),x,y,h,6);t=Leaf;return q%7u!=0;});
}

// L1 The Strangler's Bower: a double ring of thorn roots round a clearing, a great crimson bloom at its heart.
inline void bower(Build &b) {
    const int R=b.r;
    for(int ringN=0;ringN<2;++ringN) {
        const float rr=float(R)*(ringN?.72f:.52f);
        const int segs=ringN?16:12;
        for(int k=0;k<segs;++k){
            const float a0=float(k)/float(segs)*2.f*Pi+(ringN?.1f:.3f),a1=a0+2.f*Pi/float(segs)*1.15f;
            const float mid=(a0+a1)*.5f;
            const float cu=std::cos(mid),cv=std::sin(mid);
            if(std::fabs(cu)>.93f || std::fabs(cv)>.93f)continue;    // the four ways in
            int u0,v0,u1,v1;polar(a0,rr,u0,v0);polar(a1,rr,u1,v1);
            strand(b,u0,v0,u1,v1,4+int(b.frac(k,ringN)*4.f),1.3f,root(b));
        }
    }
    // the bloom: a thick stalk and a crimson head, its heart alight
    const int bu=7,bv=-7,g=b.ground(bu,bv);
    if(g>-999){
        const int top=std::min(g+12,b.roof(bu,bv)-6);
        for(int h=g+1;h<=top;++h){const int du=(h-g)/5;b.pillar(bu+du,bv,h,h,1.6f,mix(bark(),b.accent(),7),Wood,5);}
        const int hu=bu+(top-g)/5;
        b.blob(float(hu),float(bv),float(top+2),4.2f,4.2f,2.2f,[&](int u,int v,int h,Rgb &c,T &t){
            const float d=dist(float(u-hu),float(v-bv));
            if(d<1.6f && h>=top+2){c=b.shine();t=Glow;return true;}
            c=b.vary(h>top+2?bloom():shade(bloom(),-30),u,v,h,8);t=Leaf;return d>1.2f || h<top+2;});
        b.chest(bu-3,bv+1,2);
    }
    b.guard(-4,4,2);
}
// L2 The Bramble Maze: hedges of thorn on a grid of cells, one way through to a glade with a chest; open on all
// four sides.
const wchar_t *const mazeTexts[]={L"Read the cut in the bark",L"Keep the thorns on your left."};
inline void maze(Build &b) {
    const int N=9,C=4,half=N*C/2;
    bool open[9][9][4]={};   // walls knocked through: 0 +u,1 -u,2 +v,3 -v
    bool seen[9][9]={};
    int stack[81][2];int sp=0;stack[sp][0]=4;stack[sp][1]=4;++sp;seen[4][4]=true;
    unsigned step=0;
    while(sp>0) {
        const int x=stack[sp-1][0],y=stack[sp-1][1];
        int dirs[4]={0,1,2,3};
        for(int i=3;i>0;--i){const int j=int(b.hash(x*9+y,int(step),i)%unsigned(i+1));std::swap(dirs[i],dirs[j]);}
        ++step;
        bool moved=false;
        for(int k=0;k<4 && !moved;++k){
            const int d=dirs[k],nx=x+(d==0?1:d==1?-1:0),ny=y+(d==2?1:d==3?-1:0);
            if(nx<0||ny<0||nx>=N||ny>=N||seen[nx][ny])continue;
            open[x][y][d]=true;open[nx][ny][d^1]=true;seen[nx][ny]=true;
            stack[sp][0]=nx;stack[sp][1]=ny;++sp;moved=true;
        }
        if(!moved)--sp;
    }
    // the four doors in the outer hedge
    open[4][N-1][2]=open[4][0][3]=open[N-1][4][0]=open[0][4][1]=true;
    auto hedge=[&](int u,int v){
        const int g=b.ground(u,v);if(g<=-999 || b.wet(u,v))return;
        for(int h=g+1;h<=g+3;++h){const unsigned q=b.hash(u,v,h);b.put(u,v,h,q%8u==0?thorn():b.vary(leaf(b),u,v,h,7),q%8u==0?Built:Leaf);}
    };
    for(int x=0;x<N;++x)for(int y=0;y<N;++y){
        const int u0=-half+x*C,v0=-half+y*C;
        // the corner post and the walls on the cell's -u and -v sides, and +u/+v on the rim
        hedge(u0,v0);
        for(int k=1;k<C;++k){if(!open[x][y][1])hedge(u0,v0+k);if(!open[x][y][3])hedge(u0+k,v0);}
        if(x==N-1){hedge(u0+C,v0);for(int k=1;k<C;++k)if(!open[x][y][0])hedge(u0+C,v0+k);}
        if(y==N-1){hedge(u0,v0+C);for(int k=1;k<C;++k)if(!open[x][y][2])hedge(u0+k,v0+C);}
        if(x==N-1 && y==N-1)hedge(u0+C,v0+C);
    }
    // the glade in the middle cell: moss, a lamp of a bloom, the chest
    for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u)inlay(b,u,v,mix(b.second(),b.accent(),8));
    const int cu=-half+4*C+2,cv=-half+4*C+2;
    b.chest(cu,cv,2);
    b.glow(cu+1,cv-1,b.ground(cu+1,cv-1)+1,b.shine());
    b.read(1,half+2,45,0);
}
// L3 The Cut Road: a straight road hewn through the thickets, stumps on its verges, a toppled thorn trunk and the
// woodcutters' camp.
const wchar_t *const roadTexts[]={L"Read the woodcutters' tally",L"Eleven trunks this season. The tangle grows back faster than we cut, and something follows the road at night."};
inline void road(Build &b) {
    const int R=b.r;
    const int L=int(float(R)*.85f);
    const Rgb packed=mix(b.second(),rgb(120,100,70),9);
    for(int v=-L;v<=L;++v)for(int u=-2;u<=2;++u)inlay(b,u,v,b.vary(packed,u,v,0,6));
    // thickets beyond the verges, gaps between them
    for(int k=0;k<14;++k){
        const int side=k%2?1:-1;const int v=-L+4+k*(2*L-8)/13;
        if(std::abs(v)<6 && side>0)continue;
        bush(b,side*(7+int(b.frac(k)*4.f)),v,2.2f+b.frac(k,1)*1.4f,4.f+b.frac(k,2)*3.f);
    }
    // stumps, rings on their tops
    for(int k=0;k<8;++k){const int u=(k%2?1:-1)*4,v=-L+5+k*(2*L-10)/7;const int g=b.ground(u,v);if(g<=-999)continue;
        b.pillar(u,v,g+1,g+1+int(b.frac(k)*2.f),1.3f,bark(),Wood,4);b.put(u,v,g+2+int(b.frac(k)*2.f),rgb(170,140,96),Wood);}
    // the toppled trunk, lying across the verge
    {const int v=-6,g=b.middle(3,-12,v);
        for(int u=-20;u<=-5;++u)b.blob(float(u),float(v),float(g+2),.6f,1.8f,1.8f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(root(b),x,y,h,5);t=Wood;return h>g;});
        for(int k=0;k<5;++k)b.put(-18+k*3,v+(k%2?2:-2),g+3,thorn(),Built);}
    // the camp
    const int cu=10,cv=8,g=b.ground(cu,cv);
    if(g>-999){tent(b,cu+3,cv,g,2,4,rgb(150,130,96));fire(b,cu-2,cv+3);
        box(b,cu-3,cu-1,cv-4,cv-3,g+2,g+2,bark(),Wood,3);b.put(cu-3,cv-4,g+1,bark(),Wood);b.put(cu-1,cv-3,g+1,bark(),Wood);
        b.chest(cu-2,cv-2,1);
        b.read(cu+1,cv+4,45,0);}
    // an axe left in a stump
    {const int g2=b.ground(-4,10);if(g2>-999){b.put(-4,11,g2+3,rgb(150,150,156));b.put(-4,12,g2+3,rgb(150,150,156));b.put(-4,11,g2+4,bark(),Wood);}}
    b.guard(0,-L+6,0);
}
// L4 The Sunflower Hollow: a glade under curtains of hanging vine where pale light falls on giant flowers; a pool.
inline void hollow(Build &b) {
    const int R=b.r,g=b.middle(8);
    // vines hanging from the roof in a ring
    for(int k=0;k<44;++k){int u,v;polar(float(k)/44.f*2.f*Pi,float(R)*(.62f+.08f*b.frac(k)),u,v);
        const int rf=b.roof(u,v),gg=b.ground(u,v);if(rf<=-999)continue;
        const int len=std::min(rf-gg-4,4+int(b.frac(k,1)*9.f));
        for(int z=1;z<=len;++z)b.put(u,v,rf-z,b.vary(leaf(b),u,v,z,6),Leaf);
        if(len>3)b.glow(u,v,rf-len-1,b.shine());}
    // the flowers on tall stalks
    for(int k=0;k<9;++k){int u,v;polar(b.frac(k,4)*2.f*Pi,float(R)*(.18f+.34f*b.frac(k,5)),u,v);
        if(std::abs(u)<4 || std::abs(v)<4)continue;
        const int gg=b.ground(u,v);if(gg<=-999 || b.wet(u,v))continue;
        const int top=std::min(gg+7+int(b.frac(k,6)*6.f),b.roof(u,v)-4);
        col(b,u,v,gg+1,top,mix(rgb(70,110,50),b.accent(),6),Leaf,4);
        disc(u,v,2.6f,[&](int x,int y,float d){b.put(x,y,top+1,d<1.2f?rgb(150,110,50):b.vary(rgb(238,226,120),x,y,top,8),d<1.2f?Built:Leaf);});
        b.glow(u,v,top+2,b.shine());}
    disc(0,-5,3.2f,[&](int u,int v,float){b.pool(u,v,g,2);});
    disc(0,0,float(R)*.4f,[&](int u,int v,float){if(buildable(b,u,v) && b.hash(u,v,3)%3u==0)inlay(b,u,v,mix(b.second(),rgb(90,140,60),9));});
    box(b,4,5,-6,-5,g+1,g+1,mix(b.main(),rgb(80,120,60),8),Rock,4);
    b.scenery(4,-3,45);
}
// L5 Briarback Wallow: a trampled mud clearing of broken thorns, the old boar's trophies, his hoard.
inline void wallow(Build &b) {
    const int R=b.r;
    const Rgb mud=rgb(84,64,44);
    disc(0,0,float(R)*.55f,[&](int u,int v,float){if(!buildable(b,u,v))return;
        if(b.hash(u,v,9)%5u==0)b.pool(u,v,b.ground(u,v),1);else inlay(b,u,v,b.vary(mud,u,v,0,6));});
    // broken roots lying about
    for(int k=0;k<6;++k){int u0,v0,u1,v1;const float a=b.frac(k)*2.f*Pi;polar(a,float(R)*(.35f+.2f*b.frac(k,1)),u0,v0);polar(a+.35f,float(R)*(.45f+.2f*b.frac(k,2)),u1,v1);
        strand(b,u0,v0,u1,v1,1,1.f,root(b));}
    // the trophy heap: bones and tusks
    const int tu=-6,tv=-int(float(R)*.4f),g=b.ground(tu,tv);
    if(g>-999){
        b.blob(float(tu),float(tv),float(g),3.f,3.f,2.f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(rgb(214,204,180),u,v,h,10);t=Built;return h>g;});
        for(int k=0;k<4;++k){int du,dv;polar(float(k)*1.57f+.3f,2.f,du,dv);for(int z=0;z<4;++z)b.put(tu+du+(du>0?z/2:-z/2),tv+dv,g+2+z,rgb(236,228,206));}
        b.chest(tu+4,tv,2);
    }
    b.guard(0,-4,1);
}
// M1 The Rootknot Arch: two roots grown into a knotted arch, buds glowing along it.
inline void knot(Build &b) {
    const int g=pad(b,5);
    arch(b,0,0,g,4,8,2,2,true,root(b),Wood);
    b.blob(0.f,0.f,float(g+8),2.2f,1.6f,1.6f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(bark(),u,v,h,5);t=Wood;return true;});
    for(int k=0;k<7;++k){const float a=float(k)/6.f*Pi;const int u=int(std::lround(std::cos(a)*6.f)),h=g+int(std::lround(std::sin(a)*9.f));b.glow(u,1,h,b.shine());}
}
// M2 The Panther's Perch: a fallen trunk propped on a boulder, the cat's cache in the root ball.
inline void perch(Build &b) {
    const int g=pad(b,6);
    b.blob(3.f,0.f,float(g+1),2.2f,2.2f,2.f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(b.main(),u,v,h,5);t=Rock;return h>g;});
    for(int k=0;k<=12;++k){const int u=-6+k,h=g+1+std::min(k,9)/2;b.pillar(u,0,h,h,1.4f,bark(),Wood,5);}
    b.blob(-6.f,0.f,float(g+2),1.6f,2.6f,2.4f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(root(b),u,v,h,6);t=Wood;return h>g && !(v==0 && h<=g+2);});
    b.chest(-6,2,1);
    b.guard(4,3,0);
}
// M3 The Thorn Gate: a hedge of thorns closing an alcove, a carved wooden face in it; touch the face as the riddle
// on the post says, and the thorns draw back.
const wchar_t *const gateTexts[]={L"Touch the left eye",L"Touch the right eye",L"Touch the mouth",
    L"Read the riddle post",L"It sees with its right before its left, and only then will it speak."};
inline void gate(Build &b) {
    const int g=pad(b,5);
    const int w=std::max(b.wall,-b.r-4);
    const int deep=std::max(2,std::min(5,rockDepth(b,w,2,5)));
    for(int v=w-deep;v<=w;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+6);
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+5;++h){const bool face=std::abs(u)<=1 && h>=g+2 && h<=g+4;
        b.door(u,w+1,h,face?b.vary(rgb(150,118,80),u,w,h,4):((u+h)&1?thorn():leaf(b)));}
    for(int h=g+1;h<=g+5;++h){footing(b,-3,w+1,h,root(b),Wood);footing(b,3,w+1,h,root(b),Wood);}
    b.part(-1,w+2,0,45,0);b.part(1,w+2,1,45,1);b.part(0,w+3,2,45,2);
    b.glow(-1,w+2,g+5,b.shine());b.glow(1,w+2,g+5,b.shine());
    for(int v=w-deep+1;v<=w-1;++v)for(int u=-1;u<=1;++u)inlay(b,u,v,mix(b.second(),rgb(90,140,60),9));
    b.chest(0,w-deep+1,2,Locked);
    b.read(4,w+3,45,3);
}
// M4 The Wasp Lantern: a great paper nest hung from an arching root, amber light inside it.
inline void wasps(Build &b) {
    const int g=pad(b,5);
    const int top=std::min(g+14,b.roof(0,0)-2);
    col(b,-5,0,g+1,top,root(b),Wood,5);col(b,-6,0,g+1,g+4,root(b),Wood,5);
    for(int u=-5;u<=1;++u)b.put(u,0,top-(u>-1?1:0),b.vary(root(b),u,0,top,5),Wood);
    col(b,0,0,top-4,top-1,bark(),Wood,3);
    const int nh=top-7;
    b.blob(0.f,0.f,float(nh),2.8f,2.8f,3.4f,[&](int u,int v,int h,Rgb &c,T &t){
        const float s=(float(u*u+v*v))/7.8f+float((h-nh)*(h-nh))/11.6f;
        if(s<.45f){c=rgb(255,190,90);t=Glow;return true;}
        if(s<.7f)return false;
        c=b.vary(((h+40)%2)?rgb(176,160,122):rgb(150,134,100),u,v,h,4);t=Leaf;return b.hash(u,v,h)%6u!=0;});
    b.guard(3,4,0);
}
// M5 The Bloom Ring: a fairy ring of glowing vine blooms round a mossy stone.
inline void blooms(Build &b) {
    const int g=pad(b,5);
    for(int k=0;k<11;++k){int u,v;polar(float(k)/11.f*2.f*Pi,4.6f,u,v);
        b.blob(float(u),float(v),float(g+1),1.2f,1.2f,1.1f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(leaf(b),x,y,h,6);t=Leaf;return h>g;});
        b.glow(u,v,g+3,k%2?b.shine():rgb(230,150,200));}
    b.blob(0.f,0.f,float(g+1),1.6f,1.6f,1.4f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(h>g+1?mix(b.second(),rgb(90,140,60),9):b.main(),x,y,h,5);t=Rock;return h>g;});
}
// M6 The Woodcutter's Grave: a fenced plot, a cross of thorn wood, his axe in a stump.
const wchar_t *const graveTexts[]={L"Read the cross",L"Tam Hollin, who cut the road. The tangle took him back."};
inline void grave(Build &b) {
    const int g=pad(b,5);
    ring(0,0,3.6f,4.4f,[&](int u,int v,float){if(v<4 || std::abs(u)>0)b.put(u,v,g+1,b.vary(bark(),u,v,g,5),Wood);if(((u+v)&1)==0 && !(v>=4 && u==0))b.put(u,v,g+2,bark(),Wood);});
    for(int v=-2;v<=1;++v)inlay(b,0,v,rgb(90,70,50));for(int v=-2;v<=1;++v)inlay(b,1,v,rgb(90,70,50));
    col(b,0,-3,g+1,g+4,root(b),Wood,3);b.put(-1,-3,g+3,root(b),Wood);b.put(1,-3,g+3,root(b),Wood);
    b.pillar(-2,1,g+1,g+1,1.f,bark(),Wood,3);b.put(-2,1,g+2,rgb(150,150,156));b.put(-2,2,g+2,rgb(150,150,156));
    for(int k=0;k<3;++k)b.glow(1+k%2,-1+k,g+1,rgb(230,150,200));
    b.read(0,-2,45,0);
}
// M7 The Strangled Statue: a stone figure choked by thorn roots, only its face and one hand still free.
inline void statue(Build &b) {
    const int g=pad(b,5);
    const Rgb stone=mix(b.main(),rgb(150,150,140),7);
    figure(b,0,0,g,2,stone,false);
    for(int k=0;k<60;++k){const float t=float(k)/60.f;const float a=t*4.f*2.f*Pi;
        const int h=g+1+int(t*15.f);if(h>g+15)break;
        const int u=int(std::lround(std::cos(a)*3.2f)),v=int(std::lround(std::sin(a)*3.2f));
        b.put(u,v,h,b.vary(root(b),u,v,h,5),Wood);if(k%7==0)b.put(u+(u>0?1:-1),v,h,thorn(),Built);}
    b.glow(-1,2,g+17,b.shine());b.glow(1,2,g+17,b.shine());
    b.chest(0,4,1);
}
// S1 The Seed Cache: a hollow stump, seeds and a little chest inside.
inline void seeds(Build &b) {
    const int g=pad(b,3);
    ring(0,0,1.4f,2.5f,[&](int u,int v,float){if(!(v==2 && u==0))col(b,u,v,g+1,g+2+((u+v)&1),bark(),Wood,5);});
    b.chest(0,0,0);
}
// S2 The Root Seat: roots grown into a seat with a canopy against the wall.
inline void seat(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    arch(b,0,w+2,g,2,5,1,1,true,root(b),Wood);
    box(b,-1,1,w+1,w+1,g+1,g+1,bark(),Wood,4);
    b.scenery(0,w+2,16);
}
// S3 The Bloodberry Bush: a bush heavy with glowing red berries.
inline void berries(Build &b) {
    const int g=pad(b,3);
    bush(b,0,0,2.4f,4.f);
    for(int k=0;k<8;++k){int u,v;polar(b.frac(k)*2.f*Pi,2.f+b.frac(k,1),u,v);b.glow(u,v,g+2+int(b.frac(k,2)*2.f),rgb(220,40,60));}
}
// S4 The Old Snare: a sapling bent to a noose, the bones of what it caught.
inline void snare(Build &b) {
    const int g=pad(b,3);
    for(int k=0;k<6;++k){const int u=-2+k/2,h=g+1+std::min(k,4);b.put(u,0,h,bark(),Wood);}
    b.put(0,0,g+5,rgb(110,96,70),Wood);b.put(1,0,g+4,rgb(110,96,70),Wood);b.put(1,0,g+3,rgb(110,96,70),Wood);
    b.put(1,1,g+1,rgb(222,214,196));b.put(2,1,g+1,rgb(222,214,196));b.put(1,2,g+1,rgb(232,224,206));
}
// S5 The Thornling Nursery: rows of sprouting thornlings in turned earth.
inline void nursery(Build &b) {
    const int g=pad(b,4);
    for(int v=-3;v<=3;v+=2)for(int u=-3;u<=3;++u){inlay(b,u,v,rgb(80,62,44));if(b.hash(u,v)%3u)b.put(u,v,g+1,b.vary(mix(b.accent(),rgb(90,140,60),6),u,v,g,8),Leaf);
        if(b.hash(u,v,1)%4u==0)b.put(u,v,g+2,thorn(),Built);}
    b.guard(0,3,0);
}
// S6 The Carved Root: a great root along the wall cut with old marks that still glow.
inline void carved(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    for(int u=-3;u<=3;++u){b.pillar(u,w+1,g+1+std::abs(u)/2,g+3+std::abs(u)/2,1.2f,root(b),Wood,4);}
    for(int u=-2;u<=2;u+=2)b.glow(u,w+2,g+3,b.shine());
    b.scenery(0,w+3,45);
}
// S7 The Pinned Shield: a traveller's shield nailed to a trunk by a thorn as long as an arm.
inline void shield(Build &b) {
    const int g=pad(b,3);
    b.pillar(0,0,g+1,std::min(g+9,b.roof(0,0)-1),1.4f,root(b),Wood,5);
    for(int dh=-2;dh<=2;++dh)for(int du=-2;du<=2;++du)if(du*du+dh*dh<=5)b.put(du,2,g+4+dh,(du==0 && dh==0)?rgb(220,190,90):rgb(60,80,150));
    for(int v=2;v<=4;++v)b.put(0,v,g+4,thorn(),Built);
    b.scenery(0,4,45);
}
// S8 The Sap Drip: a root overhang dripping golden sap into a stone bowl.
inline void sap(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    for(int v=w+1;v<=w+3;++v)b.pillar(0,v,g+6,g+6,1.5f,root(b),Wood,5);
    footing(b,-2,w+1,g+6,root(b),Wood);
    for(int h=g+2;h<=g+5;++h)b.glow(0,w+3,h,rgb(240,180,70));
    ring(0,w+3,0.f,1.5f,[&](int u,int v,float d){if(d>.6f)b.put(u,v,g+1,b.main(),Rock);else b.glow(u,v,g+1,rgb(240,180,70));});
}
constexpr Def set[]={
    {"thorn.bower",L"The Strangler's Bower","Rings of thorn roots guard a clearing where a great crimson bloom opens.",
     Large,FitRegion,34,16,9,1,&bower,{},nullptr},
    {"thorn.maze",L"The Bramble Maze","Thorn hedges have grown into a maze around a quiet glade.",
     Large,FitRegion,34,6,9,0,&maze,{},mazeTexts},
    {"thorn.road",L"The Cut Road","A straight road was hewn through the tangle once, and the thickets are closing on it again.",
     Large,FitRegion,34,8,10,0,&road,{},roadTexts},
    {"thorn.hollow",L"The Sunflower Hollow","Pale light falls through hanging vines onto flowers taller than a man.",
     Large,FitRegion,34,16,10,0,&hollow,{},nullptr},
    {"thorn.wallow",L"Briarback Wallow","A trampled mud clearing of broken thorns where an old boar keeps his trophies.",
     Large,FitRegion,34,8,9,0,&wallow,{},nullptr},
    {"thorn.knot",L"The Rootknot Arch","Thorn roots have grown together into a knotted arch, buds glowing along it.",
     Medium,FitFloor,6,11,10,0,&knot,{},nullptr},
    {"thorn.perch",L"The Panther's Perch","A fallen trunk propped on a boulder, a favourite perch of the tangle's cats.",
     Medium,FitFloor,6,8,9,0,&perch,{},nullptr},
    {"thorn.gate",L"The Thorn Gate","A hedge of thorns closes an alcove, a wooden face carved into it.",
     Medium,FitWall,5,8,9,0,&gate,{PuzzleOrder,3,"102",0,L"The face is still.",L"The thorns draw back from the alcove."},gateTexts},
    {"thorn.wasps",L"The Wasp Lantern","A great paper nest hangs from an arching root, lit amber from inside.",
     Medium,FitFloor,6,16,9,0,&wasps,{},nullptr},
    {"thorn.blooms",L"The Bloom Ring","Vine blooms grow in a perfect ring round a mossy stone.",
     Medium,FitFloor,6,5,10,0,&blooms,{},nullptr},
    {"thorn.grave",L"The Woodcutter's Grave","A fenced grave with a thorn-wood cross and an axe left in a stump.",
     Medium,FitFloor,5,6,9,0,&grave,{},graveTexts},
    {"thorn.statue",L"The Strangled Statue","A stone figure is wound round with thorn roots up to its chin.",
     Medium,FitFloor,5,20,9,0,&statue,{},nullptr},
    {"thorn.seeds",L"The Seed Cache","Someone hid seeds and a little more in a hollow stump.",
     Small,FitFloor,3,5,10,0,&seeds,{},nullptr},
    {"thorn.seat",L"The Root Seat","Roots against the wall have grown into a seat with a canopy.",
     Small,FitWall,3,7,9,0,&seat,{},nullptr},
    {"thorn.berries",L"The Bloodberry Bush","A thorn bush heavy with berries that glow red in the dark.",
     Small,FitFloor,3,6,10,0,&berries,{},nullptr},
    {"thorn.snare",L"The Old Snare","A sapling bent into a snare still holds the bones of its catch.",
     Small,FitFloor,3,7,9,0,&snare,{},nullptr},
    {"thorn.nursery",L"The Thornling Nursery","Rows of young thornlings sprout from turned earth.",
     Small,FitFloor,4,4,8,0,&nursery,{},nullptr},
    {"thorn.carved",L"The Carved Root","A great root along the wall is cut with marks that still glow.",
     Small,FitWall,3,6,9,0,&carved,{},nullptr},
    {"thorn.shield",L"The Pinned Shield","A traveller's shield is pinned to a trunk by a thorn as long as an arm.",
     Small,FitFloor,3,10,9,0,&shield,{},nullptr},
    {"thorn.sap",L"The Sap Drip","Golden sap drips from a root overhang into a stone bowl.",
     Small,FitWall,3,8,9,0,&sap,{},nullptr},
};
}   // namespace thornB
